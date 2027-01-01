# Dekor kontrol listesi (AA cila paketi, Aşama 4)

**Bu belge bir yönergedir, uygulama değildir.** Dekor yerleştirmek editör işidir (binary harita/asset), bu yüzden hepsi
"editörde yapılacak" olarak yazıldı. Oda adları kodda (`AnahtarDagitici`, `MahzenHarita`) ve proje notlarında geçen adlardır;
**haritadaki gerçek oda sınırlarıyla karşılaştırıp doğrulayın.** Daha önce proje notlarında kayıtlı kullanıcı geri bildirimi bu listenin temel kuralıdır:

> **Bir odada tek anlatı + tek odak noktası. Rastgele serpiştirilmiş küçük eşya yok** ("çok fazla gereksiz eşya" ve "amatör" geri bildirimleri).

## 0. Genel kurallar

1. Her odada: **1 odak noktası** (oyuncunun ilk baktığı yer, tercihen ışıkla vurgulu) + **3–5 hikâye nesnesi** (odak noktasını destekler, tek başına "eşya" değil "olay" anlatır).
2. Hikâye üç katmandan okunur: **ne oldu** (nesne), **ne zaman** (kan/küf yaşı, mum erimişliği), **kim** (kıyafet, oyuncak, isim). Her nesne bunlardan birini taşımalı.
3. Etiket ve klasör kuralı (mevcut): `Dk_` öneki, `Dekor_<Oda>_<ad>`, klasör `Oda_Dekor/<Oda>`. Üst kat ikizi `_2` (+293 z). Silmeyi kolaylaştırmak için hep etiketle.
4. Küçük eşyalarda **çarpışma ve navmesh etkisi kapalı** (kız ve oyuncu takılmasın). Büyük eşyalar kapı ağzına, koridora ve merdiven başına **konmaz** (geçmişte `Tapinak_Vazo`, `Depo_Raf2_2` kapı ağzına düşmüştü).
5. **Işık ve dekor birlikte tasarlanır**: odak noktası ışık alır, kalan oda karanlıkta kalır (bkz. `AA_ASAMA1_RAPORU.md` §4 gölgesiz dolgu ışıkları). Gölgeli ışık sayısını artırma (performans bütçesi).
6. Oyuncunun **izleyebileceği tek hareketli/sesli unsur** oda başına en fazla 1 olsun (sallanan lamba, damlayan su). Fazlası jumpscare'in gücünü azaltır.
7. Her eklemeden sonra: PIE'de odaya gir, **fener kapalı ve açık** iki bakış, kapıdan bir kare, kızın yürüyüş yolu engellenmiyor mu (`stat`/navmesh gösterimi), FPS (`stat unit`).

## 1. Oda bazlı öneriler

| Oda | Odak noktası | 3–5 hikâye nesnesi | Decal türleri |
|---|---|---|---|
| **Giriş / Hol (başlangıç)** | Karşı duvardaki tek ışıklı kapı | (1) yarım açık bavul/çanta (birisi hızlı çıkmış), (2) devrik askılık + yere dökülmüş mantolar, (3) sürüklenme izi kapıya doğru, (4) kırık ayna parçaları, (5) yerde bırakılmış tek bir ayakkabı | Sürüklenme kanı, çamurlu ayak izi, ayna çatlağı |
| **Güvenlik odası** | CCTV monitör duvarı | (1) devrilmiş sandalye, (2) soğumuş bardak + dökülmüş içecek, (3) monitörde donmuş kare (zaten ekran sistemi var), (4) kapıya yığılmış dolap (içeriden barikat), (5) duvara yazılmış vardiya çizelgesi, son satır silinmiş | Elle kan izi (kapı kolunda), kablo yanığı |
| **Mutfak** | Masadaki "son öğün" (mum + yarım yenmiş yemek) | (1) devrik kova + kan, (2) sofra tek kişilik değil iki kişilik, biri devrik, (3) asılı tavalardan biri düşmüş, (4) açık buzdolabı kapısı (içi boş, ışık yanıyor), (5) kapı önünde pençe izleri | Pas/sızıntı, yemek lekesi, sürüklenme kanı |
| **Ofis** | Masa üstü lamba ve açık dosya | (1) devrilmiş sandalye, (2) yere dağılmış kâğıtlar (okunabilir bir ipucu: not), (3) kasa/dolap zorlanmış, (4) duvarda "aranan kişi" panosu, (5) kahve fincanı ve soğumuş kahve | Kâğıt lekesi, kan sıçraması |
| **Salon** | Ocak/şömine ve üstündeki aile fotoğrafı | (1) fotoğrafta bir yüz kazınmış, (2) tek koltuk perdeye dönük, (3) yanık halı, (4) saat durmuş (belirli bir saat), (5) açık kalmış radyo/TV | Is/kurum, yanık izi, su lekesi |
| **Kütüphane** | Ortada açık kitap + mum | (1) rafta tek boş yer, (2) yere düşmüş kitaplar bir yola dizilmiş (yönlendirme), (3) merdivenli raf devrik, (4) not defteri sayfaları kopmuş, (5) şömine kapağı kurum içinde | Mürekkep lekesi, toz/örümcek ağı |
| **Yatak odası** | Düzgün yapılmış tek yatak | (1) yatakta insan şekli çökük ama boş, (2) komodinde yarım içilmiş bardak ve ilaç, (3) duvara yaslı çıkarılmış tablo, (4) dolap aralık (içinden bir parça kumaş sarkıyor), (5) yastık kenarında saç teli/leke | Hafif kan lekesi, ıslak ayak izi |
| **Çocuk odası** | Ortada tek oyuncak (kız bebek) | (1) oyuncak sırası dağınık ama bir tanesi hizalanmış, (2) renkli tebeşirle duvara çizilmiş "evimiz", çizgiler yüzü silinmiş, (3) beşik/ranza boş, (4) kırık müzik kutusu, (5) pencere önünde küçük ayakkabılar | Tebeşir çizgi, parmak izi (küçük el), ıslak iz |
| **Tapınak (ritüel odası)** | Zemindeki ters pentagram ve sunak | (1) 5 uçta mum kümeleri (mevcut), (2) sunakta kitap/kafatası (mevcut), (3) devrik sıralar (mevcut), (4) duvarda sembol dizisi (oyuncuya yön), (5) zincirli bir sandalye | Ritüel decal (`MI_KanYazi_Ritual`), mum balmumu damlası, kan çizgisi |
| **Depo** | Ortada üstü örtülü bir yığın | (1) kilitli sandık (anahtara bağlanabilir), (2) devrik raflar, (3) soğuk hava/su damlası, (4) iş eldiveni ve kırık kilit, (5) etiketli kutular (bir etiket el yazısı) | Pas, su sızıntısı, yağ lekesi |
| **Lavabo** | Çatlak ayna | (1) musluk akıyor (tek hareketli unsur), (2) küvet perdesi kapalı ve arkası lekeli, (3) duvarda kanlı el izi, (4) yere dökülmüş ilaç şişesi, (5) ayna üzerinde buhar yazısı | Buğu yazısı, su birikintisi, kan |
| **Merdiven / koridor** | Tavandaki titreyen lamba | (1) korkuluğa asılı bir mont, (2) basamakta tek sıra ıslak ayak izi, (3) duvarda ölçü kaydı (boy çizgileri), (4) kopmuş duvar kâğıdı şeridi, (5) tablo çarpık | Kâğıt soyulması, küf, sürüklenme izi |

**Doğrulanmalı:** (a) Salon/Kütüphane/Yatak/Çocuk/Depo/Lavabo odalarının haritadaki sınırları (notlarda Poly Haven yerleşimi 9 oda diyor, ad listesi `AnahtarDagitici` ile örtüşüyor ama kat başına). (b) Hangi nesnelerin zaten var olduğu: eklemeden önce `Outliner` → `Dekor_<Oda>_*` süz; çoğu oda zaten dolu ("Yatak zaten dolu" notu var). **Ekleme yerine sadeleştirme** gerekebilir.

## 2. Decal rehberi (mevcut sistemle)

Mevcut varlıklar: `M_Kir_Decal` (parametreler Maske, Opaklik, Renk) + `MI_Kir_Leke/Leke2/Sizinti/Pas`, `MI_KanYazi_Ritual`, ambientCG `Leaking*` decal setleri (`M_ACG_Decal`: Renk/Normal/Roz/Opaklik/OpaklikCarpan). **Sahnede görsel doğrulanmadı** (notlara göre).

| Tür | Nerede | Boyut ipucu | Not |
|---|---|---|---|
| Kan sıçraması / sürüklenme | Zemin, kapı önü | 80–250 cm, yönlü (sürüklenmede uzun) | Her odada **en fazla 1–2**, kız hareketinin gösterdiği yönde |
| Pas / su sızıntısı | Tavan köşesi, boru altı, duvar dibi | 60–200 cm dikey akış | Depo, mutfak, lavabo |
| Küf / nem | Dış duvar, tavan | 100–300 cm | Soğuk odalar (kütüphane, merdiven) |
| Is / yanık | Şömine, mum çevresi | 50–150 cm | Salon, tapınak |
| El / ayak izi | Kapı kolu, zemin, duvar | 15–40 cm | Küçük, tekrar eden dizi (3–5 adet), tek sıra |
| Tebeşir / yazı | Duvar | 100–250 cm | Çocuk odası, tapınak |
| Duvar kâğıdı soyulması | Duvar alt kenarı | 40–120 cm | Koridorlar |

Teknik kurallar: Decal **Fade Screen Size** düşük, duvar decal'inde `Decal Size X` (derinlik) 8–16 cm (ince; arkasındaki yüzeye taşmasın). **Duvara konan ritüel decal'i yeşil dikdörtgen çıkıyordu**, bu yüzden duvarda doğrulamadan kullanma. Decal sayısını oda başına ≈ 8'le sınırla (her biri ek çizim maliyetidir, ölçmeden bütçe vaadi yok).

## 3. Vertex paint ile doku karıştırma (malzeme şeması ve adımlar)

**Amaç:** Aynı duvarda/zeminde temiz → kirli/yıpranmış geçişini decal olmadan, düşük maliyetle elle boyayarak vermek.

### 3a. Şema: `MF_VertexKarisim` (Material Function)
```
Girişler : BaseColor_A, BaseColor_B (temiz / yıpranmış), Normal_A, Normal_B, Rough_A, Rough_B,
           Height_A, Height_B (ikisi de 0–1), KarismaKontrast (scalar, varsayılan 0.35)
Maske    : VertexColor.R  → A↔B karışımı (ana kir/yıpranma)
           VertexColor.G  → ek koyulaştırma (kir/is)
           VertexColor.B  → ıslaklık/kan (Roughness düşür + hafif koyulaştır)
Karışım  : Alpha = HeightLerp(Height_A, Height_B, VertexColor.R, KarismaKontrast)   ; doğal, sert olmayan geçiş
           BaseColor = Lerp(A, B, Alpha) * (1 - 0.5*VertexColor.G)
           Roughness = Lerp(Rough_A, Rough_B, Alpha) * (1 - 0.6*VertexColor.B)
           Normal    = BlendAngleCorrectedNormals(Normal_A, Normal_B, Alpha)   ; Lerp+Normalize da olur
Çıkışlar : BaseColor, Normal, Roughness
```
`HeightLerp` Epic'in `Texturing/HeightLerp` fonksiyonudur (varlık adı/yolu **doğrulanmalı**, yoksa `Height + Alpha` ile `Saturate((Alpha - ...)/Kontrast)` elle kurulur).

### 3b. Editörde adımlar
1. İçerik Tarayıcı → `Content/AmbientCG` (veya `Content/Materyal`) → sağ tık → **Material → Material Function** → `MF_VertexKarisim`. Yukarıdaki girişleri `FunctionInput` düğümleriyle, çıkışları `FunctionOutput` ile kur.
2. Wall/zemin master'ı seç: duvarda `M_Duvar_KagitLambri` (notlara göre prosedürel, konuma göre blend), zeminde `M_ACG_WorldZk`. Önce **yedekle** (`Yedek` klasörü kuralı).
3. Master'ın içinde A/B için iki doku kümesi bağla (A: temiz lambri/zemin, B: soyulmuş sıva/kirli beton, ambientCG `Concrete*`/`PaintedPlaster*`) → `MF_VertexKarisim` çağır → sonuçları BaseColor/Normal/Roughness'a bağla. Prosedürel konum blend'i varsa **VertexColor'u ek bir çarpan** olarak ekle, ezmesin.
4. Materyal Details → **Used with**: gerekmez; `VertexColor` düğümü her statik mesh'te çalışır. Mesh'in **Vertex Color** kanalı olmalı: Statik Mesh Editor → Build Settings → *Remove Degenerates*; boyama için mesh'te yeterli köşe yoğunluğu gerekir.
5. Haritada duvar/zemin aktörünü seç → **Modes (Shift+5) → Mesh Paint → Vertex → Colors**. Fırça: Radius 200–400, Strength 0.3–0.5, Falloff 0.7; **Channel: R** ile kirli/yıpranmış bölgeyi boya, G ile is, B ile ıslaklık/kan. `Swap/Fill` ile temizle.
6. Boyama *per-instance* olarak bileşene yazılır; **Level'i kaydet** (Ctrl+S). Büyük duvar mesh'lerinde (az köşeli) boyama bulanık/blok görünür: o durumda mesh'i Modeling Mode → **Subdivide/Tessellate** ile bölün (ya da boyamak yerine decal kullanın).
7. Doğrulama: PIE'de fener açık ve kapalı iki kare; boyalı geçiş keskin mi, flicker var mı.

### 3c. Dikkat edilecekler (doğrulanmalı)
- **Duvar mesh'lerinin köşe yoğunluğu**: BSP/küp duvarlar 8 köşelidir; vertex paint orada işe yaramaz. Önce birkaç duvarda dene.
- **Nanite**: Nanite mesh'lerde vertex color desteği ve boyama davranışı 5.6'da ayrıca doğrulanmalı (`r.Nanite` ve mesh ayarı).
- **Mesh Paint'in World Partition / OFPA ile etkileşimi**: boyanmış bileşen verisi aktör paketine yazılır; paket sayısı artar ve kayıt sırasında yeniden yazılır (ölçmeden vaadi yok).
- **Performans**: vertex paint ek çizim çağrısı getirmez (aynı malzeme, ek doku örneklemesi var: A+B setleri ≈ 2× doku okuması). Düşük kalitede B setini 1K/512'ye ve `Roz` kanalını paylaşımlı yap.
- **Kullanıcı bellek notu (VRAM/RAM azaltma, 268 doku 2K/1K):** yeni B dokuları ekleyince VRAM bütçesine bak.

## 4. Oda bitirme kontrolü (kopyala-yapıştır)
- [ ] Tek odak noktası ve ışığı var
- [ ] 3–5 hikâye nesnesi, hiçbiri kapı/geçit/merdivende
- [ ] Küçük eşyalarda çarpışma+nav kapalı, etiket `Dekor_<Oda>_*`
- [ ] Decal ≤ 8, ritüel decal duvarda değil
- [ ] Gölgeli yeni ışık eklenmedi (ya da `IsikButcesi` ile uyumlu)
- [ ] Üst kat ikizi (`_2`, +293 z) güncellendi
- [ ] PIE'de fener açık/kapalı kare + FPS (`stat unit`)
- [ ] Kızın yolu açık (navmesh, `Show → Navigation`)
