# AA'ya yakın çila: hatalar, ortam ışığı, ölçüm (21.11.2026)

**Sonuç (dürüst özet):** Önem sırasının A (hatalar) ve B (karanlık dengesi) kısmını yaptım; C-F büyük ölçüde **yapılmadı**. Bu rapor yaptıklarımı, ölçümleri ve yapılmayanları ayırır. "PIE'de görüldü/ölçüldü" ile "yalnız kodlandı/editörde çalıştırıldı" ayrı yazıldı.
Ölçüm: PIE, `HighResShot 1280x720`, 8 nokta (6 fener-kapalı, 2 fener-açık; `tur.ORT_NOKTALAR`); parlaklık = ffmpeg `signalstats` YAVG; netlik = **|Laplacian| ortalaması** (varyans değil); kare süresi = editör PIE tick dt ortalaması (**`stat unit` değil**).

## A) Hatalar
| # | Bulgu | Neden | Durum |
|---|---|---|---|
| 1 | Pikselli beyaz-kırmızı dama (1:20-1:25) | **SM_Notes kâğıt mesh'lerinin (AgedPaper, OldPaper, LinedPaper, SmallPaper, BloodPaper) materyal slotu boştu** → `WorldGridMaterial` (gri/beyaz dama). 30+ aktör (Gorev_* görev notları, Dk_Ofis_* kâğıtları). `SM_BloodPaper` kırmızı dama olabilir (**tahmin**; videodaki kare doğrulanmadı). | Düzeltildi: `M_AgedPaper/M_OldPaper/M_LinedPaper/M_SmallPaper/M_BloodPaper` atandı, kaydedildi (editörden okundu). **PIE'de görsel doğrulama yapılmadı.** |
| 2 | Mutfak tezgâhı ve buzdolabı | `SM_Kitchen_Counter_03/04/08/09/15/16` ve `fridge` slotları `WorldGridMaterial` idi | Düzeltildi (`MI_Kitchen_Counter_03/04/05`); editörden okundu. Görsel doğrulama yok. |
| 3 | Yatak/masa gerilmiş leke doku | **Bulunamadı** (hangi mesh olduğunu tespit edemedim) | Yapılmadı. Texel taraması aşağıda. |
| 4 | "Oyuncak" nesnesinde beyaz patlama | **Bulunamadı** (nesne adı eşleşmedi) | Yapılmadı. Roughness<0.25 genel kural taraması yapılmadı. |
| 5 | Log taraması | 28 "Failed to compile Material" satırı (tümü `M_Mahzen_Zemin/Duvar` ve `M_Beyefendi`; zemin/duvar olanlar **yama ara adımlarında**, son derleme başarılı: ps 511/412, bağsız girdi 0); 8 "Error saving" (iki editör süreci açıkken; son kayıtlar 01:42-01:47'de başarılı); Nanite/Fab uyarıları (`M_MS_Base bUsedWithNanite`, `hanging_picture_frame_03_glass`). | Raporlandı; Nanite/Fab uyarıları **düzeltilmedi**. |

**Texel taraması (MI'lar, gerçek doku boyutu / Tile):** Duvar Tas_A/B 10.24; Zemin (4 MI) 12.05; **Tavan_Siva 3.41 → 12.05** (Tile 300→85, bu işte); Duvar_Tugla_A 6.83, Duvar_Tugla_B 5.12, Tavan_Tugla 6.83 (**düşük, dokunulmadı**; 3-4 aktör); Duvar_SivaTugla boyut okunamadı (32x32 akış yer tutucusu). `HangarConcrete` bu MI'larda yok.

## B) Işık ve karanlık dengesi
Mevcut durum: GI kapalı, sabit pozlama 0.4 (kayıtlı), PPV'de ambient cubemap yoktu; fener kapalıyken sahne **neredeyse siyah** (YAVG ~0.7-5). Seçenekler **aynı 8 noktada ölçüldü**:
| Seçenek | Fener kapalı ort / en karanlık | Fener açık ort | Kare süresi (ms) | Not |
|---|---|---|---|---|
| Baz | 1.9 / 0.7 | 10.6 | 18.57 | |
| (a) PPV ambient cubemap 0.6 | 1.9 / 0.7 | 11.3 | kaydedilmedi | etki yok denecek kadar |
| (a) 3.0 | 3.8 / 2.4 | 15.2 | 18.82 | |
| (a) 8.0 | 13.8 / 11.9 | 26.6 | 18.23 | fener kapalı fazla parlak, siluet düzleşmeye başlıyor |
| **(a) 3.5 + fener ölçeği 10 (SEÇİLEN)** | **4.5 / 3.0** | **22.5** (patlama %0.18, \|Lap\| 54.1; baz \|Lap\| 25.8) | **18.37** | soğuk mavi-gri (0.55, 0.65, 0.90) |
| (b) bölge dolgu ışıkları | **denenmedi** (zaten 40 `Dolgu_*` + 40 panel var; koridor ışıkları geçen oturumda yarıya indirildi) | | | |
| (c) düşük kalite Lumen GI | **denenmedi** | | | |
**Seçim gerekçesi:** (a) ucuz (kare süresi değişmedi), kontrast ve gölge yönü korunuyor (kareler: `docs/ekran/aa_ortam_secenekleri.jpg`, `aa_ortam_once_sonra.jpg`); GI açmak ölçülmediği için risk. Yapılan: level PPV'ye ambient cubemap yazıldı (yeniden başlatmada okundu: 3.5, DaylightAmbientCubemap); `Config/DefaultGame.ini` `ProfilSiddetOlcegi` **6.5 → 10** (fener açık ortalamasını 25-35'e yaklaştırmak için; PIE'de 22.5 çıktı).
**Hedefler:** fener kapalı en karanlık ≥3 → **Tuttu (3.0, sınırda)**; fener açık 25-35 → **Tutmadı (22.5; baz 10.6)**; patlayan piksel < %2 → Tuttu; kare süresi < 16 ms → **Tutmadı** (hem baz hem seçilen ~18.4 ms; editör PIE sınırı olabilir).
**Yapılmayanlar (B):** fener ofset/koni yumuşatma (ofset geçen oturumda 40/34/-24 yapılmıştı, bu işte dokunulmadı), hacimsel fener huzmesi / Niagara toz, ek sis ayarı, post-process grading değişikliği, `r.ScreenPercentage` 87→100 (ini'de zaten `r.ScreenPercentage=100` okundu, TSR CVar denemesi yapılmadı).

## C) Islaklık ve yansıma
- Islaklık sistemi bu işte **değiştirilmedi** (önceki raporlarda).
- **Yansıma doğrulaması:** 3 su birikintisi için lambayı yansıtacak geometriyle (kamera, birikinti ve lambaya göre simetrik; fener kapalı) PIE kareleri alındı (`docs/ekran/aa_yansima_testi.jpg`): **lamba yansıması GÖRÜNMEDİ**, kareler siyaha yakın. Yedekler (reflection capture, planar) **denenmedi**; SSR bu açıda (lamba kadraj dışında) geçerli bir test olmaz. Sonuç: **yansıma PIE'de çalışıyor diyemem**.
- Fener ıslak-maske spekülü, kan/kir decal uyumu, birikinti halka ayarları: yapılmadı.

## D) Tekrar / E) Yüzey detayı / F) Lamba hissi
**Yapılmadı** (zaman). Sadece: tavan Tile 85 (texel ≥12; tavan görüntüsü `docs/ekran/aa_tavan_tile85.jpg`'de tekrar belirgin değil, ama ölçülmedi). Süpürgelik/silme (`Tools/Duvar/silme_uret.py`), duvar anti-tiling, zemin anti-tiling, ıslaklık, duvar su izi **önceki işlerde** vardı. Tavan materyalinde anti-tiling/leke/boru/örümcek ağı, lamba hale kartları, lamba tipi renkleri, gölge bütçesi: **yapılmadı**. Tavan hâlâ fener altında açık krem ("kâğıt") görünüyor (kare: tavan görüntüsü).

## G) Ölçüm ve durum
- Tüm sayılar yukarıdaki tablolarda. Eksik: `stat unit` Frame/Game/GPU (alınamadı), 6 noktada ayrı GPU süresi, tekrar ölçümü (ORB/histogram), ıslak yansıma görünürlüğü (görünmedi).
- **Takipsiz kritik dosyalar** (`ElBileseni`, `KameraHissi`, `KorkuIsikSistemi`, `MhBeden` .h/.cpp) bu commit'e eklendi; `Tools/Duvar`, `Tools/UI`, `Tools/UAL`, `Tools/Mixamo` önceki commit'te eklenmişti.
- **Test modları:** `docs/YAYIN_ONCESI_EKSIKLER.md`'ye göre kapılarda `TestModu_KilitsizAc` ve kızda `bTestModu` açıktı; bu oturumda `KapiyiKullan` anahtarsız çalıştı (kapılar açıldı); kızın `bTestModu` durumu **doğrulanmadı**. Değiştirilmedi.
- **Git:** `feature/bebek-cursed`, push **yok**. `DefaultEngine.ini`'deki SecurityToken değeri bu işte commit'e girmedi; ancak daha eski `95f728c` commit'inde takipli dosyada var (önceki rapora bakın).

## Config değişiklikleri (tek tek)
1. `Config/DefaultGame.ini` `[/Script/MyProject2.MahzenFenerAyar]`: `ProfilSiddetOlcegi` 6.5 → 10.0. Başka ini değişikliği yok.

## Geri alma
- `Backup/aa_yakin_20261121/`: `PPV_MGQ9XY9MVEX1FX3FCMCKJE.uasset` (ortam ışığından önceki PPV), `DefaultGame.ini`, `DefaultEngine.ini`, `M_Mahzen_Zemin/Duvar/Tavan.uasset` (git dışı).
- Ortam ışığı: PPV'de `ambient_cubemap_intensity` 3.5 → 1.0 (cubemap boş) ya da yedek PPV dosyasını geri kopyala.
- Fener: `ProfilSiddetOlcegi=6.500000`.
- Tavan: `MI_Mahzen_Tavan_Siva` `Tile` 85 → 300.
- Kâğıt/mutfak: eski değer slot materyali boştu/WorldGrid; geri almak anlamsız (yedek yok).
- Betik: `Tools/mahzen_master/aa_yakin.py` (idempotent; aynı değişiklikleri tekrar üretir).

## Kalan riskler / sonraki adımlar
1. (Sen) PIE'de 5 nokta: görev notu kâğıtları, mutfak tezgâhı/buzdolabı, tavan, karanlık koridor, ıslak birikinti (lamba yansıması).
2. Fener açık parlaklığı 25-35'e çıkarmak için fener şiddeti veya ek bölge dolgusu (ölçerek).
3. Yansıma için reflection capture / planar denemesi.
4. Tugla ve Tavan_Tugla MI'larında texel (6.8/5.1) ve duvar/zemin anti-tiling'in ölçümü.
5. `stat unit` ile gerçek GPU/oyun süresi.
