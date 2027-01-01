# Zemin dokusu seçimi (21.11.2026)

**Kazanan: Poly Haven `monastery_stone_floor` (CC0)**, `M_Mahzen_Zemin`'e ORH paketli PBR olarak uygulandı (TasPlaka_A, TasPlaka_B, Kaldirim, Cakil MI'ları). Kırmızı halı şeritleri ve ahşap zeminler değişmedi (halı hâlâ görünüyor: `docs/ekran/zemin_once_sonra.jpg`, sağ sütun).
Ölçüm: PIE, `HighResShot 1280x720`, 5 fener-açık + 2 fener-kapalı nokta/seri (`tur.ZM_NOKTALAR`); parlaklık = ffmpeg `signalstats` YAVG; patlama = luma>245 oranı; netlik = **|Laplacian| ortalaması** (varyans değil; duvar raporuyla aynı vekil ölçüt). Kare süresi `stat unit` DEĞİL (editör PIE tick dt). Görüntüler: `docs/ekran/zemin_*.jpg`.

## 1. Teşhis
- **Aktif materyal:** `M_Mahzen_Zemin` (tek Custom HLSL düğümü). 4 MI, 15 zemin aktörü:
| MI | Aktör (m²) | Doku | Çözünürlük | Tile | **Gerçek texel/cm** |
|---|---|---|---|---|---|
| TasPlaka_A | SM_Cube8 (952, zemin kat hol/koridor/oda), Zemin2_Sol/Sag/Ust (941, üst kat), YolAc plakaları (~280) | ambientCG Concrete036 | **1024²** | 220 | **4.65** |
| TasPlaka_B | Lavabo (18) | CrackedConcrete02 | 2048² | 200 | 10.24 |
| Kaldirim | Depo + Ofis (87) | Tiles140 | **1024²** | 240 | **4.27** |
| Cakil | Tapınak (50) | Gound_Stone_BC + CrackedConcrete02 nor/rough | 2048² | 160 | 12.80 |
- **Önceki "~9.3 texel/cm" tahmini yanlıştı:** Concrete036 ve Tiles140 dokuları 1024². Esas zemin (TasPlaka_A, alanın ~%95'i) **4.65 texel/cm**. `HangarConcrete` bu zemin MI'larında **kullanılmıyor** (bulunamadı).
- Normal/roughness/height ayrı dokular (4 sampler); AO dokusu yok. Plaka deseni ve derz **yapay izgara** (`PlakaBoyu`, `DerzGen`) ile üretiliyordu; `Tip=2` (Cakil) doku height'ından derz üretiyordu.
- Albedo histogramı (eski doku): **ölçülmedi**. Yeni setler (10-90. yüzdelik, YLOW/YHIGH): Monastery 72/109, Slate 79/95, Concrete 82/90; yani dar aralık, pişmiş gölge yok.
- Geçiş çizgileri: Kaldirim (Depo/Ofis), Cakil (Tapınak) ve TasPlaka_B farklı dokulu; yeni dokuyla hepsi tek doku olduğundan malzeme geçiş çizgisi kalktı.
- **Bulgu (önceki turla ilgili):** Zemin MI'larının diskte okunan değerleri `Parlaklik 0.32`, `Islaklik 0.62`; önceki ıslaklık turunda yazdığım `Parlaklik 0.19` / `Islaklik 0.8→1.0` / derz değerleri **kalıcı olmamış** (rapordaki "Islaklik 1.0" doğru değil). Bu işte dokunmadım.

## 2. Adaylar (CC0, Poly Haven 2K JPG)
| Rol | UE adı | Poly Haven | Boyut | URL |
|---|---|---|---|---|
| **Kazanan** | `MonasteryStone` | monastery_stone_floor | 1.8 m | https://polyhaven.com/a/monastery_stone_floor |
| İkincil | `SlateFloor02` | slate_floor_02 | 2.0 m | https://polyhaven.com/a/slate_floor_02 |
| Yedek | `ConcreteWorn001` | concrete_floor_worn_001 | 3.0 m | https://polyhaven.com/a/concrete_floor_worn_001 |
Lisans: CC0. Kaynak: `https://api.polyhaven.com/files/<id>`. Yedek önce `worn_concrete_floor` idi; turuncu/yeşil lekeli çıktığı için görüntüde elenip `concrete_floor_worn_001` (gri) alındı. ambientCG kullanılmadı; Quixel/Fab kullanılmadı.
Betik: `Tools/mahzen_master/mz_texture_indir.py` (duvar işindeki betik `GRUP` ile genişletildi: `python mz_texture_indir.py zemin` / editörde `GRUP='zemin'`; ORH ölçeklemesi 2048² zorlandı).

## 3. İçe aktarma
`/Game/Mahzen/ZeminTex/<Set>/T_Mahzen_Zemin_<Set>_{BC,N,ORH}` (duvar işiyle aynı ayarlar): BC sRGB açık/TC_Default, N TC_NormalMap sRGB kapalı, ORH TC_Masks sRGB kapalı (R=AO, G=Roughness, B=Height), hepsi Texture Group World, max 2048, VT kapalı. ORH doğrulaması: kanal ortalamaları kaynaklarla birebir (Monastery 231.5 / 212.5 / 169.6; Slate 236.8 / 114.9 / 115.1; Concrete 243.9 / 138.0 / 115.4). Normal: `nor_gl` (OpenGL), HLSL `tn.y=-tn.y` ile çeviriyor; kabartının yönü ekran görüntülerinde tutarlı görünüyor (ışık yönüyle çelişen kabartı fark etmedim), kesin test yapılmadı.

## 4. Materyal (`M_Mahzen_Zemin`, yerinde yama; yedek `M_Mahzen_Zemin_pbr_yedek_21_11`)
`Tools/mahzen_master/mz_zemin_pbr.py`. Duvar işiyle aynı HLSL parçaları (anti-tiling, doygunluk, soğuk kayma, ORH, AO, NormalGuc); zemine özel: `DerzKoyu`, `KullanimIzi`, `DuvarDibiKir`. Yeni parametrelerin varsayılanları eski görünümü verir. Mevcut parametreler ve ıslaklık sistemi (`ISLAK_V2`) korundu.
| Parametre | Kazanan MI | Not |
|---|---|---|
| Tip / SoilEsik | 2 / 0.50 | derz doku height'ından (yapay plaka ızgarası kapalı) |
| PlakaBoyu | 100000 | tek hücre: plaka kimliği ofseti süreksizlik yapmasın |
| Tile | 170 cm | 2048/170 = **12.05 texel/cm** (≥12; eski 4.65) |
| OrhModu / AntiTiling | 1 / 0.6 | ORH okunur; 45° döndürülmüş 2. örnek karışımı |
| DoygunlukOlcegi / SogukKayma | 0.65 / 0.35 | düşük doygunluk, soğuk-gri |
| DerzKoyu | 0.8 | groove koyulaşması (eski sabit) |
| KullanimIzi / DuvarDibiKir | 0.6 / 0.6 | koridor **orta hattı** hafif açık + roughness düşük; koridor **kenarları** koyu + yüksek roughness (koridor dikdörtgenleri `koridor_tipleri.json`) |
| Parlaklik | 0.9 | |
Makro renk (±12%), ıslaklık (kuru/nemli/birikinti, derz suyu, halka, bölge ofsetleri), `Birikinti` maskesi mevcuttu. **Shader: 511 komut, 8 sampler** (≤12). POM/Nanite displacement **yok**. **Yapılmayanlar:** kapı önü yürüme izi (yalnız koridor orta hattı), orta-kenar maskesinin ayrı görsel doğrulaması.

## 5. A/B sonuçları (7 nokta: 5 fener-açık, 2 fener-kapalı)
| Aday | Parlaklık (fener açık, ort.) | Patlama | \|Lap\| (netlik) | Kare süresi ms | Fener kapalı parlaklık |
|---|---|---|---|---|---|
| Baz (Concrete036 vb.) | **12.1** | %0.02 | **16.35** | 18.51 | 0.5 |
| **MonasteryStone** | **15.9** | %0.02 | **26.36** | 18.77 | 0.4 |
| SlateFloor02 | 17.0 | %0.02 | 12.22 | 18.53 | 0.4 |
| ConcreteWorn001 | 15.4 | %0.02 | 13.33 | 18.73 | 0.5 |
Seçim netlikte açık fark: Monastery **+61%** (26.4 / 16.4), diğerleri baz altı. Görsel: Monastery düzensiz yassı taşlar + derin koyu çatlak (dramatik kabartı); Slate soluk turuncu yıkama, Concrete düz ve detaysız.
**Puan** (1-5; * ölçülmüş): netlik Monastery 5* / Baz 3* / Concrete 2* / Slate 2*; tekrar görünürlüğü (gözle) 4 / 2 / 2 / 3; renk doğallığı (gözle) 5 / 3 / 3 / 2; performans (ölçüm tavanında eşit) 3 / 3 / 3 / 3; yansıma/ıslaklık: **ölçülmedi** (hiçbirinde). **Toplam:** Monastery 17, Baz 11, Concrete 10, Slate 10.

## 6. Hedefler
- Texel ≥ 12: **Tuttu** (12.05; eski 4.65).
- Sampler ≤ 12: **Tuttu** (8).
- Patlama < %2: **Tuttu** (%0.02).
- Parlaklık 25-35: **Tutmadı** (15.9; baz 12.1). Zemin fener konisinin dışında çok karanlık; fener-kapalı karelerde sahne **tamamen siyah** (YAVG ≈ 0.4).
- Kare süresi < 16 ms: **Tutmadı/ölçülemedi**: tüm aday ve bazda ~18.5 ms sabit (muhtemelen editör PIE kare üst sınırı; adaylar arası fark ölçülemiyor). `stat unit` yok.
- **Lamba/yansıma:** **PIE'de doğrulanamadı.** Hol zemininde lambaya bakan açıdan (pitch -43°) fener kapalıyken kare siyah (YAVG 0.1), fener açıkken ıslak yamada yansıma/parlama görünmedi (`docs/ekran/zemin_yansima_testi.jpg`). Bu açıda zemin ıslak yama olmayabilir; ayrıca fener kapalıyken dolgu/panel ışıklarının PIE'de hiç görünmemesi ayrı bir sorun. Reflection capture / SSR yedekleri **denenmedi**.

## 7. Ölçülemeyenler / riskler
- `stat unit`, eski albedo histogramı, Laplacian varyansı (vekil kullanıldı), yansımanın çalıştığı, kapı önü aşınması, kullanım izi/duvar dibi kiri etkisinin ayrı doğrulaması, normal yönünün kesin testi.
- Fener/kol gölgesi zeminde büyük kara leke bırakıyor (tüm karelerde); bu çalışmanın konusu değil ama zemini okunmaz yapıyor.
- Tapınak (Cakil) artık yeni taşla; ritüel decal'i korundu (görüntüde pentagram görünüyor) ama toprak/çakıl hissi gitti.
- İki `UnrealEditor` süreci önceki işte açıktı; aynı varlıkları iki süreç yazarsa çakışır.

## 8. Geri alma
1. `mz_zemin_pbr.py` yükle (`exec`), `geri()` çağır: `Backup/zemin_texture_20261121/mi_eski.json`'dan MI dokuları ve değerleri eskiye döner; yeni parametreler varsayılana çekilir.
2. Malzeme kodu: `M_Mahzen_Zemin_pbr_yedek_21_11` (bu işten önce) veya `M_Mahzen_Zemin_yedek_21_11`.
3. Dosya yedekleri: `Backup/zemin_texture_20261121/` (`M_Mahzen_Zemin.uasset`, 4 MI `.uasset`, `DefaultGame.ini`, `DefaultEngine.ini`; git dışı, token commit'e girmez).
4. Yeni dokuları silmek: `/Game/Mahzen/ZeminTex`.

## 9. Git
Push yok. Commit'ler yerel `feature/bebek-cursed` dalında. `Content/` ve `Backup/` girmedi.
