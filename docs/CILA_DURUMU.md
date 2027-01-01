# Cila durumu (AA cila paketi, Aşama 1–5 + sonradan eklenenler)

Hazırlanış: 08.11.2026, dal `feature/aa-polish`. Kaynak: `AA_ASAMA1_RAPORU`, `AA_ASAMA2_PLANI`, `AA_ASAMA2_UYGULAMA`, `AA_ASAMA3_SES_RAPORU`,
`DEKOR_KONTROL_LISTESI`, `AA_ASAMA5_ARAYUZ_YERELLESTIRME`, `git log` ve oturum notları. **Bu belge yalnızca durum tespitidir, kod değişmedi.**

Sütunlar: **Kod/Editör** = işin nerede yapıldığı (K = C++/ini, E = editörde yapılacak içerik/ayar, K+E = ikisi). **Derlendi** yalnızca K için anlamlı
(son derleme 08.11, `Result: Succeeded`). **Oyunda test** = senin oynayarak gördüğün; "MCP/PIE ölçümü" = ben sayısal ölçtüm ama oynanış testi değil.
İşaret: **TEST BEKLİYOR** = yazıldı ama oyunda hiç görülmedi.

---

## Aşama 1 — Işık ve render (`AA_ASAMA1_RAPORU`)

| # | Madde | K/E | Yapıldı mı | Derlendi mi | Oyunda test | Risk |
|---|---|---|---|---|---|---|
| 1.1 | `mahzen.DebugMetin` (ekran debug yazıları kapalı, Shipping'de hep kapalı) | K | Evet (`027219f`) | Evet | MCP/PIE ölçümü; **TEST BEKLİYOR** | Düşük |
| 1.2 | `mahzen.Pozlama 0/1/2` + `.Sabit/.Min/.Max/.Yukari/.Asagi` | K | Evet (`0676115`) | Evet | MCP/PIE ölçümü (mod 1 manual+bias, mod 2 histogram, mod 0 temiz); **karar verilmedi, TEST BEKLİYOR** | Orta (kamera PP'sine yazıyor, başka sistemlerle alan çakışması) |
| 1.3 | `mahzen.IsikKalitesi 0/1` (Lumen GI+yansıma) + ayarlarda kayıt | K | Evet | Evet | MCP/PIE ölçümü; **FPS ölçülmedi, TEST BEKLİYOR** | Orta (co-op FPS) |
| 1.4 | Ayarlar ekranında `Txt_IsikKalitesi` + düğmeler | E | **Hayır** | — | — | Düşük |
| 1.5 | Pil azalınca fener titremesi (`mahzen.FenerPilTitreme`) | K | Evet (`7ed5904`) | Evet | MCP/PIE ölçümü (min oran %25); **TEST BEKLİYOR** | Düşük |
| 1.6 | `mahzen.PilAyarla` test komutu | K | Evet (`edfe722`) | Evet | Kullanımda | Yok |
| 1.7 | Fener SpotLight ayarları (koni, penumbra, IES, source radius) | E | **Kısmen**: 13.10 haline çekildi (şiddet 20000, koni 30/60, `NarrowComplex_IES`, source 3); raporun önerdiği 6–10 / 40–55 / 6–12 değerleri **denenmedi** | — | Videoda hâlâ sert daire + halkalar görünüyor | Orta |
| 1.8 | Fener ışık fonksiyonu `M_FenerCookie` | E | **Hayır** | — | — | Düşük (`r.LightFunctionAtlas.Size=8` doğrulanmalı) |
| 1.9 | Post Process tablosu (bloom, grain, fringe, saturation, gain, AO) | E | **Kısmen**: bloom 0.25/2.0 → **0.04/6.0** (08.11, bulut sorunu için); diğerleri (grain 0.35, saturation, gain, AO) tabloya **göre ayarlanmadı** | — | Bloom değişimi **TEST BEKLİYOR** | Orta |
| 1.10 | Volumetric fog değerleri (`ExponentialHeightFog2`) | E | **Hayır** | — | — | Orta (maliyet) |
| 1.11 | `DefaultScalability.ini` `EffectsQuality` grupları | K | **Hayır** (`BaseScalability` çakışması doğrulanmalı) | — | — | Orta |
| 1.12 | Karanlık köşeler: gölgesiz dolgu ışıkları, SkyLight 0.15→0.2–0.3, reflection capture, emissive vurgu | E | **Hayır** (SkyLight 0.3 geçmiş notlarda var, doğrulanmalı) | — | Zemin "karanlık" şikâyeti sürüyor | Orta |
| 1.13 | `NAVMESH NEEDS TO BE REBUILT` yazısı (Show→Navigation kapat + Build Paths) | E | **Hayır** | — | Videoda menüde yazı görünüyor (08.11 kayıt, son kare) | Düşük |

## Aşama 2 — Scare yönetimi (`AA_ASAMA2_PLANI` / `_UYGULAMA`)

Commit'ler: `5216fd0` (G), `0443445` (D/B/A/E/C). `MulticastJumpscare` ve zincir imzaları **değişmedi**.

| # | Madde | K/E | Yapıldı mı | Derlendi mi | Oyunda test | Risk |
|---|---|---|---|---|---|---|
| 2.D | `mahzen.JsSureRapor` (ses süreleri) | K | Evet | Evet | **TEST BEKLİYOR** | Yok |
| 2.G | Erişilebilirlik: `JumpscareSes`, `EkranSarsintisi`, fotosensitivite (kayıt + CVar) | K | Evet | Evet | **TEST BEKLİYOR** | Düşük-orta |
| 2.G-UI | `W_Ayarlar`: `Sld_JumpscareSes`, `Sld_Sarsinti`, `Chk_Fotosensitivite` | E | **Hayır** | — | — | Düşük |
| 2.B | `JumpscareGecikmeSapma` (rastgele gecikme) | K | Evet (varsayılan 0) | Evet | **TEST BEKLİYOR** | Düşük |
| 2.A | `JsVaryantlar` (3+ scare tipi, ses/zamanlama) | K+E | Kod evet; **dizi boş** (BP'de doldurulmadı) | Evet | **TEST BEKLİYOR** | Orta |
| 2.E | Flaş kontrast darbesi (`FlasKontrastVurus` 1.25) | K | Evet | Evet | **TEST BEKLİYOR** | Orta (PP alan çakışması) |
| 2.C | Ses sönümü (`SesiSondur`, 0.2 / 0.6 sn) | K | Evet | Evet | **TEST BEKLİYOR** | **Orta-yüksek** (ardışık scare'de eski ses karışması) |
| 2.F | Kontrol kilidi | K | **Bilerek yapılmadı** | — | — | Yüksek |

## Aşama 3 — Ses (`AA_ASAMA3_SES_RAPORU`)

| # | Madde | K/E | Yapıldı mı | Derlendi mi | Oyunda test | Risk |
|---|---|---|---|---|---|---|
| 3.1 | Ölçüm: −14,1 LUFS, scare −7 LUFS, 0 dBFS tepe | — | Evet (dosya/kayıt ölçümü) | — | — | — |
| 3.2 | Kulak çınlaması seviyesi 0.55→0.40 (`JsCinlamaSeviyesi`) | K | Evet (`4e32cff`) | Evet | **TEST BEKLİYOR** | Düşük |
| 3.3 | `SC_Ambiyans`, `SC_Scare` Sound Class'ları | E | **Hayır** | — | — | Düşük |
| 3.4 | Submix hiyerarşisi + Limiter (`Sub_Master`, `Sub_Scare`, `Sub_Ambiyans`) | E | **Hayır** (efekt adları/birimler doğrulanmalı) | — | — | Orta (limiter gecikmesi) |
| 3.5 | `AAmbiyansTesadufi` kodu | K | Evet (`1db4b8c`) | Evet | **Haritada aktör YOK, ses dizisi boş → hiçbir şey çalmıyor, TEST BEKLİYOR** | Düşük |
| 3.6 | `JS_Tiz` kaynağına low-pass + komut satırı yeniden aktarma | K+E | **Hayır** | — | — | Orta (içe aktarma) |
| 3.7 | `Halusinasyon_Ugultu` +0,9 dBTP kısma | E | **Hayır** | — | — | Düşük |
| 3.8 | Attenuation önerileri (`Att_*`) | E | **Hayır** | — | — | Düşük |

## Aşama 4 — Dekor (`DEKOR_KONTROL_LISTESI`)

| # | Madde | K/E | Yapıldı mı | Derlendi mi | Oyunda test | Risk |
|---|---|---|---|---|---|---|
| 4.1 | Oda başına odak noktası + 3–5 hikâye nesnesi (12 oda) | E | **Hayır** (yalnız yönerge; haritada mevcut dekor önce sayılmalı) | — | — | Orta ("ekleme yerine sadeleştirme" gerekebilir) |
| 4.2 | Decal rehberi (kan/pas/küf/iz) | E | **Hayır** (decal'ler görsel doğrulanmadı) | — | — | Orta |
| 4.3 | `MF_VertexKarisim` + vertex paint | E | **Hayır** | — | — | **Yüksek** (duvar mesh'i köşe yoğunluğu, Nanite) |

## Aşama 5 — Arayüz ve yerelleştirme (`AA_ASAMA5_ARAYUZ_YERELLESTIRME`)

| # | Madde | K/E | Yapıldı mı | Derlendi mi | Oyunda test | Risk |
|---|---|---|---|---|---|---|
| 5.1 | Pil göstergesi: güvenli alan, yazı boyutu, düşük pil animasyonu | E | **Hayır** | — | — | Düşük |
| 5.2 | Etkileşim ipucu hatası (kapı ipucu bakıştan bağımsız, menüde/jumpscare'de kalıyor) | E | **Hayır** (neden "hata adayı", doğrulanmadı). Kısmi yan etki: zorluk ekranında HUD gizleniyor (`17b0dfa`) | Evet (o kısım) | **TEST BEKLİYOR** (`ZorlukHud ... KAPANDI` log'u aranmalı) | Orta |
| 5.3 | Tek yazı tipi ailesi, DPI eğrisi, Text Style | E | **Hayır** (zorluk ekranı `F_Mahzen` kullanıyor, diğerleri doğrulanmadı) | — | — | Düşük |
| 5.4 | Yerelleştirme P0 (aday listesi + mantık anahtarları) | belge | Evet (`docs/yerel_metinler_aday.csv`) | — | — | Yok |
| 5.5 | Yerelleştirme P1–P4 (LOCTEXT, dashboard, dil ayarı) | K+E | **Bilerek yapılmadı** | — | — | Orta |

## Aşama dışı, cila sırasında eklenenler (belgesi yok veya dağınık)

| # | Madde | K/E | Yapıldı mı | Derlendi mi | Oyunda test | Risk |
|---|---|---|---|---|---|---|
| X.1 | Fener 13.10 haline çekildi (`QuantumSpotLight`, yedek `docs/fener_onceki_degerler_08_11.json`) | E | Evet (diskte, **git'te değil**) | — | Kullanıcı karanlık/halka şikâyeti sürüyor | Orta |
| X.2 | Yere bakınca fener dolgu ışığı (`FenerPili::YerDolguGuncelle`; 08.11: 8°→35°, oran 0.8, menzil 1300) | K | Evet (`3fc51f5`, `c0deb6e`) | Evet | **TEST BEKLİYOR** | Düşük |
| X.3 | Yönlü/binaural ses (`PlayDirectionalSound`, Resonance Audio ini) | K | Evet (`e9a6d42`) | Evet | **TEST BEKLİYOR** (kulaklıkla) | Orta |
| X.4 | Kız sesleri: kahkaha (yankılı, 07.11 yeniden işlendi), mikrofonlu SHUT UP, yönlü kapı yumruğu | K | Evet (`0a94d7b`) | Evet | **TEST BEKLİYOR** (mikrofon seviyesi, co-op istemci modu) | Orta (mikrofon/gizlilik) |
| X.5 | Zorluk ekranı yeniden tasarım + arka plan materyali + HUD gizleme | E+K | Evet (`4690ee0`, `265a632`, `17b0dfa`) | Evet | **TEST BEKLİYOR** (görsel doğrulanmadı) | Orta |
| X.6 | Ambiyans moda bağlı (Hayalet 0.3, Takipçi yarısı, Agresif tam; 6 sn geçiş) | K | Evet (`ea5ceff`, `c0deb6e`) | Evet | **TEST BEKLİYOR** | Düşük |
| X.7 | Güneş Hayalet 2 / Takipçi 1 / Agresif 0 | K | Evet (`c0deb6e`) | Evet | **TEST BEKLİYOR** | Düşük |
| X.8 | Hayalet geçişinde yavaş solma/belirme (`M_Kiz992_Fade`, `HayaletGorunurlukGuncelle`; BP'deki iki hide düğümü silindi) | K+E | Evet (`c0deb6e`) | Evet | **TEST BEKLİYOR** (PIE'de mod yazılamadı); co-op istemcide fade görünmez | Orta |
| X.9 | Ölüm şartı: kadraj + göz göze (`KizYuzuGorunuyorMu`, BP'ye AND ile bağlı) | K+E | Evet (`c0deb6e`) | Evet | MCP/PIE sayısal ölçüm (ön/yan 30° true; yüz 70° kayık/sırt/45° yan/arka false); **oynanış TEST BEKLİYOR** | Orta |
| X.10 | Kız elbise parlaklığı mesafeye göre (`KizParlaklikGuncelle`, materyal `KizParlaklikCarpani`) + bloom 0.04 | K+E | Evet (`0f79db8`) | Evet | **TEST BEKLİYOR** (bulut gidiyor mu) | Orta |
| X.11 | Agresif'te devriye hızına düşmeme (`AgresifHizKoru`) | K | Evet (`1885840`) | Evet | **TEST BEKLİYOR** | Orta (oynanış dengesi) |
| X.12 | Kontur PP: öndeki nesnenin siluetine çizmeme (`M_PP_Kontur` şartı) | E | Evet (diskte; yedek `_Yedek/M_PP_Kontur_Yedek_KapatmaOncesi`) | — | **TEST BEKLİYOR** | Orta |
| X.13 | Mod süresi 45–60 sn (BP `TekrarSureMin/Max`), sıkışma sıçraması ±35 cm | E | Evet (diskte) | — | **TEST BEKLİYOR** | Düşük |
| X.14 | Eski `CCTV_Sistem` + `CCTV_CAM_*` silindi; 28 halı/yolluk 2 cm yükseltildi | E | Evet (diskte) | — | **TEST BEKLİYOR** (F ile kamera kilidi kalktı mı, halı desenleri göründü mü) | Düşük |
| X.15 | Menü kırmızı ışık çakması düzeltmesi (28.10) | K | Notlarda "yazıldı, derlenmedi"; sonraki derlemeler dahil etmiş olmalı (**doğrulanmalı**) | Muhtemelen | **TEST BEKLİYOR** | Düşük |

> **Not (git dışı değişiklikler):** `Content/` (BP, materyal, harita) git takibinde değil: X.1, X.5 (widget), X.8 (BP/materyal), X.9 (BP bağı), X.10 (materyal),
> X.12–X.14 yalnız diskte. Yedekler `Content/blueprint/_Yedek/` ve `docs/` içinde.

---

# PIE'de uygulanacak tek sıralı test listesi

Hazırlık: editör açık, `FirstPersonMap`, PIE başlat. **Her testten önce:** konsola `mahzen.JumpscareDongu 0`. Zorluk ekranında zaman 1e-4 dilation'dadır;
zorluk seçtikten sonra test et. Başlangıçta `mahzen.TestDurumu` ile ayarları not et (çıktı Output Log'da).

| # | Komut / eylem | Beklenen sonuç | Madde |
|---|---|---|---|
| 1 | `mahzen.TestDurumu` | Ayar özeti loga yazılır; hata yok | 1.x |
| 2 | Ekranda debug yazısı kontrolü (`mahzen.DebugMetin 0` sonra `1`) | 0'da yazı yok; 1'de yazılar açılır | 1.1 |
| 3 | `mahzen.Pozlama 0` → `1` → `2` | Her modda görüntü parlaklığı belirgin değişir; 0 = orijinal, çıkışta kalıcı kilit yok | 1.2 |
| 4 | `mahzen.IsikKalitesi 1` + `stat unit` | Gölgeler/yansımalar değişir; **Game ms'yi not et**, `0`'a dönünce geri düşer | 1.3 |
| 5 | `mahzen.PilAyarla 25` (sonra `10`) | Pil göstergesi turuncu→kırmızı; fener titremesi artar, oran %25 altına inmez | 1.5, 1.6 |
| 6 | `mahzen.JsSureRapor` | Her ses için süre yazar; "bos" satır varsa eksik ses | 2.D |
| 7 | `mahzen.JumpscareDongu 1` (+ `mahzen.JumpscareDonguAra 5`), 10 tekrar izle | Log'da `varyant=… tip=…` art arda aynı değil (dizi doluysa); sonra `JumpscareDongu 0` | 2.A, 2.B |
| 8 | `mahzen.JsSesSeviyesi 0.3` sonra `1` | Scare sesleri belirgin kısılır / geri gelir | 2.G |
| 9 | `mahzen.JsSarsintiCarpani 0` sonra `1` | Yüz/boğma sarsıntısı kalkar / geri gelir | 2.G |
| 10 | `mahzen.FlasAzalt 1` + bir scare | Kontrast darbesi ve titreme azalır/gelmez | 2.E |
| 11 | Scare'de siyaha kesilme anını dinle | Ses ani kesilmez, ~0.2 sn'de söner; çınlama gelir, seviye 0.40 | 2.C, 3.2 |
| 12 | Ölüm ekranına git, yeniden doğ | Ses ~0.6 sn'de söner, yeni scare'e karışmaz | 2.C |
| 13 | `mahzen.AmbiyansTetikle` | **Aktör haritada yoksa hiçbir şey olmaz** (beklenen); yerleştirildikten sonra ses çalar | 3.5 |
| 14 | Hayalet modunda ambiyans (`mahzen.AmbiyansHayaletSeviye 0.3`) | Ambiyans çalar ama kısık; Agresif'e geçince 6 sn'de yükselir | X.6 |
| 15 | Mod değişimini izle (`mahzen.HayaletSoluklasmaSn 3`) | Hayalete girerken kız 3 sn'de solar, çıkarken belirir; ani yok olma/belirme yok | X.8 |
| 16 | Güneş: üç modda ana ışık | Hayalet daha aydınlık, Takipçi daha loş, Agresif yok denecek kadar karanlık | X.7 |
| 17 | Kıza yaklaş (Takipçi/Agresif), fener açık | Elbise düz beyaza patlamaz, çevresinde dev bulut oluşmaz; yaklaştıkça kararır (`mahzen.KizParlakYakin/Uzak`) | X.10 |
| 18 | Agresif'te kızdan köşede/kapıda gizlen | Kız görüş kaybedince yavaşlamaz (`mahzen.AgresifHizKoru 1`); 0'da eski yavaşlama geri gelir | X.11 |
| 19 | Kıza arkandan/yanından yaklaşmasına izin ver (yüzü sana dönük değilken) | Ölmezsin; yüz sana dönük ve tam kadrajdayken ölürsün (`mahzen.OlumKadrajPayi`, `mahzen.OlumYuzEsigi`) | X.9 |
| 20 | Kapının önünde dururken kız/el kapıyı örtsün | Beyaz kontur öndeki nesnenin siluetine çizilmez, yalnız kapıda kalır | X.12 |
| 21 | Koridorda eski CCTV noktasında F'ye bas | Kamera sabitlenmez | X.14 |
| 22 | Halılı odalara gir (salon, depo, tapınak, koridor yollukları) | Halı/yolluk kendi deseniyle görünür, zemin dokusu üstüne çıkmaz | X.14 |
| 23 | Yere bakarak yürü (fener açık) | Yer geniş ve ışıklı; ana fener titremesi dolguyla uyumlu (`mahzen.FenerYereBakis 1`, `mahzen.FenerYereOran`) | X.2 |
| 24 | `mahzen.YonluSes 90` / `180` kulaklıkla | Ses sağdan / arkadan gelir; Output Log'da "Resonance Audio Listener is initialized" | X.3 |
| 25 | `mahzen.KahkahaTest`, `mahzen.SusTest`, `mahzen.MikTest 10`, `mahzen.KizSesDurum` | Yankılı kahkaha; SHUT UP sağ/sol + patlama; mikrofon dB değeri (konuşunca yükselir; −100 hep sabitse Windows mikrofon izni) | X.4 |
| 26 | Zorluk ekranı → bir zorluk seç | Ekran yeni dikey liste; HUD (pil, "Q Aç") ekranda yok, seçimden sonra geri gelir; Output Log'da `ZorlukHud: ... KAPANDI` | X.5, 5.2 |
| 27 | Menüye dön / jumpscare sırasında ipucu | "Q Aç: ..." yazısı kalmaz (bu madde **hata adayı**: kalırsa 5.2 düzeltilecek) | 5.2 |
| 28 | Mod süresi | Modlar arası 45–60 sn; kız duraklarken 1–2 m "ışınlanmıyor" (en çok ±35 cm kayma) | X.13 |
| 29 | Co-op (iki hesap) | Yakalanan oyuncuda efektler, diğerinde artık yok; Hayalet'te istemcide kız yine ani kaybolur (bilinen sınır, X.8) | 2.C, X.8 |
| 30 | `stat unit` / `stat gpu` her odada | Game/Draw/GPU ms not al (hedef donanım) | Hepsi |
