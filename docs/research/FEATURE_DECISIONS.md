# Luma — özellik karar kaydı

> **HW-394 active scope (Rev4):** [Binding hardware baseline](HW394_BASELINE.md) and [01–92 crosswalk](HW394_RESEARCH_CROSSWALK.md) supersede conflicting historical proposals. Existing ESP32-D0WD-V3 rev3.1, 4MiB, no required PSRAM, WS2812B 1D only, INMP441. All target/product tests remain NOT RUN.

Tarih: 2026-12-12. Araştırma girdisi: Luma main `f27c464527f3f4c56a26d5874e6b258290cf3aef`. Durum: kaynak temelli tasarım/karar önerisi; üretim onayı veya uygulanmış firmware değildir.
F01–F50 new, deduplicated decisions; no claim 50 is total possible features. Priority distribution (HW-394): P0=20, P1=12, P2=7, X=10, P3=1. V/F/C/R = value, feasibility, cost, risk (1–5; expert hypothesis); score=3V+2F−C−2R. Mandatory requirements and hard safety/privacy/security veto override score; scores are not empirical user rankings. ACCEPT design scope only, ACCEPT WITH CONDITIONS implementation gate, DEFER not MVP, REJECT excluded. Every A-ID is in [acceptance](ACCEPTANCE_CRITERIA.md).
| ID | Feature | Phase | Decision | V/F/C/R | Score | Reason/condition | Gate |
|---|---|---|---|---|---:|---|---|
| F01 | Güvenli board profile ve admission | P0 | ACCEPT | 5/5/3/2 | 18 | Yanlış pin/kapasite önlenir; donanım veto | A01 |
| F02 | Tek WS2812B çıkış ve RMT | P0 | ACCEPT WITH CONDITIONS | 5/5/3/3 | 16 | Classic RMT non-DMA; tek hat, lot ve tahsis | A02 |
| F03 | Temel renk/parlaklık, sahne | P0 | ACCEPT | 5/5/1/1 | 22 | En sık iş; offline | A03 |
| F04 | INMP441 local capture | P0 | ACCEPT WITH CONDITIONS | 5/5/3/3 | 16 | Açık kullanıcı gereksinimi; I2S ve lot | A04 |
| F05 | RMS/VU/spectrum/bass | P0 | ACCEPT WITH CONDITIONS | 5/4/3/2 | 16 | Ortak DSP ve özellik snapshot | A05 |
| F06 | Gizlilik ve gerçek mikrofon durumu | P0 | ACCEPT | 5/5/2/2 | 19 | PCM paylaşımı yok; mute veto | A06 |
| F07 | Per-session admin, güvenli yerel kanal | P0 | ACCEPT WITH CONDITIONS | 5/5/4/4 | 13 | LAN güvenilmez; trust bootstrap çözülmeli | A07 |
| F08 | Sürüm kontrollü tek state owner | P0 | ACCEPT | 5/5/2/2 | 19 | Çok istemci consistency | A08 |
| F09 | Transactional config ve kurtarma | P0 | ACCEPT | 5/5/3/3 | 16 | Kısmi yazma/bootloop | A09 |
| F10 | İmzalı A/B OTA | P0 | ACCEPT WITH CONDITIONS | 5/5/4/4 | 13 | Dış dağıtım öncesi, eligible rollback | A10 |
| F11 | Local web ve IP fallback | P0 | ACCEPT | 5/5/2/2 | 19 | Hesap ve WAN yok | A11 |
| F12 | Basit segment/palette/preset | P0 | ACCEPT | 5/4/2/2 | 17 | Temel WLED kullanımını koru; sınırlı | A03 |
| F13 | Temel erişilebilir UI/TR-EN | P0 | ACCEPT | 4/5/2/1 | 18 | Native kontroller, reduced motion | A12 |
| F14 | Sınırlandırılmış diagnostics/export | P0 | ACCEPT | 4/5/2/2 | 16 | Support, secret redaction | A13 |
| F15 | Güç tahmini ve parlaklık clamp | P0 | ACCEPT WITH CONDITIONS | 5/5/2/3 | 17 | Tahmin; sigorta değil | A14 |
| F16 | 1D dijital preview | P0 | ACCEPT WITH CONDITIONS | 4/4/2/2 | 14 | 32×5Hz 1D, bir ortak abone; optik değil | A15 |
| F17 | Temel timer | P0 | ACCEPT WITH CONDITIONS | 4/4/2/2 | 14 | Valid clock; no catch-up surprise | A16 |
| F18 | DDP giriş | P1 | ACCEPT WITH CONDITIONS | 3/4/3/3 | 8 | 38–47 P0 önerisi daraltıldı; local core sonrası opt-in | A17 |
| F19 | WLED preset import (statik altküme) | P1 | ACCEPT WITH CONDITIONS | 4/4/2/3 | 12 | Dry run, explicit mapping, no auto execution | A18 |
| F20 | WLED JSON compatibility | P1 | ACCEPT WITH CONDITIONS | 4/3/3/4 | 7 | Scoped adapter; no plaintext admin | A19 |
| F21 | HA MQTT discovery | P1 | ACCEPT WITH CONDITIONS | 4/4/2/3 | 12 | Broker opsiyonel; separate scoped credentials | A20 |
| F22 | Crossfade, curated palettes | P1 | ACCEPT WITH CONDITIONS | 4/4/3/2 | 13 | State pool ve budget | A21 |
| F23 | Auto sensitivity calibration | P0 | ACCEPT WITH CONDITIONS | 4/4/2/2 | 14 | Quiet calibration consent; manual fallback | A05 |
| F24 | INA226 measured current/NTC | P1 | ACCEPT WITH CONDITIONS | 4/3/3/4 | 7 | Advanced hardware; no sole protection | A14 |
| F25 | Ek 1D çıkışlar (yalnız talep ve ölçüm) | P1 | ACCEPT WITH CONDITIONS | 4/3/4/4 | 6 | Classic shared RMT non-DMA block admission; no 4-output guarantee | A02 |
| F26 | Temel parçacık ve noise | P1 | ACCEPT WITH CONDITIONS | 4/4/3/2 | 13 | Bounded deterministic effects | A21 |
| F27 | 1D typed parametric graph | P2 | DEFER | 4/3/4/4 | 6 | 1D curated mappings first; bounded resource DAG, no XY | A22 |
| F28 | 2D/3D/matrix/HUB75 | X | REJECT | 3/3/4/3 | 5 | Explicit owner 1D-only veto overrides score | A22 |
| F29 | Tempo/BPM/beat | P2 | DEFER | 4/2/4/4 | 4 | Mono ambiguity and negative tests | A23 |
| F30 | Audio feature sync | P2 | DEFER | 3/2/4/4 | 1 | Authenticated epoch/clock, no PCM | A24 |
| F31 | Multi-device groups | P2 | DEFER | 3/3/4/3 | 5 | No required coordinator | A24 |
| F32 | Temporal dithering | P2 | DEFER | 3/3/3/4 | 4 | Flicker and instantaneous power validation | A21 |
| F33 | Timeline/keyframes | P2 | DEFER | 3/3/4/3 | 5 | Simple scene playlist first | A22 |
| F34 | Adaptif kalite/enerji profili | P1 | ACCEPT WITH CONDITIONS | 3/4/2/2 | 11 | Bounded FPS/quality; no hidden changes | A25 |
| F35 | Deterministic generative scenes | P1 | ACCEPT WITH CONDITIONS | 4/4/2/2 | 14 | Seed+bounded primitives; no cloud | A21 |
| F36 | WLED legacy full clone | X | REJECT | 2/1/5/5 | -7 | Security and maintenance tax | A19 |
| F37 | Unrestricted native plugin or JS | X | REJECT | 2/1/5/5 | -7 | No sandbox; arbitrary resource use | A26 |
| F38 | Cloud required / raw PCM upload | X | REJECT | 1/1/4/5 | -9 | Violates privacy/local-first | A06 |
| F39 | Per-pixel OKLab every frame | X | REJECT | 2/2/4/3 | 0 | Bake palette instead | A21 |
| F40 | 2D/3D grid/fluid simulation | X | REJECT | 2/2/5/3 | -1 | Grid geometry out of scope; bounded 1D waves separate | A22 |
| F41 | Art-Net/E1.31 | P2 | DEFER | 3/3/3/3 | 6 | Client need + standard/profile test | A17 |
| F42 | Matter/Thread/Zigbee | P3 | DEFER | 2/2/5/4 | -3 | Different radio/SKU, certification | A26 |
| F43 | Arbitrary remote macro/import execution | X | REJECT | 1/1/3/5 | -8 | Import data only | A18 |
| F44 | Automatic context via explicit local rule | P1 | ACCEPT WITH CONDITIONS | 3/4/2/2 | 11 | Opt-in time/quiet profile, hysteresis | A16 |
| F45 | Voice/speaker recognition | X | REJECT | 1/1/5/5 | -10 | No demand; privacy, dataset & compute | A06 |
| F46 | Versioned effect SDK metadata | P1 | ACCEPT | 3/4/2/2 | 11 | Compile-time curated registry | A26 |
| F47 | Native arbitrary GPU shader | X | REJECT | 1/1/5/4 | -8 | External renderer via gated stream | A22 |
| F48 | Recovery bundle + migration undo | P0 | ACCEPT | 4/5/2/2 | 16 | User state safety; no firmware rollback promise | A09 |
| F49 | Signed firmware supply chain/SBOM | P0 | ACCEPT WITH CONDITIONS | 5/5/3/3 | 16 | Pin dependencies; release gate | A26 |
| F50 | Automatic physical LED lot detection | X | REJECT | 2/1/3/4 | -3 | No reliable one-wire feedback | A02 |

P0 local audio is mandatory by user, while capture remains explicit opt-in. P0 conditional features not automatically safe/enabled; if trust, board, physical or memory gates fail, remain disabled and no product release. Matrix/2D/3D explicitly excluded; no S3/PSRAM dependency. P1 migration/compatibility and DDP intentionally after minimal native core. Rejected ideas require material new evidence and explicit owner approval to reopen. Prior reports contain additional subfeatures (UI 200 candidates, audio effect list); this portfolio clusters rather than overwrites them. Feature admission test and quantitative budgets in blueprint; user value validation unavailable.

## Efekt vizyonu ek kararı — 2026-12-13

Kullanıcı onaylı [Luma Effect Engine vizyonu](LUMA_EFFECT_ENGINE_VISION.md) efekt kapsamı için iki eşit hedefi (ESP32 / ESP32-C3) ve tek katalog ilkesini belirler. F03/F05/F12/F16/F22/F26/F27/F29/F32/F34/F35/F39/F46 ile eşleştirilmiştir; P0/P1/P2 kapıları korunur. Composer P1 koşullu, Effect Studio F27 P2; 100 aday sayısı sürüm koşulu değildir. A02/A21/A22/A25 ve E01–E11 her iki hedefte doğrulanmadan ortak destek iddiası yok. Klasik ESP32 donanım sınırları C3'e kopyalanmaz. Mevcut F-ID'ler ve skorlar tarihsel kayıt olarak değişmeden kalır.
