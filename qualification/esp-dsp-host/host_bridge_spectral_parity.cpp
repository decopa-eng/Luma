// Separate isolated host ANSI through the explicit typed workspace bridge.
// Oracle/vector generation and main numerical gates follow the retained
// host_spectral_parity.cpp direct/owned control. No product/native activation.
#include "dsps_fft2r.h"
#include "owner_workspace_bridge.hpp"
// Pinned host-only internal global observation, not native public ABI.
extern "C" std::uint8_t dsps_fft2r_sc16_mem_allocated;
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <type_traits>

static_assert(__cplusplus == 202002L);
static_assert(std::endian::native == std::endian::little);
static_assert(sizeof(int) == 4 && sizeof(std::int16_t) == 2);
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS) || defined(__cpp_rtti) || defined(__GXX_RTTI)
#error "Research harness requires C++20 without exceptions or RTTI"
#endif
#if defined(ESP_PLATFORM) || defined(__XTENSA__) || defined(__riscv)
#error "Host ANSI only"
#endif

namespace {
using namespace luma::audio_dsp;
using namespace luma::contracts;
constexpr std::size_t N = window_size;
static_assert(N == 512);
constexpr int envelope = 8192;
constexpr double pi = 3.141592653589793238462643383279502884;
constexpr double component_limit = 5.0; // existing real-input gate
constexpr double energy_abs = 200000.0, energy_rel = 0.02; // existing energy gate
constexpr auto guard = std::uint64_t{0xf1979561cea2afe9ULL};
using Samples = std::array<std::int16_t,N>;
constexpr std::array<const char*,12> names{"zero", "dc", "impulse", "bass", "mid", "treble", "nyquist", "multitone", "off_bin", "seeded_a", "seeded_b", "seeded_c"};
constexpr std::array<int,12> expected_peaks{0,0,178,7501,8000,8000,8000,9412,6307,15951,16590,15710};

[[noreturn]] void fail(const char* what) {
    std::fprintf(stderr,"host bridge spectral parity failed: %s\n",what);
    std::exit(1);
}
void check(bool condition,const char* what) noexcept { if (!condition) fail(what); }

using luma::app::EspDspTableOwner;
using luma::app::EspDspTableOps;
using luma::app::EspDspTableState;
using luma::app::EspDspTableToken;
using Bridge=luma::qualification::OwnerWorkspaceBridge512;
static_assert(!std::is_default_constructible_v<Bridge>);

std::array<std::int16_t,N> original_table{};
unsigned vendor_calls=0, owner_observations=0, owner_inits=0, owner_deinits=0;
unsigned bridge_attempts=0, bridge_clear_checks=0;
// Fixture-observed synchronous call only. No token, bridge address or vendor
// data pointer is held globally. Owner still independently enforces lifecycle.
bool owner_call_active=false;

struct GuardedTyped {
    std::array<std::uint64_t,2> before{guard,guard};
    FftWorkspace data{};
    std::array<std::uint64_t,2> after{guard,guard};
    GuardedTyped() noexcept=default;
    explicit GuardedTyped(const FftWorkspace& input) noexcept : data(input) {}
    void verify() const noexcept {
        check(before[0]==guard && before[1]==guard && after[0]==guard && after[1]==guard,"typed workspace canary");
    }
};

struct alignas(EspDspTableOwner::alignment) GuardedBridge {
    std::array<std::uint64_t,2> before{guard,guard};
    Bridge bridge;
    std::array<std::uint64_t,2> after{guard,guard};
    explicit GuardedBridge(EspDspTableToken token) noexcept : bridge(token) {}
    void verify() const noexcept {
        check(before[0]==guard && before[1]==guard && after[0]==guard && after[1]==guard,"bridge object canary");
        check(reinterpret_cast<std::uintptr_t>(&bridge)%EspDspTableOwner::alignment==0,"bridge object alignment");
    }
    Status transform(GuardedTyped& workspace) noexcept {
        verify();
        workspace.verify();
        check(!owner_call_active && bridge.scratch_clear(),"idle bridge before synchronous call");
        ++bridge_attempts;
        owner_call_active=true;
        const auto status=bridge.transform(workspace.data);
        owner_call_active=false;
        verify();
        workspace.verify();
        check(bridge.scratch_clear(),"idle scalar scratch cleared after synchronous call");
        ++bridge_clear_checks;
        return status;
    }
};

// Deliberately fixture-only composition: SpectralWindow requires default
// construction of its backend, whereas the bridge requires a fresh explicit
// token. Preserve StreamWindow, spectrum and rejection semantics here without
// changing the portable product-facing type or installing an implicit token.
class BridgeSpectralWindow final {
    using R=Result<AudioWindowFeatures>;
    GuardedBridge& backend_;
    StreamWindow window_;
    GuardedTyped workspace_;
    void wipe() noexcept {workspace_.data={};workspace_.verify();}
public:
    explicit BridgeSpectralWindow(GuardedBridge& backend) noexcept : backend_(backend) {}
    [[nodiscard]] R push(const AudioBlock& b) noexcept {
        auto r=window_.push_with(b,[this](std::size_t i,std::int16_t x) noexcept {workspace_.data[i]={x,0};});
        workspace_.verify();
        if(!r.ok()) {wipe();return r;}
        const auto s=backend_.transform(workspace_);
        if(s!=Status::ok) {close();return R::failure(s);}
        auto energy=spectrum(workspace_.data);
        wipe();
        if(!energy.ok()) {close();return R::failure(energy.status());}
        auto value=*r.get();value.spectrum=*energy.get();return R::success(AudioWindowFeatures{value});
    }
    void close() noexcept {window_.close();wipe();}
};

unsigned reverse9(unsigned x) noexcept {
    unsigned result=0;
    for(unsigned i=0;i<9;++i) {result=2*result+(x&1U); x>>=1;}
    return result;
}
void verify_coefficients(const std::int16_t* coefficients) noexcept {
    check(coefficients!=nullptr && reinterpret_cast<std::uintptr_t>(coefficients)%16==0,"coefficient alignment");
    check(std::equal(original_table.begin(),original_table.end(),coefficients),"table immutable");
    check(dsps_fft_w_table_sc16==coefficients && dsps_fft_w_table_sc16_size==static_cast<int>(N) &&
          dsps_fft2r_sc16_initialized!=0 && dsps_fft2r_sc16_mem_allocated==0,"exact live owner table");
}
EspDspTableState owner_observe() noexcept {
    ++owner_observations;
    const bool live=dsps_fft2r_sc16_initialized!=0;
    return {live?dsps_fft_w_table_sc16:nullptr,live?dsps_fft_w_table_sc16_size:0,live,dsps_fft2r_sc16_mem_allocated!=0};
}
bool owner_init(std::int16_t* coeff,int n) noexcept {
    ++owner_inits;
    check(n==static_cast<int>(N) && coeff!=nullptr && reinterpret_cast<std::uintptr_t>(coeff)%16==0,"owner aligned table");
    if(dsps_fft2r_init_sc16(coeff,n)!=ESP_OK) return false;
    std::copy_n(coeff,N,original_table.begin());
    return true;
}
bool owner_transform(std::int16_t* data,int n,std::int16_t* coeff) noexcept {
    check(owner_call_active && n==static_cast<int>(N) && data!=nullptr && data!=coeff &&
          reinterpret_cast<std::uintptr_t>(data)%EspDspTableOwner::alignment==0,"synchronous separate aligned scalar workspace");
    verify_coefficients(coeff);
    ++vendor_calls;
    if(dsps_fft2r_sc16_ansi_(data,n,coeff)!=ESP_OK) return false;
    verify_coefficients(coeff);
    std::array<std::int16_t,2*N> scrambled{};
    std::copy_n(data,2*N,scrambled.begin());
    if(dsps_bit_rev_sc16_ansi(data,n)!=ESP_OK) return false;
    verify_coefficients(coeff);
    for(unsigned i=0;i<N;++i) {
        const auto r=reverse9(i);
        check(data[2*i]==scrambled[2*r] && data[2*i+1]==scrambled[2*r+1],"independent bit reversal");
    }
    return true;
}
void owner_deinit() noexcept {++owner_deinits;dsps_fft2r_deinit_sc16();}

Samples make(unsigned mode,std::uint32_t& seed) {
    Samples raw{};
    for(std::size_t n=0;n<N;++n) {
        const double angle=2*pi*static_cast<double>(n)/N;
        double x=0;
        switch(mode) {
        case 0: break;
        case 1: x=16384;break;
        case 2: x=n==17?32767:0;break;
        case 3: x=16000*std::sin(3*angle);break;
        case 4: x=16000*std::cos(21*angle);break;
        case 5: x=16000*std::sin(128*angle);break;
        case 6: x=16000*std::cos(256*angle);break;
        case 7: x=9000*std::sin(3*angle)+7000*std::cos(20*angle)+5000*std::sin(100*angle);break;
        case 8: x=12000*std::sin(5.4*angle);break;
        default: seed=1664525U*seed+1013904223U; x=static_cast<double>(static_cast<std::int32_t>(seed>>16)-32768);break;
        }
        check(x>=-32768 && x<=32767,"synthetic input range");
        raw[n]=static_cast<std::int16_t>(std::round(x));
    }
    return raw;
}
struct Oracle {double re{},im{};};
Oracle dft(const Samples& x,std::size_t k) {
    Oracle v;
    for(std::size_t n=0;n<N;++n) {
        const auto angle=2*pi*static_cast<double>(k*n%N)/N;
        v.re+=x[n]*std::cos(angle)/N;
        v.im-=x[n]*std::sin(angle)/N;
    }
    return v;
}
double component_error(const Oracle& v,ComplexQ15 x) {
    return std::max(std::abs(v.re-x.re),std::abs(v.im-x.im));
}
bool equal(const FftWorkspace& a,const FftWorkspace& b) noexcept {
    for(std::size_t i=0;i<N;++i) if(a[i].re!=b[i].re || a[i].im!=b[i].im) return false;
    return true;
}
bool equal(const AudioSpectrum& a,const AudioSpectrum& b) noexcept {
    return a.valid==b.valid && a.bass==b.bass && a.mid==b.mid && a.treble==b.treble && a.total==b.total;
}
std::uint64_t checksum(const FftWorkspace& a) noexcept {
    std::uint64_t h=14695981039346656037ULL;
    for(const auto& x:a) for(auto v:{x.re,x.im}) {
        const auto u=static_cast<std::uint16_t>(v);
        h=(h^(u&255U))*1099511628211ULL; h=(h^(u>>8))*1099511628211ULL;
    }
    return h;
}
struct Error {double absolute{},fraction{};};
Error check_energy(const AudioSpectrum& e,const std::array<double,4>& oracle) {
    check(e.valid,"valid spectrum");
    const std::uint64_t actual[]{e.bass,e.mid,e.treble,e.total};
    Error result;
    for(unsigned j=0;j<4;++j) {
        const double err=std::abs(static_cast<double>(actual[j])-oracle[j]);
        const double tolerance=std::max(energy_abs,energy_rel*oracle[j]);
        check(err<=tolerance,"existing energy gate");
        result.absolute=std::max(result.absolute,err);
        result.fraction=std::max(result.fraction,err/tolerance);
    }
    return result;
}
}

int main() {
    check(dsps_fft2r_sc16_initialized==0,"initial vendor state");
    const auto lease=EspDspTableOwner::instance().open(EspDspTableOps{owner_observe,owner_init,owner_transform,owner_deinit});
    check(lease.ok(),"gate owner admitted");
    const auto token=*lease.get();
    check(token.generation==1 && owner_inits==1 && owner_observations==2,"single initial owner");
    auto* const owned_address=dsps_fft_w_table_sc16;
    verify_coefficients(owned_address);
    GuardedBridge ansi(token);
    double mean_sq=0;
    for(std::size_t n=0;n<N;++n) {
        const auto h=std::llround(32768*(1-std::cos(2*pi*static_cast<double>(n)/(N-1)))/2);
        check(hann(n)==h,"independent Hann coefficient");
        const double w=static_cast<double>(h)/32768;
        mean_sq+=w*w/N;
    }
    GuardedTyped invalid{};
    invalid.data[0].im=1;
    const auto old_complex=invalid.data;
    check(ansi.transform(invalid)==Status::invalid && vendor_calls==0 && equal(invalid.data,old_complex),"complex input rejected before vendor");
    for(int x:{8193,-8193}) {
        invalid.data={}; invalid.data[0].re=static_cast<std::int16_t>(x);
        const auto old=invalid.data;
        check(ansi.transform(invalid)==Status::resource_limit && vendor_calls==0 && equal(invalid.data,old),"both bounds before vendor");
    }
    unsigned admitted=0,rejected=0;
    std::uint32_t seed=31;
    std::printf("{\"schema\":1,\"n\":512,\"max_input_component\":8192,\"tolerance_lsb\":5,\"energy_abs_q30\":200000,\"energy_relative\":0.02,\"vectors\":[");
    for(unsigned mode=0;mode<names.size();++mode) {
        const auto raw=make(mode,seed);
        AudioBlock a{},b{}; a.stamp={8,0,100}; b.stamp={8,256,200};
        std::int32_t sum=0; unsigned clipped=0;
        for(std::size_t i=0;i<N;++i) {
            sum+=raw[i]; if(raw[i]==32767 || raw[i]==-32768) ++clipped;
            if(i<256) a.pcm[i]=raw[i]; else b.pcm[i-256]=raw[i];
        }
        const auto dc=static_cast<std::int16_t>(sum/static_cast<std::int32_t>(N));
        Samples x{};
        FftWorkspace in{};
        unsigned peak=0; std::uint64_t pow=0;
        for(std::size_t i=0;i<N;++i) {
            const auto h=std::llround(32768*(1-std::cos(2*pi*static_cast<double>(i)/(N-1)))/2);
            x[i]=static_cast<std::int16_t>((static_cast<std::int64_t>(raw[i])-dc)*h/65536);
            in[i]={x[i],0};
            const auto mag=static_cast<unsigned>(std::abs(static_cast<int>(x[i])));
            peak=std::max(peak,mag); pow+=std::uint64_t{mag}*mag;
        }
        check(peak==static_cast<unsigned>(expected_peaks[mode]),"preprocessed profile peak");
        StreamWindow window;
        check(window.push(a).status()==Status::busy,"window warm-up");
        Samples sink{}; unsigned count=0;
        auto wr=window.push_with(b,[&](std::size_t i,std::int16_t sample) noexcept {check(i==count && i<N,"sink index");sink[i]=sample;++count;});
        check(wr.ok() && count==N && sink==x,"preprocessor equals independent integer oracle");
        const auto features=*wr.get();
        const auto rms=static_cast<unsigned>(std::sqrt(static_cast<double>(pow/N)));
        check(features.stamp==AudioStamp{8,0,200} && features.dc==dc && features.peak==peak && features.rms==rms && features.clipped==clipped,"window metadata");
        BridgeSpectralWindow stream(ansi);
        const auto before=vendor_calls;
        check(stream.push(a).status()==Status::busy && vendor_calls==before,"spectral warm-up no vendor");
        auto sr=stream.push(b);
        std::printf("%s{\"name\":\"%s\",\"preprocessed_peak\":%u,",mode?",":"",names[mode],peak);
        if(peak>envelope) {
            ++rejected;
            GuardedTyped direct(in);
            check(ansi.transform(direct)==Status::resource_limit && equal(direct.data,in),"oversize direct not modified");
            check(sr.status()==Status::resource_limit && stream.push(b).status()==Status::conflict && vendor_calls==before,"oversize pre-vendor terminal rejection");
            std::printf("\"admitted\":false,\"vendor_calls\":0,\"terminal\":true}");
            continue;
        }
        ++admitted;
        check(sr.ok() && vendor_calls==before+1,"admitted stream calls vendor once");
        check(sr.get()->stamp==features.stamp && sr.get()->dc==features.dc && sr.get()->peak==features.peak && sr.get()->rms==features.rms && sr.get()->clipped==features.clipped,"stream metadata parity");
        GuardedTyped actual(in),repeat(in),reference(in);
        ReferenceFft512 ref;
        check(ansi.transform(actual)==Status::ok && ansi.transform(repeat)==Status::ok && equal(actual.data,repeat.data),"exact repeat");
        check(ref.transform(reference.data)==Status::ok,"reference transform");
        reference.verify();
        check(actual.data[0].im==0 && actual.data[N/2].im==0 && reference.data[0].im==0 && reference.data[N/2].im==0,"exact imaginary endpoints");
        double worst=0,ref_worst=0;
        std::array<double,4> totals{};
        constexpr double edges[]{60,250,2000,10000};
        for(std::size_t k=0;k<N;++k) {
            const auto v=dft(x,k);
            worst=std::max(worst,component_error(v,actual.data[k]));
            ref_worst=std::max(ref_worst,component_error(v,reference.data[k]));
            if(k>N/2) continue;
            const double power=(v.re*v.re+v.im*v.im)*(k==0||k==N/2?1:2)*4/mean_sq;
            totals[3]+=power;
            if(k==0||k==N/2) continue;
            const double width=24000.0/N, f=k*width;
            for(unsigned j=0;j<3;++j) totals[j]+=power*std::max(0.0,std::min(f+width/2,edges[j+1])-std::max(f-width/2,edges[j]))/width;
        }
        check(worst<=component_limit && ref_worst<=component_limit,"existing 5 LSB component gate");
        auto actual_energy=spectrum(actual.data),reference_energy=spectrum(reference.data);
        check(actual_energy.ok() && reference_energy.ok() && equal(*actual_energy.get(),sr.get()->spectrum),"stream/direct spectrum parity");
        const auto err=check_energy(*actual_energy.get(),totals),referr=check_energy(*reference_energy.get(),totals);
        const auto energy=*actual_energy.get();
        if(mode<=1) check(energy.total==0,"zero/DC zero energy");
        if(mode==3) check(energy.bass>10*energy.mid && energy.bass>10*energy.treble,"bass dominance");
        if(mode==4) check(energy.mid>10*energy.bass && energy.mid>10*energy.treble,"mid dominance");
        if(mode==5) check(energy.treble>10*energy.bass && energy.treble>10*energy.mid,"treble dominance");
        b.stamp.first_sample=768;
        check(stream.push(b).status()==Status::invalid && stream.push(b).status()==Status::conflict && vendor_calls==before+3,"terminal gap no vendor");
        std::printf("\"admitted\":true,\"vendor_calls\":3,\"bins\":512,\"max_error_lsb\":%.12f,\"reference_max_error_lsb\":%.12f,\"max_energy_error_q30\":%.12f,\"max_energy_tolerance_fraction\":%.12f,\"reference_max_energy_error_q30\":%.12f,\"reference_max_energy_tolerance_fraction\":%.12f,\"output_fnv1a64\":\"%016llx\",\"repeat_equal\":true,\"endpoints\":true,\"terminal\":true,\"oracle_energy_q30\":[%.12f,%.12f,%.12f,%.12f]",worst,ref_worst,err.absolute,err.fraction,referr.absolute,referr.fraction,static_cast<unsigned long long>(checksum(actual.data)),totals[0],totals[1],totals[2],totals[3]);
        for(const auto* e:{&energy,static_cast<const AudioSpectrum*>(reference_energy.get())}) {
            std::printf(",\"%senergy_q30\":[%llu,%llu,%llu,%llu]",e==&energy?"":"reference_",static_cast<unsigned long long>(e->bass),static_cast<unsigned long long>(e->mid),static_cast<unsigned long long>(e->treble),static_cast<unsigned long long>(e->total));
        }
        std::printf("}");
    }
    check(admitted==8 && rejected==4 && vendor_calls==24,"exact vector coverage");
    check(owner_inits==1 && owner_deinits==0 && owner_observations==50 && !owner_call_active &&
          bridge_attempts==35 && bridge_clear_checks==35,"one explicit bridge and owner across all vectors");
    check(EspDspTableOwner::instance().retire(token)==Status::ok,"gate retirement");
    check(dsps_fft2r_sc16_initialized==0 && dsps_fft2r_sc16_mem_allocated==0 &&
          dsps_fft_w_table_sc16==owned_address && dsps_fft_w_table_sc16_size==static_cast<int>(N),"retired stale resident address");
    GuardedTyped stale{};
    const auto old_stale=stale.data;
    check(ansi.transform(stale)==Status::conflict && equal(stale.data,old_stale) &&
          vendor_calls==24 && owner_observations==52 && owner_inits==1 && owner_deinits==1 &&
          bridge_attempts==36 && bridge_clear_checks==36 && !owner_call_active &&
          !EspDspTableOwner::instance().quarantined(),"stale token rejected without vendor");
    std::printf("],\"bridge_lifecycle\":{\"generation\":1,\"initializations\":1,\"retirements\":1,\"observations\":52,\"stale_token_rejected\":true,\"bridge_attempts\":36,\"idle_scratch_checks\":36,\"typed_workspace_canaries\":true,\"bridge_object_canaries\":true,\"raw_scalar_canaries\":false,\"embedded_table_canary\":false,\"owner_bytes\":%zu,\"bridge_bytes\":%zu,\"bridge_alignment\":%zu,\"bridge_payload_bytes\":%zu,\"canonical_workspace_bytes\":%zu,\"qualification_stream_bytes\":%zu}",sizeof(EspDspTableOwner),sizeof(Bridge),alignof(Bridge),Bridge::payload_bytes,sizeof(FftWorkspace),sizeof(BridgeSpectralWindow));
    std::printf(",\"admitted\":8,\"rejected\":4,\"compared_bins\":4096,\"vendor_calls\":24,\"hann_and_preprocessing\":true,\"independent_bit_reversal\":true,\"endpoint_and_complex_rejects\":true,\"status\":\"PASS\"}\n");
}
