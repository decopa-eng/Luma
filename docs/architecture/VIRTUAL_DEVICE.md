# Virtual Luma

2026-12-13 · LMA 2.0 · Kullanıcı onaylı tasarım; uygulama/ürün doğrulaması NOT RUN. [Ana mimari indeks](README.md).

P0 host infrastructure, not full SoC emulation. Same portable C/C++ domain/effect/DSP/control where feasible Windows/Linux/CI. Virtual Clock monotonic + wall jumps, LED records RGB and completion faults, microphone synthetic or authorized local recorded audio, storage torn writes/power cut, network delay/disconnect/flood, resources fail nth allocation/budgets, virtual board both profiles, pinned test MQTT broker and real HA instance when available. Deterministic time/seed/params and golden frames, 30/150/300/1000 LED scales, fuzz/sanitizers. Browser preview simulation only. Host cannot prove physical waveform, optical color, actual heap, ISR/energy. Separate HWDiag uses shared board contracts, no unknown GPIO activation. No real mic uploads. Not implemented in this commit.


## First executable Virtual Clock (EV-HOST-007)
[VirtualClock](../../simulator/include/luma/simulator/virtual_clock.hpp) is a deterministic host-only single-owner value clock, with monotonic microseconds (starts at zero) and optional nonnegative Unix UTC wall microseconds. Setting/invalidating wall time never changes monotonic; advance is checked and all-or-nothing on overflow. No system clock, sleep, thread or firmware hardware dependency. Integration test uses the same logical ReservationLedger as host core and proves a wall jump does not extend its monotonic expiry; committed credits remain until explicit release. New instance per simulated epoch; real clock port, epoch issuer, timer scheduling, Virtual LED/completion and other fault adapters remain pending. Initial simulator include boundary is host-only; does not change firmware graph.

EV-HOST-009 provides shared pure TxLease and DriverCompletion metadata for future Virtual LED fault injection. No virtual pixel buffer or completion scheduling adapter yet; tests drive the shared state machine directly. Physical timing and quiescence evidence remains NOT RUN.
