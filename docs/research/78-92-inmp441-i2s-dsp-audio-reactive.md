# LUMA — 78–92: INMP441, I²S, DSP ve ses tepkili aydınlatma
Tarih: 2026-12-12. Durum: **INCOMPLETE — doğrulanmış kısmi araştırma ve düzeltme revizyonu.** Bu dosya önceki Deep Research metninin hatalı önerilerini geçersiz kılar; tam kaynak denetimi veya cihaz benchmarkı yapılmış izlenimi vermemelidir. Üretim kodu değildir. Kullanıcı gereksinimi: ESP32 + WS2812B + INMP441, özgün yerel firmware. S3 referans aday, klasik ESP32 uyumluluk profili; SKU kesinleşmedi.
 
## 0. Kanıt sınıfları, kapsam ve denetim geçmişi
[D] veri sayfası / resmi doküman; [K] bu oturumda okunan kaynak; [H] hesap; [T] tasarım tahmini veya hedef; [A] açık doğrulama. Bağımsız fiziksel ölçüm yok. Üreticinin yayımladığı benchmark Luma ölçümü değildir. İki dilde aynı üretici sayfası bağımsız ölçüm değildir.
- Tur 1: önceki metin ve ilk 15 maddelik komut yeniden okundu. Hatalar: FPU yok, 8×64 byte DMA, Fs ikiye katlama, 22.05 kHz geçersiz, RMS yerine mutlak ortalama, MF4 senkronizasyon, timestamp varsayımı, 33 dBA zorunlu üst sınır, dijital gain ile akustik clipping giderme, 30 ms koşulsuz hedef. Hepsi aşağıda düzeltilmiştir.
- Tur 2: üretici DS-INMP441-00 rev 1.1 (2014-05-21) sayfa 4/5/10/11/12 görsel tabloları; Espressif I2S ve SMP belgeleri; ESP-DSP benchmark; WLED stable iki dosya; Luma ilgili dokuz belge metninden hedefli eşleşmeler. Lifecycle sayfaları farklı durum veriyor (NRND vs obsolete), garanti tedarik sonucu çıkarılmadı.
- Tur 3: formül üzerinden 42 FFT kombinasyonu, zaman penceresi/hop/clock/CPU/RAM hesabı, 1000 LED fiziksel aktarım alt sınırı; kaynaklar arası çelişki ve karşıt görüş. Matematiksel model gerçek zamanlı test değildir. İlk turda host testi yapılmadı; ek turda 42 profil için NumPy matematiksel oracle yürütüldü (§16); aday firmware backend testi değildir. Tam bağımsız uzman incelemesi yapılmadı.
- Git başlangıç HEAD: 6034326058078a8e21c1fe1945c340f822b03c0e, main. Bu rapor dışındaki dosyalar değiştirilmemelidir.
 
## 1. INMP441: fiziksel gerçekler
[D1] tablo 1–3, şekil 7–11. MEMS + analog conditioning + sigma-delta ADC/dijital alçak geçiren filtre + I2S. Omni, tek kanal, alt port, 4.72×3.76×1 mm; -40…85°C. 24-bit signed two's complement, MSB-first, Philips I2S bir bit gecikmeli; 32 clock/slot, 64 clock/frame. L/R=0 sol, 1 sağ, boş slot ve LSB sonrası SD yüksek empedans. 24-bit taşıyıcı çözünürlüğü gerçek 24-bit akustik hassasiyet demek değildir.
| Özellik | Değer / koşul |
|---|---|
| VDD çalışma | 1.62–3.63 V; 3.3 V ortak mantık önerisi |
| Akım normal | 1.8V: 1.4 tipik /1.6 mA maks; 3.3V: 2.2/2.5 mA |
| Standby | maks 0.8 mA |
| Power-down | maks 2 µA @1.8V, 4.5 µA @3.3V |
| Duyarlılık | -26 dBFS tipik, -29…-23, 1 kHz /94 dB SPL |
| SNR / EIN | 61 dBA /33 dBA SPL tipik, A-weighted |
| Dinamik aralık / max giriş | 87 dB /120 dB SPL peak; ürün sayfası 120 dB SPL @10% THD |
| THD | 105 dB SPL'de maks %3 |
| Akustik -3 dB sınırları | 60 Hz, 15 kHz; bu aralık tam düz veya tüm Fs için garanti değil |
| Digital filtre | passband 0.423Fs; stopband 60 dB min, group delay maks 17.2/Fs; ripple ±0.04 dB |
| Noise floor | -87 dBFS A-weighted RMS, tipik; sessiz odada ölçülen toplam gürültü garanti üst sınırı değildir |
| SCK / WS | 0.5–3.2 MHz /7.8–50 kHz; yüksek/düşük süre ≥50 ns, WS hold ≥20 ns |
| Logic | VIH≥0.7VDD, VIL≤0.25VDD; 5V bağlanmaz |
 
[H] 94 dB SPL 1kHz nominal peak 10^(-26/20)≈0.05012 FS, yaklaşık 420426 signed24 count; RMS≈0.03544. Datasheet sinüs referanslı dBFS ile peak-FS RMS metrik farkı 3.0103 dB; UI ölçü birimini açık etiketle. SPL tahmini yalnız kalibre 1kHz referans ve tanımlı weighting ile; telefon ses seviyesi ölçer yerine pazarlanmaz. 120 dB SPL ve dijital full-scale aynı olay değildir.
[H] 24k: BCLK 1.536MHz, 4096 frame ilk startup sıfırı ≈170.67ms, standby dönüş 256 frame≈10.67ms, CHIPEN power-down dönüş 2048 frame≈85.33ms. Datasheet startup ile VDD restart ifadesi farklı; ilk açılışta en az 4096 frame at ve ölç; standby↔power-down doğrudan geçiş önerilmez. Güçsüz mikrofon girişine aktif clock verilmez.
[A] TDK İngilizce [D2] NRND, Almanca ürün sayfası obsolete; tarih/snapshot çelişkisi açık. INMP441 şartı korunur; lot/tedarikçi, doğrulanmış stock, PCN/PDN, yeni tasarım için second-source mekanik/elektrik profili ve örnek kabul testi gerekir. ICS-43434/SPH0645 karşılaştırma adayları, pin/clock/port ve lifecycle doğrulanmadan drop-in kabul edilmez. Sahte modül teşhisi: işaret/lot izlenebilirliği, 1 kHz 94dB referans, quiet chamber noise, akım, frame/padding, swept frequency; tek bir semptom sahtelik kanıtı değil.
 
## 2. ESP32 / ESP32-S3 I2S ve DMA
[D3,D4,D5] modern channel RX API: i2s_new_channel, i2s_channel_init_std_mode, enable, bounded i2s_channel_read, disable, delete; legacy i2s_driver_install/i2s_read ayrı sürücü ailesi (aynı portta karıştırma). Arduino wrapper seçilen core/IDF sürümüne bağlı; kaynak [D6]. Klasik ESP32 ve S3 iki I2S denetleyici; klasik ESP32 single-precision FPU içerir. Double software maliyeti nedeniyle float; S3 SIMD avantajı ölçüme bağlı. SDK 5.5.x başlangıç adayı, sürüm kilitlenmeli; upstream güncel IDF 6.x API farkları ayrıca denetlenmeli.
 
**Güvenli başlangıç:** ESP master RX, Philips format, stereo wire ve stereo DMA 32-bit slot, WS 32 BCLK/yarı frame, MCLK pin kullanılmaz, mic L/R=GND; iki 32-bit sözcükten yalnız sol sample seçilir. Slot mask mono optimizasyonu ancak logic analyzer + signed test ile; Fs ikiye katlanmaz. DMA düzeninde söz dizimi ile gerçek wire format farklı olabilir. Little-endian RAM kelimesi I2S MSB-first tel sıralamasını değiştirmez. Varsayılan left-justified varsayımı ölçülmeden üretimde kullanılmaz.
 
Pseudocode, doğrulanmış left-aligned word için:
    u = (word_unsigned >> 8) & 0xffffff
    s = u >= 0x800000 ? int64(u)-0x1000000 : int64(u)
    x = float(s)/8388608.0
Test vektörleri 0x00000000→0, 0x7fffff00→8388607, 0x80000000→-8388608, 0xffffff00→-1. Alt 8 bit mic high-Z olduğundan her zaman sıfır varsayılmaz. Sağ slot, byte order, bir-bit kayması ve sessiz slot regresyon testi. Clipping sayacı gain öncesi; 105 dB THD davranışı ayrıca test. Clock source/APLL seçimi frekans doğruluğu ve başka kaynakların sahipliğine bağlı; gerçek WS/BCLK osiloskopla ölç.
 
[H] DMA frame 2×32 bit=8 byte. 6 descriptor ×128 frame ×8=6144 B (+descriptor/alignment/driver overhead). Her descriptor 1024 B, 5.333ms @24k, toplam nominal 32ms; gerçek overflow marjı aktif/in-flight descriptor ve queue doluluğuna bağlı. Eski raporun 8×64=512 B hesabı frame ile byte'ı karıştırır: 8×64×8=4096B (stereo32), mono32 2048B. DMA callback ISR yalnız notification/counter; read timeout 20ms aday, short read biriktir/sequence gap işaretle; RX overflow olayını say, eski data ile FFT karıştırma. TX underrun ayrı LED sürücüsü metriği. DMA descriptor pointer ömrü sürücüye ait; callback pointer'ı kalıcı depolama yok. Statik ring SPSC veya tek görev; ring doluysa bounded drop + discontinuity, stale veri yığma yok.
 
Classic: I2S RX portunu LED parallel I2S'den ayır; RMT non-DMA interrupt refill Wi-Fi/flash yükünde sınanmalı; SPI dedicated DMA alternatif. S3: RMT DMA tek TX kapasitesi kabulü, LCD_CAM alternatif; GDMA ve internal memory rezervasyonu test. İki I2S portu var diye DMA, GPIO, APLL, IRQ sınırsız değil. PSRAM sıcak ses ve descriptor için varsayılan değil; SDK capability, cache-off, alignment ve largest block doğrula. Flash/OTA sırasındaki IRAM-safe tüm çağrı zinciri ve buffer yerleşimini doğrula; gerekiyorsa ses pipeline güvenli duraklatılır. Wi-Fi modem sleep kapatma test değişkeni, router WMM kapatma evrensel çözüm değil. GPIO matrix yön ve pin/strap/USB/flash/PSRAM çakışmasını board profile engeller.
 
## 3. Elektronik ve mekanik
[D1] fig 7: 0.1 µF VDD yakınında, SD 100k pulldown, L/R ve CHIPEN tanımlı. 3.3V regüle rail; GND ortak ve sürekli plane, yüksek LED akımı mic dönüş hattından akmamalı. Yüksek akım dağıtımı/fuse/level shifter ayrı 48–57 raporu. LED data level shifter tasarımını I2S clock hattına kopyalama; SCK/WS kısa, SD giriş; ground referansı, scope ringing/overshoot olursa kaynak uç 22–47Ω seri direnç deneme (hedef değil zorunlu). I2S kart içi/çok kısa kablo; uzun kabloda kesin metre garantisi yok; uzak mikrofon için differential taşıma veya ayrı cihaz feature sync. Pull-down modülde var mı ölç. Modül PCB üzerinde VDD kondansatör ve CHIPEN bağlantısı bilinmiyorsa şeması/süreklilik testi; çıplak MEMS üretici land pattern, akustik delik, reflow ve keepout esas. Toz/mesh/gasket portu tıkamamalı; bas sızıntısı ve rezonans sweep. RF anteninden/indüktörden/LED güç dönüşünden uzaklık; ferrit/LC ancak regülatör stabilitesi ve gürültü ölçümüyle. ESD harici erişim noktalarında düşük kapasitans koruma; port tıkanma, montaj gerilimi, titreşim testleri. 
 
Referans bağlantı (pinler aday, kart onayı değil):
| INMP441 | Klasik ESP32 örnek | S3 örnek |
|---|---|---|
| VDD/GND | 3V3/GND | 3V3/GND |
| SCK | GPIO26 çıkış | GPIO4 çıkış |
| WS | GPIO25 çıkış | GPIO5 çıkış |
| SD | GPIO32 giriş | GPIO6 giriş |
| L/R | GND | GND |
| CHIPEN (varsa) | VDD veya güvenli mute control | aynı |
Pinler gerçek modül, diğer çevre birimleri ve boot/strap/USB/PSRAM sahipliğine göre değişir. GPIO 25/26 klasik DAC alternatif fonksiyonları nedeniyle pin ownership gerekli. Mic supply switch kullanılırsa clock/SD backpower engellenir, GPIO high-Z/low, power sequencing test. 5V LED rail'e doğrudan mic bağlama.
 
## 4. Kaynak düzeyi WLED ve rakipler
[K1,K2] 2026-07-07 yayınlanan v16.0.1 stable (release API), main HEAD 2026-12-11 bd325a45846fd5be1c95b877b299377d6a08be0e; ilk yol 404 döndürdü; sonraki tree incelemesi yeni audioreactive_v1 dizinini buldu, aşağıdaki ek denetimle güncel kaynaklar okundu. Stable blob SHA: audio_reactive.cpp 196fba353ccb6f2eed43cd519767efbb37c2da90, audio_source.h 5afb83bd3ac7de569720525c6f5a38d7652a113c. 
- audio_reactive.cpp L234–245: Fs=22050, N=512, 256 lower bins; 23.22 ms pencere. L282–340: ArduinoFFT<float>, ESP-DSP float veya int16 compile branches, allocation/alignment/twiddle/window. L350–379 scheduling/read/mic filter. L399–433 DC removal, Blackman-Harris/Flat-top compile seçenekleri, FFT, magnitude, major peak, ESP32/S3 optimize. Bu kaynak tek bir FFT kütüphanesi kullanıldığı iddiasını çürütür. L1207–1325 send/receive/version checks; L1514–1516 multicast; L1721 task creation. 16 bant GEQ, AGC, squelch, volume feature; tam AGC katsayıları, band map ve task stack/priority audit açık.
- audio_source.h L180–188: 8 DMA block, _blockSize; L273–298 legacy install/set pin/clock; L325 blocking i2s_read portMAX_DELAY; L785–786 özel SPH0654 timing workaround (INMP441 genellemesi yapılmaz). Luma bounded timeout, owned pin/driver release, explicit error/diagnostics önerir.
- Stable V2 sync L800–812 packed 44B: header6, reserved2, raw float offset8, smoothed float12, peak byte16, reserved17, FFT16 bytes18–33, reserved34–35, magnitude float36, major peak float40. V1 L814–825 88 B ABI padding. V2'de timestamp/sequence/auth yok; MF4 ve zaman etiketli native paket iddiası geri çekildi. WLED dokümanı multicast 239.0.0.1:11988. WLED uyumu ayrı opt-in adapter, finite/range/length/version kontrolleri, golden wire fixtures; native Luma güvenli protokol yerine geçmez.
- WLED-MM release notu [R1] audio sync latency; MoonModules AudioReactive usermod issue #7 [R2] major peak, FFT kalite testi ve gate konusunda pratik ipuçları, ölçüm verisi değildir. Atuline/WLED SR kökeni [R3], athom fork Luma 07 raporunda. LedFx [R4] PC audio/Mel yaklaşımı, FastLED [R5] callback/LED sürücü, Pixelblaze [R6] pattern API; tam commit-pinned algoritma karşılaştırması açık. MoonLight [R7] release notları Hann/DC/16 band, ayrı proje. Govee, Nanoleaf, Twinkly, SignalRGB, xLights ticari/desktop işlevlerine dair algoritma iç yapısı doğrulanmadı; yalnız tasarım fikirleri, ürün üstünlüğü iddiası yok.
- Örnek issue: WLED #5596 (DDP fanout/HTTP starvation), #5842 (AirPlay talebi), audio_source main web indexinde #5391 APLL/ethernet conflict notu; çözümün tüm sürümler için geçerli olduğu söylenemez. Luma 28–37 #5904 / #6001 kayıtları bağımsız tekrar doğrulanmalı.
 
## 5. DSP: matematik, maliyet, ters görüşler
x normalized signed24, block B=128; fs=24k, float32, no heap per frame. Aşağıdaki işlem/memory değerleri teorik, target runtime değil. Eşik/gain özellik alanında, ham FFT öncesi sert sample gate/compressor uygulama (harmonik distorsiyon, yanlış onset). DSP de-mean yerine düşük fc streaming DC filter, ham clip ayrı; gain yalnız görsel feature. 
| Yöntem | Matematik / pseudocode | Maliyet ve gecikme | Karar / risk |
|---|---|---|---|
| DC removal | y=x-prevx+r*prevy; r=exp(-2πfc/Fs) | O(1), 2 state=8B, örnek başına 1 mul/2 add; fc=15Hz r≈0.99608 | MVP; bass korunur, reset transient |
| HP/LP/BP IIR | y=b0*x+b1*x1+b2*x2-a1*y1-a2*y2 | 5mul+4add, 4 state+5coeff=36B, group delay frequency-specific | bass envelope için 45–160 Hz aday; katsayı stability/response ölç |
| FIR | y=sum b[k]x[n-k], k=0..M-1 | O(M), ~8M B, linear-phase delay (M-1)/2Fs, M=63→1.29ms | yalnız decimation veya ihtiyaç; pahalı |
| Noise floor | quiet block dBFS alt percentile/slow EWMA; freeze during events | O(1) EWMA veya O(K) histogram; 64 bins=256B | ortam uyumu; müzikte floor creep engelle |
| Hysteretic gate | open if L>floor+10dB; close if L<floor+6dB 300ms | O(1), 3 state, hold intentional | false trigger/silence tradeoff; manuel override |
| Adaptive suppression | band power max(0,P-noiseP) | O(bands), 16×4B estimate | opt-in; spectral subtraction gerçek müziği silebilir |
| RMS | sqrt(sum(x²)/B) | O(B), one sum, 1 sqrt/block | tüm örnekleri kullan; EMA(abs) RMS değildir |
| Peak | max(abs(x)) | O(B), 4B state | hızlı transient, click hassas |
| Envelope | y=a*y+(1-a)*v, a=exp(-dt/tau), attack/release ayrı | O(1), 4B + coeff; tau=15/180ms aday | zaman tabanlı, frame rate bağımsız |
| AGC | target dB - level dB; clamp gain -12…+24dB, slow boost/fast reduce | O(1)/block; freeze silent, bounded slew | görsel normalize; noise pumping önle |
| Compressor | above threshold T, Lout=T+(L-T)/ratio | O(1)/feature, ratio 3:1 aday | dinamik renk tepkisi; ham ses kırpma yok |
| Limiter | clamp(output,0,1), soft knee optional | O(1) | LED parlaklığı ayrıca güç güvenliği; mic clipping geri dönmez |
| Normalization | gain applied to features, bounded reference scale | O(bands) | max per frame ile ritim kaybolur; fixed/slow reference |
| Smoothing | EMA veya median3 onset path hariç | O(1) per band, 3 values median | excessive smoothing gecikme yaratır |
| Clipping | abs signed sample≥0.99FS say, consecutive near-rail ayrıca | O(B), counter | akustik overload gain ile giderilmez; kullanıcıya uzaklaştır uyarısı |
| Silence | gate state + 1s quiet timer, wake 2 frames | O(1) | ambient crossfade, microphone fault ile karıştırma |
 
Pipeline pseudocode:
    read bounded block; verify sequence / sample count / valid
    if discontinuity: reset history, invalidate onset, publish degraded
    normalize; raw_peak_and_clip; dc_block; compute RMS and bass energy
    update quiet_floor only on confidently quiet blocks
    gate = hysteresis(level, floor); update gain only if valid and gate open
    append cleaned samples; every H new samples:
        window; FFT; power; band integration; flux from pre-AGC log power
        if valid and gate: onset candidate; else reset onset history
        publish timestamped feature snapshot, quality/confidence
    renderer maps features through bounded gain/attack/release and power limiter
No adaptive feedback from rendered brightness to mic gain except interference diagnostics; LED PSU acoustic coil noise can form positive feedback. Floor learning with LEDs on and off; calibrate without music, abort if nonstationary.
 
## 6. FFT, tüm kombinasyonlar ve kütüphane
[H] Fs=8000,16000,22050,24000,32000,44100,48000 tümü INMP441 clock aralığında (64Fs 0.512–3.072 MHz); N mikrofondan bağımsız yazılım parametresi. 8k çok alt sınıra yakın, clock toleransı ölç. Nyquist=Fs/2, passband=0.423Fs; akustik 60–15k ayrı limit. N güç 2; 2048/4096 hardware değil memory/CPU/latency admission koşullu. Aşağıda 50% overlap H=N/2, 0% hop=N, 75%=N/4. 0% FFT/s ve FFT CPU yarıya, 75% iki katına. Pencere süresi latency garantisi değil; hop, age, pipeline ayrıca. 
| Fs Hz | N | BCLK MHz | Δf Hz | Pencere ms | %50 hop ms | FFT/s | RAM KiB* | FFT çekirdek % klasik/S3** |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 8000 | 128 | 0.5120 | 62.500 | 16.000 | 8.000 | 125.00 | 3.01 | 0.54 / 0.47 |
| 8000 | 256 | 0.5120 | 31.250 | 32.000 | 16.000 | 62.50 | 6.01 | 0.60 / 0.52 |
| 8000 | 512 | 0.5120 | 15.625 | 64.000 | 32.000 | 31.25 | 12.01 | 0.67 / 0.58 |
| 8000 | 1024 | 0.5120 | 7.813 | 128.000 | 64.000 | 15.63 | 24.01 | 0.74 / 0.64 |
| 8000 | 2048 | 0.5120 | 3.906 | 256.000 | 128.000 | 7.81 | 48.01 | 0.81 / 0.70 (tahmin) |
| 8000 | 4096 | 0.5120 | 1.953 | 512.000 | 256.000 | 3.91 | 96.01 | 0.88 / 0.76 (tahmin) |
| 16000 | 128 | 1.0240 | 125.000 | 8.000 | 4.000 | 250.00 | 3.01 | 1.08 / 0.94 |
| 16000 | 256 | 1.0240 | 62.500 | 16.000 | 8.000 | 125.00 | 6.01 | 1.21 / 1.05 |
| 16000 | 512 | 1.0240 | 31.250 | 32.000 | 16.000 | 62.50 | 12.01 | 1.34 / 1.16 |
| 16000 | 1024 | 1.0240 | 15.625 | 64.000 | 32.000 | 31.25 | 24.01 | 1.47 / 1.27 |
| 16000 | 2048 | 1.0240 | 7.813 | 128.000 | 64.000 | 15.63 | 48.01 | 1.62 / 1.40 (tahmin) |
| 16000 | 4096 | 1.0240 | 3.906 | 256.000 | 128.000 | 7.81 | 96.01 | 1.77 / 1.53 (tahmin) |
| 22050 | 128 | 1.4112 | 172.266 | 5.805 | 2.902 | 344.53 | 3.01 | 1.48 / 1.29 |
| 22050 | 256 | 1.4112 | 86.133 | 11.610 | 5.805 | 172.27 | 6.01 | 1.67 / 1.45 |
| 22050 | 512 | 1.4112 | 43.066 | 23.220 | 11.610 | 86.13 | 12.01 | 1.85 / 1.60 |
| 22050 | 1024 | 1.4112 | 21.533 | 46.440 | 23.220 | 43.07 | 24.01 | 2.03 / 1.76 |
| 22050 | 2048 | 1.4112 | 10.767 | 92.880 | 46.440 | 21.53 | 48.01 | 2.23 / 1.93 (tahmin) |
| 22050 | 4096 | 1.4112 | 5.383 | 185.760 | 92.880 | 10.77 | 96.01 | 2.44 / 2.11 (tahmin) |
| 24000 | 128 | 1.5360 | 187.500 | 5.333 | 2.667 | 375.00 | 3.01 | 1.62 / 1.41 |
| 24000 | 256 | 1.5360 | 93.750 | 10.667 | 5.333 | 187.50 | 6.01 | 1.81 / 1.57 |
| 24000 | 512 | 1.5360 | 46.875 | 21.333 | 10.667 | 93.75 | 12.01 | 2.01 / 1.74 |
| 24000 | 1024 | 1.5360 | 23.438 | 42.667 | 21.333 | 46.88 | 24.01 | 2.21 / 1.91 |
| 24000 | 2048 | 1.5360 | 11.719 | 85.333 | 42.667 | 23.44 | 48.01 | 2.43 / 2.10 (tahmin) |
| 24000 | 4096 | 1.5360 | 5.859 | 170.667 | 85.333 | 11.72 | 96.01 | 2.65 / 2.29 (tahmin) |
| 32000 | 128 | 2.0480 | 250.000 | 4.000 | 2.000 | 500.00 | 3.01 | 2.15 / 1.87 |
| 32000 | 256 | 2.0480 | 125.000 | 8.000 | 4.000 | 250.00 | 6.01 | 2.42 / 2.10 |
| 32000 | 512 | 2.0480 | 62.500 | 16.000 | 8.000 | 125.00 | 12.01 | 2.68 / 2.32 |
| 32000 | 1024 | 2.0480 | 31.250 | 32.000 | 16.000 | 62.50 | 24.01 | 2.95 / 2.55 |
| 32000 | 2048 | 2.0480 | 15.625 | 64.000 | 32.000 | 31.25 | 48.01 | 3.24 / 2.80 (tahmin) |
| 32000 | 4096 | 2.0480 | 7.813 | 128.000 | 64.000 | 15.63 | 96.01 | 3.54 / 3.06 (tahmin) |
| 44100 | 128 | 2.8224 | 344.531 | 2.902 | 1.451 | 689.06 | 3.01 | 2.97 / 2.58 |
| 44100 | 256 | 2.8224 | 172.266 | 5.805 | 2.902 | 344.53 | 6.01 | 3.33 / 2.89 |
| 44100 | 512 | 2.8224 | 86.133 | 11.610 | 5.805 | 172.27 | 12.01 | 3.70 / 3.20 |
| 44100 | 1024 | 2.8224 | 43.066 | 23.220 | 11.610 | 86.13 | 24.01 | 4.06 / 3.51 |
| 44100 | 2048 | 2.8224 | 21.533 | 46.440 | 23.220 | 43.07 | 48.01 | 4.47 / 3.86 (tahmin) |
| 44100 | 4096 | 2.8224 | 10.767 | 92.880 | 46.440 | 21.53 | 96.01 | 4.88 / 4.21 (tahmin) |
| 48000 | 128 | 3.0720 | 375.000 | 2.667 | 1.333 | 750.00 | 3.01 | 3.23 / 2.81 |
| 48000 | 256 | 3.0720 | 187.500 | 5.333 | 2.667 | 375.00 | 6.01 | 3.63 / 3.15 |
| 48000 | 512 | 3.0720 | 93.750 | 10.667 | 5.333 | 187.50 | 12.01 | 4.02 / 3.48 |
| 48000 | 1024 | 3.0720 | 46.875 | 21.333 | 10.667 | 93.75 | 24.01 | 4.42 / 3.82 |
| 48000 | 2048 | 3.0720 | 23.438 | 42.667 | 21.333 | 46.88 | 48.01 | 4.86 / 4.20 (tahmin) |
| 48000 | 4096 | 3.0720 | 11.719 | 85.333 | 42.667 | 23.44 | 96.01 | 5.31 / 4.59 (tahmin) |

* RAM modeli: mono float ring 4N, complex float FFT 8N, window 4N, twiddle rezervi 4N, power/prev arrays toplam 4N+8 =24N+8 B; DMA, stack, descriptor, FFT backend ekstra ayrı. 2048/4096 değerleri varsayılan backend table limitiyle doğrulanmalı. 
** ESP-DSP resmi benchmark [D7], radix2 float complex, O2 cycle klasik/S3 N128=10342/8999, N256=23210/20139, N512=51503/44594, N1024=113205/97847. 240MHz tek çekirdek varsayımı; dönüşüm çekirdeği yalnız, window/reorder/power/band/RTOS dahil değil. N2048/4096 NlogN extrapolation, ölçüm değil. 24k/512 core FFT yaklaşık 2.01% /1.74%, compute 0.215/0.186ms. Tüm DSP ölçülene dek P0 p99 işlem≤2ms ve core≤%15 hedef.
 
| Teknik | Maliyet | karar |
|---|---|---|
| DFT | O(N²) tüm bins | host oracle, MCU reddet |
| FFT/STFT | O(NlogN), hop per frame | MVP, shared features; real FFT optimizasyonu sonra |
| Goertzel | O(KN), K×2 state | az hedef frekans için deneysel; gerçek kick tek frekans değil |
| IIR filter bank | O(K) per sample, 5K mul | hızlı bass path / düşük maliyetli fallback, bant response/group delay ölç |
| Mel filter bank | FFT sonrası sparse triangle weighted sums O(N+K) | seçenek; tam MFCC sınıflandırma yok |
| CQT | değişken pencere/Q, düşük frekansta uzun | ertele, bass path yeterliyse reddet |
| Wavelet | DWT O(N), CWT çok ölçekli maliyet | transient faydası A/B kanıtlanırsa |
 
Hann periodic w[n]=0.5-0.5cos(2πn/N), coherent gain 0.5, ENBW≈1.5 bins; Hamming CG≈0.54, ENBW≈1.36; Blackman CG≈0.42 ENBW≈1.73; Blackman-Harris daha düşük sidelobe fakat geniş mainlobe, Flat-top amplitude ölçümü iyi fakat ayırım zayıf. Rectangular leakage. Hann başlangıç. Amplitude bin-centered A=2|X|/sum(w), DC/Nyquist double edilmez; one-sided energy PSD scale=2|X|²/(Fs sum(w²)) interior. Integrate PSD*Δf, bin overlap ağırlığı approximation. White noise ile band width normalization (total power vs mean PSD seçimi görsel hedefe bağlı). Zero padding frekans çözünürlüğü artırmaz. N512, fs24k Δf46.875Hz; 60Hz yakın komşuları ayırmaz; Hann mainlobe daha geniş. 45–160Hz IIR path ile transient; alt bass kesin 20–40Hz iddiası yok. 
Kütüphane: [D7,D8] ESP-DSP Apache-2.0, optimized float ESP32/S3; [R8] ArduinoFFT GPL-3.0-or-later kaynak header, lisans kararı gerekli; [R9] KissFFT BSD-3-Clause port/benchmark aday, lisans source pin tekrar doğrulanmalı; [R10] CMSIS-DSP Apache-2.0 aday, ARM optimize yol Xtensa'da native değil, portable scalar olasılığı ayrı port testi, mutlak kullanılamaz iddiası yanlış. 
Profiller: low 16k/256/H128 (16ms, 62.5Hz, 8ms hop); default 24k/512/H256 (21.33ms, 46.875Hz,10.67ms hop); detail 24k/1024/H512 (42.67ms,23.44Hz,21.33ms hop); 48k ancak tiz ihtiyacı, clock/CPU/response test. 16k passband 6768Hz; 24k 10152Hz; 48k 20304Hz dijital fakat mic akustik 15k -3dB. Default 10k üstünde false precision yok. Seçim kullanıcı testine bağlı.
 
## 7. Müzik analizi
16 başlangıç log-benzeri band edges Hz = [60,100,160,250,400,630,1000,1400,2000,2800,4000,5000,6300,7600,8800,9600,10000]. Dar ilk bantlar FFT512 ile bağımsız değil; ilk iki band birleştir veya bass IIR ile 3 geniş band; UI resolution flag. Bass60–250, mid250–2000, treble2k–10k; overlap weights ve normalize. Oktav veya 1/3 octave exact merkezler 2^(k/3) * reference; düşük bins çözünürlük yetmez. 
- Subbass: mic -3dB 60Hz, odanın/port etkisi; <60Hz weak feature only, doğrulama olmadan boost yok. Kick/snare/hihat: low/mid/high transient proxy, gerçek enstrüman sınıflandırması değil. Bass energy envelope ile fast onset, positive spectral flux = sum max(0, log(ε+P[k])-prevlogP[k]); normalize band weights, threshold local median+K*MAD (örnek 1s history); refractory 100ms aday. Düşen enerji onset değildir; squared signed fark kullanma. Log/epsilon valid silence; discontinuity reset.
- Centroid=sum(f*mag)/sum(mag), rolloff min f cumulative P≥0.85 totalP; silence invalid, O(N). Spectral energy=sum(P*Δf), transient onset event id/time/strength; ayrı peak hold.
- BPM: 8–12 s onset envelope ring @≈94Hz, lag range 60–180 BPM, normalized autocorrelation veya IOI histogram; confidence from peak ratio/consistency, octave half/double ambiguity, no beat lock until confident. TempoTracker updates 1Hz, beat phase PLL simple bounded correction, loss hold 2 periods sonra fade. Onset≠beat, speech applause may trigger. No guaranteed genre, chords, exact section or instrument separation from mono. HPSS median time/freq mask, lookahead/CPU/memory risk; section change slow feature novelty, no semantic verse/chorus; speech/music/noise classification heuristic confidence, ML only explicit dataset/privacy/benchmark. Silence/music start via gate+onset state, no cloud. 
- Fast transient path (5.33ms block) independent of FFT update; BPM prediction only confident; no user-visible fake stereo. Mono stereo-like mirroring labeled spatial animation. Source separation/DOA unavailable with single mic.
 
## 8. Efekt inovasyonu: ortak DSP, ayrı render
P=pixel sayısı, K=particle cap, all render work per frame; measured limits not yet known. Feature inputs shared once. Current limiting, gamma/color handling render owns. Acceptance is proposed target, not test result.
| Efekt | Girdi / algoritma | Parametre / maliyet | Fayda ve kabul hedefi |
|---|---|---|---|
| Spectrum | 16 band→spatial groups/height | palette, hold; O(P) | tone sweep doğru dominant bölge ≥95% resolved bins |
| VU | RMS→bar, peak marker | scale, release; O(P) | step monotonic, silence stable |
| Bass pulse | fast bass onset→decay envelope | threshold, intensity; O(P) | p95 onset-to-light ≤50ms 300px profile |
| Beat orbit | confident beat phase→position | speed, confidence; O(P) | no confident beat→ambient, no jitter jump |
| Mirrored wave | mono envelope→center-out wave | symmetry, speed; O(P) | görsel simetri, stereo etiketi yok |
| Energy wave | band energy→travelling wave | decay, wavelength; O(P) | no stale input movement escalation |
| Particles | onset event id→bounded spawn | K≤64 start, decay; O(P+K) with binning | cap reached drop, no heap growth |
| Plasma | time/centroid→noise/color modulation | speed/complexity; O(P) | render budget p99; degrade complexity |
| Color mapping | log bands→hue/brightness | palette weights; O(P) | bounded hue change, no flicker |
| Adaptive palette | slow energy ratio→blend | 0.5–2s smoothing; O(P) | stable under stationary tone |
| Percussion accents | low/mid/high onset proxies→layers | attack/release; O(P×layers) | trigger labels heuristic, cap layers |
| Ambient | quiet confidence→slow motion | 1–3s fade; O(P) | quiet false onset ≤1/min target |
| Scene director | slow energy/tempo confidence→preset | hysteresis, min dwell 10s; O(1)+transition | no rapid scene switching |
| Parameter mapping | feature→clamp/curve→typed property | bounds, tau; O(M) | invalid mapping reject, no unsafe brightness override |
| Layered | base+bounded additive/alpha transient | max2 MVP; O(P×2) | memory admission, power limiter after blend |
 
MVP VU/spectrum/bass/wave/ambient/mapping. Full-strip high contrast strobe off by default; user brightness/power cap non-overridable, reduced-motion profile and immediate mute/off. WCAG screen guidance not physical safety certification. Rapid flashes can present risk; conservative hard caps and actual safety assessment. Counterargument: more effects consume memory/UI complexity; shared features and preset library, A/B test against WLED with same hardware, no unsupported superiority claim.
 
## 9. System architecture, task and budgets
Components: AudioCapture owns I2S & stop state; AudioBuffer fixed pool+sample sequence; AudioPreprocessor owns filter history; AudioAnalyzer level/gate; FrequencyAnalyzer FFT/bands; BeatDetector fast onset; TempoTracker lower rate confidence; AudioFeatureStore immutable feature snapshot; AudioReactiveEffectEngine renderer consumer; AudioCalibration quiet-profile manager; AudioDiagnostics counters/state. No PCM to renderer/network/UI.
P0 single audio worker blocks on I2S with deadline; per 128 sample process fast path; every second block FFT; bounded copy snapshot queue length1 per consumer; avoids lock-free complexity. P1 split capture and DSP, SPSC preallocated ring 1024 mono samples, high-water/drop metrics; capture never waits for render. P2 S3 with measured multi-output, dedicated render/output. Candidate priorities (IDF application range, not system task priorities): capture 18, DSP 12, render 10, network/control 5–8, UI diagnostics 3; core affinity initial capture+DSP core1, render core1 or core0 depending network/IRQ measurement, Wi-Fi core0 default config; task starvation and TWDT tests; no claim core0 is reserved universally. One core configuration lower profile and benchmark.
 
Queue by value snapshot 128B max candidate; one per consumer overwrite latest; beat sequence monotonic avoids missing edge but intermediate events require bounded event queue or accumulated counter. Atomic index double buffer alone unsafe: reader can access while writer cycles twice; use copy under short lock, queue by value or owned triple buffer state FREE/WRITING/READY/READING with release/acquire and no overwrite active readers. C++ atomic large struct may not lock-free; use tested synchronization. Mutex short critical section outside FFT; no blocking ISR; no dynamic memory hot path. Publish seq, sample index/time, valid/stale/clip/drop, level, 16 band, flux, onset id, confidence, BPM/phase. Use monotonic sample-index-derived time plus measured clock offset, not wall-clock or UI clock. 
[H/T] P0 24k N512:
| Budget | B |
|---|---:|
| DMA 6×128×8 | 6144 |
| read staging | 1024 |
| mono ring+FFT+window+twiddle+power model 24N+8 | 12296 |
| feature store / queues / diagnostics reserve | 2048 |
| tempo history and scratch | 4096 |
| stack P0 worker | 6144 |
| descriptors/driver overhead reserve | 4096 |
| total P0 tentative | 35848 (~35.0 KiB) |
P1 extra ring1024×4=4096B if separate from FFT history, capture stack 4096B; queues/TCB extra. P0 audio incremental, add to firmware baseline after deduplication; do not count DMA reserve twice. Internal free ≥40KiB peak security report stricter than 32KiB other reports, provisional until harmonized; largest contiguous DMA requirement measured, reserve next allocation plus margin. PSRAM optional cold palette/history only where measured; no dependence for basic audio. Heap fragmentation + flash/OTA/TLS concurrent peak admission. 
Latency budget [H/T]: microphone filter max0.717ms; fast block wait ≤5.33ms ideal no backlog; DSP p99 target2ms; scheduler render wait ≤16.67ms at 60fps or 33.33ms at 30fps; WS2812B serial RGB 800kbits/s, 30µs/pixel, reset example0.3ms depends revision; 300 pixels9.3ms, 1000 30.3ms. Example fast path no extra queue ≈34ms for 300 @60fps, 71.7ms for1000 @30fps; actual p99/worst-case can exceed due scheduling, onset smoothing/group delay and render work. FFT end timestamp hop10.67ms + window energy time distribution (~10.67ms center age); do not simply add full window for every onset. Cold start adds170.7ms. 1000 single lane theoretical max33fps, impossible universal <30ms. End-to-end photodiode measured targets P0 300px p95≤50ms p99≤80ms; 1000px p95≤100ms, p99≤150ms (validate, no guarantee); no DMA drop in defined stress. Compare balanced multi-lane hardware if user demands faster. No formal WCET without measurement/analysis. 
 
## 10. Calibration and fault recovery
Wizard: pin profile validated→startup discard→2–5s quiet recording only RAM→estimate P20/P50/P90 noise and variability→if nonstationary ask retry/manual→music check level/clip and bounded target gain→save validated config version/CRC in NVS, debounce write on explicit apply, never raw PCM. Privacy consent before capture. Quiet/normal/party profiles; adaptive sensitivity freeze during silence/loud music, bounded slow update, reset on profile/mic change; frequency EQ only measured response, no huge bass boost. Absolute SPL calibration optional calibrated acoustic source, not automatic ambient correction. Faults: timeout/zero/constant/stuck bit/saturation/implausible energy/WS mismatch distinct; digital silence after boot expected, high-Z may read zero even disconnected, quiet mic not definitively absent. Use status UNKNOWN/STARTING/ACTIVE/QUIET/DEGRADED/FAULT/MUTED, retry exponential bounded, release driver/GPIO after stop, static ambient fallback; never reboot storm. Manual override, revert defaults, diagnostic history without PCM.
 
## 11. UI/UX
Basic: enable with explicit consent, source status, sensitivity, calibration button, quiet/normal/party, brightness limit and mute. Advanced: gain/noise gate, attack/release, beat sensitivity, band editor constrained by profile, mapping preview. Expert: sample/FFT/hop profile, clock measurement, per-band diagnostics, clip/drop counters, latency/CPU p99, internal/DMA heap, staleness, protocol/version. Don't expose arbitrary unstable biquad coefficients; bounded validated param. Wizard pin conflict before commit, preview no flash writes. Screen meter dBFS definition, chart not SPL unless calibrated. Browser gets decimated features only at 10Hz, 128B binary payload≈10.24kbps/client plus overhead; 250B JSON≈20kbps/client, 4 clients≈80kbps payload. Latest-only backpressure, auth, no PCM; background tab pause, mobile low motion, text labels; accessibility AA UI as separate test. UI slow client cannot block DSP; test API p95.
 
## 12. Multi-device sync
Native opt-in authenticated LAN feature protocol, manual master default; packet schema version, length, device/session epoch, seq, sample timestamp monotonic, 16 quantized bands, RMS, peak event id, BPM/confidence, validity flags, HMAC or AEAD tag, explicit byte order. Proposed fixed 96B total incl tag; 50Hz =>38.4kbps payload; IPv4 UDP+IP 28B =>49.6kbps without Wi-Fi overhead. PCM mono int24 @24k 576kbps packed or int32 768kbps; stereo32 transport 1.536Mbps. No raw network or storage, features still leak activity/rhythm. Session keys and access policy align security; verify length, version, finite bounds, HMAC before state, anti-replay window, rate limit and bounded buffer; forged/flood tests; UDP TLS does not exist by itself (DTLS/AEAD alternatives). 
Clock offset via paired timestamps/RTT filtering; estimate drift, jitter target 20–40ms optional presentation buffer, larger synchronization latency vs local immediacy. Sequence gaps count, latest data only, stale>250ms degrade, >1s ambient; no repeats of old onset. Packet reorder/drop 1/5/10%, burst tests; manual master recovery first, automatic leader election opt-in with unique epoch, deterministic tie-break and split-brain handling, not MVP. WLED V1/V2 compatibility disabled by default, untrusted LAN, isolated adapter no auth assumption; exact header magic, endian/float fixture and decode tests pending. No timestamp in V2; local arrival time cannot give tight clock sync.
 
## 13. Privacy/security and reliability
No mandatory cloud, no PCM storage/logging/upload even on debug production; bounded RAM retention and zeroize on stop as feasible (compiler-safe, stop DMA first); only explicit consent starts mic, visible state from actual driver, authenticated control. Hardware CHIPEN mute reduces sensor operation, actual power switch with sequencing provides stronger boundary; physical indicator tied to mic power where possible, user-visible distinction standby vs hardware off. Software mute stops capture, clears buffers/features and network publish, releases pins; verify no stale packet after ack. Hardware switch cannot be bypassed by remote firmware; handle GPIO backfeed, module not exposing CHIPEN. No silent audio reactivation after reboot except explicit persistent user setting; safe OFF under invalid config. Threats: unauthorized feature stream, inference, firmware OTA, parser overflow, NaN, replay, DoS, flash logging, telemetry; secure boot/signed OTA considered in security report, no raw PCM debug path, local ACL, key handling. Do not use effect output to encode private audio intentionally. 
 
## 14. Test matrix and reproducibility
All below pending unless explicitly H calculation or §16 host oracle reference-only result. Host oracle script design (not production): Python numpy/scipy float64 FFT and freqz, deterministic seed, generate sine at bin centers/offsets, multitone, noise, silence, impulse, step, metronome, gap, signed packing. Compare candidate float32 output with reference; isolate feature normalization and thresholds. Raw fixtures synthetic only, public/licensed tracks if real music evaluation. Record SDK/toolchain flags, board, sample rate actual, exact firmware SHA, LED lane count, power, router load, case/port geometry, time, temperature.
| ID | Test | Proposed acceptance / evidence |
|---|---|---|
| V01 | logic analyzer clock/data L/R both | 64 clocks/frame, correct one-bit delay, known signed values exactly |
| V02 | power/standby/mute | startup zero discard, no backpower, current within design; measure CHIPEN / VDD |
| V03 | FFT oracle | bin centered peak correct; calibrated amplitude error≤0.5dB, normalized float relative error≤1e-4 for nonzero reference, off-bin peak within 1 bin |
| V04 | noise/PSD/white/pink | integrated power Parseval/reference ≤0.5dB; no 33dBA guarantee without lab |
| V05 | sweep 60–15k/94dB1k | compare datasheet typical, calibrated reference; tolerance -29…-23dBFS at conditions |
| V06 | clipped/step/DC/quiet | count known clipped samples, DC settles; gate false event ≤1/min quiet environment defined |
| V07 | bass/mid/treble | ≥95% correct dominant resolved band on defined tone grid away boundaries, no subbass false precision |
| V08 | onset/tempo | synthetic 60–180BPM after 8–12s, ±2BPM or confidence invalid, onset F1≥0.9 with ±50ms tolerance; real tracks separate F1/confusion |
| V09 | faults | timeout/stuck/disconnect/gap classified or unknown within 1s, no watchdog reset, recover bounded |
| V10 | LED EMI | full white/RGB PWM patterns, Wi-Fi load; rail/scope/audio floor delta target ≤3dB in controlled fixture, no extra false onset |
| V11 | performance | 300/1000/2048 LED, profiles, 2/4 UI clients, UDP/HTTP/TLS/OTA; 24h no RX loss within advertised supported profile, no heap decline, p99 DSP≤2ms default |
| V12 | latency | speaker electrical trigger+mic sample timestamp+photodiode logic analyzer; ≥1000 events/profile, p50/p95/p99/max; targets §9 |
| V13 | FPS | 300px≥55fps target,1000px≥29fps single lane under declared workload; no incorrect color/latch; wire rate limit |
| V14 | sync | replay/malformed/auth/loss/jitter/drift, p95 device skew ≤20ms in controlled LAN; network latency trade-off |
| V15 | privacy | network capture/file scan after enable/disable/OTA; no PCM; mute clears snapshot and stops capture; hardware power verification |
| V16 | calibration | quiet/noisy/music startup, source distance/clip, manual override; no gain pumping; save/reboot/revert |
| V17 | accessibility/visual | high contrast flashing disabled, reduced motion, keyboard/mobile; blind A/B WLED comparable hardware, subjective and latency scores |
| V18 | lifecycle | three lots / representative sample incoming inspection, genuine supply evidence, replacement qualification |
 
Benchmarks: driver read jitter and watermark, CPU per-task cycles/runtime stats, stack high-water (IDF bytes), min heap largest DMA, sample gaps, render/TX frame timestamps, flash stalls; report p99 and max not avg alone. Host numerical tests cannot prove hardware latency/EMI. No actual physical testing or firmware flashing performed.
 
## 15. Luma cross-check, final decisions and open register
Targeted excerpts from repository (not whole-document line-by-line independent reread):
| File | Finding / integration |
|---|---|
| INDEX.md | archive not raw transcripts; no hardware/compile evidence |
| 05-wled-hardware.md L65,70 | 30µs/pixel, I2S0 conflict; example strap pin avoid; our alternative board profile |
| 07-wled-related-projects.md L6,35 | fork provenance; license/lifecycle claims need independent verification |
| 08-17-firmware-architecture-performance.md L7,100–107,179,211–224 | single RMT P0, DMA limits, buffer fences, internal memory reserve; add 35KiB audio without double count |
| 18-27-effects-color-rendering.md L246,342,376,404–420,496 | same 24k/512/256 option, snapshot, quality governor, photosensitivity; resolve actual audio memory vs 11KiB estimate (FFT only vs total), priority test |
| 28-37-ui-ux-web-application.md L129,271,314,437 | bounded UI/TLS, audio issue claims to verify; pin release/mute, 10Hz features, accessibility |
| 38-47-network-automation-integrations.md L107 | IP vs payload overhead, queue and heap budget; native audio protocol separate |
| 48-57-hardware-electronics.md L220,226,234,327 | S3 RMT DMA single TX, mic lifecycle, resource allocation; hardware validation |
| 58-67-security-reliability-quality.md L95,412,508,611 | reserve 40KiB vs other 32KiB; provisional stricter; arduinoFFT dependency not exclusive; secure admission |
 
01–04 ve 06 ek turda hedefli olarak okundu (§16), bütün belgelerin satır satır bağımsız doğrulaması yapılmadı. 68–77 and any other concurrent research missing from initial directory snapshot; do not claim completion or contents. İlk main 404 sorunu yeni dizin bulunarak çözüldü; ayrıntılar §16. 
| Decision | Acceptance / contrary argument |
|---|---|
| INMP441 required | keep, supply lifecycle risk; abstraction allows tested future alternative only |
| 24k/512/H256 Hann, 16k fallback | good responsiveness, lower bass resolution; fast band IIR separate; 1024 optional |
| ESP-IDF modern RX | legacy easier with WLED code but portability/ownership; verify pin/clock |
| ESP-DSP float | optimized classical/S3, permissive; fixed point only if benchmark benefit |
| Feature-only AGC/gate | avoids false spectral changes; user calibration manual |
| Immutable queue latest | copy small cost better than unsafe lock-free; split capture only measured |
| Basic effects and typed mapping | avoid unbounded usermod code, power/flash constraints |
| Native secure sync optional | WLED adapter separate, no automatic election MVP |
| No raw audio/log/cloud | security requirement; lab synthetic test only |
| Reject initial heavy CQT/HPSS/ML/true stereo | complexity and false promise; reconsider with evidence |
 
MVP: validated capture/mute, fixed DSP + shared bands/RMS/onset, core diagnostics/calibration, 5–6 effects, explicit fault fallback, local UI. V1.1 native sync and BPM confidence after tests. V2 multi-profile detail/scene/mapping and optional richer analysis based on evidence. No features called implemented.
 
Open validation register (critical gates):
- A1 exact ESP32 board/SDK pin matrix and DMA ownership → hardware/firmware owners, V01/V02/V11; close with pinned build and logic trace.
- A2 current TDK lifecycle conflict and authentic lots → authorized supplier PCN/PDN evidence + V18.
- A3 stable tag commit SHA, latest main files location, full AGC/band/FFT config/sync magic/priority lines and source diff → fetch correct tree, record immutable commits, source audit. İlk yol 404 çözüldü; güncel main ve stable commit tespiti, modern driver/AGC/GEQ/sync/stack kaynak incelemesi §16; tüm satırların diff audit'i henüz açık.
- A4 full WLED-MM/SR/FastLED/LedFx pinned source and issue sample, licenses and competitor product comparison → evidence matrix and same-hardware test; currently partial.
- A5 SDK legacy vs modern driver descriptor layout and cache safety source-level line references → pinned IDF + Arduino core source review, V01/V11.
- A6 all 42 profiles target runtime and exact RAM, library commit/license audits, CPU 2048/4096 extrapolation → benchmark; host float64 oracle executed (§16); target float32/backend comparison and timings remain open.
- A7 acoustics/EMI and mute safety → calibrated fixtures, scope, V02/V05/V10/V15.
- A8 real music onset/BPM/false triggers, UX benefit vs WLED, photosensitivity review → V08/V17.
- A9 native sync threat model, interoperability wire fixture and clocks → V14/V15, network/security owners.
- A10 other reports full read and cross-conflict signoff, 68–77 pending; reconcile reserve/CPU priorities, board and API schema.
- A11 external URL link check and independent specialist review, no guarantee every source current. Complete status only after solvable gaps A3–A6/A10–A11, remaining hardware tests explicitly separate. Current state INCOMPLETE, not COMPLETE WITH VALIDATION REQUIREMENTS.
 
## Sources (links read or explicit follow-up)
[D1] Manufacturer DS-INMP441-00 rev1.1 2014-05-21 https://product.tdk.com/system/files/dam/doc/product/sw_piezo/mic/mems-mic/data_sheet/inmp441.pdf pages 4,5,10,11,12 visually verified. 
[D2] https://product.tdk.com/en/search/sw_piezo/mic/mems-mic/info?part_no=INMP441 and https://product.tdk.com/de/search/sw_piezo/mic/mems-mic/info?part_no=INMP441 (lifecycle conflict).
[D3] https://docs.espressif.com/projects/esp-idf/en/release-v5.5/esp32/api-reference/peripherals/i2s.html
[D4] https://docs.espressif.com/projects/esp-idf/en/release-v5.5/esp32s3/api-reference/peripherals/i2s.html
[D5] https://docs.espressif.com/projects/esp-idf/en/v4.2/esp32/api-guides/freertos-smp.html ; https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32/api-reference/system/freertos_idf.html
[D6] https://github.com/espressif/arduino-esp32/blob/master/docs/en/api/i2s.rst 
[D7] https://docs.espressif.com/projects/esp-dsp/en/latest/esp32/esp-dsp-benchmarks.html (published library cycles not Luma); https://documentation.espressif.com/esp-dsp/en/latest/esp32/esp-dsp-library.html
[D8] https://github.com/espressif/esp-dsp/blob/master/README.md 
[K1] https://github.com/wled/WLED/blob/v16.0.1/usermods/audioreactive/audio_reactive.cpp#L234-L245 ; https://github.com/wled/WLED/blob/v16.0.1/usermods/audioreactive/audio_reactive.cpp#L282-L433 ; https://github.com/wled/WLED/blob/v16.0.1/usermods/audioreactive/audio_reactive.cpp#L800-L825
[K2] https://github.com/wled/WLED/blob/v16.0.1/usermods/audioreactive/audio_source.h#L180-L188 ; https://github.com/wled/WLED/blob/v16.0.1/usermods/audioreactive/audio_source.h#L273-L325
[R1] https://github.com/MoonModules/WLED-MM/releases 
[R2] https://github.com/MoonModules/WLED-AudioReactive-Usermod/issues/7 
[R3] https://github.com/MoonModules/WLED-AudioReactive-Usermod ; https://github.com/atuline/WLED (latter follow-up)
[R4] https://github.com/LedFx/LedFx (follow-up source audit)
[R5] https://github.com/FastLED/FastLED (follow-up source audit)
[R6] https://electromage.com/ (follow-up pattern API)
[R7] https://github.com/MoonModules/MoonLight/releases 
[R8] https://github.com/kosme/arduinoFFT/blob/master/src/arduinoFFT.h 
[R9] https://github.com/mborgerding/kissfft/blob/master/LICENSES/BSD-3-Clause 
[R10] https://github.com/ARM-software/CMSIS-DSP (follow-up)
[R11] https://github.com/wled/WLED/issues/5596 ; https://github.com/wled/WLED/issues/5842 ; https://github.com/wled/WLED/issues/5391
[R12] https://kno.wled.ge/advanced/audio-reactive/ 
Research literature follow-up: spectral flux/onset evaluation, Ellis beat tracking dynamic programming, HPSS Fitzgerald median filtering, window Harris 1978; citations not claimed independently reviewed. No unsupported benchmark or percent completion. All explicit numeric design acceptance targets subject to test.

 
## 16. Ek doğrulama turu — kaynak yolu, SDK, lisans ve host sayısal test
Bu bölüm önceki açık kayıtları daraltır; A3, A5, A6, A10 **kısmen kapatıldı**, tüm alt maddeleri kapatılmadı. Raporun nihai durumu halen INCOMPLETE.
 
### 16.1 WLED stable/main: kaynak taşınması çözüldü
Stable v16.0.1 commit SHA 29b389df1c1aaec6ff53aea742d17063b985906c (2026-06-30 commit; 2026-07-07 release). Main commit bd325a45846fd5be1c95b877b299377d6a08be0e (2026-12-11). Recursive git tree main yeni yolu usermods/audioreactive_v1 olarak gösterdi. Main audio_reactive.cpp blob a654f13eaa8543966c8aa0843064e564d721d20c (2334 satır), audio_source.h blob 027bf61328ddcb954a83b37f9ffb93864a1b2820 (1130 satır), library.json blob 9ac276df5055d8b745169a8737f2804e73d21949. Stable §4 kaynak bloblarıyla karşılaştırıldı; tag SHA ve main SHA ayrıdır. 
- Main [audio_source L317–390](https://github.com/wled/WLED/blob/bd325a45846fd5be1c95b877b299377d6a08be0e/usermods/audioreactive_v1/audio_source.h#L317-L390): IDF5 RX-only modern auto I2S port, 8 descriptors × blockSize frames, IRQ priority2 >=5.1; Philips mono vs MSB special mic, slot mask, MCLK256; PDM ayrı branch. Stable legacy I2S0 install; main IDF4 branch legacy korunur. Bu yeni sürümün her donanımda doğru 64 clock ürettiğini ölçmeden söyleyemeyiz. Luma explicit board resources + wire test. APLL rev0 classic ve Ethernet conflict kontrolleri L310–314,416–418.
- [L509–560](https://github.com/wled/WLED/blob/bd325a45846fd5be1c95b877b299377d6a08be0e/usermods/audioreactive_v1/audio_source.h#L509-L560): stack raw buffer 512×4=2048B 32bit path, blocking portMAX_DELAY, exact bytes_read check, erken void return. Float path divides signed32 by 65536 to 16-bit-scale float preserving fraction; integer path >>16. Luma explicit normalized signed24, finite timeout_ms, status+validity, stale buffer never processed after failed read; do not label a proven upstream exploit or bug without caller/build analysis. VLA and alias/alignment audit before reusing approach. 
- [Main audio_reactive L239–249](https://github.com/wled/WLED/blob/bd325a45846fd5be1c95b877b299377d6a08be0e/usermods/audioreactive_v1/audio_reactive.cpp#L239-L249): unchanged Fs22050 N512, block128 at L171; FFT branch Arduino/ESP-DSP float and fixed; [L403–470](https://github.com/wled/WLED/blob/bd325a45846fd5be1c95b877b299377d6a08be0e/usermods/audioreactive_v1/audio_reactive.cpp#L403-L470) confirms Blackman-Harris/Flat-top and target-specific optimized path. 
- [L490–548](https://github.com/wled/WLED/blob/bd325a45846fd5be1c95b877b299377d6a08be0e/usermods/audioreactive_v1/audio_reactive.cpp#L490-L548): gate sampleAvg>0.5; active GEQ starts avg bins(1,2),(2,3),(3,5),(5,7), then (7,10),(10,13),(13,19),(19,26),(26,33),(33,44),(44,56),(56,70),(70,86),(86,104),(104,165),(165,215). Top bands scaled .88/.70. Filter-enabled first bins shifted and top capped205 ×.75. Comments on 10240 Hz are in disabled #if0, not active map. Δf=43.0664 Hz; band edges for Luma must be expressed in Hz and mapped per profile, not copied bin indices. Actual endpoint inclusion depends fftAddAvg semantics, no stronger claim.
- [L994–1076](https://github.com/wled/WLED/blob/bd325a45846fd5be1c95b877b299377d6a08be0e/usermods/audioreactive_v1/audio_reactive.cpp#L994-L1076): PI AGC, update time guard >2ms, gain clamp 1/64..32, two setpoints, integrated error anti-windup, quiet integrator decay, fast vs slow zone, output 0..255, raw EMA .8/.2 and smoothed path. Luma simpler bounded log gain first; counterargument WLED PI tuned for reactive output could outperform if music test proves it. Match elapsed real dt rather than assumed loop rate. No raw PCM reconstruction.
- [L1730–1738](https://github.com/wled/WLED/blob/bd325a45846fd5be1c95b877b299377d6a08be0e/usermods/audioreactive_v1/audio_reactive.cpp#L1730-L1738): xTaskCreateUniversal stack arg3592, FFTTASK_PRIORITY, core0; code comment says words but actual wrapper/IDF stack unit verified separately; ESP-IDF API byte semantics. Do not blindly multiply by four. 
- [L802–825](https://github.com/wled/WLED/blob/bd325a45846fd5be1c95b877b299377d6a08be0e/usermods/audioreactive_v1/audio_reactive.cpp#L802-L825) V2 44B / V1 legacy; [L2329–2330](https://github.com/wled/WLED/blob/bd325a45846fd5be1c95b877b299377d6a08be0e/usermods/audioreactive_v1/audio_reactive.cpp#L2329-L2330) magic ASCII "00002"/"00001" with null as sixth byte; [L1244–1272](https://github.com/wled/WLED/blob/bd325a45846fd5be1c95b877b299377d6a08be0e/usermods/audioreactive_v1/audio_reactive.cpp#L1244-L1272) receive memcpy aligned struct, nonnegative clamp, peak arrival millis, magnitude and frequency constrain. No cryptographic auth or native source timestamp in shown format; finite checks needed in Luma. Main [library.json](https://github.com/wled/WLED/blob/bd325a45846fd5be1c95b877b299377d6a08be0e/usermods/audioreactive_v1/library.json) dependency arduinoFFT2.0.1; this is not exclusive runtime branch. 
- Open: full stable/main diff of all macros, shared data and race audit, all feature lifecycle/CPU/stack actual, exact WLED build variants. Source inspection alone not exploit confirmation.
 
### 16.2 Espressif pinned source checks
- ESP-IDF v5.5.1 [i2s_common.c L417–442](https://github.com/espressif/esp-idf/blob/v5.5.1/components/esp_driver_i2s/i2s_common.c#L417-L442) blob 05637081d08e09cf0f0be306c4d4e8a61c6c5fb2: frame bytes sizing, frame alignment adjustments; L394–395 ISR callback IRAM requirement where configured; L605–607 and 690–693 overflow callback; L966 descriptor count ≥2; L1014–1019 RX frame count; L1349 read timeout_ms. Driver adjusts allocation, check actual size instead of theoretical only.
- v5.5.1 [i2s_std.c L29–35](https://github.com/espressif/esp-idf/blob/v5.5.1/components/esp_driver_i2s/i2s_std.c#L29-L35), [L116](https://github.com/espressif/esp-idf/blob/v5.5.1/components/esp_driver_i2s/i2s_std.c#L116): blob f2743b9f20ca4e203ad8b3568234ee0f2c4d1180, real slot bit width, active_slot mono 1/stereo2; active DMA samples != number of wire slots. 
- Legacy ESP-IDF v4.4.8 [i2s.c L692–694](https://github.com/espressif/esp-idf/blob/v4.4.8/components/driver/i2s.c#L692-L694), [L740–747](https://github.com/espressif/esp-idf/blob/v4.4.8/components/driver/i2s.c#L740-L747): blob 9f4b0eb2cc810ca7b60866ebbe502479e0098610, length in frames multiplied by bytes/frame and capped; DMA-capable buffers/descriptors. Independently corrects 512B error. 
- Arduino core 3.3.0 [ESP_I2S.cpp L143–178](https://github.com/espressif/arduino-esp32/blob/3.3.0/libraries/ESP_I2S/src/ESP_I2S.cpp#L143-L178), [L917–941](https://github.com/espressif/arduino-esp32/blob/3.3.0/libraries/ESP_I2S/src/ESP_I2S.cpp#L917-L941), blob 6bf8089e48ade9627f8762546cef3ec5eaca451b: read wrapper and optional 32→16 / stereo16→mono transforms; default descriptor6/frame240 at L24, not assumed for Luma. Distinguish app bytes from wire. These refs pinned release tags and blob IDs, exact tag commit resolution not yet recorded.
- License files fetched: ESP-DSP Apache2 LICENSE blob d645695673349e3947e8e5ae42332d0ac3164cd7 https://github.com/espressif/esp-dsp/blob/master/LICENSE ; KissFFT BSD3 COPYING blob 6b4b622e7bd7053be8531deaf4242603bca4c85b https://github.com/mborgerding/kissfft/blob/master/COPYING ; CMSIS-DSP Apache2 LICENSE blob 8dada3edaf50dbc082c9a125058f25def75e625a https://github.com/ARM-software/CMSIS-DSP/blob/main/LICENSE . ArduinoFFT 2.0.1 ref without v prefix returned 404; upstream header GPL3-or-later, pinned dependency exact commit and license still required. These license reads do not certify transitive dependency obligations.
 
### 16.3 Executed host numerical oracle — reproducible
Python NumPy float64 rfft and scipy.signal.freqz, seed441. 7 Fs ×6 N, Hann periodic. **Actually executed on host**, not device, not a test of ESP-DSP or Luma firmware, not runtime benchmark. Max bin-centered amplitude error 3.85731e-15 dB; max window-weighted Parseval absolute residual 2.220446e-16; +0.37 bin off-center maximum argmax error 0.37 bins. Signed24 test vectors 0→0, 0x7fffff00→8388607, 0x80000000→-8388608, 0xffffff00→-1, 0xffffffab→-1 passed by formula. DC blocker fs24k fc15: r=0.9960807097281633, magnitude dB at 15Hz -2.99325, 60Hz -0.24624, 1kHz +0.01607. Confirms filter mild high-band gain and nonzero low-band attenuation; include normalization if exact unity required.
 
```python
import numpy as np
from scipy.signal import freqz
rng = np.random.default_rng(441)
for fs in (8000,16000,22050,24000,32000,44100,48000):
    for n in (128,256,512,1024,2048,4096):
        t = np.arange(n)
        w = .5 - .5*np.cos(2*np.pi*t/n)
        k = n//8
        x = .25*np.sin(2*np.pi*k*t/n)
        X = np.fft.rfft(x*w)
        assert abs(20*np.log10((2*abs(X[k])/w.sum())/.25)) < 1e-10
        x = rng.standard_normal(n)
        X = np.fft.rfft(x*w)
        P = abs(X)**2/(fs*(w*w).sum())
        P[1:-1] *= 2
        assert abs(P.sum()*fs/n - ((x*w)**2).sum()/(w*w).sum()) < 1e-12
        x = .25*np.sin(2*np.pi*(k+.37)*t/n)
        assert abs(np.argmax(abs(np.fft.rfft(x*w)))-(k+.37)) <= 1
```
Test note: the displayed assert version expresses the same checks; executed version accumulated max errors without assert statements. No synthetic beat detector implementation benchmark yet, no target runtime. Host oracle validates normalization math, not physical accuracy. 
 
### 16.4 Additional project cross-check
All 13 numbered reports plus INDEX retrieved, long reports searched for audio-related relevant excerpts. 01 L34 EUPL1.2 code reuse legal issue: independent design/clean-room and dependency licensing. 02 L8–10,31,34 cooperative loop and HTTP acknowledgement vs physical output, audio cannot block render/network. 03 L18,41 auth/recovery/fuzz testing; no actual fuzz results. 04 L4–10 per-segment effect state and ID stability: use feature store plus stable typed parameter ids, no global mutable per-effect state. 06 L6–16 state store/typed queue/pin registry, L33 audio P2: tension with user requirement audio core capability; propose hardware/pipeline/feature contract P0, advanced effects and sync P2, avoid deferring architecture. No other files modified. Full cross-document independent external verification not completed. 
Git archive first revision 5f1333ab80fa033ed20394594692850823d977fa read back byte-equivalent UTF-8 text (46640 characters), compare base showed only assigned file added 320 lines. This appended revision will also be read back and diff checked by caller; its own commit SHA cannot be self-embedded without changing it.
 
### 16.5 Remaining work after extra round
Main path issue resolved, but A3 full source diff and build matrix open. A4 deep competitor/licensed code and real issue histories, A5 remaining driver IRQ/DMA/cache/clock driver audit, A6 target benchmarks and host implementation comparison, A10 whole-report external verification, A11 exhaustive links/literature and independent specialist review open. Physical tests all remain pending. These are limitations not percentages, and no success declaration is made.

 
## 17. Üçüncü arşiv revizyonu: rakip kodu, hata vakaları ve deneysel tempo denetimi
Tarih 2026-12-12. Önceki iki commit korunuyor. Durum **INCOMPLETE**. A4 rakip kaynakları ve A6 host onset/tempo prototipi somut biçimde ilerledi; üretim kodu, fiziksel ölçüm veya bağımsız uzman onayı yok. A3/A5/A10/A11 tam kapsamlı denetim henüz tamamlanmadı.
 
### 17.1 Kaynak kodu rakip matrisi (immutable ref)
Aşağıdaki tarih ve lisanslar GitHub repository metadata ve HEAD commit yanıtından; dosya içi lisans/üçüncü taraf bağımlılık denetimi yerine geçmez. Satırlar bu oturumda dosya içeriği okunarak saptandı. WLED ve fork'lar ortak kod soyu nedeniyle bağımsız teknik doğrulama sayılmaz.
 
| Proje | İncelenen SHA, commit tarihi | Repo license metadata | Yöntem ve sınır |
|---|---|---|---|
| MoonModules/WLED-MM | 25a6073a61098deee4ed731c726f8e5a53db84bf, 2026-10-21 | EUPL-1.2 | Ayrı AudioReactive dependency; build aynı commit'e sabit değil |
| MoonModules/WLED-AudioReactive-Usermod | a4338f2ae26e303653c8fffbbb9af975401cefc5, 2026-10-25 | EUPL-1.2 | Mikrofon/GEQ/peak/gain profilleri ve FFT; WLED-MM derlemesinde kullanılan kesin dependency SHA ayrı doğrulanmalı |
| atuline/WLED | ce6b9d80273575419fecf2a752162f08e28361e0, 2024-08-08 | GPL-3.0 | 10.24kHz /512, legacy I2S, ses gate/AGC; tarihsel yaklaşım |
| LedFx/LedFx | 28ad9d514501fc5b52178565e2c84f748543ff08, 2026-11-14 | GPL-3.0 | Host audio, phase vocoder, Mel/Bark, aubio tempo/onset/pitch |
| FastLED/FastLED | aa58b0e62b7b8a6ae484c2b72ac3c8f4c3b1eb33, 2026-12-11 | MIT | Gömülü audio processor, beat/tempo/detector API, INMP441 örneği |
| kosme/arduinoFFT | 44d0c4a737590703d47dbfcff579c9d8005ea765, 2026-12-11 | GPL-3.0 | HEAD tespit edildi; WLED 2.0.1 ile aynı sürüm değildir |
 
**MoonModules ayrımı:** [WLED-MM platformio.ini L1216–1222](https://github.com/MoonModules/WLED-MM/blob/25a6073a61098deee4ed731c726f8e5a53db84bf/platformio.ini#L1216-L1222) blob 858fe486a9a5dce23b69435cea8d49a4b0ae34fe, aktif development bağımlılığı hareketli Git URL'si; eski SHA satırı yorum. [patch_audioreactive.py](https://github.com/MoonModules/WLED-MM/blob/25a6073a61098deee4ed731c726f8e5a53db84bf/pio-scripts/patch_audioreactive.py) blob 0f8df0deb79a4a7bff213bccdd5ad75856238d10, library.json compile exclusion patch. Risk: aynı WLED-MM commit'i farklı tarihte farklı ses kodu üretebilir. Luma SDK/dependency lock, manifest, compiler flags ve build provenance zorunlu. Ayrı usermod repo SHA bu çalışmada bağımsız snapshot, WLED-MM binary'si için kesin eşleşme değil.
 
[MoonModules AudioReactive header](https://github.com/MoonModules/WLED-AudioReactive-Usermod/blob/a4338f2ae26e303653c8fffbbb9af975401cefc5/audio_reactive.h), blob c31a14e641b4f642caf0cd0fe3885d2135148ea2; .cpp yalnız 7 satır, önemli uygulama header içinde. L422–427 INMP441 ve ICS-43434 için hoparlör/voice koşuluna göre EQ çarpanları; bunlar kalibre mic transfer function değildir ve güçlü boost noise yükseltebilir. L479–502 hedefe göre 22050/18000 Hz dalları. L932 Blackman-Harris, L943–978 major peak stabilizasyonu/smoothing; L1253–1260 seçili frekans eşiği peak'in gerçek onset olmadığını geliştirici notu açıkça ayırıyor. L1713–1717 sampleMax decay ve hacim peak yaklaşımı beat değildir. L2132–2140 effect API'de ortak değişken adresleri, efekt tarafından threshold/bin atanması. Luma'da kullanıcı parametreleri typed, effect-scoped olmalı; tek global eşik tüm efektleri etkileyebilir. Kalibrasyon profilleri işe yarar hipotez, transfer response ölçümü olmadan sabit inverse EQ kabul edilmez.
 
[atuline audio_reactive.h](https://github.com/atuline/WLED/blob/ce6b9d80273575419fecf2a752162f08e28361e0/wled00/audio_reactive.h) blob 489d9d8fa994bc76dd329138c1be6f711b0390f1: L23–24 volatile flag, opsiyonel input bandpass; L53–59 10240 Hz, block128, min FFT cycle45ms; L139–150 512 FFT, dört 512 float dizisi (8192 B sadece bu diziler); L230–246 gate closing delay. 50ms pencere ve 20Hz bin aralığı, Luma24k/512 için 21.33ms/46.875Hz. Daha iyi bas ayırımı ↔ daha uzun zaman geçmişi ve düşük Nyquist; klasik eski profilin yavaşlığı tek başına kötü görsel kalite kanıtı değil. Volatile C++ thread synchronization değildir. Bu snapshot tarihsel referans; aktif geliştirme iddiası yok.
 
[LedFx audio.py](https://github.com/LedFx/LedFx/blob/28ad9d514501fc5b52178565e2c84f748543ff08/ledfx/effects/audio.py) blob 8b48cdc3d7a2aab3c3d1702acee8dbf78e9f7adf; L10–25 aubio/sounddevice, L183–221 cihaz kaybında geçici fallback tercihini koruma, L572 pipeline config anahtarları, L732–761 pre-emphasis/phase vocoder, L1170–1172 aubio tempo/onset/pitch, L1250/1329/1399 onset/beat güç/oscillator API, L1567–1605 melbank tüketimi. [melbank.py](https://github.com/LedFx/LedFx/blob/28ad9d514501fc5b52178565e2c84f748543ff08/ledfx/effects/melbank.py) blob 6ea2b05bccca60e8370b64afd4a95258283af973; L31–33 FFT4096, MIC_RATE30000 (analiz referansı, fiziksel cihaz capture hızıyla özdeş değil); L93–124 Mel/Bark/Slaney filtreleri, L325–338 farklı exponential filters ve filterbank. Δf=7.324Hz, nominal pencere136.53ms; phase vocoder hop ayarı ayrıdır. Masaüstü CPU/host ses doğrudan yakalama, Luma mono mikrofona birebir port edilemez. Özgün Luma yaklaşımı: 16 triangular/log bant, hızlı bağımsız onset, per-band attack/release, fallback state ve kullanıcı seçtiği mic config'i geçici hata yüzünden silmeme. Desktop kalitesini aynı işlemciye atfetme.
 
**FastLED hakkında önceki rapor önemli ölçüde eksikti.** [audio_processor.h](https://github.com/FastLED/FastLED/blob/aa58b0e62b7b8a6ae484c2b72ac3c8f4c3b1eb33/src/fl/audio/audio_processor.h) blob 22883f6e10a4246ad6544f615d1fe9e206d3a8bc L27–54 beat, frequency bands, tempo, transient, silence, pitch, chord/key/mood, buildup/drop, percussion/vocal detector sınıfları; L72–79 onset/tempo/confidence event API. [beat.h](https://github.com/FastLED/FastLED/blob/aa58b0e62b7b8a6ae484c2b72ac3c8f4c3b1eb33/src/fl/audio/detector/beat.h) blob f429ccb9c793e33f2a7713a467b792b08a004904 L38,60–70 threshold, adaptive threshold, tempo. [beat.cpp.hpp](https://github.com/FastLED/FastLED/blob/aa58b0e62b7b8a6ae484c2b72ac3c8f4c3b1eb33/src/fl/audio/detector/beat.cpp.hpp) blob 1742826957135889d64b02b0b31ed14d9b65a8bb L51–54 threshold/tempo update; L104,130–138 spectral flux, confidence ve tempo implementation. [ESP32AudioInput example](https://github.com/FastLED/FastLED/blob/aa58b0e62b7b8a6ae484c2b72ac3c8f4c3b1eb33/examples/AudioInput/ESP32AudioInput.h#L26-L39) blob 057397dbd2494ed31520af186bdf217dc4e857f4 explicit CreateInmp441, right channel. API'nin varlığı doğru müzik sınıflandırması, benchmark üstünlüğü veya Luma pin uygunluğu kanıtı değil. MIT metadata nedeniyle karşılaştırılabilir aday; full transitive lisans ve heap/CPU/code size ölçümünden sonra seç. Luma baseline ESP-DSP + küçük özgün feature detector; alternatif FastLED audio-only build üzerinde aynı oracle/fixture/target benchmark, bağımlılık boyutu ve API uyumunu ölç. Ortak FFT/cache reuse, callback execution ownership ve latency test edilmeden detector zincirini üretime alma.
 
### 17.2 Gerçek hata bildirimleri — kaynak ve sınırları
GitHub issue API body/state tekrar okundu. Bunlar kullanıcı bildirimidir; deneyler bu oturumda yeniden üretilemedi. Açık issue, bütün cihazları etkileyen kanıtlanmış kök neden değildir.
| Issue / tarih / durum | Bildirim | Luma kabul testi |
|---|---|---|
| [#5832](https://github.com/wled/WLED/issues/5832), 2026-09-04 open, 3 yorum | ESP32-WROOM-32 + INMP441, v16.0.1: legacy I2S sessizlikte yüksek örnek, aynı donanım modern Arduino ESP_I2S ile normal; kullanıcı karşılaştırması | V01/V06: aynı mic/clock/slot ile legacy ve modern raw signed fixtures, quiet/full-scale histogram, sample packing; modern sürücü tercihini destekler, nedeni ispatlamaz |
| [#5904](https://github.com/wled/WLED/issues/5904), 2026-10-14 open, 4 yorum | 54 SK6812 RGBW + WROOM + INMP441, sync Send açıkken ping ve web UI gecikmesi; v16.0.1, v0.15.4 ve 17 dev, raporlanan >1s ping; tam dağılım yok | V11/V14: idle/off/send kıyas, router multicast/airtime, rate limit, bounded queue; UI p95 ve sample gap birlikte |
| [#6001](https://github.com/wled/WLED/issues/6001), 2026-11-29 open, 2 yorum | S3 16MB OPI v16.0.1, devre dışı usermod GPIO15 sahipliğini bırakmıyor; kullanıcı kaynak teşhisi partial allocation | V09/V15: disabled mic zero pin claims, inject failure at each allocation, reverse rollback, enable/disable 1000 cycles, next LED claim success; root cause ayrı caller audit |
| [#5391](https://github.com/wled/WLED/issues/5391), 2026-02-21 open / 2026-02-27 closed, 20 yorum | Ethernet + PDM mikrofonda ağ donması; klasik ESP32 self-build 439d4a0e98c947b1778a826c2a5cc3742a976eca | board resource registry includes APLL/clock; PDM issue INMP441 Philips I2S genellemesi değil, closed state her varyantın düzeldiği anlamına gelmez |
 
### 17.3 Ürün/UX kaynakları ve tedarik çapraz kontrolü
Pixelblaze [sensor board](https://electromage.com/docs/sensor-expansion-board/) ve [language reference](https://electromage.com/docs/language-reference/) frequencyData/energyAverage/maxFrequencyMagnitude pattern API'lerini doğrular. [Ayrı sensor board firmware](https://github.com/simap/pixelblaze_sensor_board) ve [parser library](https://github.com/simap/PixelblazeSensorBoardLibrary) ilave kaynak denetimi adayı; özel mikrodenetleyiciye ses analizi offload seçeneği gerçek örnek. Luma tek MCU önceliği; dış DSP ancak CPU bütçesi ölçümle aşılırsa. Govee [Desktop user guide](https://desktop.govee.com/user-manual/user-guide) bilgisayar sesini spectrum/rhythm/energy moduna bağlar; [device capabilities](https://developer.govee.com/reference/get-you-devices) musicMode arayüz örneği. Nanoleaf [Orchestrator](https://support.nanoleaf.me/hc/en-us/articles/36106561315604-In-the-App-Feature-Orchestrator) desktop doğrudan ses yakalama/premium, [Rhythm API](https://nanoleaf.atlassian.net/wiki/spaces/nlapid/pages/2789310530/Nanoleaf%2BLight%2BPanels%2BOpen%2BAPI%2BDocumentation) music sync. Bunlar görünür ürün işlevleri, kapalı DSP algoritması kanıtı değil. Luma local ücretsiz microphone workflow, açık sensitivity/calibration, explicit mic state ve mode presets ürün farkı hipotezi, kullanıcı A/B ile test. Twinkly, SignalRGB ve xLights özel kaynak/ürün denetimi açık.
 
TDK [İngilizce ürün sayfası](https://product.tdk.com/en/search/sw_piezo/mic/mems-mic/info?part_no=INMP441) yeniden NRND olarak bulundu; [DigiKey exact ordering code INMP441ACEZ-R7](https://www.digikey.jp/en/products/detail/tdk-invensense/INMP441ACEZ-R7/2606606) obsolete/no longer manufactured. Aynı üretici sayfası farklı dilde bağımsız kanıt değildir; distributor kayıtları tedarik riskini artırır ama üretici PCN/PDN değildir. Seri üretim satın alma onayı öncesi yazılı üretici/distributor lot trace, alternatif footprint ve akustik doğrulama. Mevcut INMP441 zorunluluğu korunur.
 
### 17.4 Bilimsel yayınlar: destek ve karşıt argüman
- J.P. Bello et al., 2005, A tutorial on onset detection in music signals, [IEEE publication abstract](https://ieeexplore.ieee.org/document/1495485/). Amplitude envelope, spectral magnitudes/phases, time-frequency ve probabilistic change point yöntemlerinin karşılaştırılmasını destekler. Bu oturumda abstract okundu; makalenin tamamı/tabloları incelenmiş değildir. Basit flux MVP hipotezi; bütün müzik türleri için üstünlük ispatı yok.
- D.P.W. Ellis, 2007, Beat Tracking by Dynamic Programming, [journal abstract](https://www.tandfonline.com/doi/abs/10.1080/09298210701653344). Global tempo estimation + beat placement tradeoff. Offline global-tempo/whole-piece yöntem causal MCU garantisi vermez; Luma onset, tempo, phase ayrı feature ve confidence; causal lag-window update. 
- D. FitzGerald, 2010, Harmonic/Percussive Separation using Median Filtering, [DAFx archive](https://www.dafx.de/paper-archive/details/DsmIVcydPX66AuaqEmKyTQ), [institutional abstract](https://arrow.tudublin.ie/argart/9/). Time-axis median percussive events suppress, frequency-axis median harmonic ridges suppress; mono HPSS mümkündür fakat enstrüman/stem separation garantisi değildir. Centered median 17-frame at H256/24k future lookahead8×10.667=85.33ms, plus FFT and render. 257bins×17×4=17476B history only, scratch and mask extra. Causal variant no lookahead but biased onset and reduced quality, measure. MVP ret.
- F.J. Harris, 1978, On the use of windows for harmonic analysis with the discrete Fourier transform, [IEEE publication](https://ieeexplore.ieee.org/document/1455106/). Window choice leakage/mainlobe tradeoff. Full paper review remains open. §6 formulas independently computed as discrete window definitions, not a verbatim table.
No full-paper peer-review claim. Literature does not directly validate ESP32 target performance.
 
### 17.5 Yeni yürütülen host deneyi — onset ve tempo
**Ölçülen host referans prototipi**, üretim firmware değil. Python NumPy/SciPy ortamında deterministik RNG441, fs24000, N512, H256 (93.75Hz analysis), 16s signals, decaying 100Hz sinus pulse amplitude .4, duration50ms, decay12ms, BPM60/90/120/150/180, Gaussian noise sigma0/.003/.02. Causal log1p power positive spectral flux, preceding94 frames median+6×1.4826 MAD with floor1, RMS gate max(.008,1.8×known noise), refractory100ms rounded to hop. Note: gate here uses **known synthetic noise sigma**; real adaptive estimator not tested. No speaker/mic/room. Match one-to-one ±50ms. Time assigned frame end (not center or photodiode).
 
| BPM | sigma | events / detected / matched | F1 | naive autocorrelation BPM | median delay ms |
|---:|---:|---|---:|---:|---:|
|60|0|15/14/14|.966|59.84|6.67|
|60|.003|15/14/14|.966|59.84|6.67|
|60|.02|15/14/14|.966|59.84|8.00|
|90|0|23/22/22|.978|89.29|5.33|
|90|.003|23/22/22|.978|89.29|5.33|
|90|.02|23/22/22|.978|89.29|10.67|
|120|0|30/29/29|.983|119.68|6.67|
|120|.003|30/29/29|.983|119.68|6.67|
|120|.02|30/29/29|.983|119.68|9.33|
|150|0|37/36/36|.986|75.00|5.33|
|150|.003|37/36/36|.986|75.00|5.33|
|150|.02|37/36/36|.986|75.00|10.67|
|180|0|45/44/44|.989|181.45|6.67|
|180|.003|45/44/44|.989|181.45|6.67|
|180|.02|45/44/44|.989|181.45|9.33|
 
Result: all 15 runs missed first beat due 94-frame warmup; all remaining synthetic pulses matched, zero extra detected; F1 .966–.989. **Tempo failed at 150 BPM: selected 75 BPM for every noise level**. Lag rounded bounds allow 181.45 BPM despite advertised 60–180; output must enforce range (ceil lower lag/floor upper lag; boundary still needs interpolation or range tolerance). Do not hide octave errors by clamping or scoring ±2 BPM on only favorable inputs. 12/15 within ±2 BPM (including 181.45 vs 180), 3/15 failure. No confidence implementation tested, so cannot count invalid confidence fallback as passed. 
Countermeasure design: top-k lag peaks, normalized correlation with overlap count (current unnormalized), parabolic interpolation for fractional lag, candidates at T/2,T,2T, multi-band accent evidence, explicit octave ambiguity, no beat phase output when competing peaks close. Test 3/4, syncopation, swing, alternating accents, tempo ramp, speech, ambient noise, silence, gain steps; use held-out licensed annotated recordings and F1/AMLt/CMLt (define tolerance), BPM error and confidence calibration. May reject tempo for MVP even if onset passes. RMS gating should use estimated floor and frame energy; log power should be normalized across profiles before fixed threshold. Algorithm median+MAD naive sort O(W logW) per hop, W94; on MCU bounded rolling histogram/selection or lower-rate statistics only after comparison, not assumed O(1).
 
Reproduction (research-only Python):
```python
import numpy as np
fs=24000; n=512; h=256; fr=fs/h
rng=np.random.default_rng(441)
w=np.hanning(n+1)[:-1]
for bpm in [60,90,120,150,180]:
 for noise in [0,.003,.02]:
  duration=16
  x=rng.normal(0,noise,fs*duration)
  truth=np.arange(1,duration-.2,60/bpm)
  for tt in truth:
   i=round(tt*fs); t=np.arange(1200)/fs
   x[i:i+len(t)]+=.4*np.sin(2*np.pi*100*t)*np.exp(-t/.012)
  frames=np.lib.stride_tricks.sliding_window_view(x,n)[::h]
  p=abs(np.fft.rfft(frames*w))**2
  db=np.log1p(p)
  flux=np.r_[0,np.maximum(np.diff(db,axis=0),0).sum(1)]
  rms=np.sqrt(np.mean(frames**2,1))
  hits=[]; last=-1000
  for i in range(94,len(flux)):
   hist=flux[i-94:i]; med=np.median(hist)
   mad=np.median(abs(hist-med))
   threshold=max(1,med+6*1.4826*mad)
   if flux[i]>threshold and rms[i]>max(.008,noise*1.8) and i-last>=round(.1*fr):
    hits.append(i); last=i
  ts=(np.array(hits)*h+n)/fs; used=set(); errors=[]
  for t in truth:
   opts=[(abs(u-t),j,u-t) for j,u in enumerate(ts) if j not in used and abs(u-t)<=.05]
   if opts:
    _,j,e=min(opts); used.add(j); errors.append(e)
  tp=len(used); f1=2*tp/(len(truth)+len(ts))
  env=flux[-round(12*fr):]; env=env-env.mean()
  ac=np.correlate(env,env,'full')[len(env)-1:]
  lo=round(fr*60/180); hi=round(fr*60/60)
  lag=lo+np.argmax(ac[lo:hi+1]); est=60*fr/lag
  print(bpm,noise,len(truth),len(ts),tp,round(f1,3),round(est,2),round(1000*np.median(errors),2) if errors else None)
```
 
### 17.6 Son kararlar ve açık kayıtlar
- A4: beş rakip repo kaynak incelemesi ilerledi; FastLED audio detector gerçek alternatif olarak eklenmiştir. Diğer kapalı ürünler ve tam source/dependency/benchmark kıyası açık.
- A6: onset prototip host testi yapıldı; tempo failure doğrulandı, algoritma geliştirilmeden beat phase üretim kabulü yok. V08 iki ayrı gate: onset synthetic reference, gerçek müzik tempo confidence ve octave error.
- A2: NRND/obsolete risk distributor exact order code ile güçlendi; PCN/PDN yok, tedarik onayı açık.
- A10: Luma 28–37 raporundaki iki issue artık bağımsız olarak GitHub issue API ile teyit edildi; 68–77 halen dizinde görünmüyor. 
- A11: dört bilimsel yayın tanımlandı ve abstract/metadata incelendi, tam metin ve bütün URL'ler denetlenmedi.
- İlave kabul koşulu: audio feature protocol v1 ile native presentation jitter buffer ve WLED adapter ayrı clock domain; confidence invalid halinde UI 'BPM belirsiz' ve efekt yalnız onset/RMS üzerinden devam; tempo confidence skoru gerçek olasılık diye sunulmaz.
- Kayıt: önceki HEAD 7ae41cc33ea38b640af4224e7d9e3d82c441ef63, blob 7d5f88d6efa453ef90a868444a5fa04080186df7 yeniden okundu; önceki içerik aynen korunarak bu bölüm eklenir. Yalnız atanmış dosya değiştirilecek. Tamamlanma statüsü INCOMPLETE; daha ileri araştırma, fiziksel test ve bağımsız uzman denetimi gerekir.


## 18. Dördüncü revizyon — bağımsız yeniden üretim, tempo karşı örnekleri, FastLED maliyetleri, rakip UX ve literatür
Tarih 2026-12-12. Durum INCOMPLETE. Önceki araştırma ve başarısız deneyler korunur; aşağıdaki sonuçlar bu turda gerçekten yürütülen Python hesapları ve doğrudan okunan kaynaklardır. A4/A6/A11 ilerledi. Üretim kodu veya fiziksel test yok.

### 18.1 Önceki deneyin yeniden üretimi ve daha basit tempo adayı
§17.5 kodu NumPy ile yeniden yürütüldü: 15/15 satırdaki event sayıları, F1, autocorrelation BPM ve medyan gecikme, yazılı yuvarlama hassasiyetinde aynen eşleşti. Seed441, aynı FFT, Hann, known-noise oracle. Bu, önceki sentetik deneyin yeniden üretilebilirliğini doğrular; gerçek ses ve adaptif gate doğrulaması değildir.

Yeni aday: inter-onset interval (IOI) medyanı. Son 12s içindeki onset timestamp farkları, en az 6 fark, medyan d, consistency q=mean(abs(dt-d)/d <= .08), q>=.85 ise BPM=60/d. Deneyde sınır [59,182] (hop quantization tolerance); ürün hedefi [60,180] ile aynı değil. q bir düzenlilik göstergesidir, müzik/tempo doğruluğu olasılığı değildir. 
| BPM | Gürültü sigma | Eski autocorrelation | IOI adayı | q |
|---:|---:|---:|---:|---:|
|60|0|59.84|59.84|1|
|60|.003|59.84|59.84|1|
|60|.02|59.84|59.84|1|
|90|0|89.29|90.00|1|
|90|.003|89.29|90.00|1|
|90|.02|89.29|90.00|1|
|120|0|119.68|119.68|1|
|120|.003|119.68|119.68|1|
|120|.02|119.68|119.68|1|
|150|0|75.00|150.00|1|
|150|.003|75.00|150.00|1|
|150|.02|75.00|148.03|1|
|180|0|181.45|181.45|1|
|180|.003|181.45|181.45|1|
|180|.02|181.45|181.45|1|

15/15 within ±2 BPM versus 12/15 prior, maximum error1.97 BPM, no rejection. **Same dataset on which candidate was designed; not held-out validation.** Strict [60,180] range still violated at both edges; UI range, confidence and quantization handling must be resolved. This is a simpler event-based baseline, not a general beat tracker or production solution.

### 18.2 Deliberate counterexamples (independent event-level test)
NumPy seed912, timestamps only (no FFT/no audio waveform). Base regular120 = arange(1,16,.5). Actual executed results:
| Scenario | Estimated BPM | q | Interpretation |
|---|---:|---:|---|
| regular120 |120|1|pass|
| 10ms Gaussian timestamp jitter |119.63|1|pass|
| every fourth onset missing |invalid|.667|abstention|
| every second onset missing |60|1|wrong octave, falsely high regularity|
| extra eighth notes |invalid|1|240 BPM outside trial range|
| swing subdivisions |invalid|0|abstention|
| alternating .4/.6s intervals |invalid|0|abstention|
| ramp 90→150 BPM |invalid|.417|cannot track changing tempo|
| random intervals .2–.9s |invalid|.043|abstention|
| silence |invalid|0|abstention|
| periodic nonmusic events 1Hz |60|1|false musical interpretation|

The alternating-missing and nonmusic cases disprove the sufficiency of q. A mono sensor cannot distinguish identical event patterns from different sources from timestamps alone. Do not merely tune threshold to hide these failures. Tempo mode requires explicit user opt-in, sustained fresh input, multiple candidate periods including 2×/3× ambiguity, distinct musical confidence vs periodicity, and expiry based on sample time even if caller stops. UI can display periodic pulse estimate separately from verified music BPM. **MVP remains onset/RMS/spectrum; tempo phase lock is a gated later feature**. FastLED alternative also evaluated below. 
Reproduce after §17.5:
```python
def ioi(ts):
    ts=np.asarray(ts)
    if len(ts)<7: return None,0
    dt=np.diff(ts[ts>=ts[-1]-12])
    if len(dt)<6: return None,0
    d=np.median(dt)
    q=np.mean(abs(dt-d)/d<=.08)
    bpm=60/d
    return (round(float(bpm),2) if q>=.85 and 59<=bpm<=182 else None),round(float(q),3)
base=np.arange(1,16,.5)
rng2=np.random.default_rng(912)
cases={"regular120":base,"jitter10ms":base+rng2.normal(0,.01,len(base)),
"missing_every4":base[np.arange(len(base))%4!=0],
"alternating_missing":base[::2],"extra_eighth_notes":np.arange(1,16,.25),
"swing":np.sort(np.r_[base,base+.333]),"alternating_intervals":np.cumsum(np.tile([.4,.6],15)),
"ramp90to150":np.cumsum(60/np.linspace(90,150,30)),
"random":np.cumsum(rng2.uniform(.2,.9,30)),"silence":[],"regular_nonmusic_1Hz":np.arange(1,16,1)}
for key,ts in cases.items(): print(key,ioi(ts))
```

### 18.3 Adaptive noise gate counterexample (waveform, no known sigma)
Replace oracle noise level in §17.5 by P20 of preceding94 frame RMS; retain log1p FFT flux, median+6×1.4826 MAD, absolute flux floor1, RMS threshold max(.008,1.8×P20), refractory rounded 100ms. Actual executed Python, seed919, 16s each, same FFT/Hann/fs. No MCU runtime measurement.
| Case | Number of events | Times (s) / interpretation |
|---|---:|---|
| Digital silence |0|pass|
| Stationary white noise sigma .02 |0|pass for this fixture|
| Hum .03*sin(100Hz) + sigma .003 |0|pass|
| White-noise level step sigma .003→.03 at8s |6|8.0107,8.1067,8.2027,8.2987,8.3947,8.4907: false onset burst|
| 440Hz tone amplitude .01→.1 at8s |1|8.0107, real amplitude transient but not music beat|
| Steady 440Hz amplitude .1 |0|pass|

Noise estimator lag means sudden environmental noise increase may trigger a burst. Proposed mitigation: nonstationarity detector (fast vs slow noise estimates, multi-band spectral flatness), suppress repeated events in suspected broadband floor jump while continuing RMS/VU and ramping gain; explicit threshold adaptation bounds. Counterargument: musical crash cymbal or music start also broadband transient, suppression could lose valid event; measure both false positives and recall. Do not adopt untested suppression. Acceptance: stationary silence/noise false events ≤1/min measured over sufficient duration and multiple seeds; step transient ≤1 visual accent then recover to quiet within1s, genuine music start recall target ≥95% in defined dataset, p95 latency constraint. 16s single fixtures cannot prove rates or generalize.
Reproduction code:
```python
def detect(x):
    frames=np.lib.stride_tricks.sliding_window_view(x,n)[::h]
    p=abs(np.fft.rfft(frames*w))**2
    flux=np.r_[0,np.maximum(np.diff(np.log1p(p),axis=0),0).sum(1)]
    rms=np.sqrt(np.mean(frames**2,1)); hits=[]; last=-1000
    for i in range(94,len(flux)):
        hist=flux[i-94:i]; m=np.median(hist); mad=np.median(abs(hist-m))
        floor=np.quantile(rms[i-94:i],.2)
        if flux[i]>max(1,m+6*1.4826*mad) and rms[i]>max(.008,1.8*floor) and i-last>=round(.1*fr):
            hits.append(i); last=i
    return (np.asarray(hits)*h+n)/fs
rng3=np.random.default_rng(919); tt=np.arange(fs*16)/fs
cases={"silence":np.zeros(len(tt)),"white noise":rng3.normal(0,.02,len(tt)),
"stationary hum":.03*np.sin(2*np.pi*100*tt)+rng3.normal(0,.003,len(tt)),
"noise level step":rng3.normal(0,1,len(tt))*np.where(tt<8,.003,.03),
"amplitude step tone":np.where(tt<8,.01,.1)*np.sin(2*np.pi*440*tt),
"steady 440Hz":.1*np.sin(2*np.pi*440*tt)}
for key,x in cases.items(): print(key,detect(x))
```
RMS/flux thresholds still dependent on scaling; fixed floor1 in unnormalized FFT power is not portable across profiles; for production design use normalized energy/relative thresholds. No target allocation or runtime claim.

### 18.4 FastLED deeper source review
Immutable ref aa58b0e62b7b8a6ae484c2b72ac3c8f4c3b1eb33. Read complete Beat implementation and header, plus Context cache code and AudioFrame.
- [Beat L28–65](https://github.com/FastLED/FastLED/blob/aa58b0e62b7b8a6ae484c2b72ac3c8f4c3b1eb33/src/fl/audio/detector/beat.cpp.hpp#L28-L65): requests 16-band CQ_NAIVE with min30Hz, calculates flux, compares to prior threshold before updating, then tempo/phase. Actual upper frequency depends defaultMaxFrequency; comments mention differing values (14080 and 4698), not evidence of real band edges. INMP441 30Hz sensing not guaranteed by analysis bins.
- [L80–135](https://github.com/FastLED/FastLED/blob/aa58b0e62b7b8a6ae484c2b72ac3c8f4c3b1eb33/src/fl/audio/detector/beat.cpp.hpp#L80-L135): positive magnitude flux averaged across lower half, running average threshold ×threshold×sensitivity, hard floor50, cooldown. Confidence is threshold exceedance, not tempo confidence. Sensitivity multiplies threshold, higher numeric value may reduce detection; UI semantics should be explicit.
- [L138–186](https://github.com/FastLED/FastLED/blob/aa58b0e62b7b8a6ae484c2b72ac3c8f4c3b1eb33/src/fl/audio/detector/beat.cpp.hpp#L138-L186): interval smoothing alpha .2, phase wraps independent of new beats, callback sends onset confidence with tempo event. No expiry in this specific Beat class path; external processor may handle silence; do not claim whole library failure. On this path 500ms prior, integer u32 smoothing truncation, 250–2000ms allowed interval. 43-sample moving average history ([beat.h L50–65](https://github.com/FastLED/FastLED/blob/aa58b0e62b7b8a6ae484c2b72ac3c8f4c3b1eb33/src/fl/audio/detector/beat.h#L50-L65)) at Luma93.75Hz would represent .459s, not 1s. Adopt elapsed-time parameterization. Logical float payload alone: previous16×4=64B, moving history43×4=172B (236B minimum), excludes object metadata, FFT bins/kernel tables, dynamic vector/shared_ptr, frame history. CQ cost unknown; no CPU superiority claim.
- [Context header L32–54,76–94](https://github.com/FastLED/FastLED/blob/aa58b0e62b7b8a6ae484c2b72ac3c8f4c3b1eb33/src/fl/audio/audio_context.h) blob 1e0e2b64ab740eba410921a43ff63cd2fc16a03d and [Context implementation L35–89](https://github.com/FastLED/FastLED/blob/aa58b0e62b7b8a6ae484c2b72ac3c8f4c3b1eb33/src/fl/audio/audio_context.cpp.hpp#L35-L89) blob 9961da054f4a9e51b258adb0d196774f90034d7a: lazy FFT keyed by arguments, actual equality check, recycling pool and make_shared fallback, max4 cache entries, eviction and run on cache miss. Thus same parameters can share computation but different detector requests can incur additional transforms and allocations. A max4 cache is not a proof of total bounded heap with externally retained references. Test 1/2/4/8 detector mix, same/mismatched arguments, cache eviction and retained references, map/heap high-water, startup allocations vs frame allocations. Luma baseline single fixed STFT + precomputed bands, no hidden callback allocation. [AudioFrame](https://github.com/FastLED/FastLED/blob/aa58b0e62b7b8a6ae484c2b72ac3c8f4c3b1eb33/src/fl/audio/audio_frame.h) blob 87b5ed1917520789ac59e37b8fecf4599437589b timestamped snapshot principle matches Luma. 
- Candidate matrix: simple IOI O(K) storage + median/select, ACF 12s×93.75Hz≈1125 samples, 63 lag candidates ≈68k multiply-add operations per 1s estimate (not target runtime), FastLED CQ_NAIVE cost depends kernel lengths and cache; actual build benchmark required. No code reused. MIT repo license metadata not complete dependency audit. 
Decision: use shared DSP feature extraction and timestamped snapshot principle, retain FastLED as comparative candidate, reject immediate substitution of full detector suite. Separate onset/periodicity/music/tempo confidence and valid/stale flags. Test same synthetic fixtures and real annotated audio, same CPU clocks/board with RMT and Wi-Fi.

### 18.5 Remaining competitor UX: direct official documentation
- [SignalRGB Audio Visualizer](https://docs.signalrgb.com/developer/lightscripts/audio-visualizer/) official API: level (-100..0), density (0..1), freq array200. Pattern writers can remap and downsample spectrum. No algorithm internals disclosed. Luma proposal normalized features with typed ranges, explicit invalid state, shared computation. Optional spectral flatness = geometric mean(P+eps)/arithmetic mean(P+eps) as a candidate roughness proxy (not identical to proprietary density). Flatness unstable with silence and dependent on window/frequency range; no raw PCM expose. 
- [Twinkly Music Generation II](https://help.twinkly.com/hc/en-gb/articles/18277791544093-how-do-i-use-twinkly-music-with-generation-II-devices) official article updated 15 May 2025, title/body generation inconsistency explicitly noted; describes same-Wi-Fi dongle and lights, moods/drivers (Dance, Classic, Ambient, Fluo, Chillout, Pop), limited driver customization, separate on/off. [App music sync](https://help.twinkly.com/hc/en-gb/articles/18277784181917-how-do-i-sync-music-to-my-lights-using-the-app) built-in mic dongle alternative to app streaming. Luma opportunity mood presets layered over user-editable mapping; do not claim genre recognition or proprietary algorithm. 
- [xLights VU Meter manual](https://manual.xlights.org/xlights/effects/off/vu-meter) search index describes audio level effect, timing track, logarithmic axis; direct open inaccessible in this session. [Timing Tracks manual](https://manual.xlights.org/xlights/chapters/chapter-four-sequencer/timing-tracks) indexed descriptions of timeline events. Source-level xLights VUMeter still open. Differentiation: pre-authored cue/timing tracks vs unpredictable live microphone; optional explicit imported local timing cues later, not microphone beat ground truth. 
These comparisons close missing product names only, not comprehensive product testing or proprietary source audit.

### 18.6 Full-text literature access progressed
[Ellis 2007 author PDF](https://www.ee.columbia.edu/~dpwe/pubs/Ellis07-beattrack.pdf), text sections 2–4 and screenshot page2 inspected. Objective combines onset and log period consistency; DP predecessor search in bounded interval and final backtrace (offline global optimum, not causal guarantee). Section3.1 uses 8kHz resampling, 32ms window, 4ms hop, 40 Mel bands and positive log-spectral differences. Section3.2 explicitly addresses multiple metrical levels and temporal autocorrelation ambiguity, adding human tempo prior and alternate 2/3 ratios; Section4 reports limited exact-tempo accuracy even on real corpora. This supports our octave ambiguity counterexample and staged deployment; not a justification to copy coefficients without evaluation. 
[Bello et al. 2005 author-paper mirror](https://cs-web.bu.edu/fac/snyder/cs583/Literature%20and%20Resources/bello_onset_tutorial.pdf), parsed sections III-C and V: temporal amplitude methods fail with overlapping sources/modulation; magnitude spectral differences miss certain tonal onsets, phase methods sensitive to noise/distortion; adaptive moving median threshold used for evaluation. Screenshot request page8 returned inaccessible, visual review not completed. Robust phase/complex-domain alternative deserves A/B if real tonal music misses onset; no full-paper audit claimed. 
Remaining: Fitzgerald and Harris full text; annotated corpora, license and evaluation metric implementation; do not generalize synthetic test F1. 
   
### 18.7 Quality gates and final status for this revision
- Reproduction confirmed all §17.5 results; independently found IOI high-q wrong octave and nonmusic false positive, boundary errors still open; adaptive noise floor step causes 6 false events. These are actual tests, not estimates.
- Updated design: MVP no guaranteed tempo sync; feature onset independent of beat prediction; future confidence invalid→fallback, expire without fresh data. Adaptive gate not yet approved for production, step recovery test required.
- FastLED detailed class/cache review done; exact CQ kernels, allocation behavior across detectors and target benchmarks still open.
- A4 official UX comparison for remaining products added; xLights source inaccessible in this pass, deeper implementation comparison open. 
- A10 68–77 not present in repository directory at beginning of this pass; no other reports modified. Full cross-document audit remains open.
- A11 literature sections progressed, screenshot failure for Bello recorded; all citations not individually verified. Physical validation, supplier written PCN/PDN, independent specialist review remain external dependencies. 
- Record prior HEAD 384ac125b47961b89b8f6a09cbf7c93d0c6f722e, blob 82da20c24ead256760d5864f49c47bc73ed01699, 76363 characters. Preserve entire prior report verbatim; append this section only. No production firmware code, no flash, no changes to INDEX.md or other researchers. State INCOMPLETE, not COMPLETE or COMPLETE WITH VALIDATION REQUIREMENTS: solvable source and algorithm gaps remain.
