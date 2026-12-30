// Static compilation witness for exact baseline and optional narrow candidate.
// Never linked or executed. No GPIO, board, driver, timing or audio access.
#include "luma/render/power_governor.hpp"
#include <span>
using luma::render::DutyRgb8;
using luma::render::PortBudget;
using luma::render::TotalBudget;
using luma::contracts::Status;
using G300=luma::render::PowerGovernor<300,1>;
using G1000=luma::render::PowerGovernor<1000,2>;
static_assert(__cplusplus==202002L);
#if !defined(__XTENSA__) || defined(__cpp_exceptions) || defined(__EXCEPTIONS) || defined(__cpp_rtti) || defined(__GXX_RTTI)
#error "Explicit Xtensa C++20 -fno-exceptions -fno-rtti required"
#endif

template<class G>
Status estimate(std::span<const DutyRgb8> frame,std::span<const PortBudget> ports,TotalBudget total,
                typename G::Estimate& out) noexcept {
    auto result=G::estimate(frame,ports,total);
    if (result.ok()) out=*result.get();
    return result.status();
}
template<class G>
Status limit(std::span<DutyRgb8> frame,std::span<const PortBudget> ports,TotalBudget total,
             typename G::Report& out) noexcept {
    auto result=G::limit(frame,ports,total);
    if (result.ok()) out=*result.get();
    return result.status();
}

extern "C" [[gnu::noinline,gnu::used]] Status luma_static_estimate300(
    std::span<const DutyRgb8> f,std::span<const PortBudget> p,TotalBudget t,G300::Estimate& out) noexcept {
    return estimate<G300>(f,p,t,out);
}
extern "C" [[gnu::noinline,gnu::used]] Status luma_static_limit300(
    std::span<DutyRgb8> f,std::span<const PortBudget> p,TotalBudget t,G300::Report& out) noexcept {
    return limit<G300>(f,p,t,out);
}
extern "C" [[gnu::noinline,gnu::used]] Status luma_static_estimate1000(
    std::span<const DutyRgb8> f,std::span<const PortBudget> p,TotalBudget t,G1000::Estimate& out) noexcept {
    return estimate<G1000>(f,p,t,out);
}
extern "C" [[gnu::noinline,gnu::used]] Status luma_static_limit1000(
    std::span<DutyRgb8> f,std::span<const PortBudget> p,TotalBudget t,G1000::Report& out) noexcept {
    return limit<G1000>(f,p,t,out);
}
