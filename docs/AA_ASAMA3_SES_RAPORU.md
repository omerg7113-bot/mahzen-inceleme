# AA cila paketi, Aşama 3 raporu (ses sistemi)

Ölçümler 08.11'de ffmpeg (ebur128, volumedetect, bandpass) ile yapıldı. **Dosya düzeyi ölçüm oyun içi karışım değildir**; oyun içi
sayılar için 37 MB'lık test kaydının ses kanalı kullanıldı. Kayıt `mahzen.JumpscareDongu` açıkken alınmıştı (scare ~13 sn'de bir),
bu yüzden entegre değer scare'lerle şişmiştir. "Doğrulanmalı" = editörde/oyunda ayrıca bakılmalı.

## 1. Ölçüm sonuçları

### 1a. Oyun içi karışım (test kaydı, 61 sn)
| Ölçü | Değer | Hedef (görev) | Yorum |
|---|---|---|---|
| Entegre ses şiddeti | **−14,1 LUFS** | scare kısa vadeli ≈ −12, ambiyans −30…−24 | Tespit doğrulandı |
| Örnek tepe | **0,0 dBFS** (+0,03 örnek tepe) | ≈ −2 dBTP | Limiter yok, kırpma sınırında |
| Ses aralığı (LRA) | 22,4 LU | | Çok geniş: sessiz ambiyans + sert scare |
| Scare anları (momentary, t=14,9 / 27,9 / 41,1 sn) | **−6,7 … −7,4 LUFS** | ≈ −12 | Hedefin **~5 LU üstünde** |
| Scare dışı medyan (momentary) | **−24,2 LUFS** | −30…−24 | Aralığın tavanında, sınırda |
| 20–60 Hz ortalaması | −23,9 dB (tam bant −18,3) | | Tam bandın ~5,6 dB altında ama scare'de baskın (bkz. 1b) |
| >500 Hz ortalaması | −24,0 dB | | Orta/yüksek içerik zayıf |
| 3,7–4 kHz bandı | −41,3 dB ort., tepe −17,6 | | Bkz. 1c |

### 1b. Kaynak sesler (SesKaynak, `ses_olcum.csv` özeti)
Hepsi **−0,4 … −1,9 dBFS tepe** (içe aktarmada ses çarpanı yoksa 0'a dayanır). Yalnız `JS_Cinlama` −9,1 ve `JS_OnUgultu` −5,9.
`Halusinasyon_Ugultu.wav` **+0,9 dBTP (aşıyor)**.

| Ses | Süre | Entegre LUFS | Tepe dBFS | 20–60 Hz payı |
|---|---|---|---|---|
| `JS_Hit` (gerilim) | 2,10 | −14,5 | −0,9 | Baskın (−13,4 / tam −10,2) |
| `JS_Sub` | 0,55 | −14,3 | −0,7 | **Neredeyse hepsi** (−9,2 / −7,9) |
| `JS_Dusme` | 0,90 | −15,1 | −0,7 | Baskın |
| `JS_SimsekG_1..3` | 4,5–5,0 | −14,0 | −0,4 | Baskın (−16 / −11,5) |
| `JS_VurusG` | 2,80 | −14,0 | −0,4 | Orta |
| `JS_CigG_1..4` | 1,5–2,7 | −9,2 … −13,0 | −0,8 … −0,9 | Yok (çığlık) |
| `JS_Beklenti` | 1,05 | −12,9 | −1,1 | Orta |
| `JS_Cinlama` | 3,60 | −16,3 | −9,1 | Yok |

**Sonuç:** Scare, aynı karede 5–6 sesin üst üste binmesiyle (vuruş + çığlık + sub + tiz + gerçek vuruş + gök gürültüsü) −7 LUFS'a çıkıyor.
Tek tek sesler −14 civarı; **sorun toplamda**, bu yüzden çözüm tek tek kısmak yerine **bir scare submix'i + limiter**.

### 1c. 3,7–4 kHz "iki sabit ton"
Dar bant taraması (60 Hz genişlik):
- **`JS_Cinlama` ≈ 3,9 kHz'de keskin tepe** (komşu bantlardan ~12 dB yüksek). Bu, **kulak çınlaması efekti** (siyaha kesilince çalıyor, `FlasCinlama`); tasarım gereği sabit bir ton.
- **`JS_Tiz` ≥ 4,2 kHz'e doğru yükselen** enerji (tarama aralığı dışında tepe), yine tonal ("tiz tını").
- `JS_OnUgultu`, `JS_Cene`: düz (geniş bant), tonal tepe yok.

**KARAR (08.11, kullanıcı "nasıl uygun görüyorsan öyle yap, en son kontrol ederim" dedi):** Çınlama **tasarım gereği KALDI**, ama kulak yorgunluğu ve erişilebilirlik için:
- Seviyesi `0,55 → 0,40` (~−2,8 dB), yeni `JsCinlamaSeviyesi` (MyCharacter, `Jumpscare|Ses`); ayar menüsündeki jumpscare ses çarpanı bunun üstüne uygulanır.
- Süresi `FlasCinlamaSure` (2,0 sn) ve sonunda fade (0,2 sn) zaten kısa; fotosensitivite/ses çarpanı 0 ile tamamen kısılabilir.
- `JS_Tiz` kaynakta **yeniden filtrelenmedi** (Content'e yeniden aktarma MCP'de editörü çökertiyor, komut satırı içe aktarma gerekir). Şimdilik `SC_Scare` seviyesi ve submix compressor'u ile yumuşar. İstenirse kaynak wav'a low-pass (≈ 3,5 kHz) uygulayıp komut satırından yeniden aktarılır.

## 2. Mevcut yapı (kodda ve içerikte bulunanlar)
- Sound Class: `SC_Ana`, `SC_Arayuz`, `SC_Efekt`, `SC_Muzik` (`Content/Mahzen/Audio`), `SC_KizNefes`. Mikser: `SMix_Mahzen` (`UMahzenAyar::SesSiniflariniUygula` müzik/efekt seviyesini yazar).
- **Yok:** Ambiyans ve Scare sınıfları, **hiç Submix/limiter**. Attenuation: `Att_AyakSesi`, `Att_KizNefes`, `Att_Ugultu` + 14 dosyalık `Attenuation` klasörü (değerleri bu raporda okunmadı, doğrulanmalı).
- Sesler `AudioFunctionLibrary.cpp` üzerinden çalıyor (olay → fonksiyon kalıbı, `memory/project_ses_sistemi`). Jumpscare sesleri `FlasSesCal`/`JsSesCal` (MyCharacter).
- Ayarlardaki jumpscare ses seviyesi (`mahzen.JsSesSeviyesi`) bu turda eklendi, yalnız scare sesleri için çarpan.

## 3. Önerilen yapı

```
Master Submix (Sub_Master)          ← Limiter + 30 Hz high-pass
 ├─ Sub_Efekt    (SC_Efekt)
 ├─ Sub_Ambiyans (SC_Ambiyans, yeni)
 ├─ Sub_Scare    (SC_Scare, yeni)   ← kısa Dynamics (compressor), ek limiter
 ├─ Sub_Muzik    (SC_Muzik)
 └─ Sub_Arayuz   (SC_Arayuz)
```
Hedefler (dosya ölçümünden değil, oyun kaydıyla doğrulanacak): Master tepe ≈ −2 dBTP, scare kısa vadeli ≈ −12 LUFS, ambiyans −30…−24.

## 4. Editörde yapılacaklar (senin işin, menü yolu)

**4.1 Sound Class'lar**
1. İçerik Tarayıcı → `Content/Mahzen/Audio` → sağ tık → Sounds → **Sound Class** → `SC_Ambiyans` ve `SC_Scare` oluştur.
2. `SC_Ana`'yı aç → Child Classes'a ikisini ekle (veya her birinde Parent'ı SC_Ana yap).
3. Scare seslerinin (`Content/Audio/Jumpscare/JS_*`) her birinde **Sound Class = SC_Scare**. Ambiyans seslerinde **SC_Ambiyans**.
4. `SC_Scare` → **Volume** 0,6 civarı ile başla (≈ −4,4 dB). Hedef scare momentary −12 LUFS; oyun kaydıyla ölç, ayarla.

**4.2 Submix + limiter** (UE 5.6'da adlar **doğrulanmalı**)
1. `Content/Mahzen/Audio` → sağ tık → Sounds → **Sound Submix** → `Sub_Master`, `Sub_Scare`, `Sub_Ambiyans` oluştur. `Sub_Scare` ve `Sub_Ambiyans`'ı `Sub_Master`'a bağla (Parent).
2. Sağ tık → Sounds → **Submix Effect** → **Dynamics Processor** (`SubmixEffect_Dynamics`) oluştur: `Sub_Master` için *Limiter* modu, **Threshold ≈ −3 dB**, Attack ≈ 1 ms, Release ≈ 80–150 ms, Look-ahead açık. (Tepe −2 dBTP için biraz pay bırakır; Threshold alanı dBFS/lineer mi **doğrulanmalı**.)
3. `Sub_Master` → Details → Submix Effect Chain → o preset'i ekle.
4. 30 Hz altını kesmek için aynı zincire bir **Filter** efekti (`SubmixEffect_Filter`, High Pass, ~30 Hz, **doğrulanmalı** adı/varlığı) ekle. Alternatif: Sound Cue'da High Pass Filter düğümü.
5. `Sub_Scare` için ek bir hafif Dynamics (Compressor, oran 3:1, eşik ≈ −12 dB) ekle ki katmanlar üst üste binince sertlik azalsın.
6. `SC_Scare` → Output → **Default Submix = Sub_Scare**; `SC_Ambiyans` → `Sub_Ambiyans`; diğer sınıflar → `Sub_Master`'a doğrudan ya da kendi submix'lerine.

**4.3 Ambiyans aktörü** (bu turda C++ ile yazıldı: `AAmbiyansTesadufi`)
1. Sınıf Tarayıcı/Place Actors → `AmbiyansTesadufi` sürükle, haritaya **bir tane** koy (konumu önemsiz).
2. **Sesler** dizisine 5–10 orta/yüksek frekanslı kısa ses ekle (ör. uzak kapı gıcırtısı, adım, damla, tahta çatırtısı, fısıltı). Menü için üretilmiş `AnaMenu_Gicirti1-3`, `AnaMenu_Damla`, `Kapi_Vurma_1-3` kaynak wav'ları (`SesKaynak/`) kullanılabilir; oyun içi aralık ve seviye ayarı farklı.
3. Her sesin **Sound Class = SC_Ambiyans** olsun.
4. Önerilen başlangıç değerleri (aktörde): `MinAralik 25`, `MaxAralik 70`, `MinMesafe 600`, `MaxMesafe 2200`, `Seviye 0,4–0,6`, `Perde 0,92–1,08`, `bNavmeshUzerinde` açık.
5. Test: PIE'de `mahzen.AmbiyansTetikle` (hemen bir ses), `bLogla`'yı açıp Output Log'dan konum/mesafeyi gör.

**4.4 Attenuation** (başlangıç önerisi, mevcut `Att_*` değerleriyle karşılaştır, **doğrulanmalı**)
| Ses türü | Inner Radius | Falloff Distance | Fonksiyon | Not |
|---|---|---|---|---|
| Ambiyans (uzak tek seferlik) | 500 cm | 2500–3000 cm | Natural Sound | Hava sönümü (Air Absorption) açık, yüksek frekans mesafeyle azalsın |
| Adım (oyuncu) | 150 cm | 1200–1500 cm | Natural Sound | Kapılar/duvar için oklüzyon açık |
| Kız adımı/nefesi | 200 cm | 1500–1800 cm | Natural Sound | Oyuncuya yönelim hissi için spatialization açık |
| Kapı vurma (kız) | 300 cm | 2000 cm | Logarithmic | |
| Jumpscare | — (2B) | — | — | Çığlık ve vuruş 2B kalır |
Genel: **Enable Occlusion** duvar ardı seslerde açık (maliyet: sesle izleme; ses başına, ölçmeden vaadi yok). **Spatialization + HRTF** isteğe bağlı (maliyet CPU).

## 5. Bu turda kodlanan
- `AmbiyansTesadufi.h/.cpp`: oyuncuya göre rastgele konum (navmesh üzerinde, yoksa ham nokta), art arda aynı ses yok, min/max aralık, mesafe, seviye, perde, **yerel ses (replikasyon/RPC yok, dedicated sunucuda çalışmaz)**. CVar'lar `mahzen.AmbiyansTesadufi` (0 kapalı), `mahzen.AmbiyansSeviye`; test komutu `mahzen.AmbiyansTetikle` (non-shipping).
- Aktör haritaya yerleştirilene ve **Sesler** doldurulana kadar hiçbir şey çalmaz (varsayılan davranış değişmez).

## 6. Riskler / doğrulanmalı
1. Submix efekt adları ve parametre birimleri (Threshold dBFS/lineer, filtre efekti varlığı).
2. Limiter gecikmesi (look-ahead) ses/ görüntü senkronunu etkileyebilir; flaş + vuruş aynı karedeydi, gecikmeyi kulakla test et.
3. `SC_Scare` Volume ile gerçek scare seviyesi: oyun kaydıyla yeniden ölç (aynı yöntem: ffmpeg `ebur128`).
4. `Halusinasyon_Ugultu` +0,9 dBTP: kaynakta kısılmalı ya da Sound Wave'de Volume Multiplier < 1.
5. Navmesh üzerinde konum seçimi: navmesh hazır değilse ham nokta kullanılır (duvarın ardına düşebilir).
6. Ambiyans seslerinin içeriği henüz yok: orta/yüksek frekans eksikliği (−24 dB >500 Hz payı) ancak yeni sesler eklenince giderilir.
