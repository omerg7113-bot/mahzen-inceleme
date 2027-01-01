# anaoyun

Unreal Engine 5.6 ile yapılan, birinci şahıs, iki katlı bir evde geçen **korku oyunu** (çalışma adı: Mahzen).
Ev kilitli: her odanın kapısı kilitli, anahtarlar eve rastgele dağılmış. Amaç evi susturmak: **22 odanın hepsini lanetlemek**. Her odanın lanet eşyasını (buhurdan) bul, kapının dışındaki askılığa as, çakmakla yak; oda lanetlenir, yeşil sis dolar ve kapı kilitlenir. Evde seni avlayan bir **kız** ve fener çalmaya çalışan yaramaz bir **bebek** dolaşır.

> Önce PROJE_OZETI.md dosyasını oku. Geçici inceleme kopyası: oyunun kodu, ayarları, dökümü ve tasarım belgeleri burada. Ham oyun varlıkları (model, doku, ses) buraya **konmadı**: boyutları ve lisansları yüzünden.

## Oyun

- İki kat, her katta 11 oda (Depo, Kütüphane, Lavabo, Merdiven, Mutfak, Ofis, Salon, Tapınak, Yatak Odası, Çocuk Odası, Güvenlik Odası); toplam 22 oda, 22 lanet. Oda anahtarı sayısı 20.
- Anahtarlar her oyunda yeniden ve rastgele dağılır. Bir anahtar kendi kapısının arkasına konmaz; çözülebilirlik denetimi vardır.
- Kız üç modda dolaşır: **Hayalet**, **Takipçi**, **Agresif**. Sesleri duyar, görüş konisiyle seni görür; yakaladığında jumpscare oynar.
- Pilli el feneri, çakmak ve çakmak gazı, can ve panzehir, sayfalı envanter (Eşyalar / Anahtarlar / Lanetler), kat haritası ekranı, ayarlardan değiştirilebilir tuşlar.
- Steam üzerinden Listen Server ile co-op.
- Görev sistemi yoktur; amaç lanetlemektir. Tuşlar için `Source/MyProject2/MahzenAyar.cpp` fabrika ayarlarına bak.

Ayrıntılar:
- [docs/HIKAYE.md](docs/HIKAYE.md): **oyunun hikâyesi**, baştan sona (sürpriz bozar)
- [docs/KARAKOL_TASARIM.md](docs/KARAKOL_TASARIM.md) ve [docs/YURT_TASARIM.md](docs/YURT_TASARIM.md): Karakol ve yurt bölümlerinin tasarımı
- [docs/OYUN_KURALLARI.md](docs/OYUN_KURALLARI.md): oyuncuya dönük kurallar ve kilit düzeni (**eski: "20 mühür" döneminden; güncel kurallar için yukarıdaki özet ve `site/kurallar.html`**)
- [docs/SISTEM_ANLATIMI.md](docs/SISTEM_ANLATIMI.md): sistemin baştan sona teknik anlatımı

## Depo yapısı

| Klasör | İçerik |
|---|---|
| `Source/MyProject2/` | Oyunun C++ modülü: karakter, bebek hedef seçici, anahtar dağıtıcı, mühür panosu, fener pili, CCTV, envanter, menüler, oyun sonu, Steam oturumu |
| `Config/` | `Default*.ini` (motor, giriş, oyun ayarları). Otomatik üretilen `SecurityToken` satırı çıkarıldı. |
| `MyProject2.uproject` | Proje tanımı (UE 5.6) |
| `kod_dokumu/` | Haritanın ve Blueprint/widget'ların JSON/Python dökümü |
| `docs/` | Oyun kuralları ve sistem anlatımı |

### `kod_dokumu/`

Salt okunur bir döküm; oyunu yeniden kurmaya yetmez, yalnızca inceleme ve belgeleme içindir.

- `harita_aktorleri.json`, `harita.py`: haritadaki her aktör (sınıf, konum, dönüş, ölçek, kutu boyutu, mesh, materyal)
- `mesh_boyutlari.json`: haritada kullanılan her StaticMesh'in boyutu (cm), üçgen sayısı, materyal slotları
- `blueprintler/`, `blueprint_dizini.json`: oyuna ait Blueprint ve widget'lar (bileşenler, değişkenler, EventGraph düğümleri, widget ağacı)
- `dokum_al.py`, `blueprint_widget_dokumu.py`: dökümü üreten betikler. Unreal editöründe çalışır, projede hiçbir şeyi değiştirmez.

Bilinen eksikler: fonksiyon grafikleri ve Anim Blueprint'ler dökümde yok. Üçüncü taraf paketlerin içerikleri kapsam dışı.

## Derleme

Gereksinimler: Unreal Engine 5.6, Visual Studio 2022 (C++ oyun geliştirme iş yükü).

1. Bu depoyu, `Content/` klasörünü barındıran tam proje klasörünün üstüne yerleştir. Varlıklar bu depoda yok.
2. `MyProject2.uproject` dosyasına sağ tık, *Generate Visual Studio project files*.
3. `MyProject2Editor` hedefini `Win64 Development` olarak derle.

```
Build.bat MyProject2Editor Win64 Development -Project="<yol>\MyProject2.uproject" -WaitMutex
```

Yeni `UFUNCTION`/`UPROPERTY` eklendiğinde Live Coding yetmez, editör kapalıyken tam derleme gerekir.

## Notlar

- Yerel çok oyunculu test `steam_appid.txt` ile (Spacewar) yapılır; bu dosya depoda yok.
- Oyunda geçen yapay zekâ ve sistem kararlarının gerekçeleri `docs/SISTEM_ANLATIMI.md` içinde.

- Web sitesi: site/ klasörü
