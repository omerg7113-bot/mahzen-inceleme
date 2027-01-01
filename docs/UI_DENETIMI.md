# Arayüz denetimi (UMG / HUD)

Kapsam: oyun içi Widget Blueprint'ler (`/Game` altı, üçüncü parti hariç). Python/MCP ile Widget BP'leri **değiştirmedim**
(editörü çökertme riski, kurala göre bu iş "editörde yapılacak"). Yapı bilgisi `get_widget_blueprint_info` ile okundu;
yazı tipi, boyut, renk ve anchor değerleri bu araçla toplu okunamadığı için **okunamadı** — aşağıda "Okunamadı" olarak işaretli.

## Envanter

| Widget BP | Yapı (okunan) | Yazı tipi/boyut/renk/anchor |
|---|---|---|
| `assetler/Etkilesim/WBP_EtkilesimIpucu` | Kok(Canvas) > Arkaplan(Border) > Satir(HBox) > TusKutusu(Border)>TusYazisi, EylemYazisi | Okunamadı |
| `arayuz/WBP_FenerPili` | PilKok(HBox): PilKutu>PilGovde>PilCubugu + PilIzgara(Bolme1–4), PilBasi, PilYazisi; KadrajUst/Alt/Sol/Sag, RecNokta, RecSure | Okunamadı |
| `blueprint/W_ModDuyurusu` | CanvasPanel_38 > TextBlock_0 (tek metin) | Okunamadı |
| `WBP_KapiUyarisi` | CanvasPanel_38 > Uyarimetni (TextBlock) | Okunamadı |
| `blueprint/NewWidgetBlueprint` | Zorluk seçim ekranı (44 widget: Baslik, AltBaslik, 4 buton, ad/açıklama/oran/tehlike satırları) | Okunamadı |
| `Mahzen/UI/W_AnaMenu`, `W_Ayarlar`, `W_Duraklat`, `W_Imlec`, `W_Kalibrasyon` | Yapıya bakılmadı | Okunamadı |
| `blueprint/WBP_MyInventory`, `W_KanLekesi`, `W_OlumEkrani`, `assetler/Notlar/WBP_NotOku` | Yapıya bakılmadı | Okunamadı |

Önemli: etkileşim etiketi **zaten** tuş kutusu + eylem yazısı olarak kurulu (görev 6c'nin tuş ikonu kısmı mevcut).
Pil göstergesi **zaten** hücreli (Bolme1–4) ve kamera "REC" çerçevesi içeriyor.
Görev/hedef metni için ayrı bir widget bulunamadı (büyük olasılıkla `WBP_KapiUyarisi` veya bir BP içinden `PrintString`/geçici metin).

## Editörde yapılacaklar (numaralı)

1. **Yazı tipi birliği:** tüm TextBlock'larda tek `Font Family` (ör. projede kullanılan korku fontu); `Typeface` aynı.
2. **Metin rengi:** `Color and Opacity` = (0.882, 0.863, 0.784, 1.0) = (225,220,200)/255. Toplu: her widget'ta `set_text_style` benzeri; elle yapılacaksa Designer'da TextBlock'lar seçilip tek seferde.
3. **Kenar çizgisi:** TextBlock `Font > Outline Settings > Outline Size` 1–2, renk siyah %80; alternatif `Shadow Offset (1,1)`, `Shadow Color` siyah %60.
4. **Minimum boyut:** 1080p'de 18 px altı yazı bırakma (`Font Size` ≥ 18).
5. **Kutu arka planı:** Border `Brush Color` = (0,0,0,0.55).
6. **WBP_EtkilesimIpucu:** `Arkaplan` Border'ı gradyan şerit olacaksa `Brush > Draw As = Box` + yumuşak kenarlı bir şerit dokusu (import gerekir → yapılmadı) ya da yarı saydam siyah (2.5 maddesi). Giriş/çıkış: Animations sekmesinde `Render Opacity` 0→1, 0.12 sn; ekranın ortasının hemen altı için `Kok` içinde anchor (0.5, 0.62), alignment (0.5, 0).
   Hold etkileşimi için ince ilerleme halkası: `Image` + malzeme (radial progress) gerekir; mevcut ilerleme göstergesi varsa onu yeniden kullan.
7. **Görev/hedef metni:** sol alta anchor (0, 1), offset (24, −96); `Visibility` Self Hit Test Invisible; değişince 4 sn göster + 1 sn `Render Opacity` fade; Tab/G ile tekrar gösterme için mevcut girdi eşlemesine (`UTusYonlendirici`) yeni bir olay bağla — C++ tarafı yazılmadı.
8. **Mod uyarısı (`W_ModDuyurusu`):** TextBlock'u ekranın üst ortasına (anchor 0.5,0.08), `Justification` Center, `Letter Spacing` (Font > Letter Spacing) 300–500, boyut 28–32, renk soluk kırmızı (0.55,0.18,0.15) / gri (0.6,0.6,0.58); gösterim 2 sn + fade (mevcut zamanlayıcı BP'de). Jumpscare çakışması için `W_OlumEkrani`/jumpscare başlarken bu widget'ı `RemoveFromParent`.
9. **Pil çubuğu (`WBP_FenerPili`):** `PilKutu` SizeBox `HeightOverride` ≥ 32 (1080p); düşük pilde renk kırmızı yerine soluk amber (0.75,0.5,0.15) — renk `Pil Rengi` C++ fonksiyonundan geliyor (`FenerPili.h: PilRengi`), C++ derlemesi gerekir (yapılmadı).
10. **DPI ölçek eğrisi:** Project Settings > Engine > User Interface > `DPI Curve`: (1080 → 1.0), (1440 → 1.33), (2160 → 2.0). `Safe zone` ve yerelleştirme anahtarlarına dokunma.

## Neden yapılmadı
- Widget BP düzenlemeleri editör çökme riski taşıyor (görev kuralı) → listeye alındı.
- Yazı tipi/boyut/renk değerleri MCP ile toplu okunamadı → tahmin edilmedi.
- Görev metni ve tuş ikonu/halka işleri C++ + Widget birlikte değişiklik ister; C++ derlemesi bu turda yapılmadı.
