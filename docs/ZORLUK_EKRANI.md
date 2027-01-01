# Zorluk ekranı (yeniden tasarım, 08.11)

Widget: `/Game/blueprint/NewWidgetBlueprint` (Content git'te değil, yedek: `Content/blueprint/_Yedek/NewWidgetBlueprint_Yedek_ZorlukArayuzOncesi.uasset`).

## Ne değişti, ne değişmedi
- **Değişmedi:** `Btn_easy / Btn_normal / Btn_hard / Btn_expert` düğmeleri ve olay zinciri (`SeciliZorluk` 1/2/3/4 → kararma → kızın mod sayacı). `UMenuWidget::BaslatOyun` ile aynı değerler. Widget derlendi (`UpToDate`).
- **Değişti:** yalnızca görünüm. Dikey liste, ortada tek panel, ana menüyle aynı yazı tipi (`F_Mahzen`), güvenli kenar boşluğu, taşma yok.

## Yerleşim (tasarım birimi = 1080p, DPI ile ölçeklenir)
Tüm öğeler merkez ankrajlı (0.5, 0.5); ofset = öğenin MERKEZİ.

| Öğe | Merkez (x, y) | Boyut |
|---|---|---|
| `Karartma` (tam ekran, siyah %58) | — | tam ekran |
| `Panel` (koyu, kırmızı çerçeve) | (0, −10) | 1080 × 640 |
| `Baslik` "ZORLUK" (F_Mahzen 58) | (0, −280) | 700 × 70 |
| `AltBaslik` | (0, −226) | 900 × 34 |
| `Cizgi` | (0, −196) | 960 × 2 |
| Satır i = 0..3 merkezi | y = −140 + 110·i | düğme 980 × 96 |
| `Ad_*` (F_Mahzen 38) | (−290, y−16) | 340 × 46 |
| `Aciklama_*` (Roboto 22) | (90, y−14) | 400 × 34 |
| `Oran_*` (Roboto 19) | (−80, y+24) | 760 × 28 |
| `Tehlike_*_1..4` (kareler) | (345+32·j, y) | 22 × 22 |
| `AltBilgi` | (0, 285) | 900 × 28 |

Metin ve görsel öğelerin hepsi `HitTestInvisible`: tıklama/üstüne gelme düğmeye gider. Eski düğme içi `TextBlock`'lar gizlendi (silinmedi).

## Not: yüzdeler elle yazılı
Satırlardaki mod yüzdeleri (Hayalet/Takipçi/Agresif) kızın Blueprint'indeki `Oran_*` tablosundan elle kopyalandı:
Kolay 40/40/20, Normal 33/33/34, Zor 20/30/50, Uzman 17,5/17,5/65. **Tabloyu değiştirirsen `Oran_<zorluk>` metinlerini de güncelle.**

## Doğrulama durumu
- Ağaç, derleme, metinler (Türkçe karakterler), yazı tipi doğrulandı.
- **Görsel kontrol yapılmadı** (ekranı göremiyorum). PIE'de zorluk widget'ı örneği benim ölçtüğüm anda oluşmamıştı, bu yüzden ekran koordinatları ölçülemedi. Panel 1080×640, tasarım tuvali 1920×1080'e ölçeklendiği için sığması beklenir (PIE'de DPI ölçeği 0,75 ile 1429×808 → 1911×1081).
- Klavye/kumanda ile gezinme ve ilk odak **doğrulanmadı**.

## Sonraki adımlar (istersen)
- Kart üstüne gelince ses (`HoveredSlateSound`) ve seçili satırda hafif parlama.
- Co-op'ta istemcilere "Host zorluğu seçiyor" metni (lobi metniyle tutarlı).
- Widget adı `NewWidgetBlueprint` → `W_Zorluk` (yeniden adlandırma, referansları kontrol ederek).

## HUD gizleme (08.11)
Zorluk ekranı açıkken pil göstergesi ve "Q Aç" ipucu üstte kalıyordu. `UZorlukHudGizleyici` (dünya alt sistemi, çekirdek ticker) ekran görünürken bunları gizler, ekran kapanınca eski görünürlüğe döndürür. Seçimden sonra widget kaldırılmadan `Collapsed` oluyor; bu yüzden "ekran var" koşulu `IsInViewport && IsVisible`. Kapatmak: `mahzen.ZorlukHudGizle 0`. Gizleme PIE'de ölçüldü; geri yükleme son düzeltmeden sonra yeniden doğrulanmalı.

## Arka plan (08.11, seçenek 1)
Eski Gemini fotoğrafı (`Image_103`) yerine oyunun kendi render'ı: ana hol, sonda kız (`SourceAssets/ZorlukArkaplan/zorluk_arkaplan_hol.png`, 1920×1080, editörden `capture_from` [700,2050,470] rot [0,-5,0] fov 80) → `/Game/UI/Zorluk/T_ZorlukArkaplan`.
`/Game/UI/Zorluk/M_ZorlukArkaplan` (UI materyali, iki Custom HLSL düğümü; kaynak `SourceAssets/ZorlukArkaplan/fx.hlsl`) canlı katmanlar ekler: yavaş zoom + sürüklenme, kayan sis, toz zerrecikleri, sol kenarda nadir kırmızı çakma, vinyet, film grenı. `Karartma` %58 → %25 (render zaten karanlık).
Ayar: değerler HLSL içinde sabit (zoom 0.05, sis 0.22, çakma 0.35, gren 0.05, vinyet 0.85); beğenmezsen `fx.hlsl` değiştirip düğüme yeniden yaz.
**Doğrulanmadı:** materyal derlendi (log'da yeni hata yok) ama ekranda nasıl göründüğünü görmedim; panel ve yazıların okunurluğu oyunda kontrol edilmeli. Steam'de yapay zekâ içerik bildirimi: eski Gemini görseli artık kullanılmıyor.
