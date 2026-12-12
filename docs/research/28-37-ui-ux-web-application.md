# 28–37 — LUMA: Premium UI/UX ve yerel web uygulaması

Tarih: 2026-12-12 | Durum: kaynak temelli tasarım araştırması; prototip/HIL/kullanıcı testi bekliyor.
Hedef: ESP32 + WS2812B, internet ve hesap zorunluluğu olmadan, ilk defa kullanan kişiye basit, uzman kullanıcıya güçlü kontrol. Bu belge nihai frontend kodu veya ürün onayı değildir.

## 0. Kapsam, yöntem ve dürüstlük
Önceki Deep Research raporunun tamamı erişilebilir değildi; hedef GitHub dosyası 404 döndürdü. Bu nedenle önceki metni birebir birleştirmek yerine bağımsız, bütünleşik bir araştırma oluşturuldu. Luma main üzerindeki 01–07 ve INDEX belgelerinin erişilen içerikleri incelendi; kaynaklar aşağıda belirtilmiştir. WLED v16.0.1 kaynakları GitHub üzerinden okundu; ayrıca güncel dokümantasyon ve issue örnekleri araştırıldı. Sürüm farklılıkları gözetildi. Ticari uygulamalar fiziksel cihazlarda denenmedi. Adım sayıları doküman temelli alt sınır veya tasarım hedefidir; sahte kullanıcı testi, anket, ölçüm ya da pazar istatistiği üretilmedi. Gerçek derleme, AT (yardımcı teknoloji), güç ve gecikme ölçümleri açık iş kalemidir.

Kanıt etiketleri: K = doğrudan kaynak; D = doküman; A = münferit kullanıcı bildirimi; H = mühendislik hipotezi/hedefi; T = henüz yapılmamış test. Kaynaklar 12 Aralık 2026 tarihinde erişildi. Ticari ürünlerde model, işletim sistemi, sürüm ve bölge farkları bulunabilir.

## 28. WLED kaynak ve UX denetimi
Referans [v16.0.1](https://github.com/wled/WLED/tree/v16.0.1); hareketli main ayrı kaynak olarak kullanıldı.
| Kaynak (stable) | Gözlem | Tasarım sonucu |
|---|---|---|
| [index.htm L330–333](https://github.com/wled/WLED/blob/v16.0.1/wled00/data/index.htm#L330-L333) | Colors, Effects, Segments, Presets ayrı sekmeler | İş akışı bağlamında renk ve efekt birlikte; sekmeler bağımsız veri tipleri yerine kullanıcı amacı |
| [index.js L748+](https://github.com/wled/WLED/blob/v16.0.1/wled00/data/index.js#L748), [L1287+](https://github.com/wled/WLED/blob/v16.0.1/wled00/data/index.js#L1287) | Segment oluşturma ve UI eşitleme ayrı fonksiyonlar; 3622 satırlık JS | Typed state store, küçük bileşenler, seçili kapsam her ekranda görünür |
| [index.js L1427+](https://github.com/wled/WLED/blob/v16.0.1/wled00/data/index.js#L1427), [L1753+](https://github.com/wled/WLED/blob/v16.0.1/wled00/data/index.js#L1753) | WS ve JSON komut yolları; görünürlük dönüşünde state isteği (L66) | Revision, idempotency, ACK ve yeniden bağlanmada snapshot |
| [index.js L1630+](https://github.com/wled/WLED/blob/v16.0.1/wled00/data/index.js#L1630) | Efekt parametreleri dinamik | Metadata-driven, birimli ve açıklamalı kontroller |
| [index.js L2061–2142](https://github.com/wled/WLED/blob/v16.0.1/wled00/data/index.js#L2061-L2142) | Preset düzenleme/kaydetme | Değişen alanları göster, kaydetme kapsamını açık seçtir |
| [settings_leds.htm L47](https://github.com/wled/WLED/blob/v16.0.1/wled00/data/settings_leds.htm#L47), [L923](https://github.com/wled/WLED/blob/v16.0.1/wled00/data/settings_leds.htm#L923) | Bus türleri backend'den gelir, dropdown dinamik | Board capability ve config şeması tek otoriteden |
| [wled_server.cpp L83–134](https://github.com/wled/WLED/blob/v16.0.1/wled00/wled_server.cpp#L83-L134) | ETag, gzip var; WLED zaten optimizasyon yapıyor | Bunları koru; hashed asset, build uyumluluğu |
| [wled_server.cpp L342](https://github.com/wled/WLED/blob/v16.0.1/wled00/wled_server.cpp#L342), [L718–727](https://github.com/wled/WLED/blob/v16.0.1/wled00/wled_server.cpp#L718-L727) | wildcard CORS ve PIN temelli koşul; ayar JS üretimi | Same-origin, JSON schema, role ve istemciye bağlı auth |
| [ws.cpp L133–255](https://github.com/wled/WLED/blob/v16.0.1/wled00/ws.cpp#L133-L255) | durum yayını ve canlı LED akışı | Kontrol ile preview ayrı limit; en son frame |
| [tools/cdata.js L151–172](https://github.com/wled/WLED/blob/v16.0.1/tools/cdata.js#L151-L172) | build-time gzip | ESP32 sıkıştırma yapmasın |

WLED'nin olumlu yanları: yerel web, güçlü efekt ve palet kataloğu, segment, preset ve API, dinamik efekt parametreleri, önizleme, cache; bunlar kaybedilmemeli. Kaynak gözlemi otomatik olarak kullanıcıya yaşatılmış hata anlamına gelmez. WCAG ihlali, güvenlik açığı veya FPS düşüşü dinamik doğrulama olmadan kesin ilan edilmez.

### Kullanıcı sorunları ve regresyon hipotezleri
| Kanıt | Sinyal | Luma karşılığı/test |
|---|---|---|
| [#5792](https://github.com/wled/WLED/issues/5792), 2026-08-08, RFC | Ayar formu, JS üretimi, parse ve persistence çoğaltması; öneri, uygulanmış özellik değil | Tek şema, backend validasyonu; 1 alan ekleme contract testi |
| [#3041](https://github.com/wled/WLED/issues/3041), 0.14 döneminden | API'den segment ekleme ile UI uyuşmazlığı bildirimi | İki istemci + API değişimi, revision testi |
| [openHAB #17964](https://github.com/openhab/openhab-addons/issues/17964) / WLED #4420 | Preset/playlist UI geri dönüyor bildirimi | ACK sonra authoritative state; stale update reddi |
| [Reddit segment yardım](https://www.reddit.com/r/WLED/comments/1hputsv) | Kaydetme kapsamı karışıklığı | Açık scene scope ve fark ekranı |
| [Reddit preset görünürlüğü](https://www.reddit.com/r/WLED/comments/1qdbd6d/why_cant_i_save_preset_and_why_do_presets_get/) | Kaydetme ve görünürlük problemi | Kalıcı kayıt teyidi ve filtre sıfırlama |
| [Reddit freeze](https://www.reddit.com/r/WLED/comments/1pj5gtc/is_it_possible_to_use_multiple_segment_configs_on/) | Freeze anlamı belirsiz | Duraklat/devam, açıklama ve durum metni |
| [Reddit eksik segment kapanması](https://www.reddit.com/r/WLED/comments/1objtge) | Preset kapsamı veya sürüm kaynaklı davranış | Replace vs merge açık, eksik zone politikası |
| [WLED FAQ](https://github.com/wled/WLED-Docs/blob/main/docs/basics/faq.md) | Boot preset ayrı ayar, master ve segment parlaklığı çarpılır | Başlangıç sahnesi doğrudan seç; efektif parlaklığı göster |

Örneklem amaçlı ve küçük; frekans/prevalans çıkarılamaz, açık-kapalı issue durumları zamanla değişir. Özellikle eski sürümlerdeki üst üste segment kısıtları v16 layering ile aynı değildir. [Güncel segments](https://github.com/wled/WLED-Docs/blob/main/docs/features/segments.md). İleriki araştırma: release bazında 100 issue + 100 topluluk gönderisi, tekrarları birleştir; problem kodları (kurulum, state, kayıt, kapsam, performans, erişim), iki bağımsız kodlayıcı, oran ve çelişki raporu. Bu örneklem henüz toplanmadı.

## 29. Rakipler ve görev adımları
Sayım protokolü: cihaz eklenmiş, uygulama ana ekranında; her navigasyon, seçenek seçimi, onay veya tamamlanmış giriş 1 eylem; açma işlemi sayılmaz; parametre düzenlemeleri ayrı eylemler. Dokümanda bitiş yoksa sayı alt sınırdır; N/A = bilinmiyor, 0 değildir. Karşılaştırma aynı görev olmadıkça üstünlük iddiası kurulmaz.
| Ürün ve kaynak | Dokümante edilmiş örnek | Sayım | Alınacak fikir / alınmayacak |
|---|---|---|---|
| [Hue Android release notes](https://www.philips-hue.com/tr-tr/support/release-notes/android) | Oda/zone → + → sahne galerisi veya oluştur | ≥3, kayıt dahil değil | Oda bağlamı, hazır sahne; hesap zorunluluğu yok |
| [Govee Home](https://uk.govee.com/pages/govee-home-app) | DIY renk, hız, parlaklık, kaydet | N/A navigasyon belirsiz | Amaca göre efekt kategorileri, kısa parametreler; aşırı promosyon yok |
| [Nanoleaf](https://support.nanoleaf.me/hc/en-us/articles/36067889374356-In-the-App-Feature-Create-Edit-Delete-or-Upload-Scenes) 2026-02-23 | cihaz → Scene → + → tür → renk | ≥5; hareket ve kaydet ekstra; düzenle 2 | Tür seçimi ve canlı düzenleme; AI varsayılanı yok |
| [Twinkly](https://help.twinkly.com/hc/en-gb/articles/18277831859741-how-do-i-map-my-twinkly-device) 2026-11-24 | Layout → Map Lights → strateji → başlat → Save and Apply | 5, kamera izni/tekrar hariç | Mapping preview ve doğrulama; kamera özelliği ilk sürümde yok |
| [SignalRGB](https://docs.signalrgb.com/guides/device-configuration/about-layouts/) | cihazların koordinat düzeni | N/A | Ortak mantıksal sahne koordinatları; PC bağımlılığı yok |
| [OpenRGB](https://gitlab.com/OpenRGBDevelopers/OpenRGB-Wiki/-/blob/stable/User-Documentation/OpenRGB-Settings.md) | Zone, boyut, profil | N/A | Donanım esnekliği ve profil; yanlış cihazda riskli ayar yok |
| [QLC+](https://docs.qlcplus.org/v5/virtual-console/cue-list) | cue list, chaser, çalışma modu | N/A | Edit/Operate ayrımı, cue ve sahne kilidi |
| [WLED presets](https://kno.wled.ge/features/presets/) | Presets → Create Preset → kapsam/ad → Save | ≥4; kapsam ile ad ayrılırsa ≥5 | Kapsam esnekliği; numerik slot kullanıcıdan saklanır |

Luma hedefleri (aynı başlangıç; mevcut görünümden): güç 1; parlaklık 1; hızlı renk 2; favori sahne 1–2; mevcut görünümü yeni adla kaydet 3 (Kaydet, ad, onay); yeni segment 4–6 (Bölgeler, ekle, aralık, ad, kaydet; varsayılan adla 4); güvenli ilk kurulum 5–7 ekran; geri yükleme 4–5 (dosya seç, incele, onay, sonuç; gerekiyorsa ayarlar). Tam akışlar aşağıda. Rekabet üstünlüğü henüz ölçülmedi. Uygulama sürümü, ekran kaydı, görev videosu, yanlış dokunma, geri dönme, süre, yardım ihtiyacı, hata kurtarma kaydedilmeli. Ürün başına aynı fiziksel yeteneğe sahip donanım ve platformda test; karşılaştırılamayanlar N/A.

## 30. Bilgi mimarisi, mobil deneyim ve kullanıcı senaryoları
Ana navigasyon: Kontrol / Efektler / Sahneler / Daha fazla. Daha fazla: Bölgeler, Cihazlar (tek cihazda yalnız bilgi ve eşleştirme bağlantısı), Otomasyon (destek varsa), Ayarlar, Tanılama. Desktop yan menü ve sağ inspector; mobil 4 ana sekme, alt güvenli alan. Mobilde minimum 320 CSS px taşmasız, 360–430 tasarım hedefi; yatay ve tablet destek. Sticky master power sadece Kontrol/Efektler/Sahneler; kritik işlem açıkken yanlış dokunmayı engelle. Her görünümde aktif cihaz, kontrol kapsamı ve bağlantı durumu. Donanım ayarı günlük kontrolden ayrı; görünmeyen yetenek sahte kontrol olarak sunulmaz.

Başlangıç kullanıcısı: QR/IP ile yerel cihaz → dil → korumalı eşleştirme → ağ → şerit testi → hazır sahne. İlk ışık hedefi 3 dk, destek almadan başarı ≥90%. Günlük: aç, parlaklık, sakin renk, favori. Jargon yok; LED sayısı ve pin yalnız donanım sayfasında. Usta: isimli bölgeler → görsel sınırlar → iki katman → palet → önizleme → kapsam seçimi → sahne → geri al. Profesyonel: cihaz capability ve mapping → cue list → timeline → dry-run → uygula → performans göstergesi → yedek. Render otoritesi ve realtime sahipliği açık; operatör ile admin rolleri ayrı.

### Wireframe'ler (metin, ölçeksiz)
```text
MOBİL — KONTROL (390 px)
┌──────────────────────────────┐
│ Luma / Salon ▾      Yerel ● │
│ [Güç: açık]    [Tüm şerit ▾]│
│ ━━━━━ LED şerit önizleme ━━━│
│ Parlaklık  42%    ━━●━━━━━━│
│ Etkin: Gün batımı  [Kaydet] │
│ [Sıcak] [Soğuk] [Renk seç]  │
│ Favoriler                   │
│ [Akşam] [Okuma] [Kapalı]    │
│ Kontrol Efektler Sahneler … │
└──────────────────────────────┘
MOBİL — EFEKTLER
┌──────────────────────────────┐
│ Salon / Masa bölgesi ▾       │
│ [Arama] [Sakin] [Dinamik]    │
│ [Önizleme: simülasyon]       │
│ Aurora / Palet ▾             │
│ Hız 0.5x     Yoğunluk 60%    │
│ [Daha fazla parametre]       │
│ [Cihazda dene] [Sahne kaydet]│
└──────────────────────────────┘
MOBİL — BÖLGELER
│ LED 1 ━━━ A ━━━ B ━━━ 300 │
│ A 1–150 [düzenle]           │
│ B 151–300 [düzenle]         │
│ [+ Bölge] [Değişiklikleri uygula] │
DESKTOP — STÜDYO
┌───────────┬──────────────────────────────┬───────────────┐
│ Cihazlar  │ Preview / layout             │ Inspector     │
│ Sahneler  │ [Simüle] [Gerçek]             │ Parametreler  │
│ Katmanlar │ ── A ────── B ────────       │ Palet / Blend │
│           │ Timeline 0s  5s  10s         │ Keyframe      │
│           │ A      ◆────◆──────          │ Kaynak uyarı  │
│           │ B      ─────◆────◆─          │               │
├───────────┴──────────────────────────────┴───────────────┤
│ [Geri al] [Oynat] [Durdur] [Taslak] [Uygula]             │
└──────────────────────────────────────────────────────────┘
KURULUM:  Dil → Eşleştir → Wi-Fi → Donanım → RGB test → Bitti
HATA:     [Çevrimdışı · 12 sn önce] [Yeniden bağlan] [Tanıla]
          Taslak tarayıcıda; cihaz durumu teyit edilemedi.
```

### Tasarım sistemi
CSS custom properties. Sistem fontu (ağ isteği yok), 12/14/16/20/24/32 px, body 16; line-height 1.45–1.6. 4/8/12/16/24/32 boşluk, 12 px radius, 44×44 px hedef dokunma, focus 2 px. Örnek koyu tokenlar: bg #101318, surface #1B2028, text #F2F5F8, muted #ADB6C3, accent #77B9FF, danger #FF9292, warning #FFD38A; açık: bg #F6F8FB, surface #FFFFFF, text #18202A, muted #526071, accent #155BB0, danger #A32020. Kombinasyonlar kontrast testinde onaylanmadan kesin değil. Status renk + ikon + metin. Renk seçici numeric RGB/hex ve klavye girdisi; gradient dışında renkleri ayırt ettir. Türkçe ve İngilizce ilk sürüm; string ID, çoğul kuralları Intl, dinamik uzunluk ve RTL hazırlığı; cihazdaki kalıcı isimler çevrilmez. Unicode ve NFC normalizasyonu; byte limit açık. Efekt simülasyonu arayüzün tamamını animasyon yapmaz. prefers-reduced-motion, önizleme durdurma ve yanıp sönme sınırları; kullanıcının fiziksel ışık efektini de önceden uyar. WCAG 2.2 AA hedefi; 4.5:1 normal metin, 3:1 büyük metin ve gerekli UI sınırları, 24×24 AA minimum ve istisnaları; ürün hedefi 44. Native form label, fieldset, aria-live (yalnız önemli değişim), keyboard, Escape, focus restore; sürüklemenin sayı girişi ve yön tuşu alternatifi.

## 31. Frontend seçimi — karar kapısı
| Seçenek | Artı | Risk | Karar |
|---|---|---|---|
| Vanilla JS | Runtime ek bağımlılık yok | büyük projede state ve DOM bakımı | Baseline ve recovery |
| Vanilla TS | tipler build-time, küçük runtime | bileşen disiplinini ekip kurar | Baseline aday |
| Preact + TS | JSX, küçük core, bileşen ve test ekosistemi | router/compat/bağımlılık büyümesi | Birincil POC |
| Lit + TS | Web Components, ~5 KB resmi çekirdek beyanı | shadow DOM, form/AT ve CSS öğrenimi | İkinci POC |
| Svelte + TS | derleyici yaklaşımı | üretilen kod ve runtime uygulamaya göre büyür | Üçüncü POC |
| Alpine / benzeri | küçük etkileşimlerde hızlı | büyük state machine için yapı, CSP kontrolü | Recovery dışı öncelik düşük |
| React/Vue full ecosystem | ekip ve kütüphane verimi | şişme riski, yine ölçüme bağlı | baseline üstüne gerekçe olmadan alma |

TypeScript dil; runtime framework alternatifi değildir. Resmî [Lit](https://lit.dev/), [Svelte compiler](https://svelte.dev/docs/svelte/svelte-compiler), [Preact](https://preactjs.com/). Kütüphane pazarlama boyutu üretim bundle değildir. Nihai karar ölçümsüz verilmez. Eşdeğer POC: kontrol, 60 efekt metadata, 12 bölge, 20 sahne, Türkçe/İngilizce, WS mock, form validasyonu, keyboard. Aynı Node/LTS, lockfile, target, minifier, icon set, browser; production sourcemap hariç. gzip -9 ve brotli -q 11 build-time çıktıları, raw, JS parse/execute, cold/warm load, INP, heap, a11y, bakım için component değişiklik süresi. Her adayın SHA/build komutu kaydedilir. Seçim skoru: erişilebilirlik/işlev %25, bakım %25, gzip %20, runtime %15, güvenlik %10, test %5. P0 zorunluluk geçmezse elenir. Gerçek paket ölçülmedi; hedefler bölüm 32.

## 32. Asset, flash, RAM, CPU, ağ
ESP32 HTML/JS dosyası servis eder; JS çalıştırma, CSS/layout, Canvas, arama, timeline ve edit tarayıcıda. Cihaz: render, sürücü, authoritative state, schema validation, auth, config/preset storage, ağ ve opsiyonel downsample. Donanım pin/akım sınırları UI ile atlatılamaz.
- Build-time gzip varsayılan. Brotli ancak istemci Accept-Encoding ve güvenli origin desteği doğrulanırsa, kazanç flash'ta iki kopyayı haklı çıkarırsa. HTTP LAN'da Brotli varsayma. Doğru Content-Type, Content-Encoding, Vary: Accept-Encoding; ETag varyanta özgü; destek yoksa identity fallback veya uyumlu minimal sayfa.
- Hashed static assets Cache-Control: public,max-age=31536000,immutable; index/manifest no-cache + ETag; private state/config/secret no-store. HTTP cache, Service Worker Cache API ile aynı değildir. OTA sonrası asset/API epoch eşleşmezse reload/recovery; eski taslağı koru. CDN, web font, telemetry yok.
- P0 UI firmware içine versioned precompressed readonly assets; minimal recovery de firmware içinde. LittleFS sahneler, kullanıcı verisi ve bounded export; bağımsız asset partition ancak OTA atomik version manifest ve rollback ile. LittleFS rename atomikliği tek işlem düzeyindedir; birden çok dosya/config için nesil, doğrulama, sync/close ve crash test şart.
- Flash örnek bütçe (hedef, partition değil): başlangıç asset gzip ≤80 KiB, ek ekranlar ≤120 KiB, tüm P0 ≤200 KiB, recovery ≤15 KiB; stüdyo opsiyonel ≤150 KiB ekstra; metadata/locale limit dahil. OTA iki slotun her birinde image + embedded assets + imza/alignment + %15 boşluk hedefi. 4 MiB ve 16 MiB gerçek partition tabloları ayrı incelenecek; flash 4 MiB tek başına uygunluk kanıtı değildir.
- Statik asset send chunk 2–4 KiB hedef, büyük buffer oluşturma yok; per-client sınırlı socket/WS heap ölçümü. P0 en az 2 control client; üst sınır başlangıç 4 (TLS ölçümüne bağlı). Ek UI heap hedefi 24 KiB (TLS hariç), min internal heap ≥32 KiB ve largest DMA-capable block sürücü ihtiyacı üstünde. TLS ayrı heap/soket bütçesi; PSRAM DMA/internal RAM yerine varsayılmaz. Her build heap_caps watermark ve fragmentation log.
- Frame deadline: network UI kapalı/açık p99 render farkı ≤%5, dropped frames <1% (ölçülebilir referans yükte); network task render kilidi tutmaz. Backpressure: preview latest frame only, control ayrı öncelik, enqueue limit, timeout. Hidden tab preview durur.
- Örnek hesap: 128 RGB örnek + 16 B header = 400 B/frame; 10 Hz = 4000 B/s ≈3.91 KiB/s/client; 2 client 8000 B/s, WS/TCP/IP/TLS overhead hariç. 1000 piksel tam RGB 30 Hz = 90,000 B/s/client (header hariç). Downsample ile 22.5× payload farkı. 128*3*2 = 768 B çift buffer sadece örnek verisi; heap/socket/stack ayrı. 80 KiB asset 1 Mbit/s ideal transfer ≈0.655 s; RTT ve parse hariç. WS2812B 800 kbit/s varsayımıyla 24 bit/piksel ~30 µs, 1000 piksel ~30 ms + reset; tek hatta 60 FPS vaadi gerçekçi değil. Donanım revizyonu ve paralel sürücü ölçülmeli.
- Slider browser render 60 Hz mümkünse; coalesce state command 10–20 Hz, final pointerup zorunlu ve ACK, flash write yok. Save yalnız explicit işlem veya sınırlı coalescing. HTTP fallback 1–2 s poll yalnız aktif görünüm; exponential backoff + jitter.

Kaynaklar: [ESP-IDF HTTP server](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/protocols/esp_http_server.html), [MDN cache](https://developer.mozilla.org/en-US/docs/Web/HTTP/Guides/Caching), [littlefs README](https://github.com/littlefs-project/littlefs), [littlefs design](https://github.com/littlefs-project/littlefs/blob/master/DESIGN.md), [MDN WS bufferedAmount](https://developer.mozilla.org/en-US/docs/Web/API/WebSocket/bufferedAmount).

## 33. Canlı önizleme
Üç farklı mod etiketli: Simülasyon (browser tahmini), Gerçek dijital frame (cihazdan, sensör ölçümü değil), Cihazda dene (fiziksel çıkışı değiştirir). Browser Canvas 2D, requestAnimationFrame, resize/DPR cap, 1D linear ve basit 2D mapping. Canvas'ta erişilebilir text/table alternatifi ve bölge seçiminde klavye. WebGL2 ancak 2D yüzlerce/ binlerce LED profilinde gerçek kazanım; context loss fallback. OffscreenCanvas/worker feature detect ve main-thread fallback. Algoritma parity: ortak tanım, seed, monoton zaman, fixed input, gamma ve power-limit farkı etiketli; cihazın sürücü sıralaması preview mantığından ayrı. 100 golden frame test; deterministik efektlerde RGB farkı için tolerans efekt bazında. Ekran rengi fiziksel LED spektrumu ve güç sınırlamasını garanti etmez.
Gerçek preview binary header örneği: version/flags, count, frame sequence, monotonic ms, payload RGB8, mapping revision; bounds ve endianness belirlenmeli. 128 örnek/10Hz varsayılan; 32/5Hz degradation; 1D min-max veya blok ortalaması, 2D aspect korunur. En fazla 2 abonelik, queue=1, slow client drop/close. Control mesajı öncelik. Abone yoksa hiç sampling yok. WS'nin native backpressure garantisi olmadığından application-level limit gerekir. [WLED WebSocket](https://kno.wled.ge/interfaces/websocket/), [MDN WS](https://developer.mozilla.org/en-US/docs/Web/API/WebSockets_API).

## 34. Efekt, sahne, timeline editörleri
Efekt katalog metadata: stable string id, version, localizable label, type, min/max/step/unit/default, enum, dependency, capability, estimatedCostClass, safety flag, seed support. UI sadece geçerli alanları üretir; unsupported field backend reddeder; raw JSON görünümü uzman modda. Arama isim, mood ve parametre; favori, son kullanılan, karşılaştırma A/B, reset. Efekt: palet, hız, yoğunluk; genişletilmiş: parametre ve blend. Arbitrary JS/C++ yükleme yok; kısıtlı DSL ancak sandbox ve maliyet doğrulama P3.
Sahne = görünüm snapshot (id, version, zones ref, effect params, palette, transition, scope, checksum); donanım config ayrıdır. Apply scope: değişen alanlar göster; replace/merge, kapsanmayan bölge keep/off, etkin realtime kaynak, master brightness; varsayılan güvenli ve açık. Taslak local, explicit save; duplicate, rename, delete undo/confirm. Restore preview ve version migration. Scene editor kaydetme başarısını kalıcı ACK'ten önce ilan etmez.
Timeline P2: zone/layer track; keyframe time ms ve typed value; step, linear, ease-in/out; renk interpolation renk bilimi araştırmasıyla uyumlu; enum step. Browser zoom/snap, loop range, playhead, scrub yalnız simülasyon varsayılanı, numeric edit, undo/redo. Firmware'e her frame komut değil, doğrulanmış bounded sequence gönderilir; monotonic clock, stable IDs, max süre ve event count, scheduler. POC limit 8 track, toplam 128 keyframe, 30 dk, 16 KiB JSON; cihaz capability daha düşük olabilir. 128×24 B packed kayıt varsayımında 3072 B event payload, index/strings/allocator hariç; gerçek ölçüm şart. Konflikt, çoklu cihaz sync ve RAM kabul kapısı; internet yokken fiziksel sahne sürer. Operate modu düzenlemeyi kilitler, Stop ile güvenli state; grup apply başarısı cihaz bazında, atomiklik vaat edilmez.

## 35. Onboarding, provisioning, hata giderme
1. Cihazı isim/model/benzersiz QR ile tanıt; yakınlık kanıtı, rastgele cihaz-başına setup secret. Korumalı SoftAP (WPA2 veya uygun güçlü mod), süreli açılma ve fiziksel düğme. PIN/PoP, Wi-Fi WPA2'nin yerine geçmez. ESP-IDF Security 2 SRP6a + AES-GCM, seçilen SDK ve istemci protokolü doğrulanır; SoftAP WPA2 tek başına uygulama uçtan uca kimliği değildir. Browser-only P0 ve native BLE/PoP alternatifini test; native istemci olmadan BLE her tarayıcıda mümkün varsayma. HTTP plain LAN güven sınırı açık; hassas admin işlemi güvenli kanal veya fiziksel yetkilendirme; plaintext parola yollamayı varsayılan yapma.
2. Dil, SSID taraması, manuel hidden SSID, şifre (asla loglama), desteklenen bant açıklaması. İnternet captive portal testleri OS bazında; otomatik açılmazsa IP/QR. Wi-Fi dene → eski config korunur → yeni bağlantı teyidi → commit. Timeout 60 s hedef; AP geri dönüşü, parola yeniden giriş, fiziksel recovery. Captive portal minimal, TLS sertifika uyarısını atlatma talimatı yok.
3. Cihaz keşfi: mDNS .local ve IP/QR/manual fallback; browser genel mDNS/UDP taraması yapamaz; cihaz listesi için yerel gateway/native opt-in. IP değişiminde kimlik doğrula, MAC/ID karışıklığı engelle. İnternet ve hesap yok.
4. Board profile, LED türü (WS2812B 5V varsayılan ama teyit), count, GPIO, color order, PSU A, voltaj, güç bütçesi. Backend pin ownership, valid output, max LEDs; kullanıcıya neden ver. İlk RGB testi düşük parlaklıkta, kırmızı-yeşil-mavi sırayla; kanal yanlışsa renk sırası düzelt; sayı için ilk/son LED işaretle. Akım tahmini, gerçek ölçüm değildir; bağımsız sigorta ve uygun kablo zorunlulukları açıklanır. Bilinmeyen kartta pin tahmini yok. Test timeout ve Stop. Güvenli boot.
5. İlk sahne, ad, zaman/dil; cihaz erişim linki ve backup isteğe bağlı. Setup bitince AP kapanır veya açıkça yapılandırılmış recovery dışında süreli olur.

Hata sözlüğü: NETWORK_NOT_FOUND (SSID/bant kontrolü); AUTH_FAILED (parola yeniden gir, gizli tut); DEVICE_OFFLINE (son doğrulanma zamanı, IP/AP); REVISION_CONFLICT (yeni snapshot, fark, yeniden uygula); POWER_LIMIT (istenen/uygulanan parlaklık, tahmin); PIN_CONFLICT (neden, board profili); STORE_FULL (gerekli/boş, export/silme); SAVE_FAILED (taslak korunur, tekrar); UPDATE_MISMATCH (reload/recovery, geri dönüş); STREAM_ACTIVE (sahip/kalan süre, kontrol talep et); API_INCOMPATIBLE (sadece güvenli okuma/recovery). Mesaj: ne oldu, etkisi, tek güvenli sonraki işlem, ayrıntı kodu. Diagnostic export redacted, kullanıcı onayı; SSID/parola/token/kişisel ağ bilgisi default çıkmaz.
[Espressif provisioning](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/provisioning/provisioning.html).

## 36. PWA, offline, erişilebilirlik, güvenlik
İnternet yok ama cihaz LAN erişilebilir = tam yerel kontrol. Cihaz da erişilemiyor = son teyitli snapshot + browser taslağı; fiziksel komutlar gönderilmez ve uygulanmış görünmez. Tarayıcı depolama kota/silme hatası ve private mode fallback; draft export; gizli veri localStorage/IndexedDB'ye konmaz. Geri bağlanınca revision karşılaştır; offline komutları otomatik replay etme, özellikle güç/pin/config.
Service Worker HTTPS güvenli origin veya browserın güvenli saydığı loopback istisnasını gerektirir; ESP32'nin http://192.168.x.x veya http://luma.local adresi localhost değildir. HTTP P0 responsive + normal cache; PWA install/Service Worker garanti edilmez. HTTPS P1: güvenilen yerel sertifika yönetimi veya yerel gateway/native wrapper; karma içerik ve private-network politikaları test edilir; certificate warning bypass yok. Application Cache (AppCache) kullanılmaz. SW varsa yalnız versioned static assets, navigation network-first + offline shell; control/config/auth network-only; update banner, staged cache, rollback. [MDN secure contexts](https://developer.mozilla.org/en-US/docs/Web/Security/Defenses/Secure_Contexts), [MDN Cache](https://developer.mozilla.org/en-US/docs/Web/API/Cache).
State API öneri: GET /api/v1/capabilities, /state, /effects; POST /commands {requestId,baseRevision,patch}; WS event {epoch,revision,type,payload}; ACK {requestId,status,revision,code}; 409 stale, 422 invalid, 429 overload, 503 unavailable. Firmware authoritative, boot epoch değişirse tam snapshot. Optimistic slider yalnız pending indicator; final ACK veya reconcile. Retry idempotent ve bounded; no implicit retry of destructive ops. Separate config transaction test/apply/confirm/rollback. Same-origin, Origin/Host validation + CSRF defenses, per-client auth/role and expiry, rate limits, no GET mutations, reject oversized and unknown fields. CORS allowlist if explicitly configured. Safe textContent, CSP self + no inline/eval where feasible; no secrets in URL/cache/log; TLS limitations documented, isolated LAN mode not Internet-facing. Authentication/transport/security research ile final review.
Erişilebilirlik test: [WCAG 2.2](https://www.w3.org/TR/WCAG22/), keyboard-only, NVDA/Firefox, VoiceOver/Safari iOS, TalkBack/Chrome Android, 200% text, 400% reflow, high contrast, reduced motion, locale uzunlukları. Automated axe yalnız başlangıç; AT manual zorunlu. Canvas edit numeric fallback, focus order, error association, disable yerine açıklamalı durum, no color-only state. Fiziksel strobe effect default kapalı, uyarı, emergency stop. WCAG AA uygunluğu henüz onaylanmadı.

## 37. Seçenek eleme, yol haritası, kabul testleri
Aşağıdaki fikir envanteri bu çalışmada oluşturulan 200 farklı öneriyi içerir. Sınıflandırma nitel masa başı kararı: P0 = doğrudan görev/safety, P1 = doğrulanmış iş akışına yüksek potansiyel, P2 = prototip/ölçüm sonrası, X = reddedildi veya hedef dışı. Eşikler: yerel çalışma, güvenlik ve erişilebilirlik veto; değer/erişim sıklığı/kanıt/uygulama maliyeti ve cihaz bütçesi. Bu tablo 200 kullanıcı testi veya nicel puan iddiası değildir. Yüksek değerli işlevler sade modda, uzman seçenekleri progressive disclosure. Her fikir ayrı aday; nihai backlog birleştirilir.


| Alan | 10 aday (durum: fikir) |
|---|---|
| Günlük kontrol | P0:Güç düğmesi; P0:master parlaklık; P0:hızlı renk; P0:aktif kapsam; P0:etkin sahne adı; P1:favori kısayol; P1:son kullanılan; P1:gece düşük limit; P2:kişiselleştirilebilir ana ekran; X:sürekli animasyonlu ana ekran |
| Navigasyon | P0:dört ana sekme; P0:cihaz bağlamı; P0:geri navigasyonu; P0:deep link; P1:uzman görünümü; P1:ayar arama; P1:breadcrumb desktop; P2:komut paleti; X:zorunlu gesture; X:her özellik için sekme |
| Renk | P0:RGB sayı girişi; P0:hex girişi; P0:renk seçici; P0:kanal testi; P1:palet düzenleme; P1:renk geçmişi; P1:renk isimleri; P2:OKLCH edit; P2:gradient stop edit; X:zorunlu renk algısı testi |
| Efekt keşfi | P0:arama; P0:metadata parametreleri; P0:parametre açıklaması; P0:default reset; P1:kategori; P1:favori efekt; P1:benzer efekt; P1:duraklatılan thumbnail; P2:yerel mood önerisi; X:AI zorunlu öneri |
| Bölge | P0:aralık validasyonu; P0:bölge adı; P0:seçili bölge metni; P1:renkli aralık barı; P1:gruplama; P1:reverse/mirror; P1:çakışma uyarısı; P2:katman sırası; P2:blend inspector; X:otomatik rastgele bölümleme |
| Sahne | P0:adıyla kaydet; P0:save ACK; P0:scope seçimi; P0:uygulanmayan bölge politikası; P1:duplicate; P1:scene diff; P1:etiket; P1:geri al silme; P2:sahne versiyon geçmişi; X:sınırsız cloud gallery |
| Zaman | P1:basit playlist; P1:duration birimi; P1:transition; P2:cue list; P2:timeline; P2:keyframe; P2:loop region; P2:snapping; P2:easing editor; X:cihaza frame-by-frame timeline polling |
| Önizleme | P0:simülasyon etiketi; P0:preview stop; P0:visibility pause; P1:gerçek frame; P1:1D mapping; P1:downsample; P1:frame age; P2:WebGL; P2:2D mapper; X:zorunlu kamera |
| Kurulum | P0:dil; P0:cihaz kimliği; P0:setup secret; P0:ağ tarama; P0:gizli SSID; P0:ağ rollback; P0:IP fallback; P0:kurulum progress; P1:QR erişim; X:hesap zorunluluğu |
| Donanım | P0:board profil; P0:pin validation; P0:LED count; P0:color order; P0:PSU bütçesi; P0:düşük ışık testi; P0:Stop; P1:ilk/son piksel; P1:wiring yardım; X:otomatik tehlikeli pin tahmini |
| Güvenlik | P0:rol ayrımı; P0:session expiry; P0:origin kontrol; P0:CSRF savunma; P0:rate limit; P0:gizli veri maskeleme; P0:fiziksel recovery; P1:session listesi; P1:yerel güvenilen HTTPS; X:global admin unlock |
| Bağlantı | P0:offline indicator; P0:last seen; P0:revision; P0:ACK; P0:reconnect; P0:epoch; P0:conflict dialog; P1:stream owner; P1:client listesi; X:offline güç komutu otomatik replay |
| Erişilebilirlik | P0:label; P0:focus; P0:kontrast; P0:44 px hedef; P0:klavye; P0:reflow; P0:reduced motion; P0:renk dışı status; P1:screen reader preview özeti; X:yalnız drag-drop |
| Yerelleştirme | P0:TR; P0:EN; P0:string ID; P0:Intl format; P0:uzun string reflow; P1:RTL altyapısı; P1:dil export workflow; P1:glossary; P2:community translations; X:runtime cloud çeviri |
| Depolama | P0:checked save; P0:version schema; P0:rollback; P0:quota uyarısı; P0:explicit save; P1:backup; P1:restore diff; P1:draft export; P2:scene import compatibility; X:slider her adım flash write |
| Performans | P0:gzip build; P0:hashed asset; P0:bounded queue; P0:system font; P0:coalesced slider; P0:lazy advanced; P1:dynamic import; P1:worker; P2:Brotli ölçümü; X:runtime gzip |
| Tanılama | P0:anlamlı hata kodu; P0:recovery page; P0:firmware sürümü; P0:API compatibility; P1:heap watermark; P1:FPS/dropped frame; P1:redacted export; P1:Wi-Fi RSSI; P1:storage capacity; X:zorunlu telemetry |
| Çoklu cihaz | P1:manual IP; P1:stable device id; P1:mDNS host; P2:gateway discovery; P2:grup sahne; P2:per-device result; P2:clock sync status; P2:layout canvas; P2:role per device; X:browser UDP scan varsayımı |
| Otomasyon | P1:boot scene; P1:timer; P1:schedule editor; P1:timezone; P1:automation owner; P2:HA integration; P2:MQTT UI; P2:dry run; P2:conflict policy; X:bulut otomasyonu zorunlu |
| Stüdyo ve kapsam | P2:edit/operate ayrımı; P2:layer lock; P2:undo history; P2:A/B comparison; P2:asset import validator; P2:capability cost badge; P2:deterministic seed; X:arbitrary uploaded JS; X:3D dashboard dekorasyonu; X:marketplace ilk sürüm |


Toplam: 200; P0 84, P1 57, P2 36, elenen 23. P0 adayı her zaman ayrı ekran/feature değildir; çoğu sistem gereksinimi. Örneğin no-cloud, reduced motion ve rollback temel ilkedir. X gerekçeleri sırasıyla dekorasyon, güvenlik, yanlış varsayım, flash aşınması, gecikme, zorunlu servis, erişilemez etkileşim veya doğrulanmamış fayda. P1/P2 feature flag ve bütçe kapısı.

### Uygulama sırası (tahmini bağımlılıklar; takvim vaadi değil)
- G0: cihaz capability / security / revision contract ve gerçek kart/partition seçimi.
- G1: aynı görevli frontend POC, statik gzip, recovery, WCAG kontrol bileşenleri.
- G2: onboarding ve kontrol + hata kurtarma; elektrik/güç ve state testleri.
- G3: sahne/segment/efekt, backup, preview; WLED regresyon karşılaştırması.
- G4: gerçek kullanıcı görev testi, soak, OTA cache/rollback; P0 release gate.
- G5: ölçüme bağlı stüdyo, timeline, çoklu cihaz, PWA ve gateway. Her adım önceki gating sonuçlarını geçmeli.

### Ölçülebilir kabul kriterleri (tamamı hedef, ölçülmedi)
| ID | Görev / ölçüm | Hedef | Protokol |
|---|---|---|---|
| UX01 | İlk kurulum | ≥90% yardım almadan; medyan ≤3 dk | en az 12 novice, sıfırdan, güvenli board |
| UX02 | Güç, renk, parlaklık | ≥95% başarı, güç 1, renk ≤2, slider 1 eylem | novice+advanced, günlük görevler |
| UX03 | Mevcut sahne kaydet | ≥90%, ≤3 eylem | yeniden başlatınca kalıcılık doğrula |
| UX04 | 2 bölge tanımlama | ≥90%, medyan ≤60s | 12 advanced, hatalı bounds dene |
| UX05 | Yanlış Wi-Fi kurtarma | ≥90%, veri kaybı 0 | SSID yok/yanlış şifre/AP timeout |
| UX06 | Conflict anlamı | ≥90% doğru karar | 2 client + automation injection |
| UX07 | Profesyonel cue | ≥90% doğru 3 cue ve stop | 12 profesyonel, sim vs real |
| UX08 | SUS | medyan ≥80 (anket hedefi) | her profil ayrı dağılım, ham veri anonim |
| UX09 | WCAG | P0 akışta AA ihlali 0 | axe + manuel AT, keyboard, zoom |
| UX10 | Yerellik | WAN kapalı tüm P0 kontrol | DNS ve external request log; 0 zorunlu dış istek |
| UX11 | UI cold/warm | p95 ≤2.5s / ≤1s | 1 Mbit/s, 80 ms RTT emülasyon; gerçek LAN ayrıca |
| UX12 | Input | p95 visual feedback ≤100ms; authoritative ACK ≤200ms | referans yerel ağ, 2 client, render aktif |
| UX13 | Asset | initial gzip ≤80 KiB, P0 ≤200 KiB | üretim build report; 4M/16M partition |
| UX14 | RAM/render | ek heap ≤24 KiB TLS hariç, p99 frame artışı ≤5%, drop <1% | 100/300/600/1000/2000 LED, desteklenen config |
| UX15 | Preview | ≤4 KB/s/client payload, frame age p95 ≤300ms | 128 RGB 10Hz; 2 abonelik |
| UX16 | Reconnect | stabil LAN döndükten p95 ≤3s, state eşit | 100 disconnect, reboot epoch |
| UX17 | Durability | başarısız kayıt başarı görünümü 0 | 100 fault/power-loss denemesi, checksum/reboot |
| UX18 | OTA | karışık build asset/state 0 | eski tab, A/B upgrade/rollback, cache |
| UX19 | Güvenlik | auth bypass, secret log, invalid pin mutation 0 | API/WS/CSRF/Origin/oversize/role test |
| UX20 | Soak | 24h crash/watchdog 0, heap sürekli düşmez | 2–4 client, slider spam, preview, render |

Örneklem başlangıç 36 (12/profile), ölçülen sonuç yok; küçük örneklemde %90 eşiği 11/12 olarak yorumlanır, güven aralığı ve hata dağılımı raporlanır. WLED karşılaştırmalı within-subject test sırası dengelenmeli; benchmark mobil Chrome/Android, iOS Safari, desktop Chrome/Firefox/Edge; düşük seviye telefon dahil. 30 tekrar/koşul başlangıç, percentile güvenilirliği için 100+; sıcak/soğuk cache, RTT, RSSI, board/SDK/firmware SHA, LED sayısı, client count kaydedilir. Cihazda 24 saat soak ve donanım laboratuvarı, güç ve pin güvenliğini doğrular. Sonuçlar medyan/p95/p99 ve hata sayısı olarak saklanır; başarısız veya unsupported durumlar dışlanmaz.

## Kaynak ve ilişki kaydı
Luma arşivinin incelenen blob kimlikleri: 01 2b283f0bf7de96bd107e090ebf3589dcdf986281; 02 cddbee7b6da8900e5b1c11a9d472eb6ef8418785; 03 9c7fbd387971ee77fdf73993336609e89da1f192; 04 540dff39ca2d5d734a68149f97ee938be6cd0f6c; 05 996ef391c918f036d14e843a1102c87354fd17d0; 06 384ba3f106c6f570335534ad778e8a4b4ac767a7; 07 8fe770210394526ab2d588c1865a544ac2c881c7; INDEX f98f8d8bb3c9ecb1086ccacf5a755ea5f806c8e3. Bunlar commit SHA değildir. Özellikle 03 güvenlik ilkeleri ve 06 state/render ayrımı, 05 kart farkları, 04 metadata ve stable effect key bu tasarıma taşındı. Önceki arşivde doğrulanmamış CVE iddiası tekrar edilmedi.
WLED stable blob: index.htm 09207f06d6a3329bd5defada69ebaf16b7aac20e; index.js da73a0e5eba2f8751ced0ec9a91ef61065eebb54; settings_leds.htm 03fae259c4ce3f8473ebbba29a886a2430cc36ca; settings_wifi.htm d06d50108749a7286d4ed312e7d5e61c18392d9e; tools/cdata.js 5ae7088b3ebfca9a1b87f23bf94f8df1f48dbe6d; ws.cpp 6e9038c10160b7a6e0f287ae0b4f45e419645b2b; wled_server.cpp 0b4d0fb54678986384d65421e64f776c7439c1f8. Kaynak linkleri ilgili bölümlerde. Upstream kod kopyalanmadı; lisans değerlendirmesi uygulama aşamasında ayrı.
Ek referanslar: [WLED JSON API](https://kno.wled.ge/interfaces/json-api/), [WLED custom features](https://github.com/wled/WLED-Docs/blob/main/docs/advanced/custom-features.md), [SignalRGB layout](https://docs.signalrgb.com/guides/device-configuration/about-layouts/), [QLC+ Virtual Console](https://docs.qlcplus.org/v5/virtual-console).

## Kapanış
28–37 başlıklarının her biri için araştırma, öneri ve doğrulama yöntemi mevcut. Fakat tüm rakiplerde gerçek cihazla işlem sayımı, geniş sistematik şikayet taraması, eşdeğer framework üretim build'leri, ESP32 HIL ölçümü ve kullanılabilirlik/AT testleri yapılmadı. İlk Deep Research metni erişilemediği için birebir korunduğu iddia edilemez. Bu belge karar girdisi olarak kullanılabilir; release veya nihai frontend seçimi için G0–G4 kapıları açık. Başka research dosyaları ve ortak INDEX değiştirilmemelidir.
