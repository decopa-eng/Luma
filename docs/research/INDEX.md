# Luma — WLED araştırma arşivi

Tarih: 2026-12-12. Hedef: ESP32 + WS2812B tabanlı Luma projesinin araştırma ve tasarım referansı.

| Belge | Kapsam |
|---|---|
| [01 — WLED genel değerlendirme](01-wled-overview.md) | Sürümler, ekosistem, geliştirme ve lisans |
| [02 — Kaynak mimarisi](02-wled-source-architecture.md) | Başlangıç, render, segmentler, bellek, API, kalıcılık |
| [03 — Güvenlik ve hata denetimi](03-wled-security-reliability.md) | Kaynak bulguları, düzeltme yaklaşımı ve testler |
| [04 — Efekt ve usermod](04-wled-effects-usermods.md) | Kayıt, metadata, efekt belleği, örnekler, build |
| [05 — Donanım](05-wled-hardware.md) | MCU, GPIO, sürücü, LED tipleri, güç, bellek ve FPS |
| [06 — Luma çıkarımları](06-luma-design-directions.md) | Önerilen mimari, öncelikler, karar ve test kapıları |
| [07 — İlişkili GitHub projeleri](07-wled-related-projects.md) | Resmî WLED deposu dışında incelenen 11 proje; özgün rapor içeriği korunmuştur |

| [08–17 — Firmware, mimari ve performans](08-17-firmware-architecture-performance.md) | Firmware, mimari ve performans; kaynak temelli rapor, ürün doğrulaması ayrı |
| [18–27 — Renk bilimi ve efekt motoru](18-27-effects-color-rendering.md) | Renk bilimi ve efekt motoru; kaynak temelli rapor, ürün doğrulaması ayrı |
| [28–37 — UI/UX ve web](28-37-ui-ux-web-application.md) | UI/UX ve web; kaynak temelli rapor, ürün doğrulaması ayrı |
| [38–47 — Ağ ve otomasyon](38-47-network-automation-integrations.md) | Ağ ve otomasyon; kaynak temelli rapor, ürün doğrulaması ayrı |
| [48–57 — Elektronik ve donanım](48-57-hardware-electronics.md) | Elektronik ve donanım; kaynak temelli rapor, ürün doğrulaması ayrı |
| [58–67 — Güvenlik ve kalite](58-67-security-reliability-quality.md) | Güvenlik ve kalite; kaynak temelli rapor, ürün doğrulaması ayrı |
| [68–75 — Ürün stratejisi ve inovasyon](68-75-product-strategy-innovation.md) | Ürün stratejisi ve inovasyon; kaynak temelli rapor, ürün doğrulaması ayrı |
| [76 — Eleştirel çapraz teknik denetim](76-independent-technical-audit.md) | Eleştirel çapraz teknik denetim; kaynak temelli rapor, ürün doğrulaması ayrı |
| [77 — Koşullu nihai tasarım baseline](77-LUMA-MASTER-BLUEPRINT.md) | Koşullu nihai tasarım baseline; kaynak temelli rapor, ürün doğrulaması ayrı |
| [78–92 — INMP441 I2S DSP](78-92-inmp441-i2s-dsp-audio-reactive.md) | INMP441 I2S DSP; kaynak temelli rapor, ürün doğrulaması ayrı |

## Güncel bağlayıcı tasarım — HW-394 Rev4
- [HW-394 ana tasarım ve yeniden bütçeleme](HW394_BASELINE.md)
- [01–92 uyarlama matrisi](HW394_RESEARCH_CROSSWALK.md)
- [Donanım profili JSON](HW394_PROFILE.json)
- [4MiB bölümleme taslağı CSV](HW394_PARTITIONS_CANDIDATE.csv)
- [Statik tasarım denetim kaydı](HW394_DESIGN_CHECKS.md)

Kullanıcı kapsamı: gerçek HW-394 ESP32-D0WD-V3 rev3.1, 4MiB flash, PSRAM bağımlılığı yok, WS2812B yalnız 1D şerit, INMP441 P0 opt-in. S3 ve matrix/2D/3D artık hedef değil. Tarihsel 01–92 raporları kanıt olarak korunur, çelişen önerilerde yeni baseline geçerli. 77 eski sürümü sabit Git commit'te erişilebilir. Tüm hedef/ürün testleri NOT RUN.

## Sentez kayıtları
- [Özellik kararları](FEATURE_DECISIONS.md)
- [Riskler](RISK_REGISTER.md)
- [Kabul kriterleri](ACCEPTANCE_CRITERIA.md)
- [Geliştirme yol haritası](DEVELOPMENT_ROADMAP.md)

**Durum (2026-12-12):** 01–92 konu numaralarının dosya kapsamı tamamlandı; 68–77 yeni kaynak temelli sentez ve koşullu tasarım. Tüm uzman raporları korunmuştur. 76 bağımsız insan denetimi değildir; 77 üretim onayı değildir. Fiziksel/deneysel yeterlilik, SDK build, gerçek güvenlik ve ürün karşılaştırmaları NOT RUN. 01–07 erken arşiv sınırları aşağıda korunur; sonraki raporların kendi kanıt/kapanış bölümleri geçerlidir.

## Kanıt ve kapsam
- Birincil referans: [WLED v16.0.1](https://github.com/wled/WLED/tree/v16.0.1); ayrıca ilgili main dosyaları incelendi. Main hareketli bir ref'tir; farklı incelemelerde farklı snapshot'lar alınmış olabilir.
- Bu belgeler erişilebilir sohbet raporlarının teknik içeriğinin yeniden düzenlenmiş Markdown arşividir; sohbetlerin kelimesi kelimesine dökümü veya bütün ham araç çıktıları değildir. İnteraktif arayüzler formül, tablo ve açıklama olarak aktarılmıştır.
- Kaynak düzeyinde inceleme yapılmıştır; derleme, cihaz testi, dinamik fuzzing, elektrik ölçümü, exploit doğrulaması veya bağımlılıkların eksiksiz denetimi yapılmamıştır.
- Öneriler Luma'da uygulanmış özellikler değildir. Başka sohbetlerin tam metinlerine erişim yoktur; mevcut ayrı ekosistem raporu korunmuştur. Sayısal sınırlar sürüme/derlemeye özgüdür; lisanslar ve CVE iddiaları bağımsız olarak teyit edilmelidir.

## Güncel efekt ürün vizyonu — 2026-12-13
- [Luma Effect Engine, Composer, Signature ve Effect Studio](LUMA_EFFECT_ENGINE_VISION.md): 18–27 sentezi; ESP32 ve ESP32-C3 eşit hedef, ortak katalog ve kabul kapıları. Tarihsel araştırma korunur. Bu kayıt efekt kapsamındaki tek MCU varsayımını geçersiz kılar; genel 01–92 çift hedef uyarlaması ayrı iş akışıdır.
