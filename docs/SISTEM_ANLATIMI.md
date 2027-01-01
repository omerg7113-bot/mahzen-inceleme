# anaoyun — Sistemin Bütünsel Anlatımı

Bu metin, oyunun şu an nasıl çalıştığını baştan sona tek bir akış içinde anlatıyor. Evin
fiziksel yapısından kızın duyularına, fenerin ışığından kapı-kasa matematiğine kadar her
parça, nasıl keşfedildiği ve neden o biçimde kurulduğuyla birlikte yerli yerine konuyor.

Evin kendisi iki katlı, tek bir seviyede (`/Game/FirstPerson/Maps/FirstPersonMap`) yaşıyor
ve toplam bin iki yüz on bir aktörle başlayan bir dünya. İkinci kat, birinci katın yukarıya
iki yüz doksan beş birim öteletilmiş bir kopyası; yürünebilir zeminin yüksekliği alt katta
üç yüz elli dokuz, üst katta altı yüz kırk dokuz civarında oturuyor. Oyuncu, evin
merkezindeki koridorda, bin yüz seksen sekiz/bin yedi yüz yirmi altı koordinatında
doğuyor — bu sayıyı eski bir nottan hatırladığım değerle karıştırmıştım, bu oturumda
yeniden ölçüp düzelttim. Ev on odadan oluşuyor: Depo, Kütüphane, Lavabo, Merdiven, Mutfak,
Ofis, Salon, Tapınak, Yatak Odası ve Çocuk Odası; her biri iki katta birer kez var. Odaların
sınırları kapıların üzerinde `OdaMerkez` ve `OdaYariBoyut` alanlarıyla saklanıyor, yani ev
aslında kendi geometrisini kapılarında taşıyor. Örneğin Depo, x ekseninde doksan iki ile
beş yüz on beş, y ekseninde beş yüz seksen beş ile bin iki yüz seksen dört arasında uzanan
bir kutu. Bu kutular sonradan anahtar dağıtım matematiğinin iskeleti oldu. Dünyada ayrıca
kırk bir kapı, yirmi kasa, yirmi mühür, kırk altı anahtar aktörü (bunların ikisi haritanın
yüz bin birim altına park edilmiş şablon) ve tek bir kız var.

Kız, `kızyurume`, bu evin içinde üç ayrı ruh hâliyle dolaşıyor: Hayalet, Takipçi ve Agresif.
Mod döngüsü yirmi saniyede bir, `SayacimBP` adlı bir zamanlayıcı döngüsüyle dönüyor;
değişimden beş saniye önce ekranda bir geri sayım beliriyor ve hangi modun geleceğini
söylüyor. Hareketin kalbi `HareketBP` adlı olayda atıyor ve bu olay, zorluk seviyesine göre
çeyrek ile dörtte üç saniye arasında değişen aralıklarla çağrılıyor. Kız oyuncunun konumunu
doğrudan bilmiyor; onun yerine bir posta kutusu mantığıyla çalışıyor. Kapılar açılıp
kapandığında, anahtarlar yere düştüğünde, bu olaylar kıza bir ses konumu bırakıyor; kız da
her turda bu kutuyu kontrol edip sesi duyup duymadığına karar veriyor. Duyma kararı iki
şarta bağlı: mesafe, ve Takipçi modundaysa aynı katta olma zorunluluğu. Agresif modda duyma
yarıçapı bin beş yüz elli, Takipçi modda bin beş yüz; Hayalet modda hiç tetik almıyor ama
posta kutusunu da tüketmiyor, dolayısıyla Hayalet sırasında duyulan bir ses bir sonraki
tetik alan mod başladığında kuyruktan çıkıp işleniyor. Sesin yanında bir de görüş var:
oyuncu menzildeyse, kızın bakış konisinin içindeyse (kosinüs eşiği yarım, yani artı eksi
altmış derece) ve aradaki ışın izi engelsizse, hedef doğrudan oyuncunun konumu oluyor ve bu
her karede tazeleniyor.

Bu oturumun ilk işi, kızın bu hedef takibini bitirme biçimini değiştirmekti. Eskiden kız
köşe tahmin noktasına vardığında ya da görüşü koptuğunda bir anda devriye moduna geri
dönüyordu; bu, oyuncuya karşısında bir durum makinesi olduğunu hissettiriyordu. Artık araya
bir nefes molası giriyor. Görüş koptuğu ilk karede kız son gördüğü konuma oyuncunun hız
vektörünün normalini dört yüz elli birimle çarpıp ekliyor, sonucu navmesh'e oturtuyor ve
oraya yöneliyor; aynı anda `KoseTahmini` adlı bir bayrak kalkıyor. O hedefi bırakacağı anda
— ister varmış olsun, ister zaman aşımına uğrasın — bu bayrak görülüyorsa kız duruyor.
Durmak burada mecazi değil: `Duraklatildi` doğru oluyor, tetik düşüyor, karakterin
`MaxWalkSpeed` değeri sıfıra çekiliyor ve hareket bileşenine anında durma emri veriliyor.
Bundan sonraki iki saniye boyunca, hareket kararının önüne yerleştirdiğim bir kapı hem
tetik takibini hem de gezinmeyi bloke ediyor; her turda durma emri yeniden veriliyor ki
fizik onu sürüklemesin. Süre dolduğunda bayrak iniyor ve hızı devriye değerine, yani yüz
kırka dönüyor. Ama bu iki saniye mutlak değil: o sırada yeni bir ses kabul edilirse ya da
oyuncu yeniden görüş konisine girerse, kabul zincirlerine eklediğim iptal düğümleri molayı
anında bozuyor ve hızı takip değerine, iki yüze çıkarıyor. Yani kız kapının arkasında durup
dinliyor; bir şey duyarsa fırlıyor, duymazsa yavaşça devriyesine dönüyor.

Bu kadar basit görünen bir davranışın iki sinsi yan etkisi vardı ve ikisini de kapatmak
gerekti. Birincisi sıkışma gözcüsüydü: kız hızı yirminin altında kaldığında bir sayaç
artıyor ve sekize ulaşınca onu hafifçe dürtüyordu. Zor seviyede hareket aralığı çeyrek
saniye olduğu için sekiz tur tam iki saniye ediyor — yani benim iki saniyelik molam
gözcünün eşiğine birebir denk geliyordu ve her molada kız dürtülecekti. Gözcünün koşulunu
"hız düşük ve duraklamış değil" hâline getirdim. İkincisi ayak sesiydi: ayak sesi aralığı
mesafeye bağlı çalıştığı için kız dururken bile adım atıyormuş gibi ses çıkarıyordu; onu da
duraklama sırasında susturdum. Devriye hızını yüz kırka indirmek ayrıca karakterin varsayılan
yürüme hızını da değiştirdi; artık kız dolaşırken yavaş, kovalarken hızlı.

Mod olasılıkları ikinci konuydu. Zor seviyede tablo yüzde elli Agresif, yüzde otuz Takipçi,
yüzde yirmi Hayalet diyordu ama ölçülen dağılım bundan on puana varan sapmalar gösteriyordu.
Sebep, her döngüde bağımsız bir zar atılmasıydı; kısa oyunlarda bu doğal olarak savruluyor.
Yerine açık-ağırlıklı bir seçim koydum: her mod için hedef pay ile o ana kadarki gerçekleşme
arasındaki fark hesaplanıyor, negatifler sıfıra kırpılıyor, kalan açıklar normalize edilip
eşik olarak kullanılıyor, seçimden sonra ilgili sayaç ve toplam artıyor. Rastgelelik duruyor
ama birikmiş borç her döngüde geri kapanıyor. Ölçtüğümde zaman payı elli üç virgül üç,
yirmi altı virgül yedi ve yirmi oldu; yani sapma en fazla üç virgül üç puan, döngü sayımında
ise yarım döngü. Eski koda göre üç kat iyileşme.

Bunları kurduktan sonra on iki dakikalık bir otonom koşu yaptım. Kapılar kilitli, ölüm
kuralı normal, bot gerçekten oyunu oynamaya çalışıyor: anahtar topluyor, kasa açıyor, mühür
alıyor. Koşu yedi yüz on beş saniye oyun süresi ve iki bin yüz kırk beş örnek üretti, log'da
sadece yirmi altı hata vardı ve hepsi bilinen `bm_key / Set Static Mesh` uyarısıydı; kızda
sıfır hata. Beş dakika on dokuzuncu saniyede log'a "OYUN BİTTİ - THE END" düştü: kız oyuncuyu
yakalamıştı. Bu, ilk bakışta mod döngüsünün donması gibi görünmüştü; aslında oyun bitmişti ve
kızın hareket bloğu `OyunBittiMi` kapısıyla kapandığı için o kapının önünde duran sıkışma
gözcüsü dört yüz saniye boyunca boşa yetmiş beş kez dürtmüştü. Canlı pencerede ise watchdog
hiç çalışmamıştı. O pencerede on duraklama, on bir köşe tahmini (onu molayla sonuçlandı),
on iki görüş kurulması, üç sıkışma epizodu (hepsi dört saniye, toplamın yüzde üç virgül
dokuzu) ve kırk bir bin altmış yedi birimlik yürüyüş vardı.

Ses tetiklerini ölçemediğim için ayrıca bir stres testi yaptım: kırk bir kapının hepsi
sırayla, tam iki saniyede bir — yani debounce eşiğinin tam üstünde — açılıp kapatıldı,
oyuncu sabit durdu. Seksen sekiz olay oluştu, kırk yedisi açılma kırk biri kapanma; demek ki
kapanma da tetik üretiyor. Ham uyum yüzde yetmiş beş çıktı ama sapmaların dökümü sistemin
aslında doğru çalıştığını gösterdi. On beş olayda debounce beklerken kabul gelmişti; kabul
gecikmesi iki tepeli bir dağılım yapıyordu, sıfır virgül üç ve bir virgül yedi saniye. Bir
virgül yedi saniyelikler, debounce penceresinin bitmesini bekleyip kuyruktan çıkanlardı —
yani "debounce'a takılan ses yutulmuyor, bekliyor" düzeltmesi gerçekten çalışıyor. İki olayda
Hayalet modunda duyulan ses, bir buçuk saniye sonra mod değişince işlenmişti; bu da bilinen
bayat posta kutusu davranışı. Üç olayda ise kız o anda oyuncuyu gördüğü için görüş dalı kapı
hedefini üzerine yazmıştı, bu benim ölçüm artefaktımdı. Geriye yalnızca iki açıklanamayan
red kaldı ve ikisi de üst kat kapılarıydı, bin dört yüz kırk dört ve bin dört yüz seksen
sekiz birimde — yani Agresif yarıçapının yüzde doksan üç ila doksan altısında; büyük
ihtimalle posta kutusu konumunun navmesh'e oturtulması noktayı menzilin birkaç birim dışına
itiyor. Düzeltilmiş uyum yüzde doksan yedi virgül yedi. Eşikler de temiz çıktı: Agresif bin
beş yüz yirmi sekiz birime kadar kabul etti, Takipçi bin iki yüz elli iki; yarıçap dışı
yirmi bir olayın yirmi biri, Takipçi'nin kat farklı sekiz olayının sekizi reddedildi. Kabul
edilen yirmi dokuz tetiğin dokuzu hedefe vardı, ortalama üç yüz elli bir birim yaklaşma, en
iyisi sekiz yüz doksan iki birim. En güzeli, altı molanın dördü yeni bir kapı sesiyle yarıda
kesildi ve kız anında takip hızına geçti — istenen davranış stres altında kanıtlanmış oldu.
O koşuda watchdog sıfır, sıkışma tek bir üç saniyelik epizot, kaplama yirmi üç hücre ile
şimdiye kadarki en iyisiydi. Bir de yan tespit: kız dört kez oyuncuya yetmiş ile doksan bir
birim mesafede durdu ve öldürmedi, çünkü oyuncunun kamerası ona dönük değildi; "görmediğin
sürece öldürmez" kuralı dibinde dursa bile tutuyor.

Buradan arayüze geçtik. Etkileşim sistemi aslında etiket tabanlı ve oyuncunun üzerindeki
`BPC_EtkilesimVurgu` bileşeni tarafından her karede yürütülüyor: kameradan altmış birim
yarıçaplı, bin iki yüz altmış birim menzilli bir küre izi atılıyor, çarpılan aktörün
etiketine bakılıyor ve ona göre ipucu metni ile beyaz çerçeve (özel derinlik maskesi)
ayarlanıyor. Kapılar `Etk|F|Open`, kasalar `Etk|T|Open`, toplanabilirler `Etk|Q|Collect`,
notlar `Etk|F|Read` taşıyor. Senin şikâyetin beyaz çerçevenin on iki metreden gelmesiydi;
önce kapıya bakmanın yanına "kapının kutusunun içinde olma" şartını ekledim, sonra isteğin
üzerine nişanı kapılar için tamamen kaldırdım. Artık ışın hiçbir etkileşimli şey bulamadığı
her karede devreye giren ikinci bir yol var: tüm kapılar taranıp oyuncuya en yakını
bulunuyor ve oyuncu o kapının çarpışma kutusuyla örtüşüyorsa hedef o kapı oluyor. Ölçtüm:
yedi yüz elli altı ve üç yüz iki birimden kapıya bakmak hiçbir şey hedeflemiyor, altmış
birimde yani kutunun içinde kapı hedefleniyor, kapıya sırtını dönmek hiçbir şeyi
değiştirmiyor. Kasa, anahtar, mühür ve not eski kamera nişanıyla çalışmaya devam ediyor;
kapı box'ı dışındayken kasaya bakınca hedefin kasa olduğunu ayrıca doğruladım.

Kapı uyarı yazısı ayrı bir hikâyeydi. Kilitli kapıya basınca beliren "... anahtarını bul"
metni hiç gitmiyordu. Sebep şuydu: kapı Blueprint'i widget'ı yaratıp görüntüye ekliyor, iki
saniyelik bir Delay'den sonra kaldırıyordu; ama Delay gecikmeli bir düğüm ve aynı aktörde
yeniden tetiklendiğinde önceki bekleyişi iptal edip baştan başlıyor. İnsan kapı açılmayınca
doğal olarak F'ye birkaç kez basıyor, her basışta yeni bir widget doğuyor, Delay sıfırlanıyor
ve kaldırma emri yalnızca en son widget'a gidiyor; öncekiler ekranda kalıyordu. Çözümü
widget'ın kendi içine taşıdım: artık her örnek kendi `Construct` olayında üç saniyelik bir
gecikme sayıp kendini kaldırıyor, kaç tane üst üste doğarsa doğsun hepsi temizleniyor. Kapı
tarafındaki gecikmeyi de üçe çektim ki ikisi aynı anı hedeflesin. Metnin kendisi de
küçültülüp sağa alındı: punto kırktan yirmiye indi, bir piksellik siyah kontur eklendi,
rengi sıcak kreme çevrildi, hizalaması sağa yaslandı ve kutu ekranın sağ kenarına, orta
yüksekliğe çapalandı.

Ses tarafında asıl sorun beklediğimden daha temeldi. Ayak sesleri C++ tarafındaki
`AudioFunctionLibrary` üzerinden, beş ahşap adım dalgasından biri seçilip konumda
çalınıyordu — ama o dalgaların hiçbirinde attenuation tanımlı değildi. Attenuation'sız bir
sesi motor mesafeye göre kısmaz; yani kız haritanın öbür ucunda da olsa ayak sesi aynı
seviyede geliyordu, üstelik yönü de duyulmuyordu. Aynı durum kızın üzerindeki `UgultuAudio`
bileşeni için de geçerliydi. İki attenuation varlığı oluşturdum: ayak sesleri için yüz elli
birim iç yarıçap ve bin beş yüz birim sönüm, uğultu için üç yüz ve iki bin altı yüz; ikisi
de NaturalSound eğrisiyle ve uzamsallaştırma açık, stereo yayılımı yüz yirmiye daraltılmış.
Bunları beş adım dalgasına, uğultu dalgasına ve uğultu bileşenine (hem Blueprint şablonuna
hem seviyedeki örneğe) atadım. Uğultunun mesafeye bağlı ses çarpanı zaten vardı, yakın
seviyeyi birden bir virgül dörde çıkardım. Ölçtüğüm eğri sıfır-iki yüz elli aralığında bir
virgül otuz iki, iki yüz elli-beş yüzde bir virgül on dokuz, beş yüz-yedi yüz ellide bir
virgül sıfır sekiz, yedi yüz elli-binde sıfır virgül doksan üç. Oyuncunun kendi ayak sesini
ise tamamen silmek yerine geri alınabilir yaptım: yeni bir `KendiAyakSesiAcik` bayrağı
varsayılan olarak kapalı ve çağrının önünde bir dal duruyor. Molaya koyduğum hırıltı ve
nefes seslerini de isteğin üzerine kaldırdım; kızın grafiğinde artık hiç ses çalma düğümü
yok, boşluğu uğultu ve yaklaşan ayak sesleri dolduruyor. Bu arada bir uyarı: ses dalgasını
Python'dan `new_object` ile kurduğum bir SoundCue motoru çökertti (ses düğümü
ayrıştırmasında dizi taşması); o varlığı etkisizleştirdim ama Content Browser'dan silmekte
fayda var.

Envanter ve menü tarafında üç şey istemiştin. Kapat butonu kalktı; envanter artık E ile
kapanıyor ve bunu widget'ın kendi Tick'ine bağladım, çünkü oyun donmuşken karakterin tuş
olayları çalışmaz ama widget'ın tick'i ve tuş durumu sorgusu çalışır. E aynı zamanda oda
mühürleme tuşu olduğu için oyuncu tarafına bir koruma ekledim: envanter açıkken E yalnızca
kapatıyor, mühürlemiyor. Envanter açıldığında oyun duruyor, kapandığında devam ediyor; aynı
şekilde oyun, menüdeki dört zorluktan biri seçilene kadar donuk bekliyor. Durdurma için
`Set Game Paused` yerine global zaman genişlemesini on binde bire çekmeyi seçtim, çünkü
gerçek duraklatma hem karakterin girdi olaylarını komple kesiyor hem de C++ tarafındaki
menü başlatma fonksiyonunun kurduğu bir buçuk saniyelik dünya zamanlayıcısını dondurup
menüyü hiç kapatmayacak hâle getiriyordu. Dondurmayı menünün kendi `Construct` olayına
koydum ki menü herhangi bir sebeple açılmazsa oyun kilitli kalmasın, çözmeyi de dört butonun
zincirinin en başına. Ölçüm net: menüde ve envanterde kız sekiz saniyede sıfır virgül sıfır
birim hareket etti, oyun akarken altı saniyede dört yüz altmış dokuz ve iki yüz elli bir
birim. Tek farkı, sesler donmada da çalmaya devam ediyor.

Ve asıl büyük iş, anahtar sistemi. Önce envanteri çıkardım: kırk bir kapı yalnızca on iki
farklı anahtar istiyordu ve birinci kat ile ikinci kat kapıları aynı anahtarı paylaşıyordu;
"2. Kat koridor anahtarı" ve "2. Kat başlangıç anahtarı" adlı iki aktör dünyada duruyordu
ama hiçbir kapı onları istemiyordu, yani kata özel anahtar fikri başlanıp yarım bırakılmıştı.
Senin tercihinle on oda çarpı iki kat, yirmi oda anahtarı kurduk; Giriş ve Koridor kapıları
iki katta ortak kaldı, toplam yirmi iki kapı anahtarı. Ama önce bir düzeltme gerekti: bazı
oda kapıları varsayılanda kalıp "başlangıç anahtarı" istiyordu. Bunu dört yönde sonda atarak
ölçmeye kalktığımda yanıldım; iki yüz altmış birimlik sondalar iki yüz on birim yüksekliğindeki
ince Merdiven odasının üzerinden atlıyordu. Her kapıdan her oda kutusuna gerçek mesafeyi
hesaplayınca tablo netleşti: yirmi dört kapı tek bir odaya bitişik, altı kapı iki odanın
arasında, on bir kapı gerçekten sirkülasyonda. Yanlış etiketlenmiş olanlar tam olarak dört
taneydi — `bp_kapı6` ve `bp_kapı23` otuz birim mesafeyle Ofis'e, `bp_kapı9_Ayna` ve
`bp_kapı9_Ayna2` yirmi beş ila yirmi sekiz birimle Çocuk Odası'na ait. Elle yazılmış,
denetlenebilir bir tabloyla kapıların istediği anahtarları yeniden kurdum, on üst kat
anahtar aktörünü yeniden adlandırdım, iki öksüz aktörü ortak isme döndürdüm. Sonuç yirmi iki
anahtar türü, bunların yirmisi oda anahtarı, her türün en az bir aktörü var ve kullanılmayan
aktör kalmadı.

Rastgele dağıtımın çözülebilir olması için evin kilit topolojisini bilmek gerekiyordu.
Kapılar kilitliyken editör dünyasının navmesh'inin gerçekten bloke ettiğini doğruladım
(kapıların NavModifier bileşeni `NavArea_Null` taşıyor; Salon'dan koridora yol kısmi, oda
içi yol tam çıkıyor). Yüz elli birimlik bir ızgarayı iki kat boyunca navmesh'e oturtup yedi
yüz iki nokta elde ettim, sonra tohum noktalardan tam yol sorgularıyla bağlı bileşenleri
çıkardım: kırk bölge. Oyuncu merkez koridorda, otuz beş noktalı bölge on birde başlıyor;
seksen noktalı bölge sekiz büyük koridor halkası; her oda her katta kendi bölgesi; kilitliyken
iki kat birbirinden ayrı; geri kalan on iki bölge bir ila dört noktalık navmesh kırıntısı ve
önemsiz. Kırk bir kapının her biri tam olarak iki bölgeyi ayırıyor, yani kilit grafiği
eksiksiz. Bu grafik üzerinde ileri erişilebilirlik yürüterek her anahtara bir katman atadım:
birinci katmanda başlangıç ve koridor anahtarları, ikinci katmanda dokuz birinci kat oda
anahtarı, üçüncü katmanda kütüphane ile dokuz ikinci kat oda anahtarı, dördüncü katmanda
yalnız ikinci kat kütüphane. Kütüphane'nin üçüncü katmana düşmesi tesadüf değil: o oda
Tapınak'ın arkasında, yani önce Tapınak açılmalı.

Buradaki kural, sistemin tüm güvencesini tek başına taşıyor. Katman t'deki bir anahtar,
yalnızca t'den küçük katmanların anahtarlarıyla erişilebilen bölgelere konuyor. Tümevarım
basit: birinci katman anahtarları hiç anahtar olmadan erişilebilen yerde olduğu için
toplanabilir, onlar toplanınca ikinci katmanın alanı açılır, oradaki anahtarlar toplanabilir
ve böyle sürer. Bir anahtarın kendi kilidinin arkasına düşmesi bu kurguda yapısal olarak
imkânsız; otomatik kontrol de sıfır çakışma verdi. Havuzları ayrıca birbirinden ayrık yaptım,
yani her katman yalnızca bir önceki katmanın açtığı yeni alanı kullanıyor; bu hem iki
anahtarın aynı koordinata düşmesini engelliyor hem de dağılımı dışa doğru yayıyor. Noktalar
kapılardan en az yüz otuz, kasalardan en az yüz kırk birim uzak seçiliyor ki anahtar kapı
aralığında ya da kasanın içinde doğmasın.

Çalışma zamanı tarafı kasıtlı olarak aptal tutuldu, çünkü bu araç setiyle Blueprint'e dizi
değişkeni ekleyemiyorum. Her aday nokta seviyeye `AnahtarKatman|N` etiketli bir TargetPoint
olarak kondu; `bm_key`'e tam sayı bir `KatmanNo` değişkeni eklendi ve her anahtara kendi
katmanı yazıldı. Anahtarın `BeginPlay` zinciri şunu yapıyor: katman numarası sıfırdan
büyükse etiketi kendi numarasından kurup o etiketli tüm aktörleri topluyor, evin
sınırlarında rastgele bir nokta üretip o noktaya en yakın işaretçiyi buluyor, kendini oraya
taşıyor ve kullandığı işaretçiyi haritanın yüz bin birim altına gönderiyor ki başka bir
anahtar aynı noktaya düşmesin. Kasa anahtarları ve park edilmiş şablonlar sıfır katmanda
kaldığı için hiç kıpırdamıyor.

Bu zinciri çalışır hâle getirmek dört ayrı tuzağı geçmeyi gerektirdi ve hepsi öğretici.
Birincisi, joker tipli dizi düğümleri: `Array_Random` ve `Array_Length` eklenti üzerinden
bağlanıyor ama tipleri çözülmüyor, bu yüzden `bm_key` derlenemedi, PIE hiç başlamadı ve
üstüne açılan "Blueprint Derleme Hataları" penceresi editörün oyun iş parçacığını kilitledi.
Somut tipli `FindNearestActor` ve `RandomPointInBoundingBox` ile değiştirince sorun bitti.
İkincisi, pin adının sessizce yutulması: `RandomPointInBoundingBox`'ın pinleri `Center` ve
`HalfSize`, benim verdiğim `Origin` ve `BoxExtent` varsayılanları hiç yazılmamıştı, yani
rastgele nokta her zaman sıfır noktasında kalacak ve her anahtar hep aynı işaretçiyi seçecekti.
Üçüncüsü, güzel görünsün diye eklediğim rastgele kaydırma ve iki yüz yirmi birimlik navmesh
oturtması: bir koşuda bu ikili anahtarı duvarın öbür tarafına, Salon'un içine atladı ve oyun
çözülemez hâle geldi; kaydırmayı kaldırdım. Dördüncüsü ve en sinsisi, saf düğüm yeniden
değerlendirme tuzağı — hafızadaki `ModRastgele` hatasıyla birebir aynı sınıf. Hem
`FindNearestActor` hem `RandomPointInBoundingBox` saf düğüm, yani her kullanımda yeniden
hesaplanıyorlar; sonuçta anahtar X işaretçisine gidiyor ama Y işaretçisi tüketiliyordu.
Çözüm, kapıyı anahtarın kendisine değil katman numarasına bağlamak, en yakın işaretçi
sonucunu grafikte tek bir yerde kullanmak ve tüketilecek işaretçiyi anahtarın yeni konumuna
en yakın işaretçi olarak yeniden bulmaktı. Bir de yan ders: işaretçiyi yok etmek işe
yaramıyor, çünkü yok edilen aktör aynı karede hâlâ etiket sorgusunda dönüyor; taşımak anında
etkili.

Noktaların ızgara gibi hizalı görünmesi haklı bir itirazdı ve onu iki aşamada çözdüm. Önce
her aday noktaya yirmi beş ila altmış sekiz birimlik rastgele bir kaydırma uyguladım, ama
her kaydırmayı tek tek sınadım: yeni nokta navmesh'e oturmalı, kat değiştirmemeli ve
orijinal noktayla arasında tam, yani kısmi olmayan bir yol bulunmalı. Bu son şart, noktanın
duvarın öbür tarafına geçmediğini kanıtlıyor. Beş yüz yirmi noktanın beş yüz yirmisi kabul
edildi, ortalama kayma kırk beş birim. Sonra rastgele örnekleme yerine en-uzak-nokta seçimi
kullandım; her adımda seçilenlere en uzak adayı ekleyip en yakın komşu mesafesi yetmiş beş
birimin altına düştüğünde durduran bir yöntem bu, Poisson-disk dağılımının basit hâli.
Sonuç olarak yüz ellilik ızgara çizgisine denk gelen nokta oranı yüzde kırk dokuz-altmış
beşten sıfıra indi, üçüncü katmanın en yakın komşu mesafesi yetmiş yediden yüz otuz dörde,
ortalaması yüz kırk altıdan yüz seksen ikiye çıktı. Toplam oda anahtarı işaretçisi üç yüz
kırk yedi.

En son kasa anahtarlarını da aynı sisteme aldık, ama onlar için kural daha katı: her kasa
anahtarı yalnızca kendi odasında doğmalı, asla başka bir odada. İşin hoş tarafı, mevcut
zincir etiketi katman numarasından türettiği için her oda-kat çiftine yüz bir ile yüz yirmi
arasında bir numara vermek yetti; Blueprint'e hiç dokunmadım. Yirmi kasanın her birini aynı
kattaki en yakın gerçek navmesh bölgesine eşledim ve hepsi etiketindeki odaya denk geldi.
O bölgelerin üç yüz yetmiş dört noktasını, oda anahtarlarındakiyle aynı doğrulanmış
kaydırmadan geçirdim; üç yüz yetmiş dördü de kabul edildi, yani hiçbiri odasından taşmadı.
Üzerine üç kademeli süzgeç geldi: kapılardan yüz otuz, kasalardan yüz kırk ve oda anahtarı
işaretçilerinden doksan birim uzaklık. Küçük odalarda — Lavabo ve Merdiven gibi — kapı
mesafesini yetmişe kadar gevşetmek gerekti ama hiçbir kasa üç noktanın altına düşmedi; oda
başına üç ile on üç arasında nokta çıktı, toplam yüz yirmi bir işaretçi. Oda anahtarı
işaretçileriyle kırk birimden yakın tek bir kasa noktası bile yok.

Üç ardışık PIE turunda sistemin tamamı sınandı ve üçünde de tam geçti: kırk dört anahtarın
kırk dördü taşındı, kırk dört ayrı işaretçi tüketildi, yirmi kasa anahtarının yirmisi kendi
oda bölgesinde ve erişilebilir alanda doğdu, yirmi iki kapı anahtarının yirmi ikisi dört
turluk bir ilerlemeyle toplanabilir çıktı ve kırk birimden yakın tek bir anahtar çifti
olmadı. Küçük bir not: birinci kat Merdiven odasının navmesh'i rampayla birleşik olduğu için
oranın kasa anahtarı merdivenin üzerinde, dört yüz otuz beş civarında bir yükseklikte
doğuyor; erişim doğru ama görsel olarak basamakta duruyor.

Geriye iki açık konu kaldı ve ikisi de benim değişikliklerimden bağımsız. Birincisi envanter:
toplanan anahtar çantada bir öğe olarak okunuyor ama saniyeler içinde kayboluyor ve
`ToplananMuhurSayisi` hiç artmıyor; kapılar kilitliyken oyunu bitirmeyi engelleyen asıl
blokaj bu, kız yapay zekâsı değil. İkincisi dayanıklılık: oyuncu pawn'ı yok olursa hem
`bm_key` hem `kızyurume` `GetPlayerCharacter` için null kontrolü yapmadığından saniyede yüz
civarı "Accessed None" hatası üretiliyor ve PIE kendini kapatıyor; bir koşuda bu yüz otuz
dört bin hata demekti. Ayrıca kazanma koşulu yirmi mühürde tanımlı ama dalın çıkışı bağlı
değil, yani şu an bir zafer ekranı yok. Mühür isimlerinin her oyunda karışması ise hata
değil, `BP_MuhurKaristirici`'nin tasarım gereği yaptığı şey.

Şu anki ayar durumu şöyle: kapılar kilitli, ölüm mesafesi yüz birim ve oyuncunun yetmiş beş
derecelik görüş konisine bağlı, duraklama süresi iki saniye, devriye hızı yüz kırk, takip
hızı iki yüz, oyuncunun kendi ayak sesi kapalı, varsayılan zorluk Zor ve mod süresi her
seviyede sabit yirmi saniye. Elle ayarlanabilecek sayılar da belli: uğultunun yakın seviyesi
ve menzili, iki attenuation varlığının yarıçap ile sönüm değerleri, ayak sesi aralığı, köşe
tahmin mesafesi, ve anahtar dağıtımında nokta yoğunluğunu belirleyen minimum aralık ile oda
başına hedef nokta sayısı. Dağıtımı yeniden üretmek gerekirse sıra bölge haritası, kilit
grafiği, aday seçimi, kaydırma, en-uzak-nokta seçimi ve işaretçi basımı biçiminde ilerliyor;
kasa anahtarları için de aynı zincirin kendi üç adımı var. Hepsinin betikleri bu oturumun
çalışma klasöründe duruyor.
