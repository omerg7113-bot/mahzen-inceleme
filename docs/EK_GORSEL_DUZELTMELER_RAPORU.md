# Ek görsel düzeltmeler raporu (21.11.2026)

Yöntem: "PIE'de görüldü" = oyunun kendi ekran karesiyle (`shot showui`) bakıldı. Her madde açıkça işaretli.

| Madde | Yapılan | Durum |
|---|---|---|
| **A** Karton kutular | 31 `GorevDekor_*_kutu` kutusunun materyali beyaz kartondan koyu eski ahşaba (`MI_G_Ahsap`) çevrildi. Eşyaların raf/şamdan/masaya taşınması ve gerçek şekilli modellere değiştirilmesi **yapılmadı** (oda oda yerleşim ve model işi). | Materyal: editörde okundu, **PIE'de görülmedi**. Geri alma: `Backup/esya_yazi_20261121/kutu_materyal_eski.json` |
| **B** Eller | Reaching eli artık boştaki elle aynı ışığı alıyor (hafif dolgu ışığı 0→0.5); parmak pozları ayrıştırıldı (Al/Tut daha kapalı, Rahat daha kıvrık, Bas/İtme aynı); eşya yuvası artık "Tut" pozu. **Kolun omza düzgün bağlanması yapılmadı** (kol gövdesiz, ekranın altından çıkıyor). | **PIE'de görüldü**: iki elin ten tonu yakın. Pozların her eylemde ayrıştığı tek tek **görülmedi**. |
| **C** Seçim çizgisi | Çerçeve ekranın alt %28'ine (el/fener bölgesi) inmiyor, kenarlara taşmıyor, çok ince/anlamsız kutu çizilmiyor. Aynı noktada iki ipucu varsa yalnız **en yakın** çizilir (mobilya + görev). | Kodlandı, derlendi. **Mutfak kapısında denenmedi**; havada asılı çizgi şikâyeti için tek karede çerçeve düzgün oturdu (pano). |
| **D** Geliştirici yazıları | Ekran debug mesajları kapalıyken (varsayılan) birikenler her karede temizleniyor. `[V] Saklan` yazısı koyu zeminli ve daha okunur (zaten yalnız dolaba yaklaşınca çıkıyordu). "1. Kat Kütüphane Kasa Anahtarı" etiketi: kaynağı **bulunamadı** (Blueprint widget'ı olabilir), dokunulmadı. | Kodlandı; **"SoundWave…" yazısı hiç görülmedi, düzelip düzelmediği bilinmiyor.** |
| **E** Ayna odası siyah gölgeler | Tekrarlanamadı (lavabo aynasının yakınından bakıldı, bozukluk yok). **Yapılmadı.** | — |
| **F** Sigorta panosu | Metal çerçeve (4 çubuk), alt kablolar (4 adet), yazı panelin üst şeridine alındı, düz. "Ana şalter / Sigortayı tak" yazısı artık nesnenin sağına konuyor, üstüne binmiyor. | **PIE'de görüldü** (çerçeve, yazı, etiket yanında). Kablolar karede seçilemedi. "İ" harfi yazı fontunda hâlâ biraz kutu gibi. |
| **G** Derzler | `MI_Mahzen_Duvar_Tas_A/B` derz parlaklığı 0.45→0.20. Pembe masa/açık yüzeylerde fener patlaması için bir şey **yapılmadı**. | **PIE'de görüldü**: derzler artık beyaz çizgi değil, taşa yakın koyu bej. |
| **H** Etkileşim yazıları | Etiketin arkasına koyu yarı saydam zemin (ilk sürümde beyaz çıktı, düzeltildi), hedefin sağına konumlandırma (sığmazsa soluna), yalnız en yakın ipucu. Dolap kapağı + yıldız örneği ayrıca denenmedi. | **PIE'de görüldü** (okunur, koyu zemin). |
| **I** Detaylar | Boş çerçeve içleri: üçgenli doku yerine düz koyu sepya vinyet (9 çerçeve). Tavan lambaları: kafesli endüstriyel armatür görünümü (ızgara çubukları + kirli kenar) `MI_LambaPanel_*` yeni `M_LambaKafes` ana materyaline bağlandı. Not kartı: açılış 0.28→0.12 sn, açılırken ölçek/bulanıklaşma yok, sol dolgu 52→60. **Mutfak kapısındaki turuncu duman/beyaz oval bulunamadı**, yapılmadı. | Lamba **PIE'de görüldü**; çerçeve içi ve not kartı hızı **görülmedi**. Geri alma: `Backup/esya_yazi_20261121/lambapanel_parent_eski.json`, `duvar_derz_eski.json` |

## Akıcılık
Etiket ve hedef seçimi için küçük ek hesap; **kare süresi ölçülmedi**. PIE'de takılma gözlenmedi.

## Geri alma
C++: `git revert` (EtkilesimIpucuHUD, GorevSistemi, MobilyaYoneticisi, OyunDestek, MahzenDebug, ElBileseni). Yeni pano aktörleri `AA_Pano_*` silinir.

## Ekranlar
`docs/ekran/ek_*.png` (etiket+el, pano, tavan lambası, lavabo/derz; `ek_pano_cerceve_beyaz_zemin_hatasi.png` düzeltilmeden önceki beyaz etiket zeminidir).
