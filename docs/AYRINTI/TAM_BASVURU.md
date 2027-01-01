# Tam başvuru: 99 sistemin hepsi

Her sistemin kod içindeki kendi açıklaması, oynanışı değiştiren **ayarları** ve geliştirici **komutları**. Açıklamalar yazıldıkları günün notlarıdır; bazıları eski döneme ait olabilir ("mühür" sözcüğü bugünkü lanetin eski adıdır). Kolay anlatım için: [MAHZEN.md](MAHZEN.md), [KARAKOL.md](KARAKOL.md), [../SISTEMLER.md](../SISTEMLER.md).

**Bölümler:** [Düşman: kız](#b1) · [Yaramaz bebek ve diğer canlılar](#b2) · [Korku anları](#b3) · [Lanet sistemi (Mahzen)](#b4) · [Anahtarlar, kapılar ve oda bilgisi](#b5) · [Karakol](#b6) · [Oyuncu](#b7) · [Fener, ışık ve görüntü](#b8) · [Ses](#b9) · [Co-op](#b10) · [Menü, arayüz ve kayıt](#b11) · [Dünya ve etkileşim](#b12) · [Test ve geliştirme araçları](#b13)

<a id="b1"></a>
## 1. Düşman: kız

### MyCharacter
*5876 satır*

Kızın karakter sınıfı. Üç ruh halinin hareketi (hayalet, takipçi, agresif), hız sınırları, yüzünün oyuncunun görüşünde olup olmadığı, yakalama mesafesi, jumpscare'in bütün görüntüsü ve sesi, gözlerinin parlaması, ölüm ekranı ve co-op'ta yeniden doğma burada çalışır. Jumpscare iki türdür: ışık çakmalı ani sahne ve kızın kameraya atılıp yüz yüze geldiği sahne. Işık çakmaları ve sarsıntı ayarlardan azaltılabilir.

<details><summary>Ayarlar (41)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.JumpscareDongu` | 0 | 1: jumpscare oyun acilinca baslar ve surekli tekrar eder (test), 0: normal oyun (varsayilan). Shipping'de hep 0. |
| `mahzen.JumpscareDonguAra` | 5.0 | Test dongusunde jumpscare bitince yenisine kadar bekleme (sn). Bu sirada oyun normal akar. |
| `mahzen.JsGorunum` | 1 | 1: jumpscare gorunum katmani acik (siluet, hit-stop, dolly zoom, gozler, secici renk...), 0: kapali. |
| `mahzen.JsSarsintiCarpani` | 1.0 | Jumpscare kamera sarsintisi carpani (0 = sarsinti yok, 1 = normal). |
| `mahzen.JsSesSeviyesi` | 1.0 | Jumpscare seslerinin seviye carpani (0-1). Ayarlar menusundeki 'Jumpscare ses seviyesi' bunu yazar. |
| `mahzen.JsTitremeAzalt` | 0 | 1: jumpscare oncesi fener/isik titremesi yok (fotosensitivite). |
| `mahzen.FlasAzalt` | 0 | 1: jumpscare tek flasa iner, isik gecisleri yumusar (fotosensitivite). Ayarlar menusu de bunu kalici yazar. |
| `mahzen.KizSaldirgan` | 1 | 1: saldirgan kiz (hiz, yaklasma, siluet), 0: eski davranis. |
| `mahzen.KizHizTakipci` | 245 | Takipci modunda oyuncuyu gorurken hiz (cm/sn). |
| `mahzen.KizHizAgresif` | 275 | Agresif modda oyuncuyu gorurken hiz (cm/sn). Oyuncu 300. |
| `mahzen.KizHizTavan` | 290 | Zorluk ve dava carpanlarindan sonra kizin en yuksek hizi (cm/sn). Oyuncu 300. 0 = tavan yok. |
| `mahzen.KizIzSn` | 1.5 | Gorusten cikinca kovalama hizinda kaldigi sure (sn). |
| `mahzen.KizKacisPayi` | 18 | Oyuncuyu kaybettikten sonra bu kadar sn oyuncunun yanina kendiliginden yonlendirilmez. |
| `mahzen.KizHizDevriye` | 180 | Takipci modunda ararken hiz (cm/sn). |
| `mahzen.KizHizAgresifArama` | 215 | Agresif modda ararken hiz (cm/sn). |
| `mahzen.KizAgresifYakin` | 1000 | Agresif modda hedefsizken oyuncudan en cok bu kadar (cm) uzak durur. 0 = kapali. |
| `mahzen.KizHayaletYakin` | 1300 | Hayalet modunda gezinti merkezi oyuncuya bu mesafeye (cm) cekilir. 0 = kapali. |
| `mahzen.KizSiluetAra` | 13 | Hayalet modunda oyuncunun onunde silik siluet belirmesi arasi en az sure (sn). 0 = kapali. |
| `mahzen.KizIsinmaDk` | 4 | Kiz oyunun basinda yumusaktir, bu kadar dakikada tam sertlige cikar. 0 = bastan sert. |
| `mahzen.KizBakisSn` | 1.1 | Oyuncuyu yakindan (&lt;750 cm) yeni fark edince saldirmadan once durup baktigi sure (sn). 0 = kapali. |
| `mahzen.KizTakipciGorus` | 1 | 1: Takipci kiz oyuncuyu gorunce (kat farki olsa da) kovalar. |
| `mahzen.KizTakipciYakin` | 1100 | Takipci kiz oyuncudan bu mesafeden (cm) uzaksa hedefsizken ona dogru yuruyerek yaklasir. 0 = kapali. |
| `mahzen.KizBpYama` | 1 | 1: kizin Blueprint'indeki sikisma sicramasi ve duraklama titremesi yamalari. |
| `mahzen.KizDonusDuzelt` | 1 | 1: kiz gövdesi hareket yönüne hızlı döner, dönerken kaymaz. |
| `mahzen.KizSegirmeOnle` | 1 | 1: kiz anlik ters yon isteklerinde yerinde bekler, segirmez. |
| `mahzen.JsGozSiddet` | 200.0 | Jumpscare beyaz goz parlakligi (malzeme Siddet parametresi). |
| `mahzen.JsYuzIfade` | 1.0 | Jumpscare agiz/dis/goz morph gucu (0 = kapali, 1 = denenmis deger). |
| `mahzen.JsGozKureSiddet` | 60.0 | Jumpscare goz kuresi beyaz parlakligi. |
| `mahzen.JsTekSes` | 1 | 1: tek parca jumpscare sesi, 0: eski katmanli sesler. |
| `mahzen.JsAtes` | 1 | Jumpscare arka plan atesi + turuncu kenar isigi (0 = kapali). |
| `mahzen.JsDoygunluk` | 0.7 | Jumpscare sahnesinde renk doygunlugu (1 = normal, kucuk = soluk ten). |
| `mahzen.JsKenarIsik` | 150.0 | Jumpscare turuncu kenar isigi (kandela). |
| `mahzen.JsYuzIsikSiddeti` | -999.0 | Jumpscare yuz isigi siddeti (lux); -999 = Config. |
| `mahzen.JsYuzIsikEgim` | -999.0 | Jumpscare yuz isigi egimi (derece, negatif = yukaridan); -999 = Config. |
| `mahzen.HayaletSoluklasmaSn` | 3.0 | Kizin Hayalet moduna girerken solma / cikarken belirme suresi (sn). |
| `mahzen.OlumKadrajPayi` | 0.95 | Olum icin kizin basi+govdesi kadrajin bu orani icinde olmali (1 = kenarda da olur, kucuk = daha ortada). |
| `mahzen.OlumYuzEsigi` | 0.2 | Olum icin kizin yuzunun oyuncuya donuklugu (dot): 1 = tam goz goze, 0.5 = +-60 derece, 0 = yan. |
| `mahzen.KizHepGorunsun` | 1 | 1: kiz Hayalet moduna girmez (hep gorunur, hep takip eder), 0: normal mod dongusu. |
| `mahzen.KizParlakYakin` | 0.18 | Kiz oyuncuya 100 cm yakinken elbise parlaklik carpani (patlayip bulut yapmasin). |
| `mahzen.KizParlakUzak` | 0.7 | Kiz 600 cm ve uzaktayken elbise parlaklik carpani. |
| `mahzen.AgresifHizKoru` | 1 | 1: Agresif modda kiz hedefi gormese de yurume hizi en az TakipHizi kalir (devriye hizina dusmez). |

</details>

<details><summary>Komutlar (2)</summary>

- `mahzen.test.kizsakin`: Test: yakalama sonrasi nefes payini baslatir.
- `mahzen.JsSureRapor`: Jumpscare ses sureleri ve zamanlama raporunu Output Log'a yazar (PIE'de calistir).

</details>

### KizHedefSecici
*1660 satır*

**FFenerKayit:** Bir oyuncunun fenerine verilen tepkilerin kaydı (alışma için).

**FAlismaKayit:** Bir oyuncunun aynı yerdeki olayına kızın boşuna gidişleri (alışma için).

**UKizHedefSecici:** Kıza eklenir. Yalnız sunucuda çalışır. Görüşte kimse yokken (Takip bitince)  
olayları ve fener ışıklarını aday olarak toplar.
  
KURAL: görüşe biri girmedikçe ya da kıza ışık tutulmadıkça, seçilen olay  
yerine MUTLAKA gidilir. Yani:  
  1) Kıza ışık isabet ettiyse (fener adayı) kız ona tepki verir; bu, yürüdüğü  
     olayı keser, ama bitince kesilen olaya geri döner.  
  2) Aksi halde, daha önce seçilmiş bir olay hedefi varsa ondan vazgeçilmez;  
     başka bir olay onu bozmaz.  
  3) Aksi halde adaylar arasından "etkin mesafe"si en küçük olan seçilir:  
       etkin mesafe = yol / (tür × pil × fener × grup çarpanı)  
       pil çarpanı  = 1 + PilKatsayisi × (1 − pil)^PilUssu
  
Fener, "dönüp bak + kaynağa birkaç adım at" tepkisidir: aday konumu kaynağa  
`FenerAdimCm` kadar yaklaşan ara noktadır; `Kaynak` kızın bakacağı oyuncudur.  
Aynı oyuncunun feneri kız birini bulamadan `FenerAlismaSayisi` kez tepki  
aldırdıysa, sayaç sıfırlanana kadar yok sayılır.
  
Takip (görüş / son görülen konum) sürerken `TakipAktifAyarla(true)` çağrılır;  
o sırada seçim yapılmaz, yol sorgusu bile çalışmaz.
  
ADIM 1: bileşen yalnız seçer ve değişimi loga yazar (`bLogla`). Kızı  
yürütmez; Blueprint henüz `EnIyiAday`ı okumuyor.

### ModDengesi
*394 satır*

Kizin mod zarina (kizyurume BP: ModHesaplaBP -> GelecekModAdi) kural koyar (04.12).
  
 1. Agresif, kapanan muhur sayisiyla orantili gelir: 0 muhurde hic, `mahzen.ModDengesi.MuhurHedef` muhurde BP'nin  
    kendi zorluk tablosundaki oran (zar degismez; Agresif cikarsa kabul olasiligi = muhur / hedef).  
 2. Agresif'ten sonra iki mod Agresif gelmez.  
 3. Bir muhur kapandiktan sonraki ilk zar Agresif gelmez (kisa sakinlik).  
 4. Oyuncu sessiz oynadiysa (zar araliginda &lt; EnAzOlay eylem) Agresif kabul olasiligi SessizCarpan ile azalir.
  
Reddedilen Agresif, Hayalet/Takipci arasindan rastgele biriyle degistirilir. GelecekModAdi 5 sn once duyuruldugu icin  
degisiklik duyurudan ONCE yapilir. Ag: ozellik replike ise yalniz sunucu yazar.

<details><summary>Ayarlar (8)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.ModDengesi` | 1 | 1: Agresif mod muhur sayisina baglanir (0 muhurde hic; ardi ardina yok; muhurden sonra ilk zar sakin). 0: BP zarina dokunma. |
| `mahzen.ModDengesi.MuhurHedef` | 6.0 | Agresif'in BP tablosundaki tam oranina ulastigi kapanmis muhur sayisi. |
| `mahzen.ModDengesi.EnAzOlay` | 3 | Bir zar araliginda (20 sn) bu kadar oyuncu olayi (esya/kapi/muhur/fener) olmadiysa oyuncu sessiz sayilir. |
| `mahzen.ModDengesi.SessizCarpan` | 0.35 | Sessiz oynanan turda Agresif kabul olasiligi bu ile carpilir (1 = etkisiz). |
| `mahzen.ModDengesi.ArdArdaYasak` | 2 | Agresif bittikten sonra kac mod Agresif gelmesin (1 veya 2). |
| `mahzen.ModDengesi.HayaletSn` | 26.0 | Hayalet modunun en uzun suresi (sn). 0 = BP suresine dokunma. |
| `mahzen.ModDengesi.AgresifIlkDk` | 2.5 | Lanet hic yapilmasa da Agresif bu dakikadan sonra gelebilir. 0 = yalniz lanetle (eski). |
| `mahzen.ModDengesi.AgresifTaban` | 0.45 | O dakikadan sonra lanetsiz Agresif kabul olasiligi; her dakika 0.04 artar, en cok 0.85. |

</details>

<details><summary>Komutlar (1)</summary>

- `mahzen.moddurum`: Mod dengesi durumunu yazar.

</details>

### ModAtmosferi
*863 satır*

Kızın moduna göre sahnenin atmosferini değiştirir. Mod duyurusu widget'ının  
yerini alır: oyuncu hangi modda olduğunu yazıdan değil ortamdan anlar.
  
  Hayalet : güneş (DirectionalLight) belirgin şekilde parlar, ortalık aydınlanır  
  Takipçi : her şey normal (sahnenin kendi değerleri)  
  Agresif : bütün kırmızı ışıklar hızlı hızlı yanıp söner + ekranda hafif titreme
  
Modu `kızyurume`nin `GuncelModAdi` değişkeninden reflection ile okur, yani  
Blueprint tarafında hiçbir bağlantı gerekmez; sahneye bir tane koymak yeter.
  
Kırmızı ışıklar renge göre otomatik bulunur (R yüksek, G ve B düşük); istersen  
aktöre `KirmiziLamba` etiketi vererek de dahil edebilirsin.

<details><summary>Ayarlar (8)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.ModTest` | 0 | Kiz kapaliyken mod dongusu: 0 kendiliginden, 1 Hayalet, 2 Takipci, 3 Agresif sabit. |
| `mahzen.AgresifOnUyariSn` | 6 | Agresif moda gecmeden kac sn once ortam bozulmaya baslar. 0 = kapali. |
| `mahzen.ModPoz` | 1 | 1: moda gore pozlama (Takipci orta, Hayalet cok aydinlik), 0: kapali. |
| `mahzen.ModPozTakipci` | 0.7 | Takipci modunda pozlamaya eklenen EV. |
| `mahzen.ModPozHayalet` | 1.7 | Hayalet modunda pozlamaya eklenen EV (odanin her yeri secilsin). |
| `mahzen.MesaleTitresim` | 1.0 | Mesale isigi titremesi: 0 kapali, 1 normal, 2 siddetli. |
| `mahzen.Mesale.Guc` | 2.0 | Mesale isigi siddet carpani (ilk kayitta uygulanir). |
| `mahzen.Mesale.Menzil` | 2.0 | Mesale isigi menzil (attenuation) carpani (ilk kayitta uygulanir). |

</details>

### KapiAcici
*457 satır*

**UKapiAcici:** Kızın, oyuncunun kilidini açtığı kapıları kendi başına açmasını sağlar.
  
Neden gerekti: `bp_kapı.KapiyiKullan` ilk düğümde `Cast To  
BP_FirstPersonCharacter` yapıyor, yani kapıyı YALNIZCA oyuncu açabiliyordu.  
Kız kapalı kapıya dayanıp duruyordu (PIE'de ölçüldü: 11 dakikada 41 kapının  
hiçbiri açılmadı, sıkışma sayacı 788 kez arttı, 2. kata hiç çıkamadı).  
Çözüm: bp_kapı'ya kıza özel `KizAc` olayı eklendi (gövdesi kapının kendi  
açılma dizisi: zaman çizelgesi + ses + NavDurumGuncelle + kıza ses konumu),  
bu bileşen de yakındaki uygun kapılarda onu çağırıyor.
  
Kurallar: kilidi açılmamış (bKilidiAcildi == false) ya da mühürlenmiş  
(bMuhurlenmis == true) kapıya DOKUNMAZ — yani kız yalnızca oyuncunun açtığı  
yerleri gezebilir, mühürlü odalara giremez.
  
Kıza çalışma anında `UMahzenHaritaAltSistemi::OnWorldBeginPlay` içinde  
eklenir; Blueprint'e dokunmak gerekmez.

**FKatDurumu:** Kat değiştirme dürtüsünün durumu. Üye değişken EKLEMİYORUZ: sınıf  
yerleşimi değişirse Live Coding yamalayamıyor, editörü kapatıp tam  
derleme gerekiyor. Bileşen başına durum bu dosya-statik haritada.

### KizAnimInstance
*743 satır*

**UKizAnimInstance:** Kızın animasyon sistemi (tek düğümlü döngü yerine): hiçbir AnimBP grafiği gerekmez, her şey kodda.
  
KATMANLAR  
 1) Hareket: bekleme / yürüme / koşma; ağırlıklar hıza göre yumuşakça karışır. Yürüme-koşma oynatma hızı gerçek  
    hıza bağlıdır (ayak yerde kaymaz): faz = gidilen yol / döngünün gerçek yol uzunluğu.  
 2) Olay animasyonları (eğilip alma, fırlatma, kapıya vurma...): `OlayAyarla` ile istenir, iki slotla  
    çapraz geçişlidir (şak diye geçmez).  
 3) Bakış: boyun/baş, hareket yönüne önceden döner (köşeyi dönmeden önce yeni yöne bakar), yanından/yakınından geçen  
    ya da beliren oyuncuya döner, sonra yumuşakça normale döner.
  
Kurulum: `kızyurume` mesh'inin AnimMode'u AnimBlueprint, AnimClass = KizAnimInstance (Python ile ayarlanır).

**FKizAnimKare:** Proxy'ye geçen anlık değerler (oyun iş parçacığında doldurulur, çalışan iş parçacığında okunur).

<details><summary>Ayarlar (2)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.kiz.kolduz` | 12.0 | Kiz: ust kollari govdeye yaklastirma acisi (derece, 0 = kapali). |
| `mahzen.kiz.kafapitch` | -23.0 | Kiz: kafa egimi duzeltmesi (derece, eksi = asagi, 0 = kapali). |

</details>

<details><summary>Komutlar (2)</summary>

- `mahzen.kiz.animdurum`: Kizin animasyon ornegi durumunu loga yazar.
- `mahzen.kiz.bakis`: Kizin bakisini zorlar: &lt;yaw> &lt;pitch> derece (yaw + = kizin sagi). 'kapat' ile normale doner.

</details>

### KizSesSistemi
*710 satır*

Kızın yakın sesleri ve "sessiz kal" sistemi. YEREL, replikasyonsuz, RPC'siz: her oyuncunun makinesi yalnız KENDİ durumunu izler.
  
1) KAHKAHA (yer belirleyici): kız oyuncunun `mahzen.KahkahaYaricap` (varsayılan 300 cm) çapı içindeyken kızın GERÇEK konumundan,  
   kulaklıkta o yönden (binaural) aralıklı kahkaha duyulur. Yarıçap içinde kim varsa (her oyuncu kendi makinesinde) duyar.
  
2) SHUT UP (yalnız AGRESİF modda): oyuncu mikrofona 4 sn'den uzun süre konuşursa ya da çok yüksek sesle konuşursa, sağ ya da soldan  
   ani, sert bir kız bağırışı ("SHUT UP!") ve ardından bir patlama duyar. Mikrofon YALNIZ Agresif modda açılır; ses KAYDEDİLMEZ,  
   hiçbir yere GÖNDERİLMEZ, yalnız anlık ses şiddeti (dB) ölçülür. Ayarlardan kapatılabilir (`mahzen.MikAlgila`).
  
Mod bilgisi kızın `GuncelModAdi` değişkeninden reflection ile okunur (AModAtmosferi ile aynı yol). İstemcide bu değişken  
çoğaltılmıyorsa mod boş okunur ve SHUT UP o istemcide çalışmaz (güvenli başarısızlık, log'a yazılır).
  
Ses varlıkları (Content/Audio/Kiz): Kahkaha_1..5, Sus_Bagir, Sus_Patlama. Eksikse sistem sessiz kalır (log'a yazar).
  
Konsol: mahzen.Kahkaha, .KahkahaYaricap, .KahkahaSeviye \| mahzen.MikAlgila, .MikHassasiyet, .SusKonusmaSn, .SusBeklemeSn,  
        .SusSeviye, .SusPatlamaGecikme, .SusHerMod (test) \| test: mahzen.KahkahaTest, mahzen.SusTest, mahzen.MikTest [sn].

<details><summary>Ayarlar (15)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.Kahkaha` | 1 | 1: kiz yaricap icindeyken kahkaha (yer belirleyici), 0: kapali. |
| `mahzen.KahkahaYaricap` | 300 | Kahkahanin duyuldugu yaricap (cm): kiz oyuncuya bu kadar yakinsa gulmeye baslar. |
| `mahzen.KahkahaSeviye` | 0.9 | Kahkaha seviyesi (0-1). |
| `mahzen.AmbiyansHayaletSeviye` | 0.3 | Hayalet modunda harita ambiyansinin seviyesi (0-1). |
| `mahzen.AmbiyansGecisSn` | 6.0 | Moddan moda ambiyans seviyesinin degisme suresi (sn). |
| `mahzen.AmbiyansModKapisi` | 1 | 1: haritadaki AmbientSound aktorleri moda gore calar (Hayalet: hic, Takipci: yarisi, Agresif: hepsi), 0: dokunma. |
| `mahzen.MikAlgila` | 1 | 1: Agresif modda mikrofon dinlenir (kayit/gonderim YOK, yalniz anlik ses siddeti), 0: hic acilmaz. |
| `mahzen.MikHassasiyet` | 0.5 | Mikrofon hassasiyeti 0..1. 0 = yalniz yuksek ses sayilir, 1 = fisilti bile konusma sayilir. Ayarlar menusu bunu yazar. |
| `mahzen.SusKonusmaSn` | 4.0 | Kesintisiz bu kadar saniye konusulursa SHUT UP gelir. |
| `mahzen.SusYuksekFark` | 14.0 | Konusma esiginin bu kadar dB USTU 'yuksek ses' sayilir. |
| `mahzen.SusYuksekSn` | 0.6 | Yuksek ses bu kadar saniye surerse SHUT UP hemen gelir. |
| `mahzen.SusBeklemeSn` | 15.0 | Iki SHUT UP arasindaki en az bekleme (sn). |
| `mahzen.SusSeviye` | 1.0 | SHUT UP ve patlama ses seviyesi (0-1+). Ayarlar menusundeki jumpscare ses seviyesiyle (mahzen.JsSesSeviyesi) CARPILIR. |
| `mahzen.SusPatlamaGecikme` | 0.55 | Bagirmadan kac saniye sonra patlama (sn). |
| `mahzen.SusHerMod` | 0 | TEST: 1 = Agresif olmasa da (her modda) mikrofon dinlenir. Shipping'de yok sayilir. |

</details>

<details><summary>Komutlar (4)</summary>

- `mahzen.KizSesDurum`: Kahkaha ve SHUT UP sisteminin o anki durumunu log'a yazar (tani).
- `mahzen.KahkahaTest`: Bir kahkaha calar (kiz varsa onun konumundan, yoksa onunde-solunda 150 cm).
- `mahzen.SusTest`: SHUT UP + patlamayi simdi calar (sag ya da sol).
- `mahzen.MikTest`: mahzen.MikTest [sn]: mikrofonu sn saniye acar, 4 Hz anlik dB ve esigi log'a yazar (kalibrasyon). Mod fark etmez, tetikleme yok.

</details>

### KizAnahtarFirlatma
*1721 satır*

Korku olayı: kız yerdeki bir anahtarı eğilip alır ve oyuncuya doğru fırlatır.  
Anahtar oyuncunun kafasının hemen yanından geçer, geçerken kamera sallanır; sonra yere düşer ve normal  
bir anahtar gibi alınabilir. Hasar vermez.
  
Kurulum: `kızyurume` Blueprint'ine ekle. Mantık sunucuda, animasyon herkeste (Asama çoğaltılır).  
Test: konsol `mahzen.test.firlat` (anahtar yoksa/uzaksa kızın önüne bir anahtar getirir).

<details><summary>Komutlar (2)</summary>

- `mahzen.test.firlat`: Kiz yerdeki bir anahtari alip en yakin oyuncuya firlatir (sartlari atlar).
- `mahzen.test.kapivur`: Kizi oyuncuya en yakin kapinin karsi yuzune koyup kapiya vurdurur (kapi muhurlu olmasa da).

</details>

<a id="b2"></a>
## 2. Yaramaz bebek ve diğer canlılar

### RahatsizBebek
*1292 satır*

**AFenerObjesi:** Bebegin elinden aldigi fener. Fizikle firlatilir, navmesh'e oturur, yeniden bulunana dek oyuncunun feneri acilmaz.  
Oyuncu (herhangi biri) yaklasinca (110 cm) sahibine geri verilir; zaman asimi dolarsa kendiliginden geri verilir  
(kilitlenme olmasin). Yalniz sunucu mantigi calistirir; hareket kopyalanir.

**ARahatsizBebek:** Yaramaz, gicik ve etkilesimli bebek (tek). Kararlar yalniz sunucuda; hareket kopyalanir, sesler multicast.  
Davranislar: bekler, bakar, oyuncu bakmiyorken pesinden gelir (bakilinca donar), ziplayip el fenerini alir ve firlatir,  
yakindaki fizikli esyalari (etiket "Devrilir") devirir, acik kapilari carparak kapatir, gozden uzakta isinlanir.  
Carpismasi yok (oyuncuyu/kizi engellemez). Anahtar/muhur/kasa esyalarina dokunmaz; kilitli/muhurlu kapiyi acmaz.  
Yerlestirme: Tools/Koridor/bebek_yarat.py

### OrumcekAktor
*262 satır*

Ambiyans örümceği: zeminde rastgele gezer, arada durur. Tamamen YEREL ve zararsız:  
çoğaltılmaz, çarpışması yok, öldürmez, yapay zekâ/ses olayı üretmez.
  
Hareket: yürüme animasyonu döngüde oynar; aktör ileri doğru ilerler, zemine ışınla yapışır,  
önünde engel (duvar/kapı) ya da zeminde boşluk varsa rastgele döner. Arada durur (Idle animasyonu).  
Haritaya el ile yerleştirilebilir ya da `mahzen.test.orumcek` ile oyuncunun önüne konur.

<details><summary>Komutlar (1)</summary>

- `mahzen.test.orumcek`: Oyuncunun onune (200 cm) bir ambiyans orumcegi koyar.

</details>

### HayvanSahnesi
*850 satır*

Bahçedeki hayvanlar (yalnız görsel ve ses; her makinede yerel çalışır, ADisMekanYonetici doğurur):  
rehber Labrador, tünemiş/havalanan ve evin üstünde dönen kargalar, kulübenin yanında zincirli köpek,  
kulübeden bir kez kaçışan fareler, baykuş ve gece sesleri. Hiçbiri zarar vermez, çarpışmaz.

<a id="b3"></a>
## 3. Korku anları

### MahzenJumpscareAyar
*446 satır*

Yeni jumpscare sahnesi ayarları (29.11). Editörde: Edit > Project Settings > Game > "Mahzen Jumpscare";  
kayıt Config/DefaultGame.ini [/Script/MyProject2.MahzenJumpscareAyar].  
Kızın modeli, dokuları ve sesleri değişmez; yalnız kamera duruşu, baş/çene hareketi, zamanlama ve ekran efektleri.  
Zincir: JumpscareBaslat -> (flaş stili) FlasYerelBaslat -> FlasGuncelle -> YeniSahneGuncelle -> JumpscareBitir/OlumEkraniGoster.

### JumpscareOnizleme
*543 satır*

Jumpscare ÖNİZLEME aktörü (29.11): sahneyi editörde GÖREREK ve ELLE ayarlamak için.
  
Kullanım: Place Actors > "Jumpscare Onizleme" ile haritaya at. Aktörün kamerası = yakalanan oyuncunun gözü, hemşire kameranın önünde durur.  
 - "Onizleme Zamani" kaydırıcısıyla sahneyi saniye saniye gez (0..GelisSn+Supurme). Kız kameraya atılır, sonra kafa eğrilere göre hareket eder.  
 - Eğriler: DonusEgrisi (X=yaw°, Y=roll°, Z=pitch°; + yaw = yüz izleyicinin soluna döner), KonumEgrisi (X=yan cm, Y=dikey cm, Z=mesafe oranı),  
   CeneEgrisi (0-1 çene). Eğri asset'ine çift tıklayıp Curve Editor'da tuş ekle/sürükle; önizleme anında güncellenir.  
   Zaman ekseni = geliş bittikten sonraki saniye (0 = kız kameraya vardığı an).  
 - Aynı eğriler oyunda (Config: bEgrilerKullan) kullanılır: ayarladığın hareket aynen oynar.  
 - Kamerayı yüz yüze görmek için: aktörü seç, viewport'ta sağ tık > "Pilot 'JumpscareOnizleme'" ya da kamera bileşenini seçip viewport sol üst menüsünden bak.  
Blueprint'e türetebilirsin (Blueprintable).

### HalusinasyonYonetici
*309 satır*

Halüsinasyonların ZAMANLAYICISI — yalnız sunucuda (ya da tek oyunculuda) çalışır.
  
Kural: oyuncu sayısından BAĞIMSIZ olarak her 200 sn'lik pencerede en çok 3 halüsinasyon.  
Pencere başında 3 rastgele zaman seçilir; her zaman geldiğinde yaşayan oyunculardan biri RASTGELE seçilir  
(aynı oyuncu üst üste 3 kez de seçilebilir) ve ona `ClientIste` gider. Oyuncu bileşeni "doğru anı"  
(koridorda, karşıya bakarken) bekler ve sonucu `ServerSonuc` ile bildirir:  
 - gösterildi  -> o hak kullanıldı;  
 - olmadı (zaman aşımı) -> 1 sn sonra yine rastgele bir oyuncu denenir; pencere bitene kadar sürer.  
Aynı anda yalnız tek istek açıktır.
  
Ayarlar konsol değişkenleriyle: mahzen.halusinasyon.acik / .pencere / .hak / .ilk_gecikme

<details><summary>Ayarlar (4)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.halusinasyon.acik` | 0 | 0 = halusinasyonlar tamamen kapali (23.12: kullanici istegiyle varsayilan kapali), 1 = acik. |
| `mahzen.halusinasyon.pencere` | 200 | Halusinasyon penceresinin uzunlugu (sn). |
| `mahzen.halusinasyon.hak` | 3 | Her pencerede toplam (tum oyunculara) halusinasyon sayisi. |
| `mahzen.halusinasyon.ilk_gecikme` | 20 | Oyuncular gorulduktan sonra ilk pencerenin baslamasina kadar (sn). |

</details>

### HalusinasyonBileseni
*554 satır*

Halüsinasyon sistemi (oyuncu tarafı): sunucudaki `UHalusinasyonYonetici` bu oyuncuyu seçtiğinde bir istek gelir;  
bileşen "doğru anı" bekler ve o an oyuncunun 1 m önünde, bir anda glitch deseniyle SAHTE bir kız belirtir.  
Belirdiği an yüksek bir uğultu girer, yavaşça azalarak söner.
  
DOĞRU AN (hepsi birden):  
 - Oyuncu KORİDORDA: harita taramasının bölgesi "N. kat koridoru" (oda değil) ve iki yanında yakın duvar var.  
 - Oyuncu KARŞIYA bakıyor: bakış eğimi küçük (yere/tavana değil) ve önü açık (duvara değil).  
 - 1 m ilerisi de koridor, zemin aynı kat, boş, görüş açık.  
 Uygun an gelmezse `ZamanAsimiSn` sonunda sunucuya "olmadı" denir; sunucu başka (rastgele) bir oyuncuyu dener.
  
KURALLAR  
 - Tamamen YEREL: görüntü ve ses yalnız bu oyuncuda; sahte kız hiçbir yere çoğaltılmaz.  
 - Sahte kız (`AHalusinasyonKiz`) hareket etmez, öldürmez, çarpışmaz; gerçek kızı etkilemez.  
 - Ne zaman/kime geleceğini bu bileşen DEĞİL sunucudaki yönetici belirler (200 sn'de 3 kez, rastgele oyuncu).
  
Kurulum: `BP_FirstPersonCharacter`a ekle (bileşen çoğaltılır: Client/Server RPC için).  
Test: konsol `mahzen.test.halusinasyon` (koşulsuz, hemen), `... uzun` (8 sn kalır),  
      `mahzen.test.halusinasyon istek` (sunucu yöneticisinden gerçek istek akışı).

<details><summary>Komutlar (1)</summary>

- `mahzen.test.halusinasyon`: [uzun\|istek] Yerel oyuncunun onunde hemen bir halusinasyon dener (sartlar atlanir). 'uzun': 8 sn kalir. 'istek': sunucu yoneticisinden gercek istek akisi.

</details>

### HalusinasyonKiz
*235 satır*

Halüsinasyon kızı: gerçek kızla AYNI model ve doku, ama yalnız görüntü.
  
- YEREL: asla çoğaltılmaz (bReplicates=false); yalnız onu üreten oyuncunun makinesinde vardır.  
- Hareket etmez, öldürmez, çarpışması yoktur; `AMyCharacter` olmadığı için kızın hedef seçicisi,  
  ölüm kontrolü ya da sunucu mantığı onu görmez. Ses/olay üretmez.  
- Belirme ve kaybolma `M_HalusinasyonKiz` materyalinin `Gorunurluk` ve `Glitch` parametreleriyle  
  yapılan blok blok "glitch" deseniyle olur.
  
Yaşam döngüsü: giriş (glitch ile belir) -> bekleme (arada glitch sıçramaları) -> çıkış (glitch ile sön) -> yok ol.  
Oyuncu çok yaklaşırsa ya da doğrudan uzun süre bakarsa erken çıkışa geçer.

### GorevSurprizleri
*1308 satır*

**UPrimitiveComponent:** Görev sürprizleri (25.11): her oyunda 11 odadan 3-4'ü (tohumla, sunucuda) seçilir; seçilen odanın görevi bitince ya da  
belirli bir olay olunca kısa bir korku/gerilim anı oynar. Seçim `surpriz.&lt;oda>` bayrağı olarak yayılır, herkes aynı listeyi görür;  
etkiler her makinede yerel (ses, sarsıntı, ışık, görsel) çalışır; yalnız mutfak dolaplarını açmak sunucuda yürür.
  
Esinlenen kalıplar: Resident Evil (rahatladığın anda şok), P.T. (ceset, bebek), Amnesia (çıkışı kesen, arkandan gelen şeyler),  
Dead Space (kovuktan çıkan şey), Outlast (kamera/batarya), Silent Hill (telsiz paraziti), Phasmophobia (ışık titremesi).
  
Test: `mahzen.SurprizHepsi 1` (varsayılan GEÇİCİ 1: 11 odanın hepsi seçili), `mahzen.surpriz &lt;oda>` anında oynatır, `mahzen.surpriz liste`.  
Odalar: depo cocuk salon yatak kutuphane ofis guvenlik lavabo mutfak merdiven tapinak

GEÇİCİ (25.11): 1 iken 11 odanın hepsinin sürprizi seçili (kullanıcı tek tek deneyecek). Yayında 0: oyun başına 3-4 rastgele oda.

<details><summary>Ayarlar (9)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.LavaboTest` | 0 | Test: 1 = oyuncuyu lavaboya koyar, 3 sn sonra lavabo.ayna bayragini verir (sahne baslar). |
| `mahzen.SurprizHepsi` | 1 | 1: tum odalarin surprizi acik (test), 0: oyun basina 3-4 rastgele oda. |
| `mahzen.SurprizSesKapali` | 0 | Test: 1 = surpriz sesleri calmaz. |
| `mahzen.CesetKararma` | 0.96 | Ceset jumpscare: ortamin karartma orani 0-1 (yalniz DUNYA kararir, silüet kararmaz; 1 = dunya tam siyah). |
| `mahzen.CesetYuzMesafe` | 28 | Ceset jumpscare: yuz merkezi ile kamera arasindaki mesafe (cm). Kucuk = yuz daha buyuk/yakin. |
| `mahzen.CesetSiluetDuz` | 0.9 | Ceset jumpscare: 1 = yuz duz silüet tonu, 0 = cesedin kendi golgelemesi (0-1). |
| `mahzen.CesetSiluetParlak` | 0.16 | Ceset jumpscare: silüetin duz parlakligi (0-1). Yuksek = silüet daha belirgin. |
| `mahzen.CesetSiluetIsik` | 0 | Ceset jumpscare: silüetin arkasindaki zayif kenar isiginin siddeti (cd). 0 = isik yok. |
| `mahzen.SurprizDongu` | TEXT("") | Test: surprizi surekli oynat (oda adi veya hepsi). Bos = kapali. |

</details>

<details><summary>Komutlar (2)</summary>

- `mahzen.surpriz`: mahzen.surpriz &lt;oda\|liste>: odanin surprizini hemen oynatir (depo cocuk salon yatak kutuphane ofis guvenlik lavabo mutfak merdiven tapinak).
- `mahzen.CesetJumpscare`: Lavabo cesedinin jumpscare saldirisini hemen oynatir (yalniz gelistirme surumu).

</details>

### KoridorHareketli
*199 satır*

Koridor ambiyans hareketi: kendi basina hareket eden esyalar (kozmetik, yalnizca yerel gorunum; kopyalama/RPC yok).  
Oyun dunyasinda (PIE/oyun) calisir, editorde sahne degismez. Carpisma ve navmesh etkisi yok.  
Yerlestirme: Tools/Koridor/koridor_hareket.py

<a id="b4"></a>
## 4. Lanet sistemi (Mahzen)

### LanetSistemi
*1903 satır*

**FLanetOda:** Lanetin hapsedildiği (mühürlenen) bir oda.

**ULanetSistemi:** Lanet görselleri (11.12 prototipi).
  
Bir oda mühürlendiğinde içine hapsedilen lanet görünür hâle gelir:  
oda soluk yeşil, yerden yükselen bir sisle dolar ve hafif yeşil bir  
dolgu ışığı yanar. Mantık mühür sistemine DOKUNMAZ; yalnız kapıların  
`bMuhurlenmis` + `GerekliMuhurAdi` durumunu okur. Odaların sınırları  
UMahzenHaritaAltSistemi'nin bölge ızgarasından gelir.
  
Ayarlar canlı: mahzen.Lanet.* CVar'ları. Test: mahzen.LanetTest &lt;oda\|hepsi\|temizle>.

**FSalinan:** Asılı buhurdanların sarkaç salınımı (her buhurdan kendi fazıyla; asıldığı an büyük, sonra hafif salınımda kalır).

<details><summary>Ayarlar (25)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.Lanet.SisRenk` | 4 | Lanet sisi rengi. 0: koyu bordo, 1: kan kirmizi, 2: eski hastalikli yesil, 3: gri-beyaz gercek duman (varsayilan). Canli degisir. |
| `mahzen.Lanet.Nefes` | 0.35 | Lanet sisinin yavas 'nefes alma' genligi (0 = kapali). Parlaklik ve isik bu kadar kabarip soner. |
| `mahzen.Lanet.NefesHiz` | 1.5 | Nefes hizi (rad/sn). 1.5 = yaklasik 4 sn'de bir kabarir. |
| `mahzen.Lanet.Etkin` | 1 | 1: muhurlenen odalar yesil lanet sisiyle dolar. 0: kapali (var olan sis yavasca cekilir). |
| `mahzen.Lanet.Sure` | 4.5 | Sisin odayi doldurma suresi (sn). |
| `mahzen.KapiKontur` | 0 | 1: kapilarin eski beyaz etkilesim konturu (custom depth) acik kalir. 0: her kare kapatilir (varsayilan). |
| `mahzen.Lanet.TasmaMesafe` | 45 | Lanetin duvardan koridora tasma derinligi (cm). Canli ayar: bolgeler kendiliginden yeniden hesaplanir. |
| `mahzen.Lanet.TasmaDuvarPayi` | 0 | Oda hucrelerinin gercek duvar yuzune uzakligi (cm). Izgara 50 cm oldugu icin tasma mesafesinden once eklenir. |
| `mahzen.Lanet.TasmaPlato` | 0.5 | Tasma derinliginin yuzde kacinda siddet tam kalir (0.65: ilk %65 tam, sonrasi sonuyor). |
| `mahzen.Lanet.TasmaSure` | 8 | Muhurlenen odanin lanetinin koridora tam tasma suresi (sn). |
| `mahzen.Lanet.Yogunluk` | 1.4 | Yerden yukselen (yukseklik) sis yogunlugu. |
| `mahzen.Lanet.Hava` | 0.18 | Odanin tamamina yayilan ince sis yogunlugu. |
| `mahzen.Lanet.Dusus` | 600 | Yukseklik sisinin yukari dogru incelmesi (buyuk = daha duz/yuksek). |
| `mahzen.Lanet.Seviye` | -0.45 | Sisin yigildigi seviye (-1 zemin, 0 oda ortasi). |
| `mahzen.Lanet.Parilti` | 0.035 | Sisin kendi isigi (karanlik odada gorunsun diye). 0-1. |
| `mahzen.Lanet.AsiliIsik` | 40 | Kapiya asili buhurdanin mum alevi isigi (candela). 0: isik yok. |
| `mahzen.Lanet.EsikIsik` | 140 | Mühürlü kapının dışındaki yeşil eşik ışığının şiddeti (candela). |
| `mahzen.Lanet.Isik` | 2.5 | Odaya konan golgesiz yesil dolgu isigi (kandela). 0: isik yok. |
| `mahzen.Lanet.AcilisTesti` | 0 | 1: oyun acilinca 1. Kat Cocuk Odasi kapilari acilir ve cantaya muhuru verilir (test). Yayindan once 0. |
| `mahzen.Sarf.CocukOdasi` | 0 | 1: tum sarf esyalari (cakmak, gaz, pil, panzehir) 1. Kat Cocuk Odasi zeminine dizilir (test). 0: normal dagilim. Oyun baslamadan ayarla. |
| `mahzen.Lanet.GorusMesafe` | 2200 | Uzak lanetli odalarin sis/isik/duman cizimi ve benzetimi bu mesafeden (cm) uzakta durur. 0 = kapali. |
| `mahzen.Lanet.Kaynak` | 1 | 1: lanet, mühürlenen kapinin icinde bir buhurdandan BUYUYEN sis olur (13.12). 0: eski oda-geneli sis. |
| `mahzen.Lanet.Salinim` | 3.5 | Askida duran buhurdanin surekli salinim acisi (derece). 0: sallanmaz. |
| `mahzen.Lanet.SalinimItme` | 11 | Buhurdan asilirken verilen ilk salinim acisi (derece); ~2.5 sn'de sonumlenir. |
| `mahzen.Test.KizBebekYok` | 0 | 1: oyun acilisinda kiz ve bebek (haritadakiler) kaldirilir, mekanik testi icin. 0: normal. Oyun baslamadan ayarla. |

</details>

<details><summary>Komutlar (1)</summary>

- `mahzen.LanetTest`: mahzen.LanetTest &lt;oda adi parcasi \| hepsi \| temizle> — odayi elle lanetler/geri alir (mühüre dokunmaz). Argumansiz: odalari loga yazar.

</details>

### LanetBuhurdan
*588 satır*

Lanet Buhurdanı (13.12 prototipi): zincirli tütsü kabı gibi duran, yakılınca  
KAYNAĞINDAN duman püskürten ve çevresinde büyüyen bir lanet sisi başlatan nesne.  
Sis oda geneline aynı anda dolmaz; buhurdandan başlayıp yarıçapı büyür.
  
Test: `mahzen.Lanetle` (haritadaki buhurdanları yakar; yoksa bakılan yere bir tane koyar),  
`mahzen.Lanetle temizle` (söndürür). Ayarlar: mahzen.Sis.* CVar'ları.

<details><summary>Ayarlar (6)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.Sis.Yaricap` | 650 | Buhurdan sisinin en buyuk yaricapi (cm). Oda boyutuna gore. |
| `mahzen.Sis.Sure` | 25 | Sisin en buyuk yaricapa ulasma suresi (sn). |
| `mahzen.Sis.Yogunluk` | 0.9 | Yerden yukselen sis yogunlugu. |
| `mahzen.Sis.Hava` | 0.14 | Hacmin tamamina yayilan ince sis yogunlugu. |
| `mahzen.Sis.Parilti` | 0.04 | Sisin kendi isigi (karanlikta gorunsun). 0-1. |
| `mahzen.Sis.Isik` | 3.0 | Sisin ortasindaki golgesiz yesil isik (kandela). 0: yok. |

</details>

<details><summary>Komutlar (3)</summary>

- `mahzen.MuhurVer`: mahzen.MuhurVer [mühür adı] — oyuncunun çantasına mühür ekler (test). Varsayılan: 1. Kat Çocuk Odası mührü.
- `mahzen.KapiAc`: mahzen.KapiAc [oda adi parcasi] — o odanin kapilarini acar (test). Varsayilan: '1. Kat Çocuk'.
- `mahzen.Lanetle`: mahzen.Lanetle [temizle] — Lanet Buhurdanlarini yakar; haritada yoksa bakilan yere bir tane koyup yakar.

</details>

### LanetTasma
*287 satır*

**ALanetTasmaDumani:** Lanetin duvarlardan koridora TAŞMASI (15.12): lanetli odanın koridora sızan bölgesinde alçak, yeşil, kıpırdayan duman.  
Yalnız görüntü (replikasyon yok, her makinede yerelde çizilir). Hasar mantığı ULanetSistemi::TasmaSiddeti + UCanBileseni'nde.  
Noktalar ve ağırlıklar ULanetSistemi'nden gelir: ağırlığı büyük hücrelerde daha sık ve daha büyük puf doğar,  
böylece sınırı yumuşak, merkezi yoğun bir kuşak oluşur (koridorun yaklaşık yarısı).  
Materyal: /Game/Lanet/M_YesilDuman (AYesilDuman ile ortak).

LanetSistemi.cpp: lanet sisi rengi (mahzen.Lanet.SisRenk) ve yavas "nefes" (16.12)

<details><summary>Ayarlar (5)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.Lanet.TasmaDumanYogunluk` | 0.2 | Koridora tasan lanet dumaninin yogunlugu (puf/sn carpani). 0 = gorunmez (hasar surer). |
| `mahzen.Lanet.TasmaBosluk` | 0.5 | Tasan dumanda bosluk miktari 0..1 (0: bosluk yok, 1: cok bosluk). Gorus hatti tamamen kapanmasin. |
| `mahzen.Lanet.TasmaYakinMesafe` | 250 | Kameraya bu mesafeden yakin dumanlar yumusakca saydamlasir (cm); oyuncunun onu bos kalir. 0 = kapali. |
| `mahzen.Lanet.TasmaDumanOpaklik` | 0.35 | Tasan duman bulutlarinin opakligi (0..1). Kucuk = daha seffaf, ust uste binerek birikir. |
| `mahzen.Lanet.TasmaDumanParlama` | 0.12 | Tasan dumanin kendi kendine parlamasi (koridor karanliginda gorunsun). |

</details>

### YesilSis
*524 satır*

YEŞİL SİS (16.12): yukarıdan sarkan yoğun limon yeşili sis, seyrelip zeminde KALICI duran ince sis.  
Yalnız görüntü: replikasyon yok, RPC yok, kayıt sistemine ve oyun mantığına dokunmaz; her makinede yerelde çizilir.
  
Zaman akışı (Geliş Süresi 16 sn iken; süre değişirse orantılı ölçeklenir):  
  0-2 sn  : neredeyse hiçbir şey, çok hafif kıpırtı  
  2-4 sn  : tavandan ilk kalın kütle sarkar  
  4-8 sn  : en yoğun ve en parlak an  
  8-12 sn : sis aşağı çöker, ipliksi ve kıvrımlı olur  
  12-16 sn: yoğunluk hızla düşer, zemine yakın çöker  
  16 sn + : KALICI HAL, zirvenin ~%15'i, bel hizasına kadar ince sönük sis; kendiliğinden ASLA bitmez.  
Kalkması: yalnız `mahzen.SisTemizle` (3-5 sn'de şeffaflaşıp kapanır). Parçacık havuzu sabittir, bellek şişmez.  
Materyal: /Game/Lanet/M_YesilDuman (ortak, prosedürel ipliksi duman); renkler burada limon yeşili olarak verilir.  
Test komutları: mahzen.SisBaslat, mahzen.SisTemizle, mahzen.SisDurum.

<details><summary>Ayarlar (3)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.Sis.YakinMesafe` | 200 | Kameraya bu mesafeden (cm) yakin sis puflari yumusakca kaybolur; onu bos kalir. 0 = kapali. |
| `mahzen.Sis.GorusMesafe` | 3200 | Kamera sis merkezinden bu mesafeden (cm) uzaktaysa sis cizilmez ve benzetimi durur (zaman cizelgesi akmaya devam eder). 0 = kapali. |
| `mahzen.Sis.SimMesafe` | 1600 | Bu mesafeden uzakta VE ekranda gorunmuyorsa benzetim durur; yaklasinca/gorununce kaldigi yerden devam eder. |

</details>

<details><summary>Komutlar (3)</summary>

- `mahzen.SisBaslat`: Oyuncunun 2 metre onunde yesil sisi giris animasyonuyla baslatir.
- `mahzen.SisTemizle`: Yesil sisi yavasca (varsayilan 4 sn) seffaflastirip kapatir. Kalici hali kaldirmanin TEK yolu.
- `mahzen.SisDurum`: Yesil sis durumunu (zaman, yogunluk, parcacik sayisi) yazar.

</details>

### YesilDuman
*973 satır*

**AYesilDuman:** "Yeşil Duman": duman tüpü patlayınca çıkan yoğun, nane yeşili duman. SADECE GÖRÜNTÜ efekti.  
Ağ eşitlemesi yok (RPC/replikasyon yok): her makinede yerelde görünür, oyun işleyişine dokunmaz.
  
Yapı: kameraya dönük yumuşak sprite'lar (UInstancedStaticMeshComponent, düzlem mesh), CPU'da simüle edilir.  
Zaman akışı ~27 sn'lik referans süreye göre kurulu; "Sure" ayarı bunu ölçekler.  
Materyal: /Game/Lanet/M_YesilDuman (Tools/YesilDuman/materyal_kur.py ile üretilir).
  
Test: `mahzen.YesilDuman [Boyut] [Sure]` — bakış yönünün 2 m önünde dumanı başlatır.

**FOdaAyar:** Oda modu (başlık değiştirmeden aktör etiketleriyle): kaynaktan çıkıp odayı tamamen doldurur, kalıcıdır.  
 Etiketler: "OdaYaricap:&lt;cm>", "OdaZemin:&lt;Z>", "OdaTavan:&lt;Z>".

**FKapiDurum:** Odanın kapı(lar)ının açık/kapalı durumu (yalnız oda modu). Kapı aktörleri "GerekliMuhurAdi" = "&lt;oda> mührü" ile bulunur.

**FAkis:** Kaba 3B akışkan ızgarası (Stable Fluids, hücre merkezli): kaynak jeti, yoğunluk gradyanından genleşme,  
 basınç izdüşümü (sıkıştırılamazlık), engeller (duvar/mobilya/kapı) ve oyuncunun itmesi.  
 Yalnız oda modunda çalışır; başlık değiştirmemek için aktör verisi bu dosyada tutulur.

LanetSistemi.cpp: lanet sisi rengi (mahzen.Lanet.SisRenk) ve yavas "nefes" (16.12)

<details><summary>Ayarlar (5)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.Lanet.DumanParlamaCarpan` | 0.3 | Oda dumaninin kendi parlamasi carpani. 1 = varsayilan, kucuk = daha koyu (isik alarak gorunur). |
| `mahzen.Lanet.OdaDumanOpaklik` | 0.25 | Oda ici duman parcaciklarinin opaklik carpani (16.12: sis agirlikli gorunum). 1 = eski yogun duman. |
| `mahzen.Duman.KapiZorla` | -1 | Hata ayıklama: -1 = kapı durumunu otomatik oku, 0 = kapalı say, 1 = açık say. |
| `mahzen.Duman.Izgara` | 0 | Yesil Duman: 1 = akiskan izgarasi (deneysel, dar alanda kalabilir), 0 = basit kuvvet modeli (odayi doldurur). |
| `mahzen.Duman.Genlesme` | 2.5 | Yesil Duman: odayi dolduran genlesme kuvveti (oda modu). |

</details>

<details><summary>Komutlar (1)</summary>

- `mahzen.YesilDuman`: Bakis yonunun 2 m onunde yesil duman baslatir. Kullanim: mahzen.YesilDuman [Boyut] [Sure]

</details>

### YesilIsikYonetici
*190 satır*

Yesil rahatsiz edici isiklari yanip sondurur (kozmetik, yalniz yerel gorunum; replikasyon/RPC yok).  
Haritada 'YesilTitrek' etiketli aktorleri toplar; 'Grp_&lt;n>' etiketi ayni gruptakileri (isik + parlayan mesh) birlikte surer,  
'Desen_&lt;0-3>' etiketi deseni secer:  
  0 Dusme: genelde acik, ara sira kisa sonme/kekeleme  
  1 Nefes: yavas sonup parlama  
  2 Bozuk tup: uzun sonuk -> kisa kekeleme -> acik  
  3 Kalp atisi: cift darbe  
Fotosensitivite: en kisa evre 0.12 sn (>~4 Hz kesintisiz yanip sonme yok).  
Mesh'lerin malzemesi 'Parlak' skaler parametresini okuyorsa o da surulur. Yalnizca oyun dunyasinda calisir.  
Yerlestirme: Tools/Koridor/yesil_isik.py

<a id="b5"></a>
## 5. Anahtarlar, kapılar ve oda bilgisi

### AnahtarDagitici
*3080 satır*

**AAnahtarDagitici:** Oda anahtarlarını SOFTLOCK ÜRETMEYECEK şekilde rastgele dağıtır.
  
Neden gerekli: mevcut sistemde oda anahtarları `AnahtarKatman\|2` (1. kat) ve  
`\|3` (2. kat) gruplarına doğuyor; bu gruplar X 608..2527, Y 874..3567 ile  
KATIN TAMAMINI kapsıyor, yani kilitli odaların içini de. Dolayısıyla  
"depo anahtarı salonda, salon anahtarı depoda" durumu üretilebiliyor ve  
oyun bitirilemez hale geliyor.
  
Çözüm: anahtarlar yalnızca KİMLİĞİ BİLİNEN bölgelere konur — serbest alan  
(`AnahtarKatman\|1`, giriş/koridor) ve 20 odaya özel grup (`\|101..\|120`).  
Yerleştirme sırası "ileri erişilebilirlik" kuralını izler:
  
  Her anahtar, YALNIZCA o ana kadar yerleştirilmiş anahtarlarla ulaşılabilen  
  bir bölgeye konur.
  
Bu bir değişmez (invariant): oyuncu anahtarları yerleştirme sırasıyla  
toplayabilir, dolayısıyla zincir hiçbir noktada kopmaz. Kilitlenme  
matematiksel olarak imkânsız hale gelir; rastgelelik korunur.
  
Çalışma anı: `PostInitializeComponents`. Unreal önce TÜM aktörlerin  
PostInitializeComponents'ini çağırıp BeginPlay'leri sonra dağıttığı için,  
`bm_key` kendi ışınlanmasını yapmadan önce `KatmanNo`'su yazılmış olur.  
Böylece Blueprint'e dokunmaya ve BeginPlay sırasına bel bağlamaya gerek kalmaz.

**FSarfTur:** 15.12 sarf eşyası türleri. Ad = çantada görünen ad (anahtarısmı).

<details><summary>Ayarlar (3)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.Sarf.EsitDagit` | 1 | 1: sarf esyalari odalara esit sansla ve oda basina sinirli dagitilir (cekmecesi cok oda ayirt edilmez). 0: bos nokta sayisina gore. |
| `mahzen.Muhur.Kat1Rastgele` | 1 | 1: (yalniz mahzen.Sarf.SadeceKat1=1 iken) 1. Kat muhurleri 1. katta anahtarsiz erisilebilir noktalara rastgele dagitilir. 0: eski konumlar. |
| `mahzen.Sarf.SadeceKat1` | 0 | 1: sarf esyalari ve muhurler yalniz 1. kata konur (test). 0 (varsayilan, 20.12): iki kata dagitilir. Oyun baslamadan ayarla. |

</details>

<details><summary>Komutlar (5)</summary>

- `mahzen.DagitimSim`: mahzen.DagitimSim &lt;adet\|sifirla>: dagitimi &lt;adet> kez simule eder, bolge basina esya sayisini Saved/DagitimSim.csv'ye yazar.
- `mahzen.DagitimKapasite`: mahzen.DagitimKapasite: bolge basina cekmece/kapak/yuzey mobilya sayisini Saved/DagitimKapasite.csv'ye yazar.
- `mahzen.AnahtarYerleri`: mahzen.AnahtarYerleri: anahtar konabilecek bütün yerleri dagitimin kendi kontrolleriyle bolge bolge listeler (Saved/AnahtarYerleri*.csv).
- `mahzen.DagitimMobilya`: mahzen.DagitimMobilya: bolge x mesh mobilya dokumunu Saved/DagitimMobilya.csv'ye yazar.
- `mahzen.AlmaTest`: mahzen.AlmaTest [bas] [adet] [kapali]: esya konabilecek her yerden esyanin gercekten alinabildigini dener (Saved/AlmaTest.csv).

</details>

### MahzenKrokiAyar
*99 satır*

**UMahzenKrokiAyar:** Harita başına anahtar yerleşim kısıtları (K8). DefaultGame.ini:
  
[/Script/MyProject2.MahzenKrokiAyar]  
HaritaKisitlari=(("FirstPersonMap","Kutuphane>Tapinak;Depo>Salon"),("Mahzen_Kroki_B","..."))
  
Değer: "AnahtarOdası>SaklanabileceğiOda;..." (aynı katta). Oda adları Türkçe karakter/büyük  
harf farkından bağımsız. Tablo ya da harita satırı yoksa kısıtsız çalışılır ve log'a uyarı yazılır.

**UMahzenBolgeler:** Koridor bölgeleri (KARAKOL). DefaultGame.ini:
  
[/Script/MyProject2.MahzenBolgeler]  
+Bolgeler=KOR_K1_HOL\|1\|1300\|1900\|2500\|2460\|0
  
Satır: ad\|kat(1/2)\|x0\|y0\|x1\|y1\|kume. Küme 0 = başlangıç koridoru (her zaman erişilebilir);  
küme > 0 = yalnız kilitli koridor geçidi (kapı) anahtarıyla açılan bölge. Üretici: Tools/kroki/karakol_bolge.py.

### KapiGrafi
*365 satır*

**FMahzenKapiGrafi:** Haritadaki bp_kapı aktörlerinden ÇALIŞMA ZAMANINDA kurulan oda–kapı–koridor grafı.
  
Sabit oda kuralları ("Depo yalnız salondan", "Kütüphane yalnız tapınaktan"...) yerine  
erişilebilirlik bu graftan okunur:  
 - Her kapının `gerekenanahtar` adı (kat, anahtar odası) verir; kapı o odanın kapısıdır.  
 - Kapının diğer tarafı: kapı konumu başka bir odanın (OdaMerkez/OdaYariBoyut) 60 cm  
   yakınındaysa o oda, değilse koridor. Yeni krokilerde diğer taraf HER ZAMAN koridordur.  
 - Kenar = (oda bölgesi) &lt;-> (diğer bölge), geçmek için (kat, anahtar odası) anahtarı gerekir.  
 - 2. kat koridoru: iki Merdiven anahtarı (kat 1 + kat 2) birlikte gerekir.  
Koridor/giriş/güvenlik kapıları (kat önekli oda anahtarı taşımayanlar) grafa girmez.

**FBolgeKutusu:** Koridor bölgesi (MahzenBolgeler): ad, kat (0/1), AABB (XY), küme.

### MahzenHarita
*1893 satır*

**FMahzenKapiKaydi:** Izgara taramasında bulunan bir kapı ve birleştirdiği iki bölge.

**FMahzenEsya:** Yerde duran (henüz alınmamış) bir anahtar ya da mühür taşı.

**UMahzenHaritaAltSistemi:** Haritayı oyunun başında bir kez tarar ve odaları (bölgeleri) çıkarır.
  
Yöntem: her katta 50 cm'lik bir ızgara kurulur, her hücrede oyuncu  
kapsülü kadar bir küreyle çarpışma testi yapılır, komşu iki boş hücre  
arasında ayrıca bir küre süpürmesi atılır (ince duvarlardan sızmayı  
engeller). Kalan bağlı bileşenlerin her biri bir "bölge"dir. Tarama  
seviye başında, bütün kapılar KAPALIYKEN yapıldığı için her oda kendi  
bölgesi olarak çıkar; kapılar da bölgeler arası kenarlara dönüşür.
  
Bölge adları hedef noktalarının `AnahtarKatman\|101..120` etiketlerinden  
gelir (AnahtarDagitici ile aynı sıra). Etiketsiz bölgeler koridordur.
  
Buradan "oyun hâlâ bitirilebilir mi" sorusu klasik anahtar-kapı  
erişilebilirlik problemine iner: `KilitlendiMi`.

<details><summary>Ayarlar (2)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.OdaTestModu` | 0 | 1: editörde kapılar kilitsiz (oda oda kontrol). 0: kapalı. |
| `mahzen.OdaTestKizSil` | 0 | 1: OdaTestModu açıkken kız ve bebek de sahneden kaldırılır. 0: kalır (varsayılan). |

</details>

<details><summary>Komutlar (4)</summary>

- `mahzen.harita`: Bolge haritasini, kapilari, esyalari ve kilit durumunu loga doker.
- `mahzen.YeniDagitTest`: Yeni haritalarda anahtarlari N kez yeniden dagitir (varsayilan 50); ozetleri loga yazar.
- `mahzen.tohumtest`: N kez yeniden dagitip kac tanesinin bitirilemez ciktigini loga yazar (varsayilan 100).
- `mahzen.sonu`: Oyun sonu ekranini test eder: 0=jumpscare 1=zafer 2=kilitli kaldin 3=cikmaz

</details>

### MuhurPanosu
*162 satır*

Envanterdeki "Mühürlenen Odalar" sütununun metnini üretir.
  
Neden C++: kural bir odanın KENDİ mührüne değil, o odaya açılan TÜM kapıların  
mühürlenmesine bakıyor (salon depoya, tapınak mutfağa açılıyor). Bunu  
Blueprint'te kurmak 10 oda × 2 kat için onlarca düğüm demek; burada tek  
fonksiyon.
  
Gerçeğin kaynağı seviyedeki kapılar: `bMuhurlenmis == true` olan her  
`bp_kapı`nın `GerekliMuhurAdi` değeri "mühürlenmiş mühür" sayılır. Oyuncunun  
envanterine değil dünyanın durumuna bakar, böylece mühür harcandıktan sonra  
da liste doğru kalır.

<a id="b6"></a>
## 6. Karakol

### KarakolDagitim
*194 satır*

Bir Karakol oyununun bütün dağıtımını tek bir sayıdan (tohum) hesaplar; her oyuncunun bilgisayarında aynı sonuç çıkar. Haritadaki çekmeceleri kendisi bulur, içine gerçekten ulaşılabilen yerleri seçer. Kurallar: [KARAKOL.md](KARAKOL.md).

**FKarCekmece:** Mahzen kuralı (01.01.2027): eşya önce çekmeceye, sonra masa/raf üstüne; yere hiç konmaz. Yer: çekmece kapalıyken iç tabanının ortası.

Karakol dağıtımı: tek tohumdan bütün eşya yerleri. Sıra sabit kalmalı (co-op'ta her makine kendisi hesaplar).

### KarakolDava
*857 satır*

**FKarNesne:** Karakolda toplanan tek bir şey. Dizideki sırası, alınanlar maskesindeki bitidir.

**FKarDagitim:** Bir oyunun bütün dağıtımı. Yalnız tohumdan hesaplanır; her makinede aynı çıkar.

**FKarAdim:** Testçiye ve otomatik sınamaya sıradaki iş.

**AKarakolDava:** Karakol "Kayıp Çocuklar" (01.01.2027). Kızın sakladığı 5 not + 4 eşya + 4 bilgi kâğıdı aranır.  
Ortadaki anahtarlar ilk iki kasete, kasetlerdeki saatler anahtar dolabının gözlerine, oradaki anahtarlar eşyalara ve kalan kasetlere götürür.  
4 eşya bavula girip bavul kapanınca garaj, 5 not bulununca araba anahtarı çıkar; 4 kâğıt nereye gidileceğini söyler.  
Herkes arabaya binince karakol biter. Kararlar sunucudadır; bulunan her şey ekibin ortak malıdır.

<details><summary>Komutlar (2)</summary>

- `mahzen.KarakolDagitimTest`: mahzen.KarakolDagitimTest [adet]: dagitimlari cozer, sonucu loga yazar.
- `mahzen.KarakolTest`: Karakolu bastan sona sinar.

</details>

### KasetIzleyici
*1182 satır*

Karakol'un televizyonu, kaset listesi, canlı kayıt sahneleri, şifreli anahtar dolabı, kızın dört eşyasını alma ve bavula koyma. 21 sahnenin anlatımı: [KARAKOL.md](KARAKOL.md).

**FKasetIpucuYeri:** Kizin ya da bebegin isaret ettigi yerler: oda adi, dunya yeri, esyanin yonu.

**FIpucu:** Ipuclu kaset: kritik esyanin odadaki yeri ve ona bakilan/gosterilen anlar. Kim: 1 kiz bakar 2 kiz eliyle gosterir 3 bebek gosterir

**SSaatYazi:** Saat eldeyken arkasindaki yazi.

<details><summary>Ayarlar (4)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.KasetAcilis` | 0 | Karakol acilinca 21 kaydin hepsi kendiliginden gelsin (1/0, yalniz inceleme icin). |
| `mahzen.SaatIsik` | 60 | Eldeki cep saatini aydinlatan kucuk isik. |
| `mahzen.KasetTohum` | -1 | Kaset secimini sabitler (deneme icin); -1: her oyunda farkli. |
| `mahzen.DolapLamba` | 60 | Anahtar dolabinin ustundeki lamba. |

</details>

<details><summary>Komutlar (4)</summary>

- `mahzen.Kaset`: mahzen.Kaset [no]: kaset listesini acar ya da o kaseti oynatir; 0 listeye doner.
- `mahzen.KasetKare`: mahzen.KasetKare [no\|0] [adet]: kasetten esit aralikli kareleri Saved/Karakol/kaset altina yazar.
- `mahzen.KasetOlc`: Butun kasetlerde bebek ve ellerin kareden kareye ani sicramasini olcer.
- `mahzen.DolapDene`: Dolap testi: ac N \| gir DDDD \| kapat \| yaz

</details>

### SelimGiris
*391 satır*

Karakol'un açılışındaki konuşma, Selim'in masasında çalışması, mimikleri, sigarası, dumanı ve masasından kalkması. Her makine kendi kopyasını gösterir; sunucu yalnız oyuncuları masanın karşısına taşır. Ayrıntı: [KARAKOL.md](KARAKOL.md).

**SSelimYazi:** Üstte ve altta siyah şerit, altta söylenen söz.

Memur Selim (yaka 417): Karakol'un açılışındaki yüz yüze konuşma, sonra masasında çalışması.  
Her makine kendi kopyasını gösterir; sunucu yalnız oyuncuları masanın karşısına taşır.  
KATİL OLDUĞU HİÇBİR YERDE BELLİ EDİLMEZ (finale kadar).

<details><summary>Ayarlar (2)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.SelimGiris` | 1 | Karakol açılışında Selim'le konuşma: 1 açık, 0 kapalı. |
| `mahzen.SelimIsik` | 1 | Konuşma sırasındaki masa ışığının çarpanı. |

</details>

<details><summary>Komutlar (2)</summary>

- `mahzen.SelimBaslat`: Selim'in konusmasini bastan oynatir.
- `mahzen.SelimSigara`: Selim hemen bir sigara yakar.

</details>

<a id="b7"></a>
## 7. Oyuncu

### ElBileseni
*1270 satır*

**UElPoseableMesh:** Oyuncunun gerçek eli/kolu: MetaHuman (MH_Kiz) gövdesinin yalnız kolları birinci şahıs kamerasına bağlanır.
  
 - Animasyon blueprint'i YOK: kollar kodla çözülür (iki kemikli IK) ve parmaklar bükülür.  
 - Sağ el feneri tutar (fener modelinin sapına kilitli; fenerin sarkma/sallanması ele de yansır).  
 - Sol el boşta hafifçe sallanır; bir şeyle etkileşince nesneye uzanır, tutar/iter/basar, nesne hareket ederse onunla gider  
   (çekmece açılırken el çekmeceyle gelir), sonra geri çekilir.  
 - Yalnız YEREL oyuncuda oluşur (AGorevYoneticisi::Tick garantiler); başkaları görmez.
  
Tuzak: Poseable mesh'in bileşen-uzayı dönüşümleri bir sonraki yenilemede güncellenir; bu yüzden kemik dönüşümleri kendi  
ileri kinematiğimizle hesaplanıp YEREL dönüşümler olarak yazılır (UElPoseableMesh::YerelYaz).

UAL/Mixamo kliplerinden çıkarılan parmak kıvrımı (Tools/Klip/el_klip_cikar.py)

<details><summary>Ayarlar (3)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.ElleriGizle` | 1 | 1: el/kol modeli kadrajdan gizli, 0: gorunur. |
| `mahzen.el.klip` | 1 | 1: etkilesim parmak kivrimlari hazir klip verisinden (UAL/Mixamo), 0: sabit pozlar. |
| `mahzen.el.klipKonum` | 1 | 1: etkilesimde bilek yolu Mixamo klibinden (yay/varis/geri cekilis), 0: sade IK yayi. |

</details>

<details><summary>Komutlar (8)</summary>

- `mahzen.el.goster`: mahzen.el.goster &lt;0\|1>: MetaHuman kollarini ac/kapat (varsayilan 0 = kapali).
- `mahzen.el.olcek`: mahzen.el.olcek &lt;f>: MetaHuman kollarinin boyutu (varsayilan 1.35).
- `mahzen.el.kolcarpan`: mahzen.el.kolcarpan &lt;f>: Remy sol kolunun gövdeye göre büyütme çarpanı (uzanma menzili; varsayılan 1.5).
- `mahzen.el.dolgu`: mahzen.el.dolgu &lt;candela>: ellerin dolgu isigi siddeti (varsayilan 40).
- `mahzen.el.spekuler`: mahzen.el.spekuler &lt;0..1>: fenerin yansima (spekuler) katkisi (varsayilan 0.25).
- `mahzen.el.kayma`: mahzen.el.kayma &lt;x> &lt;y> &lt;z>: govdeyi kameraya gore kaydirir.
- `mahzen.el.uzat`: mahzen.el.uzat [poz 0-5]: nisan alinan yone (3 m) sol eli uzatir (test).
- `mahzen.el.durum`: Ellerin dunya konumunu ve kameraya gore yerlesimini loga yazar.

</details>

### ElKlipVerisi
*249 satır*

OTOMATIK URETILDI: Tools/Klip/el_klip_cikar.py. Parmak kivrimi (UAL) + bilek yoruntusu (Mixamo). Elle duzenleme.

### KullanmaAnim
*463 satır*

Birinci şahıs kullanma animasyonları (24.12): şırınga, çakmak gazı, fener pili, laneti as / yak / al, anahtarla kilit açma.  
Kol sistemi UElBileseni'nindir (iki kemikli IK + parmak bükme). Eller yalnız bu animasyonlar sürerken görünür.  
Bütün konumlar kamera uzayında cm: X ileri, Y sağ, Z yukarı. Etki (RPC) hareketin temas anında çağrılır; hareket yarıda kesilirse etki de olmaz.

<details><summary>Ayarlar (3)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.KullanmaAnim` | 1 | 1: esya kullanirken el animasyonu oynar, 0: etki aninda olur (animasyon yok). |
| `mahzen.KullanmaIsik` | 9 | Kullanma animasyonunda elleri aydinlatan zayif isik (candela). |
| `mahzen.KullanmaDondur` | -1 | Test: >= 0 ise animasyon bu saniyede donar. |

</details>

<details><summary>Komutlar (1)</summary>

- `mahzen.KullanmaTest`: mahzen.KullanmaTest &lt;1-7>: kullanma animasyonunu etkisiz oynatir (1 panzehir 2 gaz 3 pil 4 yak 5 as 6 al 7 kilit).

</details>

### MhBeden
*784 satır*

Tam gövde MetaHuman (MH_Kiz) birinci şahıs gövdesi + Quaternius UAL animasyonları (retarget edilmiş, /Game/UAL/MH).
  
AnimBP YOK: animasyon örnekleri UAnimSequence::GetBoneTransform ile alınır, yürüme/koşma/bekleme arası yumuşak geçişle ve  
etkileşim (uzan/al/it/bas) üst-gövde örtüsüyle karıştırılıp poseable mesh'e yazılır. Gövde, baş kemiği (göz) kamerayla  
çakışacak biçimde her karede yerleştirilir (kamera-baş kilidi); baş/boyun ölçeği ~0 olduğundan kamera içeriden görmez.  
Yalnız yerel oyuncuda oluşur. mahzen.mh.goster 0/1 ile açılıp kapanır.

<details><summary>Ayarlar (2)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.YerelGovdeGizle` | 0 | 1: yerel oyuncunun gövdesi/sağ kolu kadrajdan gizli, 0: görünür. |
| `mahzen.YerelKolGizle` | 0 | 1: yerel oyuncunun Remy kolları kadrajdan gizli, 0: görünür. |

</details>

<details><summary>Komutlar (5)</summary>

- `mahzen.mh.kol`: mahzen.mh.kol &lt;pitch> &lt;yaw> &lt;roll>: Remy sag kolunun omuzda ek donusu (derece, bilesen uzayi).
- `mahzen.mh.fenerrot`: mahzen.mh.fenerrot &lt;pitch> &lt;yaw> &lt;roll>: fener modelinin eldeki ek donusu (derece).
- `mahzen.mh.fenerofset`: mahzen.mh.fenerofset &lt;ileri> &lt;sag> &lt;yukari>: fener modelinin avuca gore kaymasi (cm, kamera uzayi).
- `mahzen.mh.ofset`: mahzen.mh.ofset &lt;ileri> &lt;sag> &lt;yukari>: govde kaydirmasi (cm, kamera uzayi).
- `mahzen.mh.goster`: mahzen.mh.goster &lt;0\|1>: tam govde MetaHuman'i ac/kapat.

</details>

### KameraHissi
*265 satır*

Birinci şahıs kamera hissi (AAA korku oyunlarındaki "ağırlık"): yürürken/koşarken baş sallanması, boştayken nefes salınımı,  
koşarken hafif görüş genişlemesi (FOV). Yalnız yerel oyuncuda. Kamera göreli konumuna delta olarak biner  
(önceki delta çıkarılıp yenisi eklenir), böylece başka sistemlerin kamera değişikliklerini bozmaz.  
Konsol: mahzen.kamera.hissi 0\|1 (kapat/aç), mahzen.kamera.siddet &lt;çarpan>.

<details><summary>Ayarlar (2)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.kamera.duvarpayi` | 18 | Kameranin duvara en fazla yaklasabilecegi mesafe (cm). |
| `mahzen.GovdemiGizle` | 1 | 1: kendi govdemizi birinci sahis kamerasinda gizle. 0: goster. |

</details>

<details><summary>Komutlar (2)</summary>

- `mahzen.kamera.hissi`: mahzen.kamera.hissi &lt;0\|1>: yurume sallanmasi/nefes/kosu FOV ac-kapat.
- `mahzen.kamera.siddet`: mahzen.kamera.siddet &lt;carpan>: kamera hissi siddeti (1 = varsayilan).

</details>

### CanSistemi
*550 satır*

Can çubuğu (15.12). Lanetli bir odanın koridora TAŞAN lanetine değdikçe can yavaş yavaş azalır (ULanetSistemi::TasmaSiddeti).  
Sunucu hasarı hesaplar, `Can` çoğaltılır; yerel oyuncuda sol altta bir çubuk görünür (hasar alırken ya da can eksikken).  
Can bitince mevcut ölüm akışı çalışır (UEtkilesimSunucu::OlumTamamlandi: ilk can aynı yerde yeniden doğar, son can ölüm).  
Bileşeni ULanetSistemi sunucuda her oyuncu pawn'ına ekler (UCanBileseni::Sagla), blueprint'e dokunulmaz.
  
Ayar (CVar, canlı): mahzen.Can.Hasar (sn başına, tam şiddette), mahzen.Can.Yenilenme, mahzen.Can.YenilenmeGecikme,  
mahzen.Can.Bagisiklik (yeniden doğma sonrası, sn), mahzen.Can.Tani (konum/bölge/şiddet yazdırır).

<details><summary>Ayarlar (4)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.Can.Hasar` | 3 | Tasan lanetin tam siddette (1.0) saniyede kac can goturdugu (toplam 100). Iki yandan tasmada siddet 1.5'a kadar cikar. |
| `mahzen.Can.Yenilenme` | 0.5 | Tasmadan uzakken saniyede dolan can (0 = dolmaz; yalniz panzehir). |
| `mahzen.Can.YenilenmeGecikme` | 8 | Tasmadan cikilinca yenilenme baslamadan once beklenen sure (sn). |
| `mahzen.Can.Bagisiklik` | 10 | Yeniden dogduktan sonra tasma hasarina bagisik kalinan sure (sn). |

</details>

<details><summary>Komutlar (2)</summary>

- `mahzen.Can.Tani`: Oyuncunun konumu, bolgesi, koridor mu, tasma siddeti ve cani.
- `mahzen.Can.Ayarla`: mahzen.Can.Ayarla &lt;0..100>: yerel oyuncunun canini ayarlar (sunucu/tek oyunculu).

</details>

### OyunDestek
*1070 satır*

Profesyonel korku oyunlarında (Alien: Isolation, Outlast, Amnesia, Granny) bulunan ama bizde eksik olan üç sistem (18.11):
  
1) SAKLANMA: uzun boy dolap / gardırobun önünde [V] ile içine girilir, ekranda "kapak aralığı" görünümü, 20 sn nefes ölçeri.  
   Saklanırken kız oyuncuyu ÖLDÜRMEZ (AMyCharacter::KizYuzuGorunuyorMu false döner). Kız oyuncuyu görüyorsa (700 cm, açık görüş)  
   saklanmak reddedilir. Nefes bitince oyuncu dışarı atılır.  
2) GERİLİM GERİ BİLDİRİMİ: kız yaklaştıkça artan, hızlanan kalp atışı (mesafe + görüş), kız moduna geçiş vuruşu.  
   Oyuncu "kız ne durumda" sorusunu sesten anlar.  
3) OTOMATİK KAYIT: bir oda mühürlendiğinde (GameInstance.MuhurlenmisOdaSayisi artınca) UOyunDurumu::Kaydet çağrılır;  
   "Devam Et" en son mühürden başlar. Ekranda kısa "KAYDEDİLDİ" bildirimi.
  
Yalnız yerel oyuncu, yalnız Oynanis kipi, yalnız bağımsız/host (istemci saklanamaz: ölüm sunucuda hesaplanır).  
Konsol: mahzen.Gerilim 0/1, mahzen.Saklan 0/1, mahzen.OtoKayit 0/1, mahzen.SaklanTest (en yakın dolaba saklan/çık).

<details><summary>Ayarlar (11)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.Gerilim` | 1 | 1: kiz yaklasinca kalp atisi + mod vurusu. |
| `mahzen.Saklan` | 1 | 1: [V] ile dolapta saklanma. |
| `mahzen.OtoKayit` | 1 | 1: oda muhurlenince otomatik kayit. |
| `mahzen.SaklanNefes` | 20 | Dolapta en fazla kalma suresi (sn). |
| `mahzen.YorgunNefes` | 1 | 1: uzun yurumede nefes nefese kalma sesi, 0: kapali. |
| `mahzen.YorgunSure` | 7 | Kesintisiz yurume bu kadar saniyeyi asinca nefes nefese kalma sesi baslar. |
| `mahzen.KendiAdim` | 1 | 1: oyuncunun kendi adim sesi duyulur, 0: sessiz. |
| `mahzen.FonSeviye` | 0.5 | Harita fon sesi, 0 kapali. |
| `mahzen.FonGerilim` | 0.55 | Kiz yaklastikca yukselen gerilim sesi, 0 kapali. |
| `mahzen.Telsiz` | 1 | 1: Karakol acilisindaki telsiz cumlesi, 0: kapali. |
| `mahzen.SessizlikAni` | 1 | 1: fon sesi arada tamamen susar. |

</details>

<details><summary>Komutlar (2)</summary>

- `mahzen.TelsizTest`: Karakol telsiz cumlesini yeniden calar.
- `mahzen.SaklanTest`: En yakin dolaba saklan / cik.

</details>

### Radyo
*368 satır*

**ARadyo:** Telsiz eşyası (20.12). Telsiz odasında 4 tane durur; yakından Q ile alınır (çantaya değil, oyuncunun telsiz bileşenine).  
Konum: haritada "TelsizNoktasi" etiketli ATargetPoint'ler (URadyoBileseni::DunyaKur yerden/masadan ışınla oturtur).

**URadyoBileseni:** Oyuncu pawn'ındaki telsiz + ses sistemi (20.12). Sunucu bileşeni her pawn'a ekler (UCanBileseni gibi).
  
Ses kuralı (her istemcide yerel uygulanır; VOIP paketleri zaten herkese gider):  
 - Normal konuşma: yalnız yakındakiler duyar (mesafe sönümlemeli, 3B).  
 - Telsiz: konuşan da dinleyen de telsiz taşıyorsa ve konuşan T tuşunu basılı tutuyorsa ses haritanın her yerinden, 2B gelir.  
 - Telsizsiz oyuncu telsiz konuşmasını yalnız yakından duyar.
  
Ayar (CVar): mahzen.Radyo.Mesafe (iç mesafe cm), mahzen.Radyo.Dusus (sönüm uzunluğu cm).

<details><summary>Ayarlar (4)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.TekKisilik` | 1 | 1 = tek kisilik surum: co-op dugmeleri gizli, telsiz yok. 0 = co-op ve telsiz acik. |
| `mahzen.Radyo.Mesafe` | 350 | Yakin konusmada sesin tam duyuldugu ic mesafe (cm). |
| `mahzen.Radyo.Dusus` | 1800 | Yakin konusmada sesin sifira indigi sonum uzunlugu (cm). |
| `mahzen.Radyo.AlmaMesafe` | 190 | Telsizi almak icin azami mesafe (cm). |

</details>

<a id="b8"></a>
## 8. Fener, ışık ve görüntü

### FenerPili
*1677 satır*

El fenerinin pili. Telefon şarjı mantığı: dolu başlar, fener AÇIKKEN yavaş  
yavaş azalır, KAPALIYKEN hiç azalmaz. Bitince fener zorla kapanır ve bir daha  
açılmaz (pil dolana kadar).
  
Fenerin açık/kapalı olduğunu `QuantumSpotLight`in görünürlüğünden okur —  
Blueprint'te aç/kapa zinciri zaten sadece `Set Visibility` yapıyor  
(`FenerAcik` bayrağı + Set Visibility). Pil bitince o bayrağı da reflection  
ile false'a çeker, yoksa oyuncunun bir sonraki tuşu "kapat" sayılırdı.
  
ÇOK OYUNCULU: ışığı aç/kapa tuşu yalnız sahibi olan istemcide çalışır. Bu  
bileşen o istemcinin ışık durumunu sunucuya bildirir (`ServerFenerDurumu`),  
sunucu pili TÜKETİR (tek gerçek burada) ve herkese yayar:  
 - `bFenerAcikSunucu`: herkese; diğer oyuncuların ekranında bu pawn'ın feneri  
   görünsün diye ışığı açıp kapatır.  
 - `Yuzde`: yalnız sahibine; HUD ve "pil bitti, ışığı kapat" için.  
Tek oyunculu oyunda hepsi yerelde çalışır, davranış eskisiyle aynıdır.  
Kızın hedef seçicisi (`UKizHedefSecici`) sunucuda `FenerAcikMi()` ve  
`KalanYuzde()` ile her oyuncunun fenerini okur.
  
Ekrandaki gösterge `GostergeSinifi` doluysa YALNIZ yerel oyuncunun  
pawn'ında oluşturulup viewport'a eklenir; Blueprint'te hiçbir bağlantı  
gerekmez.
  
Kurulum: bu bileşeni `BP_FirstPersonCharacter`a ekle, `GostergeSinifi`ni  
`WBP_FenerPili` yap. Fener bileşeni ayrıca aranmaz, sahibin ilk  
SpotLightComponent'i kullanılır.

<details><summary>Ayarlar (32)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.Fener.Sure` | 260 | Fener pilinin dolu halden bosalmasi icin gecen sure (sn). 0 = bilesenin kendi degeri. |
| `mahzen.FenerPilSonsuz` | 0 | 1: fener pili bitmez, 0: pil normal tukenir. |
| `mahzen.FenerModeliGizle` | 1 | 1: el feneri modeli kadrajdan gizli (isik calisir), 0: gorunur. GECICI (25.11). |
| `mahzen.FenerRef` | -1 | Fener kisma referans mesafesi (cm). &lt;=0: bilesendeki deger. Buyuk = yakinda daha cok kisilir. |
| `mahzen.FenerUs` | -1 | Kisma ussu. 2 = her mesafede ayni aydinlik, 1 = yakin yuzey daha parlak (hafif kisma), 0 = kisma yok. |
| `mahzen.FenerCarpan` | 1 | Fener taban siddetine ek carpan (ornek 0.5 = yari parlaklik). |
| `mahzen.FenerHaritaCarpan` | 0.25 | Karakol/Mezbaha/Okul/Otel fener parlaklik carpani (1 = evdeki gibi). |
| `mahzen.FenerBodrumCarpan` | 0.6 | Karakol ve Otel bodrumunda fener parlaklik carpani. |
| `mahzen.FenerMin` | -1 | Kismanin en dusuk orani. &lt;0: bilesendeki deger. |
| `mahzen.FenerGeceGorusu` | 1 | 1: fener kiz yakinken sonerken kisa gece gorusu patlamasi (yesil kamera, parlayan gozler), 0: yok. |
| `mahzen.FenerKizTitreme` | 1 | 1: kiz cok yakinken fener titrer, 0: titreme yok. |
| `mahzen.FenerPilTitreme` | 1 | 1: pil azalinca fener titrer (esik/oran bilesende), 0: pil titremesi yok. |
| `mahzen.FenerSabit` | 1 | 1: fener HER durumda ayni (sabit parlaklik ve koni; Agresif kisma/daralma ve yere bakinca genisleme yok), 0: eski degisken davranis. |
| `mahzen.FenerYereBakis` | 1 | 1: yere bakinca fener alani genisler (genis dolgu isigi), 0: kapali. |
| `mahzen.FenerYereOran` | 1.0 | Yere bakis dolgu isigi carpani (bilesendeki orana ek). 0 = yok, 2 = iki kat. |
| `mahzen.IsikTakimi` | 1 | 1: fener isik takimi (kamera alti dolgu + ortam tabani + sahte sekme) acik, 0: yalniz ana fener + yer dolgusu. |
| `mahzen.AltDolguCarpan` | 1.0 | Kamera alti dolgu isigi carpani (ayardaki yuzdeye ek). |
| `mahzen.OrtamCarpan` | 1.0 | Ortam tabani isigi carpani (ayardaki yuzdeye ek). 0 = ortam isigi yok. |
| `mahzen.SekmeCarpan` | 1.0 | Sahte sekme isigi carpani (ayardaki yuzdeye ek). 0 = yok. |
| `mahzen.FenerProfilOlcek` | 1.0 | Mekan profili siddetlerine ek carpan (ayardaki ProfilSiddetOlcegi'ne EK). Hizli parlaklik denemesi: 0.5 / 2. |
| `mahzen.FenerDolayli` | 0.15 | Fener isiginin Lumen dolayli (sektirme) payi. 1 = fener tum odayi doldurur, 0.15 = oda karanlik kalir, yalniz bakilan yer aydinlanir, 0 = hic sektirme yok. |
| `mahzen.FenerMekanProfil` | -1 | Fener mekan profilini ZORLA: -1 = otomatik, 0 = dar koridor, 1 = normal oda, 2 = buyuk salon, 3 = merdiven. Test icin. |
| `mahzen.EskiPilGostergesi` | 0 | 1: eski sol alt pil gostergesi (WBP_FenerPili) da gorunur, 0: yalniz yeni sag ust halka. |
| `mahzen.FenerLagHizi` | 4.5 | Fener isigi kamera takip gecikmesi (yay kolu rotation lag hizi): dusuk = daha cok gecikme/suzulme, 0 = degistirme. |
| `mahzen.FenerEskiSistem` | 1 | 1: eski sistem (24.09 / Slender): fener konumu ve yonu SABIT, yalniz yay kolu gecikmesi + yurume salinimi hareket ettirir; yuzeye gore yeniden nisan/duvar cekme YOK. 0: sonradan eklenen merkezleme + duvar kontrolu. |
| `mahzen.FenerYurumeSalinim` | 1 | Yurume fener salinimi carpani (0 = kapali, 1 = Slender olcumu, 2 = iki kat). |
| `mahzen.FenerYurumeYaw` | 2.2 | Yurume salinimi yatay genlik (derece). |
| `mahzen.FenerYurumePitch` | 1.6 | Yurume salinimi dikey genlik (derece). |
| `mahzen.FenerYurumeHz` | 1.1 | Yurume salinimi temel frekansi (Hz, tam hizda 1.3 kati). |
| `mahzen.FenerLagKazanc` | 0.6 | Fener gecikme kazanci: 0 = yok, 0.6 = Devour olcumu, 1 = tam yay kolu gecikmesi. |
| `mahzen.FenerDuvarKontrol` | 1 | 1: fener isigi duvarin icine girmesin (kameradan isik konumuna isin), 0: kapali. |
| `mahzen.FenerYakinKis` | 0.3 | Yakin yuzeyde fener siddeti orani (1 = kisma yok). |

</details>

<details><summary>Komutlar (1)</summary>

- `mahzen.PilAyarla`: mahzen.PilAyarla &lt;0-1>: yerel oyuncunun fener pilini ayarlar (test). Ornek: mahzen.PilAyarla 0.1

</details>

### FenerPiliWidget
*135 satır*

Sol altta duran pil göstergesi. Kendi tiki YOK — değer değiştikçe `UFenerPili`  
çağırır (tek tik kaynağı, ana menüde de boşa çalışmaz).
  
UMG Designer'daki widget adları aşağıdakilerle BİREBİR aynı olmalı.  
Sadece `PilCubugu` zorunlu; diğerleri silinse de widget çalışır.

### DevourHud
*285 satır*

Devour (2021 ilk sürüm) tarzı fener göstergesi (29.11): sağ üstte mor parlamalı yuvarlak halka, içinde tebeşirle çizilmiş  
diyagonal fener simgesi. Halka yayı pil yüzdesini gösterir (üstten saat yönünde dolu), fener kapalıyken soluk, pil az iken  
(kırmızı eşik) kırmızıya döner ve yanıp söner. Yalnız oynanış kipinde çizilir. Resim varlığı yok: hepsi çizgi/poligon.

### MahzenFenerAyar
*309 satır*

**FFenerProfilDeger:** Bir mekân profilinin ışık değerleri (şiddet cd, koniler derece, menzil cm).

**UMahzenFenerAyar:** El feneri ana ayarları. Editörde: Edit > Project Settings > Game > "Mahzen Fener".  
Blueprint (BP_FirstPersonCharacter) editörde açılırken çöktüğü için ayarlar buraya taşındı.  
Değerler oyun başlayınca fener ışığına ve FenerPili'ye uygulanır; kaydı Config/DefaultGame.ini'ye yazılır.  
Konsol komutları (mahzen.FenerCarpan / FenerUs / FenerMin) varsa bunların ÜSTÜNE geçer (hızlı deneme için).

### FenerProfilHacmi
*46 satır*

Elle yerleştirilen fener profili hacmi. Oyuncu içindeyken fener bu hacmin mekân profilini kullanır  
(şiddet/koni/menzil: Project Settings > Mahzen Fener > Mekan Profilleri).
  
Otomatik sistem (UMahzenHaritaAltSistemi bölge adı + alanı) çoğu yeri zaten doğru sınıflar; bu hacim  
yalnız ondan ayrılması gereken yerler içindir (ör. koridorun içinde kalan 1. kat merdiveni).  
Editörde: Place Actors > Volumes > Fener Profil Hacmi, sonra Mekan'ı seç.  
Hacim, çarpışma/oyun etkisi olmayan salt-okunur bir bölgedir; replikasyon yok, yalnız yerel ışık okur.

### IsikButcesi
*860 satır*

**UIsikButcesi:** Işık maliyetini sınırlar (kasma önlemi). İki katman:
  
1) ODA ELEME ("1 adım"): harita bölgelere (odalara) ayrılmış durumda  
   (UMahzenHaritaAltSistemi). Oyuncunun bulunduğu bölge ve ona kapı / merdivenle  
   bağlı komşu bölgeler dışındaki hareketli ışıklar tamamen KAPATILIR  
   (SetVisibility). Komşu odalar açık kaldığı için kapı açılınca oda  
   aydınlıktır. Bölge bilinmiyorsa (ızgara hazır değil / oyuncu ızgara dışı)  
   eleme yapılmaz.  
2) GÖLGE BÜTÇESİ: açık kalanlar arasında kameraya en yakın `Maks` ışık ve  
   `Menzil` içindekiler gölge atmaya devam eder.
  
Asla bir ışığı özgün durumundan FAZLA açmaz: yalnız kendi kapattığını geri açar.  
Oyuncuya bağlı ışıklar (el feneri) ve statik ışıklar atlanır.
  
Konsol: `mahzen.IsikButcesi` (0 = kapalı), `.Maks`, `.Menzil`,  
`mahzen.OdaEleme` (0 = oda elemesi kapalı), `mahzen.OdaEleme.Atlama` (kaç kapı ötesi).

**FGorIs:** Işınlar iş parçacığı havuzunda. ParallelFor kullanma: Live Coding yamasında editörü çökertti (31.12).

<details><summary>Ayarlar (7)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.IsikButcesi` | 1 | 1: isik butcesi acik (oda elemesi + golge siniri), 0: kapali. |
| `mahzen.IsikButcesi.Maks` | 4 | Ayni anda golge atabilecek en fazla hareketli isik sayisi. |
| `mahzen.IsikButcesi.Menzil` | 1500 | Bu mesafeden (cm) uzaktaki isik golge atmaz. |
| `mahzen.OdaEleme` | 1 | 1: oyuncunun odasi ve komsu odalar disindaki isiklari kapat, 0: kapali. |
| `mahzen.OdaEleme.Atlama` | 1 | Oyuncunun odasindan kac kapi otesindeki odalarin isigi acik kalsin. |
| `mahzen.GorunurIsik` | 1 | 1: yeni haritalarda gorunmeyen lambalar kapanir, 0: kapali (hepsi acik). |
| `mahzen.GorunurIsik.Dok` | 0 | 1: saniyede bir durum satiri yaz. |

</details>

### KorkuIsikSistemi
*525 satır*

Kız yakınken dünya ışıkları titrer ve ara sıra kısa süre söner (Dead Space / Alien: Isolation tarzı "ışığı geç göster").  
Yalnız "DolguIsigi" etiketli aktörlerin ışıklarına dokunur; yalnız Oynanis modunda, yerel oyuncuda. Taban şiddeti ilk görüldüğünde saklanır.  
Konsol: mahzen.isik.titreme 0\|1, mahzen.isik.titreme.menzil &lt;cm>, mahzen.isik.titreme.siddet &lt;0..1>.

<details><summary>Ayarlar (9)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.isik.titreme` | 1 | 1: kiz gecerken koridor isiklari kirpisir/kararir, 0: kapali. |
| `mahzen.isik.titreme.menzil` | 1200 | Kirpismanin basladigi kiz mesafesi (cm). |
| `mahzen.isik.titreme.yakin` | 550 | Isigin karardigi kiz mesafesi (cm). |
| `mahzen.isik.titreme.siddet` | 1 | Etki carpani (0..1). |
| `mahzen.isik.titreme.mod` | 0 | Test: 0 oyunun modu, 1 Hayalet, 2 Takipci, 3 Agresif derinligi. |
| `mahzen.Anomali` | 1 | 1: yeni haritalarda arada anormal olay olur, 0: kapali. |
| `mahzen.Anomali.EnAz` | 45 | Iki olay arasi en az saniye. |
| `mahzen.Anomali.EnCok` | 95 | Iki olay arasi en cok saniye. |
| `mahzen.KorkuKaranlik` | 0.7 | Karakol: lambalarin bir kismi bu oranda kisik durur (0 kapali). |

</details>

<details><summary>Komutlar (2)</summary>

- `mahzen.AnomaliTest`: 1 karanlik yurur, 2 arkada adim, 3 kapiya vurus.
- `mahzen.isik.durum`: Koridor kararmasi tanisi: kizin bolgesi ve kararan isiklar.

</details>

### AyIsigiSistemi
*163 satır*

Pencere onlerindeki ay isiklari (etiket "AyIsigi": golgesiz, soguk mavi dusuk siddetli SpotLight'lar, 04.12).  
Bu sistem onlari yonetir: Agresif modda soner (kirmizi alarm hissi), diger modlarda cok yavas, hafif dalgalanir (bulut gecisi).  
Etiketler ayrica bu isiklari IsikButcesi ("FenerObjesi") ve elektrik kesintisi ("ElektrikDisi") disinda tutar.  
Siddet carpani: `mahzen.ay.siddet` (1 = haritadaki siddet).

<details><summary>Ayarlar (2)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.ay.siddet` | 1.0 | Pencere ay isiklarinin siddet carpani (0 = kapali, 1 = haritadaki deger). |
| `mahzen.ay.dalga` | 0.10 | Bulut gecisi dalgalanmasi (0..0.5): siddetin +- bu orani. |

</details>

### LambaSalinimi
*102 satır*

Haritadaki golge atan nokta isiklarini cok hafif sallar (tavan lambasi salinimi).  
Her isik kendi fazinda, ~0.15-0.3 Hz ile birkac cm kayar; golgeler "nefes alir".  
Sadece oyun dunyasinda (PIE/oyun) calisir, editorde sahne degismez.

### MahzenGoruntu
*395 satır*

Yerel oyuncunun kamerasına iki görüntü ayarı uygular. Replikasyon yok, yalnız yerel ekran.
  
1) POZLAMA TESTİ  `mahzen.Pozlama`  
   0 = mevcut davranış (bu sistem hiçbir şeye dokunmaz)  
   1 = sabit pozlama (AEM_Manual + `mahzen.Pozlama.Sabit` EV sapması)  
   2 = otomatik ama dar aralık + yavaş adaptasyon (`.Min`, `.Max`, `.Yukari`, `.Asagi`)  
   Aynı noktadan üç modu karşılaştırmak için tasarlandı. Karar verilince değerler sabitlenir.  
   DİKKAT (doğrulanmalı): Manual modda AutoExposureBias etkisi göz uyumu (EyeAdaptation) açık olmayı  
   gerektirebilir (CctvSistemi'nde bu şekilde ölçülmüştü).
  
2) IŞIK KALİTESİ  `mahzen.IsikKalitesi`  
   0 = Standart (Lumen GI kapalı, mevcut proje ayarı), 1 = Yüksek (Lumen GI + Lumen yansıma, kamera PP ile).  
   Maliyet yüksek: 4 oyunculu co-op'ta FPS ölçülmeli. Ayarlar ekranından seçilir (UMahzenAyar).
  
Başka bir sistemin (ör. jumpscare) AutoExposureBias'ı varken bu sistem onu ezmez.

<details><summary>Ayarlar (8)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.Gorunum` | 1 | 1: kameraya fener referans gorunumu (bloom/vinyet/doygunluk/kontrast/grain/kromatik, degerler Mahzen Fener > Gorunum) yazilir, 0: yazilmaz. |
| `mahzen.Pozlama` | 0 | Pozlama testi. 0: mevcut (dokunma), 1: sabit (manual), 2: otomatik ama dar aralik + yavas adaptasyon. |
| `mahzen.Pozlama.Sabit` | 0 | Mod 1: AutoExposureBias (EV). Artir = parlak, azalt = karanlik. Dogrulanmali. |
| `mahzen.Pozlama.Min` | 0.6 | Mod 2: en dusuk parlaklik (AutoExposureMinBrightness). Dogrulanmali (birim projenin luminance araligina bagli). |
| `mahzen.Pozlama.Max` | 0.85 | Mod 2: en yuksek parlaklik (AutoExposureMaxBrightness). Min'in en fazla 2^0.5 (=0.5 EV) kati olabilir: karanlik sahnede pozlama dalgalanmasin. |
| `mahzen.Pozlama.Yukari` | 0.8 | Mod 2: karanliktan aydinliga adaptasyon hizi (AutoExposureSpeedUp). Dusuk = yavas. |
| `mahzen.Pozlama.Asagi` | 0.5 | Mod 2: aydinliktan karanliga adaptasyon hizi (AutoExposureSpeedDown). Dusuk = yavas. |
| `mahzen.IsikKalitesi` | 0 | 0: Standart (Lumen GI kapali), 1: Yuksek (Lumen GI + yansima, kamera post-process ile). Pahali: FPS olc. |

</details>

<a id="b9"></a>
## 9. Ses

### AmbiyansTesadufi
*337 satır*

Tesadüfi, tek seferlik, 3B konumlu ambiyans sesleri (uzak kapı gıcırtısı, adım, fısıltı...).
  
Haritaya BİR tane yerleştirilir (konumu önemsiz). Her yerel oyuncunun kendi makinesinde bağımsız çalışır;  
replikasyon, RPC ve sunucu mantığı YOKTUR (yalnız yerel ses). Dedicated sunucuda hiçbir şey yapmaz.
  
Her tetiklemede: [MinAralik, MaxAralik] sn rastgele bekler, sonra oyuncunun çevresinde [MinMesafe, MaxMesafe] cm  
halkasında rastgele bir nokta seçer (mümkünse navmesh üzerinde, yani binanın içinde), listeden art arda aynı  
olmayan bir ses çalar. Sesler Blueprint'te / editörde atanır (kodda sabit varlık yolu yok).
  
Konsol: `mahzen.AmbiyansTesadufi` (0 = kapalı), `mahzen.AmbiyansSeviye` (genel çarpan),  
`mahzen.AmbiyansTetikle` (test: hemen bir ses çal, yalnız non-shipping).

<details><summary>Ayarlar (3)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.AmbiyansTesadufi` | 1 | 1: tesadufi tek seferlik ambiyans sesleri acik, 0: kapali. |
| `mahzen.AmbiyansSeviye` | 1.0 | Tesadufi ambiyans seslerinin genel seviye carpani (0-1). |
| `mahzen.AmbiyansOlasilik` | 0.75 | Seyrek ortam seslerinin calma olasiligi (0-1). |

</details>

<details><summary>Komutlar (1)</summary>

- `mahzen.AmbiyansTetikle`: Tesadufi ambiyans aktorunde hemen bir ses calar (PIE'de).

</details>

### AudioFunctionLibrary
*577 satır*

Ses çalma yardımcıları. Her haritanın kendi seslerini bulur; zemine ve hıza göre adım sesi (çömelirken kısık, koşarken dolgun), kilitli kapı tıkırtısı ve rastgele ses havuzları.

<details><summary>Ayarlar (2)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.AdimSeviye` | 0.6 | Oyuncu ve kiz adim sesi carpani. |
| `mahzen.AdimBoyu` | 1 | Adim araligi carpani: buyudukce adimlar seyrekler. |

</details>

<details><summary>Komutlar (1)</summary>

- `mahzen.YonluSes`: mahzen.YonluSes &lt;aci> [mesafe] [yukseklik] [varlik yolu]: sesi kameraya gore aciyla calar (0 on, 90 sag, 180 arka, -90 sol).

</details>

<a id="b10"></a>
## 10. Co-op

### EtkilesimSunucu
*2227 satır*

Oyuncunun (pawn) dünyadaki nesnelerle etkileşimini sunucuya taşır.
  
Çok oyunculuda kapıyı açmak, mührü kapatmak gibi işler SUNUCUDA çalışmalı:  
anahtar kontrolü, kapı durumu, kızın duyması hep sunucudadır. Oyuncunun tuşu  
ise kendi bilgisayarında çalışır. Bu bileşen o köprüdür:
  
 1) İstemci `KapiyiKullan(Kapi)` çağırır → `ServerOlayCagir` RPC'si sunucuya gider.  
 2) Sunucu kapının aynı adlı Blueprint olayını (custom event) çalıştırır  
    (Blueprint mantığı değişmez; sunucuda, etkileşen pawn'ı bilerek çalışır).  
 3) Sunucu aynı olayı istemcilere de yayar (ses/animasyon her ekranda olsun).  
 4) Sunucu olayı kızın hedef seçicisine bildirir (`UKizHedefSecici::OlayBildir`).
  
Tek oyunculuda (yetki zaten yerelde) RPC atlanır, olay doğrudan çalışır.
  
Güvenlik: yalnız `IzinliOlaylar` listesindeki olay adları çağrılır ve hedef,  
pawn'a `MaksMenzilCm` içinde olmalıdır; istemci keyfi fonksiyon çağıramaz.

<details><summary>Ayarlar (1)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.Lanet.CakmakSart` | 1 | 1: odayi muhurlemek icin cantada cakmak gerekir (yanan buhurdan), 0: gerekmez. |

</details>

### MahzenOturum
*498 satır*

Steam (ve LAN/NULL) oturum katmanı: co-op oyunu kurma, arama, katılma, davet.
  
- Paketli oyunda Steam alt sistemi (OnlineSubsystemSteam) kullanılır; oyuncular  
  Steam arkadaş listesinden davet/katıl ile ya da "CO-OP KATIL" aramasıyla girer.  
- Editörde (PIE) HİÇBİR oturum kurulmaz: mevcut 127.0.0.1 / ServerTravel akışı  
  aynen çalışır (otomatik testler buna dayanıyor).  
- Steam AppID 480 (Spacewar) herkesle paylaşıldığından oturumlar `MAHZEN_OYUN`  
  anahtarıyla işaretlenir ve aramada bu anahtara göre süzülür.

### KodGiris
*262 satır*

Oda kodu giriş penceresi (ana menü "ODAYA KATIL").
  
Tamamen C++'ta kurulur (editörde widget yok): koyu zemin, beyaz kalın yazı,  
kutu her zaman okunur. Kod 5 karakterle sınırlı ve otomatik BÜYÜK harf olur.  
KATIL düğmesi / Enter: kod 5 haneli değilse uyarır, değilse  
`UMahzenOturum::OturumAraVeKatil` ile arar; sonuç (bulundu / bulunamadı)  
altındaki durum yazısında görünür. GERİ / Escape kapatır.

### LobiDurumu
*428 satır*

**ALobiDurumu:** Co-op ön salonu (lobi). Oda kuran (listen server) oyuncunun haritasında  
oyun başında bir kez doğar ve herkese yansır.
  
 - HOST: "ODA KODUN: XXXXX", "N kişi katıldı", TAMAM. TAMAM'a basınca ön salon  
   kapanır ve altta bekleyen zorluk ekranı görünür (o ekran zaten yalnız  
   sunucuda açılıyor ve zorluk seçilene kadar dünyayı donduruyor).  
 - DİĞERLERİ: "Host'un başlatması bekleniyor", TAMAM'dan sonra "Host modu  
   seçiyor". Host zorluğu seçip dünya tekrar akmaya başlayınca ekran kalkar.
  
Tek oyunculu oyunda ve kayıttan devamda hiç doğmaz.

**ULobiWidget:** Ön salon ekranı; tamamen C++'ta kurulur (editörde widget yok).

### CoopDogus
*118 satır*

Co-op doğuş noktaları. Haritada tek PlayerStart var ve kuran onun üstünde durduğu için ikinci oyuncu (0,0,0)'da doğup  
boşluğa düşüyordu. Sunucu açılışta o noktanın çevresinde, aynı zeminde, arada duvar olmayan boş yerler bulup ek  
PlayerStart koyar. Haritaya dokunulmaz; tek oyunculuda hiçbir şey yapmaz.

### EsyaEsitleyici
*387 satır*

Anahtar / eşya konumlarını SUNUCUYA göre eşitler (co-op "anahtar bende var, arkadaşta yok" düzeltmesi).
  
Sorun: anahtar dağıtımı (AAnahtarDagitici: FMath::Rand) ve bm_key'in kendi ışınlanması her  
makinede AYRI rastgele yapılıyordu; anahtarlar host ve istemcide farklı odalarda duruyordu.  
İstemci başka yerde gördüğü anahtarı alınca sunucu "çok uzak" diye reddediyordu.
  
Çözüm: oyun başında sunucuda tek bir aktör doğar. Başlangıçtaki eşyaları izler, her saniye  
(gerçek zamanlı) konum/varlık listesini istemcilere yayar. İstemci eşyaları ada göre bulup  
sunucunun konumuna taşır, sunucuda yok olanları (toplananları) gizler.  
Sonradan doğan eşyalar (bırakılan anahtarlar) zaten kendi replikasyonuyla gelir.

### DegiskenYansitici
*188 satır*

Sahibi olan aktörün Blueprint değişkenlerini sunucudan istemcilere yansıtır.
  
Neden: Blueprint değişkenlerinin "replike" bayrağı editör betiğinden  
(MCP/Python) ayarlanamıyor; bu bileşen aynı işi yansıma (reflection) ile  
yapar. Sunucu `Degiskenler` listesindeki değişkenleri metne çevirip  
`Durum`a yazar (değişince), istemciler OnRep'te aynı metni değişkenlere geri  
yazar. Böylece Blueprint mantığı (örn. kapının Tick'i `bAcik`a bakarak  
animasyon yapar) hiç değişmeden çalışır.
  
Kullanım:  
 - Kapı: sahibi `bp_kapı`; Degiskenler = bAcik, bKilidiAcildi, bMuhurlenmis.  
   Aktör replike olmalı.  
 - Oyuncu: sahibi `BP_FirstPersonCharacter`; Degiskenler = anahtarcantası,  
   ToplananMuhurSayisi; `bSadeceSahibine` = true (envanter başkasına gitmez).
  
Yazma yalnızca sunucuda olur; istemcide değişen değer bir sonraki sunucu  
güncellemesiyle düzeltilir. Dizi ve sayı gibi her tür Blueprint değişkeni  
`ExportText` ile taşınır; çok büyük diziler için uygun değildir.

### ZamanKoruyucu
*104 satır*

Çok oyunculuda dünya zamanının yavaşlamasını (global time dilation) engeller.
  
Sorun: envanter ve not okuma ekranları dünya zamanını 1e-4'e düşürüp geri açıyor (BP_EnvanterPC,  
BP_Not). Tek oyunculuda bu "duraklatma" gibi çalışıyor, ama co-op'ta zaman dilation'ı herkesi  
etkiliyor ve ağa yayılıyor: biri envanteri açınca diğer oyuncu eski konumuna "ışınlanıyor",  
oyun donuyor ve hareket düzeltmeleri (rubber-band) yaşanıyor.
  
Kural: tek oyunculuda hiçbir şey değişmez. Çok oyunculuda zaman, oyun başlayana kadar (ön salon /  
zorluk ekranı: dünya bilerek donuk) serbest; zorluk seçilip zaman ilk kez normale dönünce oyun  
"başladı" sayılır ve bundan sonra zaman 1.0'dan düşük kalamaz.

<a id="b11"></a>
## 11. Menü, arayüz ve kayıt

### MenuAcici
*796 satır*

Ana menü haritasının yöneticisi.  
 - menü widget'ını ekrana basar, girdiyi arayüze alır, imleci açar  
 - menü kamerasını yavaşça salındırır (sahne "canlı" dursun)  
 - seçilen ışıkları kırpıştırır (koridordaki bozuk lamba hissi)  
 - ambiyans sesini başlatır  
 - "Oyna" basıldığında karartma + geçiş sesiyle oyun haritasını açar

### MahzenArayuz
*1063 satır*

Menü/ayar/duraklatma ekranlarının ortak taban sınıfı.
  
Neden taban sınıf: Blueprint grafiğinde bir ÜYE fonksiyonu çağırdığında  
hedef (self) pini kendiliğinden dolar. Python'dan sınıf/nesne pinine değer  
yazılamadığı için statik fonksiyon + pin bağlama yolu tıkanıyordu; üye  
fonksiyon bu sorunu tamamen ortadan kaldırıyor.
  
Verdikleri:  
 - her düğmeye otomatik: üzerine gelince yumuşak büyüme, kayan sis/pas  
   dokusu, boğuk kalp atışı; tıklayınca ağır metal sesi  
 - sekmeli ekran: panelleri yumuşak görünürlük geçişiyle değiştirir  
 - menü eylemleri (devam / ayarlar / ana menü / çıkış)

### MahzenKontrolcu
*128 satır*

Oyuncu kontrolcüsü.
  
Oyuncu karakteri BP_FirstPersonCharacter (motorun ACharacter'ı) olduğu için  
bakış süzgeci ve duraklatma karaktere değil kontrolcüye konuldu:  
 - APawn::AddControllerYawInput zaten kontrolcünün AddYawInput'una gider,  
   dolayısıyla fare hassasiyeti ve ters-Y her yoldan gelen girdide çalışır.  
 - ESC duraklatma ekranını açar/kapatır.

### MenuWidget
*128 satır*

Ana menü düğmelerinin eski, ortak tabanı.

### MahzenAyar
*1188 satır*

**UMahzenKayit:** Diske yazılan oyuncu ayarları ve ilerleme bayrakları.

**UMahzenAyar:** Ayarları okuyan/yazan ve oyuna uygulayan yardımcılar. Widget'lardan çağrılır.

### TusYonlendirici
*454 satır*

Oyuncunun seçtiği tuşları çalışma anında bağlar.
  
Neden gerek var: karakter Blueprint'indeki `InputKey` düğümleri derleme  
anında sabit tuşa kilitli, çalışma anında değiştirilemiyor. Bu bileşen  
kayıttaki atamaları okuyup sahibin InputComponent'ine bağlar ve tuşa  
basıldığında karakterdeki `Eylem_&lt;EylemAdı>` custom event'ini çağırır.  
Yani Blueprint'teki mantık aynı kalıyor, sadece tetikleyici veri oluyor.

<details><summary>Komutlar (1)</summary>

- `mahzen.tus`: mahzen.tus &lt;Eylem>: tusa basilmis gibi calistirir (Etkilesim, NotKapi, KasaAc, Muhurle, Fener, Envanter).

</details>

### ZorlukListe
*533 satır*

**UZorlukListe:** Karakter + zorluk seçim ekranı (24.11, Devour tarzı): koyu, sakin, düz zeminli; sağda panel —  
karakter kartı (◀ ▶), zorluk seçici (◀ Normal ▶), kırmızı "OYUNA BAŞLA".  
Görünümün TAMAMI Slate ile bu sınıfta kurulur (RebuildWidget); /Game/blueprint/NewWidgetBlueprint'in tasarımcı ağacı kullanılmaz.  
Başlatma: zorluk karaktere yazılır, 1.2 sn kararma, sonra `AMyCharacter::Sayacim()` (eski BP akışının aynısı).  
Karakterler henüz YER TUTUCU (4 adet); asıl karakterler belirlenince KarakterAd/KarakterAciklama dizileri doldurulur.

**SUcgenOk:** Dolu üçgen ok (◀ / ▶): yatay çizgilerle doldurulur; font glifine bağlı değil.

**SArkaPlan:** Arka plan: fotoğraf + okunurluk için sağa doğru koyulaşan perde (fotoğraf yoksa eski koyu gradyan).

**SSigil:** Panelin alt kısmındaki sönük sembol (çember + beş köşeli yıldız), Devour'daki sigil gibi.

<details><summary>Ayarlar (1)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.ZorlukAtla` | 0 | 1: zorluk/karakter ekranını atla ve Normal zorlukla doğrudan başla (geçici test kolaylığı), 0: ekranı göster. |

</details>

### ZorlukHudGizleyici
*233 satır*

Zorluk seçim ekranı (`NewWidgetBlueprint`, seviye Blueprint'inden açılır) ekrandayken oyun HUD'ını gizler:  
pil göstergesi (`UFenerPiliWidget`) ve "Q Aç: ..." etkileşim ipucu (`WBP_EtkilesimIpucu`). Ekran kapanınca  
HUD eski görünürlüğüne döner.
  
Neden alt sistem + çekirdek ticker: zorluk ekranının mantığı Blueprint grafiğinde (C++ `UMenuWidget` o widget'ın  
ebeveyni DEĞİL). HUD widget'ları başka Blueprint'ler tarafından sonradan yaratılıp görünürlükleri sürekli yeniden  
yazılıyor. Zorluk ekranında dünya zamanı donuk / oyun duraklatılmış olabileceği için dünya Tick'ine güvenilmez;  
gerçek zamanlı çekirdek ticker (FTSTicker) her karede çalışır.
  
Yalnız yerel görünüm; replikasyon/RPC yok. Kapatmak: `mahzen.ZorlukHudGizle 0`.

<details><summary>Ayarlar (1)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.ZorlukHudGizle` | 1 | 1: zorluk secim ekrani acikken oyun HUD'i (pil, 'Q Ac' ipucu) gizlenir, 0: gizlenmez. |

</details>

### ModDuyurusuWidget
*35 satır*

Kızın hali değişince çıkan duyurunun eski ekranı; yerini ortamın değişmesi (ModAtmosferi) aldı.

### EnvanterEkrani
*1421 satır*

**UOdaSimgesi:** Kodla çizilen tek simge (EnvanterSimgeCiz).

**UEnvanterEkrani:** Envanter ekranı (WBP_MyInventory'nin C++ ebeveyni; Blueprint'teki eski sütunlar gizlenir, ekran kodla kurulur).
  
  üst   : sekmeler (ODALAR / ÇANTA), lanetlenen oda sayısı, çakmak gazı / fener / can, "SIRADAKİ ADIM"  
  sol   : ODALAR'da o katın odaları, ÇANTA'da eşyalar (eşya, lanet, anahtar grupları)  
  orta  : kat planı; odalar listedekiyle aynı renk ve simgeyle boyanır  
  sağ   : seçilenin ayrıntısı: ne durumda, ne yapmalı, hangi tuş
  
Klavye ve fareyle kullanılır. Kare başına iş çekirdek tiklayıcıda (gerçek zaman): Blueprint'inde Event Tick olmayan  
widget'ın NativeTick'i çalışmıyor ve tek oyunculuda envanter dünya zamanını donduruyor.

**FTiklanan:** Tıklanabilir alan; farenin altındaki alan her olayda geometriyle bulunur.

<details><summary>Ayarlar (2)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.test.envanterdoldur` | 0 | 1: envanter acilinca cantaya rastgele anahtar ve lanet koyar (bir kez). |
| `mahzen.EnvanterKullanilan` | 0 | 1: kapisini acmis anahtarlar da listelenir. |

</details>

### HaritaEkrani
*1647 satır*

**UHaritaEkraniAltSistemi:** Kat planı haritası. M tuşu açar/kapatır; oyuncunun bulunduğu katın planını  
gerçek oyun ölçüsüyle (1 ızgara hücresi = 50 cm) çizer, oyuncuyu mavi nokta ile gösterir.
  
Plan, `UMahzenHaritaAltSistemi`'nin oyun başında taradığı ızgaradan çıkar: duvar/eşya  
hücreleri dolu, geçilebilir hücreler boş; zemini olmayan hücreler (bina dışı) çizilmez.  
Yön: haritanın ÜSTÜ dünya X'in küçük tarafı, SAĞI dünya Y'nin küçük tarafı.  
Yani sağ-alt Lavabo, sol-alt Çocuk Odası, sağ-üst Depo, sol-üst Mutfak.

**UKatPlaniWidget:** Envanter ekranına gömülen kat planı: odalar durum rengine boyanır, seçili oda çerçevelenir, odaya tıklanabilir.

**FDuvarParcasi:** Kat planındaki tek bir duvar parçası: dönük dikdörtgen (dünya ölçüsünde).

**FKapi:** Kapı: dünya X,Y merkez, yaprağın uzun ekseni; kilit durumu çizim anında okunur.

**FOdaKutusu:** Bir odanın duvarlarına yaslanmış dikdörtgeni (dünya X,Y); envanter planı odayı bununla boyar.

**SEnvanterPlani:** Envanterin orta sütunu: her oda durumunun rengine boyanır, içinde simge + ad + kısa durum yazar. Duvar/kapı verisi H haritasıyla ortak.

### EtkilesimIpucuHUD
*644 satır*

Etkileşim ipucu (17.11, AA/AAA düzeni): ekran ortasında nişan halkası+noktası, sağında eşya adı (siyah kenarlı beyaz) ve  
[tuş] eylem satırı; hedefin ekran izdüşümüne oturan ince köşe çerçevesi. Yumuşak belirme/kaybolma.  
Tek HUD: hem mobilya (AMobilyaYoneticisi) hem eski Blueprint etkileşim hedefleri bunu kullanır.

<details><summary>Komutlar (1)</summary>

- `mahzen.anahtarkap`: mahzen.anahtarkap: kaba konan anahtarlarin durumunu loga yazar.

</details>

### UyariTekil
*17 satır*

23.12: ekranda ayni anda tek uyari. Yeni uyari cikarken baska kaynagin onceki uyarisi silinir.

### GirisSekansi
*745 satır*

**UGirisSekansi:** Yeni oyunun açılış sekansı (18.11): hikâye + oynanışı anlatan, atlanabilir fragman tarzı giriş.
  
 1) Siyah ekranda yer/yıl ve hikâye cümleleri (daktilo/film jenerik düzeni),  
 2) Gerçek evin içinden 3 sinematik çekim (letterbox, yavaş ilerleme, altyazı): hol, tapınak, doğu koridoru,  
 3) Başlık kartı (MAHZEN) + kapı vuruşu,  
 4) "Nasıl oynanır" kartı: tuşlar ayarlardan okunur (kullanıcı değiştirdiyse doğru harf görünür),  
 5) Oyuna geçiş + birkaç saniye "Hedef" satırı.
  
Yalnızca Ana Menü -> YENİ OYUN / CO-OP KUR ile açılan oyunda bir kez oynar (UMahzenArayuz::OyunuBaslat bayrağı kurar).  
"Devam Et" ve "Tekrar Dene" göstermez. Herhangi bir tuş / fare tıklaması atlar. `mahzen.GirisAtla 1` kapatır.
  
Dünya zorluk ekranı yüzünden donuk olabileceği için (time dilation 1e-4) her şey çekirdek ticker ile gerçek zamanda sürülür;  
kamera hareketini kendi ticker'ımız yapar, oyun HUD'ı sekans boyunca gizlenir.

GEÇİCİ (25.11, zaman tasarrufu): varsayılan 1 = açılış sekansı atlanır. Geri getirmek için 0 yap.

<details><summary>Ayarlar (3)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.GirisAtla` | 1 | 1: yeni oyun açılış sekansı hiç gösterilmez. |
| `mahzen.GirisPozlama` | 0.3 | Giriş çekimlerinin pozlama kayması (EV). |
| `mahzen.GirisIsik` | 160 | Giriş kamerasına bağlı ışığın şiddeti (cd). |

</details>

<details><summary>Komutlar (2)</summary>

- `mahzen.GirisGoster`: Açılış sekansını bir sonraki oyun dünyasında (PIE'yi yeniden başlatınca) gösterir (test).
- `mahzen.GirisKare`: mahzen.GirisKare &lt;saniye>: sekansın Slate katmanını Saved/GirisKare.png'ye çizer.

</details>

### GirisSekansi_Ekran
*530 satır*

**SGirisPerde:** Perde (siyah) + parlama (beyaz) katmanı; yazıların altında kalır.

GirisSekansi.cpp tarafından dahil edilir: zaman çizelgesi sabitleri + Slate ekran/perde/girdi sınıfları (v3: korku sinema dili).  
Tasarım dayanağı: oyun içi belgeler (not sayfaları), CCTV/kamera kaydı görünümü (REC, zaman damgası, grenli görüntü),  
daktilo yazısı, kanla yazılmış başlık, el yazısı kırmızı notlar, film grenleri/çizikler/vinyet.

### OyunDurumu
*768 satır*

**UOyunDurumKayit:** P ile duraklatıp ana menüye dönüldüğünde alınan oyun anlık görüntüsü.

**UOyunDurumu:** Oyunu bıraktığı yerden sürdürme.
  
Akış: P -> duraklatma menüsü -> "ANA MENÜYE DÖN" anlık görüntüyü kaydeder ve  
menüye döner. Ana menüdeki "DEVAM ET" haritayı açar; harita açılışında  
(UMahzenHaritaAltSistemi::BaslangicKurulumu, BeginPlay + 1 sn — anahtar  
dağıtımı bittikten SONRA) kayıt dünyaya uygulanır. "YENİ OYUN" kaydı siler.

**UOyunDurumuOturum:** Her yeni oyun oturumunda (PIE başlangıcı ya da oyunun açılışı) bir kez çalışır ve  
`UOyunDurumu` statiklerini sıfırlar. Harita değişiminde GameInstance korunduğu için  
menüden oyuna geçişte kip (Oynanış) bozulmaz.

### OyunSonu
*533 satır*

Oyun sonu ekranı. Slate, oyun duraklatılsa da tik aldığı için animasyon akar.

### GirdiBekcisi
*96 satır*

Oyun akarken fare imleci ekranda takılı kalırsa girdiyi oyuna geri verir.
  
Belirti: kamera yalnız fare tuşu BASILIYKEN dönüyor (imleç görünür +  
"Game And UI" kipi: tıklayınca yakalama). Menü / zorluk ekranı / envanter  
girdi kipini değiştiriyor; biri geri almazsa oyuncu kilitli kalıyor.
  
Yalnız oyun gerçekten akıyorsa devreye girer: oynanış kipi, duraklatılmamış,  
zaman akışı normal (envanter, not, zorluk ekranı zamanı dondurur), duraklatma  
menüsü/oyun sonu/ön salon kapalı. İmleç bu durumda 1,5 sn kesintisiz açık  
kalırsa kapatılır ve kip "Game Only" yapılır.

<a id="b12"></a>
## 12. Dünya ve etkileşim

### MobilyaYoneticisi
*1503 satır*

Odalardaki çekmece, dolap kapağı ve sandık kapaklarını açılıp kapanır yapar.
  
Haritadaki mobilyalar parça parça ayrı StaticMeshActor'dür (gövde + `_drawer_NN` / `_door_NN` / `_lid`).  
Bu aktör çalışma anında parçaları ada göre bulur, gövdeyi (çakışan en büyük gövde) bulup dışa bakan yönü  
hesaplar ve parçayı hareket ettirir: Blueprint ya da harita düzenlemesi gerekmez.
  
Çok oyunculu: durum sunucuda tutulur ve `Durum` dizisiyle yayılır (sonradan katılan da doğru durumu görür).  
İstemci tuşa basınca `UEtkilesimSunucu::MobilyaDegistir` RPC'si sunucuya gider.

<details><summary>Ayarlar (1)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.KilitlerAcik` | 0 | 1: tum kilitli mobilya parcalari acilabilir (test). 0: normal gorev kilitleri. |

</details>

### Asansor
*761 satır*

Eski tip inşaat asansörü (24.11): çelik kafes kule + içinde yukarı-aşağı giden açık kabin, her katta katlanır demir kapı.  
Mutfak–salon arasındaki koridorun batı çıkmazına oturur (zemin kat z=351 ↔ üst kat z=643). Tüm görünüm temel şekillerden  
(küp/silindir) çalışma anında kurulur; /Game/GorevKit/MI_GK_Demir tabanlı koyu demir/pas boyaması.
  
Kullanım: kabindeki kol (0) diğer kata gönderir; dışarıdaki çağırma kolları (1: alt kat, 2: üst kat) kabini o kata getirir.  
Kilit: "merdiven.tamam" görev bayrağı gelene kadar çalışmaz (test için `mahzen.AsansorKilitsiz 1`).  
Kız: kabinin ve kule içinin navmesh'i NavArea_Null yapıldı, kapılar kapalıyken geçilmez → kız asansöre binemez.  
Ağ: sunucu KabinYuk/bHareketli yayar; istemci yerelde yumuşatıp gösterir. Etkileşim UEtkilesimSunucu::AsansorKullan RPC'siyle.  
Aktörün orijini = kabinin zemin katta durduğu zemin merkezi; +X = açık (kapı) taraf.

<details><summary>Ayarlar (1)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.AsansorKilitsiz` | 1 | 1: asansör anahtarsız da çalışır (test), 0: çantada asansör anahtarı gerekir. |

</details>

<details><summary>Komutlar (1)</summary>

- `mahzen.asansor`: mahzen.asansor &lt;ic\|alt\|ust\|durum>: asansör kolunu çalıştırır (sunucu/tek oyunculu). Kilit için mahzen.AsansorKilitsiz 1.

</details>

### CctvSistemi
*1315 satır*

Güvenlik kamerası / kontrol odası sistemi.
  
Mimari kararlar (Faz 0'da onaylandı):  
 - 5 kamera arasında DÖNGÜSEL geçiş, tek monitör, TEK Render Target.  
   Bu yüzden sahnede 5 yakalama bileşeni yok; TEK bir SceneCapture2D var ve  
   kanal değişince aktif kameranın dünya dönüşümüne ışınlanıyor. 16 GB RAM  
   sınırında en pahalı kalem yakalama olurdu, beşe bölmek anlamsız.  
 - Yakalama MANUEL: bCaptureEveryFrame kapalı, saniyede YakalamaFps kez  
   CaptureScene() çağrılıyor. Düşük kare hızı hem bedava hem de CRT hissi.  
 - Lumen/GI, AA, bloom, motion blur, SSR, volumetrik sis yakalamada KAPALI.  
 - Yeşil tint, parazit, tarama çizgisi, vinyet BURADA DEĞİL monitörün  
   materyalinde hesaplanıyor; buradan yalnızca skaler parametre geçiyor.
  
Kameralar etikete (Tags) göre bulunuyor, label'a göre DEĞİL: label yalnızca  
editörde var, paketlenmiş oyunda yok.

### GuvenlikKameraAgi
*765 satır*

Guvenlik odasi kamera agi.
  
- 'GVN_CAM_xx' etiketli CameraActor'lar kanal, 'GVN_EKRAN_xx' etiketli aktorler  
  (UV'si 0-1 plane, materyali MI_CctvCrt) onlarin ekranidir; xx ayni olan eslesir.  
- Bir kanal YALNIZCA hedef (kiz) kameranin goruntusunde TAMAMEN gorunuyorsa ve  
  mesafe esik icindeyse yakalama yapar. Digerlerinde render YOK, ekran parazit.  
- Mesafe histerezisli: AcmaMesafesi icinde acilir, KapanmaMesafesi disinda kapanir.  
- Ayni anda en fazla MaksAktif kanal yakalar (en yakin olanlar).

<details><summary>Ayarlar (1)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.GuvenlikKameraKilitsiz` | 0 | 1: guvenlik kamera sistemi gorev bitmeden de acik, 0: guvenlik.tamam bayragi gerekir. |

</details>

### DisMekanYonetici
*1220 satır*

Oyunun bahçede başlaması: oyuncuları dışarı alır, anahtar-kapı akışını yürütür, herkes içeri  
girince kapıyı çarpar ve bir süre sonra kızı serbest bırakır. Haritadaki "DM_*" etiketli  
aktörleri (kapı kanatları, anahtar, salıncak, penceredeki siluet) her makinede yerel canlandırır.

<details><summary>Ayarlar (1)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.DisBaslangic` | 1 | Oyun bahcede baslasin (0 = eski gibi holde) |

</details>

### DisGiris
*122 satır*

Yeni haritalar (31.12): oyuncu dış avluda doğar, oyun içeri girince başlar. İlk oyuncu binaya girene kadar kız donuk ve görünmezdir.  
 Yalnız sunucuda çalışır; haritada "YHOda\|Dış avlu" bölgesi yoksa ya da oyuncu içeride doğduysa hiçbir şey yapmaz.

### GorevSistemi
*3628 satır*

**FGorevAdimi:** Görev tablosundaki bir adım (envanterdeki GÖREVLER sayfası bayrağa bakarak ✓ koyar).

**FGorevEsyaBilgisi:** Görev çantasındaki eşyanın oyuncuya görünen adı, nerede bulunduğu ve nereye götürüleceği.

**FGorevTanimi:** Bir odanın görevi: başlık, tek cümle özet, adımlar. Son adımın bayrağı görevin tamam bayrağıdır.

**FElektrikMesh:** Elektrikle çalışan emissive lamba/ekran mesh bileşenleri: elektrik yokken karartılır (Lumen yansıtmasın), gelince özgün materyale döner.

**SDaireGosterge:** Basılı tutma göstergesi: ince koyu halka + üstünde dolan sıcak yay. Oran dışarıdaki bir float'tan okunur.

<details><summary>Ayarlar (1)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.DusmanKapali` | 1 | 1: kiz, bebek ve halusinasyon kizi oyun basinda kaldirilir (gerilmeden gezmek/test icin). 0: normal oyun. Yeni oyundan once ayarla. |

</details>

<details><summary>Komutlar (6)</summary>

- `mahzen.gorev.durum`: Gorev bayraklari, ortak canta, notlar, kodlar ve nesneleri loga dokar.
- `mahzen.gorev.bayrak`: mahzen.gorev.bayrak &lt;ad> [sil]: bayrak verir/alir (sunucu).
- `mahzen.gorev.kod`: mahzen.gorev.kod &lt;ad> [uzunluk]: sifreyi loga yazar.
- `mahzen.gorev.kodgir`: mahzen.gorev.kodgir &lt;kimlik> &lt;kod>: sifre panelini 0. oyuncu adina dener (test).
- `mahzen.gorev.kullan`: mahzen.gorev.kullan &lt;kimlik> [adet]: nesneyi 0. oyuncu adina kullanir (test).
- `mahzen.gorev.amac`: AMAC kutusundaki metni loga yazar.

</details>

<a id="b13"></a>
## 13. Test ve geliştirme araçları

### CoopTest
*276 satır*

İki süreçli co-op testi (24.12). Aynı bilgisayarda iki ayrı oyun açılır (kuran + katılan), aralarında gerçek ağ trafiği olur.
  
Yalnız `-MahzenCoopTest=&lt;rol>` komut satırıyla çalışır; normal oyunda hiçbir şey yapmaz, Shipping'e derlenmez.  
Süreç `-MahzenCoopDizin=&lt;klasör>` içindeki `&lt;rol>.txt` dosyasını izler ve eklenen her satırı konsol komutu gibi çalıştırır.  
Komutlar betik kapsamı DIŞINDA (çekirdek ticker) çalıştığı için Server RPC'leri gerçekten ağdan gider.  
Çalıştırma betiği: Tools/coop_test.py

<details><summary>Komutlar (13)</summary>

- `ct.katil`: ct.katil &lt;adres>: Steam'siz katilma (UMahzenOturum::OnKatilmaBitti ile ayni adimlar).
- `ct.tamam`: On salondaki TAMAM dugmesi (kuran oyuncu).
- `ct.tus`: ct.tus &lt;Tus> [sn]: yerel oyuncuda gercek tus basma/birakma.
- `ct.bak`: ct.bak &lt;x> &lt;y> &lt;z>: yerel oyuncu bu noktaya bakar.
- `ct.bakad`: ct.bakad &lt;aktorAdi>: yerel oyuncu bu ada sahip aktorun merkezine bakar.
- `ct.kullan`: ct.kullan &lt;esya adi>: envanterden kullan (E/F ile ayni yol).
- `ct.birak`: ct.birak &lt;esya adi>: envanterden firlat (G ile ayni yol).
- `ct.mobilya`: ct.mobilya &lt;indeks>: cekmece/kapak ac-kapa.
- `ct.asansor`: ct.asansor &lt;0 kabin\|1 alt\|2 ust>: asansor kolu.
- `ct.kapi`: ct.kapi &lt;kullan\|muhur\|al\|kasa> &lt;aktorAdi>
- `ct.vtus`: ct.vtus &lt;Tus>: Slate uzerinden gercek klavye olayi (V saklan, menu tuslari).
- `ct.tikla`: ct.tikla &lt;x 0-1> &lt;y 0-1> [yalniz]: oyun penceresinin bu noktasina fareyi goturur ve sol tiklar (yalniz=1: tiklamaz).
- `ct.durum`: ct.durum: ekran ve oyuncu durumunu loga yazar.

</details>

### MahzenTest
*711 satır*

Çok oyunculu PIE test sürücüsü (yalnız geliştirme: konsol komutları).
  
Neden var: editörün Python'u Server RPC'leri YEREL çalıştırıyor (betik kapsamı), bu yüzden  
istemci eylemleri Python'dan test edilemiyor. Bu komutlar eylemi bir zamanlayıcıyla BİRKAÇ  
ONDA BİR SANİYE SONRA, betik kapsamının dışında yapar; böylece gerçek RPC yolu çalışır.  
Her komut hangi dünyada (sunucu / istemci) çalıştırıldıysa onun yerel oyuncusunu kullanır.  
Çıktı: LogTemp, "MZTEST[&lt;ağ kipi>]" öneki.

<details><summary>Komutlar (11)</summary>

- `mahzen.test.olumtest`: Kiz Takipci modunda onunde: BP kendi basina oldurur mu.
- `mahzen.test.olumtest2`: Dogal mod gecisini bekler; Takipci/Agresif iken kizi onune koyar.
- `mahzen.test.cantest`: Iki canli olum akisini dener: 1. yakalanma -> ayni yerde dogus -> 2. yakalanma -> tam olum.
- `mahzen.test.durum`: Bu dunyanin oyuncu/kapi/esya/kiz anlik goruntusunu loga yazar.
- `mahzen.test.yanina`: &lt;oyuncuNo> &lt;kapi\|kilitli\|esya\|kasa\|kiz> : sunucuda oyuncuyu hedefe isinlar.
- `mahzen.test.envanter`: &lt;oyuncuNo> &lt;ekle\|sil> &lt;metin> : sunucuda envanteri degistirir.
- `mahzen.test.yakala`: &lt;oyuncuNo> : kizi oyuncunun yanina koyup yakalatir (sunucu).
- `mahzen.test.envekran`: Envanter ekranini acip liste/tus/firlatma akisini dener.
- `mahzen.test.baslat`: Menudeki CO-OP KUR akisini calistirir.
- `mahzen.test.yap`: &lt;kapi\|muhur\|al\|birak\|kasa> : yerel oyuncuyla eylem (betik kapsami disinda).
- `mahzen.test.fpsolc`: &lt;bekleSn> &lt;sureSn> &lt;cik>: beklemeden sonra sureSn boyunca kare surelerini olcup loga yazar.

</details>

### TestRehberi
*659 satır*

Yalnız EDİTÖRDE: testçiye sıradaki adımı söyler ("şuraya git, şunu al, şuraya as").  
Eşyalar her oyunda rastgele dağıldığı için çözüm sırası canlı hesaplanır (elde olan anahtarlar + yerdekiler).  
Karakol'da davayı baştan sona, görevi olmayan yeni haritalarda oda gezisini anlatır. mahzen.TestRehberi 0 kapatır, Home gizler.

<details><summary>Ayarlar (1)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.TestRehberi` | 1 | Yalniz editorde: 1 siradaki test adimini gosterir, 0 kapali. Home tusu gizler/gosterir. |

</details>

<details><summary>Komutlar (2)</summary>

- `mahzen.RehberAtla`: Oyuncuyu test rehberinin siradaki hedefine tasir.
- `mahzen.RehberKare`: Oyun gorunumunu arayuzle birlikte Saved/Karakol/rehber altina kaydeder.

</details>

### FragmanModu
*64 satır*

Fragman modu: tek konsol komutuyla oyundaki tüm ekran yazılarını/HUD'u gizler (görev metni, pil, etkileşim ipuçları,  
debug yazıları). Fragman kaydı alırken kullanılır. Oyun görüntüsü (3B sahne) etkilenmez.
  
  mahzen.Fragman 1   -> HUD gizli      mahzen.Fragman 0 -> HUD geri  
  mahzen.Fragman     -> durumu yazar

<details><summary>Komutlar (1)</summary>

- `mahzen.Fragman`: Fragman modu: 1 = HUD ve ekran yazilari gizli, 0 = geri. Argumansiz: durum.

</details>

### MahzenFragman
*232 satır*

Fragman / ekran görüntüsü modu (yalnız non-shipping; Shipping'de alt sistem hiç yaratılmaz).
  
`mahzen.FragmanModu 1`:  
 - HUD gizli: pil göstergesi, "Q Aç: ..." ipucu (UZorlukHudGizleyici kalıbı), mod başlığı (ModAtmosferi bu bayrağı okur).  
 - Pozlama sabit (`mahzen.Pozlama 1`).  
 - Titreme/sarsıntı kapalı: `mahzen.JsSarsintiCarpani 0`, `mahzen.FenerPilTitreme 0`, `mahzen.FenerKizTitreme 0`,  
   ModAtmosferi kamera titremesi (bayrak). Jumpscare FLAŞLARI (`FlasAzalt`) bilerek AÇIK KALIR.  
 - Mikrofon algılama, jumpscare döngüsü, debug yazıları kapalı.  
`mahzen.FragmanModu 0`: tüm CVar'lar kaydedilen değerlere döner, HUD geri gelir.
  
Yalnız yerel; replikasyon/RPC yok. Not: açarken/kapatırken CVar'lar konsol önceliğiyle yazılır; bu oturumda ayarlar menüsünden  
değişiklik gerekiyorsa oyunu yeniden başlat (test aracı).

<details><summary>Ayarlar (1)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.FragmanModu` | 0 | 1: fragman/ekran goruntusu modu (HUD gizli, sabit pozlama, titreme/sarsinti kapali, mikrofon/debug kapali). 0: normal. Yalniz non-shipping. |

</details>

### MahzenDemo
*95 satır*

Demo: dünya başlayınca elektrikli ışıkları (görev sistemi olmadığı için) açar. Tam sürümde hiçbir şey yapmaz.

<details><summary>Ayarlar (1)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.Demo` | 0 | 1: demo sürümü (yalnız anahtar-kasa-mühür; görev sistemi, görev nesneleri, sürprizler ve asansör kapalı, elektrik açık). 0: tam sürüm (varsayılan). |

</details>

### MahzenDebug
*210 satır*

Ekrandaki debug yazılarını (Blueprint PrintString / AddOnScreenDebugMessage) tek yerden yönetir.
  
`mahzen.DebugMetin` 0 (varsayılan) iken motorun ekran mesajları kapalıdır; 1 yapılınca açılır.  
Shipping derlemede CVar ne olursa olsun HER ZAMAN kapalıdır.
  
Kapsam: yalnız GEngine->bEnableOnScreenDebugMessages bayrağı. `stat ...` ekranları ve  
ShowFlag tabanlı çizimler bundan etkilenmez.

<details><summary>Ayarlar (1)</summary>

| Ayar | Varsayılan | Ne yapar? |
|---|---|---|
| `mahzen.DebugMetin` | 0 | 1: ekrandaki debug yazilari (PrintString vb.) gorunur, 0: gizli (varsayilan). Shipping'de hep gizli. |

</details>

<details><summary>Komutlar (2)</summary>

- `mahzen.TestDurumu`: Pozlama, isik kalitesi, jumpscare dongusu, debug metni ve pil titremesi CVar'larinin guncel degerlerini yazar.
- `mahzen.GorselDurum`: Etkin GI/yansima yontemi, VSM, AA, ekran yuzdesi, mahzen.* gorsel CVar'lari, isik butcesi ve golge atan hareketli isik sayisini yazar.

</details>

### MahzenSCSOnarim
*204 satır*

Editör aracı: Blueprint bileşen ağacının (SimpleConstructionScript) ham kayıtlarını döker ve bozuk ebeveyn  
kaydını onarır. Neden: BP_FirstPersonCharacter'ı editörde açmak SubobjectEditor'ı çökertiyordu (kamera düğümünün  
ebeveyn verisi bozuk); Python bu alanlara erişemiyor. Yalnız editörde anlamlı, oyunda hiçbir şey yapmaz.

### AktorEtiket
*19 satır*

Haritadaki nesnelere verilen etiketleri okuyan küçük yardımcı.

### MyProject2
*14 satır*

Unreal proje modülünün giriş dosyası.

### kodlar
*65 satır*

Kullanılmayan eski deneme.

### kodlar2
*65 satır*

Kullanılmayan eski deneme.

### kodlar3
*65 satır*

Kullanılmayan eski deneme.
