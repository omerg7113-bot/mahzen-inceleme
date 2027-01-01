# Görsel teşhis: "kağıt baskı gibi, çok temiz" (14.11.2026)

**Kapsam:** Yalnızca teşhis. Kalıcı değişiklik yok; her deney geçiciydi ve geri alındı (bkz. §4). Veriler PIE'den (gerçek oyun, fener açık) ve editörden okundu. Ekran görüntüleri `HighResShot 1280x720` ile (arayüzsüz) alındı.
**Ölçüm sınırı:** Kabartı ölçüsü = görüntünün Laplacian varyansı ("lapvar", büyük = daha çok yüksek frekanslı detay) ve 8x8 blok ortalama luma std'si ("lstd"). Karelerin ortalama parlaklığı ~15/255 (çok karanlık); ölçüm gürültüsü ≈ ±8 % (aynı durumun tekrarlarında ve etkisiz deneylerde −7.5 % … +7.4 % sapma görüldü). ±8 % altındaki farklar **anlamsız** sayıldı.

## 1) "Kağıt baskı" hissini yaratan nedenler (en olasıdan en olasıya)

| # | Neden | Kanıt (değer / satır / ölçüm) | Etki | Önerilen düzeltme |
|---|---|---|---|---|
| 1 | **Fener ışığı kamerayla neredeyse aynı yönde ("alın lambası")** → yüzeyde kabartı gölgesi oluşmuyor | Ana spot `QuantumSpotLight` kamera-yerelinde (ileri 46.8, sağ 12.0, aşağı −14.0) cm; yanal sapma ≈ 18.4 cm; kamera eksenine açı 11.5° (bunun 12°'si kodun `AnaPitch=-12` eğimi). 150 cm'deki yüzeye bakış açısı farkı ≈ atan(18.4/150) ≈ 7°, 300 cm'de ≈ 3.5°. `FenerPili.cpp:736–777` ışığı her karede kameranın baktığı noktaya çeviriyor ("ışık diski ekran ortasından kaymasın"): yani yön, tasarım gereği bakış yönüne yakın. | Yüksek | Işığı kameradan ≥ 35–50 cm yana/yukarı ofsetle ve merkezleme yerine sabit küçük sapma kullan (veya merkezlemeyi yalnız yakın mesafede uygula). |
| 2 | **Fenerin ve dolgu ışıklarının speküler katkısı sıfır, ana fener dolaylı ışık vermiyor** | `YansimaOlcegi=0` → `F->SetSpecularScale(0)` (`FenerPili.cpp:156`); dolgu/alt dolgu/sekme `SetSpecularScale(0)` (satır 312, 346). Oyunda okunan: QuantumSpotLight `specular_scale=0.0`, `indirect_lighting_intensity=0.0`, `source_radius=0` (`soft_source_radius=6`). Tek parlaklık kaynağı aplik ışıkları (varsayılan speküler) ve Lumen yansıma (GI kapalıyken karanlık sahneyi yansıtıyor). | Yüksek | Ana fenere speküler 0.4–0.7, `KaynakYaricap` 2–4, `indirect_lighting_intensity` 0.5–1.0 ver (Lumen GI açıksa sıçrama da gelir). |
| 3 | **TSR + ekran yüzdesi 87 yüksek frekanslı detayı yarıya indiriyor** | D9 AA kapalı: lapvar **+104 %** (diğer iki seride +109 % / +133 %). `r.AntiAliasingMethod=4` (TSR), `r.ScreenPercentage=87`, `r.Tonemapper.Sharpen=-1` (keskinleştirme yok). Hareket bulanıklığı kapalıyken +15 % (kamera sabitken bile). | Yüksek | `sg.ResolutionQuality`/ekran yüzdesi 100, motion blur 0, `r.Tonemapper.Sharpen` 0.3–0.5; AA/TSR ayarını ayrıca değerlendir. |
| 4 | **Yüzeylerde kabartı/parlama çeşitliliği yok: kapı, kasa, merdiven düz** | `Door_Door_BaseColor_Mat` (41 kapı): NORMAL bağlı değil, yalnız BaseColor dokusu, roughness `lerp(0.5,0.8,n)`; `M_Ahsap_Merdiven` (78 slot): normal yok; `M_Frame` (41): normal var ama **Metallic parametresi varsayılan 1.0**. | Orta–yüksek | Kapı ve merdivene normal ekle (en azından türetilmiş), `M_Frame.Metallic` 0 yap (kontrol et: ana yüzeyde tam metal, GI kapalı sahnede siyah/düz çıkar). |
| 5 | **Sahne aşırı karanlık: ortalama parlaklık ~15/255** | Tüm D1…D9 karelerinde 13.4–16.6 arası. Kabartı bu aralıkta okunamıyor; karelerin büyük kısmı <20 luma. Pozlama `mahzen.Pozlama=0`; volume Min=Max=0.5 (sabit). | Orta | Pozlama bias/Min-Max'ı yükselt veya ışık havuzunu genişlet (kontrast eğrisi). |
| 6 | **Doku çözünürlüğü / texel yoğunluğu yakında yetersiz, uzakta mip kaybı** | Tuğla 10.2 texel/cm, taş 14.6, zemin 9.3, `HangarConcrete` zemin 5.1 (1K/200 cm). Ekran ~7.3 px/cm @100 cm → tuğla 1.4 texel/px, @200 cm 2.8 texel/px (mip 1–2); @50 cm 0.7 (büyütülmüş, bulanık). `r.MaxAnisotropy=4`. | Orta | Anisotropy 8–16; yakın çekim için detay normal haritası; zemin dokusunu 2K yap. |
| 7 | **GI kapalı + fener dolaylı ışıksız → gölge tarafı tamamen siyah** | `mahzen.IsikKalitesi=0` → GI yok (önceki raporda doğrulandı); D7 (Lumen GI) sonuçları tutarsız: +14.6 % (temiz seri), −4.1 % (dolgu=0 serisi), −17.8 % (fenersiz seri) → ölçüyle teyit edilemedi. | Orta (teyitsiz) | Gözle (PIE kareleri) karşılaştır; fener `indirect_lighting_intensity` önce düzeltilsin (madde 2). |

## 2) A/B deney tablosu (aynı nokta, fener açık, dolgu varsayılan 0.18 / 10 %)

> Not: Ekran görüntüsü için planlanan 3 nokta (duvar / zemin / oda) **ışınlama uygulanmadığı için aynı görüntüyü verdi** (oyuncu konumu/dönüşü değişmedi); 3 çekim aynı kadrajın tekrarı olarak ele alındı, ölçüler ortalamadır. Kadrajda sol-ortada tuğla duvar ("MAHZEN" yazısı), sağda karanlık koridor ve alt-sağda zemin var.

| Deney | Değişen | Parlaklık | Kabartı (lapvar, ort.) | D1'e göre | Gözle not |
|---|---|---|---|---|---|
| D1 | baz | 15.4 | 33.8 | – (tekrar sapması 33.4–34.4) | Tuğla yüzleri düz zeytin-kahve, parlaklık yok |
| D2 | fener ışığı +18 cm sağ, −15 cm aşağı (kamera-yerel (46.8, 30.0, −29.0); kod yönü yine hedefe çeviriyor) | 14.8 | 31.4 | −7 % (gürültü içinde) | Anlamlı fark yok |
| D3 | dolgu + alt dolgu = 0 | 15.4 | 35.3 | +4.6 % (gürültü içinde) | Anlamlı fark yok → dolgular sorun değil |
| D4 | D2 + D3 | 15.2 | 33.5 | −0.8 % | Taşların altında hafif daha belirgin gölge (D4 kırpıntısı), sayıya yansımıyor |
| D5 | normal ×1.5 (duvar HLSL çarpanı 2.0→3.0, zemin normal xy ×1.5; parametre yok, kod geçici) | 13.7 | 33.1 | −2 % | Ortalama parlaklık düştü (15.4 → 13.7) |
| D6 | roughness sabit: duvar 0.55, zemin 0.45 (kod geçici) | 15.0 | 37.0 | +9.6 % (sınırda) | Parlaklık/aralık hâlâ görünmüyor |
| D7 | `mahzen.IsikKalitesi 1` | 15.2 | 38.7 | +14.6 % | Seriler arası tutarsız (bkz. §1-7) |
| D8 | `mahzen.Gorunum 0` | 15.2 | 35.0 | +3.7 % | Fark yok |
| D9 | ShowFlag.Bloom 0 | 15.5 | 33.7 | −0.2 % | Fark yok |
| D9 | ShowFlag.MotionBlur 0 | 15.3 | 39.0 | +15.5 % | Hafif keskinleşme |
| D9 | ShowFlag.AntiAliasing 0 | 14.2 | 68.8 | **+103.8 %** | Kenarlar belirgin keskin, taş dokusu daha net (TSR yumuşatması dominant) |

Ek seriler (şeffaflık için): (a) İlk koşuda fener **kapalıydı** (RPC çağrısı çalışmadı): bu seride D2/D3/D4 etkisizdir ve sapmaları gürültüyü gösterir (−1.4 / −7.5 / +7.4 %); D5 +28 %, D6 +45 %, AA kapalı +133 %. (b) İkinci koşuda `DolguOrani/AltDolguYuzde` 0'da unutulmuştu (kendi geri alma hatam) → bu seri "dolgu kapalı baz" sayılır; D6 +32 %, AA kapalı +109 %. Üçü de AA'nın en büyük etki olduğunu gösteriyor. Ham sayılar: `scratchpad/teshis_olcum.csv` (99 satır), görüntüler `scratchpad/teshis*/`.

## 3) Malzeme tablosu (Bölüm B) ve texel yoğunluğu (Bölüm C)

| Malzeme | Normal | Roughness | Specular / Metallic | AO | Doku kullanımı | Not |
|---|---|---|---|---|---|---|
| `M_Duvar_KagitLambri` (duvar, 139 slot) | **Bağlı** (Custom `Nrm` → NORMAL; BC5 `nor_gl`, `TC_NormalMap`, sRGB kapalı); şiddet çarpanı **2.0** HLSL içinde (`... , ms) * 2.0;`) — parametre yok | Doku (`BkR`/`SnR`): `float rough = lerp(rB, rS, ms);` sonra ıslaklık/akıntıda `rough = lerp(rough, saturate(rough*0.55), saturate(wet*0.6 + akinti*0.35))`. Min/Max değerleri çıktıdan okunamadı | Specular pini boş (varsayılan 0.5); Metallic boş (0) | `pow(ao,1.6)` | Hepsi kullanılıyor: BkC/N/R/A/H (tuğla), SnC/N/R/A (taş); parallax 8 adım; PS 448, örnekleyici 12 | Eski kullanılmayan girdiler önceki turda silindi |
| `M_ACG_WorldZk2` + `MI_W_*_Zk` (zemin/tavan) | Bağlı (`nor_gl`, `nn` xy×1.0) | Doku (`Roz`) + leke (`lerp(rgh,0.95,leke*0.6)`) + ıslak yama (`rgh*0.5`) → `Rgh=saturate(rgh)`; aralık doku değerine bağlı | Specular boş (0.5); Metallic boş | `lerp(1,ao,0.9)*…` | Renk/Normal/Roz/AO/Yuk hepsi kullanılıyor; albedo `col*Parl(0.55)*(0.82,0.9,0.7)` → yaklaşık %55×%80 karartma | PS 379, örnekleyici 8; `HangarConcrete` 1K, diğerleri 2K |
| `Door_Door_BaseColor_Mat` (41 kapı) | **Yok** | Custom: `lerp(0.5, 0.8, n)` (dünya konumu gürültüsü) | boş / boş | Yok | Yalnız BaseColor (2048, sRGB, `TC_Default`) | PS 364 |
| `M_Frame` (41 kasa) | `T_Frame_N` bağlı | `LinearInterpolate` (T_Frame_M ile) | Specular boş; **Metallic = ScalarParameter "Metallic", varsayılan 1.0** | Yok | 2 doku (N, M) | Tam metal riski |
| `M_Ahsap_Merdiven` (78 slot) | **Yok** | ORM dokusundan × `(0.8 + 0.4n)` | Specular boş; Metallic = ORM maskesi | ORM'den | `T_whnfbg3_4K_B` (sRGB) + `…_ORM` (`TC_Masks`, sRGB kapalı) | PS 326 |

**Doku ayarları (yanlış sRGB / sıkıştırma sorunu yok):** Renk dokuları sRGB açık `TC_Default`; normaller `TC_NormalMap` + sRGB kapalı + texture group `WorldNormalMap`; roughness/AO `TC_Grayscale` sRGB kapalı; ORM `TC_Masks` sRGB kapalı. `lod_bias=0`, `never_stream=False`, mip `FromTextureGroup` (hepsinde). Boyut: tuğla/taş/CrackedConcrete/kapı/merdiven **2048²**, HangarConcrete **1024²**.
**Konsol (PIE'de okundu):** `r.MaxAnisotropy=4`, `r.Streaming.PoolSize=800`, `r.Streaming.MipBias=0`, `r.Streaming.LimitPoolSizeToVRAM=1`, `r.ScreenPercentage=87`, `r.AntiAliasingMethod=4` (TSR), `r.TSR.History.ScreenPercentage=100`, `r.TSR.History.UpdateQuality=2`, `r.Tonemapper.Sharpen=-1`, `r.ViewDistanceScale=0.8`, `sg.TextureQuality=2`, `sg.ResolutionQuality=87`, `r.SceneColorFormat=3`, `r.FilmGrain=1`.
**Texel yoğunluğu** (ekran 1280 px, %87 → 1114 px, FOV 75°): ekran ≈ 726/d px/cm (d cm). Tuğla 10.2 texel/cm → @50 cm 0.70 texel/px (büyütülmüş), @100 cm 1.41, @200 cm 2.82; taş 14.6 → 1.0 / 2.0 / 4.0; CrackedConcrete 9.3; HangarConcrete 5.1 (→ @100 cm 0.7).
**Akış havuzu kullanımı** (stat streaming): okunamadı (ekran istatistiği Python/log'dan alınamadı). `r.Streaming.PoolSize=800` MB ve `MipBias=0`; dokular düşük mip'te kalıyor mu **editörde `stat streaming` ile bakılmalı**.

## 4) Geri alınan her şey (doğrulandı)
- Fener spot konumu (D2, D4): kamera-yerel (46.8, 12.0, −14.0)'e döndü (±4 cm, dönüşte `GERI spot konumu True`); PIE kapatılınca zaten atılır. Ayrıca taze PIE'de başlangıç değeri (0, 0, 16) görüldü.
- `MahzenFenerAyar` CDO: `DolguOrani=0.18`, `AltDolguYuzde=10.0` (ini ile eşit). **İlk iki koşuda D4'ün geri alma satırı hata verdiği için CDO bir süre 0'da kaldı; elle 0.18/10'a döndürüldü ve DefaultGame.ini ile doğrulandı.**
- `M_Duvar_KagitLambri` ve `M_ACG_WorldZk2` Custom kodları (D5, D6): kaydedilmiş orijinaline `==` ile eşit (her seferinde `kod ayni: True`). **Not:** bu iki malzeme editörde "dirty" işaretli kaldı (içerik aynı; kaydedilmedi).
- `mahzen.IsikKalitesi` 0, `mahzen.Gorunum` 1, `ShowFlag.Bloom/MotionBlur/AntiAliasing` 1 (okunup doğrulandı). Önceki turda elle verdiğim `mahzen.IsikKalitesi 1` de 0'a döndü.
- Fener ışığı görünürlüğü False (orijinal). PIE durduruldu.
- Repoda tek değişiklik: bu rapor.

## 5) Okunamayan / yapılamayan
- 3 sabit kamera noktası uygulanamadı (ışınlama çalışmadı); deneyler tek kadrajda yapıldı.
- Akış havuzu doluluğu (`stat streaming`) ve düşük mip durumu okunamadı.
- Duvar/zemin roughness min/max değerleri Custom HLSL çıktısı olduğu için sayısal okunamadı (ifadeler §3'te alıntılandı).
- Laplacian varyansı karanlık karelerde güvenilmez (gürültü ±8 %); D6/D7 sonuçları seriler arası tutarsız, kesin hüküm verilmedi.
- Işık/GI deneyleri editör PIE'sinde yapıldı; paketli oyun ve dört oyunculu co-op'ta fark olabilir.

## Önerilen düzeltme sırası
1. Fener ışığını kameradan uzak ofsetle ve bakış hedefine tam merkezlemeyi gevşet (§1-1).
2. Ana fenere speküler (0.4–0.7), `KaynakYaricap` ve `indirect_lighting_intensity` ver (§1-2).
3. Ekran yüzdesi 100, motion blur kapalı, `r.Tonemapper.Sharpen` 0.3–0.5; TSR/AA'yı yeniden değerlendir (§1-3).
4. `M_Frame.Metallic` 0 yap; kapı ve merdivene normal bilgisi ekle (§1-4).
5. Pozlama/ışık havuzunu yükselterek ortalama parlaklığı artır (§1-5).
6. `r.MaxAnisotropy` 8–16; zemin dokusunu 2K yap; yakın çekim detay normali (§1-6).
7. Fener indirect düzeldikten sonra `mahzen.IsikKalitesi=1` ile A/B'yi gözle tekrarla (§1-7).
