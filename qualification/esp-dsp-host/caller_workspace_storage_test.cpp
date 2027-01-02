// Synthetic host-only lifecycle/placement fixture. No real DSP, SDK or product.
// Permanent owner quarantine requires independent processes for fault modes.
#include "../esp-dsp/caller_workspace_storage.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <type_traits>

namespace {
using luma::app::EspDspTableOwner;
using luma::app::EspDspTableOps;
using luma::app::EspDspTableState;
using luma::audio_dsp::FftWorkspace;
using luma::contracts::Status;
using Storage=luma::qualification::CallerWorkspaceStorage512;
using Bridge=luma::qualification::OwnerWorkspaceBridge512;
using Owner=EspDspTableOwner;

static_assert(std::is_nothrow_default_constructible_v<Storage>);
static_assert(!std::is_copy_constructible_v<Storage>);
static_assert(!std::is_move_constructible_v<Storage>);
static_assert(std::is_trivially_destructible_v<Storage>);
static_assert(Storage::bridge_offset()==0);
static_assert(Storage::canonical_offset()==sizeof(Bridge));
static_assert(Storage::busy_offset()==sizeof(Bridge)+sizeof(FftWorkspace));
static_assert(sizeof(Storage)==((Storage::busy_offset()+sizeof(bool)+alignof(Storage)-1U)/alignof(Storage))*alignof(Storage));

struct Guarded {
    std::array<std::uint32_t,4> before{0x12345678U,0x11U,0x22U,0x33U};
    Storage storage{};
    std::array<std::uint32_t,4> after{0x87654321U,0x44U,0x55U,0x66U};
    bool canaries() const noexcept {
        return before==std::array<std::uint32_t,4>{0x12345678U,0x11U,0x22U,0x33U} &&
               after==std::array<std::uint32_t,4>{0x87654321U,0x44U,0x55U,0x66U};
    }
};
static constinit Guarded primary{}, secondary{};
static_assert(offsetof(Guarded,storage)==16);
static_assert(offsetof(Guarded,after)==16+sizeof(Storage));

unsigned checks{}, observations{}, initializes{}, transforms{}, retires{}, nested{};
EspDspTableState observed{};
Guarded* current{};
enum class Fault { none, open_observation, initialize_failure, transform_failure, post_observation, retire_failure };
Fault fault=Fault::none;

void check(bool truth,const char* what) noexcept {
    ++checks;
    if (!truth) {
        std::fprintf(stderr,"caller storage failed: %s\n",what);
        std::exit(1);
    }
}
void canaries() noexcept { check(primary.canaries() && secondary.canaries(),"caller canaries"); }

constexpr std::int16_t result_re(std::size_t i) noexcept {
    return static_cast<std::int16_t>(static_cast<int>(i)*3-511);
}
constexpr std::int16_t result_im(std::size_t i) noexcept {
    return static_cast<std::int16_t>(static_cast<int>(i)*2-1024);
}
std::uint32_t expected_checksum() noexcept {
    std::uint32_t value=0x4c445342U;
    // Independently express a 32-bit rotate using shift and addition of the top bit.
    for(std::size_t i=0;i<Owner::size;++i) {
        value=(value*2U+(value>>31U)) ^ static_cast<std::uint16_t>(result_re(i));
        value=(value*2U+(value>>31U)) ^ static_cast<std::uint16_t>(result_im(i));
    }
    return value;
}

EspDspTableState observe() noexcept;
bool initialize(std::int16_t*,int) noexcept;
bool transform(std::int16_t*,int,std::int16_t*) noexcept;
void deinitialize() noexcept;
constexpr EspDspTableOps ops{observe,initialize,transform,deinitialize};

void check_reentry() noexcept {
    if(current==nullptr) return;
    const auto before=observations+initializes+transforms+retires;
    check(!current->storage.idle_clear(),"active storage not idle");
    const auto same=current->storage.run(ops);
    check(!same.ok() && same.get()==nullptr && same.status()==Status::busy,"same storage reentry denied");
    auto& other=current==&primary ? secondary : primary;
    check(other.storage.idle_clear(),"other storage initially clear");
    const auto different=other.storage.run(ops);
    check(!different.ok() && different.get()==nullptr && different.status()==Status::busy,"owner blocks other storage while busy");
    check(other.storage.idle_clear(),"other early exit clears");
    check(observations+initializes+transforms+retires==before,"no callback from nested rejection");
    ++nested;
    canaries();
}
EspDspTableState observe() noexcept {
    ++observations;
    check_reentry();
    if (fault==Fault::open_observation && !observed.initialized) {
        auto bad=observed;
        bad.vendor_allocated=true;
        return bad;
    }
    return observed;
}
bool initialize(std::int16_t* table,int n) noexcept {
    ++initializes;
    check(!observed.initialized && !observed.vendor_allocated,"clean owner init");
    check(table!=nullptr && reinterpret_cast<std::uintptr_t>(table)%Owner::alignment==0 &&
          n==static_cast<int>(Owner::size),"owner aligned extent");
    check_reentry();
    observed={table,n,true,false};
    return fault!=Fault::initialize_failure;
}
bool transform(std::int16_t* data,int n,std::int16_t* table) noexcept {
    ++transforms;
    check(current!=nullptr,"caller bound during operation");
    check(data && data!=table && observed.table==table && observed.initialized &&
          n==static_cast<int>(Owner::size),"owner transform contract");
    const auto start=reinterpret_cast<std::uintptr_t>(&current->storage)+Storage::bridge_offset();
    const auto addr=reinterpret_cast<std::uintptr_t>(data);
    check(addr%Owner::alignment==0 && addr>=start &&
          addr+Bridge::payload_bytes<=start+sizeof(Bridge),"actual scalar lives in supplied caller object");
    for(std::size_t i=0;i<Owner::data_elements;++i) check(data[i]==0,"zero canonical input marshalled");
    check_reentry();
    for(std::size_t i=0;i<Owner::data_elements;++i) check(data[i]==0,"reentry does not wipe active outer payload");
    for(std::size_t i=0;i<Owner::size;++i) {
        data[2U*i]=result_re(i);
        data[2U*i+1U]=result_im(i);
    }
    if(fault==Fault::post_observation) observed.size-=1;
    return fault!=Fault::transform_failure;
}
void deinitialize() noexcept {
    ++retires;
    check_reentry();
    if(fault!=Fault::retire_failure) observed.initialized=false;
}

void success(Guarded& caller) noexcept {
    check(caller.storage.idle_clear(),"initial storage clear");
    current=&caller;
    const auto result=caller.storage.run(ops);
    current=nullptr;
    check(result.ok() && result.get() && *result.get()==expected_checksum(),"exact synthetic checksum");
    check(caller.storage.idle_clear(),"after success bridge lifetime ended and workspace cleared");
    check(!Owner::instance().quarantined(),"owner reusable");
    canaries();
}
}

int main(int argc,char** argv) {
    if(argc!=2) return 2;
    const char* mode=argv[1];
    check(primary.storage.idle_clear() && secondary.storage.idle_clear(),"initial storage objects clear");
    const auto bad=primary.storage.run(EspDspTableOps{});
    check(bad.status()==Status::invalid && !bad.ok() && bad.get()==nullptr,"invalid ops rejected");
    check(primary.storage.idle_clear() && observations+initializes+transforms+retires==0U,"invalid ops no vendor access");
    // Mutate a byte of the *inactive* byte-array storage, only for this host
    // fixture. Pre-admission must reject, not silently discard dirty storage.
    auto* inactive=reinterpret_cast<unsigned char*>(&primary.storage)+Storage::bridge_offset();
    *inactive=42U;
    check(!primary.storage.idle_clear(),"dirty inactive bridge bytes detected");
    const auto dirty=primary.storage.run(ops);
    check(dirty.status()==Status::driver_fault && !dirty.ok() && dirty.get()==nullptr,"dirty storage rejected");
    check(*inactive==42U && observations+initializes+transforms+retires==0U,"dirty storage not admitted or overwritten");
    *inactive=0U;
    check(primary.storage.idle_clear(),"inactive bridge byte restored");

    // An existing owner lease outside this caller is never taken over.
    const auto held=Owner::instance().open(ops);
    check(held.ok(),"external lease established");
    const auto prior=observations+initializes+transforms+retires;
    const auto refused=primary.storage.run(ops);
    check(refused.status()==Status::conflict && !refused.ok(),"no takeover");
    check(primary.storage.idle_clear() && observations+initializes+transforms+retires==prior,"conflict cleanup without callback");
    check(Owner::instance().retire(*held.get())==Status::ok,"external owner released");
    success(primary);
    success(primary); // reconstruct same address with fresh generation
    success(secondary); // another caller address after sequential release
    if(std::strcmp(mode,"success")==0) {
        check(initializes==4U && transforms==3U && retires==4U,"exact success callback cardinality");
    } else {
        if(std::strcmp(mode,"open-observation")==0) fault=Fault::open_observation;
        else if(std::strcmp(mode,"initialize-failure")==0) fault=Fault::initialize_failure;
        else if(std::strcmp(mode,"transform-failure")==0) fault=Fault::transform_failure;
        else if(std::strcmp(mode,"post-observation")==0) fault=Fault::post_observation;
        else if(std::strcmp(mode,"retire-failure")==0) fault=Fault::retire_failure;
        else return 2;
        const auto i=initializes,t=transforms,r=retires;
        current=&primary;
        const auto failed=primary.storage.run(ops);
        current=nullptr;
        check(failed.status()==Status::driver_fault && !failed.ok() && failed.get()==nullptr,"fault contains no value");
        check(primary.storage.idle_clear(),"all acquired failure paths clean caller storage");
        check(Owner::instance().quarantined(),"owner quarantine preserved");
        check(initializes==i+(fault==Fault::open_observation?0U:1U),"fault init cardinality");
        check(transforms==t+((fault==Fault::open_observation || fault==Fault::initialize_failure)?0U:1U),"fault transform cardinality");
        check(retires==r+(fault==Fault::retire_failure?1U:0U),"no speculative retire");
        const auto calls=observations+initializes+transforms+retires;
        const auto again=primary.storage.run(ops);
        check(again.status()==Status::driver_fault && !again.ok(),"persistent quarantine on reuse");
        check(primary.storage.idle_clear() && observations+initializes+transforms+retires==calls,"quarantined reuse stays clear/no vendor access");
    }
    canaries();
    std::printf("PASS caller workspace storage synthetic; mode=%s checks=%u nested=%u init=%u transform=%u retire=%u storage=%zu alignment=%zu bridge=%zu canonical=%zu owner=%zu\n",
                mode,checks,nested,initializes,transforms,retires,sizeof(Storage),alignof(Storage),sizeof(Bridge),sizeof(FftWorkspace),sizeof(Owner));
    return 0;
}
