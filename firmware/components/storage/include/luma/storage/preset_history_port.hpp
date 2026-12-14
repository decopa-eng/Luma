#pragma once

#include "luma/storage/history_floor.hpp"

namespace luma::storage {

// PresetStore port; one serialized, non-reentrant backend claim covers BOTH
// media. Backend methods are bounded/noexcept and must hold maintenance and
// resource proof for any write, including recovery floor advancement.
// snapshot reads both media; write_data/selector commit marker last with staged
// readback; advance_floor compares and commits independent trusted journal.
// Backend errors may be ambiguous. No raw plan is accepted from a caller.
// This portable composition does not qualify native flash or authenticate it.
template<std::size_t Slots,class Backend>
class PresetHistoryPort final {
    using H=PresetHistory<Slots>;
    using F=HistoryFloor<Slots>;
    using Status=contracts::Status;
    using Floor=typename H::Floor;
    using State=typename H::State;
    using Medium=typename H::Medium;
    using Catalog=typename H::Catalog;
    using Action=typename H::Action;
    using Data=typename H::Data;
    using Selector=typename H::Selector;
    using Plan=typename H::Plan;
public:
    PresetHistoryPort(Backend& backend,std::uint64_t lineage,std::uint32_t capacity) noexcept
        : backend_(backend),lineage_(lineage),capacity_(capacity) {}
    PresetHistoryPort(const PresetHistoryPort&)=delete;
    PresetHistoryPort& operator=(const PresetHistoryPort&)=delete;
    [[nodiscard]] bool claim(const void* who) noexcept {
        if (!who || owner_ || !lineage_ || !capacity_ || !backend_.claim(this)) return false;
        owner_=who;observed_.reset();return true;
    }
    void release(const void* who) noexcept {
        if (who!=owner_ || !owner_) return;
        observed_.reset();owner_=nullptr;backend_.release(this);
    }
    [[nodiscard]] Status read(const void* who,Catalog& out,std::uint64_t& generation) noexcept {
        if (!owner_ || who!=owner_) return Status::unauthorized;
        Medium medium{};State s{};
        if (auto st=load(medium,s);st!=Status::ok) {observed_.reset();return st;}
        auto b=catalog(medium,s.active);
        for (std::size_t i=0;i<out.size();++i) out[i]=b[i];
        generation=s.floor.generation;observed_=s;return Status::ok;
    }
    [[nodiscard]] Status commit(const void* who,std::uint64_t expected,const Catalog& next) noexcept {
        if (!owner_ || who!=owner_) return Status::unauthorized;
        if (!observed_ || observed_->floor.generation!=expected) return Status::conflict;
        const auto prior=*observed_;observed_.reset();
        Medium medium{};State live{};
        if (auto st=load(medium,live);st!=Status::ok) return st;
        if (!same(prior,live)) return Status::conflict;
        auto p=H::prepare(medium,live.floor,live.floor.sequence,Action::save,&next,capacity_);
        if (!p.ok()) return p.status();
        return execute(medium,live,*p.get());
    }
    [[nodiscard]] Status matches(const void* who,std::uint64_t expected,const Catalog& next) noexcept {
        if (!owner_ || who!=owner_) return Status::unauthorized;
        Catalog actual{};std::uint64_t generation{};
        if (auto s=read(who,actual,generation);s!=Status::ok) return s;
        if (generation!=expected || actual!=next) {observed_.reset();return Status::conflict;}
        return Status::ok;
    }
    // Retention/undo require a detached store and explicit trusted policy. A
    // subsequent Store must use a new runtime epoch. No optimistic publication.
    template<class Permit>
    [[nodiscard]] Status maintain(Floor expected,Action action,Permit&& permit) noexcept {
        static_assert(noexcept(permit(action)));
        if (owner_) return Status::busy;
        if (action!=Action::pin && action!=Action::release && action!=Action::undo) return Status::invalid;
        if (auto s=permit(action);s!=Status::ok) return s;
        if (!claim(this)) return Status::busy;
        struct Release {PresetHistoryPort& port;~Release(){port.release(&port);}} guard{*this};
        Medium medium{};State live{};
        if (auto s=load(medium,live);s!=Status::ok) return s;
        if (!F::equal(expected,live.floor)) return Status::conflict;
        auto p=H::prepare(medium,live.floor,live.floor.sequence,action,nullptr,capacity_);
        if (!p.ok()) return p.status();
        if (auto s=permit(action);s!=Status::ok) return s;
        return execute(medium,live,*p.get());
    }
private:
    static bool same(const State& a,const State& b) noexcept {
        return F::equal(a.floor,b.floor) && a.active==b.active && a.retained==b.retained &&
            a.retained_generation==b.retained_generation && a.selector==b.selector;
    }
    static auto catalog(const Medium& m,std::uint8_t slot) noexcept {
        return std::span<const std::uint8_t>(m.data[slot]).subspan(Data::payload_offset+8,Catalog{}.size());
    }
    [[nodiscard]] Status snapshot(Medium& m,Floor& floor) noexcept {
        if (auto s=backend_.snapshot(this,m,floor);s!=Status::ok) return s;
        return floor.lineage==lineage_?Status::ok:Status::conflict;
    }
    [[nodiscard]] Status load(Medium& m,State& state) noexcept {
        Floor floor{};if (auto s=snapshot(m,floor);s!=Status::ok) return s;
        auto r=H::recover(m,floor,capacity_);if (!r.ok()) return r.status();
        state=*r.get();
        if (F::equal(floor,state.floor)) return Status::ok;
        // Only one unacknowledged selector transition can be outstanding.
        if (!F::advances(floor,state.floor)) return Status::conflict;
        auto& marker=m.selectors[state.selector][Selector::marker_offset];
        marker=0;auto predecessor=H::recover(m,floor,capacity_);marker=Selector::committed;
        if (!predecessor.ok() || !F::equal(predecessor.get()->floor,floor)) return Status::conflict;
        return persist_floor(m,floor,state);
    }
    [[nodiscard]] Status persist_floor(Medium& m,Floor expected,const State& next) noexcept {
        if (auto s=backend_.advance_floor(this,expected,next.floor);s!=Status::ok) return s;
        Floor actual{};if (auto s=snapshot(m,actual);s!=Status::ok) return s;
        if (!F::equal(actual,next.floor)) return Status::conflict;
        auto r=H::recover(m,actual,capacity_);
        return r.ok() && same(*r.get(),next)?Status::ok:Status::conflict;
    }
    [[nodiscard]] Status execute(Medium& m,const State& before,const Plan& p) noexcept {
        // Plan is generated privately from the claimed live snapshot. Never
        // recycle the selected/protected slot. Readback compares full bytes.
        if (p.selector_slot==before.selector || p.data_slot==before.active ||
            (p.data_slot!=H::none && p.data_slot==before.retained)) return Status::conflict;
        if (p.data_slot!=H::none) {
            if (auto s=backend_.write_data(this,p.data_slot,p.data);s!=Status::ok) return s;
            Floor f{};if (auto s=snapshot(m,f);s!=Status::ok) return s;
            auto expected=p.data;expected[Data::marker_offset]=Data::committed;
            if (m.data[p.data_slot]!=expected || !F::equal(f,before.floor)) return Status::conflict;
            auto old=H::recover(m,f,capacity_);
            if (!old.ok() || !same(*old.get(),before)) return Status::conflict;
        }
        if (auto s=backend_.write_selector(this,p.selector_slot,p.selector);s!=Status::ok) return s;
        Floor f{};if (auto s=snapshot(m,f);s!=Status::ok) return s;
        auto expected=p.selector;expected[Selector::marker_offset]=Selector::committed;
        if (m.selectors[p.selector_slot]!=expected || !F::equal(f,before.floor)) return Status::conflict;
        auto next=H::recover(m,f,capacity_);
        if (!next.ok() || next.get()->selector!=p.selector_slot || !F::advances(f,next.get()->floor)) return Status::conflict;
        if (p.data_slot!=H::none) {
            auto data=p.data;data[Data::marker_offset]=Data::committed;
            if (next.get()->active!=p.data_slot || m.data[p.data_slot]!=data) return Status::conflict;
        }
        if (auto s=persist_floor(m,f,*next.get());s!=Status::ok) return s;
        // Verify exact selected bytes again after independent floor ACK.
        if (m.selectors[p.selector_slot]!=expected) return Status::conflict;
        if (p.data_slot!=H::none) {
            auto data=p.data;data[Data::marker_offset]=Data::committed;
            if (m.data[p.data_slot]!=data) return Status::conflict;
        }
        observed_=*next.get();return Status::ok;
    }
    Backend& backend_;
    const std::uint64_t lineage_;
    const std::uint32_t capacity_;
    const void* owner_{};
    std::optional<State> observed_;
};

} // namespace luma::storage
