# AA cila paketi, Aşama 5 (arayüz ve yerelleştirme)

**Uygulama yok, plan ve editör talimatı.** Arayüz widget'ları binary (`.uasset`), bu yüzden değişiklikleri editörde yaparsınız.
Kaynaklar: `kod_dokumu/blueprintler/*.json` (widget ağaçları), `FenerPiliWidget.*`, `test kaydı` (08.11) ve kod taraması. "Doğrulanmalı" = editörde/oyunda bakılmalı.

## 1. HUD incelemesi

### 1a. Pil göstergesi (`WBP_FenerPili`, C++: `UFenerPiliWidget`)
Ağaç: `Kok (CanvasPanel) → PilKok (HBox) → PilKutu (SizeBox) → PilGovde (Border) → PilKatman (Overlay) → [PilCubugu (ProgressBar), PilIzgara (Bolme1..N)]`,
sağda `PilBasi` (uç), `PilYazisi` ("%03d%%"). Renk yeşil/turuncu/kırmızı (`TuruncuEsik 0.30`, `KirmiziEsik 0.15`).

| Bulgu | Öneri | Nerede |
|---|---|---|
| Renk tek ipucu (yeşil→turuncu→kırmızı) | **Renk körlüğü**: renge ek olarak biçim ipucu (düşük pilde çubuk **yanıp sönsün** ve yazının yanında `!`), `%` yazısı zaten var, iyi | `WBP_FenerPili` animasyon + `Guncelle` çağrısı (BP) |
| Ekran kenarına yakın (video: sol alt) | **Güvenli alan**: 1080p'de kenardan ≥ 48 px (%2.5), çok büyük ekranlarda DPI'ye göre ölçeklenir | `Kok` içinde `PilKok` Anchors = sol-alt, Offset ≈ (48, −48) |
| Yazı boyutu bilinmiyor | **En az 18–20 px (1080p)**, kontrast (koyu zemin + açık yazı) ≥ 4,5:1 | `PilYazisi` Font Size, `PilGovde` Brush (opaklık 0,5–0,7) |
| Retro sayaç `%003` biçimi ("%03d%%") | Sıfır dolgu iyi (genişlik oynamıyor); 100'de "%100", 5'te "%005" okunabilir mi **doğrulanmalı** | `UFenerPiliWidget::Guncelle` |
| Pil bitince | Gösterge ekranda kalıyor; `Bitti()` true iken yanıp sönen "BOŞ" ve fener ikonu üstü çizili olabilir | BP animasyonu |

### 1b. Etkileşim ipucu (`WBP_EtkilesimIpucu`, mantık: `BPC_EtkilesimVurgu`)
Ağaç: `Kok → Arkaplan (Border) → Satir (HBox) → [TusKutusu (Border) → TusYazisi, EylemYazisi]` ("Q" kutusu + "Aç: Koridor").

Test kaydında gözlenenler (08.11, 61 sn): ipucu **bakılan şey kapı değilken de görünüyordu** (tavana/zemine bakarken, jumpscare sırasında ve ana menüde).
Proje notlarına göre kapılar `BPC_EtkilesimVurgu`'da **overlap tabanlı yolu** kullanıyor (görüş konisi kontrolü yok), diğer nesneler koni kontrollü.
**Bu bir hata adayıdır, doğrulanmalı.**

| Sorun | Çözüm (editörde, `BPC_EtkilesimVurgu` Tick) |
|---|---|
| Kapı ipucu bakış yönünden bağımsız | Kapı dalına koni koşulu: `Dot(KameraÖnü, Normalize(KapıKonumu − KameraKonumu)) > 0.8` ve kameradan kapıya `LineTraceByChannel` (çarpan aktör kapının kendisi) |
| İpucu ana menüde/jumpscare'de kalıyor | Menüye dönerken `HudGizle` benzeri çağrı (jumpscare'de zaten `EtkilesimBilesenleriniDurdur` var), menü açılışında widget `RemoveFromParent` |
| Kapı adı değişince metin ("Aç: Koridor") sürekli aynı | Menzil dışına çıkınca widget `Collapsed` |
| Konum | Ekranın ortasında değil, **alt-orta üçte birlik bölge**; ortada sahneyi bozar |
| Okunabilirlik | Metne gölge/anahat (Shadow Offset 1–2 px) + `Arkaplan` opaklığı 0,55–0,7; tuş kutusu belirgin kenarlık |
| Yerelleştirme | `EylemYazisi` metni `FText` (aşağıda §2) |

### 1c. Genel menü ve yazı tipi tutarlılığı
- Video: ana menü el yazısı benzeri (başlık), zorluk ekranı piksel yazı. **Tek bir yazı tipi ailesi** kullanın: başlık (display) + gövde (okunaklı sans). Font Asset'leri ve bir `Text Style` (Data Table) ile merkezileştirin.
- **DPI ölçeği**: Proje Ayarları → Engine → User Interface → **DPI Curve**: 1080p'de 1,0 olmalı. Şu anki eğri **doğrulanmalı**.
- **Zorluk ekranı**: düğmeler sola yığılmış, "Uzman" ekran altından taşıyor (video): `Canvas` yerine `VerticalBox` + merkez hizası, `Safe Zone`/padding.
- **Bu ayarlar ekranına eklenenler** (Aşama 1–2): `Txt_IsikKalitesi` (+ düğmeler), `Sld_JumpscareSes`, `Sld_Sarsinti`, `Chk_Fotosensitivite`; hepsi aynı satır stiliyle.
- **Fare/klavye ve gamepad**: odak halkası (focus) görünürlüğü **doğrulanmalı**.

### 1d. Kodla yapılabilen (isteğe bağlı, küçük)
Pil göstergesinin düşük pil animasyonu için `UFenerPiliWidget`'a `BlueprintImplementableEvent` (örn. `DusukPil(bool)`) eklenip `Guncelle` içinden çağrılabilir; animasyon Blueprint'te kalır. **Şimdilik eklenmedi** (UMG animasyonunu zaten editörde yapacaksınız; çift iş olmasın).

## 2. Yerelleştirme planı (uygulama yok)

### 2a. Durum
Kaynak taraması (`TEXT("...")`, log/test/teknik hariç): **178 aday, 167 benzersiz, 25 `.cpp` dosyası** (`docs/yerel_metinler_aday.csv`).
Bu liste **gürültülüdür**: CVar yardım metinleri, log nedenleri ve oda adı anahtarları da içeriyor. Gerçek oyuncuya görünür metin **tahminen 60–90**, ek olarak **UMG/Blueprint metinleri** (örn. "KOLAY/NORMAL/ZOR/UZMAN", "Aç: Koridor") `.uasset` içinde olduğu için bu tarama onları **saymıyor**.
Dağılım (aday): `MahzenHarita` 28, `MahzenAyar` 21, `MahzenOturum` 18, `EnvanterEkrani` 11, `MyCharacter` 11, `LobiDurumu` 10, `OyunSonu` 7, `HaritaEkrani` 4, `MuhurPanosu` 4, `EtkilesimSunucu` 4, `KodGiris` 6, diğerleri çoğunlukla teknik.
Oyuncuya görünür örnekler: `Mühürlenen Odalar`, `ODA KODUN`, `HOST MODU SEÇİYOR`, `ODAYA KATILDIN`, `Odada %d kişi var`, `GAME OVER`, `SON CANIN KALDI`, `İZLEYİCİ — ...`, `DEVAM ET`, `Kat planı bulunamadı`, `Oyun artık bitirilemez:`.

### 2b. ÇEVİRİLMEMESİ gereken metinler (mantık anahtarları)
**Bunları yerelleştirmeyin, yoksa oyun mantığı bozulur:**
- Oda adı anahtarları (`AnahtarDagitici.cpp`: `çocuk odası`, `yatak odası`, `kütüphane`, `mutfak`, `ofis`, `salon`, `tapınak`, `lavabo`, `depo`, `merdiven`, `Giriş/Koridor`) ve `N. Kat ...` önekleri.
- Anahtar/mühür adları (`bm_key.anahtarısmı`, `neckale.anahtarısmı`, `bp_kapı.GerekliMuhurAdi`): **alt-dize eşleşmesi** (`Contains`) kullanıyor (notlarda).
- Sınıf/aktör adı ayrıştırmaları (`bp_kap...`), asset yolları, CVar adları.
**Çözüm: ayrı bir "gösterim adı" katmanı** (ör. `AdiGoster(Anahtar) → FText`), eşleşme anahtarları değişmez, ekrana basılan metin çevrilir.

### 2c. Yöntem
1. **C++ metinleri:** `#define LOCTEXT_NAMESPACE "Mahzen"` ve `LOCTEXT("Anahtar", "Türkçe metin")`. `FString::Printf("%d")` yerine `FText::Format(LOCTEXT("OdadaKisi", "Odada {0} kişi var"), Sayi)`. Çoğul/ek farkı için `{0}|plural(one=..., other=...)` (İngilizce için gerekli, Türkçede tek biçim).
2. **Blueprint/UMG metinleri:** `String Table` (`/Game/Yerel/ST_Mahzen`) + metin düğmesinde "Make Text from String Table"; ya da UMG TextBlock'ta yerelleştirme anahtarı.
3. **Toplama:** Proje Ayarları'nda değil, **Window → Localization Dashboard**: Target `Mahzen` oluştur → Gather from Text Files / **Source Code** (`Source/MyProject2`) / **Packages** (`Content`) → Native culture **tr**, destek: **en** → *Gather Text* → `.po` dışa aktar → çeviri → *Compile*.
4. **Dil seçimi:** `UMahzenKayit`'a `Dil` alanı (0 tr, 1 en), `UMahzenAyar::DilAyarla` → `FInternationalization::Get().SetCurrentCulture(...)`, açılışta `TumAyarlariUygula`'da geri yükle. Ayarlar ekranına "Dil" satırı (ışık kalitesi kalıbıyla).
5. **Yazı tipi:** seçilen fontun `ğ ü ş ı İ ö ç` ve İngilizce karakterleri kapsadığını doğrula (retro/piksel fontlarda eksik olabilir). **Doğrulanmalı.**
6. **Paketleme:** Project Settings → Packaging → **Localizations to Package**: `tr`, `en`.

### 2d. Fazlar
| Faz | İş | Risk |
|---|---|---|
| P0 | Aday listesi (`docs/yerel_metinler_aday.csv`), mantık anahtarlarını işaretle (bu belge §2b) | Yok |
| P1 | En görünür dosyalar: `LobiDurumu`, `MahzenOturum`, `OyunSonu`, `EnvanterEkrani`, `HaritaEkrani`, `EtkilesimSunucu`, `MuhurPanosu`, `MahzenAyar`, `KodGiris` → `LOCTEXT` | Orta (biçim dizeleri, hizalama uzunluk değişimi) |
| P2 | Localization Dashboard, İngilizce çeviri, derleme | Düşük |
| P3 | Dil ayarı + kayıt + menü satırı | Düşük-orta |
| P4 | Test: İngilizce uzun metinler taşma, tüm menüler, lobi ekranı | Orta (taşma) |

**Neden şimdi yapılmadı:** Mantık anahtarlarıyla görünür metinler aynı dosyalarda (ör. `MahzenHarita`, `MahzenAyar`) iç içe; doğrulanmadan toplu değişim oyunu bozabilir. Önce sende test, sonra P1.
