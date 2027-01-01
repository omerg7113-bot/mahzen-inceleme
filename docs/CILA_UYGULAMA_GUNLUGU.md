# Cila Adım 3 uygulama günlüğü

Her madde: ne değişti, yedek nerede, nasıl geri alınır. Yedekler proje **dışında**: `C:\Users\KULLANICI\Documents\Unreal Projects\anaoyun_yedek_cila\`.
Geri yükleme her zaman **editör kapalıyken** dosyayı `Content\...` üzerine kopyalamakla yapılır.

## Madde 1 — Fener SpotLight (08.11.2026)
- Yedek: `anaoyun_yedek_cila\01_fener_08112026\Content\FirstPerson\Blueprints\BP_FirstPersonCharacter.uasset` (+ `FirstPersonMap.umap`, bu maddede değiştirilmedi). SHA-256 orijinalle aynı doğrulandı.
- Değişen (`BP_FirstPersonCharacter` → `QuantumSpotLight`, MCP `set_component_property`, derlendi, kaydedildi):

| Özellik | Eski | Yeni |
|---|---|---|
| Source Radius | 3.0 | **8.0** |
| Soft Source Radius | 3.0 | **6.0** |

- **Bilerek değişmeyen** (13.10 onaylı hal): Intensity 20000, Inner/Outer Cone 30/60, IES `NarrowComplex_IES`, Attenuation 2600, 5200 K, volumetric scattering 0.8, specular 0, shadow res 0.75.
- Geri alma: elle 8→3, 6→3 yazmak yeter (başka bir şey değişmedi).
- Oyunda test: **TEST BEKLİYOR** (aynı duvara/aynı mesafeden önce-sonra kare).

---
# Toplu C++ derlemesi (08.11, onay: "hepsini yap") — YAZILDI, DERLEME BEKLİYOR (editör açıkken derlenmez)

Tek derlemede dört iş. Hiçbir `Server/Client/NetMulticast` fonksiyonu eklenmedi; **tek replike değişken** co-op planındaki `HayaletGecis`.

## Madde 2 — Kapı ipucu: C++ yardımcı
- `UEtkilesimSunucu::EtkilesimGorusKonisindeMi(DunyaBaglami, Hedef, Derece=40)` — `static BlueprintPure`, düğme adı **"Etkilesim Gorus Konisinde Mi"**.
  `OlayCagir`'daki sunucu-öncesi görüş denetiminin birebir aynısı (yerel oyuncu; gözden bakış yönüne en yakın sınır-kutusu noktası, cos(Derece)).
  `OlayCagir`'a dokunulmadı. Replikasyon/RPC yok.
- **Senin yapacağın (derlemeden sonra):** `docs/CILA_MADDE2_ETKILESIM_IPUCU.md` §3 (BPC_EtkilesimVurgu'da AND + tek düğüm). Test §4.

## DusukPil — pil göstergesi biçim ipucu
- `UFenerPiliWidget`: `DusukPil(bool bDusuk)` (`BlueprintImplementableEvent`, düğme adı **"Düşük Pil"**) ve `DusukPilEsigi` (0.15, düzenlenebilir).
  `Guncelle` içinde **yalnız durum değişince** (eşiğin altına inince `true`, üstüne çıkınca `false`) tek çağrı. Replikasyon/RPC yok.
- **Senin yapacağın (editör, `WBP_FenerPili`):**
  1. `WBP_FenerPili` aç → sağ üstte **Animations** paneli → **+ Animation** → ad `DusukPilYanip`.
  2. Animasyonda `PilKok` (veya `PilCubugu`) seç → **Add Track → Render Opacity** → 0 sn = 1.0, 0.4 sn = 0.25, 0.8 sn = 1.0 anahtarları ekle. Animasyonun **Loop** modunu (oynatırken) kullanacağız.
  3. Renk körlüğü için biçim ipucu: `PilYazisi` yanına küçük bir `TextBlock` (ad `Uyari`, metin `!`, başlangıçta **Visibility = Collapsed**).
  4. **Graph** → sağ tık → **Event Düşük Pil** (override) → `Branch(bDusuk)`:
     - True: `Play Animation (DusukPilYanip, Num Loops = 0)` → `Set Visibility(Uyari, Visible)`.
     - False: `Stop Animation(DusukPilYanip)` → `Set Render Opacity(PilKok, 1.0)` → `Set Visibility(Uyari, Collapsed)`.
  5. Compile + Save. Test: `mahzen.PilAyarla 10` → pil yanıp söner ve `!` çıkar; `mahzen.PilAyarla 100` → durur.

## Madde 5 — `mahzen.FragmanModu` (yalnız non-shipping)
- Yeni `MahzenFragman.h/.cpp`: `UMahzenFragman` (WorldSubsystem + çekirdek ticker; Shipping'de alt sistem yaratılmaz, komut yok) ve `MahzenFragmanAktif()`.
- `mahzen.FragmanModu 1`: HUD gizli (pil, "Q Aç" ipucu; `UZorlukHudGizleyici` kalıbı), mod başlığı gösterilmez (`ModAtmosferi` bayrağı okur, 1 satır),
  Agresif kamera titremesi kapalı (`ModAtmosferi`, 1 satır), CVar'lar: `mahzen.Pozlama 1`, `JsSarsintiCarpani 0`, `FenerPilTitreme 0`, `FenerKizTitreme 0`, `MikAlgila 0`, `JumpscareDongu 0`, `DebugMetin 0`.
  **Jumpscare flaşları bilerek açık** (`FlasAzalt` dokunulmadı). `0`: eski değerler geri yüklenir.
- Not: CVar'lar konsol önceliğiyle yazılır; Fragman kullanıldıktan sonra o oturumda ayarlar menüsü slider'ları bu CVar'ları değiştiremeyebilir (test aracı, yeniden başlat).
- Test: `mahzen.FragmanModu 1` → HUD yok, "AGRESİF MODU" başlığı yok, kamera titremesi yok, `Pozlama` 1; `0` → hepsi geri. Log: `Fragman: ACIK / KAPALI`.

## Co-op hayalet solması (Seçenek A, `docs/COOP_HAYALET_SOLMA_PLANI.md`)
- `FHayaletGecis { bHayalet, BaslangicZamani (sunucu saati), BaslangicGorunurluk, Sure }` — **replike, RepNotify** (`HayaletGecis` + `OnRep_HayaletGecis`, `GetLifetimeReplicatedProps` yeni override'ı).
- Sunucu mod değişimini algılayınca yapıyı yazar (süre `mahzen.HayaletSoluklasmaSn`'den, **sunucudan gelir**); **her makine** görünürlüğü `HayaletGecisGorunurluk()` ile yerel hesaplar (kare başına ağ trafiği yok).
  Materyal fade'i (yerel) ve `bHidden` (motor replike eder, yalnız sunucu yazar) aynı mantıkla.
- Sunucu yetkili kalır: ölüm koşulu `HayaletGorunurluk < 0.7` → false.
- **Plana göre fark:** yok. (Süre yapıda, +1 float; plandaki öneri.)
- Test (senin, test turundan sonra): `docs/COOP_HAYALET_SOLMA_PLANI.md` §6 (iki oyunculu PIE, Listen Server). **Doğrulanmalı:** kız aktörünün `Replicates` açık olması (kız BP → Class Defaults → Replication), yoksa istemcide hiçbir şey olmaz.

---
# Madde 3 — Scare submix + limiter (08.11.2026) — YARIM: senin 2 adımın bekliyor

**Yedek:** `anaoyun_yedek_cila\03_scare_submix_08112026\Content\Audio\Jumpscare\*` (23 JS_ SoundWave) + `Content\Mahzen\Audio\*` (SC_Ana, SC_Arayuz, SC_Efekt, SC_Muzik, SMix_Mahzen). Geri yükleme talimatı klasörde `GERI_YUKLEME.txt`.

## Yapılan (MCP, kaydedildi)
| Varlık | İşlem |
|---|---|
| `/Game/Mahzen/Audio/SC_Scare` (YENİ Sound Class) | Parent = `SC_Ana` (SC_Ana'nın `Child Classes`'ına eklendi), **Volume 0.6** (≈ −4,4 dB; başlangıç, ölçümle ayarlanacak), **Default Submix = `Sub_Scare`**. Not: `SC_Efekt`'in altına koymadım; Efekt ses kaydırıcısı scare'i değiştirmesin (jumpscare ses seviyesi ayrı ayarla yapılıyor: `mahzen.JsSesSeviyesi`). |
| `/Game/Mahzen/Audio/Sub_Scare` (YENİ Submix) | Oluşturuldu. **Parent Submix Python'dan yazılamıyor (salt okunur)** → senin adımın (aşağıda). |
| `JS_*` (23 SoundWave) | Hepsine `Sound Class = SC_Scare` atandı (öncesinde sınıfsızdı). Başka hiçbir özelliğe dokunulmadı. |

**Etki (şu an):** Scare sesleri `SC_Scare` ile ~−4,4 dB kısıldı. Limiter/compressor **henüz yok** (efekt preset'leri bekliyor).

## Senin yapacağın 2 adım (editör)
**Adım 1 — Efekt preset'lerini oluştur** (Python bu varlık türünü yaratamıyor):
1. İçerik Tarayıcı → `Content/Mahzen/Audio` → boş alana sağ tık → **Audio → Effects → Submix Effect Preset**.
2. Açılan listeden **Dynamics Processor** (Submix Effect Dynamics Processor Preset) seç → adı **`SubmixFx_ScareKompresor`**.
3. Aynısını bir kez daha → adı **`SubmixFx_ScareLimiter`**. (İkisi de boş kalsın, **ayarlarını ben yazacağım**.)

**Adım 2 — `Sub_Scare` ana submix'e bağlı mı kontrol et:**
1. `Sub_Scare`'i çift tıkla (Submix editörü açılır).
2. Details'te **Parent Submix** `MasterSubmixDefault` yazıyor mu? Yazmıyorsa/boşsa: submix grafiğinde `Sub_Scare` düğümünün çıkışını **`MasterSubmixDefault`** düğümüne bağla (veya `Parent Submix` kutusundan seç). **Doğrulanmalı:** bu alan bazen salt-okunur görünür; grafik bağlantısı kesin yöntem.
3. Kaydet.

Bitince bana "preset'leri oluşturdum" yaz; ben ayarları yazıp zinciri bağlayacağım:
- Sıra: `SubmixFx_ScareKompresor` → `SubmixFx_ScareLimiter` (Sub_Scare `Submix Effect Chain`).
- Kompresör: Compressor, Ratio 3:1, Threshold −12 dB, Knee 6 dB, Attack 10 ms, Release 120 ms, Look-ahead 0.
- Limiter: Limiter, Threshold −3 dB, Attack 1 ms, Release 100 ms, Look-ahead 5 ms, Peak mode: Peak.
  (Threshold birimi dB; **doğrulanmalı**: Details'te gösterilen alan adları/aralıkları.)

## Ölçüm (limiter bağlandıktan sonra, senin kaydınla)
1. PIE'de `mahzen.JumpscareDongu 1`, `mahzen.JumpscareDonguAra 5`, 60 sn ekran kaydı (ses dâhil). Bitince `mahzen.JumpscareDongu 0`.
2. Kaydı bana ver; ben ffmpeg `ebur128` ile aynı yöntemle ölçerim. **Hedef:** scare momentary ≈ −12 ±2 LUFS (eskiden ≈ −7), örnek tepe ≤ −2 dBFS.
3. Fazla kısıksa `SC_Scare` Volume'ü 0.6 → 0.75; hâlâ yüksekse 0.45.

## Bilinen sınırlar / riskler
- **Master'da limiter YOK** (motorun `MasterSubmixDefault`'una dokunmadım; proje ayarındaki master submix değişimi `DefaultEngine.ini` ister, ayrı karar). Scare tepeleri `Sub_Scare` limiter'ıyla sınırlanır; ambiyans+scare toplamının master tepesi küçük sapabilir.
- Limiter look-ahead (5 ms) flaş+vuruş eşzamanını kaydırabilir: kulakla test, sorun olursa look-ahead 0.
- `Sub_Scare` ana submix'e bağlı değilse scare sesleri **sessiz kalır** (en olası hata). Test: scare'de ses yoksa önce Adım 2'ye bak.
- Geri alma: yedek klasöründeki 23 JS_ SoundWave + SC_Ana'yı geri kopyala, `SC_Scare` / `Sub_Scare` / presetleri sil.

## Madde 3 — devam (08.11, preset'ler geldi)
- Yapıldı (MCP): `SubmixFx_ScareKompresor` = Compressor, eşik −12 dB, oran 3:1, knee 6 dB, attack 10 ms, release 120 ms, look-ahead 0; `SubmixFx_ScareLimiter` = Limiter, eşik −3 dB, oran 20, attack 1 ms, release 100 ms, look-ahead 5 ms; `Sub_Scare` zinciri = [Kompresör, Limiter]. Hepsi kaydedildi.
- **SORUN:** `Sub_Scare`'in Parent'ı motorun ana submix'i değil, projede yeni oluşan `/Game/Mahzen/Audio/MasterSubmixDefault` (ebeveynsiz boş kopya). Ses motorun gerçek master'ına gitmeyebilir. Çözüm (senin adımın, Türkçe arayüzde): Sub_Scare → Ayrıntılar → Parent Submix (Üst Submix) kutusundan **motor içeriğindeki** `MasterSubmixDefault`'u seç (dropdown'daki filtre/dişli → "Engine içeriğini göster"), sonra projedeki kopyayı sil.

## Madde 3 — ölçüm sonucu (08.11, kayıt `Ekran Kaydı 2026-11-08 104959.mp4`, 69,7 sn, `mahzen.JumpscareDongu 1`)
- Parent sorunu: `Sub_Scare` bağsız bırakıldı (kopya silinmedi, zararsız); **kulakla test: sesler geliyor** (bağsız submix ana çıkışa ulaşıyor).
- **Momentary ses seviyesi, 6 scare:** −11,6 / −11,6 / −11,9 / −11,9 / −12,8 / −13,1 LUFS (eskiden −6,7…−7,4) → **hedef (≈ −12 ±2) tuttu**. Entegre −18,0 LUFS (eskiden −14,1).
- **Örnek tepe:** en yüksek −0,2 dBFS (t=27,5 ve 40,5 sn, scare vuruşundan ~0,5 sn önce); 140 pencerenin 5'i −2 dBFS üstünde. Limiter eşiği −3 dB olduğu hâlde tepe geçiyor → büyük ihtimalle scare öncesi **`Halusinasyon_Ugultu`** (kaynağı +0,9 dBTP, `SC_Scare`'de DEĞİL) ya da kayıttaki AAC aşımı. **Kanıtlanmadı.**
- Bekleyen (kullanıcı "sonra yapalım" dedi): `Halusinasyon_Ugultu`'nu `SC_Scare`'e almak. Denendi, **geri alındı** (sınıf = None, yedek `03_scare_submix_08112026\Content\Audio\Uretilen\`; dosya baytları farklı çünkü yeniden kaydedildi, içerik aynı).
