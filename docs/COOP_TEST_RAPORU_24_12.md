# Co-op test raporu — 24.12.2026

## Nasıl test edildi
Aynı bilgisayarda iki ayrı oyun süreci açıldı: **kuran** (sunucu) ve **katılan** (istemci). Aralarında gerçek ağ bağlantısı vardı (127.0.0.1).
Eylemler gerçek oyun yolundan verildi (tuş basma, sunucu çağrısı). Her adımdan sonra iki tarafın durumu ayrı ayrı okunup karşılaştırıldı.

- Kod: `Source/MyProject2/CoopTest.cpp` (nihai/Shipping pakete girmez), `Tools/coop_test.py`, `Tools/coop_ic.py`
- Oturum kurmak: `Tools/coop_test.py` içindeki `oturum()` (yaklaşık 1 dk)
- Ham kayıtlar: `Saved/CoopTest/sonuc.jsonl`, `kuran.log`, `katilan.log`

## Sonuç
Temel sistemler (kapı, anahtar, çanta, lanet yakma, asansör, telsiz, kız, zafer, takım kaybı) iki kişiyle çalışıyor.
Ama **1. madde yüzünden co-op şu an normal akışta oynanamıyor**: ikinci oyuncu doğamıyor.

## Bulunan sorunlar

### Kritik
**1. İkinci oyuncu boşluğa düşüyor (co-op oynanamaz).**
Haritada tek doğuş noktası var (1453, 2090). Kuran ön salonda tam orada beklediği için motor yer bulamıyor, katılanı (0,0,0)'da doğuruyor; düşüp yok oluyor.
İlk katılışta ve TEKRAR DENE sonrasında oldu. Kuran 2,4 m kenara çekilince sorun kalktı.
Öneri: 4 doğuş noktası; doluysa yakınına koyan emniyet.

**2. İkinci oyunda çökme — DÜZELTİLDİ (tek kişilikte de olur).**
İlk oyundan sonra TEKRAR DENE'ye basınca ya da yeniden katılınca oyun çöküyordu. `MhBeden.cpp:296`: gizli materyalin adresi kalıcı saklanıyor, harita değişince boşa düşüyordu.
Düzeltmeden sonra ikinci/üçüncü oyuna geçiş, yeniden katılma ve DEVAM ET çökmeden geçti. Paketli oyunda ayrıca denenmedi.

**3. Ölen katılan doğduğu yere dönmüyor.**
Hem lanetten hem kızın yakalamasından sonra öldüğü noktada kaldı. Lanetli kapının önünde ölünce birkaç saniye sonra ikinci kez ölüp izleyici oldu. Kuranda sorun yok.
Sebep: karakterde konum için istemciye güvenen iki hareket ayarı açık, sunucunun ışınlaması eziliyor. Bu ayarlar sunucunun hile denetimini de kapatıyor.
Öneri: yeniden doğuşta istemciye de ışınlama komutu gönder.

**4. DEVAM ET yerdeki sonradan oluşmuş eşyaları kaybediyor (tek kişilikte de olur).**
Yere atılmış anahtar ve lanet geri gelmedi. Anahtarın başka kopyası olmadığından oyun bitirilemez hâle gelebilir. Çakmak/gaz/pil/panzehir de eskisi gibi değil, yeniden dağıtılıyor.
Öneri: kayıtta olup haritada olmayan eşyayı yeniden doğur.

### Önemli
**5. Askıya asılan lanet diğer oyuncuda görünmüyor (iki yönde).**
Asma yalnız asan kişinin bilgisayarında oluyor. Katılan asınca sunucudaki çantasında lanet duruyor; arkadaşı "bu kapının laneti sende yok" yoluna düşüyor. Yakınca iki taraf eşitleniyor.

**6. Katılan, kuranı odaya kilitleyebiliyor.**
"Odada oyuncu var" denetimi katılanın bilgisayarında yalnız kendisini görüyor, sunucu yeniden bakmıyor. Tersi yönde (kuran yakarken) koruma çalışıyor.

**7. Anahtarsız oyuncu yanan laneti alınca oyun yanlış bilgi veriyor (tek kişilikte de olur).**
"Kapı açılabilir" yazıyor, buhurdan ekrandan kalkıyor; oda mühürlü kalıyor. Yeniden asılan lanet bir daha "yanık" görünmüyor.

**8. İki kapılı odada lanet alınınca yalnız bir kapı açılıyor (tek kişilikte de olur).**
Diğer kapı mühürlü kalıyor ama buhurdanlar alan kişinin ekranında iki kapıdan da kalkıyor.
Karar gerekiyor: lanet oda başına mı, kapı başına mı kalkmalı?

**9. Ölen arkadaşın gizli bedeni odadaysa o oda lanetlenemiyor.**
Kuran "önce odadan çık" uyarısı alıyor. Öneri: ölüleri sayma.

### Orta / küçük
**10. Sonradan oluşan eşyaların adı katılanda boş.** 33 sarf eşyası, atılan anahtarlar ve lanetler. Eşya doğru yerde ve alınınca çantaya doğru adla giriyor; ama katılan yerdekinin ne olduğunu okuyamaz.

**11. Laneti askıdan alan katılanın çantasında olmayan lanet görünüyor.** Asıl lanet yakan kişinin çantasında kalıyor.

**12. DEVAM ET'te aynı adlı sarflar teke iniyor.** Katılanın iki panzehirinden biri kayboldu.

**13. Katılan dolaba saklanamaz.** Kod istemcide hemen çıkıyor (`OyunDestek.cpp:573`). Koddan kesin; oyunda sınanamadı.

**14. Ölen oyuncu çıkıp yeniden girince canlı dönüyor.** İstersen kural olarak kalabilir.

**15. Çekmecelerde sunucu mesafe denetimi yok.** Katılan 12-17 m uzaktaki çekmeceleri açabildi. Normal oyunda görünmez, hileye açık.

**16. Sayı uyuşmazlığı:** oyun zaferi 22 odada veriyor, kapının iç mesajı "1 / 20" diyor.

## Doğru çalışanlar
- **Bağlantı:** katılma, ön salon, TAMAM ile başlama, kopunca oyunun sürmesi, yeniden katılma, kuran çıkınca menüye dönüş
- **Kapı/anahtar:** kilit, açma-kapama, menzil denetimi, aynı eşyaya aynı anda uzanma, atma ve devretme
- **Lanet:** yakınca iki kapının da mühürlenmesi, duman ve buhurdanın iki tarafta görünmesi, çakmak yakıtı, kapı önünde can kaybı
- **Eşya/araç:** gazla doldurma, pil, panzehir, telsiz alma ve bas-konuş durumu, asansör, çekmece eşitliği
- **Kız:** iki tarafta aynı yerde (0,5-1 m fark), doğru kişiyi yakalıyor, ölenden sonra diğerine yöneliyor
- **Bitiş:** zafer, takım kaybı ve "artık bitirilemez" ekranları iki tarafta; mahsur kalanı arkadaşı kurtarabiliyor
- **Kayıt:** otomatik kayıt, kapı/mühür/buhurdan durumu, kayıtlı odaya katılma

## Kesinleşmeyenler
- **Kuranın dolaba saklanması:** V tuşu test düzeneğinden tetiklenemedi. Oyunun hatası olduğu kanıtlanmadı.
- **Harita ekranı (H):** tuşa basıldı ama ekranın açıldığı doğrulanmadı.
- **Kızın görünürlüğü:** kız birkaç saniye katılanda görünür, kuranda gizliydi. Bilinçli solma mı, hata mı belli değil.
- **Zaman yavaşlaması:** katılanın envanterinde bir kez oyun hızı donuk ölçüldü, tekrarında olmadı.

## Test edilmeyenler
Steam daveti ve oda kodu, internet gecikmesi, mikrofon/ses, görüntü kalitesi ve FPS (görüntü kapalıydı), bebek (haritada oyun sırasında bulunamadı), kasa (haritada kasa yok), 3-4 oyuncu, paketli oyun, eğlence/gerilim.

## Bu turda koda dokunduklarım
- `MhBeden.cpp`: 2. maddedeki çökme düzeltmesi (testi engelliyordu)
- `MobilyaYoneticisi.cpp`, `YesilSis.cpp`: yalnız yardımcı işlev adları (derleme çakışması). Aynı ad çakışması riski LanetBuhurdan/LanetSistemi ve LanetTasma/YesilDuman/EtkilesimIpucuHUD'da sürüyor.
- `CoopTest.cpp`: yeni test dosyası
- Harita ve Blueprint'lere dokunulmadı.

## Önerilen düzeltme sırası
1. Doğuş noktaları (1) ve yeniden doğuş (3)
2. Kayıtta kaybolan eşyalar (4, 12)
3. Lanet asma/yakma/almanın sunucuya taşınması (5, 6, 7, 8, 9, 11)
4. Eşya adları (10), dolap (13), küçükler (14-16)
5. Aynı testin baştan koşulması

## Ek: bütün denetimler
87 denetim: 61 geçti, 24 kaldı, 2 belirsiz. Kalanların bir kısmı aynı sebebin tekrarıdır.

| No | Sonuç | Denetim |
|---|---|---|
| 1.1 | KALDI | Ikinci oyuncunun karakteri doguyor (kuran dogus noktasinda beklerken) |
| 1.2 | GECTI | On salon ekrani ikisinde de acik |
| 1.3 | GECTI | TAMAM sonrasi on salon kapaniyor |
| 1.4 | KALDI | Esyalar iki makinede ayni yerde ve ayni adla |
| 1.5 | GECTI | Kapilar iki makinede ayni |
| 1.6 | GECTI | Telsizler iki makinede |
| 1.7 | KALDI | Sonradan dogan 33 sarf esyasinin adi kopyada var |
| 1.8 | GECTI | Kuran dogus noktasindan uzaktayken ikinci oyuncu duzgun doguyor ve goruluyor |
| 2.1 | GECTI | Katilan anahtarsiz kilitli kapiyi acamiyor |
| 2.2 | GECTI | Uzaktan (menzil disi) esya alinamiyor |
| 2.3 | GECTI | Katilan anahtari aliyor; iki makinede cantada, yerden kalkiyor |
| 2.4 | GECTI | Katilan anahtarla aciyor, iki makinede acik |
| 2.5 | GECTI | Kilidi acilmis kapiyi anahtarsiz arkadas kapatip acabiliyor |
| 2.6 | GECTI | Iki kisi ayni anda alinca esya tek kisiye gidiyor |
| 2.7 | GECTI | Firlatilan anahtar iki makinede ayni yerde |
| 2.8 | GECTI | Kuran yere atilan anahtari aliyor (anahtar devri) |
| 2.9 | KALDI | Firlatilan anahtarin adi katilanda gorunuyor |
| 2.10 | GECTI | Katilan adsiz gorunen anahtari alinca canta dogru |
| 2.11 | GECTI | Katilan kilidi acilmis kapiyi ac/kapa yapabiliyor (kapi onunde) |
| 3.1 | GECTI | Katilan laneti askiya asiyor (kendi ekraninda) |
| 3.2 | KALDI | Asilan buhurdani kuran da goruyor |
| 3.3 | KALDI | Asinca lanet sunucudaki cantadan da dusuyor |
| 3.4 | KALDI | Kuran, katilanin astigi laneti yakabiliyor |
| 3.5 | GECTI | Katilan yakinca odanin tum kapilari iki makinede muhurlu+kapali |
| 3.6 | GECTI | Cakmak yakiti kullaninca iki makinede dusuyor |
| 3.7 | GECTI | Yanan buhurdan odanin iki kapisinda, iki makinede |
| 3.8 | GECTI | Yesil duman/kaynak iki makinede |
| 3.9 | GECTI | Oda anahtari olan katilan yanan laneti alinca muhur+buhurdan iki makinede kalkiyor |
| 3.10 | GECTI | Alinan lanet hem sunucu hem katilan cantasinda |
| 3.11 | GECTI | Sondurunce buhurdan iki makinede kalkiyor |
| 3.12 | KALDI | Kuranin astigi laneti katilan goruyor |
| 3.13 | GECTI | Katilan odanin icindeyken kuran yakamiyor |
| 3.14 | GECTI | Kuran yakinca muhur+buhurdan+duman iki makinede ayni |
| 3.15 | KALDI | Kuranin yaktigi laneti anahtarli katilan alabiliyor |
| 3.16 | KALDI | Kuran odanin icindeyken katilan yakamiyor (iceri kilitlenme korumasi) |
| 3.17 | KALDI | Anahtarsiz oyuncu yanan laneti alamiyor ve ekranda da alinmis gorunmuyor |
| 3.18 | GECTI | Iceride kalan, anahtariyla kapiyi iceriden acip cikabiliyor |
| 3.19 | GECTI | Katilanin askidan aldigi lanet sunucuda kayboluyor mu (kaybolmamali) |
| 3.20 | KALDI | Katilan laneti askidan alinca kendi cantasi sunucuyla ayni (hayalet lanet yok) |
| 3.21 | KALDI | Iki kapili odada lanet alininca iki kapinin muhru de kalkiyor (kuran, tek kisilik yolu) |
| 4.1 | GECTI | Katilan gazla cakmak dolduruyor |
| 4.2 | GECTI | Can doluyken panzehir bosa harcanmiyor |
| 4.3 | GECTI | Katilan telsizi aliyor (Q), iki makinede raftan kalkiyor |
| 4.4 | GECTI | Katilan T basili tutunca kuran bunu biliyor, birakinca bitiyor |
| 4.5 | GECTI | Katilanin actigi cekmece/kapak iki makinede ayni |
| 4.6 | KALDI | Sunucu uzaktaki mobilyayi reddediyor (menzil denetimi) |
| 4.7 | BELIRSIZ | Kuran dolaba girip cikabiliyor |
| 4.8 | BELIRSIZ | Katilan dolaba saklanabiliyor |
| 5.1 | GECTI | Asansor anahtar olmadan calismiyor (kabin icinden) |
| 5.2 | GECTI | Katilan asansorle kat degistiriyor, iki makinede ayni yukseklik |
| 5.3 | KALDI | Katilan lanet (buhurdan) atiyor: dogru sekil, iki makinede, adi dolu |
| 5.4 | GECTI | Envanter/harita/duraklatma acmak oyunu kimse icin yavaslatmiyor |
| 6.1 | GECTI | Lanetli kapinin onunde duran katilanin cani azaliyor (sunucuda) |
| 6.2 | GECTI | Katilan panzehirle iyilesiyor |
| 6.3 | KALDI | Katilan ilk olumde dogdugu yerde yeniden doguyor, iki makinede ayni konumda |
| 6.4 | GECTI | Ilk olumde canta korunuyor |
| 6.5 | GECTI | Yeniden dogan katilan yuruyebiliyor |
| 6.6 | GECTI | Ikinci olumde katilan izleyici oluyor, oyun digeri icin suruyor |
| 6.7 | GECTI | Olenin esyalari yere kaliyor, kuran gorebiliyor |
| 6.8 | KALDI | Yuruyen katilanda sunucu isinlamasi (yeniden dogus) tutuyor |
| 7.1 | GECTI | Katilan kopunca kuranin oyunu suruyor, katilan menuye donuyor |
| 7.2 | GECTI | Kopan oyuncu ayni oturuma yeniden katilabiliyor (cokmeden) |
| 7.3 | GECTI | Yeniden katilanda kapi/muhur durumu dogru |
| 7.4 | GECTI | Yeniden katilanda esyalar dogru (alinmislar geri gelmiyor) |
| 7.5 | GECTI | Yeniden katilanda yanan buhurdanlar dogru |
| 7.6 | GECTI | Kuran ana menuye donunce katilan da menuye donuyor (takilmiyor) |
| 7.7 | KALDI | Olmus oyuncu cikip girince canli donmuyor |
| 8.1 | GECTI | Cikmaz algilama: anahtari yok edilmis oda muhurlenince "bitirilemez" karari |
| 8.2 | KALDI | TEKRAR DENE (ikinci oyun) cokmeden aciliyor - DUZELTME ONCESI |
| 8.3 | GECTI | Butun odalar lanetlenince ZAFER iki ekranda cikiyor |
| 8.4 | KALDI | TEKRAR DENE sonrasi iki oyuncu da yeni oyunda doguyor (duzeltmeden sonra) |
| 8.5 | GECTI | Biri anahtarsiz iceride mahsur, anahtar disaridaki arkadasta: oyun bitmiyor |
| 8.6 | GECTI | Disaridaki arkadas anahtarla mahsur kalani kurtarabiliyor |
| 9.1 | GECTI | DEVAM ET: kapi/kilit/muhur durumu geri geliyor |
| 9.2 | KALDI | DEVAM ET: yerdeki butun esyalar geri geliyor (atilan anahtar, sarflar) |
| 9.3 | KALDI | DEVAM ET: iki oyuncunun cantasi eksiksiz birlesiyor |
| 9.4 | GECTI | DEVAM ET: muhurlu odalarin yanan buhurdanlari geri geliyor |
| 9.5 | GECTI | Kayittan acilan odaya katilinabiliyor |
| 10.1 | GECTI | Kiz hareket ediyor ve iki makinede ayni yerde (kayma cm) |
| 10.2 | GECTI | Kiz katilani yakaliyor: jumpscare yakalananda oynuyor, ilk can gidiyor |
| 10.3 | KALDI | Kizin yakaladigi katilan dogdugu yere donuyor |
| 10.4 | GECTI | Ikinci yakalanmada katilan izleyici, kiz diger oyuncuya yoneliyor |
| 10.5 | GECTI | Kuran yakalaninca dogdugu yere donuyor |
| 10.6 | GECTI | Iki oyuncu da olunce takim kaybi iki ekranda |
| 10.7 | KALDI | Olen arkadasin cesedi odadayken kuran o odayi yakabiliyor |
| 10.8 | GECTI | Kuran once olunce oyun katilan icin suruyor |
| 10.9 | GECTI | Kuran izleyiciyken katilan oda lanetleyebiliyor |
