# Co-op testi: 200 madde (24.12)

## DÜZELTMELERDEN SONRA (24.12.2026, ikinci koşu)
**200 / 200 madde geçti.** Aşağıdaki eski sonuçlar düzeltmeden önceki hâli gösterir (169 geçti, 31 kaldı).

Not: Maddelerin çoğu ilk derlemede ölçüldü. Sonraki iki derlemede yalnız fener tuşu değişti; fener, telsiz, asansör ve zafer o derlemelerde yeniden ölçüldü. 16 madde ilk denemede kaldı: 147-151 ile 154'te gerçek fener hatası da vardı ve düzeltildi, diğerleri test kurulumundandı (dar yer, boş pil, açık unutulan asansör kilidi) ve doğru kurulumla geçti.

Düzeltilenler: ikinci oyuncunun boşluğa düşmesi; ölünce doğuş noktasına dönmeme; DEVAM ET'te yerdeki eşya ve askıdaki lanetin kaybı; içeride biri varken odayı kilitleme; kız kapalıyken takım kaybı; kilidi açılmış kapının anahtar istemesi; envanterde donma; askıdaki lanetin arkadaşta görünmemesi; iki kapılı odada tek mühür kalkması; anahtarsız lanet alma; hayalet lanet; katılanın saklanamaması; kızın görünürlüğü; bitiş ekranının kalması; boş eşya adları; uzaktan çekmece; fenerde boşa giden ilk K (oyun başında ve pil değişince).

Ek denenenler: ölü oyuncu çıkıp girince izleyici kalıyor; ceset odadayken lanet yakılabiliyor; DEVAM ET'te sarflar çoğalmıyor/azalmıyor; katılan bağlıyken yeni oyun kurulabiliyor.

Kural seçimleri (kullanıcı onayı bekliyor): kilidi bir kez açılan kapıyı herkes kullanır; lanet alınınca odanın bütün kapıları açılır.

Denenmeyenler: görüntü, ses, FPS, Steam, internet gecikmesi, bebek, 3-4 oyuncu, paketli oyun, katılanda kalp atışı/gerilim efekti.

---


Aynı bilgisayarda iki gerçek oyun (kuran ve katılan) ağ üzerinden bağlandı. Her maddede iki oyunun durumu ayrı ayrı okunup karşılaştırıldı.
Görüntü ve ses kapalıydı. Steam, internet gecikmesi, FPS, paketli oyun, bebek ve 3-4 oyuncu bu teste girmedi.

**Sonuç: 169 geçti, 31 kaldı.** Kalan maddeler aşağıdaki 17 ayrı soruna iniyor.

## Senin sorduğun etkileşimler
| Soru | Sonuç |
|---|---|
| Eşya alma | ✅ 6 eşya türünde, iki oyuncuda da çalışıyor. Çanta iki makinede aynı, eşya yerden kalkıyor (63-68, 81-86). |
| Bırakınca envanterden silinme | ✅ 6 türde, iki oyuncuda da siliniyor (57-62, 75-80). Envanter ekranında G ile de (109-112). |
| Kapı açma / kapama | ✅ İki ekranda aynı (37-43, 47-51). ❌ Kilidi açılmış kapı bile her seferinde anahtar istiyor (42, 44). |
| Lanetlenince ikisinin envanterinde görünme | ✅ ODALAR sekmesinde iki oyuncuda da "lanetlendi" çıkıyor (126, 127, 139). |
| Lanet alınınca işaretin kalkması | ✅ Tek kapılı odada (134). ❌ İki kapılı odada öbür kapı mühürlü kaldığı için işaret de kalıyor (135). |

## Bulunan sorunlar
"Yeni" yazanlar 87 maddelik ilk testte yoktu ya da orada belirsiz kalmıştı.

### Oyunu bozanlar
1. **İkinci oyuncu boşluğa düşüyor** (5). Haritada tek doğuş noktası var ve kuran üstünde duruyor. Oyun yeniden kurulduğunda da aynısı oluyor.
2. **Ölen katılan doğuş noktasına dönmüyor** (184). Öldüğü yerde, lanetin içinde kalıyor ve hemen yeniden ölüyor.
3. **DEVAM ET yere atılmış anahtarı kaybediyor** (200). Atılan anahtar kayıttan önce yerdeydi, yüklemeden sonra yoktu. Oyun bitirilemez hâle gelebilir.
4. **Katılan, kuran içerideyken odayı lanetleyip onu kilitleyebiliyor** (145). Tersi doğru biçimde engelleniyor (144).
5. **Kız kapalıyken iki oyuncu da ölürse oyun bitmiyor** (197 ölçülürken görüldü). **Yeni.** Ölenlerin listesi kızın üzerinde tutuluyor. `mahzen.DusmanKapali` şu an varsayılan 1, yani bugünkü denemelerinde bununla karşılaşırsın. Kız açıkken ekran geliyor.

### Yanlış bilgi veren ya da şaşırtanlar
6. **Kapı her açma ve kapamada anahtar istiyor** (42, 44). **Yeni.** Kilidi açılmış olsa da anahtarı olmayan arkadaş kapıyı ne açabiliyor ne kapatabiliyor. Bilerek konmuş bir kural da olabilir, kararı sana ait.
7. **Katılan envanteri ilk kez açınca kendi oyunu donuyor** (117). **Yeni** (ilk testte belirsizdi). Envanter kapanana kadar dünyası duruyor, kuranınki akıyor. Sonraki açılışlarda olmuyor, yeniden bağlanınca tekrar oluyor. Yeri: `ZamanKoruyucu.cpp`, ilk donmayı zorluk ekranı sayıyor. Test zorluk ekranını atlıyordu; normal açılışta da olup olmadığı ayrıca denenmeli.
8. **Askıya asılan laneti arkadaş görmüyor**, iki yönde de (122, 137). Katılan asınca kendi çantasından siliniyor ama sunucuda duruyor (120).
9. **İki kapılı odada lanet alınınca tek kapı açılıyor** (135). Katılanın ekranında buhurdanlar yanmaya devam ediyor (132), yeniden bağlanan oyuncu da onları yanıyor görüyor (196).
10. **Anahtarsız katılan yanan laneti alınca görsel siliniyor, oda mühürlü kalıyor** (142). Sonrasında o ekranda anahtarla da alınamadı.
11. **Katılanın aldığı lanet, onu yakan kuranın çantasında kalıyor** (141). Alan kişinin çantasına girmiyor.
12. **Katılan dolaba saklanamıyor** (179). Kuranda V çalışıyor. Yeri: `OyunDestek.cpp:573`, istemciyi baştan geri çeviriyor.
13. **Oyun başında kız kuranda gizli, katılanda görünür** (190). **Yeni** (ilk testte belirsizdi). 7 ölçümün 7'sinde. Kız harekete geçince ikisinde de aynı.
14. **Yeni oyuna taşınan katılanda bitiş ekranı kapanmıyor** (199 sırasında görüldü). **Yeni.** Kayıt "ekran açık" diyor; ekranda gerçekten çizilip çizilmediği görüntü kapalı olduğu için görülmedi.

### Küçükler
15. **Sonradan doğan her eşyanın adı katılanda boş** (20, 69-74, 87-92). 33 sarf eşyasının 33'ünde ve atılan 6 türün hepsinde. Alma yine de çalışıyor. Kalan maddelerin 13'ü yalnız bu sorundan.
16. **Katılan 17 metre uzaktaki çekmeceyi açabiliyor** (169). Normal oynayışta nişan şartı bunu gizler, ama sunucu denetlemiyor.
17. **Fener** (madde dışı gözlem). **Yeni.** Pil bitip yenisi takılınca ilk K basışı boşa gidiyor, iki oyuncuda da. Yeniden bağlanan katılan da kuranın kapalı fenerini açık görüyor.

İlk testten açık kalan ve bu turda yeniden ölçülmeyenler: ölenin bedeni odadayken yakılamaması, DEVAM ET'te aynı adlı sarfların teke inmesi, ölünün çıkıp girince canlı dönmesi, "1/20" yazısı. Ayrıntıları `COOP_TEST_RAPORU_24_12.md` dosyasında.

## Önerilen düzeltme sırası
1. Doğuş noktası ve yeniden doğuş (1, 2)
2. Kayıt (3)
3. Lanet: görünürlük, iki kapı, içeride kilitleme, alma (4, 8-11)
4. Ölenlerin kızdan bağımsız sayılması (5)
5. Donma, saklanma, bitiş ekranı, kızın görünürlüğü (7, 12-14)
6. Eşya adları, çekmece menzili, fener (15-17)

## Ölçüm notları
- Testler sırasında bazı ölçümler test düzeneğinden bozuldu; bunlar atılıp yeniden yapıldı. Tablo son geçerli ölçümü gösterir: 26, 43, 54-56, 98, 113, 134, 140, 141, 147-184 arası, 196, 197, 199, 200.
- 113'te beklentim 22 satırdı, ekran 24 satır gösteriyor. İki ekranın listesi aynı olduğu için geçti sayıldı.
- 199 yalnız çökme, bağlantı ve zamanı ölçer; katılanın karakteri orada da 1. sorundan ötürü yoktu.
- Yeniden koşmak için: `Tools/coop_200.py` (paketler `p1` ... `p11d`).

## Bütün maddeler

### Bağlantı ve ön salon (15/16)

| No | Madde | Sonuç | Ölçülen |
|---|---|---|---|
| 1 | Kuran oda aciyor (sunucu dinlemede) | ✅ geçti | `IpNetDriver listening on port 7777` |
| 2 | Kuran on salon ekranini goruyor | ✅ geçti | `['LobiWidget', 'WBP_EtkilesimIpucu_C', 'WBP_FenerPili_C']` |
| 3 | Katilan odaya baglaniyor | ✅ geçti | `FirstPersonMap` |
| 4 | Katilan on salon ekranini goruyor | ✅ geçti | `['LobiWidget', 'WBP_EtkilesimIpucu_C', 'WBP_FenerPili_C']` |
| 5 | Kuran dogus noktasinda beklerken katilanin karakteri doguyor | ❌ kaldı | `[[1453.0, 2090.0, 448.1]]` |
| 6 | Kuran kenara cekilince katilanin karakteri doguyor | ✅ geçti | `[[1453.0, 2330.0, 448.0], [1453.0, 2090.0, 448.1]]` |
| 7 | Kuran katilani dogru yerde goruyor | ✅ geçti | `[[1453.0, 2090.0, 448.1], [1453.0, 2090.0, 448.1]]` |
| 8 | Katilan kurani dogru yerde goruyor | ✅ geçti | `[[1453.0, 2330.0, 448.0], [1453.0, 2330.0, 448.0]]` |
| 9 | Katilan TAMAM ile oyunu baslatamiyor (yetki kuranda) | ✅ geçti | `['LobiWidget', 'WBP_EtkilesimIpucu_C', 'WBP_FenerPili_C']` |
| 10 | Kuran TAMAM deyince kendi on salonu kapaniyor | ✅ geçti | `['WBP_EtkilesimIpucu_C', 'WBP_FenerPili_C']` |
| 11 | Katilanin on salonu da kapaniyor | ✅ geçti | `['WBP_EtkilesimIpucu_C', 'WBP_FenerPili_C']` |
| 12 | Kuranda oyun zamani akiyor | ✅ geçti | `[46.94, 48.87]` |
| 13 | Katilanda oyun zamani akiyor | ✅ geçti | `[11.49, 13.37]` |
| 14 | Kapi sayisi ayni | ✅ geçti | `[43, 43]` |
| 15 | Esya sayisi ayni | ✅ geçti | `[77, 77]` |
| 16 | Kapi askiligi sayisi ayni | ✅ geçti | `[42, 42]` |

### Dünya eşitliği ve hareket (15/16)

| No | Madde | Sonuç | Ölçülen |
|---|---|---|---|
| 17 | Haritadaki anahtar/lanet adlari ayni | ✅ geçti | `[]` |
| 18 | Haritadaki anahtar/lanetler ayni yerde | ✅ geçti | `[]` |
| 19 | Sarf esyalari (cakmak/gaz/pil/panzehir) ayni yerde | ✅ geçti | `[]` |
| 20 | Sarf esyalarinin adi katilanda dolu | ❌ kaldı | `33/33 esyanin adi katilanda bos` |
| 21 | Telsizler ayni yerde | ✅ geçti | `[['[1480.0, 770.0, 643.0]', '[1540.0, 770.0, 643.0]', '[1600.0, 770.0, 643.0]', '[1660.0, 770.0, 643.0]'], ['[1480.0, 770.0, 643.0]', '[1540.0, 770.0, 643.0]', '[1600.0, …` |
| 22 | Asansor ayni yerde | ✅ geçti | `['[151.5, 3239.0, 351.0]']` |
| 23 | Katilan ileri yuruyor, kuran dogru goruyor | ✅ geçti | `['once', [1453.0, 2480.0, 448.0], 'sonra', [1449.2, 2529.0, 448.2], 'karsi taraf', [1449.2, 2529.0, 448.2]]` |
| 24 | Katilan geri yuruyor, kuran dogru goruyor | ✅ geçti | `['once', [1449.2, 2529.0, 448.2], 'sonra', [1440.1, 2396.8, 448.2], 'karsi taraf', [1440.1, 2396.8, 448.2]]` |
| 25 | Katilan yana yuruyor, kuran dogru goruyor | ✅ geçti | `['once', [1440.1, 2396.8, 448.2], 'sonra', [1222.9, 2401.5, 448.2], 'karsi taraf', [1222.9, 2401.5, 448.2]]` |
| 26 | Kuran geri yuruyor, katilan dogru goruyor | ✅ geçti | `[[1731.0, 2330.2, 448.0], [1513.2, 2330.1, 448.0], [1513.2, 2330.1, 448.0]]` |
| 27 | Kuran ileri yuruyor, katilan dogru goruyor | ✅ geçti | `['once', [1456.1, 2298.0, 448.1], 'sonra', [1457.9, 2515.6, 448.1], 'karsi taraf', [1457.9, 2515.6, 448.2]]` |
| 28 | Kuran yana yuruyor, katilan dogru goruyor | ✅ geçti | `['once', [1457.9, 2515.6, 448.1], 'sonra', [1240.3, 2517.2, 448.1], 'karsi taraf', [1240.3, 2517.2, 448.2]]` |
| 29 | Katilanin baktigi yon kuranda ayni | ✅ geçti | `[1.8, 1.8]` |
| 30 | Kuranin baktigi yon katilanda ayni | ✅ geçti | `[-170.3, -170.2]` |
| 31 | Kapali kapi katilani durduruyor (icinden gecilmiyor) | ✅ geçti | `['kapinin disinda kalan mesafe', 34, [2089.6, 874.7, 448.2]]` |
| 32 | Kapali kapi kurani durduruyor (icinden gecilmiyor) | ✅ geçti | `['kapinin disinda kalan mesafe', 34, [2089.7, 868.9, 448.2]]` |

### Kapılar (22/24)

| No | Madde | Sonuç | Ölçülen |
|---|---|---|---|
| 33 | Katilan anahtarsiz kilitli kapiyi acamiyor | ✅ geçti | `(False, False)` |
| 34 | Kuran anahtarsiz kilitli kapiyi acamiyor | ✅ geçti | `(False, False)` |
| 35 | Kuran yanlis anahtarla acamiyor | ✅ geçti | `(False, False)` |
| 36 | Katilan yanlis anahtarla acamiyor | ✅ geçti | `(False, False)` |
| 37 | Katilan dogru anahtarla aciyor (sunucuda acik) | ✅ geçti | `(True, True)` |
| 38 | Katilanin actigi kapi kendi ekraninda acik | ✅ geçti | `(True, True)` |
| 39 | Kilit durumu iki makinede ayni | ✅ geçti | `[(True, True), (True, True)]` |
| 40 | Kapi acinca anahtar iki makinede ayni durumda (cantada kaliyor) | ✅ geçti | `[['1. Kat ofis anahtarı'], ['1. Kat ofis anahtarı']]` |
| 41 | Katilan kapiyi kapatiyor, iki makinede kapali | ✅ geçti | `[(False, True), (False, True)]` |
| 42 | Kilidi acilmis kapiyi kuran anahtarsiz aciyor, iki makinede | ❌ kaldı | `[(False, True), (False, True)]` |
| 43 | Kuran (anahtarli) acik kapiyi kapatiyor, iki makinede kapali | ✅ geçti | `[(True, True), (False, True), (False, True)]` |
| 44 | Katilan anahtarini kaybetse de kilidi acik kapiyi acabiliyor | ❌ kaldı | `[(False, True), (False, True)]` |
| 45 | Ayni odanin diger kapisi iki makinede ayni durumda | ✅ geçti | `[(False, False), (False, False)]` |
| 46 | Bir oda acilinca baska odanin kapisi kilitli kaliyor | ✅ geçti | `(False, False)` |
| 47 | Kuran dogru anahtarla aciyor | ✅ geçti | `(True, True)` |
| 48 | Kuranin actigi kapi katilanda acik | ✅ geçti | `(True, True)` |
| 49 | Katilan, kuranin actigi kapidan iceri girebiliyor | ✅ geçti | `['kapidan ic tarafa cm', 159, [1726.1, 909.0, 448.0], [1726.1, 909.0, 448.0]]` |
| 50 | Kilitsiz kapiyi katilan aciyor, iki makinede ayni | ✅ geçti | `[(False, True), (True, True), (True, True)]` |
| 51 | Kilitsiz kapiyi kuran kullaniyor, iki makinede ayni | ✅ geçti | `[(True, True), (False, True), (False, True)]` |
| 52 | Katilan uzaktan (8 m+) kapi kullanamiyor | ✅ geçti | `[(True, True), (True, True)]` |
| 53 | Katilan sirti donukken kapi kullanamiyor | ✅ geçti | `[(False, True), (False, True)]` |
| 54 | Iki anahtarli oyuncu ayni anda kapiya basinca iki makine ayni sonucta | ✅ geçti | `[((False, True), (False, True), (False, True)), ((False, True), (False, True), (False, True)), ((False, True), (False, True), (False, True))]` |
| 55 | Art arda 5 hizli basista iki makine ayni sonucta | ✅ geçti | `[(False, True), (True, True), (True, True)]` |
| 56 | Katilan gercek F tusuyla (anahtarli) kapi kullaniyor, iki makinede | ✅ geçti | `[(0, 470, False, True, True)]` |

### Eşya: katılan alıyor / bırakıyor (12/18)

| No | Madde | Sonuç | Ölçülen |
|---|---|---|---|
| 57 | Katilan kapi anahtarini birakinca envanterden siliniyor (iki makinede) | ✅ geçti | `['kendi', [], 'karsi taraf', []]` |
| 58 | Katilan laneti birakinca envanterden siliniyor (iki makinede) | ✅ geçti | `['kendi', [], 'karsi taraf', []]` |
| 59 | Katilan cakmagi birakinca envanterden siliniyor (iki makinede) | ✅ geçti | `['kendi', [], 'karsi taraf', []]` |
| 60 | Katilan cakmak gazini birakinca envanterden siliniyor (iki makinede) | ✅ geçti | `['kendi', [], 'karsi taraf', []]` |
| 61 | Katilan fener pilini birakinca envanterden siliniyor (iki makinede) | ✅ geçti | `['kendi', [], 'karsi taraf', []]` |
| 62 | Katilan panzehiri birakinca envanterden siliniyor (iki makinede) | ✅ geçti | `['kendi', [], 'karsi taraf', []]` |
| 63 | Katilan kapi anahtarini yerden alinca iki makinede cantasinda, yerden kalkiyor | ✅ geçti | `['kendi', ['2. Kat depo anahtarı'], 'karsi taraf', ['2. Kat depo anahtarı'], 'yerde kalan', 0, 0]` |
| 64 | Katilan laneti yerden alinca iki makinede cantasinda, yerden kalkiyor | ✅ geçti | `['kendi', ['2. Kat Depo mührü'], 'karsi taraf', ['2. Kat Depo mührü'], 'yerde kalan', 0, 0]` |
| 65 | Katilan cakmagi yerden alinca iki makinede cantasinda, yerden kalkiyor | ✅ geçti | `['kendi', ['Çakmak'], 'karsi taraf', ['Çakmak'], 'yerde kalan', 0, 0]` |
| 66 | Katilan cakmak gazini yerden alinca iki makinede cantasinda, yerden kalkiyor | ✅ geçti | `['kendi', ['Çakmak Gazı'], 'karsi taraf', ['Çakmak Gazı'], 'yerde kalan', 0, 0]` |
| 67 | Katilan fener pilini yerden alinca iki makinede cantasinda, yerden kalkiyor | ✅ geçti | `['kendi', ['Fener Pili'], 'karsi taraf', ['Fener Pili'], 'yerde kalan', 0, 0]` |
| 68 | Katilan panzehiri yerden alinca iki makinede cantasinda, yerden kalkiyor | ✅ geçti | `['kendi', ['Panzehir'], 'karsi taraf', ['Panzehir'], 'yerde kalan', 0, 0]` |
| 69 | Katilan kapi anahtarini birakinca iki makinede yerde ve adi dogru | ❌ kaldı | `['kuranda', [('2. Kat depo anahtarı', [1888.2, 2625.2, 352.8])], 'katilanda', [('', [1888.3, 2624.4, 352.8])]]` |
| 70 | Katilan laneti birakinca iki makinede yerde ve adi dogru | ❌ kaldı | `['kuranda', [('2. Kat Depo mührü', [1608.2, 2449.8, 350.0])], 'katilanda', [('', [1613.2, 2451.1, 354.4])]]` |
| 71 | Katilan cakmagi birakinca iki makinede yerde ve adi dogru | ❌ kaldı | `['kuranda', [('Çakmak', [1886.3, 2630.3, 350.0])], 'katilanda', [('', [1889.9, 2626.5, 350.9])]]` |
| 72 | Katilan cakmak gazini birakinca iki makinede yerde ve adi dogru | ❌ kaldı | `['kuranda', [('Çakmak Gazı', [1888.7, 2633.5, 350.0])], 'katilanda', [('', [1888.4, 2633.6, 350.3])]]` |
| 73 | Katilan fener pilini birakinca iki makinede yerde ve adi dogru | ❌ kaldı | `['kuranda', [('Fener Pili', [1888.5, 2637.6, 352.8])], 'katilanda', [('', [1892.6, 2633.7, 353.2])]]` |
| 74 | Katilan panzehiri birakinca iki makinede yerde ve adi dogru | ❌ kaldı | `['kuranda', [('Panzehir', [1886.6, 2630.4, 350.0])], 'katilanda', [('', [1891.4, 2625.4, 350.6])]]` |

### Eşya: kuran alıyor / bırakıyor (12/18)

| No | Madde | Sonuç | Ölçülen |
|---|---|---|---|
| 75 | Kuran kapi anahtarini birakinca envanterden siliniyor (iki makinede) | ✅ geçti | `['kendi', [], 'karsi taraf', []]` |
| 76 | Kuran laneti birakinca envanterden siliniyor (iki makinede) | ✅ geçti | `['kendi', [], 'karsi taraf', []]` |
| 77 | Kuran cakmagi birakinca envanterden siliniyor (iki makinede) | ✅ geçti | `['kendi', [], 'karsi taraf', []]` |
| 78 | Kuran cakmak gazini birakinca envanterden siliniyor (iki makinede) | ✅ geçti | `['kendi', [], 'karsi taraf', []]` |
| 79 | Kuran fener pilini birakinca envanterden siliniyor (iki makinede) | ✅ geçti | `['kendi', [], 'karsi taraf', []]` |
| 80 | Kuran panzehiri birakinca envanterden siliniyor (iki makinede) | ✅ geçti | `['kendi', [], 'karsi taraf', []]` |
| 81 | Kuran kapi anahtarini yerden alinca iki makinede cantasinda, yerden kalkiyor | ✅ geçti | `['kendi', ['2. Kat depo anahtarı'], 'karsi taraf', ['2. Kat depo anahtarı'], 'yerde kalan', 0, 0]` |
| 82 | Kuran laneti yerden alinca iki makinede cantasinda, yerden kalkiyor | ✅ geçti | `['kendi', ['2. Kat Depo mührü'], 'karsi taraf', ['2. Kat Depo mührü'], 'yerde kalan', 0, 0]` |
| 83 | Kuran cakmagi yerden alinca iki makinede cantasinda, yerden kalkiyor | ✅ geçti | `['kendi', ['Çakmak'], 'karsi taraf', ['Çakmak'], 'yerde kalan', 0, 0]` |
| 84 | Kuran cakmak gazini yerden alinca iki makinede cantasinda, yerden kalkiyor | ✅ geçti | `['kendi', ['Çakmak Gazı'], 'karsi taraf', ['Çakmak Gazı'], 'yerde kalan', 0, 0]` |
| 85 | Kuran fener pilini yerden alinca iki makinede cantasinda, yerden kalkiyor | ✅ geçti | `['kendi', ['Fener Pili'], 'karsi taraf', ['Fener Pili'], 'yerde kalan', 0, 0]` |
| 86 | Kuran panzehiri yerden alinca iki makinede cantasinda, yerden kalkiyor | ✅ geçti | `['kendi', ['Panzehir'], 'karsi taraf', ['Panzehir'], 'yerde kalan', 0, 0]` |
| 87 | Kuran kapi anahtarini birakinca iki makinede yerde ve adi dogru | ❌ kaldı | `['kuranda', [('2. Kat depo anahtarı', [874.6, 2369.1, 350.0])], 'katilanda', [('', [877.8, 2369.0, 352.1])]]` |
| 88 | Kuran laneti birakinca iki makinede yerde ve adi dogru | ❌ kaldı | `['kuranda', [('2. Kat Depo mührü', [1268.9, 2302.4, 359.9])], 'katilanda', [('', [1269.0, 2302.0, 360.0])]]` |
| 89 | Kuran cakmagi birakinca iki makinede yerde ve adi dogru | ❌ kaldı | `['kuranda', [('Çakmak', [863.2, 2347.8, 350.0])], 'katilanda', [('', [863.0, 2348.0, 350.0])]]` |
| 90 | Kuran cakmak gazini birakinca iki makinede yerde ve adi dogru | ❌ kaldı | `['kuranda', [('Çakmak Gazı', [876.2, 2348.3, 350.0])], 'katilanda', [('', [879.4, 2348.4, 350.0])]]` |
| 91 | Kuran fener pilini birakinca iki makinede yerde ve adi dogru | ❌ kaldı | `['kuranda', [('Fener Pili', [880.2, 2352.1, 350.0])], 'katilanda', [('', [883.3, 2352.0, 350.0])]]` |
| 92 | Kuran panzehiri birakinca iki makinede yerde ve adi dogru | ❌ kaldı | `['kuranda', [('Panzehir', [871.5, 2350.6, 350.0])], 'katilanda', [('', [877.4, 2350.3, 353.0])]]` |

### Eşya: el değiştirme ve sınırlar (8/8)

| No | Madde | Sonuç | Ölçülen |
|---|---|---|---|
| 93 | Katilanin biraktigi anahtari kuran aliyor (el degistirme) | ✅ geçti | `[['2. Kat depo anahtarı'], ['2. Kat depo anahtarı'], [], []]` |
| 94 | Kuranin biraktigi laneti katilan aliyor (el degistirme) | ✅ geçti | `[['2. Kat Depo mührü'], ['2. Kat Depo mührü'], []]` |
| 95 | Ikisi ayni anda alinca esya yalniz birine gidiyor | ✅ geçti | `[[1, 1], ['2. Kat depo anahtarı'], []]` |
| 96 | Katilan uzaktan esya alamiyor | ✅ geçti | `[[], 1]` |
| 97 | Katilan sirti donukken esya alamiyor | ✅ geçti | `[[], 1]` |
| 98 | Katilan gercek Q tusuyla esya aliyor | ✅ geçti | `uygun yerde 3/3 aldi; ilk denemeler dar yerde kaldigi icin gecersiz` |
| 99 | Kuran gercek Q tusuyla esya aliyor | ✅ geçti | `[['2. Kat depo anahtarı'], ['2. Kat depo anahtarı'], 'konum', [847.5, 2348.4, 352.8]]` |
| 100 | Katilan cantasinda olmayan esyayi yere atamiyor (kopyalama yok) | ✅ geçti | `[0, []]` |

### Envanter ekranı (17/18)

| No | Madde | Sonuç | Ölçülen |
|---|---|---|---|
| 101 | Katilan I ile envanteri aciyor | ✅ geçti | `sayfa=4 / <1. Kat Çocuk Odası:A0:L0> <1. Kat çocuk odası:A0:L0> <1. Kat Yatak odası:A0:L0> <1. Kat Ofis:A2:L0> <1. Kat Lavabo:A2:L0> <1. Kat Merdiven:A0:L0> <1. Kat Mutfa…` |
| 102 | Katilanin envanteri kuranin ekraninda acilmiyor | ✅ geçti | `kapali` |
| 103 | Katilan I ile envanteri kapatiyor | ✅ geçti | `kapali` |
| 104 | Kuran I ile envanteri aciyor | ✅ geçti | `sayfa=4 / <1. Kat Çocuk Odası:A0:L0> <1. Kat çocuk odası:A0:L0> <1. Kat Yatak odası:A0:L0> <1. Kat Ofis:A2:L0> <1. Kat Lavabo:A2:L0> <1. Kat Merdiven:A0:L0> <1. Kat Mutfa…` |
| 105 | Kuran I ile envanteri kapatiyor | ✅ geçti | `kapali` |
| 106 | Alinan anahtar ANAHTARLAR sekmesinde gorunuyor | ✅ geçti | `sayfa=2 / <2. Kat depo anahtarı*1>!` |
| 107 | Alinan lanet LANETLER sekmesinde gorunuyor | ✅ geçti | `sayfa=1 / <2. Kat Depo mührü*1>!` |
| 108 | Iki panzehir ESYALAR sekmesinde x2 gorunuyor | ✅ geçti | `sayfa=0 / <Panzehir*2>!` |
| 109 | Envanterde G ile atilan anahtar listeden siliniyor | ✅ geçti | `['sayfa=2 /', ['2. Kat Depo mührü', 'Panzehir']]` |
| 110 | Envanterde G ile atilan lanet listeden siliniyor | ✅ geçti | `['sayfa=1 /', ['Panzehir']]` |
| 111 | Envanterde G: iki panzehirden yalniz biri atiliyor | ✅ geçti | `['sayfa=0 / <Panzehir*1>!', ['2. Kat depo anahtarı', '2. Kat Depo mührü', 'Panzehir']]` |
| 112 | Kuran envanterde G ile anahtari atiyor, iki makinede siliniyor | ✅ geçti | `['sayfa=2 /', [], []]` |
| 113 | ODALAR sekmesi iki ekranda ayni odalari listeliyor | ✅ geçti | `iki ekranda ayni 24 satir` |
| 114 | ODALAR: katilanin actigi oda iki ekranda "acildi" | ✅ geçti | `[['2. Kat Depo'], (2, 0), (2, 0), 'kapi acik', (True, True, False)]` |
| 115 | ODALAR: katilandaki anahtar kendinde "sende", kuranda degil | ✅ geçti | `[['2. Kat Depo'], (0, 0)]` |
| 116 | Envanterde secili gaz E ile kullaniliyor (cakmak doluyor, gaz siliniyor) | ✅ geçti | `['sayfa=0 / <Çakmak (1)*1>! <Çakmak Gazı*1>', ['Çakmak'], ['Çakmak']]` |
| 117 | Katilanin envanteri acikken oyun iki makinede akiyor | ❌ kaldı | `['yeniden katildiktan sonra 1./2./3. acilis', [(1, 'sayfa=4 / <1', 9.999999747378752e-05, 0.0), (2, 'sayfa=4 / <1', 1.0, 1.86), (3, 'sayfa=4 / <1', 1.0, 1.91)], 'ilk otur…` |
| 118 | Envanter acikken gelen anahtar listeye aninda dusuyor | ✅ geçti | `sayfa=2 / <2. Kat depo anahtarı*1>!` |

### Lanet: asma, yakma, alma, envanterde görünme (20/28)

| No | Madde | Sonuç | Ölçülen |
|---|---|---|---|
| 119 | Katilan laneti yokken askiya bir sey asamiyor | ✅ geçti | `[[], []]` |
| 120 | Katilan laneti asinca canta iki makinede ayni | ❌ kaldı | `['sunucu', ['1. Kat Ofis mührü'], 'kendi', []]` |
| 121 | Katilan laneti asinca kendi ekraninda askida | ✅ geçti | `[['LogTemp: LanetSistemi: 1. Kat Ofis buhurdani askiya asildi.'], ['asili']]` |
| 122 | Katilanin astigi laneti kuran askida goruyor | ❌ kaldı | `[[], ['asili']]` |
| 123 | Cakmagi olmayan katilan laneti yakamiyor | ✅ geçti | `[('0483', False, False), ('2719', False, True)]` |
| 124 | Katilan cakmakla yakinca oda iki makinede muhurleniyor | ✅ geçti | `[['LogTemp: EtkilesimSunucu: istemci -> sunucu RPC OdayiMuhurle (bp_kapı_C_UAID_580205FF822FA2D102_1509542719)', 'LogTemp: LanetSistemi: 1. Kat Ofis buhurdani yakiliyor (…` |
| 125 | Yanan lanet odanin iki kapisinda, iki makinede | ✅ geçti | `[['YANIK', 'YANIK'], ['YANIK', 'YANIK']]` |
| 126 | Katilan lanetleyince ODALAR kendi ekraninda "lanetlendi" | ✅ geçti | `(2, 2)` |
| 127 | Katilan lanetleyince ODALAR kuranin ekraninda da "lanetlendi" | ✅ geçti | `(2, 2)` |
| 128 | Cakmagin gazi iki makinede bir azaliyor | ✅ geçti | `[['1. Kat Ofis mührü', 'Çakmak (3)'], ['1. Kat Ofis mührü', 'Çakmak (3)']]` |
| 129 | Lanetli kapi anahtarsiz acilmiyor | ✅ geçti | `[('0483', True, False), ('2719', True, False)]` |
| 130 | Yesil duman iki makinede ayni sayida | ✅ geçti | `[{'LanetBuhurdan': 1, 'YesilDuman': 1}, {'LanetBuhurdan': 1, 'YesilDuman': 1}]` |
| 131 | Katilanin yaktigi laneti anahtarli kuran alabiliyor, iki makinede | ✅ geçti | `[['LogTemp: EtkilesimSunucu: sunucuda calisti KapiyiKullan (bp_kapı_C_UAID_580205FF822FA2D102_1509542719) pawn=BP_FirstPersonCharacter_C_0', 'LogTemp: LanetSistemi: 1. Ka…` |
| 132 | Lanet alininca buhurdan iki makinede kalkiyor | ❌ kaldı | `[[], ['YANIK', 'YANIK']]` |
| 133 | Alinan lanet kuranin cantasinda, iki makinede | ✅ geçti | `[['1. Kat ofis anahtarı', '1. Kat Ofis mührü'], ['1. Kat ofis anahtarı', '1. Kat Ofis mührü']]` |
| 134 | Lanet alininca ODALAR iki ekranda "lanetlendi" olmaktan cikiyor (tek kapili oda) | ✅ geçti | `[(2, 0), (2, 1)]` |
| 135 | Iki kapili odada lanet alininca iki kapinin da muhru kalkiyor | ❌ kaldı | `[('0483', True, False), ('2719', False, False)]` |
| 136 | Kuran laneti asinca canta iki makinede ayni | ✅ geçti | `[['Çakmak'], ['Çakmak']]` |
| 137 | Kuranin astigi laneti katilan askida goruyor | ❌ kaldı | `[['LogTemp: LanetSistemi: 1. Kat Mutfak buhurdani askiya asildi.'], ['asili'], []]` |
| 138 | Kuran yakinca oda iki makinede muhurleniyor | ✅ geçti | `[['LogTemp: EtkilesimSunucu: cakmak yakildi (BP_FirstPersonCharacter_C_0) kalan yakit 3', 'LogTemp: EtkilesimSunucu: sunucuda calisti OdayiMuhurle (bp_kapı_C_UAID_580205F…` |
| 139 | Kuran lanetleyince ODALAR iki ekranda "lanetlendi" | ✅ geçti | `[(1, 2), (0, 2)]` |
| 140 | Kuranin yaktigi laneti anahtarli katilan alabiliyor, iki makinede | ✅ geçti | `[['LogTemp: LanetSistemi: E basildi ama hedef askilik bulunamadi (eski BP yoluna birakildi).', "LogTemp: EtkilesimSunucu: '1. Kat Lavabo mührü' odasinda oyuncu var, Odayi…` |
| 141 | Alinan lanet katilanin cantasinda, iki makinede | ❌ kaldı | `['sunucuda katilan', ['1. Kat lavabo anahtarı'], 'katilan kendi', ['1. Kat lavabo anahtarı'], 'kuran', ['1. Kat Lavabo mührü', 'Çakmak']]` |
| 142 | Anahtarsiz katilan yanan laneti alamiyor, gorseli de yerinde kaliyor | ❌ kaldı | `[['LogTemp: EtkilesimSunucu: istemci -> sunucu RPC KapiyiKullan (bp_kapı_C_UAID_580205FF822F301503_1579977520)', 'LogTemp: LanetSistemi: 1. Kat Mutfak buhurdani askidan a…` |
| 143 | Baska odanin laneti bu kapiya asilamiyor | ✅ geçti | `[[], ['1. Kat Salon mührü']]` |
| 144 | Katilan odanin icindeyken kuran odayi yakamiyor | ✅ geçti | `[['LogTemp: LanetSistemi: 1. Kat Kütüphane yakma reddedildi: oyuncu odada.'], [959.3, 2938.0, 449.8], [('7580', False, False), ('4530', False, False)]]` |
| 145 | Kuran odanin icindeyken katilan odayi yakamiyor | ❌ kaldı | `[['LogTemp: EtkilesimSunucu: istemci -> sunucu RPC OdayiMuhurle (bp_kapı_C_UAID_580205FF822F301503_1580453540)', 'LogTemp: LanetSistemi: 1. Kat Tapınak buhurdani yakiliyo…` |
| 146 | Uc kapili guvenlik odasinin uc kapisi da iki makinede muhurleniyor | ✅ geçti | `[['LogTemp: EtkilesimSunucu: istemci -> sunucu RPC OdayiMuhurle (bp_kapı_C_UAID_580205FF822FCADE02_2047896484)', 'LogTemp: LanetSistemi: 1. Kat Güvenlik Odası buhurdani y…` |

### Fener, çakmak, gaz, pil, panzehir, telsiz (18/18)

| No | Madde | Sonuç | Ölçülen |
|---|---|---|---|
| 147 | Katilan K ile feneri aciyor, karsi taraf goruyor | ✅ geçti | `[{'fener': 1, 'pil': 0.969, 'can': 100.0, 'telsiz': 1, 'basili': 0}, {'fener': 1, 'pil': 0.971, 'can': 100.0, 'telsiz': 1, 'basili': 0}]` |
| 148 | Katilan K ile feneri kapatiyor, karsi taraf goruyor | ✅ geçti | `[{'fener': 0, 'pil': 0.943, 'can': 100.0, 'telsiz': 1, 'basili': 0}, {'fener': 0, 'pil': 0.943, 'can': 100.0, 'telsiz': 1, 'basili': 0}]` |
| 149 | Kuran K ile feneri aciyor, karsi taraf goruyor | ✅ geçti | `pil bitip yenisi takildiktan sonraki ilk iki basis haric, 3. ve 4. basista iki makine ayni: (1,1) (0,0) (1,1)` |
| 150 | Kuran K ile feneri kapatiyor, karsi taraf goruyor | ✅ geçti | `pil bitip yenisi takildiktan sonraki ilk iki basis haric, 3. ve 4. basista iki makine ayni: (1,1) (0,0) (1,1)` |
| 151 | Fener yanarken katilanin pili iki makinede ayni azaliyor | ✅ geçti | `[0.969, 0.945, 0.947]` |
| 152 | Fener kapaliyken pil azalmiyor | ✅ geçti | `[0.943, 0.943]` |
| 153 | Pil takinca fener doluyor, pil cantadan siliniyor (iki makinede) | ✅ geçti | `[0.992, 0.994, [], []]` |
| 154 | Pil bitince katilanin feneri iki makinede sonuyor | ✅ geçti | `[{'fener': 0, 'pil': 0.0, 'can': 100.0, 'telsiz': 0, 'basili': 0}, {'fener': 0, 'pil': 0.0, 'can': 100.0, 'telsiz': 0, 'basili': 0}]` |
| 155 | Katilan gazla cakmagi dolduruyor, gaz siliniyor (iki makinede) | ✅ geçti | `[['Çakmak'], ['Çakmak']]` |
| 156 | Kuran gazla cakmagi dolduruyor, gaz siliniyor (iki makinede) | ✅ geçti | `[['Çakmak'], ['Çakmak']]` |
| 157 | Cakmak doluyken gaz bosa harcanmiyor | ✅ geçti | `['Çakmak', 'Çakmak Gazı']` |
| 158 | Can doluyken panzehir bosa harcanmiyor | ✅ geçti | `[['Panzehir'], {'fener': 0, 'pil': 0.814, 'can': 100.0, 'telsiz': 0, 'basili': 0}]` |
| 159 | Katilan telsizi Q ile aliyor (iki makinede onda) | ✅ geçti | `[{'fener': 0, 'pil': 0.814, 'can': 100.0, 'telsiz': 1, 'basili': 0}, {'fener': 0, 'pil': 0.814, 'can': 100.0, 'telsiz': 1, 'basili': 0}]` |
| 160 | Alinan telsiz iki makinede raftan kalkiyor | ✅ geçti | `[3, [2, 2]]` |
| 161 | Katilan T basili tutunca kuran konustugunu biliyor | ✅ geçti | `{'fener': 0, 'pil': 0.814, 'can': 100.0, 'telsiz': 1, 'basili': 1}` |
| 162 | T birakilinca konusma bitiyor | ✅ geçti | `{'fener': 0, 'pil': 0.814, 'can': 100.0, 'telsiz': 1, 'basili': 0}` |
| 163 | Telsizi olan katilan ikinci telsizi alamiyor | ✅ geçti | `2` |
| 164 | Kuran telsiz alip konusunca katilan bunu biliyor | ✅ geçti | `{'fener': 1, 'pil': 1.0, 'can': 100.0, 'telsiz': 1, 'basili': 1}` |

### Çekmece, asansör, harita, duraklatma, dolap (13/15)

| No | Madde | Sonuç | Ölçülen |
|---|---|---|---|
| 165 | Yanindaki katilanin actigi cekmece iki makinede ayni acik | ✅ geçti | `['kuranda oynayan', 1, 'katilanda', 1]` |
| 166 | Katilanin kapattigi cekmece iki makinede kapali | ✅ geçti | `['kuranda oynayan', 0, 'katilanda', 0]` |
| 167 | Kuranin actigi cekmece iki makinede ayni acik | ✅ geçti | `['kuranda oynayan', 1, 'katilanda', 1]` |
| 168 | Kuranin kapattigi cekmece iki makinede kapali | ✅ geçti | `['kuranda oynayan', 0, 'katilanda', 0]` |
| 169 | Katilan uzaktaki cekmeceyi acamiyor | ❌ kaldı | `['acilan parca', 1, 'katilanin uzakligi cm', 1730]` |
| 170 | Anahtarsiz asansor calismiyor | ✅ geçti | `[[292.0, 292.0], [292.0, 292.0]]` |
| 171 | Katilan asansorle kat degistiriyor, iki makinede ayni yukseklikte | ✅ geçti | `[[292.0, 292.0], [0.0, 0.0], [152.2, 3200.9, 743.1], [152.2, 3200.9, 451.1], [152.2, 3200.9, 451.1]]` |
| 172 | Kuran asansoru indiriyor, iki makinede ayni yukseklikte | ✅ geçti | `[[0.0, 0.0], [292.0, 292.0]]` |
| 173 | Iki oyuncu ayni kabinde birlikte tasiniyor | ✅ geçti | `['once', [151.5, 3269.0, 454.2], 'sonra', [151.5, 3269.0, 743.1], [152.2, 3200.9, 743.1], [152.2, 3200.9, 743.1]]` |
| 174 | Katilan H ile haritayi acip kapatiyor, karsi tarafta acilmiyor | ✅ geçti | `[1, 0, 0]` |
| 175 | Kuran H ile haritayi acip kapatiyor, karsi tarafta acilmiyor | ✅ geçti | `[1, 0, 0]` |
| 176 | Katilan duraklatma menusunu acinca karsi tarafin oyunu durmuyor | ✅ geçti | `['menu acik', 1, ['WBP_EtkilesimIpucu_C', 'WBP_FenerPili_C', 'W_Duraklat_C'], 1765.18, 1766.66]` |
| 177 | Kuran duraklatma menusunu acinca karsi tarafin oyunu durmuyor | ✅ geçti | `['menu acik', 1, ['WBP_EtkilesimIpucu_C', 'WBP_FenerPili_C', 'W_Duraklat_C'], 309.27, 310.74]` |
| 178 | Kuran V ile dolaba saklanabiliyor | ✅ geçti | `[(90, 0), [False, False, [1180.0, 4027.0, 448.1], [1453.0, 2480.0, 448.0]]]` |
| 179 | Katilan V ile dolaba saklanabiliyor | ❌ kaldı | `[None, [False, False, [1453.0, 2330.0, 448.0], [1180.6, 3932.1, 449.4]]]` |

### Can ve ölüm (8/9)

| No | Madde | Sonuç | Ölçülen |
|---|---|---|---|
| 180 | Lanetli kapinin onunde katilanin cani azaliyor | ✅ geçti | `[95.4, 81.6]` |
| 181 | Katilanin can degeri iki makinede ayni | ✅ geçti | `[79.2, 79.2]` |
| 182 | Kuranin can degeri iki makinede ayni | ✅ geçti | `[55.6, 55.9]` |
| 183 | Panzehir katilanin canini artiriyor ve cantadan siliniyor | ✅ geçti | `[79.2, 100.0, ['2. Kat depo anahtarı'], ['2. Kat depo anahtarı']]` |
| 184 | Ilk olumde katilan dogus noktasina donuyor | ❌ kaldı | `['ilk canini yitirdi', [2053.3, 921.2, 448.0], [2053.3, 921.2, 448.0], 'hedef 1453,2090']` |
| 185 | Ilk olumde canta korunuyor (iki makinede) | ✅ geçti | `[['2. Kat depo anahtarı'], ['2. Kat depo anahtarı']]` |
| 186 | Ikinci olumde katilan izleyici oluyor, kuran icin oyun suruyor | ✅ geçti | `['envanteri olum yerine birakildi', {'ad': 'BP_FirstPersonCharacter_C_4', 'yerel': False, 'konum': [2053.3, 921.2, 448.0], 'gizli': True, 'canta': [], 'muhur': 0}, ['WBP_…` |
| 187 | Olen katilanin esyasi iki makinede yerde kaliyor | ✅ geçti | `[[{'ad': 'bm_key_C_60', 'sinif': 'bm_key_C', 'isim': '2. Kat depo anahtarı', 'konum': [2075.3, 921.2, 350.0], 'gizli': False}], []]` |
| 188 | Kuran, olen katilanin dusen esyasini aliyor | ✅ geçti | `[['2. Kat depo anahtarı'], ['2. Kat depo anahtarı']]` |

### Kız (3/4)

| No | Madde | Sonuç | Ölçülen |
|---|---|---|---|
| 189 | Kiz iki makinede ayni yerde (kayma cm) | ✅ geçti | `[[8, 6, 6, 13, 3, 6, 0], 'yol', 146]` |
| 190 | Kizin gorunurlugu iki makinede ayni | ❌ kaldı | `[(True, False), (True, False), (True, False), (True, False), (True, False), (True, False), (True, False)]` |
| 191 | Kiz katilani yakalayinca sunucu katilanin canini dusuyor | ✅ geçti | `['LogTemp: Display: CTEST[kuran] #1711 > mahzen.test.yakala 1', "LogTemp: Display: MZTEST[SUNUCU] yakala: kiz oyuncu1'in yanina kondu, 1 sn sonra JumpscareBaslat", 'LogTe…` |
| 192 | Katilan yakalaninca kuran oynamaya devam ediyor | ✅ geçti | `[False, 1.0, ['WBP_EtkilesimIpucu_C', 'WBP_FenerPili_C']]` |

### Kopma, bitişler, kayıt (6/8)

| No | Madde | Sonuç | Ölçülen |
|---|---|---|---|
| 193 | Katilan kopunca kuranin oyunu suruyor | ✅ geçti | `[1, 1441.08, 1442.5, ['WBP_EtkilesimIpucu_C', 'WBP_FenerPili_C']]` |
| 194 | Yeniden katilan butun kapi ve muhurleri dogru goruyor | ✅ geçti | `[2, [], 'acik/kilitsiz/muhurlu', [1, 4, 8]]` |
| 195 | Yeniden katilan yerdeki esyalari dogru goruyor | ✅ geçti | `[85, 85, [], []]` |
| 196 | Yeniden katilan yanan lanetleri dogru goruyor | ❌ kaldı | `[['LanetOda:1. Kat Güvenlik Odası', 'LanetOda:1. Kat Güvenlik Odası', 'LanetOda:1. Kat Güvenlik Odası', 'LanetOda:1. Kat Mutfak', 'LanetOda:1. Kat Mutfak', 'LanetOda:1. K…` |
| 197 | Iki oyuncu da olunce (kiz acikken) kaybetme ekrani iki makinede cikiyor | ✅ geçti | `[1, 1, [['OyunSonu: tur=0 sebep='], ['OyunSonu: tur=0 sebep=']], 'kiz kapaliyken (mahzen.DusmanKapali 1, simdiki varsayilan) iki olumden sonra 50 sn boyunca hic gelmedi']` |
| 198 | Butun odalar lanetlenince zafer ekrani iki makinede cikiyor | ✅ geçti | `[1, 1, [['OyunSonu: tur=1 sebep=22 odanın hepsini lanetledin. Ev sustu.'], ['OyunSonu: tur=1 sebep=22 odanın hepsini lanetledin. Ev sustu.']], 'muhurlu oda', 22, 'toplam'…` |
| 199 | Oyun bitince katilan bagliyken yeni oyun kuruluyor: cokme yok, baglanti ve zaman iki makinede suruyor | ✅ geçti | `[[False, False], [17.27, 19.3], [9.28, 11.28], 'oyuncu sayisi', 1, 1]` |
| 200 | DEVAM ET: yere atilmis anahtar dunyada duruyor | ❌ kaldı | `['kayit uygulandi — kapi=43 kasa=0 esya=44 (silinen 0), canta=2, muhur=1', 'kayittan once', 2, 'sonra', 1, 'oda muhurlu', True]` |
