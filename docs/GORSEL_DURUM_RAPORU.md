# Görsel durum raporu (yalnızca okuma / envanter)

**Amaç:** Oyunun neden "yapay/amatör" göründüğünü başka biri teşhis edebilsin diye görsel durumun envanteri.
**Tarih:** 14.11.2026. **Hiçbir ayar/asset değiştirilmedi** (bu dosya hariç). `Config/DefaultEngine.ini` içindeki `SecurityToken` satırı rapora alınmadı.

**Nasıl toplandı:**
- Config ve C++ kaynak: dosyadan okundu (alıntılar olduğu gibi).
- Harita ve malzeme/doku verisi: **açık editörün** MCP Python köprüsünden *salt okunur* sorgularla (`UnrealEditor-Cmd` başsız çalıştırılmadı; editör açıktı). Harita: `/Game/FirstPerson/Maps/FirstPersonMap`.
- **Ölçüm yok:** FPS, GPU süresi, draw call, VRAM bu raporda ölçülmedi. Oyun içi (PIE) görüntü bu raporda doğrulanmadı.
- Dikkat: Raporu yazmadan önce (aynı gün, 14.11) bu makinede ışık/gölge ayarları, zemin/duvar malzemeleri değiştirilmişti. Bunlar **commit edilmemiş çalışma ağacı** durumunda; `HEAD` ile fark 1. bölümde ayrıca belirtildi.

**Makine (bağlam):** NVIDIA GeForce RTX 4060 Laptop GPU (+ AMD Radeon iGPU), ~15 GB RAM, Windows 11, UE 5.6, D3D12/SM6.

---

## 1) Proje ayarları (Config)

### 1.1 `Config/DefaultEngine.ini` — çalışma ağacındaki hâli (SecurityToken hariç)

```
[/Script/Engine.RendererSettings]
r.CustomDepth=3
r.ReflectionMethod=1
r.GenerateMeshDistanceFields=True
r.DynamicGlobalIlluminationMethod=0
r.Mobile.EnableNoPrecomputedLightingCSMShader=1
; Sanal gölge haritaları (VSM) iGPU/dizüstüde en büyük maliyetti; klasik gölge haritasına dönüldü.   <-- ESKİ yorum, değer artık 1
r.Shadow.Virtual.Enable=1
r.Lumen.TraceMeshSDFs=1
; 14.11 gerceklik: VSM + Lumen yansima acildi; geri almak icin Enable=0 / ReflectionMethod=0 (yedek: DefaultEngine.ini.yedek_gerceklik_14_11)
r.Shadow.Virtual.MaxPhysicalPages=2048
r.Shadow.Virtual.ResolutionLodBiasLocal=1.0
r.Lumen.Reflections.MaxRoughnessToTrace=0.4
r.AllowGlobalClipPlane=False

[/Script/HardwareTargeting.HardwareTargetingSettings]
TargetedHardwareClass=Desktop
DefaultGraphicsPerformance=Maximum
[/Script/WindowsTargetPlatform.WindowsTargetSettings]
DefaultGraphicsRHI=DefaultGraphicsRHI_DX12
+D3D12TargetedShaderFormats=PCD3D_SM6
bGenerateNaniteFallbackMeshes=True

[SystemSettings]
r.Nanite.Streaming.StreamingPoolSize=256
r.LightFunctionAtlas.Size=8
r.VolumetricFog.GridPixelSize=16
r.VolumetricFog.GridSizeZ=32
; 28.10: editor 'Out of video memory' ile cokuyordu (Nanite/golge cubemap); golge cozunurlugu ve anisotropy kisildi.
r.Shadow.MaxResolution=1024
r.Shadow.RadiusThreshold=0.06
r.Shadow.MaxCSMResolution=1024
r.MaxAnisotropy=4
```

**`HEAD` (commit edilmiş) ile fark** (`git diff` / `git show HEAD:`): `HEAD`'de `r.ReflectionMethod=2` (SSR) ve `r.Shadow.Virtual.Enable=0` idi; `r.Shadow.Virtual.MaxPhysicalPages`, `ResolutionLodBiasLocal`, `r.Lumen.Reflections.MaxRoughnessToTrace` satırları yoktu. Bu fark 14.11'de eklendi, commit edilmedi. Yedekler: `Config/DefaultEngine.ini.yedek_gerceklik_14_11` (bugünkü değişiklikten önce), `.yedek_oom`, `.yedek_vram_0311`.

### 1.2 Bulunamayan / ini'de tanımlı OLMAYAN görsel CVar'lar
`r.AntiAliasingMethod`, `r.ScreenPercentage`, `r.TSR.*`, `r.Lumen.*` (yalnızca yukarıdaki 2 satır), `r.AmbientOcclusion*`, `r.SSR*`, `r.Nanite*` (yalnızca streaming havuzu), `r.Streaming.PoolSize`, `r.Tonemapper*`, `r.DefaultFeature.*`, `r.ForwardShading`, `r.AllowStaticLighting`, `r.Shadow.Virtual.*` (yalnızca yukarıdaki 3 satır) **ini'de bulunamadı** → motor varsayılanı geçerli; değerleri editörde/konsolda ayrıca okumak gerekir (tahmin edilmedi).

- **Render yolu:** `ForwardShading` ayarı yok → varsayılan **Deferred** (doğrulanmadı, editörde Project Settings > Rendering'den bakılmalı).
- **Nanite:** `bGenerateNaniteFallbackMeshes=True`; Nanite açık mesh sayısı 4. bölümde.
- **Virtual Shadow Maps:** çalışma ağacında **açık** (`=1`), `HEAD`'de kapalıydı.
- **AA yöntemi:** ini'de belirtilmemiş; editörde bakılmalı (motor varsayılanı).
- **Lumen GI:** ini `r.DynamicGlobalIlluminationMethod=0` (yok) AMA haritadaki PostProcessVolume `DynamicGlobalIlluminationMethod=Lumen` ve override **açık** (bkz. 5). Oyun içi nihai durum ayrıca `mahzen.IsikKalitesi` CVar'ına bağlı (bkz. 2.1). **Çelişkili; oyunda ShowFlag/`stat` ile doğrulanmalı.**
- **Lumen yansıma:** ini `ReflectionMethod=1` (Lumen), PostProcessVolume'da `reflection_method` override **kapalı**; kamera PP'sinde `mahzen.IsikKalitesi>0` ise Lumen yazılıyor.

### 1.3 Kullanıcı seviyesi ölçek ayarları (`Saved/Config/WindowsEditor/GameUserSettings.ini`, depoda değil)
Şu anki değerler: `sg.ResolutionQuality=85`, `sg.ShadowQuality=2`, `sg.GlobalIlluminationQuality=2`, `sg.ReflectionQuality=2`, `sg.PostProcessQuality=2`, `sg.AntiAliasingQuality=2`, `sg.ViewDistanceQuality=1`, `sg.TextureQuality=1`, `sg.EffectsQuality=1`, `sg.FoliageQuality=1`, `sg.ShadingQuality=1`, `sg.LandscapeQuality=1`, `ResolutionSizeX/Y=1680x1050`, `bUseDynamicResolution=False`, `FrameRateLimit=0`.
**14.11'den önce:** `sg.ResolutionQuality=71` ve gölge/GI/yansıma/postprocess/AA `=1` idi (bugün yükseltildi). Paketlenmiş oyunun kendi `GameUserSettings` değeri bu rapor kapsamında okunmadı.

### 1.4 `Config/DefaultGame.ini` — `[/Script/MyProject2.MahzenFenerAyar]` (olduğu gibi)

```
; Fener referans gorunumu (12.11): genis yumusak koni, mekan profilleri, 5000 K, bloomsuz gri-bej hava.
Siddet=4000.000000          DuzIsikKazanci=1.000000     ParlaklikCarpani=1.000000
IcKoni=22.000000            DisKoni=50.000000           Menzil=3000.000000
Sicaklik=6500.000000        AnaPitch=-12.000000         KaynakYaricap=0.000000
SisIsigi=0.000000           YansimaOlcegi=0.000000
KismaUssu=1.000000          MinSiddetOrani=0.450000     ReferansMesafe=80.000000
DolguOrani=0.180000  DolguTabani=1.000000  DolguIcKoni=30.000000  DolguDisKoni=80.000000  DolguMenzil=3000.000000
AltDolguYuzde=10.000000  AltDolguMenzil=700.000000  OrtamYuzde=0.000000
LensParlaklik=0.100000
bMekanProfilleri=True  ProfilSiddetOlcegi=11.000000  ProfilGecisSuresi=0.700000  BuyukSalonAlani=45.000000
KoridorSiddet=3200  KoridorIcKoni=22  KoridorDisKoni=52  KoridorMenzil=2400
OdaSiddet=4200      OdaIcKoni=20      OdaDisKoni=50      OdaMenzil=3000
SalonSiddet=5000    SalonIcKoni=16    SalonDisKoni=42    SalonMenzil=4000
MerdivenSiddet=4000 MerdivenIcKoni=20 MerdivenDisKoni=48 MerdivenMenzil=2800
PilDusukEsik=0.2  PilDusukSiddet=0.65  PilDusukKoni=0.9
bGorunumPP=True  GorBloom=0.2  GorBloomEsik=2.0  GorVinyet=0.4  GorDoygunluk=0.65  GorKontrast=1.1  GorGrain=0.15  GorKromatik=0.15
```
Not: dosyadaki yorum "5000 K" diyor, değer `Sicaklik=6500` (tutarsızlık; hangisi niyet bilinmiyor).

---

## 2) Aydınlatma

### 2.1 Kodda (C++) bulunanlar
- **Fener** (`FenerPili.cpp`): ana `USpotLightComponent` **gölge atar** (`SetCastShadows(true)`, satır 154); yer dolgusu spot'u, alt dolgu, ortam ve sekme ışıkları `NewObject<UPointLight/SpotLightComponent>` ile **Movable, gölgesiz** (`SetCastShadows(false)`, hacimsel saçılma 0). Sıcaklık `SetUseTemperature(true)` + `SetTemperature(Ayar->Sicaklik)`. IES doku kaldırılıyor (`SetIESTexture(nullptr)`). Gece görüşü aktifken `AutoExposureBias +1.2` (satır 597). Değerler yukarıda 1.4'te.
- **IşıkBütçesi** (`IsikButcesi.cpp/.h`, `UTickableWorldSubsystem`): çalışma zamanında
  - `mahzen.IsikButcesi` = **1** (açık), `mahzen.IsikButcesi.Maks` = **4** (aynı anda gölge atabilecek en fazla **hareketli** ışık), `mahzen.IsikButcesi.Menzil` = **1500 cm** (bundan uzaktaki gölge atmaz),
  - `mahzen.OdaEleme` = **1**: oyuncunun odası + `mahzen.OdaEleme.Atlama`=1 kapı ötesi komşu odalar dışındaki hareketli ışıklar **tamamen kapatılıyor** (`SetVisibility`),
  - statik ışıklar ve oyuncuya bağlı ışıklar atlanıyor.
  **Sonuç (koddan):** haritada kaç ışık gölgeli işaretlenirse işaretlensin, oyunda aynı anda en fazla **4** hareketli ışık gölge atacak. Editörde gölge açılan 22 aplik ışığı oyunda bu bütçeye takılır.
- **Kamera post-process** (`MahzenGoruntu.cpp`, `UMahzenGoruntu::Tick`): oyuncu kamerasına her karede yazıyor:
  - Pozlama: `mahzen.Pozlama` varsayılan **0** (dokunma). Mod 1 manuel, Mod 2 histogram (Min 0.6 / Max 0.85 / Yukarı 0.8 / Aşağı 0.5) — varsayılanda kapalı.
  - Görünüm (`bGorunumPP`, `mahzen.Gorunum`=1): `GorBloom 0.2`, `GorBloomEsik 2.0`, `GorVinyet 0.4`, `GorDoygunluk 0.65`, `GorKontrast 1.1`, `GorGrain 0.15`, `GorKromatik 0.15`. **Kamera post-process'i PostProcessVolume'un üstünde** çalışır; yani oyunda efektif doygunluk/grain/vinyet/kromatik değerleri haritadaki volume'dan değil buradan gelir (volume'daki doygunluk 0.42, grain 0.35, kromatik 0.5 — bkz. 5).
  - Işık kalitesi: `mahzen.IsikKalitesi` varsayılan **0 = "Standart (Lumen GI kapalı)"**; 1 = Yüksek: kamera PP'sine `DynamicGlobalIlluminationMethod=Lumen` ve `ReflectionMethod=Lumen` override yazılıyor (satır 138–152). Seçim `UMahzenAyar` ile kayıt dosyasından geri yükleniyor (varsayılan 0).
  - Kodun "Standart = Lumen GI kapalı" varsayımı ile haritadaki PostProcessVolume'un GI=Lumen override'ı **çelişiyor** (aşağıda 5 ve özet).
- **CCTV / Güvenlik kamerası** yakalayıcıları (`CctvSistemi.cpp`, `GuvenlikKameraAgi.cpp`): SceneCapture; yakalamada GI/yansıma/bloom/hareket bulanıklığı kapalı; IR spot'ları gölgesiz.
- **Lightmass / baked aydınlatma:** kaynak kodda `Lightmass`, `LightmapRes`, `bUseStaticLighting` vb. **bulunamadı**. Haritada **Stationary** ışıklar var (aşağıda) ama bina (build) edilmiş aydınlatma verisi var mı **bulunamadı / editörde bakılmalı**.

### 2.2 Haritada (`FirstPersonMap`, editörden okundu)
Toplam aktör: **2760**. Işık envanteri (mobility, CastShadows):

| Tür | Mobility | Gölge | Adet |
|---|---|---|---|
| PointLight | Movable | hayır | 76 |
| PointLight | Stationary | hayır | 26 |
| PointLight | Movable | **evet** | 26 |
| PointLight | Stationary | **evet** | 5 |
| RectLight | Movable | hayır | 2 |
| DirectionalLight | Movable | **hayır** (CastShadows=False) | 1 |
| SkyLight | Stationary | — | 1 |

- PointLight toplam **133**; şiddet aralığı 0.5–130, menzil 180–1000. RectLight: 2 adet, 4 / 320.
- **Gölgeli nokta ışığı: 31 / 133** (26 Movable + 5 Stationary). 26'sı 14.11'de gölgeli yapıldı (22 aplik ışığı + 4); öncesinde gölge atan nokta ışığı 5–9 civarındaydı (önceki oturum kayıtları: 4 Movable + 5 Stationary gölgeli).
- **DirectionalLight:** 1 adet, `intensity=1.0`, Movable, `atmosphere_sun_light=True`, dönüş pitch −60.8 / yaw −15.0 / roll 25.6, **gölge atmıyor**.
- **SkyLight:** Stationary, `intensity=0.15`, kaynak = captured scene, `real_time_capture=True`, renk (R180,G205,B170).
- **Sis:** `ExponentialHeightFog` (yoğunluk 0.01, hacimsel **kapalı**), `ExponentialHeightFog2` (yoğunluk 0.09, falloff 0.1, hacimsel **açık**, extinction ölçeği 2.0, saçılma 0.45, albedo (145,190,140)); **LocalFogVolume 34** adet; `VolumetricCloud` 1 adet. (Fog inscattering rengi API'den okunamadı → bulunamadı.)
- Aplik ışıkları (`DuvarLamba_Isik_*`, 66 adet): Movable, 22'si gölgeli (14 cd, yarıçap 460), 44'ü gölgesiz (7 cd, yarıçap 240) — 14.11'de eklendi/ayarlandı.

---

## 3) Malzemeler ve dokular (editörden salt okunur sorgu)

Haritadaki statik mesh bileşenlerinin kullandığı **357 benzersiz malzeme** (25 `Material`, 332 `MaterialInstanceConstant`), toplam **2389 malzeme-yuvası kullanımı**.
**Yöntem sınırı:** Normal/Roughness/AO/Height varlığı **doku/parametre adlarından regex ile çıkarıldı (sezgisel)**; "Roughness sabit sayı mı doku mu" HLSL/Custom düğümlerin içinden okunamadığı için **kesin olarak bulunamadı**. Tiling (UV ölçek) değerleri ve macro-variation/vertex paint kullanımı malzeme grafiğinden otomatik okunamadı → duvar/zemin için aşağıda elle belirtildi, diğerleri **editörde bakılmalı**.

### 3.1 En çok kullanılan 10 malzeme (slot sayısına göre)

| # | Malzeme | Slot | Nerede kullanılıyor | Ana materyal | Normal/Rough/AO/Height (sezgisel) | Not |
|---|---|---|---|---|---|---|
| 1 | `M_Duvar_KagitLambri` | 139 | **TÜM DUVARLAR** (Boolean/Wall/DoorFrame duvar parçaları) | kendisi (Custom HLSL, 435 PS komutu, 12 örnekleyici) | N/R/AO/H var | Tek ana materyal tüm duvarda; 14.11'de taş/tuğla (`brick_wall_08`+`stone_brick_wall_001`, 2K) olarak yeniden yazıldı. İçinde kullanılmayan eski doku düğümleri de var (doku sayısı 38 görünüyor, hepsi örneklenmiyor) |
| 2 | `metal_office_desk` | 90 | Güvenlik odası masası (çekmeceler) | `M_Default` | var | Poly Haven/hazır |
| 3 | `MI_Balmumu` | 82 | Kapı mühürleri (`bp_kapı*`) | `M_Balmumu` | **doku yok** (0) | Parametre tabanlı, dokusuz |
| 4 | `MI_BalmumuKoyu` | 82 | Kapı mühürleri | `M_Balmumu` | **doku yok** | — |
| 5 | `M_Ahsap_Merdiven` | 78 | Merdiven (`MA_*` parçaları) | kendisi | **Normal yok**, R/AO var | 2 doku |
| 6 | `mounted_fluorescent_lights` | 70 | Güvenlik odası floresanları | `M_Default` | var | — |
| 7 | `mounted_fluorescent_lights_glass` | 70 | aynı | `M_Default` | var | — |
| 8 | `industrial_wall_lamp` | 66 | Duvar aplikleri (14.11) | `M_Default` | var | — |
| 9 | `industrial_wall_lamp_glass` | 66 | aynı | `M_Transmission` | var | PS 2751 komut, 10 örnekleyici (pahalı) |
| 10 | `MI_Tiles138` | 54 | Mutfak dekorunun kaplaması (`Dk_Mut_*`) | `M_ACG_UV` | var | — |

Diğer sık kullanılanlar: `MI_Key_02` (48, anahtar, **Normal/Rough yok**), `M_Frame` (41, **kapı kasası, doku 2, Normal/Rough/AO yok**), `Door_Door_BaseColor_Mat` (41, **kapı, yalnızca 1 doku, Normal/Rough/AO yok**), `book_encyclopedia_set_01_cover` (40).

### 3.2 Zemin ve duvarın hangi malzemeler olduğu
- **Duvar:** `M_Duvar_KagitLambri` (139 slot). Dünya-hizalı (P.xy/hz tabanlı) prosedürel UV; tuğla 200 cm, taş 140 cm karo; tuğlada parallax occlusion (12 adım, 2.6 cm); iki doku seti ~%25–30 bölgesel karışım; akıntı lekesi, zemin nemi, tavan isi katmanları. **Vertex paint kullanılmıyor** (malzemede VertexColor düğümü yok — `DEKOR_KONTROL_LISTESI.md` §3 bunu "yapılacak" olarak anlatıyor).
- **Zemin/tavan döşemeleri:** `MI_W_*_Zk` serisi (10 örnek; ebeveyn `M_ACG_WorldZk2` — Custom HLSL, dünya-XY, 3 doku okuması + parallax, ~416 PS komutu). Haritada büyük zemin/tavan küpleri (`SM_Cube8`, `SM_Cube10`, `Zemin2_Ust/Sol/Sag`) + `Dk_Zemin_*` plakaları; çoğu `MI_W_Planks037A_Zk` (8 slot) ve `MI_W_Tiles133A_Zk` (1). Bu MI'ların hepsinde 14.11'de doku setleri `cracked_concrete_02` (çoğu) / `hangar_concrete_floor` (Concrete034/036, Tiles133A) ile değiştirildi (Boyut 200–220 cm, Parlaklik 0.55, Derin 1.6). **Eski `M_WornPlanks_WorldAligned` hâlâ 1 slotta kullanılıyor (`SM_Cube10`, muhtemelen tavan/üst döşeme — editörde doğrulanmalı).**
- **Halı/yolluk:** 22 aktör; `MI_HL_*` (ebeveyn `M_Hali_Luks`, Custom HLSL) + eski `MI_Carpets`, `M_Carpet_06` birkaç aktörde.
- **Tiling/macro-variation:** duvar/zeminde dünya-XY + gürültü tabanlı macro varyasyon elle yazıldı (HLSL içinde). Diğer prop malzemelerinde **bulunamadı / editörde bakılmalı**.

### 3.3 Doku seti eksiklikleri (sezgisel)
- Normal ipucu **yok**: 74 / 357 malzeme; bunların slot toplamı **635 / 2389 (~%27)**. Başlıcaları: `MI_Balmumu`/`BalmumuKoyu` (164), `M_Ahsap_Merdiven` (78), `MI_Key_02` (48), `M_Frame` (41), `Door_Door_BaseColor_Mat` (41), `MI_Skeleton_Pile_05` (20), `MI_CctvCrt` (20, ekran), `MatineeCam_mat` (13), bank/mum/zincir `MI_Dungeon_*`, `MI_Candle_*`, `MI_Torture_Devices_Chains` (isim kalıbına uymadığı için bu sezgi yanlış negatif verebilir — doku adlarına bakılmalı).
- Roughness ipucu **yok**: 90 / 357; AO ipucu yok: 62 / 357; Height/Displacement ipucu olan: yalnızca **14** malzeme.
- Kapı (`Door_Door_BaseColor_Mat`) ve kasa (`M_Frame`) tüm kapılarda (41) ortak ve **tek BaseColor dokulu**: normal/roughness/AO yok görünüyor (sezgisel; editörde malzeme grafiğine bakılmalı).

### 3.4 Dokular (874 benzersiz doku)
- **Boyut** (`blueprint_get_size_x/y`, akış durumuna bağlı olabilir): 2048×2048 → **567**, 1024×1024 → **274**, 1024×2048 → 8, 256×256 → 4, 512×512 → 3, 64×64 → 2, 32×32 → 7, 1×1 → 4, diğer (371×417, 1280×2351, 1920×1369, 128×128) → 4. 4096 doku yok.
- **Sıkıştırma:** `TC_Default` 548, `TC_NormalMap` 269, `TC_Grayscale` 34, `TC_Masks` 20, `TC_EditorIcon` 3.
- **sRGB:** açık 345, kapalı 529.
- **Mip:** `FromTextureGroup` 858, `NoMipmaps` 12, `Sharpen4` 4. **Texture group:** `World` 784, `WorldNormalMap` 80, `UI` 9, `HierarchicalLOD` 1.
- Virtual Texture: **0**; `never_stream`: 11.
- 14.11'den önce yapılmış bir VRAM azaltma işi (268 doku 2K/1K'ya; not dosyalarında) mevcut; bu raporda yeniden doğrulanmadı.

---

## 4) Geometri ve dekor

- **Statik mesh:** 1927 bileşen (1595 StaticMeshActor + BP aktör içi bileşenler), **469 benzersiz mesh**.
- **Nanite:** benzersiz meshlerin **295 / 469'u** Nanite açık (haritadaki bileşen başına oran hesaplanmadı).
- **Instancing:** yalnızca **2 ISM bileşeni, toplam 1151 instance** (`DuvarBoru` 825 boru parçası, `DuvarSupurgelikSilme` 326 plint). Bunun dışında tekrarlayan mesh'ler **ayrı aktörler** (instanced değil): `Cube` ×127, `Cylinder` ×83, `Sphere` ×82, `industrial_wall_lamp_1k` ×66, `Plane` ×49, `SM_Key_02` ×48, `SM_DoorFrame` ×41, `Door` ×41. Yani temel şekiller (Cube/Cylinder/Sphere/Plane ≈ 340 bileşen) harita geometrisinin önemli kısmı; duvarlar `Boolean_*`/`Wall_*`/`Cube*` ince kutu ve boolean mesh'lerden oluşuyor (ince eksen ≤ ~30 cm, düz yüzey).
- **Aktör sınıfları (ilk 15):** StaticMeshActor 1595, TargetPoint 479, DecalActor 300, PointLight 133, bm_key 48, bp_kapı 41, LocalFogVolume 34, SkeletalMeshActor 30, Bp_Kasa 22, neckale 22, CameraActor 11, BP_Not 8, AmbientSound 5, ExponentialHeightFog 2, Emitter 2 (Cascade; içerikleri **bulunamadı**).
- **Decal: 300 DecalActor.** En çok: `MI_Duvar_Leke` 64 + `MI_Duvar_Catlak` 34 (14.11'de eklendi, duvar leke/çatlak), `MI_Kir_Leke` 24, `MI_Kir_Leke2` 18, `MI_Kir_Sizinti` 16, `MI_Kir_Kuf` 14, `MI_Kan_Sicrama_3` 14, `MI_Kir_KuflLeke` 12, `MI_Kan_Sicrama_2` 10, `MI_Kan_Surukleme_4` 8… (kir, küf, kan, sızıntı kullanımı var). Önceki notlara göre decal'ların çoğu **sahnede görsel doğrulanmadı**.
- **Dekor durumu** (`DEKOR_KONTROL_LISTESI.md` *yönergedir, uygulama durumu değildir*; durum harita etiketlerinden sayıldı):

| Oda | Dekor aktör sayısı (etiket/klasör) | Not |
|---|---|---|
| Salon | ~182 (`Dekor_Salon_*`, `Oda_Dekor/Salon`) + `Salon_*` 8 | Dolu |
| Kütüphane | ~68 | Dolu |
| Ofis | ~50 + `Dk_Ofis` 36 | Dolu |
| Depo | ~41 + `Depo_*` 7 | Dolu |
| Yatak | ~38 | Dolu |
| Çocuk | ~18 | Az–orta |
| Tapınak | `Tapinak_*` 93 + `Dekor_Tapinak` 12–14 + mum ışıkları 24 | Dolu |
| Mutfak | `Dk_Mut_*` ~150 (`Dekor_Mutfak` yalnızca 2) | Dolu (farklı önek) |
| Güvenlik odası | `Gv_*` 332 (+K2 ikizleri) | Çok dolu |
| Lavabo | `Dekor_Lavabo` 2 | **Neredeyse boş** |
| Hol / koridor / merdiven | ayrı dekor grubu **bulunamadı** (yalnızca halı, boru, aplik, plint, decal) | **Boş görünüyor** (editörde bakılmalı) |

  Oda sınırları ile etiket eşleşmesi doğrulanmadı.

---

## 5) Post-process ve atmosfer

### 5.1 Haritadaki tek `PostProcessVolume` (unbound, öncelik 0, ağırlık 1)
| Ayar | Değer | Override |
|---|---|---|
| DynamicGlobalIlluminationMethod | **Lumen** | **açık** |
| ReflectionMethod | Lumen | kapalı |
| AutoExposure Method | Histogram | kapalı |
| AutoExposure Bias | **1.2** | açık |
| AutoExposure Min / Max Brightness | **0.5 / 0.5** (sabit pozlama) | açık |
| Speed Up / Down | 2.5 / 1.5 | açık |
| Bloom Intensity / Threshold | 0.04 / 6.0 | açık |
| Ambient Occlusion Intensity / Radius | 0.65 / 110 | açık |
| Color Saturation | **0.42** (RGB) | açık |
| Color Contrast | 1.05 | açık |
| Color Gain | (0.95, 1.00, 0.94) | açık |
| Film Toe / Black Clip | 0.48 / 0.0 | açık |
| Film Slope / Shoulder / White Clip | 0.88 / 0.26 / 0.04 | kapalı |
| Vignette | 0.40 | açık |
| Film Grain | 0.35 | açık |
| Scene Fringe (kromatik sapma) | 0.5 | açık |
| Motion Blur | 0.10 | açık |
| Lens Flare | 0.0 | açık |
| Lumen Final Gather Quality | 3.0 | açık |
| Lumen Scene Lighting / Detail / Reflection Quality | 1.0 / 1.0 / 1.0 | kapalı |
| SSR Intensity / Quality | 100 / 70 | açık |
| Depth of Field | kullanılmıyor (odak mesafesi override kapalı) | — |
| **Blendables (sırayla)** | `M_PP_Kontur` (etkileşim konturu), `MI_PP_SisYesil` (derinlik/ışın-yürütme sis), `MI_PP_GeceGorusu` (gece görüşü/monokrom-sepya) | |

- `MI_PP_GeceGorusu` anlık değerleri: `Desat=0.84`, `Blend=1.0`, `RedKoru=0.95`, `Grain=0.035`, `VigGuc=0.7` (okunan; bu rapor değiştirmedi). Yani görüntüye **sürekli uygulanan bir renk-dönüşüm blendable'ı** var (Blend=1.0). Parametre anlamları proje notlarından: yüksek `Desat` ve split-tone sepya/parşömen tonu.
- Bu volume'daki doygunluk/grain/vinyet/kromatik değerleri, oyunda **kamera PP'si (DefaultGame.ini 1.4 / MahzenGoruntu) tarafından ezilir** (0.65 / 0.15 / 0.4 / 0.15). Hangisinin sahnede etkin olduğu editörde "Post Process Debug"/oyunda görüntü ile **doğrulanmalı**.
- **Volumetrik sis:** `ExponentialHeightFog2` açık (grid 16 px, 32 dilim — ini). **Local fog volume 34**. Ayrıca `MI_PP_SisYesil` ekran-uzayı sis (ayrıca raymarch'lı; parametre `Maks` proje notlarında bir ara 0'a çekilmişti; şu anki değer bu raporda okunmadı → **bulunamadı**).
- **Toz/parçacık:** 2 `Emitter` (Cascade) aktörü; içerik/etkiler **bulunamadı**. Niagara aktörü yok. Kod tarafında toz/parçacık sistemi **bulunamadı**.
- **Hareket bulanıklığı:** 0.10, **bloom** düşük (0.04, eşik 6.0 → pratikte yok), **DOF yok**.

---

## 6) Performans bağlamı (ölçüm yok)

- Gölge atan nokta ışığı (haritada): **31** (26 Movable + 5 Stationary); fener ana spot'u (oyuncuda) +1. Çalışma zamanında `IsikButcesi` en fazla **4** hareketli ışığa gölge bırakır (10 odadan komşu odalar dışındakiler kapatılır).
- Işık sayısı: nokta 133 + rect 2 + 1 directional + 1 skylight; çoğu Movable gölgesiz (76) — hepsi dinamik ışık maliyeti taşır.
- Malzeme maliyeti (statik analiz): duvar `M_Duvar_KagitLambri` 435 PS komutu / 12 örnekleyici (139 slot, geniş ekran alanı); zemin `M_ACG_WorldZk2` ~416 PS komutu (parallax). Cam `industrial_wall_lamp_glass` (66 adet) `M_Transmission` 2751 komut / 10 örnekleyici.
- Ekran-uzayı post: 3 blendable (kontur + raymarch sis + gece görüşü) + Lumen (GI override) + VSM (çalışma ağacında açık) + Lumen yansıma.
- Draw call kaynakları: 1595 ayrı StaticMeshActor (instanced değil), 300 decal, 133 ışık, 34 local fog volume. **Gerçek draw call/GPU süresi ölçülmedi** → `stat unit`, `stat gpu`, `ProfileGPU` ile ölçülmeli.
- Bilinen geçmiş: 28.10'da 45 gölgeli nokta ışığı (cubemap) ile **D3D12 "Out of video memory"** çökmesi; 14.11'de VSM + Lumen yansıma + 66 gölgeli aplik ışığı birlikte açılınca editör **D3D12Util.cpp:1015** ile çöktü (22 gölgeli ışıkla kararlı çalıştı).

---

## 7) ÖZET (görsel olarak en zayıf 5 nokta + bulunamayanlar)

1. **Gölge/ışık yetersizliği → düz, "sızan" ışık.** Haritada nokta ışıklarının **102 / 133'ü gölgesiz**; DirectionalLight gölgesiz; çalışma zamanında `IsikButcesi.Maks=4` en fazla 4 hareketli ışığa gölge bırakıyor + oda elemesi. `HEAD`'de VSM kapalıydı (`r.Shadow.Virtual.Enable=0`, yorum: "iGPU/dizüstü maliyeti"); çalışma ağacında 14.11'de açıldı. Kanıt: 2.1, 2.2, 1.1.
2. **GI/yansıma durumu belirsiz ve çelişkili.** ini `DynamicGlobalIlluminationMethod=0`, PostProcessVolume `GI=Lumen` override açık, kod "varsayılan Standart = Lumen kapalı" varsayıyor (`mahzen.IsikKalitesi=0`); yansıma `HEAD`'de SSR(2), çalışma ağacında Lumen(1) ama volume'da override kapalı. Oyunda hangisinin etkin olduğu **doğrulanmadı**. Kanıt: 1.1, 1.2, 2.1, 5.1. SkyLight 0.15, stationary — baked veri var mı bilinmiyor.
3. **Güçlü, sürekli renk/post katmanı + sabit pozlama.** Doygunluk 0.42 (volume) / 0.65 (kamera PP), `MI_PP_GeceGorusu` `Blend=1.0` (`Desat 0.84`), film grain 0.35 + kromatik 0.5 (volume) veya 0.15/0.15 (kamera), vinyet 0.4, pozlama Min=Max=0.5 (sabit, adaptasyon yok), bloom neredeyse yok (0.04/eşik 6). Kanıt: 5.1, 1.4.
4. **Malzeme/doku kapsamı ve tekdüzelik.** 139 duvar slotu **tek** ana malzemede (aynı bölgesel varyasyon her yerde); zemin/tavan 10 MI'lık tek seri (14.11'de beton/taş); kapı (41) ve kasa (41) tek BaseColor'lu malzemeyi paylaşıyor ve normal/roughness/AO görünmüyor (sezgisel); mühür (164 slot) dokusuz; toplam slotların ~%27'sinde normal ipucu yok; Height/displacement yalnızca 14 malzemede; vertex paint yok. Kanıt: 3.1–3.3.
5. **Geometri/dekor monotonluğu.** Duvarlar ince kutu/boolean düz yüzeyler; temel şekiller (Cube/Cylinder/Sphere/Plane ≈ 340 bileşen) ve birebir tekrarlayan aktörler (kapı ×41, kapı kasası ×41, anahtar ×48, aplik ×66) **instanced değil**; hol/koridor/merdiven için dekor grubu yok, Lavabo neredeyse boş; 300 decal'ın çoğu görsel olarak doğrulanmamış (kir/kan/küf/çatlak). Kanıt: 4.

### Bulunamayan / editörde elle bakılması gereken
- Oyun içi (PIE/paketli) görüntüde etkin GI ve yansıma yöntemi, AA yöntemi (TSR?), `r.ScreenPercentage`, VSM'nin paketli oyundaki durumu (`stat unit`, `stat gpu`, `r.Lumen*`, ShowFlag).
- Lightmass/baked aydınlatma verisi (Stationary ışıklar için build edilmiş mi), mesh lightmap çözünürlükleri.
- Malzemelerde Roughness'in sabit mi doku mu olduğu; tiling değerleri; macro-variation (duvar/zemin dışındakiler); `M_Frame`/`Door_Door_BaseColor_Mat`/`M_Ahsap_Merdiven` grafiklerinin gerçek doku kullanımı (normal/rough kanalları ORM'de olabilir).
- `MI_PP_SisYesil` şu anki `Yogunluk/Maks` değerleri; `ExponentialHeightFog` inscattering rengi.
- 2 `Emitter` aktörünün içeriği; toz/parçacık efektinin varlığı.
- Dekor: oda sınırlarının etiketlerle gerçek eşleşmesi; hol/koridor/merdiven için dekor olup olmadığı.
- Paketlenmiş oyunun `GameUserSettings` / ölçek kalite grupları; paketli `IsikKalitesi` varsayılanı.
- Gerçek performans: FPS, GPU süresi, VRAM, draw call (hiç ölçülmedi).
- `DefaultGame.ini` fener sıcaklığı: yorum 5000 K, değer 6500 K — niyet doğrulanmalı.
