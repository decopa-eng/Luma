#pragma once
#include "luma/lifecycle/ota_admission.hpp"

namespace luma::lifecycle {
// Explicit signed path. Borrowed immutable manifest/signature/ticket must
// outlive the synchronous handoff call; no successful proof is cached.
// The same backend claim must hold trust, boot identity, resource and
// maintenance facts stable through mutation AND readback. A native writer
// must still enforce this contract at its own compare-and-commit boundary.
class SignedHandoffPolicy final {
    std::span<const std::uint8_t> raw_,signature_;
    const OtaTicket& ticket_;
    std::uint64_t budget_;
public:
    SignedHandoffPolicy(std::span<const std::uint8_t> raw,std::span<const std::uint8_t> signature,
                        const OtaTicket& ticket,std::uint64_t budget) noexcept
        :raw_(raw),signature_(signature),ticket_(ticket),budget_(budget) {}
    template<class B> Status authorize(B& b,const OtaFacts& expected,const OtaTicket& t) const noexcept {
        static_assert(noexcept(b.now_us()) && noexcept(b.observe()) && noexcept(b.verify_signature(ManifestCodec::Bytes{},signature_)) &&
            noexcept(b.verify_image(OtaPartition{},std::uint32_t{})) && noexcept(b.health(t,std::uint64_t{})));
        if(t!=ticket_ || !valid(t)) return Status::conflict;
        if(signature_.empty() || signature_.size()>512 || !budget_) return Status::invalid;
        auto m=ManifestCodec::decode(raw_);if(!m.ok()) return m.status();
        auto canonical=ManifestCodec::encode(*m.get());if(!canonical.ok()) return canonical.status();
        // Verify in the claim already owned by OtaHandoff. The overload of
        // observe() returns device facts; observe(OtaFacts&) returns media.
        return OtaAdmission::verify_claimed(b,*m.get(),*canonical.get(),signature_,t,budget_,&expected);
    }
};
// Construct the borrowing policy only for a synchronous invocation.
template<class B> class SignedOtaHandoff final {
    B& backend_;
public:
    explicit SignedOtaHandoff(B& b) noexcept:backend_(b) {}
    SignedOtaHandoff(const SignedOtaHandoff&)=delete;
    SignedOtaHandoff& operator=(const SignedOtaHandoff&)=delete;
    [[nodiscard]] Status stage(std::span<const std::uint8_t> manifest,std::span<const std::uint8_t> signature,
            const OtaTicket& ticket,std::uint64_t budget) noexcept {
        OtaHandoff<B,SignedHandoffPolicy> h(backend_,{manifest,signature,ticket,budget});
        return h.stage(ticket);
    }
    [[nodiscard]] Result<BootDecision> step(std::span<const std::uint8_t> manifest,std::span<const std::uint8_t> signature,
            const OtaTicket& ticket,std::uint64_t budget) noexcept {
        OtaHandoff<B,SignedHandoffPolicy> h(backend_,{manifest,signature,ticket,budget});
        return h.step();
    }
};
} // namespace luma::lifecycle
