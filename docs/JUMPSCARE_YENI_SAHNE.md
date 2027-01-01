# Yeni jumpscare sahnesi (29.11)

Kızın modeline, dokularına ve seslerine dokunulmadı. Değişen: kamera duruşu, baş/çene hareketi, zamanlama, ekran efektleri.

## Zincir
`JumpscareBaslat` → `JumpscareYerelSec` → `FlasYerelBaslat` → her kare `FlasGuncelle` → (`bYeniSahne` açıkken) `YeniSahneGuncelle` → `OlumEkraniGoster` (test döngüsünde `YerelYenidenDog`).
Yeni sistem, RPC ya da replication imzası eklenmedi; yalnız yakalanan oyuncunun yerel ekranında çalışır (kurban `IsLocallyControlled` iken). Eski flaş zinciri `bYeniSahne=False` ile aynen geri gelir.

## Zaman çizelgesi (hepsi ayarlı)
| sn | olay |
|---|---|
| öncesi 0.15 | tam sessizlik (tüm ses kısılır, kız yok) |
| 0.0–0.45 | GELİŞ: kız 220 cm'den kameraya hızlanarak atılır (ışık uzaktan da göstersin diye otomatik güçlenir); çığlık + bas + tiz tını başlar |
| 0.45 | kız kameraya vardı: tek sert çarpma |
| 0.45–2.5 | yüz yüze: baş her 0.1–0.2 sn'de ani poz değiştirir, üstüne sürekli savrulma (Devour tarzı), ağız açık |
| 2.5 | sert siyah kesme, tüm ses bir anda kesilir |
| +0.6 | siyah ekran, sonra mevcut akış (ölüm ekranı) |

## Video ölçüsü (varsayılan, bVideoOlcusu=True)
Devour kısa videosunun 29 kare/sn karelerinden: gözler arası ekran yüksekliğinin ~%21'i (video dikey kırpık olduğundan oran YÜKSEKLİĞE göre; hemşirede ~36 cm), gözler yukarıdan ~%55, ~3.6 Hz sürekli savrulma: yan salınım ±%17 (yükseklik), yaw ±50°, roll ~±22° (+12° ikinci harmonik), pitch ±8°; geliş başında kafa -75° yatık alttan yükselir. Her yarım döngüde genlik ±%20 değişir. Arka plan için kızın etrafında içten siyah küre (`bKaranlikKure`). `bVideoOlcusu=False`: aşağıdaki genişlik-oranı ve rastgele poz sistemi.

## Kadraj (bVideoOlcusu=False)
- Yüz genişliği = ekran genişliğinin `YuzGenislikOrani` (1.05: ekranı taşar, kameraya çok yakın) kadarı; mesafe, kamera görüş açısı ve `YuzGenislikCm` (13) üzerinden hesaplanır.
- Gözler ekranın yukarıdan %32'sinde (`GozYuksekligiOrani`); alın kırpılır, çene alta taşar.
- Yüz merkezi pozdan pozda en çok %12 (`YuzYanKaymaOrani`) kayar. Yüz kameraya bakar.
- Kamera oyuncunun gözünde sabit; bakış/hareket girdisi kilitli (mevcut `bBakisiKilitle`).

## Baş pozları
Düz, sola yatık (30–45°), sağa yatık (30–45°), profil (yaw 70–85°), ara sıra aşırı yatık (80–90°). Aynı poz art arda gelmez, sıra rastgele; her geçişte kafa %5–10 öne/arkaya gider; geçişte kısa hareket bulanıklığı. Pozlar kafa kemiğinden okunan yüz merkezi/yönüne göre kamera ekseninde uygulanır.

## Geliş ve sallanma
`GelisSn`, `GelisMesafeCm`, `GelisEgrisi`, `GelisIsikCarpani`, `bVurusVarista` ile atılış; `SallamaYaw/Roll/Pitch/Hz` (20°/14°/8°, 7.5 Hz) ile pozların üstüne binen sürekli kafa savrulması. Fotosensitivitede açılar yarıya iner.

## Ağız
`JawOpen` morph'u 1.0; saniyede ~2.5 kez 0.70'e kadar kapanıp açılır (asla tam kapanmaz), 16 Hz çok hafif titreme. Başka yüz morph'u (diş/dil/göz) sürülmez.

## Efekt
Vinyet 0.9, renk kayması 1.5, çok hafif kamera titremesi (0.12°). Yüz ışığı (`FlasYuzIsigi`) açık, çevre ışıkları kapalı: arka plan siyah.

## Erişilebilirlik
`JsSarsintiCarpani` titremeyi, `JsSesSeviyesi` tüm ses seviyelerini çarpar. Fotosensitivite açıkken (`FlasAzalt`) poz aralığı ×2.5 uzar, dönme açıları ×0.5 olur, bulanıklık yarıya iner.

## Ayarların yeri
Hepsi `Config/DefaultGame.ini` → `[/Script/MyProject2.MahzenJumpscareAyar]` (editörde Project Settings > Game > "Mahzen Jumpscare"). Açıklamalar: `Source/MyProject2/MahzenJumpscareAyar.h`.
Yüz-kemik ölçüleri (yüz merkezi/yönü, baş kemiği yerel uzayı): `MyCharacter` içinde `FlasYuzYerel*`.

## Test
`mahzen.test.baslat` ile oyuna girince döngü modu (`mahzen.JumpscareDongu 1`, `mahzen.JumpscareDonguAra 2`) jumpscare'i sürekli tekrarlar. Döngü ayarı geçici olarak `DefaultEngine.ini` içinde; commit'e girmez.

## Ölçüm (PIE, iki örnek, video modu)
Kameraya 38.8 / 35.6 cm; gözler arası ekran yüksekliğinin %19.7 / %21.5'i; gözler yukarıdan %52 / %58; yan salınım %6 / -%18; yaw -34° / 59°; çene 0.70 / 1.00; siyah küre var.

## Son durum (29.11, 02:4x) — görüntü olarak doğrulanmadı
Varsayılan: bVideoOlcusu=False, yüz genişliği %102, FOV 90, geliş 0.2 sn, poz aralığı 0.08–0.15 sn (yatık 35–50°, profil 60–80°, her 4–5 pozda aşırı 80–90°), sahne 2.6 sn, siyah 0.6 sn, sessizlikte oyun zamanı durur, hata ayıklama yazıları sahnede kapalı, arka plan için içten unlit siyah küre, yüz ışığı kameraya bağlı yönlü ışık (kanal 1, hafif yukarıdan, gölgeli).
Test yardımcıları: `mahzen.JsSahneSabit <sn>` sahneyi o ana kilitler (-1 = normal), `mahzen.JsYuzIsikSiddeti` / `mahzen.JsYuzIsikEgim`.
Açık nokta: arka plan karanlığı ve yüz ışığı oyunda ekran görüntüsüyle doğrulanmadı (önceki nokta ışıklı sürümde HighResShot siyah çıktı; yönlü ışığa geçildi, tekrar görülmedi). Arka plan ışığı konusu kullanıcı kararıyla şimdilik bırakıldı.

## Güncelleme: video koreografisi + tek yavaş süpürme (29.11)
Video kare kare incelendi (19 kare, 0.64 sn): karşıdan → sağ kenara süpürme (yüz sola döner) → ortaya dönüş (saç yüzü kapatır) → sola kayma (yaw -35..-65°, roll -45°, profil) → geri süpürme → karşıdan. İz `MyCharacter.cpp` içinde `GYsKareler` tablosu (U,V,S,Roll,Yaw,Jaw), `bVideoHareketi=True` ile oynar (`VideoHizCarpani`).
Varsayılan hareket ŞİMDİ: `bTekSupurme=True` — yüz kameraya 20 cm (`MesafeCm`), sahne boyunca yavaşça sağdan sola bir kez (`SupurmeSn` 2.2, `SupurmeYanOrani` ±%25 ekran genişliği, `SupurmeYaw` 35°, `SupurmeRoll` 8°, çok hafif titreme). Ağız hep ~%95 açık.

### Düzeltme (aynı gün): kafa yerinde sabit, tek yavaş DÖNÜŞ
Yan kayma kaldırıldı (`SupurmeYanOrani=0`): kafa yerinde durur, sahne boyunca (`SupurmeSn` 2.3) sağdan sola toplam 150° döner (`SupurmeAciDerece`: başta -75° sağa bakış, sonda +75° sola bakış), roll 0, çok hafif titreme. Fotosensitivitede açı yarıya iner.

## Elle, görerek ayarlama: Jumpscare Önizleme aktörü + eğriler
Haritada (1850, 2090, 520) `JumpscareOnizleme` aktörü var (Place Actors > "Jumpscare Onizleme" ile yenisi eklenir). Kamerası = yakalanan oyuncunun gözü, hemşire önünde durur, ağız (JawOpen) dahil.
- Details > **Onizleme Zamani**: kaydırıcı, sahneyi saniye saniye gezer (0 = uzak, GelisSn'de kameraya varır). **Oynat**: kendiliğinden döner.
- Hareket üç eğri asset'inde (`Content/Jumpscare/Egriler`): **CV_Donus** (X yaw°, Y roll°, Z pitch°; + yaw = yüz izleyicinin soluna), **CV_Konum** (X yan cm, Y dikey cm, Z mesafe oranı), **CF_Cene** (0-1). Çift tıkla, Curve Editor'da tuş ekle/sürükle; önizleme anında güncellenir. Zaman = kız kameraya vardıktan sonraki saniye.
- Aynı eğriler oyunda kullanılır (`bEgrilerKullan=True`, yollar `DonusEgrisi/KonumEgrisi/CeneEgrisi`). Eğri yoksa Supurme/Video ayarlarına düşer.
- Varsayılana dön: aktörde Details > Egriler > **Varsayilan Anahtarlari Yaz** (tuşlar silinir).
- Kamerayı yüz yüze görmek: aktörü seç, viewport'ta sağ tık > Pilot.
