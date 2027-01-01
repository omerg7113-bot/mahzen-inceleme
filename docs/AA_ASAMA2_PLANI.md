# AA cila paketi, Aşama 2 planı (scare yönetimi)

**Bu belge yalnızca plandır. Kod yazılmadı, onay gelmeden yazılmayacak.**
Kaynak: `MyCharacter.cpp` / `MyCharacter.h` (okundu, 08.11). Sayılar `MyCharacter.h` varsayılanlarıdır; Blueprint CDO'sunda
elle değiştirilmiş olabilir ("doğrulanmalı").

## 0. Zincirin yapısı (dokunmamamız gereken omurga)

```
JumpscareBaslat (sunucu, bJumpscareBekliyor ile tek sefer)        :977
  └ [JumpscareGecikmeSn > 0 ise zamanlayıcı] → JumpscareBaslatAsil  :1005   (kurbanı seçer, multicast)
      └ MulticastJumpscare (NetMulticast, Reliable)                          (herkes için kızı gizler, kurbanda sunum)
          └ JumpscareOnIsaret                                       :1204   (VaryantSec, halüsinasyon önce)
              └ JumpscareOnIsaretDevam                              :1237   (HudGizle, SesKis, fener beklentisi)
                  └ JumpscareYerelSec                               :1626
                      ├ bFlasStili → FlasYerelBaslat                :1652   (şimşek, yüz, boğma, düşme)  ← asıl sunum
                      └ aksi       → JumpscareYerel                 :1319   (eski sürüş)
                          └ JumpscareBitir                          :1518
JumpscareYerelTemizle (BlueprintCallable)                           :1293   (zamanlayıcı/ses/ışık artıklarını sıfırlar)
```

Genel kural: **JumpscareBaslat → JumpscareBitir arası imzalar, çağrı sırası ve `NetMulticast`/Server işaretleri değişmez.**
Eklemeler yeni, ayrı fonksiyonlar ve yeni `UPROPERTY`ler olur; mevcut fonksiyonlara en fazla **tek satırlık çağrı** eklenir.
Yeni `UFUNCTION`/`UPROPERTY` tam derleme ister (editör kapalı, tek turda).

## 1. Zaten var olanlar (yeniden yazılmayacak)

| İstenen | Mevcut durum | Yer |
|---|---|---|
| Kamera sarsıntısı | Var: `ClientStartCameraShake(SarsintiSinifi, SarsintiSiddeti)` ve kare başına sarsıntı; çarpan `mahzen.JsSarsintiCarpani` (0–2) | `.cpp:184`, `:1474` |
| FOV sıçraması ve geri dönüş | Var: `JumpscareFov` (65), vuruşta `FovVurus` kadar artış, bitişte `KameraTabanFov`'a dönüş | `.h:164`, `FlasTemizle` |
| Kromatik sapma + vinyet | Var: `JumpscareVinyet` (0.85), kenarda sapma | `.h:214` |
| Beklenti (scare öncesi nefes) | Var: `FlasOnSure` (1.0 sn), `JsBeklentiSesi`, `SesKis(true)` ile ambiyans/müzik kısma, istenirse fener titremesi (`bFlasOnFenerTitre`, kapalı) | `.cpp:1237-1290` |
| Flaş | Var: 2 flaş (şimşek ve yüz), `FlasSure1` 0.28 sn, gök gürültüsü (`FlasSimsekSesleri`) | `FlasGuncelle` `.cpp:1884` |
| Yüzü net göstermeme | Kısmen var: siluet (`bFlasSiluet`), seçici renk, DOF, "önce normal yüz" evresi | `FlasYerelBaslat` |
| Varyasyon (kısmi) | Var: `VaryantSec()` iki varyantı **dönüşümlü** seçer (A/B), süre/dönüşüm anı/dutch roll yönü rastgele; çığlık **art arda aynı olmaz** (`FlasSonCiglik`) | `.cpp:1188`, `:1947` |
| Erişilebilirlik (kod) | Var ama menüye bağlı değil: `FlasAzaltMi()` (ini `[Mahzen] FlasAzalt` veya `mahzen.FlasAzalt`), `mahzen.JsTitremeAzalt`, `mahzen.JsSarsintiCarpani` | `.cpp:66-87` |
| Ses kısma | Var: `SesKis` / geri getirme (`KisKayit`) | `.cpp:1085` |

## 2. Gerçekten eksik olanlar ve öneriler

Her maddede: **ne**, **nasıl (küçük ve ayarlanabilir)**, **zincire etkisi**, **risk**.

### A. Scare tipi varyasyonu (şu an yalnızca 2 varyant, ses seti aynı)
- **Ne:** Her varyant için ayrı "ses + zamanlama" seti. Örn. `FJsVaryantAyari { float OnSureCarpani; float FlasCarpani; TObjectPtr<USoundBase> VurusSesi; TObjectPtr<USoundBase> BeklentiSesi; }` dizisi (en az 3 kayıt), seçim `VaryantSec()` içinde **art arda aynıyı seçmeden** (mevcut `SonVaryant` mantığının 3+ kayıtlı genellemesi).
- **Nasıl:** `TArray<FJsVaryantAyari> Varyantlar` (`EditAnywhere`). Boşsa mevcut davranış aynen çalışır (geriye uyum). Seçilen indeks `OnSure` ve `JsSesCal` çağrılarında yalnızca çarpan/ses olarak okunur.
- **Zincire etkisi:** `VaryantSec` (sunucu/istemci hangisinde çalıştığı **doğrulanmalı**) ve `JumpscareOnIsaretDevam` içindeki ses seçimi. Yapı değişmez.
- **Risk: orta.** `OyunVaryant` zaten `0/1` varsayımıyla kullanılıyor (`OyunVaryant == 1` dalları, `:1245`). Genişletirsem bu dalları bozmadan **eski `OyunVaryant`'ı koruyup** yeni indeksi ayrı bir değişkene (`VaryantIndeksi`) yazmam gerekir. **Doğrulandı: `OyunVaryant` ve `SonVaryant` replike DEĞİL** (düz `int32`, `MyCharacter.cpp`'de hiç `DOREPLIFETIME` yok); varyant sunumu yerel ekranda seçiliyor. Yeni indeks de replike olmayacak, yani replikasyon onayı gerekmez.

### B. Rastgele gecikme + art arda aynı scare'i seçmeme
- **Ne:** (1) yakalanma ile jumpscare arasında `JumpscareGecikmeSn` zaten var; ona küçük rastgele sapma (`±GecikmeSapma`). (2) Tüm ses havuzlarında "son çalınanı atla" (çığlıkta var, gök gürültüsü `GurIdx` ve vuruş sesinde **doğrulanmalı**).
- **Nasıl:** `float GecikmeSapma = 0` (varsayılan 0 = bugünkü davranış). Yardımcı: `static int32 TekrarsizSec(int32 Adet, int32& Son)` (çığlıktaki kalıp ortaklaşır).
- **Zincire etkisi:** `JumpscareBaslat` içindeki `SetTimer(..., JumpscareGecikmeSn)` süresine eklenir (tek satır).
- **Risk: düşük.** Dikkat: `bJumpscareBekliyor` kapısı değişmez; yalnızca süre rastgele olur.

### C. Ses kuyruğunu söndürme (ani kesilme)
- **Bulgu:** Çoğu ses `JsSesCal` ile `PlaySound2D` (tut-bırak, handle yok) çalıyor; kesmek için handle yok. `FlasSesCal` ise `UAudioComponent`'i `FlasSesleri` listesinde tutuyor; `FlasCinlama` için yalnızca 0.2 sn `FadeOut` var (`:2179`). Sonuç: bitişte ve `JumpscareYerelTemizle`'de sesler **ani kesilir**.
- **Nasıl:** `JsSesCal`'ı `SpawnSound2D` + handle listesine çevirmeden, **yalnızca temizleme noktasında** `FlasSesleri` üzerinden `FadeOut(JsSonSonumSn, 0.f)` çağırmak (yeni `UPROPERTY` `JsSonSonumSn` = 0.6 sn). Fade'i atlamak isteyen yerler (hemen `Stop`) için `bAni` bayrağı.
- **Zincire etkisi:** `FlasTemizle` / `JumpscareYerelTemizle` içinde mevcut `Stop`/`Reset` yerine fade çağrısı. **Fade sırasında objeler yaşamalı**: `FlasSesleri` zayıf işaretçi, `FadeOut` sonrası motor kendisi yok eder (**doğrulanmalı**, `bAutoDestroy`).
- **Risk: orta-yüksek.** Temizleme, ölüm ve yeniden başlama yollarının hepsinde çalışıyor; ses sönerken yeni bir jumpscare başlarsa eski sesin yeni sunuma karışması mümkün. Önlem: yeni sunum başında kalan fade'li sesleri anında durdur. **Bu madde en çok test ister.**

### D. Scare süresi ile görüntü süresi uyumu
- **Ne:** Ses kuyruğu görüntüden uzun/kısa kalmasın. Önce **ölçüm**: her varyantın `EfSure` ve `JsHitSesi`/`JsCeneSesi` süreleri (`USoundBase::GetDuration()`) loga yazılır (yalnız non-shipping).
- **Nasıl:** `mahzen.JsSureRapor` test komutu (yeni, non-shipping). Sonra ya ses kırpılır (editörde) ya `EfSure` ayarlanır.
- **Zincire etkisi:** yok (salt okuma). **Risk: yok.**

### E. Flaşı "düz beyaz"dan yüksek kontrast + kromatik sapma darbesine çevirme
- **Ne:** Flaş anında 2–3 karelik post-process animasyonu: `SceneFringeIntensity` ani artış, `ColorContrast` yükselme, sonra geri. Mevcut şimşek ışığı kalır.
- **Nasıl:** Yeni küçük fonksiyon `FlasDarbeUygula(float Siddet)` ve `FlasGuncelle` içinde flaş anında **tek çağrı**; geri alma `FlasTemizle`'deki mevcut PP sıfırlama listesine eklenir (CCR için `bOverride_*` bayrakları zaten orada temizleniyor).
- **Zincire etkisi:** `FlasGuncelle` (`:1884`, büyük fonksiyon) ve `FlasTemizle`. **Risk: orta.** Aynı kamera PP alanlarını `UMahzenGoruntu` (pozlama/ışık kalitesi) ve `ModAtmosferi` de kullanıyor; çakışmamak için yalnızca **farklı alanlar** (fringe/contrast) yazılır ve kimin yazdığı kontrol edilir. `FlasAzaltMi()` açıkken darbe **uygulanmaz**.

### F. Kontrol kilidi (0.5–1 sn bakış/hareket sınırlama)
- **Bulgu:** `EtkilesimBilesenleriniDurdur(Kurban, true)` (`:1212`) etkileşimi zaten durduruyor; kamera ve hareket kilidi **doğrulanmalı** (`FlasYerelBaslat`'ta kontrolcü girdisi kapanıyor mu).
- **Nasıl:** Önce mevcut kilit süresini ölç; eksikse yalnızca **bakış hızı çarpanı** (tam kilit değil) `JsBakisKilidiSn` / `JsBakisCarpani` ile.
- **Risk: yüksek** (oyuncuyu hayal kırıklığına sokabilir, ağda `Kurban` kontrolcüsü). Önerim: **Aşama 2'nin sonunda, ayrı ve isteğe bağlı** yap, varsayılan 1.0 (etkisiz).

### G. Erişilebilirlik ayarlarını menüye bağlama
- **Mevcut:** `FlasAzaltMi()` ini'den okuyor ama **menüde yok**; `UMahzenKayit`'ta alan yok; `JsSarsintiCarpani` yalnızca CVar.
- **Yeni ayarlar:** (1) "Jumpscare ses seviyesi" 0–1, (2) "Ekran sarsıntısı" 0–1 (→ `mahzen.JsSarsintiCarpani`), (3) "Fotosensitivite modu" (→ `FlasAzaltAyarla`, flaş/titreme azalır).
- **Nasıl:** `UMahzenKayit`'a 3 alan ekle (eski kayıtlarda varsayılan), `UMahzenAyar`'a `JumpscareSesAyarla`, `SarsintiAyarla`, `FotosensitiviteAyarla`; `TumAyarlariUygula` ile açılışta geri yükle (ışık kalitesinde yaptığım kalıp). Jumpscare ses seviyesi `JsSesCal`/`FlasSesCal`'a **çarpan** olarak girer.
- **Zincire etkisi:** Çalışan zincire yalnızca **ses seviyesi çarpanı** (iki küçük çağrı). UI (Blueprint `W_Ayarlar`) editörde senin işin, ad kalıbı (`Sld_JumpscareSes`, `Sld_Sarsinti`, `Chk_Fotosensitivite`) ışık kalitesindeki gibi.
- **Risk: düşük-orta.** Ses çarpanı 0 olursa jumpscare sessiz kalır; alt sınır (örn. 0.2) koyarım ya da 0'a izin verip "bilerek" derim, **karar sende**.

### H. Ambiyans için "tesadüfi tek seferlik sesler" ve submix/limiter
Bu Aşama 3'ün konusu (ses sistemi); Aşama 2'ye dahil değil.

## 3. Önerilen sıra ve kapsam

| Sıra | Madde | Risk | Neden bu sırada |
|---|---|---|---|
| 1 | D (süre ölçüm komutu) | Yok | Ölç, tahmin etme |
| 2 | G (erişilebilirlik) | Düşük-orta | Yayın için şart, çalışan zincire neredeyse dokunmaz |
| 3 | B (rastgele gecikme, tekrarsız seçim) | Düşük | Küçük, varsayılan = bugünkü davranış |
| 4 | A (3+ varyant) | Orta | `OyunVaryant` varsayımlarına dikkat |
| 5 | E (flaş darbesi) | Orta | PP alanı çakışma kontrolü |
| 6 | C (ses sönümü) | Orta-yüksek | En çok test; sonda |
| 7 | F (kontrol kilidi) | Yüksek | İsteğe bağlı, varsayılan kapalı |

## 4. Onay isteyeceğim noktalar (replikasyon kuralı)
- `OyunVaryant` / `SonVaryant`: **replike değil** (doğrulandı), onay gerekmez. Yine de `VaryantSec` sunucuda mı istemcide mi çağrılıyor ayrıca bakılacak: `JumpscareOnIsaret` kurban pawn'ında yerel çalışıyorsa varyant yalnızca kurbanın ekranını etkiler, bu da istenen davranış.
- `MulticastJumpscare` imzasına **dokunmayacağım**. Varyant indeksi istemciye gerekirse mevcut parametre yerine **kurban tarafında yeniden hesaplanacak** ya da onayınla yeni bir parametre eklenecek.

## 5. Test planı (ben çalıştıramam)
- `mahzen.JumpscareDongu 1` + `mahzen.JumpscareDonguAra 5`: her maddeden sonra 10 tekrar, log'da `varyant=` satırları art arda aynı olmamalı.
- `mahzen.TestDurumu` ile ayar notu.
- C için: çığlık biterken ve ölüm ekranında ani kesilme var mı (kulakla).
- Co-op: iki oyuncuda biri yakalanırken diğerinin ekranında artık kalmaması (`JumpscareYerelTemizle`).
