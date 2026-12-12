# Luma — 58–67: Güvenlik, güvenilirlik ve yazılım kalitesi

**Tarih:** 2026-12-12 • **Durum:** Araştırma ve önerilen mühendislik gereksinimleri; donanım/firmware doğrulaması henüz yapılmadı.
**Kapsam:** Yerel çalışan ESP32 + WS2812B kontrol cihazı. Bu doküman önceki Deep Research taslağının düzeltilmiş ve genişletilmiş halidir. Üretim kodu veya başka araştırma dosyaları değiştirilmez.

## 0. Yönetici özeti ve kanıt yöntemi

Luma'nın güvenliği ve kararlılığı aynı mimari ilkeye dayanır: güvenilmeyen girdiler önce sınırlandırılır, yetki ve şema doğrulamasından geçer; donanıma yalnızca tek sahip üzerinden ulaşır; kalıcı değişiklikler işlem bütünlüğüyle kaydedilir; cihaz her zaman ölçülebilir ve sınırlı kurtarma yollarına sahiptir. İnternet veya bulut zorunlu değildir. LAN güven sınırı değildir.

- **P0:** ilk kullanılabilir güvenli firmware için zorunlu: yetki kontrolü, sınırlı bellek/kuyruk, güvenli açılış, A/B OTA + doğrulama, atomik veri, watchdog, hata raporlama, host testleri.
- **P1:** üretim öncesi zorunlu: güvenilir üretici imzası, ürün profilinde Secure Boot + flash/NVS encryption, güvenli provisioning, güç kesintisi/HIL, tehdit ve bağımlılık denetimi, destek politikası. İmzalı OTA ilk dış dağıtımdan önce zorunlu.
- **P2:** ihtiyaca göre: ileri sertifika altyapısı, fleet yönetimi, delta/resume OTA, çok kullanıcılı karmaşık RBAC, uzaktan telemetri, ikinci kurtarma MCU'su. Varsayılan kapalı. Ürün elektriksel risk analizi donanımsal çıkış kesme gerektirirse P0 olur.
- Kanıt sınıfları: **S** sabit kaynak kodunda gözlendi; **A** resmi advisory/CVE kaydı; **D** üretici/standart belgesi; **H** hipotez veya tasarım önerisi; **T** fiziksel/çalıştırılan test. Bu çalışmada T yoktur. Bir statik bulgu istismar edilebilirlik kanıtı değildir.
- Luma önceki araştırma tabanı: commit `db7dfda733e93bdc907fd755703e40bd1020b334`; [03 güvenlik denetimi](https://github.com/decopa-eng/Luma/blob/db7dfda733e93bdc907fd755703e40bd1020b334/docs/research/03-wled-security-reliability.md) blob `9c7fbd387971ee77fdf73993336609e89da1f192`. 01–07 mevcut araştırma seti önceki aşamada referans alındı; güncel dizinde ayrıca 28–37 UI/UX raporu bulundu, bu yeni dosyanın tam içerik çapraz denetimi yapılmadı. Eşzamanlı araştırmaların tamamlandığı varsayılmaz.
- WLED karşılaştırma sürümü v16.0.1, çözülmüş commit `29b389df1c1aaec6ff53aea742d17063b985906c`. Bu sürümün en yeni sürüm olduğu ileri sürülmez. Aşağıdaki sabit linkler bu commit'e aittir. Blob kimlikleri GitHub dosya API'sinden alındı. Canlı cihazlara istek/istismar yapılmadı.

## 1. Önceki WLED bulgularının bağımsız kontrolü

| ID | Kanıt ve koşul | Etki / sınır | Luma kuralı ve regresyon |
|---|---|---|---|
| SEC-01 S+A | [wled.h 575–587](https://github.com/wled/WLED/blob/29b389df1c1aaec6ff53aea742d17063b985906c/wled00/wled.h#L575-L587), [util.cpp 481–487](https://github.com/wled/WLED/blob/29b389df1c1aaec6ff53aea742d17063b985906c/wled00/util.cpp#L481-L487), [wled.cpp 168–169](https://github.com/wled/WLED/blob/29b389df1c1aaec6ff53aea742d17063b985906c/wled00/wled.cpp#L168-L169), [const.h 702–703](https://github.com/wled/WLED/blob/29b389df1c1aaec6ff53aea742d17063b985906c/wled00/const.h#L702-L703): global correctPIN; 3 s deneme bekleme ve 15 dk timeout | Bir istemcinin açtığı yetki başka istemciye taşabilir. CVE metnindeki yalnız reboot'a kadar ifadesi bu sürümde eksiktir; zaman aşımı da vardır | Oturum başına yetki; iki bağımsız istemciyle izolasyon ve timeout testi |
| SEC-02 S+A | [json.cpp 1310–1370](https://github.com/wled/WLED/blob/29b389df1c1aaec6ff53aea742d17063b985906c/wled00/json.cpp#L1310-L1370), [server 405–464](https://github.com/wled/WLED/blob/29b389df1c1aaec6ff53aea742d17063b985906c/wled00/wled_server.cpp#L405-L464), [cfg.cpp 865–875](https://github.com/wled/WLED/blob/29b389df1c1aaec6ff53aea742d17063b985906c/wled00/cfg.cpp#L865-L875): config GET ayrı yetki kontrolü olmadan serializeConfig çağırıyor; SSID, BSSID, parola uzunluğu gibi metadata; config yazma global PIN koşullu | Yetkisiz okuma ile yazma ayrı riskler; bütün Wi-Fi parolalarının GET ile düz metin sızdığı kanıtlanmadı | Read ve write için merkezi yetki; DTO redaction; endpoint matrisi |
| SEC-03 S | [server 405–464](https://github.com/wled/WLED/blob/29b389df1c1aaec6ff53aea742d17063b985906c/wled00/wled_server.cpp#L405-L464), [ws.cpp 23–75](https://github.com/wled/WLED/blob/29b389df1c1aaec6ff53aea742d17063b985906c/wled00/ws.cpp#L23-L75): state kontrolünde bu handler'larda oturum kontrolü yok | LAN erişimi ve ilgili özellik derlemesi koşullu kontrol; tasarım seçimi, ayrı CVE iddia edilmez | HTTP/WS aynı policy; kontrol token'ı; entegrasyon izinleri |
| SEC-04 S | [server 339–344](https://github.com/wled/WLED/blob/29b389df1c1aaec6ff53aea742d17063b985906c/wled00/wled_server.cpp#L339-L344): wildcard CORS | Tarayıcı ve ağ koşullarına bağlı çapraz origin riskleri; CORS tek başına CSRF/credential erişimini kanıtlamaz | Same-origin varsayılan, Origin/Host/CSRF ve WS handshake testleri |
| SEC-05 S | [server 396–399](https://github.com/wled/WLED/blob/29b389df1c1aaec6ff53aea742d17063b985906c/wled00/wled_server.cpp#L396-L399): GET reset handler doReboot | Durum değiştiren GET ve hizmet kesintisi; erişilebilirlik koşullu | GET yan etkisiz, reboot POST + admin + CSRF |
| SEC-06 S | [cfg.cpp 1326–1368](https://github.com/wled/WLED/blob/29b389df1c1aaec6ff53aea742d17063b985906c/wled00/cfg.cpp#L1326-L1368): wsec.json içine PSK/PIN/OTA parolası serileştiriliyor | Uygulama katmanında düz metin; flash donanım şifrelemesi veya uzaktan erişim ayrı konu | NVS encryption, redaction, fiziksel çıkarma ve export testi |
| SEC-07 S/H | [ota_update.cpp 65–85, 180–250](https://github.com/wled/WLED/blob/29b389df1c1aaec6ff53aea742d17063b985906c/wled00/ota_update.cpp#L65-L85): metadata uyumu; [420–429](https://github.com/wled/WLED/blob/29b389df1c1aaec6ff53aea742d17063b985906c/wled00/ota_update.cpp#L420-L429) OTA valid çağrısı; 548–582 bootloader SHA256 | Uyumluluk/hash yayıncı imzasının kanıtı değildir; bütün build profillerinde imza yokluğu bağımsız kanıtlanmadı. OTA geri dönüş desteği yok denemez | İmza zorunlu, güven zinciri ve yanlış imza testleri |
| BUG-01 S | [server 196–226](https://github.com/wled/WLED/blob/29b389df1c1aaec6ff53aea742d17063b985906c/wled00/wled_server.cpp#L196-L226): open/write sonucu kontrol edilmeden success/reboot | Depolama hatasında yanlış başarı, kısmi veri; runtime doğrulanmadı | Geçici dosya, tam yazma, sync/close kontrolü, atomik publish; ENOSPC enjeksiyonu |
| BUG-02 S | [cfg.cpp 822–840](https://github.com/wled/WLED/blob/29b389df1c1aaec6ff53aea742d17063b985906c/wled00/cfg.cpp#L822-L840): serialize/open sonucu kontrol edilmeden dirty false | Başarısız kaydın unutulması; backup var ama işlem garantisi değil | Dirty yalnız kalıcı doğrulama sonrası temizlenir; reboot sonrası kontrol |
| BUG-03 S | [FX.cpp 144–151](https://github.com/wled/WLED/blob/29b389df1c1aaec6ff53aea742d17063b985906c/wled00/FX.cpp#L144-L151), [FX_fcn.cpp 1899–1902](https://github.com/wled/WLED/blob/29b389df1c1aaec6ff53aea742d17063b985906c/wled00/FX_fcn.cpp#L1899-L1902): geçersiz/kendi segmentinde fade sonrası return yok, getSegment ana segmente düşüyor | Hatalı efekt davranışı; doğrudan OOB kanıtı değil | Geçersiz referans reject, cycle/self test |
| BUG-04 S/H | [FX_fcn.cpp 149–195](https://github.com/wled/WLED/blob/29b389df1c1aaec6ff53aea742d17063b985906c/wled00/FX_fcn.cpp#L149-L195): eski buffer serbest; başarısız alloc sonrası _dataLen eski kalabilir | Bellek muhasebesi/invariant bozulması adayı; yürütme testi gerekli | Tahsis başarısızlığında eski durumu koru veya pointer/length/accounting birlikte sıfırla |
| BUG-05 S/H | [FX_fcn.cpp 1309–1316](https://github.com/wled/WLED/blob/29b389df1c1aaec6ff53aea742d17063b985906c/wled00/FX_fcn.cpp#L1309-L1316), [FX.h 899–959](https://github.com/wled/WLED/blob/29b389df1c1aaec6ff53aea742d17063b985906c/wled00/FX.h#L899-L959): _pixels tahsisi başarısız olabilir; bazı accessor'larda null kontrolü yok | İlgili çağrı yoluna ulaşırsa null dereference adayı, uzaktan tetiklenme kanıtlanmadı | Buffer invariant, fail injection, render devre dışı bırakma |

Blob kontrol kaydı: wled.h 7f264a2974bf8f1df4b80ac15c95a8c883938ede; util.cpp 20c934b0f1c1df295a99c3f48de89a4227f0cb64; wled.cpp 308c9395fe1eb7593c7eef2565cab4bbf4aaafe1; const.h 04ff8ded6141f32e5e07d62a1c8033db54683665; json.cpp 19c40a38118b90cf8e8fbc8659252f00107f68a4; wled_server.cpp 0b4d0fb54678986384d65421e64f776c7439c1f8; ws.cpp 6e9038c10160b7a6e0f287ae0b4f45e419645b2b; cfg.cpp 2e458e7da952dd30b84283836892cac25521cbe4; FX.cpp 99ded1b928ecdbf4ae1419bc206feb7c68175bc6; FX_fcn.cpp 31c23f84dcd1daaad6f14f98147c353408ec146e; FX.h a8f6e1cd76fb348347b00f6354f2e14c903c9496; ota_update.cpp b078dd89d945fea121852359cd9ecf67a00bad89.

**CVE doğrulaması:** [NVD CVE-2026-71264](https://nvd.nist.gov/vuln/detail/CVE-2026-71264), yayımlanma 5 Ağustos 2026, CNA TuranSec CVSS 3.1 8.2, CWE-862. NVD'nin kendi puanı değildir. Kayıt config disclosure ve global PIN durumunu içerir. Yukarıdaki sabit kaynaklar bunu destekler, ancak süre ve tüm endpoint etkileri sürüm/derleme bağımlıdır. Önceki taslaktaki GHSA-rrjq kısmi kimliği ve AR2024-008'in WLED'e doğrudan etkisi bu turda doğrulanamadı; kanıt olarak kullanılmaz. Ürün CVE'si ile Luma tasarım riski ayrıdır. WLED'in JSON lock, timeout, backup, OTA valid çağrısı ve allocation limit gibi pozitif uygulamaları korunacak derslerdir.

## 2. R58 — Fault containment ve güvenli durum

Mimari: transport -> bounded decoder -> schema/range validator -> authorization -> command arbiter -> immutable state snapshot -> renderer -> driver. Storage ve OTA ayrı worker; render yolunda flash, ağ bekleme, kontrolsüz allocation yok. Tek donanım sahibi, sınırlı kuyruklar, sabit maksimum pixel/segment/JSON depth/istek boyutu. Komutlar idempotent request ID ve revision ile uygulanır; kuyruk dolunca açık 429/503, stream verisinde latest-wins. Ağ kesintisi yerel efekti durdurmaz; geçici renderer yükünde FPS düşür, pahalı efektleri bırak, statik güvenli renge geç, ardından OFF. Histerezis ve geri dönüş limiti; yeniden başlatma fırtınası yok.

**Önemli WS2812B fiziksel gerçeği:** data pinini LOW yapmak, MCU resetlemek veya level shifter'ı kapatmak LED'lerin son latch edilmiş rengini söndürme garantisi değildir. Sağlam sürücü ile sıfır frame gönder; çıkış doğrulanamıyorsa ürünün elektriksel riskine göre donanımsal power cut-off, uygun akım koruması ve fail-safe enable ekle. Yazılımsal tahmini akım limiti sigorta değildir. Bilinmeyen/bozuk konfigürasyonla yüksek parlaklık açılmaz. Kullanıcı açıkça seçmişse normal boot'ta sınırlı restore; fault boot'ta OFF veya doğrulanmış düşük güç.

## 3. R59 — OTA ve geri dönüş

[D1–D3] ESP-IDF native OTA API'si, iki eş boyutlu app slotu + otadata. Normal OTA bootloader/partition table yazmaz. Signed manifest (target, board rev, image size/hash, version, security epoch, schema compatibility) ve üretici imzalı image; upload ve download aynı doğrulamadan geçer. Transport TLS ile doğrulanır; yerel/offline imzalı dosya yükleme mümkün. Hash tek başına kaynak doğrulamaz.

Durum makinesi: IDLE -> AUTHORIZED -> PREFLIGHT -> WRITING_INACTIVE -> VERIFIED -> SET_BOOT -> PENDING_VERIFY -> VALID. Her yazma hatası/timeout/cancel -> ABORT -> mevcut slot; PENDING_VERIFY hatası -> INVALID/ABORTED -> eski slot (uygun ve geçerliyse). Açılışta yalnız app_main'e ulaşmak başarı değil: explicit mark_app_valid_cancel_rollback, config dry-run, render/driver health, heap reserve, watchdog, yerel yönetim worker ve storage read/write testleri. İnternet bağlantısı başarı şartı değil. İlk boot hedefi 30 s içinde karar; watchdog reset/power loss onaydan önce rollback tetikleyebilir. Onaydan sonra meydana gelen hata için ayrıca boot-loop safe mode gerekir.

Config migrasyonu copy-on-write: eski şema ve eski slotun config generation'ı saklanır. Yeni slot yalnız staging generation'ı okur; onay sonrası yeni kayıt publish edilir; aradaki reset durumunda app/şema uyumlu kaydı seçer. Eski kopya rollback penceresi sona ermeden silinmez. Anti-rollback eFuse security epoch artırımı normal sürüm numarası değildir, sınırlı ve geri alınamaz; iki güvenli kurtarma yolunu doğrulamadan artırma. Önce test cihazlarında eFuse provisioning, sonra kademeli dağıtım. Eski slot epoch nedeniyle boot edemeyebilir; bu durumda onaylanmış aynı/yüksek epoch kurtarma imajı gerekir. Factory/test partition'larıyla anti-rollback uyumluluğu SDK hedefi bazında kontrol edilir.

Kesinti sonrası tam baştan tekrar indirme P0 için yeterli; resume/delta P2 (offset/hash/provenance ve güç kesintisi kanıtı gerekli). Aynı anda tek update, bounded chunk, toplam boyut kontrolü, ilerleme watchdog'u. OTA esnasında stream/efekt yükü düşürülür; global watchdog kapatılmaz. Kullanıcı onayıyla normal update, otomatik güvenlik güncellemesi opt-in ve zaman pencereli. Geçersiz imza veya downgrade hiçbir zaman UI bypass ile kabul edilmez.

## 4. R60 — Persistence, flash ömrü

[D4–D5] NVS küçük anahtar/değer ve credentials, LittleFS büyük preset/palette/scene için uygun aday. NVS commit'in çok anahtarlı uygulama işlemi olduğu varsayılmaz. LittleFS copy-on-write dosya sistemi garantisi uygulama çapında multi-file transaction garantisi değildir. CRC bozulma tespiti; saldırgana karşı MAC/imza başka gereksinimdir.

İki generation A/B: header magic, schema, generation, length, CRC + payload. Tek storage worker yeni generation'ı inactive konuma yazar, tüm return/byte count/flush/sync/close sonuçlarını kontrol eder, yeniden okuyup doğrular; tek atomik commit kaydı/rename ile yayınlar. Boot'ta doğrulanmış en yüksek uyumlu generation seçilir; pointer da bozulabiliyorsa iki kaydı tarar. Bir slot arızalıysa diğerini seç, ikisi arızalıysa salt okunur recovery ve kullanıcıya export/restore; mount failure'da otomatik format yok. Dirty ancak durable success sonra temizlenir. Config ACK applied (RAM) ve persisted (flash) ayrı. Preset değişikliği debounce 2 s, maksimum dirty bekleme 30 s; açık Save hemen kuyruklar; sürekli stream/slider, boot ve log olayları flash'a yazılmaz. Bu değerler ürün hedefi, ölçüm değildir.

**Ömür örneği:** varsayım 10.000 erase/sector (gerçek flash datasheet gerekir), 16 etkin 4 KiB sektör, write amplification 4, her kayıt ortalama 1 sektör eşdeğeri. İdeal dağılımda kayıt bütçesi 10.000×16/4=40.000. 60 kayıt/gün ≈ 1,83 yıl; 10/gün ≈ 10,96 yıl; 1/s ≈ 11,1 saat. Model NVS'nin gerçek append packing'ini temsil etmez; ölçülen fiziksel erase sayısı ile güncellenir. 5 yıl için örnekte günlük yaklaşık 21 kayıt üst sınırı, güvenlik katsayısı 2 ile yaklaşık 10. Gerçek NVS entry ve FS metadata, hot blocks, sıcaklık/retention ve minimum endurance hesaba katılır. Per-frame kalıcı yazma yasak; HIL flash erase sayacı ölçümü ve güç kesintisi. NVS NO_FREE_PAGES için kör erase yok, partition migration/recovery. SDK destekliyorsa erase verification denenir.

## 5. R61 — Boot, watchdog ve brownout

BOOT -> SAFE_OUTPUT -> LOAD_VALIDATED_CONFIG -> INIT_DRIVER -> START_LOCAL_SERVICES -> HEALTHY. Hata -> DEGRADED -> RECOVERY. Boot-loop politikası önerisi: 120 s stabil olmadan 3 ardışık panic/WDT reset -> safe mode, kötü config/efekt uygulanmaz. RTC retention sayaçları her power loss'ta kalıcı olmayabilir; reset nedeni ayrıştırılır, flash checkpoint seyrek ve sınırlıdır. Brownout bir güç sorunudur, başarılı kalıcı yazma garantisi değildir. Brownout detector aktif, kart için eşik ve güç rampası laboratuvarda belirlenir; besleme stabil olmadan flash yazma/LED güçleme yapılmaz.

IWDT ve TWDT farklı sorunları izler. Görevler yalnız anlamlı ilerleme olduğunda heartbeat verir; supervisor kayıp progress'i tespit eder. Task reset her durumda güvenli değildir: mutex/peripheral sahipliği belirsizse tam reset. Öneri WDT 5 s, OTA kendi ilerleme deadline'ı, heartbeat 250 ms (ölçümle ayarlanır). Recovery yerel, fiziksel presence ile provisioning; kimlik denetimi bypass yok. Fabrika reset fiziksel uzun basma + açık kullanıcı onayı veya güvenli yerel prosedür; otomatik veri silme yok.

## 6. R62 — Yerel ağ ve kimlik mimarisi

Varsayılan: açık admin/stream/OTA yok, UPnP port forwarding yok, telnet/debug yok, CORS kapalı; discovery yalnız minimum cihaz türü/adı. İlk eşleme fiziksel düğmeyle süreli (öneri 5 dk), benzersiz yüksek entropili kurulum sırrı veya QR, ortak fabrika parolası yok. TLS güveni kurulmadan kullanıcı parolasını ağ üzerinden taşıma; yerel self-signed sertifika için doğrulanmış fingerprint/pairing veya güvenilen yerel CA. Sertifika uyarılarını kör geçme çözüm değildir. Yerel kullanım için bulut/harici DNS/NTP bağımlılığı yok; saat yokken monotonic oturum timeout, sertifika bootstrap tasarımı ayrı test edilir.

| Yetki | İzin |
|---|---|
| Eşlenmemiş | minimum discovery, fiziksel açılan provisioning |
| Viewer | redacted state/info |
| Controller | ışık/efekt/sahne kontrolü |
| Admin | config, token yönetimi, reboot, imzalı OTA |
| Fiziksel recovery | sahiplik reseti ve doğrulanmış kurtarma |
| Integration | yalnız izin verilen endpoint/protokol, ayrı revoke edilebilir credential |

Merkezi deny-by-default policy; HTTP, WS, MQTT ve yerel komut yolları aynı yetki modeline bağlanır. Opaque rastgele 128+ bit session token, RAM'de sınırlı tablo, session başına scope/idle/absolute expiry (15 dk/8 saat admin önerisi), rotate login, revoke logout/password change, reset'te temizle. Cookie kullanılırsa Secure/HttpOnly/SameSite=Strict ve CSRF token; bearer için token URL/log/localStorage'a yazılmaz. WS Origin ve handshake auth + her mesajda scope, revoke sonrası kapatma. Exact origin/host allowlist, DNS rebinding/redirect testleri; CORS auth yerine geçmez. GET hiçbir state değişikliği yapmaz. Password hash salted KDF (PBKDF2-HMAC-SHA256 veya uygun SDK destekli alternatif) cihazda ölçülen 100–250 ms hedefiyle, minimum kullanıcı parola uzunluğu 12 ve yaygın parola reddi. Düşük entropili PIN tek uzaktan admin sırrı olmaz. Login 5 başarısızdan sonra artan gecikme, per-client + global bounded budget; kalıcı global kilit veya reboot yok. 16 KiB başlangıç HTTP body limiti (OTA hariç streaming), depth 16, 4 WS client başlangıç üst sınırı; hedefe göre revize. İstemciye genel hata; logda credential yok.

DDP/E1.31/Art-Net gibi kimlik doğrulamasız uyumluluk protokolleri kapalı gelir. Kullanıcı açıkça etkinleştirir, ayrı port/arayüz/VLAN ve kaynak sınırları, yalnız LED state, admin yolu yok. IP allowlist tek başına güvenilir kimlik değildir. Realtime timeout sonrası önceki güvenli sahne. TLS mümkün olmayan legacy mod açık risk bildirimiyle ayrı profil; üretim güvenli profilinde management plaintext yasak.

## 7. R63 — Donanım güvenliği ve bütçeler

[D6–D9] Secure Boot V2 destekli klasik ESP32 rev3+, S3 ve C3 rev0.3+ için RSA tabanlı doğrulama (seçilen IDF sürümü ve silikon revizyonunu doğrula); eski ESP32 V1 farklı mekanizma, eşdeğer kabul edilmez. Flash Encryption gizlilik sağlar, tek başına image authenticity sağlamaz. Klasik ESP32 ile S3/C3 XTS-AES şeması aynı değildir. NVS encryption ayrı ayar/anahtar bölümüdür; eFuse genel parola deposu değildir. Wi-Fi/MQTT credentials geri okunması gereken secret, parola hash'iyle aynı saklama biçimi değildir. Flash şifreleme runtime memory, kötü yetkili kod veya tüm fiziksel saldırılara karşı garanti değildir.

| Hedef | Kaynak özellikleri (nominal) | Önerilen profil |
|---|---|---|
| ESP32 rev3+ | 520 KiB SRAM, çift çekirdek tipik; PSRAM modüle bağlı | Legacy/uyum, TLS 1–2 bağlantı hedefi, sınırlı efekt |
| ESP32-S3 | 512 KiB SRAM, çift çekirdek; PSRAM seçenekleri | Referans üretim hedefi, 8+ MiB flash, PSRAM opsiyonu |
| ESP32-C3 rev0.3+ | 400 KiB SRAM, tek çekirdek | Minimal profil, tek TLS handshake, azaltılmış LED/segment/WS sınırı |

Nominal SRAM serbest heap değildir; IRAM, DMA-capable internal memory, Wi-Fi ve RTOS ayırmaları düşülür. PSRAM her DMA/ISR verisi için uygun değildir. Ölç: idf.py size/size-components, heap_caps_get_free_size, largest free block/minimum free, stack high water, render jitter, OTA flash erase latency, TLS handshake peak. Başlangıç bütçeleri (ölçülmemiş): opaque session 16×96 B=1.5 KiB; log ring 128×48 B=6 KiB; 2×RGB framebuffer 1000×3×2=6 KB (driver buffer/metadata hariç); command queue 32×128 B=4 KiB; TLS per-connection 25–60 KiB planlama aralığı (SDK örneği server ölçümü değildir). Hedef internal heap reserve 40 KiB/contiguous 24 KiB yoğun durumda; C3'te aynı eşiği sağlayamıyorsa özellik/bağlantı sayısını azalt, eşiği ölçmeden düşürme. SDK/build profilinin gerçek haritası şart.

Örnek flash hesabı (MiB): 8 MiB cihazda 0.125 boot/table/reserved + 0.016 otadata + 0.064 NVS/keys + 2×2.5 OTA + 0.125 core dump + 1.5 FS = 6.83 MiB, yaklaşık 1.17 MiB pay; gerçek alignment (app 64 KiB), encryption/signature overhead ve flash layout kontrol edilir. 4 MiB'de 2×1.5 + 0.125 + 0.016 + 0.064 + 0.125 + 0.5=3.83 MiB, yaklaşık 0.17 MiB pay; uygulama slotunu aşarsa özellik azalt veya daha büyük flash, A/B'den vazgeçme. Üretim imajı slotun %85'inden küçük hedefi.

Üretim anahtarları: offline/HSM signing, CI yalnız public verification key veya sınırlı imzalama hizmeti, development key üretimden ayrı, cihaz başına flash/NVS anahtarı. Key rotation için hedefin digest slot/revocation yeteneğini doğrula; klasik ESP32 ve S3/C3 aynı sayıda slot varsayılmaz. Key loss/revocation tatbikatı; yedek saklama ve iki kişi onayı. eFuse yazımı geri dönüşsüz; target/revision/voltage, blank state ve imza doğrulaması preflight; sacrificial board ile kurtarma kanıtı. JTAG/UART ROM download politikası SKU'ya göre, güvenli servis yolu doğrulanmadan kalıcı kapatma yok. S3 USB-OTG ROM DFU kısıtları ayrıca doğrulanır. Açık geliştirici kartında irreversible ayarlar varsayılan uygulanmaz; signed OTA ve threat model yine geçerli.

## 8. R64 — Test mimarisi

Host: saf C/C++ state/config/renderer core, fake clock/flash/network/allocator. Unity/CMock veya GoogleTest; deterministic property tests, ASan/UBSan ve ayrı TSan uygun host kodunda, coverage gcov/llvm-cov. Fuzz: JSON, binary parser, migration, manifest, segment geometry, frame length; seed corpus + regressions; yalnız yerel harness. Static: compiler warnings, clang-tidy, Cppcheck/Clang analyzer, secret scan; IDF Monitor bir statik analiz aracı değildir. Target: ESP-IDF Unity, gerçek board matrix, GPIO/power/logic analyzer, current monitor, relay ile güç kesme. CI her PR host/test/build; nightly fuzz ve HIL; release uzun soak ve imza. Debug sanitizers üretim firmware'de zorunlu değildir. Test failures artifact ve seed ile yeniden üretilebilir. Kritik state machine transition/negative branch coverage %100 hedefi; toplam coverage tek başına kalite değildir.

## 9. R65 — Diagnostics ve gizlilik

RAM bounded ring, monotonic timestamp + varsa doğrulanmış wall time, event_id, build ID, reset reason, operation, error code, free/largest heap, stack high water, frame p95/p99, dropped frames, network reconnect, OTA state, persistence generation ve fault counter. Her frame log yok; rate limit/dedup, loglar dolunca eskiyi at; kritik sayaçlar ayrı. UI kullanıcıya son kaydetme hatası, recovery, update rollback nedenini anlaşılır gösterir. Core dump ayrı şifreli partition, admin + fiziksel onay gerekirse export, secrets içerebilir; otomatik internete gönderim yok. Yerel redacted support bundle: SSID/parola/token/IP kişisel detayları varsayılan maskeli; binary dump ayrıca açık izin, retention ve silme. Build ID ile ELF/map arşivi; cihaz saati olmadan UTC uydurulmaz. Reset reason tek başına kök neden değildir.

## 10. R66 — Ölçülebilir kalite kapıları

Tüm değerler önerilen başlangıç kabul kriteridir, elde edilmiş sonuç değildir. Hedef profil: 1000 RGB pixel tek 800 kHz bus için fiziksel yaklaşık 30 ms/frame + reset süresi; 60 FPS bu topolojide mümkün değildir. 30 FPS veya paralel output ayrı test hedefi; diğer profiller kapasiteye göre ilan edilir.

| Gate | Başlangıç kabul ölçütü | Yöntem |
|---|---|---|
| G01 | Yetkisiz state/config/OTA/reboot değişikliği 0; endpoint matrisi %100 | İki istemci, expiry/revoke, WS origin/CSRF/Host, legacy isolation |
| G02 | Bozuk/yanlış hedef/imzasız/düşük epoch OTA kabulü 0 | Signed fixture, negative manifest, lab board |
| G03 | En az 100 güç kesintisi/board profili: boot edilebilir eski/yeni slot, kalıcı brick 0 | Her OTA fazında deterministik + rastgele kesme; rollback <=60 s hedef |
| G04 | En az 500 random persistence power cut/profil; old/new valid generation, kısmi kabul 0 | ENOSPC, short write, close/sync failure, migration ve rollback |
| G05 | 3 ardışık early crash sonrası safe mode, veri otomatik silinmez | WDT/panic fault; recovery <=60 s hedef |
| G06 | 72 saat soak nightly/RC öncesi, 168 saat release candidate; 0 beklenmeyen reset/panic, 0 monoton heap leak | Her hedefte en az 3 kart; heap 1 saat warmup sonrası drift <=2% (trendle) |
| G07 | Normal yükte UI komut ACK p95 <=100 ms, p99 <=250 ms; target 30 FPS senaryosunda dropped frame <=1% | Yerel lab ağı, 2 controller + 1 stream; fiziksel bus limiti ölç |
| G08 | Heap reserve >=40 KiB ve largest >=24 KiB; stack margin >=25% ve >=512 B | Worst case TLS + render + storage; hedefe göre profili daralt |
| G09 | Fuzz her kritik harness PR 5 dk, nightly 1 saat, release 8 saat; unresolved unique sanitizer crash 0 | Seed/corpus sakla; timeout/OOM sınıflandır |
| G10 | Host unit/integration pass %100, critical branch >=90%, state transition ve yetki matrisi %100, core line >=85% | Coverage trend; justified exclusions |
| G11 | Release benchmark p95 render/ACK/heap regressions <=10% aynı fixture'da ve mutlak limitler sağlanır | Önceki stable baseline, en az 5 repeat |
| G12 | 100 ağ disconnect/reconnect, yerel efekt sürer, recovery p95 <=15 s ağ geri geldikten sonra | AP/router fault, DHCP loss, queue saturation |
| G13 | Fiziksel rail/LED current/thermal limit aşımı yok, fault çıkışı güvenli | Kart/BOM limitine göre ölç; reset sonrası LED latch senaryosu dahil |
| G14 | SBOM tam, unresolved reachable critical/high güvenlik riski 0, release imza ve provenance doğrulanır | CI dependency scan + manual triage |
| G15 | Temiz iki bağımsız build unsigned payload hash eşit veya farklar belgelenip açıklanır; imzalı paket doğrulanır | Pinned environment, deterministic build |
| G16 | Log/export içinde secret fixture sızıntısı 0; crash dump erişimi yetkili ve açık onaylı | Redaction/ACL testleri |

0 başarısızlık 100 testte mutlak güvenlik değildir; bağımsız denemelerde yaklaşık %3 üst %95 hata olasılığı (rule of three), 500 için %0.6. Test çeşitliliği ve bağımsızlık sınırlamalarını raporla. Brownout ve kesintiler gerçek donanım/ölçümle yapılır; koruma devreleri devre dışı bırakılmaz.

## 11. R67 — Tedarik zinciri ve ürün yaşam döngüsü

[D10–D16] ESP-IDF/Arduino varsa toolchain, Python/node paketleri, submodules, SDK, CI action commit SHA ve dependency lock pin; kontrolsüz 'latest' yok. Her PR dependency review, SBOM SPDX veya CycloneDX (firmware + web UI + build bileşenleri), OSV/GH advisories/Espressif advisories, NVD/CVE doğrulaması, VEX reachability ve remediation owner. Üçüncü parti binary provenance/izin kontrolü, license notice ve kaynak sağlama yükümlülükleri dağıtım modeline göre incelenir; hukuki uygunluk iddiası yok.

Protected release branch, review, minimal CI permissions, untrusted PR'da signing secret yok, reproducible unsigned artifacts (SOURCE_DATE_EPOCH, stable paths, pinned compiler/container digest, networkless build), build ID ve signed manifest; randomize edilen imza byte'larının birebir eşit olması gerekmez. Publish immutable artifacts, checksum/provenance, version notes, rollback compatibility. Kademeli rollout lab -> pilot -> stable, alarm halinde durdur. Cloud zorunlu değil: yerel yükleme ve kullanıcı tarafından indirilmiş doğrulanmış artifact. Güvenlik triage hedefi kritik 24 saat, mitigasyon 72 saat, patch hedefi 7 gün; high 30 gün, diğerleri risk bazlı. Gerçek SLA ve destek süresi ürün satışından önce belirlenmeli (öneri son satıştan 5 yıl, kaynak/finans doğrulaması gerekir). SECURITY.md/PSIRT, özel bildirim kanalı, koordineli disclosure ve revocation prosedürü önerilir; bu araştırma bunları repo içinde oluşturmaz.

## 12. STRIDE tehdit modeli

Varlıklar: fiziksel LED/güç güvenliği, firmware signing trust, Wi-Fi/MQTT secrets, config/preset, admin/control session, uptime, build/provenance. Aktörler: sahip, yerel entegrasyon, aynı LAN'daki yetkisiz istemci, tarayıcıdaki yabancı origin, fiziksel erişimli kişi, kötü/bozuk update/dependency. Sınırlar: B1 fiziksel pairing; B2 LAN/transport->API; B3 parser->policy/state; B4 flash->boot; B5 build/sign/release; B6 renderer->electrical output. S/T/R/I/D/E = spoofing/tampering/repudiation/information disclosure/denial of service/elevation. Risk önceliği P0/P1/P2; değerlendirme tasarıma yönelik H, referans S/A/D varsa belirtilmiştir. Tüm testler yetkili lab/host'ta.

| ID / STRIDE / sınır | Koşul ve etki | Kanıt | Önleme | Kurtarma | Test |
|---|---|---|---|---|---|
| T01 S/E B1 P0 | ortak kurulum sırrı -> sahiplik kaybı | D12 | benzersiz secret, fiziksel pencere | revoke/re-pair | G01 |
| T02 E B2 P0 | ortak auth state -> admin yetkisi taşar | S+A SEC01 | session isolation | revoke all | G01 iki client |
| T03 I B2 P0 | config GET açık -> ağ metadata | S+A SEC02 | read ACL, redacted DTO | token rotate, audit | G01/G16 |
| T04 T/E B2 P0 | foreign origin/CSRF/WS -> state değişimi | S SEC03–05 | origin/host+CSRF+auth | session revoke | G01 |
| T05 S/I B2 P1 | dinleme/MITM -> credential çalma | D12 | verified TLS/pairing | rotate credentials | G01 lab TLS |
| T06 D B2 P0 | flood/çok socket -> heap exhaustion | H | rate/budget/timeout | reject/degrade | G07/G08 |
| T07 T/E B3 P0 | malformed payload -> parser crash/corruption | H | bounded validation | drop, safe restart | G09 |
| T08 T/D B3/B6 P0 | out-of-range config -> elektriksel/availability risk | H/S BUG03 | range/resource/power policy | safe output | G13 |
| T09 T/E B4/B5 P1 | unsigned/wrong image -> persistent takeover | D1/D6 | signed image/manifest + secure boot | verified rollback | G02/G03 |
| T10 T/E B4 P1 | old vulnerable firmware -> downgrade | D1–3 | epoch lifecycle | signed same/higher epoch recovery | G02 |
| T11 I B4 P1 | flash extraction -> credentials | S SEC06/D7 | flash/NVS encryption | revoke, re-provision | G16 + lab read |
| T12 T/E B5 P1 | compromised CI/dependency -> signed malicious release | D15 | isolated signing/review/provenance | halt, revoke/rotate | G14/G15 |
| T13 R B2/B5 P1 | admin/update action disputed -> diagnosis loss | H | bounded event/audit + build ID | export evidence | G16 |
| T14 I B2 P1 | support dump exposes secrets | H | ACL + consent/redaction | delete/rotate | G16 |
| T15 D B6 P0 | controller crashes, LEDs latch high -> unsafe output | H | independent electrical protection | power cut where required | G13 |
| T16 E B2 P0 | legacy realtime path reaches admin | H | scope separation | disable/revoke integration | G01 |
| T17 S/T B1/B2 P1 | fake recovery/update service -> takeover | H | physical presence + verified signing | signed recovery | G02 |
| T18 D B2 P0 | login lockout abuse -> owner inaccessible | H | bounded delay + local recovery | owner re-pair | G01/G12 |
| T19 T/R B3 P0 | retries/out-of-order commands -> stale config | H | revision/idempotence | resync snapshot | G04/G07 |
| T20 I/E B4 P1 | exposed debug/provisioning -> secret or code access | D6–9 | SKU-specific hardening | revoke/replace | provisioning HIL |

## 13. FMEA (Failure Modes and Effects Analysis)

Severity S: 1 negligible, 2 minor, 3 degraded, 4 unavailable/data loss, 5 safety/security critical. Occurrence O and Detection D: 1 low/easily detected, 5 high/hard to detect. Scores below are illustrative pre-test engineering estimates, not empirical probabilities. RPN=S×O×D prioritizes investigation; every S=5 is release-blocking until mitigated regardless of RPN. Re-score with measured test evidence and owner acceptance.

| ID / failure mode | Koşul / etki | Kanıt | S/O/D/RPN | Önleme | Kurtarma | Test |
|---|---|---|---|---|---|---|
| F01 allocation fail | fragmentation -> renderer unavailable | S BUG04/05 | 4/3/3/36 | bounded pools/invariants | lower profile | G08/G09 |
| F02 short write | FS full -> config loss | S BUG01/02 | 4/3/3/36 | check every return | old generation | G04 |
| F03 power cut save | half record -> invalid boot | D4/5 | 4/3/3/36 | A/B record | old valid | G04 |
| F04 flash wear | frequent saves -> bad sectors | D4/H | 4/3/4/48 | debounce/erase budget | read-only recovery | G04 wear |
| F05 OTA interrupted | inactive slot partial -> update fail | D1 | 4/3/2/24 | A/B verify first | retry old | G03 |
| F06 new firmware crash | pending boot -> unavailable | D1 | 4/3/2/24 | explicit health gate | rollback | G03/G05 |
| F07 migration mismatch | old app cannot read data -> loss | H | 4/3/4/48 | compatible generations | restore old | G04 |
| F08 antirollback misstep | epoch invalidates fallback -> brick | D1 | 5/2/4/40 | test both recovery paths | eligible signed image/service | G02/G03 |
| F09 brownout | rail collapse -> reset/data loss | H | 5/3/3/45 | detector + power margin | safe boot | G04/G13 |
| F10 task deadlock | mutex starvation -> no frames | H | 4/3/3/36 | ownership/deadlines | watchdog | G05 |
| F11 network outage | control loss | H | 3/4/1/12 | local autonomy | reconnect backoff | G12 |
| F12 stream overload | queue growth -> latency/OOM | H | 4/3/2/24 | bounded queue/drop | local state | G07/G08 |
| F13 bad segment map | invalid index -> wrong effect/crash | S BUG03/H | 3/3/2/18 | checked geometry | static scene | G09 |
| F14 LED latch | MCU reset with LEDs high -> thermal risk | H | 5/3/4/60 | zero frame/power interlock as required | hardware safe state | G13 |
| F15 log saturation | flash/heap wear -> lost diagnosis | H | 3/3/2/18 | RAM ring/rate limit | rotate/export | G06/G16 |
| F16 lost signing key | updates impossible | H | 5/2/4/40 | escrow/rotation drill | recovery trust path | G14 |
| F17 config both copies bad | cannot load -> unavailable | H | 4/2/3/24 | validation and backup | read-only setup | G04/G05 |
| F18 timing overflow | long uptime wrap -> freeze | H | 4/2/3/24 | modular arithmetic/fake clock | restart subsystem | G06 + wrap test |
| F19 bad peripheral init | wrong pin/driver -> unsafe output | H | 5/2/3/30 | GPIO capability/board profile | disable output | G13 |
| F20 compromised release | trusted bad code -> takeover | H/D15 | 5/2/5/50 | review, isolated signing | halt/revoke | G14 |
| F21 failed eFuse provisioning | irrevocable lock -> brick | D6–9 | 5/2/4/40 | sacrificial board + preflight | verified service/RMA | provisioning HIL |
| F22 watchdog false positive | OTA/flash stall -> reboot | H | 4/3/3/36 | measured deadline/worker | rollback/backoff | G03/G05 |

## 14. Uygulama sırası ve release kararları

1. Mimari sözleşmeler: state ownership, authorization matrix, validation/resource limits, physical safe-output contract. G01/G08/G13 test skeleton.
2. Persistence + reset/safe mode + diagnostics. G04/G05/G16.
3. Signed A/B OTA + config migration, offline pairing/TLS. G02/G03.
4. Host fuzz/static/CI and target HIL, profiles/budget measurement. G06–G12.
5. Production signing/provisioning, Secure Boot + flash/NVS encryption, supply chain lifecycle. G14/G15 + irreversible provisioning drill.

Release blocker: herhangi S5 kontrolü kanıtsız, herhangi P0/P1 test gate fail, imza/rollback/credential isolation yok, reachable high/critical risk unresolved, açıklanmamış build farkı, elektriksel sınır doğrulanmamış. Ürün profili/board revision/SDK pin ve test fixtures onaylandıktan sonra acceptance sayıları yeniden kalibre edilir; hiçbir hedef sessizce gevşetilmez. Gerçek HIL ve production qualification daha sonra geliştirme aşamasında yürütülecek işlerdir; araştırma tamamlandı demek bu testlerin geçtiği anlamına gelmez.

## 15. Kaynaklar ve açık doğrulamalar

Erişim/araştırma tarihi 2026-12-12. Sabit WLED kaynakları bölüm 1'de. Aşağıdaki Espressif stable/latest linkleri değişkendir; üretim seçimi yapıldığında aynı SDK release sürümüne sabitlenmelidir. Resmi kaynaklar öncelikli; üçüncü taraf blogları normatif kanıt sayılmaz.

- D1 [ESP-IDF ESP32 OTA](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/system/ota.html); D2 [S3 OTA](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/ota.html); D3 [C3 OTA](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/system/ota.html).
- D4 [ESP-IDF NVS](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/storage/nvs_flash.html); D5 [littlefs upstream](https://github.com/littlefs-project/littlefs).
- D6 [ESP32 Secure Boot V2](https://docs.espressif.com/projects/esp-idf/en/v4.4/esp32/security/secure-boot-v2.html); D7 [ESP32 flash encryption](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/security/flash-encryption.html); D8 [S3 Secure Boot V2](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/security/secure-boot-v2.html); D9 [C3 Secure Boot V2](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/security/secure-boot-v2.html).
- D10 [ESP-IDF mbedTLS memory example](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/protocols/mbedtls.html).
- D11 [OWASP IoT Security Testing Guide](https://owasp.org/projects/iot-security-testing-guide/); D12 [OWASP IoT Security Verification Standard](https://owasp.org/www-project-iot-security-verification-standard/); D13 [NISTIR 8259 series](https://www.nist.gov/itl/applied-cybersecurity/nist-cybersecurity-iot-program/nistir-8259-series).
- D14 [NVD CVE-2026-71264](https://nvd.nist.gov/vuln/detail/CVE-2026-71264); D15 [NIST SSDF SP 800-218](https://csrc.nist.gov/pubs/sp/800/218/final); D16 [Espressif security advisories](https://github.com/espressif/esp-idf/security/advisories).
- Ek uygulama referansları (bu turda tüm sayfalar ayrı ayrı denetlenmedi): [ESP-IDF watchdog](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/system/wdts.html), [core dump](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-guides/core_dump.html), [heap debug](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/system/heap_debug.html), [CWE](https://cwe.mitre.org/), [CycloneDX](https://cyclonedx.org/), [SPDX](https://spdx.dev/), [OSV](https://osv.dev/), [libFuzzer](https://llvm.org/docs/LibFuzzer.html), [reproducible builds](https://reproducible-builds.org/).

**Açık sınırlar:** WLED'in bütün build flags ve dependency CVE matrisi, SEC-07'nin tüm build'lerdeki imza davranışı, BUG04/05 runtime erişilebilirliği, kısmi GHSA kimliği ve AR2024-008 etkisi bu çalışmada kesinleştirilmedi; adaylar doğrulanmış yeni açık olarak sunulmadı. Luma donanım SKU, gerçek flash dayanımı, bellek/latency/power ölçümleri, sertifika bootstrap UX'i ve release destek bütçesi henüz belirlenmiş değil. Bu araştırma tasarım kararları ve doğrulama planı sağlar, sertifikasyon veya test sonucu değildir.
