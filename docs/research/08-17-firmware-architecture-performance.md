# 08–17 — Luma firmware mimarisi ve performans araştırması

Tarih: 2026-12-12. Durum: kaynak doğrulamalı tasarım girdisi; **donanım benchmark'ı, üretim onayı veya uygulanmış özellik değildir**. Kapsam: ESP32 (klasik) ve ESP32-S3, WS2812B RGB öncelikli; RGBW ayrı format senaryosu. Bu belge önceki 01–07 araştırmalarının tamamlayıcısıdır. Diğer dosyalara veya INDEX'e değişiklik yapılmaz.

## 1. Karar özeti ve kanıt standardı

Öneri: bağımsız ESP-IDF C/C++ firmware, bir çıkışlı RMT MVP; S3'te DMA destekli RMT seçeneğini, klasik ESP32'de non-DMA RMT ve SPI DMA alternatifini aynı donanımda ölç. Başlangıçta tek render/output sahibi, sabit boyutlu havuzlar, typed komutlar, sürüm kontrollü durum, monotonic frame clock, güvenli açılış. İkinci göreve ayrılan output pipeline, çoklu çıkış, LCD_CAM ve PSRAM optimizasyonu ancak ölçüm gerektiriyorsa eklenmeli. S3 N16R8 referans geliştirme profili öneridir; gerçek kart/modül henüz doğrulanmadı. 8 çıkış RMT ile S3'te doğrudan gerçekleştirilemez. Hiçbir kütüphaneye mutlak hız üstünlüğü atfedilmez.

Kanıt sınıfları: K = sabit commit üzerinden incelenen kaynak; D = resmi sürümlü doküman; I = issue/PR bildirimi, bağımsız reproduksiyon değil; H = teorik hesap; T = tasarım önerisi/hipotez; M = Luma üzerinde ölçüm (bu belgede yok). K kaynaklarının seçilen fonksiyonları incelendi; tüm bağımlılık ağacı ve her satır audit edilmedi. 'Bilinmiyor' sayısal veri olmadığını ifade eder. Sürüm/commit bilgisi performans sonucu değildir.

### Mevcut arşiv ile ilişki

| Belge | Blob SHA | Luma'ya aktarılan tasarım konusu |
|---|---|---|
| 01 | 2b283f0bf7de96bd107e090ebf3589dcdf986281 | WLED özellikleri/sürüm ve lisans sınırı |
| 02 | cddbee7b6da8900e5b1c11a9d472eb6ef8418785 | Kooperatif loop, segment, bus, realtime ownership |
| 03 | 9c7fbd387971ee77fdf73993336609e89da1f192 | Auth, persistence, allocation ve recovery riskleri |
| 04 | 540dff39ca2d5d734a68149f97ee938be6cd0f6c | Registry, stable effect ID, per-segment state |
| 05 | 996ef391c918f036d14e843a1102c87354fd17d0 | SoC/pin/bus kısıtları, donanım ve elektrik |
| 06 | 384ba3f106c6f570335534ad778e8a4b4ac767a7 | MVP sınırı, yerel kontrol, diagnostics |
| 07 | 8fe770210394526ab2d588c1865a544ac2c881c7 | Fork ve dış uygulama ekosistemi |
| INDEX | f98f8d8bb3c9ecb1086ccacf5a755ea5f806c8e3 | Arşiv kapsamı ve doğrulama sınırları |

Dosyalar GitHub'dan yeniden çekildi; yukarıdaki SHA'lar blob kimlikleridir, commit değildir. Bu çalışmada görülebilen içerik bölümleri ve önceki arşiv sonuçları kullanıldı; önceki tüm ham araştırma çıktıları ve sohbet raporunun tam metni erişilebilir değildi. Önceki CVE, yıldız sayısı, sürüm güncelliği gibi iddialar otomatik olarak doğrulanmış kabul edilmez.

## 2. Düzeltme kaydı

| Hatalı/genelleyici ifade | Doğru yaklaşım |
|---|---|
| 1000 RGBW LED tek/çift tampon 8000/16000 B | 4000/8000 B; 1000 RGB 3000/6000 B; RGBX dahili format 4000/8000 B, wire RGB yine 24 bit |
| Belleği FPS ile çarparak kapasite bulmak | Kapasite bayt; bant genişliği B/s = frame bytes × FPS; encoded/staging ayrı |
| 1000 toplam LED 8 hatta 2400 FPS | 125 LED/hat, 30 µs/RGB LED + 300 µs reset ile 246.9 FPS; 1000 LED/hat 33.0 FPS |
| RMT sembolü 16 bit | 32 bit word; iki duration/level çifti, duration alanları 15 bit |
| S3 8 bağımsız TX RMT ve her kanalda garanti DMA | 4 TX + 4 RX aday; DMA/peripheral allocation, RAM blokları ve driver sınırlaması ayrıca |
| ESP32-S3 I2S = klasik I2S LCD | S3 LCD_CAM ayrı periferal; klasik ESP32 I2S LCD mode; PARLIO bu iki hedefte yok (IDF 5.4.1 caps) |
| PSRAM her DMA için serbest veya hiçbir DMA için mümkün değil | Klasik internal DMA şartı; S3 GDMA external memory donanım yeteneği var, SDK/backend/cache/alignment kısıtları belirler |
| FreeRTOS SMP ilk IDF 6 ile geldi | ESP-IDF 5.x IDF FreeRTOS SMP, önceki çift çekirdek IDF FreeRTOS sürümleri de var; sürüm semantiğine bak |
| Adafruit ESP32 bit-bang | İncelenen esp.c Arduino 3.x RMT, legacy RMT yolu da var |
| ESP-IDF her zaman hızlı; led_strip en hızlı | Aynı SoC/sürücü/flags üzerinde benchmark gerektirir |
| WLED tek görevli | Uygulama loop kooperatif; ağ, RTOS, IRQ ve platform işleri ayrıca çalışır |
| Tüm shared data mutex ister | Tek sahiplik, immutable snapshot, queue, atomik/fence veya kısa lock; ISR mutex kullanmaz |
| FastLED tüm LCD backend'leri aynı ve tam-frame boyutu toplam LED × sabit | Backend ve commit ayrımı; max lane, bit cadence, bus width, padding, chunk ve buffer sayısı belirleyici; güncel RGB yolu aşağıda |
| Refresh async her zaman nonblocking | Kuyruk doluluğu ve completion wait ayrıca; led_strip seçilen snapshot'ta wait -1; HAL timeout tasarımı gerekli |

## 3. WLED sabit kaynak, sorunlar ve ihtiyaçlar

Baseline: [v16.0.1 commit 29b389df1c1aaec6ff53aea742d17063b985906c](https://github.com/wled/WLED/commit/29b389df1c1aaec6ff53aea742d17063b985906c), commit zamanı 2026-06-30. [Release kaydı](https://github.com/wled/WLED/releases/tag/v16.0.1) 2026-07-07 18:19:48 UTC yayınını doğruluyor; commit tarihi ayrıdır. GitHub repo metadata EUPL-1.2 doğruladı; dağıtım öncesi [LICENSE](https://github.com/wled/WLED/tree/29b389df1c1aaec6ff53aea742d17063b985906c) ve bundled bağımlılık lisansları kontrol edilmeli. WLED'in tüm özelliklerini taşımak gerekmiyor.

K: [loop 41–247](https://github.com/wled/WLED/blob/29b389df1c1aaec6ff53aea742d17063b985906c/wled00/wled.cpp#L41-L247) usermod, playlist, preset ve strip.service() sıralamasını gösterir; [1318–1390](https://github.com/wled/WLED/blob/29b389df1c1aaec6ff53aea742d17063b985906c/wled00/FX_fcn.cpp#L1318-L1390) segment yürütme, transition, show. Luma için bounded user callbacks, render deadline ve network ayrımı; WLED'in driver abstraction, stable feature discovery, segment mapping fikirleri korunmalı. Kod kopyalama kararı ayrı lisans ADR'si.

Aşağıdaki örnekler GitHub issue sorgusundan alınmıştır. Açık/kapalı bilgisi sorgu anı; tüm issue/PR evreni taranmamıştır. Raporlanan ölçüm M değildir.

| Issue / tarih / durum | Bildirilen ortam ve tekrar üretim | Kök neden güveni | Luma gereksinimi |
|---|---|---|---|
| [5264](https://github.com/wled/WLED/issues/5264) 2026-01-03 açık | 0.15.0 RMT flicker, rapora göre 0.15.3 yüksek öncelikli IRQ düzeltmesi; C3 farklı; portlar arası fark | Bildirenin ölçümü, fix commit bağımsız teyit edilmedi | IRQ latency ve farklı protokol tolerans testi, Wi-Fi/flash stress |
| [5358](https://github.com/wled/WLED/issues/5358) 2026-02-07 açık | ESP32-WROOM, 30 WS2813, GPIO33; I2S 3-step yaklaşık 417 ns T0H, RMT alternatifleri çalışmış | Bildirilen karşılaştırma, gerçek LED revizyonu teyitsiz | Chip-specific timing profili; scope ile T0H/T1H/reset |
| [5924](https://github.com/wled/WLED/issues/5924) 2026-10-21 açık | ESP32 Dig-Quad Ethernet, 16.0.0/16.0.1, 60 s preset UDP sync; bildirilen heap düşüşü ve reboot | Leak mekanizması doğrulanmadı | Per-event heap delta, bounded TX queue, 72 h sync soak |
| [4779](https://github.com/wled/WLED/issues/4779) 2025-07-17 açık | ESP32/S3, 32×32+ 2D, 1D FX, Aurora→Android, büyük segmentte crash | Hata raporu, kesin kök neden yok | Geometry invariant, allocation failure ve transition stress |
| [6023](https://github.com/wled/WLED/issues/6023) 2026-12-02, kapalı 12-03 | ESP32 varyantlarında realloc fallback | [kaynak](https://github.com/wled/WLED/blob/0e1f77a899d7fb02166418708e065ea94afb8c4e/wled00/util.cpp#L893-L919) d_realloc_malloc satır 895–898: realloc sonrası validate ve eski ptr free görülüyor; successful move + validation reject halinde eski ptr invalid olabilir. p_ yolu aynı snapshot'ta farklı; aynı hatayı otomatik varsayma. Fix [PR 6024](https://github.com/wled/WLED/pull/6024) ve merge bee516b220d0f948a0c719dbe9e2a77d9e7aed38 ile doğrulandı | Başarı sonrası eski pointer kullanılmaz; fault injection ve sanitizer |
| [5570](https://github.com/wled/WLED/issues/5570) 2026-05-05 açık | 16.0.0 TM1814, PSU ile erişim yok, USB ile erişim; 0.15.5 çalışmış | Elektrik/firmware ayrımı yapılmadan kök neden bilinmiyor | Brownout, rail ve reset reason birlikte ölç |
| [5931](https://github.com/wled/WLED/issues/5931) 2026-10-23 açık | ESP8266 50 WS2812B, audio, buffer RAM hatası | Luma hedefi değil, leak/fragmentation hipotezi | Fallback, heap watermark, uzun süreli audio testi |
| [5211](https://github.com/wled/WLED/issues/5211) 2025-12-19 açık | iki SM16825 portu, save sonrası flicker | Chip-specific, nedensellik belirsiz | Atomic reconfigure, port ownership |

### PR ve fix doğrulaması (12 Aralık 2026)

| PR | Tarih/durum ve merge | Kanıt ve Luma etkisi |
|---|---|---|
| [6024](https://github.com/wled/WLED/pull/6024/files) | 2026-12-03 main merged [bee516b](https://github.com/wled/WLED/commit/bee516b220d0f948a0c719dbe9e2a77d9e7aed38) | #6023 timeline ve diff doğrulandı; d_realloc_malloc reallocOK bilgisini validation öncesinde kaydediyor, old ptr ancak realloc failure durumunda free; iki fonksiyonda size=0 ayrı. Test: move/in-place/fail/zero/min-heap reject. Stable v16.0.1'den sonraki merge. |
| [5704](https://github.com/wled/WLED/pull/5704) | 2026-11-03 main merged [c827698](https://github.com/wled/WLED/commit/c82769893143b488cbd1f6f12abc13c454f08645) | Changed-files listesi yeni WLEDpixelBus ve RmtHiDriver, bus_wrapper/config, FX, settings değişikliklerini doğruluyor; PR açıklaması paralel ping-pong DMA, ayarlanabilir timing ve bazı durumlarda %30 FPS artışı iddia ediyor (I, bağımsız ölçüm değil). Stable NeoPixelBus mimarisi güncel main için otomatik geçerli değil. Luma: ikinci benchmark baseline olarak bu merge ve sonraki sabit main snapshot, timing profile, bounded DMA staging. |
| [5631](https://github.com/wled/WLED/pull/5631/files) | 2026-05-20 main merged [2d3c8c9](https://github.com/wled/WLED/commit/2d3c8c9920bf97c8545fbee560a6d59c44d3cfe2) | Diff: BFRALLOC_ENFORCE_PSRAM doğrudan SPIRAM-only malloc yerine p_malloc fallback; issue #5629 bağlantısı PR'da. Luma: strict DMA capability ile preferred PSRAM ayrı API; fallback internal reserve tüketimini sınırla. |
| [5691](https://github.com/wled/WLED/pull/5691) | 2026-11-04 closed, merged değil | C3 glitch azaltmak için LED idle wait önerisi; kapalı olması düzeltme garantisi değil; #5435 portu olarak tanımlanmış. |
| [5316](https://github.com/wled/WLED/pull/5316) | 2026-01-24 açıldı, açık | DMX channel bounds düzeltmesi önerisi; Luma kapsamı dışı protokol, ortak typed bounds validation gereksinimi. Diff doğrulanmadı. |

PR 6024 ve 5631 patch'leri doğrudan incelendi; diğerlerinin tüm diff'i veya merge ancestry release bazında henüz doğrulanmadı.

Topluluk kanıtı (I, kontrollü deney değil): [Reddit, 0.15.0 sonrası firmware ile beyaz/flicker](https://www.reddit.com/r/WLED/comments/1ppnori/esp32_controller_breaks_on_firmwares_over_0150/); [Reddit, PSU'ya göre segment flicker](https://www.reddit.com/r/WLED/comments/1naa4dh); [WLED forum, Wi-Fi etkinliğinde analog PWM flicker](https://wled.discourse.group/t/analog-leds-flicker-when-esp32-has-wifi-activity/2576) — analog örnek WS2812B ile aynı kök neden değildir. [WLED release notes](https://github.com/wled/WLED/releases) 0.15.1'de RMT flicker/network yükü gerekçesiyle I2S önceliği bildiriyor. Sonuç: sürüm, IRQ, power, data level, kablo ve Wi-Fi testlerini faktöriyel ayır; forumdan hata yaygınlığı veya kesin kök neden hesaplama.

## 4. Rakip/ekosistem ayrımı

| Aday | Sınıf ve alınabilecek fikir | Maliyet/risk (T) |
|---|---|---|
| [WLED](https://github.com/wled/WLED), [MoonModules](https://github.com/MoonModules/WLED-MM) | Firmware/fork; metadata, efekt, gelişmiş UI/segment | Büyük kapsam, regression yüzeyi, upstream merge ve lisans |
| [ESPHome](https://esphome.io/components/light/) | Declarative device firmware; HA discovery ve YAML | Framework maliyeti; Luma özel render motoru için ölç |
| [Tasmota](https://github.com/arendst/Tasmota) | Firmware; lokal MQTT/kurulum | Genel IoT kapsamı, efekt hedefi farklı |
| [Pixelblaze](https://electromage.com/) | LED controller ürünü; canlı pattern editing, preview | Kapalı kaynak bölümler; benchmark olmadan runtime üstünlüğü yok |
| [ESPixelStick](https://github.com/forkineye/ESPixelStick) | Network pixel receiver firmware; stream ve sync | Lokal effect UX hedefi farklı |
| [xLights](https://xlights.org/), [FPP](https://github.com/FalconChristmas/fpp), [LedFx](https://github.com/LedFx/LedFx) | Harici sequencing/playback/audio host; Luma için DDP ve diğer stream interoperability | ESP32 firmware rakibiyle CPU/RAM doğrudan kıyaslanamaz |

GitHub repository metadata kontrolü (12 Aralık 2026): WLED ve MoonModules EUPL-1.2, Tasmota GPL-3.0; ESPHome NOASSERTION ve ESPixelStick için SPDX alanı yok, bu ikisi için dosya düzeyi lisans doğrulaması gerekli. Rakiplerin güncel release ve kaynak içi CPU/RAM/flash ölçümleri bu turda doğrulanmadı. Ürün sınıfı karşılaştırması bir ön elemedir. Luma hedefi: yerel hızlı UI, güvenli config, p99 frame pacing, kaynak sınırları ve restore; özellik sayısı yarışı değil.

## 5. SoC ve SDK gerçekleri (K/D)

SDK sabit araştırma referansı: [ESP-IDF v5.4.1 / 4c2820d377d1375e787bcef612f0c32c1427d183](https://github.com/espressif/esp-idf/commit/4c2820d377d1375e787bcef612f0c32c1427d183). Bu sürüm üretim için güncel güvenlik önerisi değildir. Üretim seçimi desteklenen patch release ve security advisories değerlendirmesinden sonra yapılır.

| Özellik | ESP32 | ESP32-S3 |
|---|---|---|
| RMT | 8 ortak TX/RX adayı, toplam 8; 64 word/blok | 4 TX + 4 RX, 48 word/blok; TX sync desteği |
| RMT DMA | Yok | SOC_RMT_SUPPORT_DMA=1, driver ve DMA allocation'a bağlı |
| Paralel LCD yolu | I2S LCD mode | LCD_CAM I80/RGB ayrı; normal I2S audio seri çıkışla aynı değil |
| SPI | Genel amaçlı SPI host + DMA; flash bus ayrılır | Genel amaçlı SPI host + GDMA; flash/PSRAM cache bus ayrılır |
| PARLIO | Bu target'ta yok | Bu target'ta yok |
| PSRAM | Board'a bağlı; internal DMA staging; HIMEM > mapped aperture bank switch, sıradan pointer değil | SOC_PSRAM_DMA_CAPABLE ve AHB GDMA PSRAM desteği; DMA descriptor internal, alignment/cache ve backend şart |
| DMA contention | Peripheral-specific | 5 AHB GDMA pair, allocation ortak kaynak |

Kaynak: [ESP32 soc_caps 228–304](https://github.com/espressif/esp-idf/blob/4c2820d377d1375e787bcef612f0c32c1427d183/components/soc/esp32/include/soc/soc_caps.h#L228-L304); [S3 caps 31–58](https://github.com/espressif/esp-idf/blob/4c2820d377d1375e787bcef612f0c32c1427d183/components/soc/esp32s3/include/soc/soc_caps.h#L31-L58), [164–169](https://github.com/espressif/esp-idf/blob/4c2820d377d1375e787bcef612f0c32c1427d183/components/soc/esp32s3/include/soc/soc_caps.h#L164-L169), [275–305](https://github.com/espressif/esp-idf/blob/4c2820d377d1375e787bcef612f0c32c1427d183/components/soc/esp32s3/include/soc/soc_caps.h#L275-L305). Caps maksimum aday sayısıdır; actual DMA, RMT memory, pin ve IRQ tahsisi runtime'da doğrulanır. S3 DMA donanım desteği eski IDF 4.4/5.0 dokümanlarında henüz SDK destekli değildi; [5.4.1 PSRAM](https://docs.espressif.com/projects/esp-idf/en/v5.4.1/esp32s3/api-guides/external-ram.html) kısıtları açıklıyor. Flash cache kapalıyken external RAM erişimi riskli; driver data/symbol/descriptor gereksinimlerini tek tek kontrol et. [ESP32 external RAM](https://docs.espressif.com/projects/esp-idf/en/v5.4.1/esp32/api-guides/external-ram.html), [HIMEM](https://docs.espressif.com/projects/esp-idf/en/v5.4.1/esp32/api-reference/system/himem.html), [LCD FAQ](https://docs.espressif.com/projects/esp-faq/en/latest/software-framework/peripherals/lcd.html), [RMT FAQ](https://docs.espressif.com/projects/esp-faq/en/latest/software-framework/peripherals/rmt.html).

RMT: 10 MHz resolution örneğinde tick 100 ns; 1.25 µs bit periyodu tam tick karşılığı değildir. T0H/T0L/T1H/T1L ayrı profile, toplam period ve tolerans ölçümü şart. Klasik RMT ISR refill gecikirse yanlış pulse; S3 DMA ISR sıklığını azaltabilir ama gerçek bus/encoder latency ölçülmeli. RMT [ESP32](https://docs.espressif.com/projects/esp-idf/en/v5.4.1/esp32/api-reference/peripherals/rmt.html) / [S3](https://docs.espressif.com/projects/esp-idf/en/v5.4.1/esp32s3/api-reference/peripherals/rmt.html) payload completion'a kadar immutable; encoder cache-safe yolunun çağırdığı tüm kod/veri IRAM/internal olmalı. ISR'de log, malloc veya blocking API yok. SPI bit expansion (3 bit/WS bit, nominal 2.4 MHz) 0=100, 1=110 örneği; 417/833 ns high, her revizyona uygun değil; CS'siz LED data hattına başka SPI transaction gitmemeli. SPI host'u dedicated ayır. Bit-bang Wi-Fi etkin MVP için önerilmez.

## 6. LED kütüphanesi kaynak karşılaştırması

Sabit snapshot'lar (K): FastLED aa58b0e62b7b8a6ae484c2b72ac3c8f4c3b1eb33 (2026-12-11), NeoPixelBus 882b804205f537b12788978c1abb7cd50fefffd4 (2026-02-16), Adafruit 3a8bb927cfe1106f7c66856b18a5fbd7fedffa45 (2026-12-10), Espressif extra components 6e8245736dc39758e738a8ec21d4ea8b94f50d99 (2026-12-11). HEAD snapshot sabitlenmiş olsa da bir released component/SDK compatibility garantisi değildir.

| Backend | API/ownership ve RAM | CPU/latency risk | Lisans/bakım |
|---|---|---|---|
| ESP-IDF native RMT | rmt_transmit queue + encoder; caller payload immutable; completion fence; DMA S3 | Classic IRQ refill, S3 DMA; HAL finite timeout mümkün; CPU/flash ölçülmedi | IDF Apache-2.0 genel, dosya lisanslarını kontrol; düşük abstraction ihtiyacı |
| Espressif led_strip RMT | pixel_buf N×C; refresh, refresh_async, refresh_async_done, atomic trans_state; wait_all_done(-1) | blocking completion; encoder CPU ve RMT SRAM; finite wait için native HAL değerlendirilir | Component lisansı ve IDF compatibility manifest pinlenmeli |
| Espressif led_strip SPI | encoded buffer; DMA internal zorunlu bu implementation'da; async submit/completion; owns host | encode maliyeti, dedicated bus; finite SPI timeout | Aynı component; resource conflict testi |
| Adafruit NeoPixel | Arduino 3.x global show mutex, static expanded rmt_data_t buffer; rmtWrite WAIT_FOR_EVER; legacy RMT translator | Show seri, allocation on resize; 4 byte symbol ×8 ×N×C = 96N RGB /128N RGBW B expanded (H, Arduino3 path) | LGPL-3.0 genel bildirimi; exact lisans verify; Arduino API bağımlılığı |
| NeoPixelBus legacy RMT | editing/sending buffer swap, optional consistency copy, IsReadyToUpdate | IRQ refill, previous completion wait; IDF4 legacy API; IDF5 uyumu release bazında | LGPL-3.0 genel bildirimi, doğrula; geniş backend seçenekleri |
| FastLED LCD RGB | 16-bit parallel bitplanes, double frame, scratch copy, busy frame drop; PSRAM requested | encode+DMA; blank/reset/gap scope testi; current source legacy I80 files disabled | MIT genel bildirimi, doğrula; çok backend ve API değişimi |
| FastLED RMT/I2S ve NeoPixelBus I2S | alternatifler mevcut; güncel tüm paths ayrıntılı doğrulanmadı | CPU, buffer sizing, IRQ refill backend'e göre değişir | P1 benchmark, şimdilik MVP dependency değil |

Kaynaklar: [led_strip RMT L40–151](https://github.com/espressif/idf-extra-components/blob/6e8245736dc39758e738a8ec21d4ea8b94f50d99/led_strip/src/led_strip_rmt_dev.c#L40-L151), [SPI L40–55](https://github.com/espressif/idf-extra-components/blob/6e8245736dc39758e738a8ec21d4ea8b94f50d99/led_strip/src/led_strip_spi_dev.c#L40-L55), [SPI L133–243](https://github.com/espressif/idf-extra-components/blob/6e8245736dc39758e738a8ec21d4ea8b94f50d99/led_strip/src/led_strip_spi_dev.c#L133-L243), [Adafruit esp.c L38–127](https://github.com/adafruit/Adafruit_NeoPixel/blob/3a8bb927cfe1106f7c66856b18a5fbd7fedffa45/esp.c#L38-L127), [legacy L164–250](https://github.com/adafruit/Adafruit_NeoPixel/blob/3a8bb927cfe1106f7c66856b18a5fbd7fedffa45/esp.c#L164-L250), [NeoPixelBus L595–688](https://github.com/Makuna/NeoPixelBus/blob/882b804205f537b12788978c1abb7cd50fefffd4/src/internal/methods/NeoEsp32RmtMethod.h#L595-L688).

### FastLED: önceki LCD formülünün kaynakla düzeltilmesi
[FastLED RGB LCD L210–365](https://github.com/FastLED/FastLED/blob/aa58b0e62b7b8a6ae484c2b72ac3c8f4c3b1eb33/src/platforms/esp/32/drivers/lcd_cam/channel_driver_lcd_rgb.cpp.hpp#L210-L365), [scratch/encoding L367–450](https://github.com/FastLED/FastLED/blob/aa58b0e62b7b8a6ae484c2b72ac3c8f4c3b1eb33/src/platforms/esp/32/drivers/lcd_cam/channel_driver_lcd_rgb.cpp.hpp#L367-L450). Bu snapshot'ta legacy I80 files .disabled uzantılı; eski README/release notundan aktif backend çıkarımı yapılmamalı. RGB LCD yolunda L=max lane RGB pixel sayısı, k=aktif lane, w=min(L,42), h=ceil(L/w), 96 samples/LED (24 bit ×4), 16-bit sample. Bir frame buffer=192wh bayt, double=384wh, scratch=3kL. Örnek 1000 toplam LED, 8×125: w=42, h=3, wh=126; double DMA framebuffer 48,384 B + scratch 3,000 B (render ve diğer driver maliyetleri hariç). 1000 tek lane w=42 h=24: double 387,072 B + scratch 3,000 B. Bu yol RGB'ye özel; RGBW hesabı başka backend'de doğrulanmadan uygulanmaz. Padding/blank fiziksel timing'i etkiler; exact wire FPS ölçülür. PSRAM requested true, gerçek allocation fallback ve peripheral DMA ayrıntısı ayrıca doğrulanmalı. Genel packed bitplane modelinde W byte/sample, q samples/bit, b bits/pixel, longest L için WqbL tek frame; chunked staging D buffers × Wqb × chunk_pixels; descriptor, alignment ve reset ek. Bu genel model ilgili kütüphane chunking implementasyonunun doğrulanması değildir.

### Performans ve bakım karar tablosu
| Aday | CPU/RAM/flash/gecikme/FPS | Kararlılık ve güvenlik | Geliştirme/bakım (T) |
|---|---|---|---|
| native RMT | CPU/flash/latency bilinmiyor; raw buffers 2NC; encoder staging ayrıca; FPS wire bound | allocation, cache/IRQ ve timeout test | orta, SDK API'ye yakın |
| led_strip | CPU/flash bilinmiyor; own pixel buffer; SPI 3×raw model | async wait timeout ve bus ownership audit | düşük başlangıç, orta integration |
| NeoPixelBus | CPU/flash bilinmiyor; iki raw buffer yolu; gerçek submit süresi bilinmiyor | legacy IRQ, driver/swap semantics | Arduino/IDF uyum maliyeti |
| Adafruit | CPU/flash bilinmiyor; expanded memory yukarıda; blocking | global mutex ve sınırsız wait | basit demo, pipeline için zayıf aday |
| FastLED | CPU/flash bilinmiyor; RGB LCD kesin formül yukarıda; wire bound | backend ve pin/PSRAM/IRQ çeşitliliği, regression | efekt araçları güçlü; output bağımlılığı karmaşık |

GitHub repository metadata: FastLED MIT, NeoPixelBus LGPL-3.0, Adafruit NeoPixel LGPL-3.0. Bunlar proje genelindeki SPDX etiketleridir, her dosya ve bağımlılık için lisans denetimi yerine geçmez. Espressif component manifest'i ayrıca kontrol edilmeli.

Hiçbir CPU yüzdesi, FPS benchmark sonucu, binary boyutu veya hata oranı uydurulmadı. Güvenlik değerlendirmesi API/resource ownership riskidir, tam güvenlik denetimi değil.

## 7. Framework, build ve bağımlılıklar

| Seçim | Avantaj | Bedel | Karar |
|---|---|---|---|
| Native ESP-IDF | sdkconfig, driver/HAL, partition ve FreeRTOS kontrolü | CMake, SDK lifecycle bilgisi | P0 öneri |
| Arduino-ESP32 | hızlı prototip, kütüphane ekosistemi | core/SDK coupling, heap ve wrapper davranışı ölçülmeli | benchmark referansı |
| PlatformIO/pioarduino | çoklu board build orchestration | platform package pin ve upstream uyumu | WLED baseline; Luma zorunlu değil |
| Arduino as IDF component | seçili Arduino API + IDF | uyumlu sürüm eşleşmesi, ek binary ve bakım | ancak somut ihtiyaç |

SDK destek takvimini kontrol et; exact release, toolchain, components lock, board revision ve sdkconfig.defaults sürümle. IDF CMake component'leri: app, state, renderer, pixel_hal, persistence, transport, diagnostics. Public headers dar, internal dependencies tek yönlü. C++ RAII ve move-only ownership; exception/RTTI kapatma ancak kod uyumu ve map analizi ile; integer overflow guard, checked conversion. No per-frame allocation/log. Host build ve CI: unit, ASan/UBSan, static analysis, dependency license/SBOM, secret scan, per-board compile, size delta ve HIL gate. ESP-IDF [build system](https://docs.espressif.com/projects/esp-idf/en/v5.4.1/esp32/api-guides/build-system.html). -Os baseline, -O2/-O3/LTO A/B aynı kaynak; p99 render, size, stack/IRAM, correctness kıyasla. LTO/debug symbol/IRAM attribution kontrol. idf.py size, size-components, size-files ve map dosyası arşivle. Üretim flags bu araştırmada denenmedi.

Flash örnek **plan** (MiB, 1 MiB=1048576 B), gerçek partition offsets/align/bootloader sınırı doğrulanmalı:
| Flash | bootloader/partition/config/NVS/otadata vb. rezerv | OTA A | OTA B | assets/diagnostics alanı | toplam |
|---|---:|---:|---:|---:|---:|
| 4 | 0.25 | 1.5 | 1.5 | 0.75 | 4 |
| 8 | 0.5 | 3 | 3 | 1.5 | 8 |
| 16 | 0.5 | 5 | 5 | 5.5 | 16 |

App image her slotun en fazla %80–85'i hedef (T); signed image overhead dahil. Bu tablo flash haritası değildir; partition CSV alignment (app 64 KiB) ve OTA rollback state IDF ile doğrulanmalı. 4 MiB profile sığmazsa güvenliği kaldırma: feature/asset azalt veya larger flash zorunlu kıl. [Partition guide](https://docs.espressif.com/projects/esp-idf/en/v5.4.1/esp32/api-guides/partition-tables.html), [OTA](https://docs.espressif.com/projects/esp-idf/en/v5.4.1/esp32/api-reference/system/ota.html). Secure Boot/flash encryption manufacturing provisioning ve recovery ayrı ADR; irreversible eFuse işlemi yapılmadı.

## 8. FreeRTOS, state ve output pipeline

MVP iki uygulama görev sınıfı: scene/render+output tek owner, control/network worker. Network stack IDF kendi görevlerini yönetir; core 0 daima ağ, core 1 daima boş varsayılmaz. Önce unpinned/pinned A/B; Wi-Fi ve system priorities sdkconfig ve runtime trace ile kontrol. ISR allocation core init eden task'ın core'una göre olabilir; teardown aynı core kısıtını driver docs ile doğrula. [IDF FreeRTOS](https://docs.espressif.com/projects/esp-idf/en/v5.4.1/esp32/api-reference/system/freertos_idf.html), [interrupt allocation](https://docs.espressif.com/projects/esp-idf/en/v5.4.1/esp32/api-reference/system/intr_alloc.html), [watchdogs](https://docs.espressif.com/projects/esp-idf/en/v5.4.1/esp32/api-reference/system/wdts.html).

| Görev (T başlangıç) | Priority (0–24 config varsayımı) | Stack byte | Affinity ve iş |
|---|---:|---:|---|
| Render/output owner | 8 | 6144 | Core 1 adayı; scene state, frame, RMT completion |
| Control worker | 5 | 6144 | unpinned veya core 0 ölç; parser, bounded commands, revision |
| Persistence (P1 ayrı) | 3 | 4096 | low-priority, write coalescing, render'a flash operation notice |
| Output worker (P1 gerekirse) | 9 | 4096 | tek driver owner; completion notification, no rendering |
| Diagnostics (P1 gerekirse) | 2 | 3072 | counters snapshots, no secret |

Stack değerleri ölçüm değil; ESP-IDF task create stack parametresi byte, vanilla FreeRTOS sıklıkla word. Watermark API'nin hedef SDK birimini kontrol et; %25+ güvenlik payı hedef. Stack IRAM/internal planla, watchdog'a gerçek ilerleme bildir; watchdog feed ile deadlock gizleme. Mutex priority inheritance varsa bile uzun lock ve I/O altında lock yasak. Multi-core critical section spinlock kısa; volatile tek başına synchronization değil. Queue: state update 16×64 B örnek, network coalescing last-write-wins yalnız slider/brightness gibi idempotent komutlar; persist/OTA/admin sıra ve ack ayrı, drop edilmez (busy response). ISR task notification/event, bounded queue; priority inversion test. Frame mailboxes en fazla bir READY, latest-wins; DDP external owner lease/timeout, stale seq drop, local control arbitration açık.

Data flow:
HTTP/WS/MQTT/UDP -> auth + size/rate validation -> typed command -> owner apply at frame boundary -> monotonic revision -> immutable snapshot -> effect -> composite/brightness/current cap/color order -> output submit -> driver completion -> latch estimate -> diagnostics. Network ack accepted ile applied ayrı; output ack fiziksel ışığın doğrulandığı anlamına gelmez. Config write asynchronous validated transaction: temp/write/flush/readback/rename veya versioned records + checksum, restore last known good; power-cut test. OTA sırasında output pause/hold-last veya safe black policy; flash cache riskli non-DMA path'te active streaming durdurulur. BT gerekiyorsa coexistence ayrı benchmark, MVP kapalı.

Buffer state:
FREE -> RENDERING (yalnız renderer) -> READY (release publish) -> IN_FLIGHT (output owner acquire; immutable) -> FREE (completion + fence). READY replacement yalnız READY ise; IN_FLIGHT overwrite/free yasak. Timeout -> QUARANTINED -> stop/drain/reinitialize -> completion kesinleşince FREE, değilse safe reboot; reset sırasında DMA çalışıyorsa bellek serbest bırakılmaz. Double buffer ile bir in-flight bir render/ready; üçüncü buffer sadece ölçülen overlap/backpressure ihtiyacında. Driver kendi kopyasını alıyorsa fence kopya completion, fiziksel TX completion ayrıca tracked. Config generation ve frame sequence her submit'te; pin/bus change drain ile atomik; error rollback.

Frame scheduler: esp_timer_get_time monotonic µs, absolute deadline next += period, gecikmede missed deadlines say ve en yakın gelecekteki deadline'a atla; burst catch-up yok. dt clamp veya fixed timestep accumulator bounded, wall clock/NTP jump render fazını değiştirmez. Render FPS, submitted FPS, TX completion FPS, fiziksel latch FPS ayrı. E2E = arrival→accepted→applied→render done→submit→TX end+reset; logic analyzer/test pixel optik sensörü ile latch doğrulaması. Serial pipeline R+T <= period; overlap ideal max(R,T) <= period, fill/copy/IRQ margin ayrıca. 60 FPS 16.67 ms, 30 FPS 33.33 ms. 1000 RGB tek lane 30.3 ms wire: 30 FPS serial modelde ~3.03 ms render margin; 60 FPS imkansız. 4 eşit lane 7.8 ms wire, 60 FPS serial ~8.87 ms render+overhead. 4096 RGB 8 lane 15.66 ms wire: 60 FPS serial ~1.01 ms margin, overlap gerekebilir; driver lane feasibility ayrı.

## 9. Fiziksel FPS ve bellek bütçeleri

H: nominal 800 kbit/s, 1.25 µs/bit, RGB 24 bit, RGBW 32 bit, reset low 300 µs plan varsayımı. WS2812B RGB, RGBW SK6812 vb ayrı part. Eski datasheet reset >50 µs, bazı yeni revizyonlar >280 µs bildirir; kesin pulse limits ve reset satın alınan lotun datasheet'iyle doğrulanmalı. [Worldsemi ürün sitesi](https://www.world-semi.com/), [Espressif RMT LED example](https://github.com/espressif/esp-idf/tree/v5.4.1/examples/peripherals/rmt/led_strip). İki üretici datasheet kopyasının 3. sayfası hem metin hem sayfa görüntüsü üzerinden kontrol edildi (D): [eski WS2812B, Adafruit mirror](https://cdn-shop.adafruit.com/datasheets/WS2812B.pdf#page=3) ve [V5/W V6.0, TME mirror](https://www.tme.eu/Document/83abb3faee82fb745a9fc1c574c0a8a3/WS2812B-V5W%20Datasheet_V6.0_EN.pdf#page=3). 300 µs ölçülmüş uygunluk değil.

| Veri sayfası | T0H ns | T0L ns | T1H ns | T1L ns | Reset | VIH min |
|---|---:|---:|---:|---:|---|---|
| Eski WS2812B | 250–550 | 700–1000 | 650–950 | 300–600 | >50 µs | 0.7 VDD |
| V5/W V6.0 | 220–380 | 580–1000 | 580–1000 | 580–1000 | >280 µs | 0.63 VDD |

Önemli: iki datasheet'in T1L kesişimi yalnız 580–600 ns; 3-step SPI 110 kodu yaklaşık 417 ns low ile V5/W dokümanına uymaz. 4-step 1100 (625/625 ns) eski T1H min 650 ns, eski T1L max 600 ns ile uyuşmaz. RMT 20 MHz tick 50 ns ve nominal 1.25 µs örnek 0=350/900 ns, 1=650/600 ns her iki tablonun sınırında; tolerans marjı yetersiz olduğundan tek evrensel profil ilan etme. Ayrı profil + gerçek lot scope ölçümü. V5/W 5 V için VIH 3.15 V, eski 3.5 V; 3.3 V doğrudan çıkış için garanti/marj yok, uygun level shifting. V5/W modelindeki PWM scan 2 kHz wire frame rate ile karıştırılmaz. Manufacturer [V6.1 PDF](https://www.world-semi.com/web/userfiles/productfile/WS2812B_V5WDatasheet_V6.1_EN.pdf) tam sayfa erişimi başarısız; V6.0 mirror esas. [2017 Adafruit revision report](https://blog.adafruit.com/2017/05/03/psa-the-ws2812b-rgb-led-has-been-revised-will-require-code-tweak/) reset değişimini ayrıca bildiriyor. Tüm üretim revizyonları/lotları doğrulanmış değil. Formula T_us=ceil(N/k)×b×1.25+300; FPS=1e6/T. Gerçek asimetrik dağılımda max(N_i). Eşzamanlı başlangıç varsayımı; ardışık transferde süreler toplanır. Gösterilen RGB / RGBW FPS ceiling; render ve driver maliyeti hariç.

| Toplam N | 1 hat RGB / RGBW | 4 hat RGB / RGBW | 8 hat RGB / RGBW |
|---:|---:|---:|---:|
| 300 | 107.5 / 81.3 | 392.2 / 303.0 | 694.4 / 549.5 |
| 1000 | 33.0 / 24.8 | 128.2 / 97.1 | 246.9 / 188.7 |
| 2000 | 16.6 / 12.5 | 65.4 / 49.3 | 128.2 / 97.1 |
| 4096 | 8.1 / 6.1 | 32.2 / 24.2 | 63.9 / 48.1 |

Bu tablo tüm SoC'lerde fiziksel 8 lane destek iddiası değildir. Classic ESP32 8 RMT TX teorik aday ama IRQ/memory/pin allocation test; S3 4 RMT TX; S3 8 lane LCD only after proof. Tek hat 300 RGB yaklaşık 107.5 FPS, 1000 RGB 33.0 FPS. 4096 tek hat RGB ~8.1 FPS.

Raw bytes, exact H:
| N | RGB tek / çift B | RGBW tek / çift B |
|---:|---:|---:|
| 300 | 900 / 1800 | 1200 / 2400 |
| 1000 | 3000 / 6000 | 4000 / 8000 |
| 2000 | 6000 / 12000 | 8000 / 16000 |
| 4096 | 12288 / 24576 | 16384 / 32768 |

Encoded/staging: 32-bit full RMT symbol per bit -> 96N RGB, 128N RGBW, reset descriptor extra; native streaming RMT not necessarily full expansion. SPI 3-bit packed -> 9N RGB, 12N RGBW; reset/padding overhead, buffer copies actual. DMA descriptors/alignment separate. RMT hardware symbol block 64×4=256 B classic, 48×4=192 B S3, peripheral RAM not same as heap. RMT software DMA staging parameter e.g. 1024 symbols ×4 =4096 B/channel planning placeholder, actual driver allocation count unknown; avoid double counting DMA subset of internal heap.

### Internal RAM budget (T; not hardware capacity)

Plan in KiB. User-space plus SDK **reservation estimates**, before static/linker subtraction must be compared with measured post-init usable heap. Fixed base categories: RTOS/SDK+static/resident system 64, Wi-Fi/lwIP baseline 48, control/API 16, task stacks/queues 20, effect+state+mapping 16, free/fragmentation reserve 32 =196 KiB. TLS/OTA transient extra 48 KiB; concurrency peak separately, not assumed simultaneously with full rendering unless measured. Proposed DMA staging pool classic 8 KiB, S3 16 KiB, included internal. Logical render pair 2NC, rounded up KiB. No PSRAM: total normal base+DMA+raw. S3 PSRAM: raw pair planned PSRAM if no cache-safe encoder direct read; internal staging copy included only up to pool, full-payload internal bounce may require additional NC (not guaranteed fits). PSRAM effect cache allowance 32 KiB separate. Classic PSRAM optional not relied upon. Tables show normal internal / OTA peak internal, rounded upward; RGB/RGBW worst-case separate.

| N | Classic no PSRAM RGB / RGBW internal | S3 no PSRAM RGB / RGBW internal | S3 PSRAM internal both + PSRAM RGB/RGBW |
|---:|---|---|---|
| 300 | 206/254; 207/255 | 214/262; 215/263 | 212/260 + 34/35 PSRAM KiB |
| 1000 | 210/258; 212/260 | 218/266; 220/268 | 212/260 + 38/40 PSRAM KiB |
| 2000 | 216/264; 220/268 | 224/272; 228/276 | 212/260 + 44/48 PSRAM KiB |
| 4096 | 228/276; 236/284 | 236/284; 244/292 | 212/260 + 56/64 PSRAM KiB |

Example 4096 RGBW S3 no PSRAM normal 244 KiB, OTA peak 292 KiB. These aren't available heap claims; IRAM/static/ROM allocations, Wi-Fi buffer configs and contiguous DMA may reduce fit. If measured internal free reserve <32 KiB or largest DMA block < next required aligned allocation + margin, refuse profile or downgrade; don't force allocation by evicting recovery buffers. For one lane vs 4/8, raw size fixed for same total N; if using per-channel full expansion or additional per-lane DMA staging, budget must add actual allocation. Proposed 8/16 KiB pool cannot guarantee 4×4096 B DMA plus descriptors or eight lanes; measure each. PSRAM profile with 4/8 lanes likely needs internal bounce and cache/offline policy. No guarantee 4096 LEDs fits. Peak formula add driver raw copy, transition buffers, parser maximum, config staging, allocator metadata if actual differs; record map/static DRAM before dynamic plan.

Power/electrical separation: verify PSU voltage at far-end under worst pattern, common ground, level shifter, data rise/fall and overshoot, reset reason brownout, fuse and injection sizing per hardware research. Logic analyzer verifies timing but scope verifies levels. LED current estimate depends actual lot and brightness, not universal 60 mA. Firmware current limiting is not fuse. Separate no-LED logic analyzer reproduction from loaded-strip issue.

## 10. Benchmark protocol, acceptance and decisions

All criteria below are proposed gates, not measured results. Use same controller module, board rev, CPU freq, flash/PSRAM mode, power supply/cable, LED lot, GPIO route, lengths, temperature, Wi-Fi channel/RSSI, SDK/driver flags recorded; WLED stable pinned baseline plus Luma. Test comparable effect solid, rainbow, per-pixel noise, transition; if effects differ, identical synthetic raw frames and isolated render benchmark as well. 300/1000/2000/4096 × 1/4/8 lanes, classic/S3 no PSRAM/S3 PSRAM; unsupported combination record N/A rather than zero. 30/60 FPS only when wire feasible; 24/72 h representative profiles. Idle, HTTP slider 20/s, WS clients 1/4, UDP stream, Wi-Fi reconnect, config write, OTA, coexistence if enabled; fixed reproducible traffic seed and generator. 5 runs ≥10 min each after 60 s warmup, soak separate. Capture build hash, JSON counters, CSV timestamps and scope traces.

| Gate | Metric and proposed pass condition | Failure action |
|---|---|---|
| Wire integrity | 0 observed corrupted frames in 100k tested frames (not proof zero failure probability); datasheet timing and reset across voltage/temp | lower rate/change encoder/driver/check electrical |
| Frame pacing | feasible target, p50/p95/p99/p99.9 frame intervals; p99 interval <=1.2×period, missed deadlines <0.1% steady; count duplicate frames separately | profile render, cap effects or use parallel |
| Render | p99 render ≤0.7× available render budget, p99.9 recorded; CPU per core sampled with idle/system load | LUT/fixed point only if profiling supports |
| Latency | local control arrival→applied p95 ≤50 ms, p99 ≤100 ms at 300 LEDs, under defined LAN load; physical latch separately includes wire | queue coalescing, parse bounds, separate owner |
| Memory | min internal free >=32 KiB, largest DMA block enough for largest pending allocation +25%; stack watermark >=25% measured configured size; no monotonic unbounded heap loss after warmup | preallocate, reduce feature/clients or reject profile |
| Soak | 24 h smoke /72 h release, no unexpected reset, WDT, allocation fail or corruption; logged reconnects and recovery | block release and isolate issue |
| Reconnect | after AP restored, p95 ≤10 s on controlled LAN; render continues local unless safe policy triggers | separate network state machine/backoff |
| OTA/config | invalid image reject; rollback on bad health check; repeated randomized interrupted writes recover old/new valid config; no invalid partial apply | fix transaction and boot state |
| Abuse/fault | oversized JSON reject, fuzz host parser, queue full returns bounded busy, allocation failure safe output, forced TX timeout no UAF, GPIO reconfigure drain, brownout/power-cut safe boot | release block, reduce exposed interfaces |
| Binary | signed image <=85% chosen OTA slot; map regression reviewed; SBOM and license report | optimize or choose larger flash |

Metrics implementation: monotonic micros stamps with sequence ID and fixed histogram ring (no per-frame log); record p99.9 sample count, use nearest rank; CPU per core runtime stats/trace, heap_caps_get_free_size/minimum/largest by capability, stack watermark, reset reasons; don't treat total heap as DMA contiguous. Logic analyzer data pin plus debug pulse for render and submit, optional photodiode for actual display. Controlled fault injection in isolated bench; no production flash or destructive eFuse action. Host sanitizers and fuzz targets for parser, scene geometry, effects, arithmetic, ownership state transitions. OTA health check verifies driver, config and core services before mark-valid; network connection not sole criterion for offline user.

Decision matrix (T, ordinal 1 poor to 5 good, subjective, no measured speed):
| Design | Simplicity | Resource predictability | Expansion | Recovery | Weighted (35/25/15/25) |
|---|---:|---:|---:|---:|---:|
| A single owner native RMT | 5 | 4 | 3 | 4 | 4.20 |
| B separate render/output task native RMT | 3 | 4 | 4 | 4 | 3.65 |
| C full generic multi-backend/plugin engine upfront | 1 | 2 | 5 | 2 | 2.10 |
| D Arduino wrapper MVP | 4 | 3 | 3 | 3 | 3.35 |

Weights favor reliability/simplicity. Choose A for P0 (proposal); B if measured stalls exceed gates despite bounded effects; C deferred. S3 RMT DMA, classic RMT vs SPI DMA A/B selection via integrity and CPU/heap metrics. If 4+ lanes needed, choose LCD path only when waveform, DMA capacity, rollback/reconfigure and maintainability proven. Don't implement custom DMA driver just for theoretical FPS. Effects use fixed pools, no runtime plugin loading; compile-time registry stable IDs and typed metadata; ABI plugin SDK deferred.

## 11. ADR queue and phased plan

- ADR-FW-01 independent firmware vs fork, license review and maintenance; P0 proposed independent.
- ADR-FW-02 supported IDF patch/toolchain/board manifests, reproducible build and SBOM.
- ADR-FW-03 state owner, commands/revision, auth boundary and external stream lease.
- ADR-FW-04 RMT/SPI HAL contract, finite timeout, completion/fence and quarantine.
- ADR-FW-05 frame clock, buffer count, overload policy and metrics.
- ADR-FW-06 pixel formats, memory caps, PSRAM/flash cache policy and feature admission.
- ADR-FW-07 persistence/OTA partition and rollback, signed update lifecycle.
- ADR-FW-08 optional parallel LCD backend, bus ownership, proof of timing.
- ADR-FW-09 effect registry, deterministic tests, geometry and transition budgets.

P0: host model+tests, native RMT single output, known board, solid/rainbow, local control/auth, checked config and diagnostics. P1: profiling and test gates, compare RMT/SPI, add presets/segments and optional task split; OTA/rollback before distribution. P2: multi-output, DDP, S3 LCD, PSRAM effects if benchmark; P3 audio/matrix/plugin after capacity evidence. Actual implementation not started in this research task.

## 12. Completion audit and remaining validation

| Original research scope | State |
|---|---|
| Prior documents | fetched all eight, visible content reviewed; full line-by-line audit not claimed |
| WLED issue and source | 8 issue, 2 stable fonksiyon, historical allocator; 5 PR metadata, 2 PR diff, topluluk örnekleri doğrulandı; kapsamlı tüm PR/issue taraması ve release ancestry eksik |
| Competitors | categories and concepts, not exhaustive current version/license/code audit |
| Framework/FreeRTOS | design and official versioned references; exact patch security/support review and actual task affinity measurement pending |
| RMT/SPI/I2S/LCD/PARLIO | target caps verified at v5.4.1, detailed FastLED LCD RGB source, remaining FastLED RMT/I2S and NeoPixelBus I2S implementation audit pending |
| Library source | four pinned snapshots; selected source files compared; complete SDK compatibility/license and every dependency not verified |
| Memory/FPS | formulas, profile tables, separate DMA/internal/PSRAM, no measured heap capacity |
| Scheduler/modules/build | bounded architecture, test plan, ADR candidates; not implemented |
| Test and performance | measurement protocol and thresholds specified, **no hardware, compilation, flash, dynamic measurements performed** |
| WS2812B revs | iki üretici datasheet'i sayfa düzeyi doğrulandı, timing profile ayrımı; gerçek lot ve diğer revizyonlar açık |

Next evidence gates: (1) identify exact module/flash/PSRAM/LED lot and maximum requested N/lanes; (2) verify remaining PR links, release ancestry and library compatibility/file-level licensing; (3) match actual LED lot to part-specific datasheets; (4) implement authorized minimal benchmark separately; (5) run HIL and compare WLED; (6) record actual ADR approval. No report should describe these as complete before evidence exists. This document is a usable engineering baseline, not a claim that all external evidence or physical validation is finished.
