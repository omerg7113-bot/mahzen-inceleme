# Lavabo cesedi jumpscare'i (27.11, 2. sürüm: Pacify tarzı silüet)

**Durum: derlendi (Result: Succeeded), PIE'de görsel olarak doğrulanmadı.** Zamanlı sahne MCP'den doğrulanamaz (editör arka plandayken PIE tik atmıyor); kullanıcı oynayarak denemeli.

## Akış (t = tetik anı)
- **Görev adımı (`lavabo.ayna`):** kapı "şak" diye mühürlenir (`Kapi_Vurma_1` + hafif `JS_Hit`). Ceset TAMAMEN hareketsiz (`CS_Idle` ilk karesi), ses yok.
- **Tetik:** Lavabo odasındaki oyuncu kafasını küvete çevirince (kamera konisi 28°, arada duvar yok). Co-op'ta odadaki, küvete bakan en yakın oyuncu. Tek seferlik.
- **0.0 sn:** ani sessizlik (hedef makinede `SetTransientPrimaryVolume(0)`), ekran hızla kararır (kamera solması, `mahzen.CesetKararma` = 0.93), fener titreyip söner.
- **0.6 sn:** sert vuruş (`JS_VurusG`), silüet kameranın 34 cm önünde belirir. Arkasında zayıf kenar ışığı (`mahzen.CesetSiluetIsik`). Çok yavaş, nefes gibi sallanır; alçak uğultu (`JS_OnUgultu`) + hafif nefes (`SC_KizNefes`). ~1.9 sn bekler.
- **2.5 sn: düşme.** Ağır çarpma (`JS_VurusG` düşük perde + `JS_Sub` + `JS_Dusme`), kamera sert aşağı devrilir, yana yatar (roll), alçalır (kamera bileşeni −75 cm), kısa sarsılır. Hareket kilitlenir, bakma serbest (güvenli kilit).
- **3.4 sn:** karanlıkta ceset oyuncunun 150 cm önüne geçer ve 95 cm'ye doğru yavaşça eğilir. Sessizlik + düşük kalp atışı (`AnaMenu_Nabiz`). Fener en fazla %25'e geri gelir, ortam karanlık kalır.
- **4.6 sn:** `lavabo.anahtarlar` bayrağı verilir; mevcut `Gorev_lavabo.anahtar` / `anahtar2` nesneleri cesedin ellerine (`hand.L`/`hand.R`) taşınır.
- **Anahtar alınınca (`lavabo.tamam`, mevcut mantık):** ceset kaybolur, ekran açılır, kamera 1.6 sn'de ayağa kalkış gibi normale döner, hareket kilidi kalkar, her şey eski hâline getirilir (`LavaboTemizle`). Güvenlik: anahtar 120 sn alınmazsa sahne yine kapanır.

## Kullanılan sesler (projede mevcut, yeni ses üretilmedi)
`JS_VurusG` (Horror Hit Soundpack 1, CC0), `JS_OnUgultu`, `JS_Sub`, `JS_Dusme`, `AnaMenu_Nabiz`, `SC_KizNefes`, `Kapi_Vurma_1`, `JS_Hit`. Lisans: `SesKaynak/jumpscare_gercek/LISANS.txt` yalnız `JS_CigG_*`/`JS_Atmosfer` için CC0 belgesi; `JS_Dusme`, `JS_Sub`, `JS_OnUgultu`, `AnaMenu_Nabiz`, `Kapi_Vurma_*` kodla sentezlenmiş dosyalardır (gerçek kayıt değil, lisans sorunu yok). Gerçek kayıt `JS_VurusG`. Ses seviyesi `UMahzenAyar` jumpscare çarpanına, sarsıntı `EkranSarsintisi` çarpanına uyar. Fotosensitivite açıkken: fener titremesi yok, sarsıntı/devrilme/sallanma azalır.

## Yapamadıklarım / riskler
- **Silüet görünümü ayar ister:** karartma kamera solmasıyla yapıldı (pozlamadan bağımsız); kenar ışığı yumuşak nokta ışığı. `mahzen.CesetKararma` ve `mahzen.CesetSiluetIsik` konsolla canlı ayarlanabilir.
- **Ceset pozu:** `CesetIskelet` aktörünün pitch'i −90, ben yönü yalnız yaw'a indirdim; PIE'de ceset ayakta/eğik görünmüyorsa buradan düzeltilir. Anahtarların el konumu `hand.L/R` kemiklerinden; kemik yoksa gövde üstüne düşer.
- **Kamera alçalması** kamera bileşeninin göreli konumuyla yapılır; karakter BP'si kamerayı her karede yeniden konumlandırıyorsa etkisiz kalır (DP/roll yine çalışır).
- **Ağ:** yeni RPC yok. Sahne her makinede yerel; sessizlik, kararma, düşme, fener, kalp atışı yalnız hedefin makinesinde. Diğer oyuncular cesedin küvetten kalkıp hedefe gittiğini ve anahtarları uzattığını görür (konum her makinede aynı pawn verisinden hesaplanır). Ağda denenmedi.
- Eski "ceset elinde anahtar yok" durumu değişti: anahtar nesneleri artık sahne sırasında cesede taşınır.

## Test
- `mahzen.CesetJumpscare` (yalnız geliştirme): görevi/odayı/bakışı atlayıp baştan sona oynatır; tekrar tekrar çalışır. Yarıda kesilirse `LavaboTemizle` her şeyi geri alır.
- Doğal: `mahzen.LavaboTest 1`, sonra küvete bak.
- Log: `CESET:` (küvete oturtma).
