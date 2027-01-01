# Mahzen

**Unreal Engine 5.6 ve C++ ile yapılan, birinci şahıs, 1-4 kişilik co-op korku oyunu.** Beş harita, tek hikâye. Öğrenci projesi, geliştirme sürüyor (Ocak 2027).

![Karakol, mezbaha, yurt ve otelden odalar](gorseller/dort-harita-odalar.jpg)

## Hikâye, kısaca
Terk edilmiş iki kız kardeş, biri bebek, üzerlerindeki lanet yüzünden herkesten kaçıyor. Oyuncular onları arayan özel polis ekibi. Mahzen'den Karakol'a, oradan yurda ve sonunda bir otele kadar izlerini sürüyorlar. Tamamı: [docs/HIKAYE.md](docs/HIKAYE.md) (**sürpriz bozar**).

## Her şey tek sayfada
**Web sayfası:** https://omerg7113-bot.github.io/mahzen-inceleme/ · **PDF:** [MAHZEN_HER_SEY.pdf](MAHZEN_HER_SEY.pdf)

## Ayrıntılı belgeler
**Yapay zekâ için tek dosya:** [https://raw.githubusercontent.com/omerg7113-bot/mahzen-inceleme/main/MAHZEN_HEPSI.txt](https://raw.githubusercontent.com/omerg7113-bot/mahzen-inceleme/main/MAHZEN_HEPSI.txt) (teknik ek: [MAHZEN_TEKNIK.txt](https://raw.githubusercontent.com/omerg7113-bot/mahzen-inceleme/main/MAHZEN_TEKNIK.txt))

| Belge | İçinde ne var? |
|---|---|
| **[Karakol](docs/AYRINTI/KARAKOL.md)** | Baştan sona bir oyun, 21 kaset kaydının her biri, notlar, şifreli dolap, dağıtım kuralları, Memur Selim |
| **[Mahzen](docs/AYRINTI/MAHZEN.md)** | Lanetleme, sis ve can, kızın üç hali ve karar verişi, bebek, fener, saklanma |
| **[Yurt, mezbaha ve otel](docs/AYRINTI/DIGER_HARITALAR.md)** | Kat kat bütün mekânlar, fikirler ve durumları |
| **[Bütün sistemler, kolay anlatım](docs/SISTEMLER.md)** | 14 başlıkta her sistem |
| **[Tam başvuru](docs/AYRINTI/TAM_BASVURU.md)** | 99 sistemin teknik açıklaması, 251 ayar, 105 komut |
| **[Hikâye](docs/HIKAYE.md)** | Mahzen'den otele kadar (sürpriz bozar) |

## Beş harita
| Harita | Oynanışın özü | Durum |
|---|---|---|
| **1. Mahzen** (ev) | Lanet eşyasını bul, kapıya as, yak, kızdan kaç | Oynanıyor |
| **2. Karakol** | Kayıtları izle; kayıttaki saat, anahtar dolabının şifresi | Baştan sona oynanıyor, co-op denenmedi |
| **3. Kimsesizler Yurdu / okul** | Zil çalınca odaya gir, kapıyı kapat | Bina gezilebiliyor, kural tasarım aşamasında |
| **4. Mezbaha** | Çalışan makineleri tek tek durdur (plan) | Bina gezilebiliyor, hikâyedeki yeri belli değil |
| **5. Otel** | Hikâyenin finali | Bina gezilebiliyor, kuralı henüz yok |

### 1. Mahzen
İki katlı, 22 odalı kilitli bir ev. Anahtarlar her oyunda yeniden dağılır. Her odanın lanet eşyası bulunur, kapının dışına asılır ve çakmakla yakılır; oda yeşil sisle dolar, kilitlenir. Evde bir **kız** seni avlar, yaramaz bir **bebek** fenerini çalmaya çalışır.

| | | |
|---|---|---|
| ![Kütüphane](gorseller/oda-kutuphane.jpg) | ![Salon](gorseller/oda-salon.jpg) | ![Tapınak](gorseller/oda-tapinak.jpg) |
| ![Çocuk odası](gorseller/oda-cocuk.jpg) | ![Yatak odası](gorseller/oda-yatak.jpg) | ![Ofis](gorseller/oda-ofis.jpg) |

### 2. Karakol
21 mekân. Oyun, masasında sigara içen **Memur Selim** ile konuşarak başlar. Ekip kasetleri bulup televizyonda izler. Kayıttaki saat, o odanın anahtar gözünün şifresidir. Açılan odalardan kızların dört eşyası, sakladıkları beş not ve yırtık bir kâğıdın dört parçası toplanır. Eşyalar bavula konur, garaj açılır, herkes arabaya binince bölüm biter. Eşya yerleri ve şifreler her oyunda değişir.

![Karakol](gorseller/harita-karakol.jpg)
![Selim ile konuşma](gorseller/selim-konusma.jpg)
![Selim sigara içerken](gorseller/selim-sigara.jpg)

### 3. Kimsesizler Yurdu / okul
İki katlı tuğla bina: sınıflar, yatakhaneler, yemekhane, laboratuvar, spor salonu, bavul odası. **Ana kural:** zil çalınca herkes en hızlı şekilde bir odaya girip kapıyı kapatmalı. Tasarım: [docs/YURT_TASARIM.md](docs/YURT_TASARIM.md)

![Yurt dışı](gorseller/harita-okul.jpg)
![Yurt içi](gorseller/harita-okul-ic.jpg)

### 4. Mezbaha
Kesim salonu, soğuk depo, dondurucu ve ağıl. Plan: kız yerine kanlı bir domuz; makineler durmadıkça o da durmaz.

![Mezbaha dışı](gorseller/harita-mezbaha.jpg)
![Mezbaha içi](gorseller/harita-mezbaha-ic.jpg)

### 5. Otel
Karlı bir dağ oteli: lobi, restoran, balo salonu, odalar ve şarap mahzeni. Hikâye burada biter.

![Otel dışı](gorseller/harita-otel.jpg)
![Otel içi](gorseller/harita-otel-ic.jpg)

[Mezbaha, yurt ve otelden daha fazla görüntü](gorseller/mezbaha-okul-otel.jpg)

## Kurulan sistemler
Başlıcaları (tamamı yukarıdaki belgelerde):

| Sistem | Kod (`Source/MyProject2/`) |
|---|---|
| Co-op: etkileşim kararları sunucuda, Steam oturumu, lobi | `EtkilesimSunucu`, `MahzenOturum`, `LobiDurumu` |
| Düşman: hedef seçimi, ses, anahtar fırlatma | `KizHedefSecici`, `KizSesSistemi`, `KizAnahtarFirlatma` |
| Yaramaz bebek | `RahatsizBebek` |
| Lanet, buhurdan ve yeşil sis | `LanetSistemi`, `LanetBuhurdan`, `YesilSis` |
| Her oyunda değişen, hep çözülebilen eşya dağıtımı | `AnahtarDagitici`, `KarakolDagitim` |
| Karakol görevi, kaset oynatıcı, anahtar dolabı | `KarakolDava`, `KasetIzleyici` |
| Memur Selim: konuşma, mimik, sigara | `SelimGiris` |
| Fener ve pil, can ve panzehir, envanter, kat haritası | `FenerPili`, `CanSistemi`, `EnvanterEkrani`, `HaritaEkrani` |
| Güvenlik kameraları | `CctvSistemi`, `GuvenlikKameraAgi` |
| Açılan çekmece ve dolaplar, asansör | `MobilyaYoneticisi`, `Asansor` |
| Işık bütçesi, korku ışıkları, halüsinasyon, ortam sesi | `IsikButcesi`, `KorkuIsikSistemi`, `HalusinasyonYonetici`, `AmbiyansTesadufi` |
| Menü, ayarlar, tuş atama, oyun sonu | `MahzenArayuz`, `MahzenAyar`, `TusYonlendirici`, `OyunSonu` |

Haritaları ve modelleri üreten Python betikleri `Tools/`, tasarım ve test raporları `docs/` klasöründe.

## Bu kopyada olmayanlar
Modeller, dokular, sesler ve harita dosyaları lisansları ve boyutları yüzünden yok, bu yüzden oyun yalnız buradan derlenip açılmaz. Açılış sahnesinin kodu ve bazı belgeler hikâyenin eski sürümünü (Elif, 1974) anlatır; geçerli olan `docs/HIKAYE.md`.

## Yorum istenen konular
1. Kodun düzeni ve okunabilirliği
2. Beş haritanın fikirleri özgün mü, birbirini tamamlıyor mu?
3. Bir öğrenci projesi için kapsam: önce ne bitirilmeli, ne kesilmeli?
4. Hikâyedeki boşluklar
