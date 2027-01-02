// Isolated pinned SC16 ANSI vendor-global lifetime research; never target execution.
#include "dsps_fft2r.h"
#include "esp_dsp_table_owner.hpp"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <span>
#include <string_view>
#include <type_traits>

#if defined(ESP_PLATFORM) || defined(__XTENSA__) || defined(__riscv)
#error "Host ANSI lifecycle research only"
#endif
// Pinned source observation only; not a public SDK ABI promise.
extern "C" std::uint8_t dsps_fft2r_sc16_mem_allocated;

namespace {
using namespace luma::app;
using luma::contracts::Status;
using Owner = EspDspTableOwner;
static_assert(!std::is_copy_constructible_v<Owner> && !std::is_move_constructible_v<Owner>);
static_assert(Owner::size == 512 && Owner::data_elements == 1024 && Owner::alignment == 16);
constexpr int n = static_cast<int>(Owner::size);
alignas(16) std::array<std::int16_t,Owner::size> foreign_a{}, foreign_b{};
alignas(16) std::array<std::int16_t,Owner::data_elements + 1> data{};
unsigned checks=0, observations=0, init_calls=0, transform_calls=0, deinit_calls=0;
unsigned actual_inits=0, actual_transforms=0, actual_deinits=0, reentry_groups=0;
bool reenter=false, fail_init=false, lie_init=false, fail_transform=false, skip_deinit=false;
bool wrong_size=false, wrong_size_after_transform=false;
EspDspTableToken token{};
EspDspTableOps ops() noexcept;

void check(bool ok, const char* what) noexcept {
    ++checks;
    if (!ok) {
        std::fprintf(stderr,"table lifecycle check %u failed: %s\n",checks,what);
        std::exit(1);
    }
}
std::span<std::int16_t> samples() noexcept {
    return {data.data(),Owner::data_elements};
}
void nested() noexcept {
    if (!reenter) return;
    ++reentry_groups;
    auto& owner=Owner::instance();
    check(owner.open(ops()).status()==Status::busy,"nested open");
    check(owner.transform(token,samples())==Status::busy,"nested transform");
    check(owner.retire(token)==Status::busy,"nested retire");
}
EspDspTableState observe() noexcept {
    ++observations;
    nested();
    const bool live=dsps_fft2r_sc16_initialized!=0;
    const bool allocated=dsps_fft2r_sc16_mem_allocated!=0;
    // Deliberately exclude stale pointer values from clean-state observation.
    return {live ? dsps_fft_w_table_sc16 : nullptr,
        live ? dsps_fft_w_table_sc16_size-(wrong_size?1:0) : 0,live,allocated};
}
bool initialize(std::int16_t* table, int size) noexcept {
    ++init_calls;
    nested();
    check(table!=nullptr && reinterpret_cast<std::uintptr_t>(table)%16==0 && size==n,"resident aligned external table");
    if (lie_init) return true;
    ++actual_inits;
    const bool ok=dsps_fft2r_init_sc16(table,size)==ESP_OK;
    return ok && !fail_init;
}
bool transform(std::int16_t* samples_, int size, std::int16_t* table) noexcept {
    ++transform_calls;
    nested();
    check(size==n && table==dsps_fft_w_table_sc16 && dsps_fft_w_table_sc16_size==n,"exact current table");
    ++actual_transforms;
    const bool ok=dsps_fft2r_sc16_ansi_(samples_,size,table)==ESP_OK &&
                  dsps_bit_rev_sc16_ansi(samples_,size)==ESP_OK;
    if (wrong_size_after_transform) wrong_size=true;
    return ok && !fail_transform;
}
void deinitialize() noexcept {
    ++deinit_calls;
    nested();
    if (!skip_deinit) { ++actual_deinits; dsps_fft2r_deinit_sc16(); }
}
EspDspTableOps ops() noexcept { return {observe,initialize,transform,deinitialize}; }
void open_good() noexcept {
    auto result=Owner::instance().open(ops());
    check(result.ok() && result.get()->generation!=0,"open exact lease");
    token=*result.get();
}
void raw_clean() noexcept {
    check(dsps_fft2r_sc16_initialized==0 && dsps_fft2r_sc16_mem_allocated==0,"clean flags");
}
void quarantined() noexcept {
    auto& owner=Owner::instance();
    check(owner.quarantined(),"quarantine latched");
    const auto counts=std::array{observations,init_calls,transform_calls,deinit_calls};
    check(owner.open(ops()).status()==Status::driver_fault,"quarantine open rejected");
    check(owner.transform(token,samples())==Status::driver_fault,"quarantine transform rejected");
    check(owner.retire(token)==Status::driver_fault,"quarantine retire rejected");
    check(counts==std::array{observations,init_calls,transform_calls,deinit_calls},"quarantine no callbacks");
}
void normal() noexcept {
    auto& owner=Owner::instance();
    // Actual vendor caveats under isolated direct caller control, before gate.
    raw_clean();
    check(dsps_fft2r_init_sc16(foreign_a.data(),n)==ESP_OK,"raw first caller init");
    check(dsps_fft2r_init_sc16(foreign_b.data(),n)==ESP_OK,"raw duplicate reports success");
    check(dsps_fft_w_table_sc16==foreign_a.data() && dsps_fft_w_table_sc16_size==n,"raw duplicate retains old table");
    dsps_fft2r_deinit_sc16();
    raw_clean();
    check(dsps_fft_w_table_sc16==foreign_a.data() && dsps_fft_w_table_sc16_size==n,"raw deinit leaves stale address and size");
    check(dsps_fft2r_init_sc16(foreign_b.data(),0)==ESP_OK,"raw zero size reports success");
    raw_clean();
    check(dsps_fft_w_table_sc16==foreign_a.data(),"raw zero size does not establish owner");
    check(owner.open({}).status()==Status::invalid,"missing ops");
    check(owner.transform({},samples())==Status::conflict && owner.retire({})==Status::conflict,"idle operations");
    reenter=true;
    open_good();
    const auto first=token;
    auto* address=dsps_fft_w_table_sc16;
    check(token.generation==1 && address!=foreign_a.data() && address!=foreign_b.data(),"first actual owner token");
    check(owner.open(ops()).status()==Status::conflict,"duplicate gate open");
    check(owner.transform({},samples())==Status::conflict && owner.retire({})==Status::conflict,"invalid token");
    check(owner.transform(token,samples().first(1023))==Status::invalid,"bad extent");
    check(owner.transform(token,{data.data()+1,1024})==Status::invalid,"bad alignment");
    data[1]=1;
    check(owner.transform(token,samples())==Status::invalid,"complex input");
    data[1]=0; data[0]=8193;
    check(owner.transform(token,samples())==Status::resource_limit,"over bound");
    data[0]=-8193;
    check(owner.transform(token,samples())==Status::resource_limit,"under bound");
    check(transform_calls==0 && observations==2,"all rejects before callbacks");
    data.fill(0); data[0]=4096;
    check(owner.transform(token,samples())==Status::ok,"actual transform");
    const auto output=data;
    data.fill(0);data[0]=4096;
    check(owner.transform(token,samples())==Status::ok && data==output,"exact repeat");
    check(owner.retire(token)==Status::ok,"first retire");
    raw_clean();
    check(dsps_fft_w_table_sc16==address && dsps_fft_w_table_sc16_size==n,"resident stale pointer retained");
    check(owner.transform(first,samples())==Status::conflict && owner.retire(first)==Status::conflict,"retired token rejected");
    open_good();
    check(token.generation==2 && dsps_fft_w_table_sc16==address,"new token same permanent address");
    check(owner.transform(first,samples())==Status::conflict && owner.retire(first)==Status::conflict,"old token rejected during new lease");
    data.fill(0);
    check(owner.transform(token,samples())==Status::ok,"second lease transform");
    check(owner.retire(token)==Status::ok,"second retire");
    raw_clean();
    check(!owner.quarantined() && observations==14 && init_calls==2 && transform_calls==3 && deinit_calls==2 &&
          actual_inits==2 && actual_transforms==3 && actual_deinits==2 && reentry_groups==21,"exact normal calls");
}
void foreign(bool allocated) noexcept {
    if (allocated) {
        check(dsps_fft2r_init_sc16(nullptr,n)==ESP_OK && dsps_fft2r_sc16_mem_allocated!=0,"actual foreign heap table");
    } else {
        check(dsps_fft2r_init_sc16(foreign_a.data(),n)==ESP_OK && dsps_fft2r_sc16_mem_allocated==0,"actual foreign caller table");
    }
    check(Owner::instance().open(ops()).status()==Status::driver_fault,"foreign owner denied");
    check(observations==1 && init_calls==0 && transform_calls==0 && deinit_calls==0,"never touch foreign owner");
    quarantined();
    // Direct cleanup by the isolated foreign fixture, not by owner.
    dsps_fft2r_deinit_sc16();
    raw_clean();
}
void opening_fault(bool lie) noexcept {
    raw_clean();
    lie_init=lie;fail_init=!lie;
    check(Owner::instance().open(ops()).status()==Status::driver_fault,"ambiguous init denied");
    check(init_calls==1 && observations==(lie?2U:1U) && actual_inits==(lie?0U:1U) &&
          transform_calls==0 && deinit_calls==0,"no speculative close");
    quarantined();
}
void active_fault(std::string_view scenario) noexcept {
    raw_clean();
    open_good();
    auto& owner=Owner::instance();
    if (scenario=="close_fault") {
        skip_deinit=true;
        check(owner.retire(token)==Status::driver_fault,"incomplete close quarantined");
        check(observations==4 && transform_calls==0 && deinit_calls==1 && actual_deinits==0,"no repeat close");
    } else {
        if (scenario=="foreign_drift") {
            // Deliberate violation of exclusive caller contract; no concurrency.
            dsps_fft2r_deinit_sc16();
            check(dsps_fft2r_init_sc16(foreign_b.data(),n)==ESP_OK,"actual changed owner");
        } else if (scenario=="size_drift") wrong_size=true;
        else if (scenario=="post_drift") wrong_size_after_transform=true;
        else if (scenario=="transform_fault") fail_transform=true;
        data.fill(0);
        check(owner.transform(token,samples())==Status::driver_fault,"ambiguous transform quarantined");
        const bool entered=scenario=="post_drift" || scenario=="transform_fault";
        check(transform_calls==(entered?1U:0U) && actual_transforms==(entered?1U:0U) &&
              observations==(scenario=="post_drift"?4U:3U) && deinit_calls==0,"exact transform quarantine boundary");
    }
    quarantined();
    if (scenario=="foreign_drift") {dsps_fft2r_deinit_sc16();raw_clean();}
}
} // namespace

int main(int argc, char** argv) {
    if (argc!=2) return 2;
    const std::string_view scenario=argv[1];
    if (scenario=="normal") normal();
    else if (scenario=="foreign_caller") foreign(false);
    else if (scenario=="foreign_allocated") foreign(true);
    else if (scenario=="init_false_success") opening_fault(true);
    else if (scenario=="init_failure") opening_fault(false);
    else if (scenario=="foreign_drift" || scenario=="size_drift" || scenario=="post_drift" ||
             scenario=="transform_fault" || scenario=="close_fault") active_fault(scenario);
    else return 2;
    std::printf("{\"scenario\":\"%s\",\"checks\":%u,\"observations\":%u,\"init_calls\":%u,\"transform_calls\":%u,\"deinit_calls\":%u,\"actual_inits\":%u,\"actual_transforms\":%u,\"actual_deinits\":%u,\"reentry_groups\":%u,\"quarantined\":%s,\"owner_bytes\":%zu,\"status\":\"PASS\"}\n",
        argv[1],checks,observations,init_calls,transform_calls,deinit_calls,actual_inits,actual_transforms,actual_deinits,
        reentry_groups,Owner::instance().quarantined()?"true":"false",sizeof(Owner));
}
