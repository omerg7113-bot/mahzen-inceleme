# Cila Madde 2 — Etkileşim ipucu hatası (inceleme + senin editör adımların)

Hazırlanış 08.11.2026. **Hiçbir şey değiştirilmedi** (yalnız `BPC_EtkilesimVurgu` ve `EtkilesimSunucu.cpp` okundu).
Dosya: `Content/assetler/Etkilesim/BPC_EtkilesimVurgu` (oyuncu `BP_FirstPersonCharacter` üzerindeki bileşen, `EtkilesimVurgu`).

## 1. Neden hata oluyor (kanıtlı)

`Olay Tick` zinciri her karede şu sırayla `BulunanAktor`'u arıyor:

1. `Sphere Trace By Channel` (fener/kamera yönü) → vurulan aktör → `Set BulunanAktor` (**bakış tabanlı, doğru yol**).
2. Geçersizse ikinci `Sphere Trace`.
3. Hâlâ geçersizse `Get All Actors with Tag` + `For Each Loop`: **kapı olmayan** nesneler (anahtar, kasa, mühür vb.) için menzil (`EtkilesimMenzili`) + `Line Trace` + skor (`EnIyiSkor`). Bu da bakış/iz tabanlı.
4. Hâlâ geçersizse (`Is Valid(BulunanAktor)` = false → `Else`): **`Get All Actors Of Class` → `Find Nearest Actor` (merkez = oyuncu konumu) → `AND( Is Valid(en yakın), Is Overlapping Actor(en yakın, oyuncu) )` → `Set BulunanAktor`**
   (`K2Node_CallFunction_14` → `_55` → `_58` → `K2Node_IfThenElse_15` → `K2Node_VariableSet_20`).

**4. yol bakışı hiç denetlemiyor:** oyuncu herhangi bir kapının tetik kutusunun (overlap) içindeyse, en yakın kapı, **nereye baktığına bakılmaksızın** hedef oluyor.
Sonuç: tavana/zemine/duvara bakarken bile "Q Aç: Koridor" yazısı çıkıyor.

**Aynı sebep konturu da kaydırıyor:** `BulunanAktor` → `Set Hedef` → `Set HedefMesh` → `Set Render Custom Depth(true)` zinciri bu yanlış kapıya çalışıyor.
Yani 08.11 kaydında "Aç: Merdiven" yazarken konturun başka (yakındaki) bir kapının kenarında çıkması, 4. yolun **en yakın kapıyı** seçmesi, baktığın kapıyı değil.
(Kasa/anahtar konturları başka yoldan geliyor, bu inceleme onları kapsamıyor.)

**Neden yanlış kapıda basınca da çalışmıyor:** `EtkilesimSunucu.cpp` (`OlayCagir`, ~satır 625–655) yerel oyuncunun basışında zaten **40° görüş konisi** denetliyor
(`GorusKonisiDerece = 40`, kapı gibi büyük nesnelerde "gözün baktığı yöne en yakın sınır kutusu noktası"). Konisi dışındaki kapıda Q hiçbir şey yapmıyor,
log'a `gorus konisi disinda ... yapilmadi` yazıyor. Yani ipucu **yalansöylüyor**: "Aç" diyor, açmıyor.

**Menü/jumpscare sırasında ipucu:** bu kısım kodda ele alınmış durumda (jumpscare'de `EtkilesimBilesenleriniDurdur` + her kare süpürme `MyCharacter.cpp:411+`, zorluk ekranında `UZorlukHudGizleyici`).
Videolarda menü/jumpscare'de görülen yazılar bu yollardan önceki sürüme ait olabilir; **test bekliyor** (test listesi #26–27).

## 2. Önerilen düzeltme (iki seçenek)

Amaç: ipucu (ve kontur) **yalnızca Q'nun gerçekten çalışacağı koşulda** görünsün. En doğrusu, sunucudaki denetimin **aynısını** ipucu tarafında kullanmak.

### Seçenek A (önerim): küçük C++ yardımcı + Blueprint'te tek düğüm
- C++: `EtkilesimSunucu.h/.cpp` içine **replikasyonsuz, RPC'siz, `static` BlueprintPure** bir fonksiyon:
  `static bool EtkilesimGorusKonisindeMi(const UObject* DunyaBaglami, AActor* Hedef, float Derece = 40.f)`
  (yerel oyuncu denetçisinin bakışını alır; `OlayCagir`'daki hesabın **birebir kopyası**: gözden bakış yönüne en yakın sınır-kutusu noktası, `cos(Derece)`).
  Çalışan zincire (`OlayCagir`) **dokunulmaz**; kod tekrarı yerine `OlayCagir` isterse sonra bu fonksiyonu çağıracak şekilde sadeleştirilebilir (şimdi yapılmaz).
- Derleme: `DusukPil` ile **aynı derlemede** (editör bir kez kapanır). Yeni `UFUNCTION` = tam derleme.
- Risk: düşük. Yalnızca okuma/hesap. Co-op'ta her makine kendi yerel oyuncusu için hesaplar (ipucu zaten yerel).

### Seçenek B: yalnız Blueprint (C++ yok)
Kapı merkezinden (`Get Actor Location`, menteşede) gözden ölçülen açı kullanılır; kapının geniş tarafına bakınca koni kaçabilir, bu yüzden eşik gevşetilir (≈ 55°).
Sunucudaki 40° denetimiyle birebir uyuşmaz: bazı durumlarda ipucu görünür ama Q çalışmaz (nadir), ya da tersi. Daha az doğru.

## 3. Senin yapacakların — Seçenek A için adım adım (derlemeden sonra)

> Yalnızca onaylarsan C++ yazacağım; derleme bitince bu adımlar geçerli olur.

1. Editörü aç → İçerik Tarayıcı → `Content/assetler/Etkilesim/BPC_EtkilesimVurgu` → çift tıkla.
2. Sol üstteki **Event Graph** → grafikte `Olay Tick`'ten başlayan zincirin **en alt-sol** kısmına in (yaklaşık X = −1400…−700, Y = 2200…2400):
   `Get All Actors Of Class` → `Find Nearest Actor` → **`AND Boolean`** → **`Branch`**.
   (Düğüm adları: `K2Node_CallFunction_14`, `_55`, `_58`, `K2Node_IfThenElse_15`. Ctrl+F ile "Find Nearest Actor" aratıp bulabilirsin.)
3. Boş bir yere sağ tık → arama kutusuna **`Etkilesim Gorus Konisinde Mi`** yaz → düğümü ekle (Kategori: Etkilesim).
   - `Hedef` pinine → `Find Nearest Actor`'ın **Return Value**'sunu bağla.
   - `Derece` = **40** (varsayılan, elle yazmana gerek yok).
4. Yeni bir **`AND Boolean`** düğümü ekle (sağ tık → "AND"):
   - **A** pinine → mevcut `AND Boolean`'ın (adım 2'deki, `_58`) **Return Value**'sunu bağla.
   - **B** pinine → adım 3'teki fonksiyonun **Return Value**'sunu bağla.
   - Yeni `AND`'in **Return Value**'sunu `Branch`'ın (`K2Node_IfThenElse_15`) **Condition** pinine bağla (eski bağlantı kendiliğinden kopar).
5. **Compile** (üstte), **Save**.
6. Aynı Tick zincirinde **başka düğüm değiştirme**; 1.–3. yollar (iz tabanlı) olduğu gibi kalacak.

## 4. Test (oyunda, sen)
| # | Eylem | Beklenen |
|---|---|---|
| 1 | Bir kapının tetik alanında dur, tavana / zemine / arkana bak | "Q Aç: ..." yazısı **yok**, kapı konturu **yok** |
| 2 | Aynı yerde kapıya bak (koni içi) | Yazı ve kontur **o kapıda**; Q kapıyı açar |
| 3 | İki kapı arasında dur, birine bak | Kontur/yazı baktığın kapıda, yakın olanda değil |
| 4 | Kapıyı koni kenarında tut (≈ 40° civarı) | Yazı görünüyorsa Q çalışır; görünmüyorsa çalışmaz (artık tutarlı) |
| 5 | Çıkış: log `gorus konisi disinda` satırları | Yazı görünürken bu satır **çıkmamalı** |

## 5. Riskler
- 4. yolun asıl amacı "kapı tetik alanındaysan ipucu garanti" idi (iz kapıyı ıskalarsa). Koni şartı bu garantiyi bakış koşuluna çevirir: **kapıya bakmadan ipucu çıkmaz**, ama bu zaten sunucudaki Q kuralıyla aynı.
- Çok kapılı koridorlarda eşik sınırında ipucu ile Q arasında 1–2 kare uyuşmazlık olabilir (aynı hesap, farklı kare). Önemsiz.
- Yeni `UFUNCTION`: replikasyon yok, RPC yok, `Server/Client/NetMulticast` yok.
