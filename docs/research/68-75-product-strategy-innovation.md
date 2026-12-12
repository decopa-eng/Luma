# 68–75 — Luma ürün stratejisi, inovasyon ve özellik seçimi
Tarih: 2026-12-12. Araştırma girdisi: Luma main `f27c464527f3f4c56a26d5874e6b258290cf3aef`. Durum: kaynak temelli tasarım/karar önerisi; üretim onayı veya uygulanmış firmware değildir.

## Yöntem ve kapsam
Önceki 14 araştırma dosyası (01–07, altı 08–67 grup, 78–92) GitHub'dan sabit HEAD üzerinden alındı; başlıklar, karar/kapanış ve ilgili teknik sözleşmeler incelendi. Önceki tüm ham kaynakları veya her satırı bağımsız doğruladığımız anlamına gelmez. Bu çalışma eski sohbet raporunun birebir kurtarılması değil, eksik ürün araştırmasının yeni yürütülmesidir. Bağımsız kullanıcı görüşmesi ve rakip donanım ölçümü yapılmadı; kullanıcı profilleri hipotez. Hedef: mevcut ESP32+WS2812B+INMP441, yerel ve güvenli çalışma, gereksiz karmaşıklık yok. [76 denetim](76-independent-technical-audit.md), [77 blueprint](77-LUMA-MASTER-BLUEPRINT.md), [kararlar](FEATURE_DECISIONS.md).

## 68. Güvenli WLED'den geçiş
WLED resmi [settings](https://kno.wled.ge/features/settings/), [presets](https://kno.wled.ge/features/presets/) ve [JSON API](https://kno.wled.ge/interfaces/json-api/) sayfaları JSON backup/preset, command ve sürüme bağlı palette ID davranışını gösterir. WLED zaten iyi bir preset/backup sistemi sunar. Luma'nın farkı güvenli preview ve sürüm bilinçli, sınırları açık import olabilir.
| Girdi | Yaklaşım | Neden / sınır |
|---|---|---|
| on, bri, RGB col | statik, strict tip ve 0..255 | renk uzayı/gamma farklılığı optik eşleşme değildir |
| start/stop, id | half-open aralık, target capability, stable new ID | WLED sayısal slot Luma kimliği değil |
| fx=0 | bilinen v16 Solid için aday | farklı fork/sürüm fixture şart |
| fx, pal (diğerleri) | sürüm+build effect/palette kataloğu ve semantik eşleme | dinamik ID ve özel palette; isim benzerliği tek başına yeterli değil |
| sx/ix, c1..3, transitions | parametre birimi/semantik eşleşme varsa explicit dönüşüm | sayı aynı olsa da davranış farklı |
| playlist/preset refs | iki geçişli kimlik eşleme, dangling/cycle kontrolü, dry run | hiçbir command çalıştırılmaz |
| win/http macros, random fx, per-pixel i | review/reject başlangıçta | imperative/dynamic command, otomatik ağ erişimi yok |
| cfg hardware/LED/pin/power | yalnız okunur öneri; yeniden donanım admission | eski pin ve güç limiti yeni kartta güvenli değil |
| wsec, password, MQTT/OTA secrets | import dışında | yeniden provisioning, log/export redaction |

UX: kullanıcı orijinal WLED backup'ını cihaz dışında saklar, firmware'i değiştirmeden export eder. Luma import dosyasını yerel tarayıcıda sınırlı parse eder, cihaz da independently validate eder. Upload max başlangıç 64 KiB, max 8 segment/64 preset aday (capability daha düşük olabilir); daha büyük dosya otomatik kesilmez. Duplicate key, UTF-8, depth, unknown key, integer range, malformed JSON kontrolü. ID eşleme tablosu ve missing effects listesi. Preview kategorileri EXACT SEMANTIC / APPROXIMATE / UNSUPPORTED / UNSAFE; kullanıcı seçmeden hiçbir değişiklik olmaz; staging, validate, explicit confirm, transactional commit, previous generation restore. Güvenli önizleme cihazı enerjilemez. Orijinal backup değiştirilmez; Luma state undo, WLED firmware'e geri dönme garantisi değil. Başka cihaza otomatik HTTP istekleri, pin aktivasyonu, parola taşıma yok. Migration compatibility matrix WLED v16.0.1 fixture ile başlamalı, 0.15.x, WLED-MM ve custom effects ayrı.

### Bu tur gerçekten çalıştırılan sınırlı örnek doğrulama
JavaScript referans predicate 22 fixture / 22 beklenen sınıf eşleşmesi: strict subset on,bri,seg,n; segment id/start/stop/fx/col; max 300 piksel, max 8 segment, fx=0, tek RGB triplet. Geçerli 3 aday (temel, power off, boş seg), 5 manuel review (numeric/non-numeric fx, win macro, playlist, rev), 14 reject (null/array, brightness bounds/fraction, string bool, range overflow/negative/empty, RGBW/negative/random color, duplicate segment id, invalid seg, long name). Model yalnız parse edilmiş nesnede sınıflandırma yapar; duplicate JSON key, byte length, UTF-8, real mapper, transactional storage ve actual WLED fixtures henüz test edilmedi. Boş segment kabulü yalnız no-op staging adayı; mevcut segment silmez. `candidate` fiziksel apply izni değildir. Reproduction: baseline {on:true,bri:128,seg:[{id:0,start:0,stop:300,fx:0,col:[[255,20,0]]}]}; vary each above, unknown top/segment key => review, invalid type/range => reject, known solid valid => candidate. A18 gerçek doğrulama kapısı.

## 69. Fikir üretimi ve eleme
Problem eksenleri: kurulum, günlük kontrol, görsel kalite, ses, otomasyon, recovery, geçiş, uzman düzenleme, güç, gizlilik. SCAMPER/TRIZ esintili işlemler: birleştir (audio snapshot+parametric), çıkar (cloud, per-frame flash), sadeleştir (one owner), yer değiştir (palette bake browser/build), sınırla (admission), geri al (generation). 10 problem x 6 işlem x 5 kaynak profili teorik 300 kombinasyon; bunların tümünün ayrı değerlendirildiği iddia edilmez. Gerçek tekil değerlendirme bu tur [50 aday](FEATURE_DECISIONS.md); önceki UI 200 aday, ses 15 algoritma, renk ve network katalogları ayrı kaynak; toplama yapıp mükerrer fikir sayısı uydurulmadı.
Puan hipotezi 3*değer+2*uygunluk−maliyet−2*risk, her eksen 1..5; değer ve uygunluk yüksek iyi, maliyet/risk yüksek kötü. Bu ölçülmüş pazar metriği değil. Zorunlu güvenlik/gizlilik ve INMP441 şartları puanın üstünde; güvenlik veto, bağımlılık ve acceptance her zaman gerekli. Sensitivity: value ağırlığı 2..4, risk 1..3 olursa ranking değişebilir; bu nedenle MVP yalnız puana göre seçilmedi. Benzer fikirler birleştirildi; F01–F50 kararları ve test izleri ayrı dosyada. No-code graph vs curated mapping: önce metadata ve 1..4 bağlantı, graph ölçüm sonrası. Otomatik BPM vs hızlı envelope: basit P0, tempo deneysel P2. Daha az ama güvenilir özelliğin kullanıcı değeri varsayımı A/B doğrulama ister.

## 70. Kullanıcı ve rakip ihtiyaçları
| Profil (hipotez) | Job-to-be-done | Başarı ölçütü (hedef) | Risk |
|---|---|---|---|
| İlk kurulum | kartı güvenle bağla, renk seç | setup ≤5 dk ölçüm hedefi; profil hatasında output yok | donanım bilgisi eksik |
| Günlük ambient | bir dokunuşta sahne, parlaklık | ≤2 etkileşim; WAN yokken kullanım | yanlış kapsam |
| Müzik | mikrofonu aç, duyarlı ama konforlu ışık | calibrate ≤3 adım; p95 audio-to-light ≤100 ms referans | clipping/gürültü |
| HA kullanıcısı | otomasyon/availability, bir ışık | tutarlı on/off/brightness, duplicate komut safe | broker yok |
| WLED geçişi | preset/segment değerini kaybetme | import dry-run tüm unsupported alanları raporlar | sayısal fx/pal |
| Uzman | düzenleme, diagnostik, export | stable ID, no blocking control, redacted bundle | UI karmaşası |
| Kurulumcu | güç ve hata teşhisi | bilinmeyen profil output yok, fault reason | tahmini akımı gerçek sanma |

Rakip kanıtları: [WLED web UI](https://kno.wled.ge/basics/web-ui/) preset, playlist, status ve tahmini akımı zaten sunar; [boot-loop recovery](https://kno.wled.ge/advanced/bootloop-recovery/) backup restore zaten mevcut; [Pixelblaze patterns](https://patterns.electromage.com/) programlanabilir pattern ve sensör tepkileri; [sensor board](https://electromage.com/docs/sensor-expansion-board) ses/ışık/hareket; [LedFx DDP](https://docs.ledfx.app/en/v2.0.58/configuring.html) PC tabanlı ses/stream; [HA MQTT light](https://www.home-assistant.io/integrations/light.mqtt/) color_mode/discovery. 28–37 UX raporundaki issue örneklemi ve ticari Hue/Govee/Nanoleaf değerlendirmeleri kullanım hipotezi sağlar, temsili araştırma değil. WLED 16 segment blend, preset, audio, recovery içerir; bunlar özgün yenilik diye pazarlanmaz. Önerilen farklılaşma: sağlam onboarding, visible applied/durable state, açık hata nedeni, safe import, privacy-first INMP441, kaynak admission ve güvenli downgrade. A/B karşılaştırma aynı kart/strip/scene/firmware build, eşit güç ve ağ, ölçüm + kullanıcı görevleri; veri yoksa 'WLED'den daha iyi' iddiası yok.

## 71. Kaynak/maliyet modeli
CPU: per-frame render O(N*katman), mapping O(N), wire süre N*24*Tbit; DSP FFT O(Nfft log Nfft), ortak analyzer; TLS/network parse bounded. RAM: linear RGB16 composite 6P + iki RGB8 TX 6P, segment buffer/transition ek; 300 px 3600B, 1000 px 12000B bu iki sınıf toplamı, gerçek heap değil. Audio default ek plan 31752B (78–92 D10); RMT örnek 4096B symbol buffer; 1000px toplam bu üç kalem 47848B, stack/TLS/FS/driver ve katmanlar hariç, audio içinde kendi stack dahil. Internal/PSRAM/DMA capability ayrı; 40KiB free post-peak rezerv hedef. Flash 16MiB örnek bütçe; 2x5MiB OTA slot ve 4MiB user data leaves 2MiB diğer overhead/reserve, sadece taslak; actual offsets/image/signature ölçülmeli. UI gzip ≤200KiB hedef, başlangıç 80KiB; no CDN. Feature cost estimate qualitative, zorunlu güvenlik düşük puan alsa da çıkarılmaz. Bir özellik başka opsiyonel özelliği sığdırmıyorsa admission reject; core degrade veya user-visible profile seçimi, silent truncation yok.

## 72. Bağlama duyarlı aydınlatma
Yerel valid-clock timer, quiet hours, explicit microphone enable/quiet calibration, sahne seçimi ve manuel override. State arbitration: hardware fault veto > user OFF/mute > authorized manual scene > explicit lease > scheduled rule > default. Manual override TTL ve clock invalid olduğunda davranış UI'da görünür; missed timers default skip, catch-up yalnız explicit. Event engine bounded rule count, edge triggers+debounce+hysteresis, cooldown, loop guard ve idempotency; örneğin ses seviyesi 5s boyunca yüksekse kullanıcının etkinleştirdiği ambient scene değişir; ham ses veya semantic surveillance yok. Ritim tahmini yüksek belirsizlikte geçerli gösterilmez. P1 local contextual rules; hareket/ışık sensor yoksa özellik unknown, uydurma değer yok.

## 73. Enerji ve uyarlanabilir çalışma
P=V*I; enerji Wh = integral(P dt)/3600 (W*s). Örnek 5V, 300x55mA worst-case varsayım 82.5W LED, 8 saat 660Wh; 30% elektriksel duty varsayımı 198Wh sadece doğrusal yük bileşeni, idle+PSU kaybı ve kod/akım nonlinearity ayrı. 300px 60fps hedef; 600px 1.30us bit +350us reset tek hat teorik 52.44fps; 1000px 31.70fps. Düşük FPS/preview abonesi sınırı CPU/radio yükünü azaltabilir, LED son karede güç çekmeye devam eder; FPS düşürmek LED enerjisini otomatik düşürmez. Power clamp post-calibration ve sonrası dither bound; sensorless model estimate, actual INA226 P1 ve independent fusing. Manual brightness cap, quiet schedule, audio disabled stops capture, bounded rendering idle wake; adaptif profil UI'da açıklanır, güvenlik limitini asla yükseltmez.

## 74. Yerel üretken efekt
P1 deterministic seed, time-based palette/noise, bounded particle pool, scene parametrization, shared audio bands -> speed/color/energy mapping; node DAG P2 yalnız acyclic graph, typed edges, node count/memory/op budget, no network/file access or arbitrary code. Kullanıcı template seçer, seed kaydedilir; aynı build/seed/time profile ile mantıksal reproducibility hedefi, fiziksel optik eşitlik değil. No ML inference requirement. Tempo, semantic recognition ve gerçek stereo tek mono mic ile garanti değil; reject speech recognition, cloud generation. Safety output clamp and flash comfort policy independent.

## 75. SDK ve sürdürülebilirlik
Stable semantic effect key, schemaVersion, param units/ranges, feature requirements, maximum memory/operations, migration notes, license provenance, reproducible seed; compile-time curated registry initially. Native plugin ABI dışarı açılmaz, sandbox iddiası yok. Later typed declarative manifest signed/distribution review; unknown/missing effects fallback explicit and non-destructive. Test fixture, changelog, deprecation policy, docs, CI lock/SDK/component hash, SBOM, issue templates and support window per released profile. Compatibility adapters separate, no fork copying without license review. New contributors need effect contract and host reference vectors, no flash writes/FFT/network inside effect. EUPL upstream and per-file third party license obligations separately checked before copying. Native Luma license decision explicit owner decision, no code license inferred.

## Kapanış
68–75 tanımlı masa başı araştırma çıktıları tamamlandı; 50 aday tekil karara bağlandı (P0 20, P1 12, P2 8, X 8, P3 2). Kullanıcı/rakip testi ve real hardware, full migration parser, production source/benchmark yok. Diğer araştırma verileriyle çelişkiler 76'da; uygulama kapıları 77 ve acceptance dosyasında. Ürün başarısı/üstünlüğü doğrulanmadı. Durum: COMPLETE WITH VALIDATION REQUIREMENTS (bounded desk scope).
---

# İkinci ürün stratejisi araştırması — bağımsız masa başı genişletmesi (2026-12-12)

**Durum: kısmi kaynak incelemesiyle genişletilmiş tasarım araştırması; üretim kararı veya tam bağımsız denetim değil.** Önceki 68–75 metni tarihsel araştırma kaydı olarak korunmuştur. Bu ekin yeni sayıları önceki 50 F-kararına veya UI araştırmasındaki 200 adaya eklenerek benzersiz özellik sayısı olarak sunulamaz. F01–F50 ve A01–A27 ortak dosyalarında değişiklik yoktur. Bu ekdeki yeni öneriler koşullu ürün hipotezleri, ortak kararlar yerine geçen onaylar değildir.

## 0. Girdi kapsamı ve çapraz doğrulama

Sabit depo başlangıcı: [b3630ee6dd997d5d75806b2cf3ddc2da657835ff](https://github.com/decopa-eng/Luma/tree/b3630ee6dd997d5d75806b2cf3ddc2da657835ff/docs/research). Hedef dosyanın başlangıç blob SHA'sı: `8e0674aecffb4717b804ea13e32f66f53ab4e5ba`. Dizin envanterinde 01–67'nin 13 dosyası, 68–77, 78–92 ve beş ortak kayıt mevcuttur; belirtilen zorunlu uzman raporu dosya düzeyinde eksik değildir. Bu tur 01–07 ve yedi uzman grubunun dosya içerikleri araçtan alındı; araç çıktı sınırları nedeniyle seçili bölümler, karar özetleri, başlıklar ve nicel sözleşmeler model tarafından incelendi. Özellikle UI, DSP ve diğer büyük dosyaların her satırını ayrıntılı okuduğumuzu iddia etmiyoruz. Eski raporun tam metni incelendi ve korundu. 76/77 ve iki ortak karar/kabul kaydının seçili bölümleri okundu; INDEX, ROADMAP ve RISK_REGISTER bu tur yalnız envanter düzeyinde doğrulandı. Deep Research kullanılmadı; eski araştırma oturumunun kayıp tam metni geri kazanılmış değildir.

| Girdi | Bu tur incelenen alan / stratejik sonuç | Durum |
|---|---|---|
| [01](01-wled-overview.md) | WLED zaten güçlü preset, segment, ağ ve ses ekosistemi sunuyor; özellik eşitliği doğru KPI değil | seçili metin |
| [02](02-wled-source-architecture.md) | registry, segment semantics, render/realtime, config ve kaynak sahipliği; import adaptörü core'dan ayrılmalı | seçili metin, L39–51 |
| [03](03-wled-security-reliability.md) | checked persistence, session ayrımı, fuzz ve rollback; teyitsiz CVE iddiasını tekrarlama | seçili metin |
| [04](04-wled-effects-usermods.md) | build'e bağlı effect ID, metadata, shared audio, callback resource policy | seçili metin, L100–125 |
| [05](05-wled-hardware.md) | MCU bütçesi kapasite garantisi değil, pin/lot/güç admission | seçili metin, L70–90 |
| [06](06-luma-design-directions.md) | tek output, native state, yerel UI; audio P2 tarihsel öneri | metin |
| [07](07-wled-related-projects.md) | LedFx, MoonModules, mobil/desktop ekosistem; eski lisans/aktivite sayıları yeniden doğrulanmadı | seçili metin, L55–90 |
| [08–17](08-17-firmware-architecture-performance.md) | L7, L213–257, L472–542 ve §21: RMT kaynak sınırı, ölçüm, modern lot timing, tek owner | hedefli |
| [18–27](18-27-effects-color-rendering.md) | §27 L327–374 ve Ek A/C/H: deterministic primitives, clamp, temporal dither deneysel | hedefli |
| [28–37](28-37-ui-ux-web-application.md) | §32, UX13/14, AA–AE: vanilla başlangıç, 80/200 KiB, preview, kullanıcı testi kapsam dışı | hedefli |
| [38–47](38-47-network-automation-integrations.md) | §0, §38–40: native control, DDP kira/coverage/timeout ve scoped adapter | hedefli |
| [48–57](48-57-hardware-electronics.md) | L1–28: qualified board/lot, 5 V dağıtım ve bağımsız koruma; ölçüm ve tahmin ayrımı | hedefli |
| [58–67](58-67-security-reliability-quality.md) | G07/G08, §26/33/34: 40 KiB reserve, 24 KiB contiguous, no insecure fallback; actual deployment gate | hedefli |
| [78–92](78-92-inmp441-i2s-dsp-audio-reactive.md) | D01–D09, §19.6/21/22: shared 24 kHz STFT, mute, stale, no BPM guarantee | hedefli |
| [76](76-independent-technical-audit.md), [77](77-LUMA-MASTER-BLUEPRINT.md), [F](FEATURE_DECISIONS.md), [A](ACCEPTANCE_CRITERIA.md) | çelişki kayıtları ve ortak release kapıları | hedefli |

Açık kalan literatür doğrulaması: tüm önceki harici alıntıların bağımsız tekrarı, bütün büyük raporların satır satır incelemesi ve WLED sürüm/build bazında gerçek export örnekleri. Kullanıcı daha önce fiziksel prototip, ek test ortamı, gerçek katılımcılar ve bağımsız denetim sağlamayacağını belirtmiştir (28–37 AA; 58–67 §33). Bunlar masa başı teslim için tekrar istenmez; üretim güvenlik, performans ve kullanıcı üstünlüğü kanıtı olarak da kullanılamaz.

## 68. Ürün tezi ve geçiş stratejisi

**Konumlandırma önerisi:** Luma bir efekt koleksiyonu değil; kurulumu denetlenebilir, görsel davranışı tekrarlanabilir, kişisel veriyi cihazda tutan ve yanlış durumda güvenli davranan yerel aydınlatma kontrol sistemi. Ana vaatler doğrulanana kadar pazarlama iddiası değil. Önce mevcut donanımı koruyan WLED kullanıcıları ve günlük ev kullanıcıları, ikinci olarak müzik/HA; profesyonel gösteri ve devasa matrisler ilk hedef değil. Ticari fiyat, pazar büyüklüğü, gelir ve edinim oranı verisi yok; bunları uydurmak yerine hedef kitle hipotezleri kullan.

### Geçiş yolculuğu ve protokol

1. **Keşif:** dokümantasyonda desteklenen board/LED/firmware kombinasyonu, olmayanlar açık. Bağlantı veya donanım kimliği bilinmiyorsa deneme sadece sanal/offline önizleme. Kullanıcıya otomatik firmware yazma yok. WLED ayarlarının yedeği cihaz dışında tutulur; flash imajının geri yüklenebilirliği ayrı donanım süreci.
2. **Dışa aktarma:** kaynak firmware sürümü, build ID ve effect/palette katalogları kullanıcıdan alınan dosyalarla eşleştirilir. Export dosyası hash'i isteğe bağlı yerel doğrulama; orijinal değişmez. Kimlik bilgileri ayrı; import sadece allowlist verisi.
3. **Ön inceleme:** tarayıcıda güvenilmeyen metin olarak bounded parse, duplicate keys tespiti, dış kaynak/HTML/URL çalıştırma yok. Cihaz ayrıca bağımsız schema, yetki, revision ve kaynak kontrolü yapar. Başlangıç 64 KiB ham dosya, max depth 12, max 8 segment/64 preset birer aday bütçedir; gerçek kapasite daha dar olabilir. Sıkıştırılmış arşiv ilk sürümde yok.
4. **Normalize:** sayıların string/float/bool ile karışması, renk formatı, geometry, mapping, WLED build kataloğu; segment/preset referansları iki aşamalı. Eksik alan eski değeri koruma mı yeni varsayılan mı açıkça belirtilir. WLED fx=0 dışındaki ID'ler yalnız sürüm/build fixture eşleştirmesiyle; paletler de aynı. Unknown alanlar sessizce düşürülmez; kullanıcı açısından exact/approximate/unsupported/unsafe.
5. **Dry run:** hangi hedef nesne, hangi alan, eski/yeni değer, sebep, kaynak tahmini. Output, Wi-Fi, mikrofon, power cap, GPIO, OTA, remote macro ve ağ isteği hiçbir şekilde kendiliğinden etkinleşmez. Import planı digest + kaynak ve hedef revision ile bağlanır; stale plan reddedilir. Özellikle eksik brightness alanı mevcut parlaklığı değiştirmez.
6. **Uygula:** kontrol/admin yetkisi, hedef revision, disk kapasitesi, safety veto ve memory admission; staging/validate/commit, tek owner. LED değişikliği ayrı açık kullanıcı eylemi. Save fail UI'da failed, applied ≠ durable. Undo önceki uyumlu Luma generation; güvenlik nedeniyle düşürülemeyen firmware'e geri dönüş vaadi yok.
7. **Geri kazanım:** report (secrets olmadan) indirilebilir, kaybolan effect isimleri ve manual replacements gösterilir; kaynak dosyaya dokunulmaz. Native export/import önce; WLED statik alt kümesi F19/A18 P1. Legacy JSON adapter F20/A19 ayrı, varsayılan kapalı; HA native WLED entegrasyonunun Luma'yı otomatik tanıyacağı iddia edilmez.

Örnek dönüşüm: WLED {on:true,bri:128,seg:[{id:0,start:0,stop:100,fx:0,col:[[255,80,0]]}]} + doğrulanmış katalog → Luma scene with RGB, stable new segment key and interval [0,100); ancak optik eşitlik yok. fx custom=200 bilinmiyorsa manuel eşleme; makro/URL reddi; donanım/pin yalnız not. Playlist aynı preset'i referans verdiğinde iki aşamalı resolve ve cycle guard; P1 statik altküme başlatılır, playlist sonradan. Önceki 22 soyut predicate fixture'a ilaveten gerçek export corpus için v0.15.x, v16.x, fork, RGBW, invalid ranges, unknown IDs, partial presets, duplicate IDs/keys, cross-version references, stale revision, full storage ve power loss senaryoları zorunlu; henüz gerçekleştirilmedi.

**Edinim ve aktivasyon (telemetrisiz):** doküman/screenshot → özellik uyumluluk kontrolü → kurulum sihirbazı → ilk renk → sahne → opsiyonel yerel ses → export/recovery. Yerel cihazda göstergeler (kullanıcı silinebilir) ve açık rıza ile anonimleştirilmiş test sonuçları; analytics beacon, hesap, cihaz fingerprint veya WAN zorunluluğu yok. Dönüşüm ölçümleri ancak gönüllü cohort ile: uygun cihazların ilk geçerli sahneyi kaydetme oranı, dry-run sonrası doğrulanmış import oranı, 7 günlük gönüllü devam oranı, 100 deneme başına support vakası. Sıfır katılımcıyla bu oranların hiçbiri hesaplanamaz. Go/no-go: öncelikle safety/recovery ve günlük görev tamamlanmalı, ardından göç edinimi.

## 70. Kullanıcı sorunları — yeni dış kanıt ve karşılaştırma

2026-12-12 web kaynak taraması; aşağıdaki hata bildirimleri tekil raporlardır, prevalans veya güncel tüm sürümlerde çözümsüzlük kanıtı değildir. Issue fix/close ve tüm ilgili PR zinciri bu tur bağımsız denetlenmedi.

| Kanıt | Gözlem | Luma hipotezi / karşıt argüman | Test |
|---|---|---|---|
| [WLED #3762](https://github.com/wled/WLED/issues/3762) | preset silme sonrası kaydetme/yükleme sorunu bildirildi | generation ve checked commit; WLED düzeltmiş olabilir, bu bir regresyon fixture | A09/A18: son preset silme + dolu flash + reset |
| [WLED #5832](https://github.com/wled/WLED/issues/5832) | v16.0.1 ve INMP441'de çok hassas tepki iddiası | quiet calibration, clip/noise/stale durumları; fiziksel mic/EMI de sebep olabilir | A04–06: quiet/noise/music, optik latency |
| [WLED #5840](https://github.com/wled/WLED/issues/5840) | geliştirme sürümünde mobil preset dropdown boş bildirimi | semantik HTML, schema/capability loading/error; beta sorunu stable'a genellenmez | A11/A12: Android/iOS/desktop, reconnect |
| [WLED #5945](https://github.com/wled/WLED/issues/5945) | C5 band değişiminde reconnect crash bildirimi | output ağdan bağımsız, bounded recovery; C5 Luma MVP değil | A08/A11: destekli S3/ESP32 ağ kesintisi |
| [WLED #5562](https://github.com/wled/WLED/issues/5562) | factory reset sonrası override kalması bildirimi | reset kapsamını önceden açıkla, generation ve defaults | A09: full reset vs network-only restore |
| [WLED #4280, #4401, #4390](https://github.com/wled/WLED/releases) | release notlarında ayar UI/pixel OFF/preset problemleri | upstream bu sorunları ele alıyor; rakibe haksız negatif etiket değil | A01–03: OFF, save/reboot ve stale state |
| [Resmi FAQ](https://github.com/wled/WLED-Docs/blob/main/docs/basics/faq.md) | kaybolan segmentler, bağlantı ve flicker için destek açıklamaları | kaynak nedeni ve adım bazlı tanı; yazılımla hatalı kablo tamir edilmez | A13/A14: doğru sebep/unknown ayrımı |
| [Resmi presets](https://github.com/wled/WLED-Docs/blob/main/docs/features/presets.md) | yedek, farklı save scope, büyük preset dosyasında düzenleme maliyeti | diff/transaction, no hidden mutation; WLED backup zaten mevcut | A18 ve flash wear/workload |
| [HA WLED integration](https://www.home-assistant.io/integrations/wled/) | WebSocket push ve JSON API, preset yoluyla çok renk | Luma scoped native MQTT/adapter; iki ekosistem aynı değil | A19/A20, gerçek HA ile |
| [WLED audio docs](https://github.com/wled/WLED-Docs/blob/main/docs/advanced/audio-reactive.md) | mic/line/network/PC ses seçenekleri | Luma local mic şartı yeni kategori değil; actual mute/validity ve calibrated UX hedefi | A04–06 |

Rakiplerin işlevi var diye Luma'nın çözümden vazgeçmesi gerekmez; üstünlük ölçümleri yok diye varmış gibi de davranılmaz. Önerilen farklılaşma tek özellik değil, uçtan uca hata önleme + geri dönüş + açıklanabilir kontrol birleşimidir.

| Referans | Güçlü tarafı / mevcut yetenek | Luma hangi boşluğu hedefleyebilir? | Vazgeçme gerekçesi |
|---|---|---|---|
| WLED | geniş efekt/cihaz/protokol topluluğu, preset/playlist, audio, recovery, native HA | dry-run import, visible applied/durable, resource admission ve privacy state | full parity pahalı ve zaten iyi çözülmüş |
| [Pixelblaze language](https://electromage.com/docs/language-reference/) / [sensor board](https://electromage.com/docs/sensor-expansion-board/) | pattern editörü, değişkenler, sound/light/motion sensörleri | kodsuz sınırlı scene grammar ve mevcut ESP32+mic | unrestricted interpreter yok; uzman esnekliği daha az |
| [LedFx DDP](https://docs.ledfx.app/en/v2.0.58/configuring.html) | harici ses/stream ve WLED çıkışı | local mic WAN/PC olmadan temel ambience, P1 DDP ile beraber çalışma | PC seviyesinde FFT/animasyon kapasitesi iddia edilmez |
| [ESPHome Light](https://developers.esphome.io/architecture/components/light/) | yapılandırılabilir ışık/renk/effect abstraction ve otomasyon ekosistemi | günlük kullanıcının cihaz üzerindeki düzenleme akışı | HA/YAML platformunu yeniden inşa etme |
| HA | ev çapında otomasyon | cihaz içi fail-safe kural, broker yokken devam | global otomasyonun sahibi HA; çifte rule engine çakışması |
| Hue/Govee/Nanoleaf | önceki 28–37 rakip incelemesi; bu tur yeni cihaz/özellik doğrulaması yok | UX benchmark adayı; ticari ekosistemle doğrudan üstünlük iddiası yok | donanım/servis maliyeti ve test yok |

### Segmentler ve öğrenme

| Segment / senaryo | Ana iş | İlerleme / başarı hipotezi | Öncelik ve alternatif |
|---|---|---|---|
| DIY ilk kurulum | ilk güvenli renk | 5 dk hedef, 3 ana adım, hatalı profile output yok | P0; doküman tek başına yeterli değil |
| WLED geçiş | sahneleri kaybetmeden dene | destekli statik fixtures %100 sınıflandırılır; unsupported görünür | P1; native preset'i önce elle kurabilir |
| Günlük ev / aile | aç/kapa, parlaklık, favori | iki etkileşim; erişilebilir basic ekran | P0; gelişmiş kontroller ayrı |
| Gece / hassas ışık | rahatsız etmeden ambience | quiet cap ve manuel OFF her durumda korunur | P0/P1; no medical safety claim |
| Müzik | mono mic ile ritme uygun tepki | calibration ≤3 adım, no raw PCM; p95 ≤100ms hedef | P0 envelope/bands, BPM değil |
| HA kullanıcı | ışığı otomasyonla kontrol | broker yokken local çalışır; duplicate komut safe | P1; standart MQTT |
| Kurulumcu | sorun kaynağını ayır | bounded test planı, export secrets-free | P0; ölçülmemiş elektriksel değer gösterilmez |
| Maker/developer | yeni effect/reproducible scene | versioned metadata, test vector, resource manifest | P1; compile-time registry |
| Gösteri uzmanı | zaman/senkronize büyük sistem | gerçek sender, network, clock, port stress | P2; harici LedFx/xLights kullan |

Araştırma yöntemi: görev analizi ve karşıt senaryo; yedi hipotez eski raporda, burada genişletilmiş dokuz segment (örtüşebilir). Gönüllü test mümkün olursa 5–8 formative katılımcı/ana segment başlangıç tasarımı (istatistiksel temsili örneklem değil); cihaz eş koşulları, görev sırası karşı dengeli, başarısızlık oranı, süre, yanlış komut, destek ihtiyacı, SEQ 1–7 ölçeği. Önceden başarı kuralı yazılır; zorunlu safety testleri kullanıcı tercihiyle geçilmiş sayılmaz. Kullanıcı testleri bu tur yok.

## 69. Sistematik inovasyon — çalıştırılmış kombinatoryal ön eleme

Bu tur ayrı bir JavaScript yürütmesinde gerçekten beş eksenli Kartezyen ürün dolaşıldı. Bunlar doğal dilde 23 bin ayrı icat değil; yapılandırılmış aday demetleri. Tekil mühendislik incelemesi sayısı aşağıdaki 36 kavramdır. Önceki F50 ve UI200 ile örtüşme olabilir; küresel benzersiz sayıya ulaşılmadı.

Eksenler (indeksler sıfırdan):
- P problem (12): kurulum, geçiş, günlük kontrol, görsel kalite, ses, otomasyon, enerji, recovery, entegrasyon, tanılama, uzman düzenleme, katkı.
- M mekanizma (10): rehber, preview, transaction, bounded rules, adaptive, seeded, diagnostics, adapter, manifest, recovery.
- C bağlam (8): ilk kullanıcı, WLED göçmeni, günlük ev, müzik, HA, uzman, kurulumcu, geliştirici.
- T tetik (6): manual, clock, audio, fault, network, build.
- R kaynak profili (4): core, audio, integration, sensor. Bunlar fiyat/ürün SKU değil, özellik bağımlılık etiketleridir.

**Gerçek sonuç:** 12×10×8×6×4=23.040 demet üretildi ve her birine sıralı ilk-red-kuralı uygulandı.

| Sıralı adım | Bu adımda elenen | Kalan |
|---|---:|---:|
| Kartezyen başlangıç | 0 | 23040 |
| Problem-mekanizma eşleşmesi | 13632 | 9408 |
| Problem ve mekanizma tetik uygunluğu | 5344 | 4064 |
| Kullanım bağlamı uygunluğu | 2492 | 1572 |
| Audio/ağ profil uyumsuzluğu | 342 | 1230 |
| Sensör/build kapsamı | 163 | 1067 |
| P,M,T anahtarıyla varyant birleştirme | 940 bağlam/profil varyantı | 127 grup |

Toplam kontrolü: 13.632+5.344+2.492+342+163+1.067=23.040. Bir grup tek özgün ürün fikri demek değildir. 1.067 demet bütün güvenlik/CPU/ürün değerini geçmiş değildir. 127 grup tümü ayrıntılı değerlendirilmiş değildir. Uzman tablosu 36 konsolide fikir üzerinde manuel değerlendirmedir; otomatik grupların bire bir çıktısı değil, mevcut uzman raporlarıyla birleştirilmiş temsilci tasarımlar. Eleme kuralları yargısal hipotez; potansiyel yanlış negatifler nedeniyle ret listesi kesin pazar sonucu değildir.

| P | kalan demet | P,M,T grup |
|---|---:|---:|
| kurulum |96|8|
| geçiş |126|14|
| günlük kontrol |81|9|
| görsel kalite |63|9|
| ses |33|11|
| otomasyon |138|16|
| enerji |120|10|
| recovery |108|12|
| entegrasyon |44|11|
| tanılama |132|9|
| uzman düzenleme |78|10|
| katkı |48|8|
| toplam |1067|127|

Yeniden üretim: indeks dizileri ve kurallar aşağıdaki araştırma algoritmasıdır (üretim kodu değildir). Her döngü P→M→C→T→R sırasıyla her demeti sayar; ilk başarısız kuralda o sayaç artar ve devam edilir; kalan için key=(p,m,t). Dış araç veya rasgelelik gerekmez.

```text
allowed = [[0,1,6,8],[0,1,2,7,9],[0,1,2,3],[1,4,5,8],[0,1,4,6],[2,3,4,6],[3,4,6,8],[0,2,6,9],[2,6,7,8],[0,1,6,9],[1,2,5,8],[1,6,8,9]]
triggers = [[0,3],[0,3,5],[0,1,3],[0,1,2],[0,2,3],[0,1,2,3,4],[0,1,3],[0,3,5],[0,4,5],[0,3,4],[0,2,5],[0,5]]
contexts = [[0,1,6],[1,5,6],[0,2,4],[2,3,5],[2,3,5],[2,4,5],[2,4,6],[0,1,6],[1,4,5,7],[0,3,6,7],[3,5,7],[5,7]]
mechanismTriggers = [[0,3,5],[0,2,3,5],[0,3,4,5],[0,1,2,3,4],[0,1,2,3],[0,1,2,5],[0,2,3,4,5],[0,4,5],[0,3,5],[0,3,5]]
reject 1 if m not in allowed[p]
reject 2 if t not in triggers[p] or t not in mechanismTriggers[m]
reject 3 if c not in contexts[p]
reject 4 if (t==2 and r!=1) or (p==4 and r!=1) or (t==4 and r!=2) or (p==8 and r!=2)
reject 5 if (r==3 and p not in [0,5,6,9]) or (t==5 and p not in [7,8,10,11,1])
else survivor; group by p,m,t
```

### TRIZ, SCAMPER, ters düşünme ve alternatifler

| Yöntem / çelişki | Fikir dönüşümü | Daha basit karşı seçenek |
|---|---|---|
| TRIZ önceden eylem | import dry-run / kaynak planı vs riskli canlı deneme | manual copy tek scene |
| TRIZ bölme | render, audio, network tek owner ayrı | küçük cooperative loop ancak latency ölçülürse |
| TRIZ feedback | gerçek applied/durable/TX ayrımı | yalnız ACK kolay ama yanıltıcı |
| TRIZ dinamiklik | quality governor, brightness cap sabit | statik profil daha öngörülebilir |
| TRIZ başka boyut | pahalı palet hesaplarını browser/build'e taşı | hazır palet |
| SCAMPER substitute | global PIN yerine scoped per-client auth | fiziksel admin-only setup, yine trust gerekir |
| SCAMPER combine | sahne+seed+audio features | tek bass envelope |
| SCAMPER adapt | preset yedeklerinden recovery generation | native backup |
| SCAMPER modify | speed/intensity yerine semantik param units | az sayıda curated slider |
| SCAMPER put another use | fault counters ile guided diagnostics | okunur hata kodu |
| SCAMPER eliminate | zorunlu bulut, per-frame flash, raw mic kayıt | yerel state ve explicit save |
| SCAMPER reverse | önce limit/capability, sonra output | normal kurulum sonra uyarı riskli |
| Ters düşünme | WAN koptuğunda ışık kalmalı; yanlış clock'ta automation durmalı | offline core |
| Ters düşünme | özelliği kaldırmak kaliteyi artırabilir (BPM, graph, matrix) | curated patterns |
| Senaryo | çocuk/gece/ev misafiri yanlışlıkla strobe veya admin | comfort preset, control/admin scope; sağlık garantisi yok |
| Senaryo | şerit kopuk veya güç düşüyor; software UI “success” diyebilir | applied ≠ optik, unknown açıklaması, fiziksel koruma |

## 71. Karar değerlendirme modeli ve 36 kavramın ürün portföyü

Aynı F-kaydıyla ilişkilendir; yeni X kimlikleri yalnız bu ek içindir. Karar sırası: (1) privacy/safety/license ve kaynak veto (2) kullanıcı işi ve alternatif (3) feasibility ve bağımlılık (4) maliyet/maintainability (5) karşıt senaryo ve acceptance. Değer/uygulanabilirlik/maliyet/risk 1–5 puan, önceki formül 3V+2F−C−2R; zorunlu güvenlik/INMP441 puan üstü. Puanlar öznel tasarım tahmini; ağırlık değişince sıralama değişebilir. Kabul edilen P0/P1 uygulama onayı değil, koşullu plan.

Maliyet kodları: CPU C0 olayda O(1) veya düşük frekanslı bounded iş, C1 O(N)/frame ek geçiş veya sınırlı parse, C2 DSP/stream/çok katman gibi zaman-kritik ölçülmesi gereken, C3 bilinmeyen/unbounded. RAM R0 ≤2 KiB, R1 2–8 KiB, R2 8–32 KiB, R3 >32 KiB/bağlantı veya profile bağlı; flash F0 ≤8 KiB, F1 8–32 KiB, F2 32–128 KiB, F3 >128 KiB/unknown. Bunlar **ek özellik için kaba tasarım tahmin sınıfları**, derleme/ölçüm değil; TLS, UI ve audio ortak havuzları iki kez toplanmaz, bazı maliyetler cihaz yerine browser'a taşınır. D/B geliştirme ve bakım düşük/orta/yüksek (D=low/med/high, B aynı); kişi-gün ölçülmedi. Güç U=etkinlik değişimi küçük/belirsiz, L=LED duty/cap azaltabilir, A=aktif radyo/CPU/mic artırabilir. UI 0=sade/arka plan, 1=advanced, 2=karmaşık. Her satırda rakip farkı hipotez veya alternatif; kanıtlanmış üstünlük değil.

| ID / aday | Sınıf / F bağı | V/F/C/R | Kaynak CPU/RAM/flash; güç; D/B; UI | Fayda, risk/karşıt görüş ve basit alternatif | Bağımlılık ve ölçülebilir geçiş kapısı |
|---|---|---|---|---|---|
| X01 board capability wizard | MVP F01/02 |5/5/3/2| C0/R0/F1; U; M/M;0 | yanlış pin/lot önleme; kullanıcı yanlış profil seçebilir; sabit verified profile | A01/02; her bilinmeyen/çakışan profile enable deny, correct known pass |
| X02 güvenli ilk renk ve color-order test | MVP F03/15 |5/5/2/2| C1/R0/F0; L; L/L;0 | kurulumu anlaşılır, güç riski; manuel statik düşük cap | A01/03/14; output yalnız qualified, per-channel correct, OFF veto |
| X03 favori / günlük ekran | MVP F03/12/13 |5/5/1/1| C0/R0/F1; U; L/L;0 | WLED de preset sunar, fark iki etkileşim hedefi; favori listesi | A03/12; ≤2 etkileşim ve keyboard, persisted state |
| X04 applied/durable/TX durumu | MVP F08/09 |5/5/2/2| C0/R0/F1; U; M/M;0 | sahte başarı önlenir; ek status kafa karıştırabilir; kısa label | A08/09; forced write fail hiçbir durable success değil; no false optical |
| X05 native export ve undo | MVP F48 |5/4/3/2| C0/R1/F1; U; M/M;1 | geri kazanım; flash wear; explicit export/save | A09/13; cut tests old/new, secrets absent, undo scope |
| X06 WLED import dry-run | Sonraki F19 |5/4/3/3| C1/R1–R2/F2; U; H/M;1 | kaybı önleme, firmware fork farkı; native manual import | A18; %100 fixture classification, stale/unsafe reject, no mutation |
| X07 effect/palette mapping raporu | Sonraki F19 |4/4/2/2| C0/R1/F1; U; M/H;1 | sayısal ID risk; katalog bakımı; static color only | A18; unknown build/ID never exact, every field reason |
| X08 sınırlı legacy JSON adapter | Sonraki F20 |4/3/4/4| C1/R1–R3/F2; A; H/H;1 | göç client'ı; auth bypass riski; native API/MQTT | A07/19; disabled default, no admin bypass, version fixtures |
| X09 local web + IP fallback | MVP F11 |5/5/2/2| C1/R3/F2; A; M/M;0 | offline control; TLS memory/trust; physical setup fallback | A07/11/25; WAN absent, reconnect no replay, initial/total asset goals |
| X10 bounded live preview | MVP F16 |4/4/2/2| C1/R0–R1/F1; A; M/M;0 | kullanıcı preview; optical değil; static palette swatch | A15; ≤2 subscribers, 10Hz target latest-only, no control stall |
| X11 quiet calibration + mic state | MVP F04/06/23 |5/4/3/3| C2/R2–R3/F2; A; H/M;0 | oversensitivity/invalid state; yanlış acoustic assumption; manual sensitivity | A04–06; explicit enable, mute veto, ≤3 steps, no raw network/log |
| X12 shared bass/RMS/bands | MVP F05 |5/4/3/2| C2/R2–R3/F2; A; H/M;0 | ambience real-time; common DSP not per effect; envelope-only fallback | A05/25; p99 DSP≤3ms, p95 audio-to-light≤100ms target; stale decays |
| X13 calm/dynamic comfort profile | MVP F03/15/05 kapsamı |4/5/2/2| C1/R0/F0; L; L/M;0 | brightness/rate limits; does not ensure medical safety; manual cap | A03/14/21; output codes always within configured cap, no forced flashing |
| X14 actual power estimate breakdown | MVP F15/14 |5/4/2/3| C1/R0/F1; L; M/M;0 | kullanıcı hangi clamp'i görür; estimator ≠ measured; simple cap | A14; label estimate, all output pathways cap; no implied fuse |
| X15 bounded recovery diagnostics | MVP F09/14 |5/5/2/2| C0/R1/F1; U; M/M;1 | reset cause/heap/wire reason; log secrets; status-only | A09/13; bounded log, fault unknown when unavailable, no credentials |
| X16 scoped auth/secure provisioning | MVP F07 |5/4/4/4| C2/R3/F3; A; H/H;1 | LAN risk; local TLS bootstrap unresolved; physical control while unavailable | A07/25; no unauthorized admin, separate sessions, verified channel |
| X17 signed A/B + health confirmation | MVP F10/49 |5/4/4/4| C2/R3/F3; A; H/H;1 | recoverable update; rollback eligibility/key lifecycle; no OTA until qualified | A10/26; bad signature reject, power cut eligible old/recovery |
| X18 local timer invalid-clock guard | MVP F17 |4/5/2/2| C0/R0/F1; L; M/M;0 | routine without WAN; DST/backward time; manual scenes | A16; invalid clock no fire, missed default skip, OFF wins |
| X19 contextual opt-in rule | Sonraki F44 |4/4/3/3| C0/R1/F1; L; M/M;1 | time/audio triggers, ambiguity; simple timer first | A16/06; ≤8 rules initial, hysteresis/cooldown, manual override, no raw sound |
| X20 quality governor | Sonraki F34 |4/4/3/2| C0/R0/F1; U; M/M;1 | fewer dropped frames, changes visible; oscillation; static profiles first | A25; 3 over/15 under windows, cooldown, safety invariants |
| X21 HA MQTT local | Sonraki F21 |4/4/3/3| C1/R3/F2; A; M/H;1 | interoperable; broker/TLS/replay; manual native UI | A20; broker outage local core, QoS duplicate safe, separate creds |
| X22 opt-in DDP | Sonraki F18 |3/4/3/3| C2/R2–R3/F2; A; H/M;1 | LedFx interoperability; no built-in auth; isolated lease | A17/25; malformed/drop/timeout and power veto, default off |
| X23 seed-based ambient scenes | Sonraki F26/35 |4/4/2/2| C1/R1/F1; U; M/M;0 | reproducible variety; not unique category; curated static patterns | A21; same version/seed/time vector, bounded ops/memory |
| X24 perceptual palette bake & bounded crossfade | Sonraki F22 |4/4/3/2| C1/R2/F1; U; M/M;0 | pleasing transitions hypothesis; extra frame; immediate color change | A21/25; gamut endpoints/power cap/no alloc churn |
| X25 manifest and host SDK | Sonraki F46 |4/4/2/2| C0/R1/F1; U; M/M;1 | maintainable contribution; versioning burden; curated registry | A26; stable key, fixture/resource/license required, no arbitrary binary |
| X26 optional measured current/temperature | Sonraki F24 |4/3/3/4| C0/R0/F1; A; H/M;1 | real telemetry; sensor fault and BOM; conservative estimated cap | A14; calibrated sensor, unknown/stale, independent electrical protection |
| X27 tempo confidence + manual tap | Deneysel F29 |3/2/4/4| C2/R2/F2; A; H/H;1 | rhythm appeal; half/double ambiguity; manual pulse/bass | A23; licensed annotated corpus, false confidence threshold preset before test |
| X28 typed bounded graph | Deneysel F27 |4/3/4/4| C2/R2/F2; U; H/H;2 | creativity; UI complexity and resource abuse; 1–4 curated mappings | A22; cycle/units/cost bounds, time/pool and task tests |
| X29 temporal dithering | Deneysel F32 |3/3/3/4| C1/R1–R2/F1; U; H/M;1 | low brightness quality; visible flicker/instant current; higher precision internal + static quantize | A21; instantaneous clamp and optical/flicker tests |
| X30 multi-device audio sync | Ertelenmiş F30/31 |3/2/4/4| C2/R3/F2; A; H/H;2 | room sync; epoch/skew/auth; individual scenes | A24; verified session lifecycle & bounded clock before reopen |
| X31 2D/large fluid/GIF engine | Ertelenmiş F28/40 |2/2/5/3| C3/R3/F3; A; H/H;2 | special installations; cost on 1D target; reduced external renderer | A22; demonstrated demand and separate resource profile |
| X32 Matter/Thread or all protocols | Ertelenmiş F41/42 |2/2/5/4| C3/R3/F3; A; H/H;2 | interoperability; certification/radio and maintenance; MQTT/DDP | A17/26; owner-approved SKU/real client need |
| X33 automatic voice/speaker recognition / raw PCM cloud | Reddedilmiş F38/45 |1/1/5/5| C3/R3/F3; A; H/H;2 | no justified demand, privacy; explicit local controls | A06 veto; not planned |
| X34 unrestricted native/JS plugin | Reddedilmiş F37/47 |2/1/5/5| C3/R3/F3; A; H/H;2 | arbitrary resource access; curated manifest alternative | A26 veto; no sandbox claim |
| X35 full legacy WLED clone + executable imported macro | Reddedilmiş F36/43 |2/1/5/5| C3/R3/F3; A; H/H;2 | security/maintenance; scoped adapter & data only | A18/19 veto |
| X36 auto-detect strip lot and power from one-wire data | Reddedilmiş F50 |2/1/3/4| C3/R3/F3; U; H/H;1 | no reliable feedback; verified board/lot profile | A01/02/14 veto |

Sayılar: X01–X05, X09–X18 =15 MVP; X06–X08 ve X19–X26=11 sonraki; X27–X29=3 deneysel; X30–X32=3 ertelenmiş; X33–X36=4 reddedilmiş. 15+11+3+3+4=36. Koşullu 26 tasarım paketi önceki F kararlarından farklı granülaritede; 26 yeni özellik demek değil. X13 comfort policy existing safety/scene requirements altındadır, yeni doğrulanmış tıbbi güvenlik işlevi değildir.

**Karşıt değerlendirme ve karar hassasiyeti:** X16 ve X17 düşük kolaylık/çok maliyet nedeniyle formula ile geriye düşebilir, ancak güvenlik release veto. X12 ile X27 karşılaştırması: ikisi audio faydası vaat eder, envelope için mevcut shared snapshot yeterli; tempo labelled corpus ve daha karmaşık confidence ister. X06 dry-run vs X08 tam adapter: ilkinde user value ve hata riski kontrol edilebilir, ikincisinde geriye dönük uyumluluk vergi; adapter sadece gerçek client fixture ile. X23 deterministic vs X28 graph: X23 no-code studio'dan daha az özgür fakat daha düşük kaynak ve UI; aynı görevi yapabiliyorsa graph ertelenir. X20 adaptive vs statik profile: statik seçim daha öngörülebilir; governor ölçülmüş overrun yoksa varsayılan kapalı ve gereksiz. X26 sensör vs model: sensör doğruluk iddiası kalibrasyon gerektirir; bağımsız fuse hiçbir zaman çıkarılmaz. X22 vs X30: paket ownership/timeout kolaylık sağlar ancak clock sync ek hata ve maliyet. Puanda V ağırlığı 2–4 ve R 1–3 değişebilir; **safety hard gate değişmez**.

## 71b. Teknik, ekonomik ve kaynak kararları

Referans: S3 N16R8 bir aday, klasik ESP32 ikincil; gerçek kart, lot ve profile verified değil. Native ESP-IDF ADR seçimi; exact SDK sürüm/advisory release sırasında sabitlenir. Bir native S3 RMT DMA TX bilgisi önceki 08–17 §20'ye bağlı; çoklu RMT kanalı eşzamanlı DMA sayısı değildir. 300 pixel tek çıkış ilk workload. Planlama hedefleri A02/A25 otoritesinde. 08–17'nin 32 KiB warning değeri ile 58–67 40 KiB worst-case release rezervi farklıdır; stricter A25: internal ≥40KiB, general largest ≥24KiB, DMA largest ≥1.25× sonraki tahsis, stack ≥25% ve ≥512B.

Hesap modeli (H, ölçüm değil):
- T_wire(ms) = N_lane×24×1.30/1000+0.35. N=100,300,600,1000,2000 tek hat için sırasıyla 3.47,9.71,19.07,31.55,62.75ms; üst teorik FPS 288.18,102.99,52.44,31.70,15.94. Revizyona özgü candidate timing; fiziksel transfer dışında iş yükü yoktur. N=600'de tek hat 60 FPS hedefi fiziksel olarak mümkün değil; gerçek performans daha düşük olabilir. 2/4 lane yalnız supported and verified concurrent output; total N yerine longest lane.
- Render budget: eğer seri (non-overlap), 300 pixel 60Hz frame 16.67ms−9.71=6.96ms diğer işler için teorik. Asenkron pipeline max(compute,wire) ancak buffer ownership/cache/scheduling doğrulanırsa; iki süreyi otomatik paralel varsayma. 1000px @30Hz seri margin 1.78ms. Uygulama p99 render ve output time ayrı kaydedilmeli.
- RGB16 composite 6N B, iki RGB8 TX 6N B, birlikte 12N B. 300=3600 B, 1000=12000 B, 2000=24000 B. İki RGB16 composite gerekirse +6N B; transitions/effect memory, queue/stack/padding separately. D10 audio plan 31,752 B, RMT 4096 B symbol example: 300 toplam 39,448 B, 1000=47,848 B, 2000=59,848 B; paylaşılan DSP state yalnız bir kez. DMA/IRAM/PSRAM capability ayrı; bu toplam boş heap veya cihaz kapasitesi değildir. Gerçek peak TLS, preview, parsing, OTA, task stack ve FS eklenmelidir. Birden çok TLS socket için 25–60 KiB/connection önceki security plan tahmini; aritmetik sum değil ölçülmüş concurrency peak ile admission.
- Preview 128×3+16=400 B, 10Hz/2 clients=8,000 B/s payload. Native render ve real-time queue ayrı. Full 1000 RGB@30Hz 90,000 B/s/client; UI sample ile aynı kalite değil. DDP 1000 RGB@30Hz 720 kbit/s raw payload, packet overhead hariç.
- UI gzip initial≤80 KiB, total≤200 KiB hedef; 16 MiB örnek flash 2×5 MiB OTA, 4 MiB data, kalan 2 MiB bootloader/NVS/partition/reserve. OTA her slotta signed image+assets+alignment+headroom; actual offset ile ölç; 4MiB cihazda aynı varsayım geçersiz. Wear: slider hareketinde flash yazma yok, explicit save/coalescing, günlük write workload and actual endurance gate.
- Per-feature incremental size ve CPU profili idf.py size-components/heap_caps/monotonic trace ile; A25 worst-case TLS+render+audio+OTA, 24h soak. Bileşenler RMT/I2S aynı GPIO/interrupt/DMA pool çakışmamalı. Başarısız admission'da opsiyonel preview/graph/stream düşürülebilir, core safety ve mic privacy değil.

Ekonomi: geliştirme ve bakım bütçesi kişi-gün tahmini değil, T-shirt sizing (L/M/H) yukarıda; lisans/SBOM, documentation, tests, support burden ilk maliyet kadar önemli. Yeni backend/protocol×MCU×UI×version kombinasyonu test matrisini büyütür. Örnek 2 MCU×3 LED lot×3 network conditions×2 client classes×2 firmware versions=72 basit konfigürasyon (test edilmedi); her ekstra protocol ile anlamlı kombinasyonlar ayrıca seçilir. Gerçek hardware/BOM fiyatı, ekip ücreti, üretim adedi, enerji tarifesi yok; ekonomik ROI veya rakip fiyat üstünlüğü uydurulmaz. Olası kazanım: support süresi = vaka adedi×ortalama çözüm süresi; azaltım ancak ölçülen vaka ve saatle. Özelliğe bir owner, tests, docs ve deprecation planı atanmadan release yok.

## 72. Yerel bağlam ve otomasyon sözleşmesi

Öncelik: hardware fault veto ve power cap her zaman > user OFF / mic mute > yetkili manual override > explicit stream lease (phase P1) > opted-in local rule > default. Mic mute ışığın kapanması değil, audio source publication veto. Rule motoru render callback'te çalışmaz; immutable inputs ve typed intents single owner. Bir kural aynı revision'da en fazla bir state update; TTL monotonic, wall clock scheduler için valid state. Output UI status actual reason, owner/lease remaining, next timer and invalid clock. Manuel OFF kaldığı sürece rule ON yapamaz, kullanıcı clear/reset ister. Güç/ağ recovery sonrası eski otomasyon komutları otomatik replay edilmez. No WAN, no inferred occupancy, no speech classification.

Başlangıç rule grammar: condition explicit schedule/time range (valid clock), audio feature envelope if opted-in and valid, network availability for fallback only (no forced ON), optional sensor present and qualified; action choose scene, cap brightness lower, stop scene. Max 8 rules, 4 predicates/rule, max 1 event per rule/sec, bounded queue 16, debounce/hysteresis/cooldown. Bunlar implementation öncesi proposed limits, mevcut A16 ile uyumlu. Durum unknown ise skip; missing sensor guessed value yok. DST local repeated hour için event-id(date, rule, local schedule occurrence policy), default once; spring skipped interval no catch-up, backward NTP no duplicate. Rule priority equal conflict deterministic ordering, cycle prevention by source-event ID and revision; no arbitrary loops. Yeni sensör varsayılan yok.

Senaryo: kullanıcı 22:00–07:00 quiet ambience 15% cap seçer, 22:05 manual OFF → quiet rule tekrar ON yapmaz; clock invalid → yeni zaman eylemi yok; manual control continues. Müzikte INMP441 enabled, quiet calibration valid ise mapping effect speed/color; mic mute → stale publication veto, no audio-derived rule, ambient fallback. Güç fault varsa rule/stream/manual hepsi clamp/disable; software OFF LED supply de-energized iddiası değildir. A16 testleri: clock invalid→valid, forward/backward jump, DST repeat/skip, duplicate event, rapid rule flap, manual OFF vs timer, expired lease vs scene, sensor absent, mute in-flight, full queue, reboot no old intent. Bunlar önerilen testler, henüz koşulmadı.

## 73. Enerji, performans ve şeffaf kaynak yönetimi

Model P=VI, E_Wh=∫Pdt/3600. 300×55mA×5V =82.5W LED worst-case örnek; 8h full-load 660Wh. %30 linear duty örneği 24.75W×8=198Wh, PSU ve idle hariç; gerçek kod-akım doğrusal olmak zorunda değil. 30fps vs 60fps aynı statik görüntüde LED akımı düşmeyebilir. CPU/radio/mic duty ve LED brightness birbirinden ayrılır. 300px, 55mA varsayımları donanım seçimi veya güvenli current rating değildir. Qualified PSU, branch protection, wiring ve thermal validation 48–57/A14'ten gelir.

Kullanıcı arayüzü: requested vs effective brightness, estimated LED current, cap reason, measured current yalnız kalibre sensor sağlıklıysa, supply voltage/temperature unknown when absent. Ölçülen current varsa profile estimator karşılaştırılır; calibration fault'ta ölçümü valid gösterme. Yazılım clamp, reset veya data OE sigorta yerine geçmez; LED son frame tutabilir. Kullanıcı cap'ini kalite governor yükseltemez; clamp final code/dither instantaneous peak dikkate alınarak uygulanır. Dither experimental.

Quality tiers: statik core (off/solid no needless rerender), standard 1D, optional enhanced effect; 1s window telemetry; 3 ardışık over-budget window → bir tier aşağı, 15 ardışık <60% budget → bir tier yukarı, 10s cooldown; threshold tuning ölçüm sonrası. Degrade önce preview Hz/secondary octave/particle count, sonra layer count/FPS; monotonic effect phase korunur. Hardware safety fault anında uygulanır; governor hysteresis safety delay değildir. Profile change reason UI'da, user lock ancak safe limits içinde; insufficient headroom reject. Mic OFF capture gerçekten durduğunda radyo/CPU güç tahmini düşebilir, privacy status false OFF gösterilmez.

Kabul: 24h stress'te unexplained reset/leak yok, A25 reserve, p99 render, drop ve deadline counters; 1h constant scene A/B wall plug energy + DC current + device duty at same optical output; LED vs controller/PSU ayrı. Optik eşleştirme olmadan enerji üstünlüğü iddiası yok. Henüz fiziksel ölçüm yok.

## 74. Tamamen yerel üretken efekt ve akıllı kontrol

Generative ≠ yapay zekâ zorunluluğu. İlk ürün için deterministik seed ve bounded math. Parametre modeli {effectKey,version,seed,paletteKey,scale,speed,energy,comfortCap,optionalAudioMapping}; local UI seed regenerate yalnız explicit action. Aynı build/seed/time profile için logical frame reference; gerçek LED optiği, farklı platform float ve clock drift ayrı. PRNG per-instance, phase accumulation ∫f(t)dt, stable normalized coordinate, per-frame allocations yok. Palette bake build/browser, bounded LUT; color correction/gamma/power output layer single owner.

Katalog: seeded slow color drift (O(N) palette index), flowing noise (bounded octaves 1–3), particle spark (fixed pool e.g. ≤32 per supported profile), audio VU/bass envelope (shared feature; silence ambient fallback), asymmetric pulse (phase/slew cap), time-of-day palette switch (wall clock valid rule, monotonic animation). Her efekt ops/memory declaration, render fallback solid, no external call; aynı F26/35 altındaki varyantlar. İlk P0 curated static/rainbow/bass/VU; P1 bounded generative. P2 graph yalnız typed DAG with e.g. ≤16 nodes/32 edges (candidate), acyclic, known node type, units/range/overflow, max cost and memory statically checked, bounded execution, no arbitrary file/net/heap/system calls. Failure rejects graph before effect; renderer never blocks. No local LLM, no arbitrary shader or native plugin. External tools may later produce a safe declarative file; import is data, not code.

Ses architecture D01–D09: INMP441 mono 24-bit signed I2S, 64BCLK/frame @24kHz 1.536MHz, 512 FFT/H256 Hann shared snapshot 93.75 feature/s; 16k low profile candidate. 24-bit transport not actual ENOB. Clip before gain, low-band fast envelope, DC removal, valid/stale and mute state. INMP441 NRND/lot qualification from audio report; don't promise alternative chip without owner. Automatic BPM/onset only experimental after real corpus/confidence, ambiguity not solved by mono mic. P0 audio capability mandatory while capture opt-in. No raw PCM to disk/network/diagnostic; privacy tests independent. Test: logical repeatability vectors, extreme parameters, long uptime/phase wrap, stale feature zero, 1px and admitted max, palette endpoints, max particles, over-budget fallback, instantaneous code cap. A21/25 and A04–06. Real render and optical comparison not run.

## 75. SDK, topluluk ve sürdürülebilir ürün

Layer contract: stable semantic IDs (not ordinal), typed schema version, parameters with units/bounds/defaults, capabilities, max persistent/scratch bytes, time/operation budget, input/output ownership, init/reset/tick lifecycle, deterministic reference fixture, license provenance/SPDX, maintainer and deprecation. No effect may directly touch GPIO/RMT/I2S/network/filesystem, allocate in hot path or change global brightness safety. Compile-time curated registry and host-side testing first, no runtime native ABI. Manifest external distribution P2 only after trust signing and resource enforcement; unsupported version rejected without corrupting stored scene. Public plugin ecosystem not a goal until maintainers and stable contract exist.

Contribution funnel: issue template with task/problem and minimal repro, design RFC with alternative & cost/acceptance, reviewer with relevant subsystem, test vector, documentation/translation/accessibility and security check, merge after CI/review. Rejected feature reason and reopening trigger published; dependency upgrade cadence quarterly candidate, security fixes risk-priority. No guaranteed SLA or maintainer count. Release branches supported only explicit policy; design proposal stable latest and one prior minor security support if capacity, otherwise honestly single support line. Maintain compatibility fixtures and migration test; semver core API and effect schema separately, breaking changes versioned, no hidden compatibility drift. Firmware assets bind same signed image; dependency pin/SBOM/reproducibility evidence not asserted until actual build.

Luma independent implementation ADR01; use protocol behavior, public docs and independently authored code. WLED's EUPL and all upstream/third-party per-file licenses must be reviewed before reuse. Existing old license claims in 07 not enough; choose Luma license explicitly by owner, no implicit license grant. Community presets need origin/license, no raw executable macros; offline local sharing, sanitized export. No mandatory account/cloud, external telemetry off. Sustainable development measured by time to reproduce support issue, fixture pass, size drift, rollback recovery, change failure; no data yet.

## 76a. Product roadmap interface, cross-report conflicts and proof gates

This subsection numbering is local to this file; does not alter separate 76 report.

| Conflict | Adopted in this research | Rationale / gate |
|---|---|---|
| 06/18–27 audio P2 vs original INMP441 requirement | F04/05/06 P0 capture/feature/privacy, explicit enable | advanced onset/tempo/sync later, 78–92 D08 |
| 38–47 DDP P0 vs minimal native core | F18 P1 optional after secure native core | external stream scope and resource admission A17 |
| 32 vs 40 KiB internal reserve | 32 warning only; A25 40 release + largest24 + DMA margin | no forced allocation |
| old generic 800k vs modern timing | profile-specific candidate 1.30us+350us, no universal guarantee | A02 HIL |
| 05 many outputs vs S3 native DMA constraint | 1 output P0, mixed multi-output conditional | exact driver/resource test |
| preview digital vs physical | logical/sampled frame only, not emitted-light proof | A15 |
| applied/ack vs durable/TX | distinct states with revision and epoch | A08/09, explicit UI |
| TLS vs ease of setup | trust bootstrap unresolved; never bypass | A07 release gate |
| security antirollback vs recovery | eligible previous image or verified recovery only | A10 no forced downgrade/eFuse actions |
| optical quality vs energy | measure equal optical output, cap after calibration | A14/21 |

Recommended phases: (a) independent core and qualified single output, security/recovery before release, basic local UI (b) shared INMP441 and privacy/comfort integrated into MVP (c) P1 safe migration/HA/DDP/adaptive/generative/SDK, gated by actual need and resource evidence (d) P2 experiments one at a time, no commitment (e) defer non-core. MVP must not be marketed or flashed to unqualified hardware solely because research is complete. Existing shared roadmap and acceptance authority unchanged.

### Quality metrics / evidence boundary

A01–A27 remain release test contracts. New product targets: setup ≤5 min and ≤3 major steps, daily≤2 actions, import known fixture classification=100%, 0 unexpected state mutations in negative fixtures, no user secrets in export, no invalid clock/duplicate command replay, p95 local browser feedback≤100ms, p95 control→applied≤50ms under defined LAN/300px, p95 audio→light≤100ms initial, p99 DSP≤3ms, 24h reference stress without unexplained reset/leak. Distinguish browser feedback, applied, latch, optical and durability; none of these measured on real hardware this turn. Comparability only same board/strip/power/scene/network/version, independent optical and power test, tasks and latency distributions p50/p95/p99 with failure counts. Unmeasured target is not performance result. WLED better on ecosystem breadth and proven community use; Luma advantage remains hypothesis until measured.

### Research delivery audit

- All requested 8 topic categories covered here and original text preserved.
- No missing mandatory report files in directory; full line-by-line review **not completed** for long documents, some small documents only excerpts. Current work cannot be called 100% exhaustive or error-free. Source citations are links to actual documents or issue/release pages encountered; no complete upstream fix status verification or new primary user research.
- Executed: 23,040 structural combinations and automated first-failure accounting, 1,067 survivors, 127 grouping keys; 36 individually discussed designs (15/11/3/3/4). Not executed: hardware/firmware tests, real migration corpus, participant interviews, competitor device measurements, whole security audit, actual builds. No simulated result marketed as firmware result.
- Decisions not explicitly approved individually by owner: product segment focus, candidate cost buckets, 8-rule grammar, proposed thresholds, phase refinements and portfolio; marked recommendations, subject to existing shared gates. Existing F/A files not rewritten. No production source added.
- Next desk-only improvement: read remaining source ranges and full reports with source trace, validate issue closure/fix context and compare version-specific WLED export fixtures; this is not a promise of background work.

