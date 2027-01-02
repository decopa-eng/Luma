# Luma | Ajan devir ve kabul planı

Luma, iki 4 MiB ESP32-D0WD-V3 kartında çalışan, yerel öncelikli tek bir 1D WS2812B aydınlatma ürünüdür. DEV-01 rev3.1 ve DEV-02 rev3.0 aynı esp32 hedefini kullanır. INMP441 ve Home Assistant MQTT kullanıcı tercihiyle açılır. [ADR0080](../adr/0080-corrected-two-esp32-reference-boards.md) eski C3 kayıtlarını geçersiz kılar.

## İlk beş dakika

1. [AGENTS](../../AGENTS.md), [karar otoritesi](../architecture/DECISION_AUTHORITY.md) ve [yürütme yöntemi](../adr/0006-focused-development-execution.md) ile başla. [PROGRESS](PROGRESS.md) içindeki en son **DEVİR** kaydını ve ondan sonraki değişiklikleri oku. İlk kayıt 2027-01-02 tarihli.
2. Aşağıdaki komutlarla dal ve çalışma ağacını doğrula. Yerel değişiklikleri koru. Ayrışma varsa farkı incele ve gerekirse ayrı çalışma ağacı kullan. Başkasının değişikliğini silme. Geliştirme dalını değiştiren yeni bir karar varsa onu uygula.

```sh
git fetch origin docs/wp01-execution-readiness
git status --short --branch
git rev-parse HEAD FETCH_HEAD
git log -5 --oneline FETCH_HEAD
git diff --stat HEAD FETCH_HEAD
```

3. [Ana plan](MASTER_WORK_PLAN.md), [görevler](WORK_PACKAGES.md), [bağımlılıklar](work-packages.json), [izlenebilirlik](TRACEABILITY_MATRIX.md), [engeller](BLOCKERS.md) ve [kanıt indeksi](../validation/EVIDENCE_INDEX.md) üzerinden açık işi doğrula. Git yoksa GitHub üzerinden dal SHA’sını al ve dosyaları o SHA ile oku.
4. Aşağıdaki numaralar önerilen çalışma sırasıdır. WP kimlikleri ve bağımlılıkları korunur. Örneğin WP11.01-03,08 ilk üç görevle 08’i kapsar. 02 ve 13 aynı görevlerin farklı kanıt düzeyleridir. Ön koşul ilgili asgari teslimdir. Bir adım bekliyorsa bağımsız hazır adıma geç. 12’de ortak web altyapısını önce, bağlı ekranları ilgili servislerden sonra tamamla.
5. Görev sahibi, değişecek yollar, girdi SHA, pozitif ve negatif senaryo, kaynak bütçesi ve ölçüm yöntemini kaydet. [Kabul kriterleri](../research/ACCEPTANCE_CRITERIA.md) ve [DoD](../architecture/DEFINITION_OF_DONE.md) bağlayıcıdır. Aşağıdaki özetler bunları daraltmaz.

## Uygulama ve kanıt

### 01 · EV175 · Önizleme teslimi

**WP09.07** · EV171D + EV173B, yerel aday

**Kabul** — Kayıt yalnız doğru kare başarıyla tamamlanıp sürücü bitişi doğrulanınca yayımlanır. Güç sınırı sonrası 32 RGB örneği, tek abone, en yeni kayıt ve 5 Hz sınırı sınanır. OFF, eski yetki, geç bitiş, ters saat ve ikinci abonede yanlış kayıt yok. Yavaş okuyucu kontrolü durdurmaz. Dört yerel test ve 10 mutasyon, tam GCC/Clang ve ESP32 kontrolü. Tarayıcı yük testi 12’de.

### 02 · EV176 · Günlük zamanlayıcı

**WP11.01-03,08** · EV167A, saat ve preset sözleşmesi

**Kabul** — Geçerli komşu dakika geçişinde aynı gün en fazla bir aday. Geçersiz saat, DST tekrarı/atlama, geri alma, geçersiz preset, süresi dolmuş izin ve OFF için istenmeyen tetikleme sıfır. Sanal saat izini ve mutasyon çıkışlarını karşılaştır. Gerçek saat ve kalıcılık 13’te.

### 03 · Hazırlık ve açık kararlar

**WP01.01-12** · Dal, mevcut kararlar ve B01

**Kabul** — Mevcut DONE kayıtlarını koru. Her açık kararın sahibi, etkilediği görev ve kapanış kanıtı belli. Kaynak kökeni, lisans kararı, tehdit modeli ve gerçek dal koruma ayarlarını ayrı doğrula. B14 için eski kapsam atıflarını sınıflandır.

### 04 · Tekrarlanabilir ESP32 derlemesi

**WP02.01-15** · 03 araç envanteri, ADR0080

**Kabul** — Temiz derlemelerde SDK/bileşen hash, C++20, istisna ve RTTI kapalı, C ABI, partition, ELF/MAP/BIN ve rev3.0/3.1 uyumu kayıtlı. Yanlış profil reddedilir. Boyut farkları açıklanır. Nihai bağımlılık kararı 18’de.

### 05 · Çekirdek ve görev sahipliği

**WP03.01-15** · 04 araç profili, sanal portlar

**Kabul** — Tek durum sahibi. Eski epoch/fence, kuyruk dolması, geç callback ve tahsis hatasıyla yanlış commit veya erken kaynak iadesi yok. OFF önceliği korunur. Gerçek bağımlılık denetimi, negatif örnekler, sanitizer ve ilgili eşzamanlılık testleri geçer.

### 06 · Yerel güven ve yetkiler

**WP04.01-14** · 05 komut kapısı, B06

**Kabul** — Sahiplik kurulumu ve izinli işlem başarılı. Geçersiz sertifika, yanlış kapsam, süresi geçmiş oturum ve tekrar reddedilir. Düz metne dönüş, günlükte sır veya uzaktan mikrofon izni yok. Gerçek cihaz ve broker kayıtları ayrıca gerekir.

### 07 · Kart kabulü ve HWDiag

**WP05.01-10** · B03–05, B10 ve ilgili işlem izni

**Kabul** — Her kart için ayrı kimlik, pin, besleme ve lot kaydı. Yazmadan önce iki bağımsız 4 MiB okuma ve eşleşen SHA-256. Yanlış cihaz reddi, ayrı yetkili geri yükleme, HW-01–10 ölçümleri. Belirsiz GPIO pasif kalır.

### 08 · LED ve efekt motoru

**WP06.01-18** · 05, fiziksel aşamada 07

**Kabul** — Golden kareler ve güç sınırı geçer. Ocean adayını maliyet ve eşdeğerlik kanıtıyla değerlendir. 10–15 temsilî algoritma, 1D haritalama ve geçersiz geometri reddi sınanır. RMT zaman aşımında tampon erken kullanılmaz. A02/A14 ölçümü 17’de.

### 09 · Ses ve kalibrasyon

**WP07.01-18** · 05, 06 izin modeli, 07, 08

**Kabul** — Sentetik ve gerçek backend çıktısını Float64 referansıyla karşılaştır. Sessizlik, clipping, boşluk, manuel ayar ve izin iptalini sına. Mute sonrası eski veriden modülasyon yok. I2S duruşu, DMA iadesi ve silme onayını gözle. A04–06 ölçümü 17’de.

### 10 · Kalıcı veri ve preset

**WP08.01-15** · 05, 06, depolama portu

**Kabul** — NVS/LittleFS adaylarını gerçek yazma ve geri okumayla değerlendir. Kesintide yalnız doğrulanmış uyumlu nesil seçilir veya güvenli kurtarma açılır. Bozuk kayıt, migration, dry run, undo ve OFF korunumu sınanır. Fiziksel kesinti 16’da.

### 11 · Tanılama ve dışa aktarma

**WP11.04-07** · EV174A, 05 ve ilgili sayaç üreticileri

**Kabul** — Bilinen yük altında sayaçlar bağımsız olay iziyle eşleşir. Geçersiz ölçüm sıfır gibi sunulmaz. Halka taşması sayılır. FPS, jitter, CPU, heap, DMA, stack, reset ve MQTT için kaynak ve örnekleme maliyeti kayıtlı. Çıktıda sır veya PCM yok.

### 12 · Yerel web ve API

**WP09.01-06,08-17** · 01, 06, 08, 10, ekranlara göre 09/11/13–15

**Kabul** — REST/WS ile uygulanan durum eşleşir. Yeniden bağlantıda eski komut uygulanmaz. WAN yokken IP erişimi, 320/375 px, TR/EN, klavye, yardımcı teknoloji, azaltılmış hareket ve yavaş preview sınanır. Gzip hedefleri ilk 48, toplam 96, bunun içinde kurtarma 12 KiB. A11/12/15 raporu.

### 13 · Zamanlayıcıyı komut yoluna bağla

**WP11.01-03,08** · 02, 05, 06, 10

**Kabul** — Gerçek saat kaynağı, saat dilimi ve yeniden başlatmada tekrar politikasını kaydet. Komut uygulanmadan hemen önce izin, OFF, manuel öncelik ve preset nesli yeniden denetlenir. Yeniden başlatma ve saat düzeltmesinde sürpriz telafi yok. A16 olay izi.

### 14 · MQTT ve Home Assistant

**WP10.01-18** · 06, 08, 10, B08

**Kabul** — EV147A başarısızlığını koru. Seçilen bağımlılıkla gerçek alıcı ve parçalı iletim doğrulansın. Light/Select, LWT, QoS1 tekrar, temizlik, broker/HA restart ve Web ile eşzamanlı komutlarda gerçek durum tutarlı. Broker yokken çekirdek çalışır. Uygulanabilir HA01–34 sonuçları ayrı. HA24 P2.

### 15 · İmzalı A/B ve kurtarma

**WP12.01-12,14-15** · 04, 06, 10, sürücü duruş onayları

**Kabul** — Yanlış imza, hedef veya revizyon reddedilir. RMT/I2S/DMA durmadan bakım yazımı başlamaz. Sağlık denetimi, imaj onayı, veri seçimi ve uyumlu geri dönüş ayrı izlenir. HA kimliği korunur. Anahtar ve cihaz işlemleri ayrı izinli.

### 16 · Kesinti matrisi

**WP12.13 / WP13.09** · 07, 10, 15, yetkili düzenek

**Kabul** — Her yazma ve seçim sınırına hata enjekte et. Her iki kartta açılan imaj ve veri nesli uyumlu veya tanımlı kurtarma yolu doğrulanmış olmalı. Kısmi veri etkinleşmez. Simülasyon ve gerçek kesinti sonuçlarını ayır.

### 17 · Bütünleşik ürün testi

**WP13.01-08,10** · 01–15 ilgili teslimleri, iki kabul edilmiş kart

**Kabul** — Aynı adayla aşağıdaki ölçüm tablosunu iki kartta ayrı doldur. Karma yükte kontrol, ses, web, MQTT, TLS ve bakım isteğini birlikte sınayıp en kötü değerleri sakla. Eksik profil açık kalır.

### 18 · Karşılaştırma ve sürüm kararı

**WP13.11-14** · 16–17, B07/B09/B11/B13

**Kabul** — A27 için eş koşullu WLED raporu ve kullanıcı kabulü. A28 eşliği, T01–08 nihai SDK kararı, uygulanabilir tüm kapılar ve kalan riskler izlenebilir. Yayın için ayrı izin gerekir.

### 19 · P1 gelişmiş özellikler

**WP14.01-14** · G3 sonrası kabul edilmiş kapsam

**Kabul** — Her özellik için kaynak bütçesi, iki kartta davranış ve P0 regresyonu geçer. DDP, içe aktarma ve uyumluluk için A17–19, efektler için A21 uygulanır. F24/F25 ayrı karara bağlı.

### 20 · P2 Studio ve ileri entegrasyon

**WP15.01-12** · 18 ve gerekli P1 bileşenleri

**Kabul** — Grafik döngüsü ve bütçe aşımı reddedilir. Zaman çizgisi, tempo ve senkronizasyon için A22–24 ve P0/P1 regresyonları geçer. Matter yalnız fizibilite.

### 21 · Her teslimde bakım

**WP16.01-10** · 03 ile başlar, sürekli

**Kabul** — Etkilenen lisans, SBOM, destek, uyumluluk, performans, risk, kullanıcı belgesi ve regresyon kayıtlarını güncelle. Her teslim ayrı kanıtlanır. Paketin tamamı DONE olmaz.

## İki kart için ölçüm formu

Her hücreye gerçek değer, birim ve kanıt bağlantısı yaz. Aday hedefleri ölçümden önce sabitle. Daha sıkı geçerli koşullar korunur. Bu boş formu kanıt dosyasına kopyala.

| Ölçüm | Kabul veya aday hedef | DEV-01 | DEV-02 |
|---|---|---|---|
| A02 | 100/150/300 LED. 300 LED’de nominal 60 Hz, kaçırma <%0,1. 1 saat referans stresinde 0 bozuk kare. 55 Hz yalnız düşük performans modu | — | — |
| A05 | DSP p99 ≤3 ms, ses-ışık p95 ≤100 ms, ortalama ses CPU tek çekirdek ≤%15 aday | — | — |
| A25 | Tepe sonrası iç bellek ≥40 KiB, en büyük genel blok ≥24 KiB, DMA ≥1,25 × sonraki hizalı tahsis, boş stack ≥max(%25,512 B) | — | — |
| Kararlılık | 1 saat stres, 24 saat uzun test, açıklanamayan reset veya sızıntı yok. Ek pre-RC/RC sürelerini de uygula | — | — |
| İmaj | İmzalı ve dolgulu ≤1.559.756 B aday, bölüm ve revizyon uyumu | — | — |
| A27 | Aynı şerit ve koşullar, önceden tanımlı fark sınırları, iş yükü başına 3 × en az 10 dk. p50/p95/p99, FPS, CPU, heap, görev başarısı, bozulma ve reset | — | — |

## Her adımın kapanışı

- [Test stratejisi](../architecture/TEST_STRATEGY.md) ve ilgili sözleşmelerden testleri seç. Doğrudan ve dolaylı regresyonları, negatifleri ve mimari denetimi çalıştır. Ortak sahiplik, OFF, bellek veya zamanlama değişiminde geniş test uygula. Etki belirsizse erişilebilir tam host paketini çalıştır. Düzeltmeden sonra etkilenenleri tekrarla.
- Belge ve plan denetimleri depo kökünde aşağıdadır. Sonuçları kod ve cihaz testlerinden ayrı tut.

```sh
node tests/reference/decision_consistency.js
node tests/reference/operational_contract_models.js
node tests/reference/work_plan_consistency.js
```

- Kanıt indeksine EV kimliği, WP ve kapı, giriş SHA, araç ve yapılandırma, tam komut, ortam, tarih, seed, eşik, ölçüm, log veya run bağlantısı ve arşiv SHA-256 ekle. DOCUMENT, HOST_MODEL, HOST_EXECUTION, TARGET_COMPILE_LINK, DEVICE_HIL ve RELEASE_QUALIFICATION düzeylerini ayrı değerlendir.
- PASS için beklenen değer ve negatif davranış birlikte doğrulanır. FAIL olursa ilk hatayı sakla, kök nedeni ve düzeltme sonrası sonucu bağla. Eksik test NOT RUN, uygulanmayan test gerekçeli NA olur. Ertelenen test için dönüş adımını yaz. İlgili DoD tamamlanmadan DONE verme.
- PROGRESS görev durumunu, EVIDENCE_INDEX test sonucunu tutar. Değişen engelleri BLOCKERS’a işle. Dal ucunu yeniden oku, eşzamanlı değişiklikleri uzlaştır, force kullanma. Uzak commit ve dosyaları geri oku. Donanım, flash, erase, eFuse, sır yükleme, ücret, lisans seçimi ve yayın için mevcut yetki sınırlarını koru.

## Kesinti ve devir

İşe başlarken, test beklemeye geçtiğinde ve her anlamlı teslimde aşağıdaki kaydı PROGRESS sonuna ekle. Aynı iş için en yeni kayıt geçerlidir. Kaynak değişikliklerini erişilebilir bir çalışma dalında veya izinli aktarım paketinde koru. Kayıt kendi commit kimliğini tahmin etmez. Önceki kaynak commit’ini ve doğrulanmış uzak referansı kullan. Yerel dosya tek kopyaysa bunu açıkça belirt. Sır, ham PCM ve cihaz yedeklerini depoya koyma.

```text
DEVİR | tarih/saat ve zaman dilimi | adım | WP | sorumlu | durum
Dal / başlangıç SHA / son kaynak SHA / değişen dosyalar
Kaydedilmemiş fark / erişilebilir paket ve SHA-256 / geri dönüş noktası
Son doğrulanmış işlem / EV / kanıt düzeyi / sonuç
Süren CI run ve job / son kontrol / beklenen çıktı
İlk başarısız koşul / açık B veya R / gereken yetki
Sıradaki tek işlem ve komut / beklenen sonuç / başarısızsa alternatif
Ertelenen testler ve dönüş adımı / bağımsız hazır iş
```

Bekleyen CI varsa önce aynı SHA ve run sonucunu kontrol et. Eksik yerel çalışma için önce uzak dal ve aktarım paketini ara. Bulunamazsa son doğrulanmış girdiden ayrı bir aday oluştur ve yeniden doğrula. Önceki adayın PASS kaydını yeni kaynağa taşıma.
