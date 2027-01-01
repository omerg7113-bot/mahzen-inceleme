# Co-op: Hayalet geçişi solma/belirme — yazılı plan (UYGULANMADI, onay bekliyor)

Hazırlanış 08.11.2026. **Kod yazılmadı. Test turundan sonra, senin onayınla uygulanacak.** Replikasyon kuralı gereği her değişken/mekanizma burada gerekçeli.

## 1. Şu anki durum (kodda)

`AMyCharacter::HayaletGorunurlukGuncelle` (`MyCharacter.cpp`, Tick içinde, **yalnızca `HasAuthority()`**):
- Modu `GuncelModAdi` (kız Blueprint'inde string değişken) reflection ile okur.
- `HayaletGorunurluk` (0–1, **yerel `float`**, UPROPERTY bile değil) hedefe `mahzen.HayaletSoluklasmaSn` (3 sn) sürede yaklaşır.
- Solma/belirme sırasında kızın materyali dither-maskeli `M_Kiz992_Fade`'e **yerel olarak** geçer (`SetMaterial` replike edilmez).
- Fade bitince sunucu `SetActorHiddenInGame(true)` (Hayalet) / `false` (çıkış) yapar.

**Sonuç, co-op istemcide:**
- İstemci fade'i hiç hesaplamaz. Sunucu `bHidden`'ı değiştirdiğinde (motor bunu replike eder; **doğrulanmalı**: `AActor::bHidden`) kız istemcide:
  - Hayalete girerken: 3 sn tam görünür kalır, sonra **aniden yok olur**.
  - Hayaletten çıkarken: sunucu **fade başında** gizliliği kaldırır → istemcide kız **tam opaklıkta aniden belirir**.
- Yani istemci ekranında eski ani davranış sürer. Host (listen server) ve tek oyuncuda doğru çalışır.
- `GuncelModAdi`'nin istemciye replike olup olmadığı **doğrulanmadı** (BP değişken ayarı: kız BP → değişken → Details → Replication). Bu planın temeli bunu **gerektirmez** (aşağıda).

## 2. Hedef
İstemci ekranında da kız Hayalet'e girerken ve çıkarken aynı süre ve eğriyle solsun/belirsin; yeni katılan (late join) oyuncu doğru durumu hemen görsün; ek ağ yükü ihmal edilebilir olsun.

## 3. Seçenekler

| Seçenek | Ne replike edilir | Ağ yükü | Late join | Artı | Eksi |
|---|---|---|---|---|---|
| **A. RepNotify state (önerim)** | Bir yapı: `{bool bHayalet; float BaslangicSunucuZamani}` | Mod değişiminde 1 güncelleme (~8 bayt, ~45–60 sn'de bir) | Doğru (ilk replikasyonda mevcut durum gelir, fade zaten bitmiş sayılır) | Hesap istemcide yerel; her karede trafik yok; durum tabanlı = senkron bozulmaz | Yeni replike UPROPERTY + `GetLifetimeReplicatedProps` |
| B. Replike `float HayaletGorunurluk` | Her karede değişen değer | Fade sırasında 30–60+ güncelleme/sn (yaklaşık 3 sn boyunca), bant genişliği sınırı/öncelik | Doğru | Çok basit | Gereksiz trafik; kareler arası sıçrama (interpolasyon gerekir) |
| C. `NetMulticast` RPC (`Reliable`) | Yok (olay) | 1 mesaj | **Yanlış** (geç katılan/alaka dışı oyuncu kaçırır) | Basit | Durum değil olay → senkron bozulur; bu proje için önerilmez, kural gereği de kaçınılır |

**Öneri: A.** Gerekçe: durum (Hayalet mi, ne zaman başladı) iki küçük değerdir; geri kalan her şey istemcide deterministik hesaplanır.

## 4. Seçenek A — tasarım

**Değişken (tek, `AMyCharacter` üzerinde):**
```cpp
USTRUCT() struct FHayaletGecis { GENERATED_BODY()
    UPROPERTY() bool bHayalet = false;
    UPROPERTY() float BaslangicZamani = 0.f;   // sunucu dünya saniyesi (GetServerWorldTimeSeconds)
};
UPROPERTY(ReplicatedUsing = OnRep_HayaletGecis) FHayaletGecis HayaletGecis;
UFUNCTION() void OnRep_HayaletGecis();
virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>&) const override;   // yeni override (AMyCharacter'da şu an yok)
```
- **RepNotify, multicast değil.** `OnRep_HayaletGecis` istemcide fade'i başlatır/devralır.
- **Kim yazar:** yalnız sunucu, `HayaletGorunurlukGuncelle` mod değişimini algıladığı anda (bugünkü mantıkla aynı yerde): `HayaletGecis = { bHayalet, GetServerWorldTimeSeconds() }`.
- **İstemci hesabı:** `Tick`'te (her makinede) `alfa = Clamp((ServerZaman − BaslangicZamani) / FadeSn, 0, 1)`; görünürlük = `bHayalet ? 1 − alfa : alfa`. Aynı `M_Kiz992_Fade` materyali, aynı `Gorunurluk` parametresi.
  - `ServerZaman` = `GetWorld()->GetGameState()->GetServerWorldTimeSeconds()` (tüm makinelerde mevcut; **doğrulanmalı** projenin GameState sınıfı bunu bozmuyor mu).
- **Late join / alaka (relevancy):** ilk replikasyonda `HayaletGecis` gelir; `ServerZaman − BaslangicZamani > FadeSn` ise `alfa=1`, yani doğrudan son durum (görünür veya gizli). Fade **bekleme** olmaz.
- **`bHidden` ile ilişki:** Sunucu bugünkü gibi `SetActorHiddenInGame` çağırır (motor replike eder). Çakışma: istemcide `OnRep_Hidden` ile `OnRep_HayaletGecis` farklı karelerde gelebilir. Kural: **istemci kızı kendi fade'ine göre göster** (materyal alfa), `bHidden=true` geldiğinde alfa zaten 0 olmalı (sunucu gizliliği fade **bittikten** sonra yazıyor, bu zaten böyle). Çıkışta sunucu gizliliği fade **başında** kaldırıyor; istemcide 1 kare tam opaklık görünme riski için istemci `OnRep_HayaletGecis`'te alfa'yı 0'dan başlatıp `bHidden` düşene kadar materyali sıfırda tutmalı (uygulamada test edilir).

**Dokunulmayanlar:** `MulticastJumpscare`, hiçbir `Server/Client/NetMulticast` fonksiyonu, mevcut `Replicated` değişkenler, ölüm koşulu (`KizYuzuGorunuyorMu`: sunucuda `HayaletGorunurluk < 0.7` → false; sunucu yetkili kalır).

## 5. Mevcut sisteme etkisi
- **Sunucu mantığı değişmez:** `HayaletGorunurluk` sunucuda yetkili ve ölüm/hız kararlarında kullanılmaya devam eder (istemci değeri kozmetik).
- **Kod sınırı:** `AMyCharacter`'a ilk kez `GetLifetimeReplicatedProps` eklenir. Kız Blueprint'inde zaten Replicated işaretli değişkenler olabilir (BP kendi `GetLifetimeReplicatedProps`'ını üretir); C++ tarafının üst sınıf çağrısı (`Super`) korunur, çakışma beklenmez ama **doğrulanmalı** (derleme + açılışta log).
- **Ağ yükü:** mod değişiminde ~8 bayt (+ başlık), her 45–60 sn'de bir; ihmal edilebilir (`stat net` ile ölçülür).
- **Çok oyunculu bütçe:** aktör zaten replike (kız karakteri); yeni bir aktör/bileşen yok.
- **Co-op tasarımı:** kız tüm oyunculara tek, aynı fade; yerel kişiselleştirme yok (parlaklık çarpanı `KizParlaklikGuncelle` zaten yerel/görsel).

## 6. Test planı (uygulanırsa)
1. PIE → Number of Players = 2, Net Mode = Play As Listen Server: istemci penceresinde Hayalet'e geçiş 3 sn'de solsun; çıkışta 3 sn'de belirsin; ani yok olma/belirme yok.
2. Hayalet sırasında üçüncü oyuncu (veya istemci yeniden bağlanma) katılsın: kız doğrudan gizli görünür, yarım solmuş görünmez.
3. Süre değişimi: `mahzen.HayaletSoluklasmaSn 6` her iki ekranda aynı mı (süre sunucudan gelmiyor; **her makinede aynı CVar** gerek, bkz. Risk 3).
4. `stat net` ve `net.PktLoss` simülasyonu (`NetEmulation PktLag=100 PktLoss=5`): fade bozulmuyor, kız takılı kalmıyor.
5. Steam paketli iki hesap testi (gerçek ağ).

## 7. Riskler
1. **Yeni replike değişken + override** ilk kez AMyCharacter'da: BP replike değişkenleriyle çakışma olasılığı düşük ama sıfır değil → derleme ve açılış log'u kontrolü.
2. **Sunucu/istemci saati farkı** küçük sapma yaratır (birkaç yüz ms): fade başlangıcı istemcide biraz erken/geç görünür; kozmetik.
3. **Süre CVar'ı yerel:** 3 sn varsayılanı her makinede aynıdır; `mahzen.HayaletSoluklasmaSn` yalnız non-shipping test için. İstenirse süreyi de yapıya katarım (1 float daha).
4. `bHidden` ve fade çakışması (yukarıda): son karelerde 1 kare görsel kusur olabilir, testle düzeltilir.

## 8. Onay noktaları (senden)
- [ ] Seçenek A uygulansın mı (yeni `UPROPERTY(ReplicatedUsing)` + `GetLifetimeReplicatedProps` override'ı)?
- [ ] Süre yapıda mı gitsin (önerilen, +1 float) yoksa yerel CVar mı kalsın?
- [ ] Zamanlama: test turundan sonra, `Cila` listesinin hangi sırasında?

**Zorunlu ön doğrulama (uygulamadan önce, sen):** kız BP'sinde `GuncelModAdi` Replication ayarı (bilgi için), ve `AActor::bHidden` replike olduğunu iki oyunculu PIE'de gözlemle (kızı Hayalet'e sok, istemcide kaybolması 3 sn sonra mı olacak).
