# Yeşil Sis (AYesilSis) — 16.12

Yukarıdan sarkan yoğun limon yeşili sis, seyrelip zeminde **kalıcı** duran ince sis. Yalnız görüntü efekti:
replikasyon yok, RPC yok, kayıt sistemine ve oyun mantığına dokunmaz; her makinede yerelde çizilir.
Dosyalar: `Source/MyProject2/YesilSis.h`, `YesilSis.cpp`. Materyal: `/Game/Lanet/M_YesilDuman` (ortak, prosedürel ipliksi duman).

## Nasıl çalıştırılır
- **Sahneye yerleştir:** Content Browser / Place Actors'ta `YesilSis` arat, zemine sürükle (konum = zemin noktası).
  `Başlangıçta Açık` işaretliyse oyun başlar başlamaz **kalıcı hâlde** başlar (giriş animasyonu oynamaz).
- **Konsolla dene (oyun içinde):**
  - `mahzen.SisBaslat` — oyuncunun 2 m önünde giriş animasyonuyla başlatır (sahnede varsa onu taşır).
  - `mahzen.SisTemizle [sn]` — 3-5 sn'de (varsayılan 4) şeffaflaşıp kapatır. **Kalıcı hâli kaldırmanın tek yolu budur.**
  - `mahzen.SisDurum` — zaman, yoğunluk, aktif/havuz parçacık sayısını yazar.

## Zaman akışı (Geliş Süresi = 16 sn)
| Süre | Olay |
|---|---|
| 0-2 sn | neredeyse hiçbir şey, çok hafif kıpırtı |
| 2-4 sn | tavandan ilk kalın kütle sarkar |
| 4-8 sn | en yoğun ve en parlak an |
| 8-12 sn | sis aşağı çöker, ipliksi/kıvrımlı |
| 12-16 sn | yoğunluk hızla düşer, zemine çöker |
| 16 sn + | **kalıcı hâl**: zirvenin ~%15'i, bel hizasına (~105 cm) kadar ince sönük sis, yavaşça kıpırdar |

Kalıcı hâl kendiliğinden bitmez; yalnız `mahzen.SisTemizle` kapatır. Oyuncu odadan çıkıp dönünce sis aynı yerdedir
(sis konumu actor'ün konumudur, zaman çizelgesi uzaktayken de akar).

## Actor ayarları (Details)
`Boyut` (1.0; yarıçap 320 cm × Boyut, yükseklik de orantılı), `Yoğunluk` (opaklık çarpanı), `Parlama` (kendi ışığı, varsayılan 0.5),
`Başlangıçta Açık` (varsayılan açık), `Geliş Süresi` (16 sn).

## Canlı konsol ayarları
- `mahzen.Sis.YakinMesafe` (200 cm): kameraya bundan yakın puflar kaybolur, oyuncunun önü ve HUD kapanmaz.
- `mahzen.Sis.GorusMesafe` (3200 cm): bundan uzaktaysa çizilmez, benzetim durur (zaman akar).
- `mahzen.Sis.SimMesafe` (1600 cm): bundan uzak **ve** ekranda yoksa benzetim durur; yaklaşınca kaldığı yerden devam eder.

## Performans
- Sabit havuz: yoğun fazda en çok **450**, kalıcı fazda ~**130** aktif parçacık; havuz hiç büyümez (bellek şişmez).
- Düşük efekt kalitesinde (Scalability `EffectsQuality <= 1`) sayılar yarıya iner (225 / 65).
- Dedicated server'da kapalıdır.

## Renkler (sRGB → doğrusal)
Çekirdek `#8CFF1A`, orta `#3FBF0F`, gölge `#0E4A08` (limon yeşili; önceki nane yeşili `SisRenk 2`'den farklı).

## Bilinen sınırlar
- Materyal `M_YesilDuman` aracı `Tools/YesilDuman/materyal_kur.py` ile üretilir; Content klasörü sürüm kontrolünde değildir.
- Oyun içi bir olaya bağlama (tetikleyici) yapılmadı; yalnız komut/sahne actor'ü ile çalışır. Ses yok.
