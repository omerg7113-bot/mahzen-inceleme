# Kızın sesleri: kahkaha, SHUT UP, yönlü tokmak

Kod: `KizSesSistemi.h/.cpp` (kahkaha + SHUT UP), `AudioFunctionLibrary` (`PlaySoundFromWorldDirection`), `KizAnahtarFirlatma` + `HalusinasyonBileseni` (tokmak).
Hepsi **yerel ses**: yeni RPC, `Replicated` değişken ya da `NetMulticast` eklenmedi.

## 1. Ne yapıldı

| Özellik | Davranış |
|---|---|
| **Kahkaha (yer belirleyici)** | Kız oyuncuya `mahzen.KahkahaYaricap` (300 cm) yakınsa, **kızın gerçek konumundan**, kulaklıkta o yönden (binaural) kahkaha. Girişte 0,7 sn sonra başlar, klip bitince 2,5–5 sn boşlukla tekrar eder, art arda aynı klip yok, yarıçaptan çıkınca 1,2 sn'de söner. Yarıçapta kim varsa (her oyuncu kendi makinesinde) duyar. Jumpscare sırasında ve menüde çalmaz |
| **SHUT UP (yalnız Agresif mod)** | Oyuncu mikrofona **4 sn** kesintisiz konuşursa ya da **çok yüksek sesle** (eşiğin 14 dB üstü, 0,6 sn) konuşursa: sağ ya da soldan (yan, ~60 cm) bağıran kız sesi, **0,55 sn sonra aynı yönde patlama**. İki SHUT UP arası en az 15 sn. Mod girişinden sonraki ilk 2,5 sn sayılmaz. Jumpscare sırasında sayılmaz |
| **Yönlü tokmak** | Kız mühürlü kapıya vururken **her yaşayan oyuncu** kendi kulaklığında, kızın o anki yönünden (sağ/sol/arka/yukarı/aşağı) `Kapi_Vurma_1..3` sesini duyar. Odadaki oyuncu `KapiSesSiddeti` (2,2), diğerleri `KapiSesSiddetiDiger` (1,6) |
| **Mikrofon ayarları** | `Chk_MikAlgila` (aç/kapa) ve `Sld_MikHassasiyet` (0–1) ayarlar ekranı için; kayıt alanları ve geri yükleme hazır |

### Mikrofon ve gizlilik (önemli)
- Mikrofon **yalnız Agresif modda** açılır, mod bitince kapanır. Log: `mikrofon ACILDI / KAPATILDI`.
- Ses **kaydedilmez, saklanmaz, hiçbir yere gönderilmez**; yalnız anlık ses şiddeti (dBFS RMS) ölçülür.
- Oyuncu ayarlardan kapatabilir (`mahzen.MikAlgila 0`).
- **Yayın öncesi (Steam) öneri:** Menüde/ayarlarda açık bir metin ("Agresif modda mikrofonunuz, sessiz kalıp kalmadığınızı anlamak için dinlenir. Ses kaydedilmez ve hiçbir yere gönderilmez.") ve mağaza sayfasında mikrofon kullanımı belirtilmeli. **Hukuki/mağaza gereklilikleri doğrulanmalı.**
- Mikrofon hoparlörden gelen oyun sesini de duyabilir. **Kulaklık** önerilir; jumpscare sırasında konuşma sayılmaz.

## 2. Ayar (derlemesiz, konsol)

| CVar | Varsayılan | Anlamı |
|---|---|---|
| `mahzen.Kahkaha` | 1 | kahkaha aç/kapa |
| `mahzen.KahkahaYaricap` | 300 | kahkaha yarıçapı (cm) |
| `mahzen.KahkahaSeviye` | 0.9 | kahkaha seviyesi |
| `mahzen.MikAlgila` | 1 | mikrofon algılama aç/kapa |
| `mahzen.MikHassasiyet` | 0.5 | 0 = yalnız yüksek ses, 0.5 = ≈ −37 dB (normal konuşma), 1 = fısıltı (≈ −52 dB) |
| `mahzen.SusKonusmaSn` | 4 | bu kadar sn kesintisiz konuşma → SHUT UP |
| `mahzen.SusYuksekFark` / `SusYuksekSn` | 14 / 0.6 | "çok yüksek" tanımı (eşiğin üstü dB / süre) |
| `mahzen.SusBeklemeSn` | 15 | iki SHUT UP arası |
| `mahzen.SusSeviye` | 1.0 | SHUT UP + patlama seviyesi (jumpscare ses ayarıyla çarpılır) |
| `mahzen.SusPatlamaGecikme` | 0.55 | bağırıştan patlamaya (sn) |
| `mahzen.SusHerMod` | 0 | TEST: Agresif olmasa da dinle (Shipping'de yok) |

## 3. Test komutları (PIE, non-shipping)
- `mahzen.KahkahaTest`, `mahzen.SusTest` (hemen çalar), `mahzen.MikTest [sn]` (mikrofonu açıp 4 Hz dB ve eşiği loga yazar, **kalibrasyon için**), `mahzen.KizSesDurum` (tanı).
- Mikrofon kalibrasyonu: `mahzen.MikTest 10`, normal sesle konuş, sus. Log'daki `dB` değerine bakıp `mahzen.MikHassasiyet` ayarla (eşik = log'daki "esik").

## 4. Ölçüm ve doğrulama durumu

**PIE'de ölçüldü (08.11):** 7 ses varlığı yüklendi (mono 48 kHz, süreler 5,03 / 6,98 / 5,69 / 4,19 / 7,00 / 1,79 sn); kahkaha kızın gerçek konumundan çalındı; yarıçap girişi (200 cm) 1 sn sonra kahkahayı tetikledi (`Kahkaha_4`, 221 cm); SHUT UP komutu sağ/sol çaldı; mikrofon akışı açıldı/kapandı (kare sayacı ilerledi); `GuncelModAdi` okunuyor ("Takipçi"); host'ta Agresif modda mikrofon **kendiliğinden** açıldı (modu doğru okuyor).

**Doğrulanmadı / senin kontrolün:**
1. **Sesin kendisi** (kahkahaların ve "SHUT UP"ın kalitesi, HRTF etkisi, patlama zamanlaması). Ben duyamam, yalnız süre/seviye ölçtüm.
2. **Mikrofon seviyesi PIE'de hep `−100 dB` (tam sessizlik) göründü**, konuşmadım. Konuştuğunda yükselmiyorsa Windows → Gizlilik → Mikrofon → "Masaüstü uygulamalarının mikrofona erişmesine izin ver" kapalı ya da varsayılan giriş cihazı sessize alınmış demektir. `mahzen.MikTest 10` ile bak.
3. **Kapı yumruğu (yönlü tokmak)** oyunda tetiklenmedi (mühürlü kapı senaryosu), yalnız kod incelemesi ve derleme var. `mahzen.TestKapi` benzeri test komutuyla ya da gerçek oyunda dene.
4. **Mod bilgisi istemcide** (`GuncelModAdi`): host'ta okunuyor. Co-op **istemci** makinesinde bu değişken çoğaltılıyor mu bilmiyorum. Çoğaltılmıyorsa SHUT UP yalnız host'ta çalışır. Çözmek **çoğaltma değişikliği** gerektirir (onayınla). İki hesapla paketli testte doğrulanmalı.
5. Mikrofon + Steam: Steam VoIP ya da Discord mikrofonu paylaşıyor olabilir (Windows paylaşımlı modda sorun çıkarmaz). Test edilmedi.

## 5. Editörde yapılacaklar
1. **Ayarlar ekranı (`W_Ayarlar`):** `CheckBox` adı `Chk_MikAlgila` → `OnCheckStateChanged` → **Mik Algila Ayarla**; `Slider` adı `Sld_MikHassasiyet` (0–1) → `OnValueChanged` → **Mik Hassasiyet Ayarla**. Menüde mikrofon bilgilendirme metni ekle (§1).
2. **Mod süresi (senin isteğin: modlar arası 1 dakika):** kızın Blueprint'inde (`kızyurume`) `TekrarSureMin/Max` şu an grafikte **sabit 20** (`Set` pinleri) ve CDO'da 20/20. İkisini 60 yap. İstersen ben de yapabilirim.
3. Sesler `Content/Audio/Kiz/` altında hazır (`Kahkaha_1..5`, `Sus_Bagir`, `Sus_Patlama`). Beğenmezsen aynı adla yeni ses içe aktar ya da dosyayı değiştir, kod yolu sabit.

## 6. Ses kaynakları ve lisans
Kaynak WAV'lar `SourceAssets/SesKutuphanesi/kiz_sesleri_08_11/` (git dışı). **Hepsi freesound.org'da "Creative Commons 0" filtresiyle bulundu; yayından önce her sayfada lisansı tekrar doğrula.**

| Varlık | Kaynak (freesound) | Not |
|---|---|---|
| `Kahkaha_1` | mvVoiceActing, "Insane girl laughter" (368385) | |
| `Kahkaha_2` | Feveryfox, "Creepy woman laughter with echo" (779213) | 7 sn'ye kırpıldı |
| `Kahkaha_3` | thetwiggydancer, "LittleEvilLaugh" (350554) | |
| `Kahkaha_4` | Reitanna, "creepy distant laughter" (241523) | |
| `Kahkaha_5` | IENBA, "Creepy Girl Laugh" (652992) | 7 sn'ye kırpıldı |
| `Sus_Bagir` | Scottbezdelnik, "SHUT UP" (259232) | filtrelendi, sıkıştırıldı, limiter; **bağıran kız olup olmadığı kulakla doğrulanmalı** |
| `Sus_Patlama` | "Horror Hit Soundpack 1" (Bassy 5), önceki turdan | bas vuruş, +18 dB, limiter |

**Öneri:** "SHUT UP" için gerçek bir kayıt (kendin ya da bir ses sanatçısı) daha iyi olur; kodda yalnız `Sus_Bagir` dosyasını değiştirmek yeter. Windows TTS ile üretmedim (lisans belirsiz).

## 7. Kahkaha yankılı sürüm (07.11)
Kullanıcı kahkahayı beğenmedi, korku filmi tarzı yankılı istedi. `Kahkaha_1..5` aynı kaynak kliplerden (kiz_sesleri_08_11/isli) ffmpeg ile yeniden işlendi: yüksek geçiren 140 Hz, alçak geçiren 9 kHz, 6 tekrarlı yankı (60–820 ms) + uzun kuyruk (1,1/1,7 sn), -18 LUFS, mono 48 kHz; süreler 9–12 sn. Çıktı `kiz_sesleri_08_11/yankili/`, eski uasset'ler `eski_uasset/` (geri almak için `Content/Audio/Kiz`'e kopyala). Komut satırı içe aktarmada "Decoder BINKA not found" ensure'ü zararsız. Kulakla doğrulanmadı; fazla yankılıysa aecho katsayılarını düşürüp yeniden aktar.
