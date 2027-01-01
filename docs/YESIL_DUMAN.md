# Yeşil Duman (görsel efekt)

Koyu, kirli yeşil duman. Yalnızca görüntü: oyun mantığına, ağ eşitlemesine ve RPC'lere dokunmaz. Efekt yerelde görünür, replike edilmez.

## Çalıştırma
- **Serbest mod:** oyunda konsol `mahzen.YesilDuman [Boyut] [Sure]` — oyuncunun bakış yönünün 200 cm önünde, zemine oturtularak başlatır. Süre dolunca aktör kendini siler.
- **Oda modu (lanet):** `LanetSistemi` bir oda mühürlenince (ya da `mahzen.LanetTest <oda adı>`) buhurdanın içinden aktörü başlatır. Duman odayı doldurur ve oda lanetli kaldığı sürece durur.
- Sahneye `YesilDuman` aktörü elle de yerleştirilebilir (Sure, Boyut, Parlama, RuzgarYonu).

## Oda modu etiketleri
Başlık (UPROPERTY) eklemeden yapılandırma için aktör `Tags` kullanılır:
`OdaYaricap:<cm>`, `OdaZemin:<Z>`, `OdaTavan:<Z>`, `OdaKutu:<minx,miny,minz,maxx,maxy,maxz>`, `OdaKapi:<x,y,z>`.

## Ayarlar
| Ayar | Varsayılan | Açıklama |
|---|---|---|
| Sure | 27 sn | Serbest modda toplam süre |
| Boyut | 1.0 | Küçük odalar için 0.6–0.7 |
| Parlama | 0.3 (oda modunda 1.1) | Kendi ışığı; sahne pozlaması çok düşük olduğu için gerekli |
| RuzgarYonu | (0,1,0) | Hafif yan rüzgar yönü |

## Yapı
- `Source/MyProject2/YesilDuman.h/.cpp`: CPU sprite sistemi (ISM, kameraya dönük düzlemler). Serbest modda 520, oda modunda 900 parçacık (düşük efekt kalitesinde 260).
- **Oda modu varsayılanı (basit kuvvet modeli):** Parçacıklar yalnızca buhurdandan doğar. Her parçacığın kendi hedef mesafesi vardır: kaynaktan oda kutusunun kenarına kadar olan mesafe içinde alan-düzgün rastgele. Parçacık oraya varınca dışa itme sıfırlanır, böylece dağılım düzgün olur ve duvarda yığılma olmaz. Orta yüksekliğe çekim ve tavan sınırı vardır. Oda büyüklüğü (`OdaYaricap`, 350 cm'den 3 katına kadar) parçacık sayısını, ömrü, bulut boyutunu ve doğum hızını ölçekler (Salon ≈ 1150 parçacık).
- **Kapı davranışı (oda modu):** Odanın kapıları `GerekliMuhurAdi` = "<oda> mührü" ile bulunur ve her 0,3 sn'de `bAcik` okunur. Kapı **açıkken** duman eşikten dışarı taşar. Kapı **kapalıyken** odanın kutusunun (140 cm paylı) dışına çıkan duman 1 sn'de erir, ve kamera odanın dışındaysa duman hiç çizilmez (odanın içi dışarıdan görünmez). Hata ayıklama: `mahzen.Duman.KapiZorla 0|1|-1` (kapalı / açık / otomatik).
- **Eşik ipucu (LanetSistemi):** Kapı kapanınca içerisi görünmez; bu yüzden mühürlü (ya da zorla lanetlenen) odanın kapısının dışında, zeminde soluk yeşil bir nokta ışığı çıkar (`mahzen.Lanet.EsikIsik`, varsayılan 600 candela). Işık `LanetEsik` etiketiyle `IsikButcesi` oda elemesinden muaf tutulur (yoksa ışık sessizce kapatılır) ve mobilitesi kayıttan önce Movable yapılır (APointLight varsayılanı statik).
- **Akışkan ızgarası (deneysel, `mahzen.Duman.Izgara 1` ile açılır, varsayılan kapalı):** dar alanda kalabildiği için varsayılan değil.
- Izgara ayrıntısı: oda kutusu + 320 cm kenar boşluğu, ~45 cm hücre. Stable Fluids: gaz genleşmesi (yoğunluk gradyanı), buhurdandan dönen jet, basınç izdüşümü, sönüm. Duvar/mobilya/kapı hücreleri katıdır. Kapı çevresi 0,4 sn'de bir yeniden taranır, kapı açılınca koridora akış olur. Oyuncu hareket ederken dumanı iter. Parçacıklar bu hız alanını izler.
- **Tek kaynak, tüm odayı doldurma:** Parçacıklar yalnızca buhurdanın deliklerinden doğar. Odayı doldurmak için yoğunluktan uzun menzilli bir potansiyel çözülür ((∇²−α²)Phi = yoğunluk − ortalama, kaynağa bağlı serbest hücrelerde Gauss-Seidel, katı hücrelerde Neumann) ve parçacıklar `Gen()` ile yoğun yerden seyrek yere itilir. Ortalama çıkarıldığı için yoğunluk eşitlenince kuvvet sıfırlanır (çıkarılmazsa duman duvarlarda yığılır). Kuvvet: `mahzen.Duman.Genlesme` (varsayılan 2.5).
- Çarpışma çizgi izlemeyle yapılır; oda modunda her karede parçacıkların yarısı taranır.
- Tanı: oda modunda ~3 sn'de bir log'a `YesilDuman tani` satırı (4x4 parçacık dağılımı) yazılır.
- **Materyal** `Content` içinde olduğu için commit'e girmez. Yeniden üretmek için editörde: `exec(open('Tools/YesilDuman/materyal_kur.py').read())` → `/Game/Lanet/M_YesilDuman`. Doku: `Realistic_Starter_VFX_Pack_Vol2/Textures/T_Smoke_A` (8x8 flipbook). Renkler (doğrusal): Koyu (0.008, 0.022, 0.010), Ana (0.080, 0.220, 0.060), Açık (0.180, 0.270, 0.160).

## Live Coding uyarısı
`FOdaAyar` ve `FAkis` global haritalarda tutulur. Bu yapıların alanlarını Live Coding ile değiştirmek **editörü çökertir** (eski boyutlu kayıtlar yeni koda okunur). Yapı değişirse editörü yeniden başlat ya da tam derleme yap.

## Durum / bilinenler
- Oyunda doğrulanan: tek kaynaktan çıkan duman hem 500x500 cm çocuk odasını hem 450x1500 cm Salon'u doldurur (4x4 sayımda tüm hücreler dolu: çocuk odası 9-50, Salon 27-95 parçacık; Salon'un iki ucundan ve çocuk odasının köşesinden bakınca oda baştan sona dolu). Kapı aralığından oda içi duman görünüyor, kirli koyu yeşil renk.
- Doğrulanmayan: koridora sızma (sahne karanlık, ayırt edilemedi), oyuncunun dumanı itmesi, fener ışığıyla parlaması, FPS etkisi, odanın her köşesine ulaşma (yalnız ızgara serbest hücre sayısı ve iki kamera açısı).
- Test kolaylığı: `mahzen.Lanet.AcilisTesti` varsayılan 1 (çocuk odasına ışınlar, kapıları açar). Yayından önce 0 yapılmalı.
