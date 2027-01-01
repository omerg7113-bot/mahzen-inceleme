# Cila yol haritası (öneri, onay bekliyor)

**Kod yazılmadı. Onay gelmeden Adım 3'e geçilmeyecek.** Durum tablosu: `CILA_DURUMU.md`. Süreler "benim çalışma süremdir";
editör işi olanlarda "senin süren" ayrıca yazılı. Tahminler ölçüm değil, kaba öngörüdür. Binary dosyalar (`.uasset/.umap`) için kural gereği
**editör talimatı** yazarım; MCP ile ben de uygulayabilirim (bugün BP/materyal düzenledim) ama bunu ayrıca onaylamadığın sürece yapmam.

**Sıralama ölçütü:** (oyuncunun her karede gördüğü/duyduğu şey) × (zahmetin tersi). Önce "test turu" gelir: aşağıdaki işlerin çoğu, test edilmemiş
işlerin üstüne biner ve test sonuçları (pozlama kararı, FPS, limiter gecikmesi) kararları değiştirir.

| Sıra | Madde | Hedef (ölçülebilir) | K/E | Süre | Risk |
|---|---|---|---|---|---|
| 0 | **Test turu** (`CILA_DURUMU.md` listesi, 30 madde) | 30 maddenin her biri geçti/kaldı; pozlama modu, Lumen FPS, limiter gecikmesi kararları yazılı | senin | senin 40–60 dk | — |
| 1 | **A1 Fener SpotLight** | Videodaki sert daire + eş merkezli halkalar yok; ışık kenarı yumuşak geçiş | E | ben 15 dk talimat; senin 20 dk | Orta |
| 2 | **C Etkileşim ipucu hatası** | Kapı ipucu yalnız kapıya bakılırken görünür; menüde/jumpscare'de 0 kare görünür | E (BP) | ben 30–45 dk inceleme + talimat; senin 15 dk | Orta |
| 3 | **B1 Scare submix + limiter** | Scare momentary ≈ −12 LUFS (şu an ≈ −7), master tepe ≈ −2 dBTP | E | ben 20 dk talimat; senin 30–40 dk; ölçüm 20 dk | Orta |
| 4 | **A2 PP + sis + karanlık köşeler** | Köşeler siyaha gömülmez, tek ton (sepya) kırılır, fener ışını görünür | E | ben 20 dk talimat; senin 30 dk | Orta |
| 5 | **G Fragman modu** | `mahzen.FragmanModu 1` ile temiz, sabit görüntü; Shipping'de kod yok | K | ben 1–1,5 sa | Düşük |
| 6 | **D Karakter sahnesi parametreleri** | Yüz yakın çekimi ≤ ~0,5 sn net, geri kalanı siluet/DOF; model kusuru gizli | K+E | ben 45 dk; senin 20 dk | Orta |
| 7 | **E Arayüz** | Tek yazı tipi ailesi, 1080p'de DPI 1.0, pil göstergesi 48 px güvenli alan, ≥ 18 px yazı | E | ben 20 dk talimat; senin 1–1,5 sa | Düşük |
| 8 | **B2 JS_Tiz low-pass** | 4 kHz üstü tonal enerji ≥ 10 dB düşer (ffmpeg ile ölçülür) | K+komut satırı | ben 30 dk (editör kapalı) | Orta |
| 9 | **B3 Ambiyans orta/yüksek katman** | Ambiyans −30…−24 LUFS içinde, 500 Hz üstü payı artmış | E | ben 15 dk talimat; senin 30 dk (ses seçimi) | Düşük |
| 10 | **F Dekor ilk 3 oda** | Her odada 1 odak + 3–5 nesne, decal ≤ 8, FPS düşüşü < ölçülen bütçe | E | ben 30 dk talimat; senin 2–3 sa | Orta |

---

## 1 — A1. El feneri SpotLight (en yüksek etki)

**Gözlem (08.11 kaydı):** Fener lekesi her karede görünüyor ve iki sorunu var: (a) kenarı sert, neredeyse kesilmiş bir daire,
(b) içinde eş merkezli halkalar. Halkalar `NarrowComplex_IES` profilinden geliyor olabilir (13.10 haline dönerken koydum; sebep **kanıtlanmadı**).
Fener şu an: şiddet 20000, koni 30/60, `NarrowComplex_IES`, source radius 3, 5200 K, att. 2600 (yedek: `docs/fener_onceki_degerler_08_11.json`).

**Hedef:** Aynı noktadan alınan karede (a) lekenin kenarı 6–10 px'lik yumuşak geçiş, (b) halka yok.
**Yöntem (hepsi editör, `QuantumSpotLight`; Aşama 1 §1 tablosuyla):**
1. IES'i `Narrow1000_IES` (düz profil) ile karşılaştır — halkalar gidiyorsa sebep IES. (1 dk)
2. Inner/Outer koniyi 8 / 50'ye yaklaştır (şu an 30 / 60; iç koni büyük olduğu için kenar geç yumuşuyor). **Doğrulanmalı**, çünkü 13.10 hali kullanıcı onayıyla seçilmişti ve koni ışık erişimini etkiler.
3. Source Radius 3 → 8, Soft Source Radius 3.
4. Işık fonksiyonu `M_FenerCookie`: merkezden kenara radial düşüş × çok hafif noise (Aşama 1 §1 adımları). `r.LightFunctionAtlas.Size=8` **doğrulanmalı**.
5. Her değişiklikte aynı duvara/aynı mesafeden kare al (4 kare yan yana).

**Risk:** Karanlık şikâyetiyle çelişebilir (daha dar/yumuşak ışık daha az aydınlatır). Bu yüzden şiddeti ve `FenerPili` ana şiddetini birlikte not et; `mahzen.FenerYereOran` ile yer dolgusu dengeler.

## 2 — C. Etkileşim ipucu hatası

**Bulgu (Aşama 5 §1b):** Kapılar `BPC_EtkilesimVurgu`'da overlap tabanlı yolu kullanıyor (koni kontrolü yok). 08.11 kaydında "Q Aç: ..." ipucu bakılan şey kapı değilken de görünüyor.
Bu oturumda grafikte şunları gördüm: `Is Overlapping Actor` (2 adet), `Find Nearest Actor`, `Get All Actors with Tag`, `Actor Has Tag` (5 adet), `Get Component by Class (MeshComponent)`, `Sphere Trace` (2), `Line Trace` (1), `Get Box`.
**Henüz neden kanıtlanmadı.** Aday nedenler: (1) kapı dalı koni/iz sürme olmadan "en yakın kapı overlap'te" ise ipucu gösteriyor; (2) menü/jumpscare'de bileşenin durdurulması ipucu widget'ını gizlemiyor (jumpscare'de `EtkilesimBilesenleriniDurdur` var, menüde yok).

**Hedef:** (a) Kameradan kapıya iz çekince çarpan aktör kapının kendisi değilse ve kapı görüş konisinde değilse (dot < 0.8) ipucu görünmez; (b) ana menü ve jumpscare sırasında widget `Collapsed`; (c) menzil dışında `Collapsed`.
**Adımlar:** önce `BPC_EtkilesimVurgu` Tick zincirini çıkaracağım (okuma, değişiklik yok) ve gerçek nedeni yazacağım. Sonra düzeltme talimatı veya (onayınla) MCP ile uygulama.
**Risk:** Etkileşimin kendisi (Q basınca kapı açılması) başka yolda (`EtkilesimSunucu`); ipucu görünürlüğü ile etkileşim koşulunu **ayrı** tutacağım, kapı açılışını kırmayacağım. Co-op'ta yerel oyuncu kontrolü.

## 3 — B1. Scare submix + limiter

Aşama 3 §4.1–4.2 adımları aynen geçerli. **Doğrulanmalı:** `SubmixEffect_Dynamics` Threshold birimi, High Pass efekt varlığı.
**Hedef:** Oyun kaydını (ffmpeg `ebur128`) aynı yöntemle yeniden ölç: scare momentary −12 ±2 LUFS, örnek tepe ≤ −2 dBFS.
**Risk:** Limiter look-ahead gecikmesi flaş+vuruş eşzamanını kaydırabilir; kulakla test, gerekirse look-ahead kapat.
Ölçüm için yeni bir 60 sn'lik `mahzen.JumpscareDongu` kaydı gerekir (senin kaydın).

## 4 — A2. PP + sis + karanlık köşeler

Hedef (görsel, ölçülebilir olan): `PostProcessVolume` tablosunun güncel hali; aynı 3 noktadan (hol sonu, oda köşesi, kız yakınken) önce/sonra kare.
Sırayla: saturation 0.42→0.55–0.7, shadows hafif soğuk / highlights hafif sıcak gain, grain 0.35→0.2, fringe 0.5→0.25, AO 0.6, SkyLight 0.3'te kalsın (doğrula), köşelere oda başı 2–4 gölgesiz dolgu ışığı, `ExponentialHeightFog2` yoğunluk/uzaklık/saçılma (Aşama 1 §3 tablosu).
**Bağımlılık:** Pozlama kararı (test #3); `Pozlama` modu seçilmeden PP değerleri yanıltıcı olur. Fener halesi/bloom bugün 0.04'e indi: sis ışın etkisi (volumetric scattering) artınca bulut hissi geri gelebilir, bu yüzden önce A1.
**Risk:** Her ışık/sis artışı GPU maliyeti; `stat unit` ölçümü şart. `DefaultScalability.ini` önerisi (Aşama 1 §3) bu adımda `EffectsQuality` gruplarıyla yazılır (`BaseScalability` çakışması **doğrulanmalı**).

## 5 — G. `mahzen.FragmanModu` tasarımı (yalnızca non-shipping)

**Davranış:** `mahzen.FragmanModu 1` açıldığında:
1. HUD gizlenir: pil göstergesi, etkileşim ipucu, mod başlığı (`AModAtmosferi::ModBasligiGoster` çıktısı), debug yazıları. Yöntem: `UZorlukHudGizleyici` kalıbı (`UWorldSubsystem` + `FTSTicker`; widget'ları `Collapsed` yapıp kapanışta eski `Visibility`'e döndürür).
2. Pozlama sabit: `mahzen.Pozlama 1` (manual+bias) + önceki değeri sakla.
3. Sarsıntı/titreme kapalı: `mahzen.JsSarsintiCarpani 0`, `mahzen.FenerPilTitreme 0`, `ModAtmosferi` `TitremeGenligi` çarpanı 0 (kız yakınken fener titremesi için ayrı bayrak **doğrulanmalı**), `mahzen.FlasAzalt 1`.
4. Mikrofon algılama kapalı: `mahzen.MikAlgila 0`; `mahzen.JumpscareDongu 0`.
5. Kapanışta tüm CVar'lar kaydedilen değerlere döner (sızıntı olmasın).
**Kod:** yeni `MahzenFragman.h/.cpp`, tamamı `#if !UE_BUILD_SHIPPING`; mevcut dosyalara **dokunmadan** (yalnız CVar okur/yazar, `IConsoleManager::FindConsoleVariable`). Yeni `UFUNCTION/UPROPERTY` yok, replikasyon yok. CVar yerel (her makinede ayrı).
**Test:** FragmanModu 1 → HUD yok, mod başlığı yok, kamera titremesi yok; 0 → hepsi geri. Shipping derlemesinde komut yok.
**Risk:** Düşük; tek risk CVar adlarının doğru olması (hepsi bu oturumda grep'lendi). Yeni .cpp eklenince **unity build çakışması** çıkabilir (daha önce LobiDurumu/OyunDurumu'nda oldu); anonim namespace isimleri benzersiz olacak.

## 6 — D. Karakter sahnesi (yüz yakın çekimi)

**Mevcut durum:** `JsVaryantlar` mekanizması var (`OnSureCarpani`, `EfSureCarpani`, farklı ses) ama dizi boş; siluet (`bFlasSiluet`), seçici renk, DOF, "önce normal yüz" evresi kodda; `FlasSure1/2/3` (0.28/0.10/0.5 sn), `YuzMesafesi`, `KafaKemigi` ayarları `MyCharacter.h`'de. "Mushy" yüz dokusu: 4K yüz çalışması (Blender v2) **UE'ye aktarılmadı**; model yükseltmesi ayrı iş (bu yol haritasının dışında).
**Hedef:** Yüz net görünme süresi ≤ ~0,5 sn (şu an ölçülmedi; `mahzen.JsSureRapor` ve bir kayıtla ölç), kadraj parametreleri 2–3 varyantta farklı.
**Adımlar (K+E, çoğu BP varsayılanı):** `JsVaryantlar`'a 3 eleman (kısa/orta/uzun net süre), `YuzMesafesi` varyant başına küçük sapma (**doğrulanmalı**: bu alan varyant yapısında yok, kodla eklenirse küçük bir `FJsVaryantAyari` alanı gerekir), karanlık/siluet oranı (`mahzen.JsGorunum`). Kapanma/ses fade'i (2.C) test sonucuna bağlı.
**Risk:** Orta; scare zinciri hassas (imzalara dokunulmaz, yalnız değer/dizi). Co-op: varyant yalnız kurbanın ekranında seçilir (replike değil).

## 7 — E. Arayüz

Editör işi, Aşama 5 §1 ve bugünkü gözlem: zorluk ekranı `F_Mahzen` kullanıyor; menü ve ayarlar ekranının yazı tipi ailesi **doğrulanmalı**.
**Hedef:** Tek ailede (başlık: `F_Mahzen`; gövde: okunaklı sans, `ğüşıİöç` kapsamı doğrulanmış) tüm menüler; DPI eğrisi 1080p'de 1.0; pil göstergesi sol-alt 48 px içeride, yazı ≥ 18 px, düşük pilde biçim ipucu (yanıp sönme + `!`).
**Kod (isteğe bağlı, küçük):** `UFenerPiliWidget::DusukPil(bool)` `BlueprintImplementableEvent` (Aşama 5 §1d) — yeni `UFUNCTION`, tam derleme; **senin onayınla**, yoksa animasyon yalnız BP'de.
**Risk:** Düşük; Ayarlar ekranına 4 yeni satır (Aşama 1–2) aynı turda yapılırsa çift iş olmaz.

## 8 — B2. `JS_Tiz` low-pass

`SesKaynak/` kaynak wav → ffmpeg `lowpass=f=3500` (+ gerekirse `-af alimiter`) → ffmpeg ile ölçüm (4 kHz üstü bant) → `UnrealEditor-Cmd -run=pythonscript` ile içe aktarma (bugün kahkaha seslerinde başarıyla yaptım; MCP içe aktarma çöker). **Editör kapalı olmalı.**
**Risk:** Orta (`replace_existing`; eski `.uasset` yedeği `eski_uasset/` kalıbıyla alınır). Çınlama (`JS_Cinlama` 3.9 kHz) **tasarım gereği** kalır.

## 9 — B3. Ambiyans orta/yüksek katman

`AAmbiyansTesadufi` kodu hazır ama haritada **aktör yok ve `Sesler` boş**. Bugünkü değişiklikle Hayalet'te kısık/seyrek çalacak şekilde moda bağlandı.
**Hedef:** Kayıtta 500 Hz üstü payı ≥ −18 dB (şu an −24); tesadüfi sesler Takipçi/Agresif'te duyuluyor, kahkaha sürerken ve kız 900 cm içindeyken çalmıyor.
**Editör:** `AmbiyansTesadufi` sürükle (1 adet), 5–10 kısa ses (kapı gıcırtısı, damla, tahta çatırtısı), her birinde `SC_Ambiyans`; Aşama 3 §4.3 değerleri. **Bağımlılık:** 3.3 (Sound Class) ve test #14.
**Risk:** Düşük (yerel, RPC yok).

## 10 — F. Dekor, ilk 3 oda

Seçim gerekçesi: oyuncunun en çok zaman geçirdiği yer (08.11 kaydının tamamı koridor), ilk izlenim ve düşük risk.
1. **Hol/Koridor (Merdiven-Koridor satırı):** odak = tavandaki titreyen lamba (zaten var). Hikâye: (a) çarpık tablo (mevcut tablolardan biri), (b) korkuluğa asılı mont, (c) basamakta tek sıra ıslak ayak izi decal'i, (d) duvarda boy çizgileri, (e) kopmuş duvar kâğıdı şeridi decal'i. Decal ≤ 8; tek hareketli unsur = lamba.
2. **Çocuk odası:** odak = ortada tek kız bebek; (a) tebeşir "evimiz" çizimi (yüzü silinmiş), (b) kırık müzik kutusu, (c) boş ranza, (d) pencere önünde küçük ayakkabılar, (e) küçük el izi decal'i.
3. **Lavabo:** odak = çatlak ayna; (a) tek hareketli unsur = akan musluk, (b) lekeli küvet perdesi, (c) kanlı el izi, (d) yere dökülmüş ilaç şişesi, (e) ayna üstü buğu yazısı.
**Önkoşul (doğrulanmalı):** Outliner'da `Dekor_<Oda>_*` süz; odanın zaten dolu olup olmadığı. "Ekle" yerine "sadeleştir" çıkabilir. Mevcut nesne listesini MCP ile **salt okuma** yapıp çıkarabilirim (onayınla).
**Kurallar:** küçük eşyada çarpışma+nav kapalı; kapı ağzına/merdiven başına yok; üst kat ikizi `_2` (+293 z); yeni gölgeli ışık yok.
**Test:** her odada fener açık/kapalı kare, `stat unit`, kız yolu (Show→Navigation).

---

## Onay isteyeceğim noktalar (Adım 3 öncesi)
1. **Sıra:** yukarıdaki sırayı mı izleyeyim? Hangi maddeler kapsam dışı?
2. **BP/materyal düzenlemesi:** editör talimatı mı yazayım, yoksa MCP ile ben mi uygulayayım (madde 2, 4, 6 için)?
3. **`DusukPil` BlueprintImplementableEvent** (yeni UFUNCTION, tam derleme): ister misin?
4. **Replikasyon:** hiçbir madde `Server/Client/NetMulticast` veya `Replicated` değişkene dokunmuyor. Tek ilgili bilinen sınır: Hayalet solması co-op istemcide görünmez (yerel materyal); onu çözmek replikasyon gerektirir, **onay istemeden yapmayacağım**.
5. **Fener şiddeti / koni** değişimi 13.10 onaylı halin üstüne olacak; geri dönüş için mevcut JSON yedeği yeterli mi?
