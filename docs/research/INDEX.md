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
| [İlişkili GitHub projeleri — ayrı araştırma](WLED_GitHub_Derin_Arastirma_2026-12-12.md) | Önceden depoya eklenmiş 11 proje raporu; özgün dosya değiştirilmedi |

## Kanıt ve kapsam
- Birincil referans: [WLED v16.0.1](https://github.com/wled/WLED/tree/v16.0.1); ayrıca ilgili main dosyaları incelendi. Main hareketli bir ref'tir; farklı incelemelerde farklı snapshot'lar alınmış olabilir.
- Bu belgeler erişilebilir sohbet raporlarının teknik içeriğinin yeniden düzenlenmiş Markdown arşividir; sohbetlerin kelimesi kelimesine dökümü veya bütün ham araç çıktıları değildir. İnteraktif arayüzler formül, tablo ve açıklama olarak aktarılmıştır.
- Kaynak düzeyinde inceleme yapılmıştır; derleme, cihaz testi, dinamik fuzzing, elektrik ölçümü, exploit doğrulaması veya bağımlılıkların eksiksiz denetimi yapılmamıştır.
- Öneriler Luma'da uygulanmış özellikler değildir. Başka sohbetlerin tam metinlerine erişim yoktur; mevcut ayrı ekosistem raporu korunmuştur. Sayısal sınırlar sürüme/derlemeye özgüdür; lisanslar ve CVE iddiaları bağımsız olarak teyit edilmelidir.
