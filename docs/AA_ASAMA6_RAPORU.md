# AA aşama 6 raporu (renk birliği, ışık, fener, UI, atmosfer)

Tarih: 14.11.2026. Dal: `feature/aa-polish`. Yedek: `Saved/GorselYedek_14_11/Content_AsamaAA6/` (harita + OFPA aktörleri, `isik_eski_degerler.json`).

## Yapılanlar
- **Ölçüm altyapısı:** `Tools/GorselOlcum.py` p90 ve Laplacian varyansı eklendi (luma, p99, >200/>245, <10/<2, R/B, G/B, doygunluk, hue zaten vardı).
- **1b Kapı/kasa:** `M_Frame` (41 kapı kasası): Metallic 1.0→0.3, Roughness 0.6, Color (0.08,0.07,0.06). `Door_Door_BaseColor_Mat` `AhsapTonu` 0.8→0.64 (albedo ×0.8). Doygunluk ×0.6 için parametre yok → yapılmadı.
- **1a Tuğla:** `MI_Mahzen_Duvar_Tugla_B` (kırmızı-turuncu `brick_wall_005`) `Ton` (0.80,0.93,0.80)→(0.65,0.88,0.80) (zeytin-kahve yönü). `Tugla_A` (`brick_wall_08`) zaten gri-nötr. Doygunluk ölçümü yapılmadı (PIE karesinde ayrıştırılamadı).
- **1d/7 Post-process:** doygunluk 0.60→0.55, film grain 0.07→0.06, kromatik 0.15→0.05. Vinyet 0.40, bloom 0.15, motion blur 0, exposure bias 1.7 zaten hedefteydi. Color Gain (1,1,1) bırakıldı: önceki ölçümde A/B R/B 1.57–1.67 zaten hedefte (1.45–1.65), mavi 0.72 R/B'yi 2.2'nin üstüne çıkarırdı.
- **1d Işık:** 101 sıcak/nötr nokta ışığın `SourceRadius` 0–2 → 10 cm. 10 alarm ışığı (200,60,45) şiddeti ×0.5. **2700–3200 K'ye çekme yapılmadı** (ışıkların rengi RGB ile verilmiş, sıcaklık bayrağı kapalı; ölçülen R/B zaten hedefte).
- **5 Tema dışı dekor:** `docs/TEMA_DISI_DEKOR.md` (232 aktör, mesh adına göre; silinen/taşınan yok).
- **6 UI:** `docs/UI_DENETIMI.md` (yapı envanteri + editörde yapılacak 10 adım). Widget BP'lerine dokunulmadı.

## Ölçümler (PIE, yalnız A ve B; C–E ölçülemedi)
| Kadraj | luma | p90 | p99 | >200 | >245 | <10 | <2 | R/B | G/B | sat | Laplacian |
|---|---|---|---|---|---|---|---|---|---|---|---|
| A önceki tur | 39.5 | – | 164 | %0.5 | – | – | – | – | – | – | 792 |
| A bu tur | 27.0 | 68 | 150 | %0.5 | %0.1 | %41 | %18.5 | 2.33 | 1.84 | 0.61 | 948 |
| B önceki tur | 35.6 | 88 | 153 | %0.4 | %0.1 | %36 | %17.7 | 1.62 | 1.32 | – | 749 |
| B bu tur | 41.6 | 93 | 164 | %0.5 | %0.1 | %26 | %7.2 | 3.31 | 2.03 | 0.73 | 1053 |
Luma, p99 ve >200 hedef aralığa yakın; **R/B ve doygunluk bu turda belirgin bozuldu (turuncu/kırmızı kaymış)**. Sebep kesinleşmedi: en olası etken, ModAtmosferi'nin kırmızı alarm çakmasının karenin çekildiği fazda açık olması (kırmızı ışık B kadrajında duvara çok yakın). Alarm ışıkları statik şiddetten ×0.5 yapıldı ama runtime çakma şiddeti ayrı yönetiliyor. Tekrarlı ölçüm (alarm kapalıyken) gerekir.

## Yapılamayanlar ve nedenleri
- **C–E kadrajları:** fener PIE'de yanmadı (`FenerPili::ServerFenerDurumu(true)` çağrıldı, SpotLight görünür yapıldı, kare yine siyah). Fener ışığı Tick'te TemelSiddet/profil ve yerel sahiplik koşullarına bağlı; PIE ~4 FPS tikliyor. İnput yolu ile açma denenmedi.
- **2a/2c/2d/2e, 3a–3f:** fener ayarı/ışık deseni/titreme/viewmodel FOV/yeni fener modeli C++ ve (veya) editörde görsel doğrulama gerektirir; fener ölçülemediği için ayar yapılmadı. Lamba titremesi (C++ bileşen) yazılmadı.
- **1c props doygunluğu:** 80 malzemenin doygunluk taraması yapılmadı.
- **4 doğrulama:** `MF_MikroDetay` adlı fonksiyon projede yok (önceki master'lar mikro detayı Custom düğüm içinde veriyor); diğer maddeler tekrar doğrulanmadı.
- **8 atmosfer:** Niagara/Cascade toz, damla sesi, reverb listesi yapılmadı.
- **9 performans:** `stat unit/gpu` ölçülemedi (PIE ~4 FPS).

## Editörde yapılacaklar (numaralı)
1. Oyunu açıp fener açıkken C–E kadrajlarına bak; fener parlak/sönük ise `mahzen.FenerCarpan` ile dene.
2. Kırmızı alarm çakmasının etkisini gör: A/B kadrajlarını alarm açık/kapalı karşılaştır; R/B hâlâ >1.65 ise `MI_Mahzen_Duvar_*` `Ton` mavi kanalını +0.05 adımlarla artır.
3. `docs/UI_DENETIMI.md` adımlarını (10 madde) uygula.
4. `docs/TEMA_DISI_DEKOR.md` listesinden kaldırılacakları sen seç.
5. `stat unit` / `stat gpu` ile standalone ölçüm al.

## Sonraki öneriler
Tek turda toplanacak C++ işi: lamba titremesi bileşeni, viewmodel FOV ayrımı, fener açılış/kapanış titremesi, görev metni zamanlayıcısı, pil rengi (soluk amber). Bunlar tek derleme turunda (editör kapalı) yapılmalı.
