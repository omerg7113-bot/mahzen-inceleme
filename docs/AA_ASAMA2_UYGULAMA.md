# Aşama 2 uygulama notu (scare yönetimi)

Plan: `AA_ASAMA2_PLANI.md`. **Derlendi** (`Result: Succeeded`, DLL'de semboller doğrulandı). **Oyunda/PIE'de test edilmedi**,
kullanıcı en sonda test edecek. `mahzen.JumpscareDongu` testler için elle `1` yazılmalı (varsayılan 0).

Zincir (`JumpscareBaslat → … → JumpscareBitir`) imzaları, çağrı sırası ve `MulticastJumpscare` (NetMulticast Reliable) **değişmedi**.
Hiçbir `Server/Client/NetMulticast` fonksiyonu veya `Replicated` değişken eklenmedi/değişmedi.

## Ne yapıldı

| Plan | Yapılan | Varsayılan davranış |
|---|---|---|
| **D** süre ölçümü | `mahzen.JsSureRapor` (non-shipping, PIE'de): her ses için süre (sn), zamanlama özeti, "sesler bundan uzunsa fade ile soner" notu | Yalnız komutla |
| **G** erişilebilirlik | `UMahzenKayit`: `JumpscareSes`, `EkranSarsintisi` (=1). `UMahzenAyar`: `JumpscareSesAyarla`, `EkranSarsintisiAyarla`, `FotosensitiviteAyarla/Mi`. CVar `mahzen.JsSesSeviyesi` (yeni), `mahzen.JsSarsintiCarpani` (var). Açılışta kayıttan geri yüklenir. Sarsıntı çarpanı artık **flaş yolunun kamera sarsıntısına** da uygulanıyor (önce yalnız eski yolda vardı) | 1 = değişmez |
| **B** rastgele gecikme | `JumpscareGecikmeSapma` (± sn) `JumpscareBaslat` zamanlayıcısına eklendi (en az 0.05 sn) | 0 = sapma yok; `JumpscareGecikmeSn` 0 ise hiç etkisiz |
| **B** tekrarsız seçim | Çığlıkta zaten vardı. Gök gürültüsü ve vuruş **sabit indeks/tek ses** olduğu için tekrar sorunu yok; çeşitlilik A ile gelir | |
| **A** scare tipleri | `FJsVaryantAyari` (`OnSureCarpani`, `EfSureCarpani`, `BeklentiSesi`, `VurusSesi`), `JsVaryantlar` dizisi. `VaryantSec` mevcut A/B mantığına **dokunmadan** üstüne art arda aynı olmayan bir tip seçer | Dizi boş = bugünkü davranış |
| **E** flaş darbesi | Kromatik sapma patlaması zaten vardı (`FlasFringeVurus`). Eklenen: ilk flaş ve son flaşın vuruş penceresinde kısa renk **kontrast** darbesi (`FlasKontrastVurus`) | 1.25; fotosensitivite açıkken veya `mahzen.JsGorunum 0` iken uygulanmaz; 1.0 = kapalı |
| **C** ses sönümü | `SesiSondur()` yardımcısı: siyaha keserken `JsKesmeSonumSn`, temizlikte `JsTemizleSonumSn`, kulak çınlaması bitişinde de fade. Sesler `FlasSesCal` ile yaratıldığı için sönebiliyor; `JsSesCal` (PlaySound2D) ile çalanlar (ön uğultu, beklenti) kesilemediği için aynen kaldı | Kesme 0.2 sn, temizlik 0.6 sn; 0 = eski ani Stop |
| **F** kontrol kilidi | **Yapılmadı** (risk yüksek, plan "isteğe bağlı" demişti) | |

Ses seviyesi çarpanı (`JsSesCarpani`) `JsSesCal`, `FlasSesCal` ve kulak çınlamasına girer. 0 yapılırsa jumpscare sessiz olur (bilerek serbest).

## Editörde yapılacaklar (senin işin)

1. **Ayarlar ekranı (`W_Ayarlar`)** – ışık kalitesindeki kalıpla, adlar **tam böyle** olmalı (ekran açılışta otomatik doldurulur):
   - `Slider` adı `Sld_JumpscareSes`, `OnValueChanged` → **Jumpscare Ses Ayarla** (Deger = slider değeri).
   - `Slider` adı `Sld_Sarsinti`, `OnValueChanged` → **Ekran Sarsintisi Ayarla**.
   - `CheckBox` adı `Chk_Fotosensitivite`, `OnCheckStateChanged` → **Fotosensitivite Ayarla** (bAcik = IsChecked).
   - Slider aralığı 0–1.
   - Önceki turdaki `Txt_IsikKalitesi` + iki düğme de hâlâ yapılacak (bkz. Aşama 1 notu).
2. **Scare tipleri (isteğe bağlı):** kızın Blueprint'i (`kizyurume`) → Class Defaults → `Jumpscare|Varyant` → **Js Varyantlar** dizisine
   2–3 eleman ekle. Her elemanda `On Sure Carpani` (örn. 0.7 / 1.0 / 1.4), isterse farklı `Beklenti Sesi` / `Vurus Sesi`. Boş bırakırsan hiçbir şey değişmez.
3. **Ses süreleri:** PIE'de `mahzen.JsSureRapor`, çıktı Output Log'da. Ses, görüntüden uzunsa ya sesi editörde kısalt ya `JsTemizleSonumSn` artır.

## Test planı (oyunda, sen)

Önce `mahzen.TestDurumu` ile ayarları not et. Jumpscare'i tetiklemek için `mahzen.JumpscareDongu 1` (ve istersen `mahzen.JumpscareDonguAra 5`).

| # | Ne | Beklenen |
|---|---|---|
| 1 | `mahzen.JsSureRapor` | Her ses için süre yazılır; "bos" yazanlar eksik ses demektir |
| 2 | 10 jumpscare (döngü) | Log'da `varyant=… tip=…`: `JsVaryantlar` doluysa art arda aynı `tip` yok |
| 3 | `mahzen.JsSesSeviyesi 0.3` | Tüm jumpscare sesleri belirgin kısılır; 1'de eskisi gibi |
| 4 | `mahzen.JsSarsintiCarpani 0` | Yüz sarsıntısı/boğma sarsıntısı kalkar (flaş yolunda da) |
| 5 | `mahzen.FlasAzalt 1` | Kontrast darbesi ve titreme azalır/gelmez |
| 6 | Siyaha kesilme anı | Ses ani kesilmez, ~0.2 sn'de söner; kulak çınlaması aynen gelir |
| 7 | Ölüm ekranı / yeniden doğuş | Ses ~0.6 sn'de söner, yeni jumpscare'e karışmaz |
| 8 | Co-op | Yakalanan oyuncuda efektler, diğerinde artık yok (`JumpscareYerelTemizle`) |
| 9 | `JumpscareGecikmeSapma 1` (+ `JumpscareGecikmeSn 2`) | Yakalanma ile patlama arası her seferinde farklı |

## Riskler / doğrulanmalı
- **Ses fade'i** (en riskli): `FadeOut` sonrası bileşenin yok olması (auto-destroy) **doğrulanmalı**. Ardışık jumpscare'te (test döngüsü, 5 sn) eski fade'li ses yeni sunuma karışmamalı.
- **Kontrast darbesi** `ColorContrast`'ı her karede yazıyor (1.0'a döner). Başka bir sistem aynı alanı yazarsa çakışır; şu an yalnız eski yol (`JumpscareYerel`) yazıyor ve onun yolu flaş yolundan ayrı.
- **`JsVaryantlar` CDO'da boş** gelir (yeni alan). Blueprint'te doldurana kadar etkisizdir.
- Bu turda çalıştırılan hiçbir şey oyunda görülmedi.
