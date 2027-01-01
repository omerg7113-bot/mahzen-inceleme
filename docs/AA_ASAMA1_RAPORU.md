# AA cila paketi, Aşama 1 raporu (ışık ve render)

Bu belge **kod değil, editör talimatıdır**. Sayıların çoğu Ömer'in önceki oturum notlarından (29.10 ve 30.10) alınmıştır ve
şu an editörde doğrulanmamıştır. "Doğrulanmalı" yazan her yer ölçülmeden kesin kabul edilmemelidir. FPS/ms vaadi verilmemiştir:
bütçe `stat unit` ile ölçülür.

Haritada: `FirstPersonMap`. Fener: `BP_FirstPersonCharacter` → `FirstPersonCamera` → `FlashlightLag` → `QuantumFlashlight` → `QuantumSpotLight`.

---

## 1. El feneri SpotLight

Videodaki "sert kenarlı daire" için olası sebepler (hangisi olduğu **kanıtlanmadı**, sırayla dene):

1. IES profili keskin kesiyor olabilir (`Narrow1000_IES`).
2. Kaynak yarıçapı küçük olduğu için penumbra yok.
3. Dış koni açısı, ışığın bittiği yerde sert bir halka bırakıyor.
4. Sabit pozlama (min=max=0.5) parlak izi kırpıyor, kenar olduğundan sert görünüyor.

| Ayar (`QuantumSpotLight`) | Notlardaki değer | Dene | Ne değiştirir | Maliyet |
|---|---|---|---|---|
| Inner Cone Angle | 12 | 6–10 | İç çekirdek küçülür, geçiş uzar | Yok |
| Outer Cone Angle | 65 | 40–55 | Daha dar, odaklı koni (gölge hacmi de küçülür) | Azalır |
| Source Radius | 3 | 6–12 | Gölge kenarları yumuşar (penumbra) | Düşük |
| Soft Source Radius | (bilinmiyor) | 2–6 | Parlama yumuşar | Düşük |
| Source Length | 0 | 0 | Dokunma | |
| IES Texture | `Narrow1000_IES` | `NarrowComplex_IES` (önceki) veya özel | Kenarda doku/kırılma | Yok |
| Temperature | 5200 K | 5000–5600 | Sıcak ton (sepya algısını etkiler) | Yok |
| Attenuation Radius | 2600 | 2200–2600 | Gölge hacmi yarıçapın küpü ile büyür | Azaltmak ucuz |
| Volumetric Scattering Intensity | 0.8–1.5 | 1.0–2.0 | Fener ışını havada görünür (sis gerekir, bkz. 3) | Orta |
| Shadow Resolution Scale | 0.75 | 0.75 | Dokunma | |

**Işık fonksiyonu (cookie), editör işi (asset'i sen oluşturacaksın):**
1. İçerik Tarayıcı → sağ tık → Material → `M_FenerCookie` adıyla oluştur.
2. Material Details → **Material Domain = Light Function**.
3. Çıkışa merkezden kenara yumuşak düşen bir maske bağla: `RadialGradientExponential` (Radius ~0.5, Density ~2) × hafif `Noise` (çok düşük, 0.9–1.0 arası) ile çarp. Amaç el feneri camındaki hafif kirlilik.
4. `QuantumSpotLight` → **Light Function Material = M_FenerCookie**, Light Function Scale 1.
5. **Doğrulanmalı:** projede `r.LightFunctionAtlas.Size=8` var (çok küçük görünüyor). Işık fonksiyonu görünmüyorsa veya bozuksa bu ayarı artırmayı dene. Bu ayarın ne olduğunu doğrulamadım.

**IES profili:** özel IES dosyası (`.ies`) → İçerik Tarayıcı'ya sürükle → Texture Light Profile olarak içe aktarılır → `IES Texture` alanına ata. Hazır motor profilleri: `/Engine/EngineLightProfiles/`.

**Titreme:** C++ tarafında zaten var (kız yakınken ve pil azalınca). Editörden yapılacak bir şey yok. Parametreler `FenerPili` bileşeninde: `Pil Titreme` kategorisi.

---

## 2. Post Process Volume önerisi

Notlardaki değerler (29.10; 30.10'da pozlama/flare/bloom değişti) güncel olmayabilir. Önce mevcut volume'ü aç, **ilk iki sütunu karşılaştır**.

| Ayar | Notlardaki | Başlangıç önerisi | Gerekçe |
|---|---|---|---|
| Exposure Method / Min-Max | Histogram, min=max=0.5 | `mahzen.Pozlama` testi ile belirle | Karar sende, bkz. test planı |
| Bloom Intensity / Threshold | 0.25–0.5 / 1–2 | 0.3 / 1.0 | Fener halesi, aşırı değil |
| Lens Flare | 1.0 → 0 | 0 | Halka ve bulut yapıyordu |
| Vignette Intensity | 0.4 | 0.35–0.45 | Kenar daralması |
| Film Grain Intensity | 0.35 | 0.15–0.25 | Gürültü karanlığı kirletmesin |
| Scene Fringe (kromatik sapma) | 0.5 | 0.15–0.3 | 0.5 belirgin; "aşırı yapma" |
| Color Saturation | 0.42 | 0.55–0.7 | Sepya algısını azaltır |
| Color Gain (Shadows) | nötr | hafif soğuk (≈0.96, 1.0, 1.05) | Gölge/ışık renk ayrımı, "tek ton" kırılır |
| Color Gain (Highlights) | nötr | hafif sıcak (≈1.04, 1.0, 0.95) | Fener sıcak, karanlık soğuk |
| Ambient Occlusion Intensity / Radius | (bilinmiyor) | 0.6 / 60–100 | Köşelerde derinlik, GI yokken ucuz |
| Motion Blur | 0.1 | 0.1 | Dokunma |

**Doğrulanmalı:** Color Grading alt grupları (Shadows/Highlights Gain) sürüm 5.6'da aynı adla mı duruyor, Details panelinde bak.
Tek renk sorununun asıl çözümü ışık rengidir (bkz. 4): sahnede farklı sıcaklıkta ışıklar olmalı.

---

## 3. Volumetric Fog

Mevcut durum (notlardan): iki `ExponentialHeightFog` aktörü var. **#1 (z=-6850) etkisiz**, gerçek olan **#2**.
Projede `[SystemSettings]` altında `r.VolumetricFog.GridPixelSize=16` ve `r.VolumetricFog.GridSizeZ=32` var.

`ExponentialHeightFog2` Details:

| Ayar | Notlardaki | Başlangıç önerisi | Not |
|---|---|---|---|
| Volumetric Fog | Açık | Açık | Kapatmak ışın etkisini yok eder |
| Fog Density | 0.09 | 0.02–0.04 | 0.09 yoğun görünüyor; dene |
| Fog Height Falloff | 0.1 | 0.1–0.3 | |
| View Distance | (bilinmiyor) | 3000–4000 cm | Hol ~2010 birim; uzağı hesaplama |
| Scattering Distribution | (bilinmiyor) | 0.2–0.4 | İleri saçılma, fener ışını belirginleşir |
| Albedo | (bilinmiyor) | (0.6, 0.6, 0.65) | Hafif soğuk, sepyayı kırar |
| Extinction Scale | (bilinmiyor) | 1.0 | |

**Ölçeklenebilir yap (öneri):** `Config/DefaultScalability.ini` içinde `EffectsQuality` gruplarına yaz (şu an yok). Örnek:

```
[EffectsQuality@0]
r.VolumetricFog=0
[EffectsQuality@1]
r.VolumetricFog=1
r.VolumetricFog.GridPixelSize=16
r.VolumetricFog.GridSizeZ=32
[EffectsQuality@2]
r.VolumetricFog.GridPixelSize=12
r.VolumetricFog.GridSizeZ=64
[EffectsQuality@3]
r.VolumetricFog.GridPixelSize=8
r.VolumetricFog.GridSizeZ=128
```
**Doğrulanmalı:** `BaseScalability.ini` bu cvar'ları hangi grupta tutuyor, çakışma var mı. Ben bu dosyayı henüz yazmadım.

**Maliyet:** göreli sıralama, ölçüm değil. `GridPixelSize` küçüldükçe hücre sayısı kabaca ters karesiyle artar (16 → 8 yaklaşık 4 kat).
`GridSizeZ` doğrusal artar. Işık sayısı da maliyete girer; `IsikButcesi` oda elemesi bunu sınırlar. 4 oyunculu co-op'ta hedef donanımda `stat unit` / `stat gpu` ile ölç.

---

## 4. Karanlık köşeler (GI kapalıyken ucuz çözümler)

Neden siyaha gömülüyor: GI yok (`r.DynamicGlobalIlluminationMethod=0`), SkyLight 0.15, pozlama düşük/sabit. Işık sadece doğrudan.
Ucuzdan pahalıya:

1. **Ambient Occlusion (PP)**: köşelere derinlik verir, siyahı "boğmaz". Bkz. 2. Maliyet düşük.
2. **Gölgesiz dolgu ışıkları:** Point Light, **Cast Shadows = kapalı**, Intensity düşük (başla ~0.5–2, ölç), Attenuation 400–600, Source Radius 0, rengi hafif soğuk veya nötr.
   Koridor sonu ve oda köşelerine. Gölge yok → ucuz. `IsikButcesi` oda elemesi bunları da kapatır, sorun değil.
   **Dikkat:** çok fazla gölgesiz ışık da ekran alanı kadar maliyet getirir; oda başına 2–4 ile sınırla.
3. **SkyLight:** 0.15 → 0.2–0.3 dene (en hızlı genel ayar, notlarda da öyle). Gece görünümünü bozmadan alt sınırı yükseltir.
4. **Reflection Capture:** oda başına bir `SphereReflectionCapture`; yansımalı yüzeylerde ortam rengi gelir. Sonra `Build → Build Reflection Captures`. Maliyet düşük.
5. **Emissive vurgular:** zemin süpürgeliği, acil çıkış tabelası, lamba gövdesi için çok düşük emissive malzeme. Işık atmaz, ama "kaynak" hissi verir.
6. **PP Shadows ayarı:** `Color Grading → Shadows` Gain 1.1–1.2. Siyahı hafif kaldırır, gürültüyü artırabilir. **Doğrulanmalı.**
7. **(Pahalı, son çare) Lumen:** `mahzen.IsikKalitesi 1`. Ayarlarda "Yüksek (Lumen)" seçeneği zaten eklendi. Co-op'ta FPS ölçmeden varsayılan yapma.
8. **(Büyük emek) Lightmass / baked:** Işıkları Static/Stationary yapıp Build Lighting. Dinamik ışık sayısını azaltır, GI bedava verir, ama **lightmap UV** ister ve harita yapısını değiştirir. Şimdilik önerilmez; ayrı karar.

---

## 5. NAVMESH NEEDS TO BE REBUILT

Ayrı bölüm olarak sohbette yazıldı; özet: bu yazı navmesh **görselleştirmesinin** etiketidir (`NavMeshRenderingComponent`),
`mahzen.DebugMetin` ile gizlenmez. Editörde navigasyon gösterimi (Show → Navigation) kapatılır ve bir kez `Build → Build Paths` çalıştırılır.


---

## 6. "Doğrulanmalı" özeti (hepsi editörde/oyunda ölçülmeden kesin kabul edilmemeli)

| # | Konu | Nasıl doğrulanır |
|---|---|---|
| 1 | Sert daire hangi sebepten: IES / kaynak yarıçapı / dış koni / pozlama kırpması | Bölüm 1 sırasıyla tek tek değiştir, aynı noktadan kare al |
| 2 | `r.LightFunctionAtlas.Size=8` değeri ışık fonksiyonunu etkiliyor mu | Cookie ata, görünmüyorsa değeri artır |
| 3 | Notlardaki PP değerleri (29.10/30.10) güncel mi | Volume'ü aç, tabloyla karşılaştır |
| 4 | Color Grading Shadows/Highlights Gain adları 5.6'da aynı mı | Details panelinde ara |
| 5 | Volumetric fog yoğunluk/uzaklık/saçılma değerleri | `ExponentialHeightFog2`'de dene; hedef donanımda `stat unit` |
| 6 | `DefaultScalability.ini` önerisinin `BaseScalability` ile çakışması | `Engine/Config/BaseScalability.ini`'de cvar'ları ara |
| 7 | Gölgesiz dolgu ışığı şiddet aralığı (0.5–2) | Sahnede dene; birim/pozlama moduna bağlı |
| 8 | PP Shadows Gain 1.1–1.2'nin gürültü etkisi | Karanlık köşede karşılaştır |
| 9 | Lumen "Yüksek" modunun FPS maliyeti (özellikle 4 oyunculu) | `mahzen.IsikKalitesi 0/1` + `stat unit` |
| 10 | Pozlama modu varsayılan değerleri (`.Sabit/.Min/.Max/.Yukari/.Asagi`) ve birim | `mahzen.Pozlama 1/2` + `mahzen.TestDurumu` |

Test sırasında hangi ayarda olduğunu yazmak için `mahzen.TestDurumu` komutunu kullan (Output Log / konsol).
Karşılaştırma yaparken `mahzen.JumpscareDongu` **0** olmalı (varsayılan 0 yapıldı).
