# Luma

ESP32 tabanlı, WS2812B adreslenebilir LED kontrol projesi.

## Araştırma arşivi

[Research index](research/README.md) — WLED kaynak kodu, donanım, güvenlik, özel efektler ve Luma tasarım çıkarımları.

Bu depo başlangıçta araştırma ve tasarım notlarını içerir; üretim firmware'i henüz oluşturulmamıştır. WLED referans projesidir; Luma'nın bağımsız mimari veya fork kararı ayrıca belirlenecektir.

## Current hardware scope
HW-394 / ESP32-D0WD-V3 rev3.1 / 4 MiB flash / no required PSRAM / WS2812B 1D strip only / INMP441. [Binding baseline](docs/research/HW394_BASELINE.md) · [92-topic crosswalk](docs/research/HW394_RESEARCH_CROSSWALK.md). Matrix/2D/3D and replacement MCU out of scope. Research and design only; target qualification NOT RUN.

## Efekt motoru vizyonu

[Luma Effect Engine / Composer / Signature / Effect Studio](docs/research/LUMA_EFFECT_ENGINE_VISION.md) — kullanıcı onaylı efekt yönü, ESP32 ve ESP32-C3 eşit destek, 1D WS2812B ve INMP441, 100 efekt aday hedefi ve çift hedef kabul kapıları. Önceki tek kart kapsamı efektler için güncel değildir; geniş donanım uyarlaması ayrı yürütülür. Tasarım, henüz firmware değil.
