# Oyunda kurulan bütün sistemler

Kodun tamamı tarandı: `Source/MyProject2/` içinde 99 dosya grubu, yaklaşık 68 bin satır (açıklamalar ve otomatik üretilen veriler dahil) ve 105 geliştirici komutu. Parantez içindekiler dosya adlarıdır.

**Daha ayrıntılısı:** [Karakol ve 21 kaset](AYRINTI/KARAKOL.md) · [Mahzen](AYRINTI/MAHZEN.md) · [Yurt, mezbaha, otel](AYRINTI/DIGER_HARITALAR.md) · [Tam başvuru: her ayar ve komut](AYRINTI/TAM_BASVURU.md)

**İçindekiler:** [Düşman](#1-düşman-kız) · [Bebek ve canlılar](#2-yaramaz-bebek-ve-diğer-canlılar) · [Korku anları](#3-korku-anları) · [Lanet](#4-lanet-sistemi-mahzen) · [Anahtar ve odalar](#5-anahtarlar-kapılar-ve-oda-bilgisi) · [Karakol](#6-karakol) · [Oyuncu](#7-oyuncu) · [Fener ve ışık](#8-fener-ışık-ve-görüntü) · [Ses](#9-ses) · [Co-op](#10-co-op) · [Menü ve arayüz](#11-menü-arayüz-ve-kayıt) · [Dünya](#12-dünya-ve-etkileşim) · [Test](#13-test-ve-geliştirme-araçları) · [Üretim hattı](#14-harita-ve-model-üretimi)

## 1. Düşman: kız
- **Beyni ve ölüm akışı** (`MyCharacter`): devriye, kovalama, yakalama ve jumpscare.
- **Hedef seçici** (`KizHedefSecici`): gördüğü oyunculardan birini seçer. Kimseyi görmüyorsa bırakılan eşya, açılan kapı ya da fener ışığı gibi olaylara tepki verir.
- **Üç ruh hali** (`ModDengesi`, `ModAtmosferi`): Hayalet, Takipçi ve Agresif. Oyuncu hangisinde olduğunu yazıdan değil, ışığın ve ortamın değişmesinden anlar. Agresif hali oyun ilerledikçe sıklaşır.
- **Kapı açma** (`KapiAcici`): kilidi açılmış kapıları kendisi açar, kapalı kapıda takılıp kalmaz.
- **Animasyon** (`KizAnimInstance`): yürüme ve koşma gerçek hıza göre karışır, ayakları yerde kaymaz.
- **Sesler ve "sessiz kal"** (`KizSesSistemi`): yakındayken kahkahası gerçek yönünden duyulur. Ses yaparsan seni bulabilir; isteğe bağlı olarak mikrofondaki ses şiddetini de dinler.
- **Anahtar fırlatma** (`KizAnahtarFirlatma`): yerdeki anahtarı alıp oyuncunun başının yanından fırlatır. Zarar vermez, korkutur.

## 2. Yaramaz bebek ve diğer canlılar
- **Yaramaz bebek** (`RahatsizBebek`): peşinden gelir, bakınca donar, fırsat bulunca üstüne zıplayıp fenerini elinden alır ve kaçar. Öldürmez.
- **Örümcekler** (`OrumcekAktor`): zeminde gezen zararsız ortam canlıları.
- **Bahçe hayvanları** (`HayvanSahnesi`): rehber köpek, kargalar, zincirli köpek, fareler ve baykuş.

## 3. Korku anları
- **Jumpscare ayarları ve önizlemesi** (`MahzenJumpscareAyar`, `JumpscareOnizleme`): sahne editörde kare kare görülüp elle ayarlanır.
- **Halüsinasyonlar** (`HalusinasyonYonetici`, `HalusinasyonBileseni`, `HalusinasyonKiz`): ara sıra yalnız bir oyuncunun gördüğü sahte bir kız belirir. Diğer oyuncular onu görmez.
- **Görev sürprizleri** (`GorevSurprizleri`): her oyunda farklı odalarda kısa gerilim anları.
- **Kıpırdayan eşyalar** (`KoridorHareketli`): sallanan zincirler, kendi kendine sallanan sandalyeler ve yalnız bakmadığında hareket eden bebekler.

## 4. Lanet sistemi (Mahzen)
- **Oda lanetleme** (`LanetSistemi`): lanet eşyasını bul, kapının dışındaki askıya as, çakmakla yak. Oda kilitlenir.
- **Buhurdan** (`LanetBuhurdan`): duman kaynağından başlayıp odaya yayılır.
- **Koridora taşma** (`LanetTasma`): lanet duvarlardan koridora sızar ve canı azaltır.
- **Yeşil sis ve duman** (`YesilSis`, `YesilDuman`, `YesilIsikYonetici`): görüşü düşüren sis ve titreyen yeşil ışıklar.

## 5. Anahtarlar, kapılar ve oda bilgisi
- **Anahtar dağıtımı** (`AnahtarDagitici`, `MahzenKrokiAyar`): anahtarlar her oyunda yeniden dağılır. Hiçbir anahtar kendi kilitli kapısının arkasında kalmaz, oyun her zaman çözülebilir.
- **Kapı grafı** (`KapiGrafi`): hangi odadan hangisine geçilebildiğini haritadaki kapılardan kendisi çıkarır.
- **Harita tarama** (`MahzenHarita`): oyun başında haritayı tarayıp odaları ve geçişleri tanır. Birçok sistem bu bilgiyi kullanır.
- **Mühür listesi** (`MuhurPanosu`): kapanan odaların listesi (oyunun mühür döneminden).

## 6. Karakol
- **Dağıtım** (`KarakolDagitim`): notlar, eşyalar, kaset ve piller her oyunda değişir. Önce çekmecelere, sonra masa ve raflara konur. 1000 farklı oyunun hepsi çözülebilir çıktı.
- **Görev akışı** (`KarakolDava`): 5 not, 4 eşya, 4 kâğıt parçası, bavul, garaj ve arabayla kaçış.
- **Kaset izleyici ve anahtar dolabı** (`KasetIzleyici`): 4 kasette 8 kayıt. Sahneler oyunun içinde, eski kamera görüntüsüyle oynar. Kayıttaki saat, önemli andan sonra okunur ve anahtar gözünün şifresidir.
- **Memur Selim** (`SelimGiris`): oyunun başında yüz yüze konuşur, ağzı mırıldanmasına göre oynar. Sonra masasında çalışır, sigara yakıp içer, yaklaşana bakar ve zamanı gelince kimse bakmazken kalkar.

## 7. Oyuncu
- **Eller** (`ElBileseni`, `ElKlipVerisi`): uzanma, tutma, itme ve düğmeye basma duruşları.
- **Kullanma hareketleri** (`KullanmaAnim`): şırınga, çakmak gazı, pil takma, asma, yakma ve kilit açma.
- **Tam gövde** (`MhBeden`): MetaHuman gövdesi ve hareketleri.
- **Kamera hissi** (`KameraHissi`): yürürken sallanma, nefes ve koşarken genişleyen görüş.
- **Can ve panzehir** (`CanSistemi`): can lanette azalır, yalnız panzehirle dolar.
- **Saklanma ve destek** (`OyunDestek`): dolaba girip nefesini tutma; oyuncuya yardım eden küçük sistemler.
- **Telsiz** (`Radyo`): oyuncuların alıp kullanabildiği telsizler.

## 8. Fener, ışık ve görüntü
- **Fener ve pil** (`FenerPili`, `FenerPiliWidget`, `DevourHud`): pil yalnız fener açıkken azalır, sağ üstteki halka kalan pili gösterir.
- **Mekâna göre fener** (`MahzenFenerAyar`, `FenerProfilHacmi`): dar koridorda, odada ve büyük salonda ışık farklı ayarlanır.
- **Işık bütçesi** (`IsikButcesi`): yalnız yakındaki odaların ışıklarını açık tutarak oyunu akıcı tutar.
- **Korku ışıkları** (`KorkuIsikSistemi`): kız yaklaşınca ışıklar titrer ve söner.
- **Ay ışığı ve lambalar** (`AyIsigiSistemi`, `LambaSalinimi`): pencereden vuran ay ışığı, hafifçe sallanan lambalar.
- **Görüntü ayarı** (`MahzenGoruntu`): karanlık ve parlaklık dengesi.

## 9. Ses
- **Ortam sesleri** (`AmbiyansTesadufi`): uzaktan gıcırtı, adım ve fısıltılar rastgele anlarda gelir.
- **Ses yardımcıları** (`AudioFunctionLibrary`): zemine göre adım sesleri, kapı sesleri ve her haritanın kendi sesleri.

## 10. Co-op
- **Sunucu kararları** (`EtkilesimSunucu`): kapı, eşya ve görev işlemlerine sunucu karar verir, herkes aynı sonucu görür.
- **Steam oturumu ve oda kodu** (`MahzenOturum`, `KodGiris`, `LobiDurumu`): oda kurma, 5 harfli kodla katılma, lobi ve davet.
- **Doğuş noktaları** (`CoopDogus`): sonradan gelen oyuncular boşluğa düşmez.
- **Eşitleme** (`EsyaEsitleyici`, `DegiskenYansitici`): anahtarlar ve durumlar herkeste aynı görünür.
- **Zaman koruması** (`ZamanKoruyucu`): biri envanteri açınca diğerlerinin oyunu yavaşlamaz.

## 11. Menü, arayüz ve kayıt
- **Ana menü ve ortak ekranlar** (`MenuAcici`, `MahzenArayuz`, `MahzenKontrolcu`, `MenuWidget`).
- **Ayarlar ve tuş atama** (`MahzenAyar`, `TusYonlendirici`).
- **Karakter ve zorluk seçimi** (`ZorlukListe`, `ZorlukHudGizleyici`, `ModDuyurusuWidget`).
- **Envanter** (`EnvanterEkrani`): oda durumu, kat planı ve çanta.
- **Kat haritası** (`HaritaEkrani`): planı gerçek ölçüyle çizer.
- **Etkileşim yazıları** (`EtkilesimIpucuHUD`, `UyariTekil`): "Al", "Aç" gibi ipuçları; ekranda aynı anda tek uyarı.
- **Açılış sahnesi** (`GirisSekansi`, `GirisSekansi_Ekran`).
- **Oyun durumu ve otomatik kayıt** (`OyunDurumu`), **bitiş ekranları** (`OyunSonu`), **takılan imleci düzeltme** (`GirdiBekcisi`).

## 12. Dünya ve etkileşim
- **Açılan mobilyalar** (`MobilyaYoneticisi`): çekmece, dolap ve sandıklar açılır; içindeki eşya çekmeceyle birlikte hareket eder.
- **Asansör** (`Asansor`): eski tip, kafesli ve çalışan bir asansör.
- **Güvenlik kameraları** (`CctvSistemi`, `GuvenlikKameraAgi`): kameraların görüntüsü odadaki ekranlara düşer.
- **Dış mekân ve giriş** (`DisMekanYonetici`, `DisGiris`): oyun bahçede ya da avluda başlar, içeri girilince tehlike uyanır.
- **Oda görevleri** (`GorevSistemi`): şifre, kadran, düğme ve kol gibi bulmacaların altyapısı. Mahzen'deki görev içerikleri çıkarılıyor, altyapı duruyor.

## 13. Test ve geliştirme araçları
- **İki bilgisayarlı oyunu tek bilgisayarda sınama** (`CoopTest`): oyunu iki kez açıp aralarında gerçek ağ trafiğiyle dener.
- **Çok oyunculu test komutları** (`MahzenTest`) ve **test rehberi** (`TestRehberi`): editörde sıradaki adımı söyler.
- **Fragman modu** (`FragmanModu`, `MahzenFragman`) ve **demo anahtarı** (`MahzenDemo`).
- **Hata ayıklama ve onarım** (`MahzenDebug`, `MahzenSCSOnarim`, `AktorEtiket`).
- **Proje dosyaları** (`MyProject2`) ve kullanılmayan eski denemeler (`kodlar`, `kodlar2`, `kodlar3`).

## 14. Harita ve model üretimi
`Tools/` içindeki Python betikleri işin büyük kısmını otomatik yapar:
- **`Haritalar/`**: Karakol, mezbaha, okul ve otelin binasını, eşyasını ve ışığını kurar; her odaya yürünebildiğini ve kapıların açıldığını sınar. Kaset sahneleri de burada yazılır.
- **`Blender/`**: Memur Selim, buhurdan, askılık ve mobilya parçaları gibi modelleri üretir.
- **`Kiz/`, `BebekAnim/`, `Jumpscare/`, `Mixamo/`, `UAL/`, `Klip/`, `Karakter/`, `Ardy/`**: karakter ve animasyon işleri.
- **`Odalar/`, `Koridor/`, `Duvar/`, `Zemin/`, `Kapi/`, `Kutuphane/`, `DisMekan/`, `Hayvan/`, `kroki/`, `EvHata/`**: evin odaları, yüzeyleri ve bahçesi.
- **`Ses/`, `Fener/`, `YesilDuman/`, `UI/`, `mahzen_master/`**: ses, ışık, duman ve arayüz işleri.

## Dürüst durum
- Mahzen ve Karakol oynanabiliyor. Yurt, mezbaha ve otel gezilebilen binalar; kendi oynanışları henüz yok.
- Karakol'un yeni hali co-op'ta denenmedi.
- Bazı sistemler (oda görevleri, mühür listesi, açılış sahnesi) oyunun eski döneminden kaldı ve yenilenecek.
