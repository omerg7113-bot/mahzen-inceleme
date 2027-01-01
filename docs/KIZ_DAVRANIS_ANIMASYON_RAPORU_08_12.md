# Kızın davranışı ve animasyonu nasıl kodlanmış — 08.12.2026

Kaynaklar: `kızyurume` Blueprint olay grafı (674 düğüm, tamamı okundu), `KizAnimInstance.cpp`, `KizHedefSecici.h/.cpp`,
`KizAnahtarFirlatma.cpp/.h`, `MyCharacter.cpp` (C++ ana sınıf). `KizSesSistemi.cpp` ve `HalusinasyonKiz.cpp` ayrıntılı incelenmedi.
Not: Blueprint dökümünde değişkenlerin varsayılan değerleri yok (HareketAraligi, DevriyeHizi, TetikVarmaMesafesi vb.).

## 1. Katmanlar
| Katman | Dosya | Görevi |
|---|---|---|
| Beyin (karar, yürüme) | `kızyurume` BP (EventGraph) | Mod geri sayımı, hedef seçme, MoveToLocation, ölüm kontrolü |
| Hedef seçici | `UKizHedefSecici` (C++ bileşen) | Olay/ses/fener adaylarını puanlar, "en iyi adayı" BP'ye verir; görüş ve hedef oyuncu |
| Ana sınıf | `AMyCharacter` (C++) | Jumpscare, hayalet görünürlüğü, ışık, Agresif hız koruma, (08.12) dönüş/sıkışma yamaları |
| Olay animasyonları | `UKizAnahtarFirlatma` (C++ bileşen) | Anahtar fırlatma, kapıya vurma; aşamalı durum makinesi |
| Animasyon | `UKizAnimInstance` (C++, grafiksiz) | Bekle/yürü/koş karışımı, olay slotları, bakış, jumpscare kafa |
| Ses | `KizSesSistemi` | (incelenmedi) |

## 2. Beyin: kızyurume Blueprint

**Başlangıç:** BeginPlay'de kız 5 sn gizli ve çarpışmasız bekler, sonra ayarlar kopyalanır, `kalansure` rastgele (45–60 sn) kurulur,
mod seçilir (`ModHesaplaBP`). Graf sonunda bir `SetActorHiddenInGame(true)` daha var; görünürlüğü Tick'teki hayalet mantığı yönetiyor.

**Tick (her kare):** (a) `HareketAkumulator` HareketAraligi'na ulaşınca `HareketBP` çağrılır (zorlukla 0,5×–1,5× ölçeklenir),
(b) Agresif/Takipçi modda `OlumKontrolBP` her karede koşar, (c) adım sesi aralığı oyuncuya MESAFEDEN türetilir (0,25–1,4 sn), hızdan değil,
(d) uğultu sesi mesafeye göre.

**Mod sistemi:** Hayalet / Takipçi / Agresif. `SayacDongusu` saniyede bir `kalansure` düşürür; ≤5 sn uyarı, ≤0 geçiş.
`ModHesaplaBP` kümülatif denge ağırlıklarıyla seçer (oranlar zorluğa göre). Geçişte TakipHizi: Agresif 240, diğerleri 200.
Mod → hedef seçici: Hayalet (dinlemez), Takipçi (dinler, kendi katı), Agresif (dinler, katlar arası).

**HareketBP akışı:** sıkışma kontrolü → (Agresif/Takipçi) hedef seçiciden en iyi aday → görüş kontrolü (koni + LineTrace) →
görmüyorsa "köşe tahmini" (oyuncu hızı yönünde TahminMesafesi) → yol doğrulama (`FindPathToLocationSynchronously`, ilerleme izleme,
takılırsa en yakın kapıya odaklanma) → `MoveToLocation`. Yalnız 2 MoveTo: kovalama (kabul yarıçapı Agresif 60 / diğer 200,
hedef 50 cm'den fazla kayarsa yeniden verilir) ve Hayalet dolaşma (rastgele erişilebilir nokta).

**Ölüm:** mesafe ≤ OlumMesafesiBP + arada engel yok + oyuncu kızı görüş konisinde + kız yüzü görünüyor → jumpscare.

**Dönüş/animasyon:** grafta rotasyon, focus veya animasyon düğümü YOK. Dönüş tamamen CharacterMovement ayarlarına
(editörden okunan: kontrolcü yönelimi AÇIK, orient-to-movement KAPALI, 250°/sn) ve yol takibine bağlıydı.

## 3. Animasyon: KizAnimInstance
Hiç AnimGraph yok; pose C++ proxy'sinde elle üretiliyor (`FKizAnimProxy::Evaluate`).
1. **Hareket:** bekleme + yürüme + koşma sekanslarının ağırlıklı karışımı. Hız, KONUM FARKINDAN hesaplanır (12 Hz yumuşatma).
   Yürüme ağırlığı 12→55 cm/sn, koşma 240→330 cm/sn arası S-eğrisi. Ayakların kaymaması için faz = gidilen yol / döngü yolu
   (yürüme 150, koşma 380 cm/sn referans).
   → Animasyonlar YALNIZ İLERİ yürüyüş; yön bilgisi yok. Gövde hız yönüne bakmazsa kız yan/geri kayar.
2. **Olay slotları:** iki slot çapraz geçiş (giriş 0,22 sn, çıkış 0,30 sn); `OlayAyarla(anim, zaman)` ile dışarıdan zamanla sürülür.
3. **Hemşire duruş düzeltmesi:** üst kollar 12° içe, kafa −23° aşağı (olay baskınken azalır).
4. **Bakış (boyun/baş):** A) hareket yönü, B) köşeye yaklaşırken yeni yön, C) yakındaki oyuncuya 0,9 sn bakış, D) canlı salınım.
   Dört kemiğe pay edilir (spine_05, neck_01/02, head).
5. **Jumpscare kafa:** doğrudan yaw/pitch/roll veya özel sekans, yalnız omurga üstü kemiklere.
Mesh seçimine göre (ZombieFemale/hemşire → `N_Kiz_*`, değilse `Kiz_*`) sekanslar yüklenir.

## 4. Hedef seçici (UKizHedefSecici)
Olay türleri: eşya, kapı, mühür, fener. Aday puanı = "etkin mesafe" = yol / (tür × pil × fener × grup çarpanı); küçük olan kazanır.
Kural: görüşe kimse girmedikçe seçilen olaya mutlaka gidilir; fener ışığı kıza değerse dönüp bakar (dönüş hızı `FenerDonmeHiziDerece` ayarında) ve
bitince eski olaya döner; aynı oyuncunun boşuna tepkileri "alışma" ile azalır. Çok oyunculuda hedef oyuncu görüş/mesafe/pil ile seçilir,
iz sürme 6 sn. Duyma menzili haritaya ölçekli (1 pano metresi = 75 cm yol).

## 5. Anahtar fırlatma / kapıya vurma (UKizAnahtarFirlatma)
Durum makinesi: Donus → YerdenAlma → Hedefe → Firlatma; kapı: KapiYaklas → KapiVur. Animasyon zamanı KODLA sürülür
(kızın BP'si oynatma hızını ezdiği için). Sunucuda mantık, `Asama` replike. Kız dururken CMC kapatılır. 08.12: `FirlatmaHizi=2`
(animasyon ve bırakma anı 2× hızlı).

## 6. Hata kaynakları (bulunan) ve yapılan düzeltmeler
| # | Sorun | Etki | Düzeltme (08.12, MyCharacter::Tick) |
|---|---|---|---|
| 1 | Gövde kontrolcü yönelimiyle 250°/sn döner, animasyon yalnız ileri | Keskin dönüşte yan/geri kayma | Yönelim hareket yönüne bağlandı, 600°/sn, ayrışınca hız kısılır (`mahzen.KizDonusDuzelt`) |
| 2 | Sıkışma çözücü: 8 kontrolde <20 cm hareket → ±35 cm rastgele kaydırma. Hedefe varıp bekleyen kız da "sıkışık" sayılıyor | Ani yan/geri sıçrama, "rastgele hareket" | Sayaç 5'te sabitlenir (`mahzen.KizBpYama`) |
| 3 | `Duraklatildi` iken BP yalnız CMC hızını sıfırlıyor, yol takibi girdi vermeye devam ediyor | Dur-kalk titremesi | Duraklamada yol takibi iptal edilir |
| 4 | Duraklamadayken mod Hayalet'e geçerse bayrak sonsuza dek true (hız 150, adım sesi ve sıkışma kontrolü kapalı) | Kız yavaş/tuhaf kalıyor | Hayalet'te 3 sn sonra bayrak çözülür |
| 5 | Mod geçişinde yalnız StopMovementImmediately; TetikVar/GezintiHedefi/yol isteği sıfırlanmıyor | Eski hedefe yönelik hareket yeni modda sürebilir | **Yapılmadı** |
| 6 | Kovalama MoveTo'su oyuncu hareket ederken her aralıkta (50 cm+) yeniden veriliyor | Sürekli yeniden planlama | **Yapılmadı** (gözlem gerek) |
| 7 | `Hit` olayında kapı her çarpma karesinde "Kapıyı Kullan" tetikleyebilir (throttle bağlı değil) | Kapı açma/kapama çırpınması | **Yapılmadı** |
| 8 | Adım sesi hıza değil mesafeye bağlı | Ses/yürüyüş uyumsuz | **Yapılmadı** |
| 9 | OlumKontrolBP her karede LineTrace | Performans | **Yapılmadı** |
| 10 | CF_147-149 (hız/YuruyusReferansHizi oranı) hesaplanıp kullanılmıyor | Ölü kod | **Yapılmadı** |

Oyunda DENENMEDİ; denemek için kızı görerek: keskin dönüşte kayma, hedefe varınca bekleme, Hayalet modda dolaşma.
Kapatma: `mahzen.KizDonusDuzelt 0`, `mahzen.KizBpYama 0`.

## 7. Kayıt kanıtı (08.12 00:38 kaydı, 10 dk, 30 fps) — kızın göründüğü bölümler
Kız yalnız şu aralıklarda görünüyor (bebek hariç): ≈292–296 sn (koridor), ≈329–350 sn (merdiven boşluğu), ≈620–623 sn (Depo kapısı, ölüm).
Hareket bölümleri 10 kare/sn ile tek tek incelendi (293.0–295.5 sn, 347.5–350 sn, 619.5–622 sn).
- **293.5–295 sn (koridor):** Kız oyuncunun yanından belirir, sonra koridorda UZAKLAŞIRKEN gövdesi önce kameraya dönük (göğüs rozeti görünüyor),
  ≈0,8 sn içinde profil, sonra sırtını döner. Yani hareket yönü ile gövde yönü ≈180° ayrışıyor: önce GERİ geri, sonra profilde YAN yan yürüyor.
  Süre 250°/sn dönüş hızıyla (180° ≈ 0,72 sn) birebir uyuşuyor. Animasyon yalnız ileri yürüyüş olduğu için ayaklar "normal yürüyor" gibi görünüp kayma hissi veriyor.
  Sebep: yön tersine dönünce (yeni gezinti/tetik hedefi arkada) gövde kontrolcü yönelimiyle yavaş dönerken CMC ivmesi anında yeni yöne gidiyor (ivme 2048).
- **329–350 sn (merdiven):** Kız aşağıda korkuluk yanında ≥8 sn hareketsiz bekliyor (bekleme animasyonu, hafif salınım), sonra sırtı dönük düzgün yürüyüp çıkıyor
  (347.5–350 sn karelerinde geri/yan kayma YOK). Bekleme: BP duraklama (`Duraklatildi`) veya hedefe varış sonrası bekleme ile uyumlu.
- **620–623 sn:** Oyuncu kapıya/yere bakarken kız ekran dışından yanına gelip duruyor ve saldırıyor; yaklaşma görünmüyor (kamera başka yöne bakıyor).
Doğrulanmayan: "takılma" (dur-kalk) bu kayıtta net görülmedi; sıkışma sıçraması (±35 cm) kayıtta ayırt edilemedi. 08.12 yamaları (bkz. §6) bu kayıttan SONRA yapıldı.
