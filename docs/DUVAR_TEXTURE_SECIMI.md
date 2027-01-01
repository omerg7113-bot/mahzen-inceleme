# Duvar dokusu seçimi (21.11.2026)

**Kazanan: Poly Haven `castle_wall_varriation` (CC0)**, `M_Mahzen_Duvar`'a ORH paketli PBR olarak uygulandı (Tas_A + Tas_B MI'ları).
Ölçüm: PIE, `HighResShot 1280x720`, 6 sabit nokta/seri (`tur.AB_NOKTALAR`: hol duvarı, yakın çekim, doğu koridor, duvar-zemin, oda, tavan-duvar). Parlaklık = ffmpeg `signalstats` YAVG; patlama = luma>245 oranı; netlik = **|Laplacian| ortalaması** (ffmpeg `convolution`, ×8, 0-255; varyans DEĞİL, bir vekil ölçüt). Görüntüler: `docs/ekran/`.

## 1. Teşhis
- **Aktif materyal:** `M_Mahzen_Duvar` (tek Custom HLSL düğümü; `M_Duvar_KagitLambri` değil). Duvar aktörleri: **161**, bunların **156'sı `MI_Mahzen_Duvar_Tas_A`**, 2 Tas_B, 2 Tugla_A, 1 Tugla_B (önceki tur sayımı).
- **Eski dokular:** ambientCG `StoneBrick001` (TC/TN/TR/TH ayrı 4 doku, 2048²), `Tile=200 cm` → **10.24 texel/cm**; AO dokusu yok (AO derzden türetiliyordu). Normal ve roughness vardı.
- **Eski albedo histogramı: ölçülmedi** (eski dokunun albedo'sunu analiz etmedim). Yeni setlerin albedo YLOW/YHIGH (10-90. yüzdelik): Slates 79/177, Variation 90/177, Brick07 55/130; hepsinde YMIN-YMAX tüm aralıkta (taş çeşitliliği). Pişmiş gölge **görsel olarak yok** (Poly Haven albedo'su işlenmemiş), sayısal test yapmadım.
- Koridor/oda/dış yüzey ayrımı: **sayılmadı**; kasıtlı olarak tüm duvarlar aynı MI (kullanıcının "tek doku" isteği).

## 2. Adaylar (hepsi CC0, 2K JPG)
| Rol | UE adı | Poly Haven | Boyut | URL |
|---|---|---|---|---|
| Kazanan | `CastleWallVar` | castle_wall_varriation | 2.0 m | https://polyhaven.com/a/castle_wall_varriation |
| İkincil | `CastleWallSlates` | castle_wall_slates | 2.5 m | https://polyhaven.com/a/castle_wall_slates |
| Yedek (elendi) | `CastleBrick07` | castle_brick_07 | 2.5 m | https://polyhaven.com/a/castle_brick_07 |
Lisans: Poly Haven CC0. Kaynak: API `https://api.polyhaven.com/files/<id>`. ambientCG kullanılmadı (ağ vardı). Quixel/Fab kullanılmadı. Not: `castle_brick_07` kırmızı tuğla; başlangıçta "ana" seçmiştim, görüntüde palete uymadığını görüp role yedeğe indirdim.
İndirme/paketleme/aktarma: `Tools/mahzen_master/mz_texture_indir.py` (editör dışı: indirme + ORH; editörde: ertelenmiş aktarım).

## 3. İçe aktarma ayarları
`/Game/Mahzen/DuvarTex/<Set>/T_Mahzen_Duvar_<Set>_{BC,N,ORH}` (doğrulandı, editörden okundu):
| Doku | Boyut | sRGB | Sıkıştırma | Grup | VT |
|---|---|---|---|---|---|
| BC | 2048² | açık | TC_Default | World | kapalı |
| N | 2048² | kapalı | TC_NormalMap (BC5) | World | kapalı |
| ORH (R=AO, G=Roughness, B=Height) | 2048² | kapalı | TC_Masks | World | kapalı |
- **ORH kanal doğrulaması:** kaynak ortalamaları AO 147, Rough 223, Disp 217.8 ↔ paket R/G/B = 147/223/217.8 (doğru). İlk denemede R/G ters çıktı (ffmpeg `mergeplanes` eşleme değeri), düzeltildi.
- **Normal yönü:** Poly Haven `nor_gl` (OpenGL); mevcut HLSL `tn.y=-tn.y` ile çeviriyor, kullanılan yöntem korundu. Kabartının doğru yöne bakıp bakmadığını gözle **kesin doğrulayamadım** (yakın çekimlerde tutarsız aydınlanma fark etmedim).
- Editör içinde doku aktarımı bir kez **editörü çökertti**; çözüm: 3. slate tikine erteleme (betikte). Çökme öncesi indirme dosyaları duruyordu.

## 4. Materyal (`M_Mahzen_Duvar`, yerinde yama; yedek `M_Mahzen_Duvar_pbr_yedek_21_11`)
`Tools/mahzen_master/mz_duvar_pbr.py`. Mevcut parametreler korundu; yeni parametrelerin varsayılanları eski görünümü verir.
| Parametre | Varsayılan | Kazanan MI | Ne yapar |
|---|---|---|---|
| OrhModu | 0 | 1 | TR dokusunu ORH olarak okur (rough=G, height=B, AO=R) |
| DoygunlukOlcegi | 1 | 0.65 | albedo doygunluğunu düşürür |
| SogukKayma | 0 | 0.35 | hafif soğuk-gri ton |
| AntiTiling | 0 | 0.6 | 45° döndürülmüş, 0.61 ölçekli 2. albedo örneği, düşük frekanslı maskeyle |
| AoGuc | 1 | 1 | AO yalnız `Nrm.a` (ambient/indirekt) çıkışında; albedoya pişirilmez |
| RoughMin | 0.05 | 0.25 | roughness alt sınırı (fener patlamasın) |
| DerzKoyu | 0.18 | 0.45 | derz koyulaşması |
| NormalGuc | (vardı, kullanılmıyordu) | 1.0 | normal şiddeti, artık HLSL'de |
| Tile / DerzEsik | – | 200 cm / 0.695 | 2048/200 = **10.24 texel/cm** (eski ile aynı); DerzEsik yükseklik haritasının ~22. yüzdeliğinden |
| Parlaklik | – | **0.40** | ölçümle kalibre (bkz. 5) |
Makro renk (±12%), nem bandı, tuz, yosun, su izi, derz maskesi, yerçekimi bandı zaten materyaldeydi (önceki turlar). **Shader: 412 komut, 8 sampler** (önceden 385/8). POM/Nanite displacement **yok**. Derz hâlâ taştan *açık* (krem harç dokusu); `DerzKoyu` koyulaştırıyor ama harç dokusunun kendisi açık, tam "koyu derz" olmadı.

## 5. A/B sonuçları
**A) Aynı başlangıç parametreleriyle (Parlaklik: baz 1.25 / adaylar 1.10, Brick 1.40; aday parlaklığı eşitlenmeden):**
| Aday | Ort. parlaklık | Patlama | |Lap| | Kare süresi (ms, gürültülü*) |
|---|---|---|---|---|
| Baz (StoneBrick001) | 36.9 | %0.32 | 47.4 | 62.9 |
| Slates | 59.6 | %1.16 | 56.2 | 61.1 |
| Variation | 62.1 | %1.12 | 55.9 | 20.4 |
| Brick07 | 49.3 | %0.49 | 59.4 | 21.3 |
**B) Parlaklık dengelendikten sonra (kararlı durum):**
| Durum | Ort. parlaklık | Patlama | |Lap| | Kare süresi (ms) |
|---|---|---|---|---|
| Baz (Base2) | **36.3** | %0.30 | **48.2** | 27.7 |
| **Kazanan** Variation @0.40 (Fin3) | **38.7** | %0.33 | **47.8** | **23.7** |
(Ara adımlar: Variation @0.60 → 46.5 / %0.43 / 51.6; @0.40 → 38.7 / %0.33 / 47.7.)
*İlk iki geçişte kare süresi yüksek: yeni shader/doku derleniyor ve akıyordu; son iki geçiş (Base2/Fin3) kararlı durumdur. **Bu `stat unit` değil**: editör PIE'de ardışık tick dt ortalaması (CPU+GPU+editör yükü), ekran görüntüsü kareleri hariç. 16 ms hedefine **ulaşılamadı** (baz da 27.7 ms), ama kazanan bazın altında/eşit.

**Puan tablosu** (1-5; *işaretliler ölçülmüş, diğerleri gözle/öznel*):
| Kalem | Baz | Slates | **Variation** | Brick07 |
|---|---|---|---|---|
| Netlik (|Lap|, aynı parlaklıkta) | 3 | 4* | 4* | 4* |
| Tekrar görünürlüğü (gözle) | 2 | 3 | 4 | 3 |
| Renk doğallığı / palete uyum (gözle) | 3 | 4 | 4 | 1 (kırmızı) |
| Performans (kare süresi, kararlı durum) | 3* | ölçülmedi | 4* | ölçülmedi |
| **Toplam** | 11 | 11+ | **16** | 8+ |
**Seçim gerekçesi:** Variation ve Slates ölçülebilir netlikte eşit; Variation daha büyük/çeşitli bloklar, daha az tekrar ve palete uyan gri-kahve tonlarla öne çıktı. Brick07 kırmızı ve doygun olduğu için elendi. **Parlaklığı eşitleyince netlik (|Lap|) eskiden iyileşmedi (47.8 ↔ 48.2)**; kazanç ölçülemedi, görsel kabartı/renk çeşitliliği ve tekrar kırma gözle belirgin ama sayıyla doğrulanmadı. Fener açısı değişince kabartının değişmesi **test edilmedi**.
Görüntüler: `docs/ekran/duvar_once_sonra.jpg` (üst sıra baz, alt sıra kazanan), `docs/ekran/duvar_adaylar_4x3_parlak.jpg` (4 aday, eşitlenmemiş parlaklık).

## 6. Hedefler
- Parlaklık 25-35: **Tutmadı** (38.7; baz da 36.3).
- Patlama < %2: **Tuttu** (%0.33; yakın çekim noktasında %1.6).
- Kare süresi < 16 ms: **Tutmadı/ölçülemedi** (editör PIE 23.7 ms; `stat unit` alınamadı).
- Texel yoğunluğu ≥ 10: **Tuttu** (10.24).
- Sampler ≤ 12: **Tuttu** (8).

## 7. Ölçülemeyenler / riskler
- Eski albedo histogramı, `stat unit`, Laplacian varyansı (yerine |Lap| vekili), normal yön doğrulaması, fener açısı kabartı testi.
- Tugla_A/B ve SivaTugla MI'ları eski dokuda bırakıldı (3-4 aktör; farklı doku isteği).
- Editörde iki `UnrealEditor` süreci açıktı (biri kullanıcınındı); aynı varlıkları iki süreç yazarsa çakışma riski.
- Aktarım çökmesi nedeniyle bir kez editör yeniden açıldı.

## 8. Geri alma
1. Eski dokulara dönüş: `exec` ile `mz_duvar_pbr.py` yükle, `geri()` çağır (kaynak: `Backup/duvar_texture_20261121/mi_eski.json`; MI dokuları + değerleri eskiye döner, yeni parametreler varsayılana çekilir).
2. Malzeme kodu: `M_Mahzen_Duvar_pbr_yedek_21_11` (önceki yamalı hâl) veya `M_Mahzen_Duvar_yedek_21_11` (daha önceki).
3. MI/ini dosya yedekleri: `Backup/duvar_texture_20261121/` (git dışı; DefaultEngine kopyası dahil, **token commit'e girmez**).
4. Yeni dokuları silmek: `/Game/Mahzen/DuvarTex` klasörünü sil.

## 9. Git
Push yok. Commit'ler yerel `feature/bebek-cursed` dalında. Takipsiz `Tools/*` betikleri bu commit'e dahil edildi (içinde SecurityToken yok; `Content/` ve `Backup/` girmedi).
