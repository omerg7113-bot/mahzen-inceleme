# Dış mekân araştırması: Devour ve Pacify (03.12.2026)

Kaynak: oynanış videolarından seçilmiş kareler (videoların tamamı izlenmedi) ve iki web rehberi.
Kareler: `Saved/DevourRef/dis/` (`tablo_farm`, `tablo_farmb`, `tablo_town`, `tablo_pfarm`, `tablo_pfarmb`, `tablo_pwood`, `tablo_pfull`).

## 1. Devour

**Farmhouse** (`tablo_farm`, `tablo_farmb`)
- Açılış: dış mekân ve ev içi çekimleri üzerinde altyazıyla hikâye, sonra oyun.
- Rehbere göre oyuncular ormanda başlıyor; eve giden yolu ferforje bir kapı kesiyor, soldaki küçük fıçıya çıkıp aşılıyor.
- Görülen öğeler: saman balyaları, ahşap çit, devrilmiş kütük, kuru ot öbekleri, ahşap kaplama ev (tek yanan pencere), ağaç silueti, keçi kafesi, evin arkasında taş kaideli sunak.
- Işık: çok karanlık, koyu mor-lacivert gök, fener dairesi ve güçlü kenar karartması.
- Alınabilir eşya beyaz konturla belli oluyor.
- Dış alan yalnız giriş değil, oyun boyunca kullanılıyor (saman, yakıt, keçi, sunak).

**The Town** (`tablo_town`)
- "Welcome to Mercy" tabelası açılış çekiminin odağı. Toprak sokak, yoğun sis, kuyu, fener, verandalar, süslü çam.

## 2. Pacify

**Farm** (`tablo_pfarm`, `tablo_pfarmb`)
- Başlangıç: tahta çit arasında beyaz minibüs, çakıl yol; altyazı görevi veriyor ("Here's the place, see if you can find anything worth bringing back...").
- Uzun çim, tel çit, tahta perde, odun yığını, merdivenli sundurma, ahşap ev (cumbalı pencere), kovalar, yakalanamayan tavuk.
- Işık: turkuaz-mavi ay ışığı, bulutlu gök, ağaç hattı. Devour'dan belirgin biçimde daha okunur.

**Woods** (`tablo_pwood`): 4 oyuncu minibüsün yanında birlikte başlıyor; dar orman patikası.
**İlk harita** (`tablo_pfull`): yağmur, taş duvar, kuru ot.

## 3. Ortak reçete
1. Varış nesnesi: minibüs, kapı ya da tabela.
2. Kısa, yönü belli yol.
3. Uzaktan görünen hedef: ev ve yanan pencere.
4. Kapalı sınır: çit, duvar, ağaç hattı. Görünmez duvar hissi yok.
5. Tek baskın gece rengi.
6. Kısa hikâye: altyazı ya da telsiz.
7. Az çeşit nesnenin tekrarı (balya, çit, kütük, fıçı).
8. Dışarıda küçük bir etkileşim.

## 4. Mahzen için öneri

**Hava:** Pacify'ın okunur mavi ay ışığı + Devour'un sisi ve tek yanan penceresi.

**Giriş yeri adayı:** ana holün doğu ucu (hol X 561..2571, Y 1851..2252; dış duvar X≈2570..2670). Doğuda yaklaşık 30 m zemin var. Duvar yapısı kapı açmadan önce ölçülmeli.

**Plan (batıya, eve doğru yürünür):**
```
 [ağaç hattı] ................................................
 .   KULÜBE            kuru ağaç                             .
 E                                                    MİNİBÜS .
 V  [veranda]====== toprak yol ====== [bahçe kapısı] === başlangıç
 .   lamba                 saman balyaları                   .
 .            KUYU                       salıncak            .
 .............................................................
```

**Akış (3-5 dk):** minibüs yanında başla → telsiz/altyazı → kapalı bahçe kapısı (fıçıdan atla ya da zinciri aç) → yolda fener öğren → kulübe/kuyudan ev anahtarı → pencerede siluet → eve gir → kapı çarpar → 1-2 dk sonra ilk karşılaşma.

**Varlık listesi (öncelik sırasıyla):** ağaç silueti/çam, ahşap çit, bahçe kapısı, dış cephe + veranda + lamba, yanan pencere, minibüs, kuyu, kulübe, balya, fıçı, kütük, ot öbekleri, salıncak.
Kaynak: Poly Haven (CC0), Fab ücretsiz içerik (lisansı tek tek kontrol edilmeli). Devour/Pacify varlıkları kullanılmaz.

## 5. Aşamalar
| Aşama | İş | Büyüklük |
|---|---|---|
| 1 | Taslak: sınır, yol, kutu nesneler, giriş kapısı, "kapı çarpar" tetiği | orta |
| 2 | Gök, ay ışığı, sis, ağaç hattı | orta |
| 3 | Dış cephe, veranda, pencereler | büyük |
| 4 | Nesneler, sesler (rüzgâr, böcek, tahta gıcırtısı) | orta |
| 5 | Açılış altyazısı/telsiz, siluet olayı | küçük-orta |
| 6 | Co-op testi | küçük |

## 6. Dikkat
- Ay ışığı: `ModAtmosferi` güneşi kodda 0'da tutuyor; ay ışığı için kod değişikliği gerekir ve iç mekânı yeniden aydınlatmamalı.
- Gök şu an siyah; ağaç siluetinin seçilmesi için koyu bir gece göğü gerekir.
- Çim ve ağaç yaprakları performansta en pahalı kalem; bellek zaten dar.
- Kız ilk sürümde dışarı çıkmasın (bahçe navigasyona kapalı).
- Dış alanı sonradan görev döngüsüne katmak (Devour gibi) ikinci oynayışta sıkılmayı azaltır.

## Kaynaklar
- https://www.gamepur.com/guides/how-to-complete-the-farmhouse-map-in-devour
- https://www.pcinvasion.com/?p=248266
- YouTube: T6H_aFeNb18 (Farmhouse), S13QyCfQc0k (Town), upFA2lu2_rI (Pacify Farm), WqBKPgqn-dw (Pacify Woods), gXMWzeOdEso (Pacify)

## 7. Uygulanan ilk sürüm (03.12.2026)

Görüntü: `Docs/ekran/dis_mekan_ilk_surum.jpg` (editör önizlemesi).

**Akış:** minibüsün yanında başla → yazılar → bahçe kapısı (yaklaşınca açılır) → pencerede siluet → anahtar (5 yerden biri: kulübe masası, kuyu, salıncak altı, balya üstü, veranda masası; üstünden geçince alınır) → ön kapıya yaklaş → kapı açılır → herkes girince çarpar → 45 sn sonra kız serbest.

**Dosyalar:** `Source/MyProject2/DisMekanYonetici.h/.cpp`, `Tools/DisMekan/kit.py` (Blender modelleri), `import.py` (UE'ye aktarım, editör kapalı), `yerlestir.py` (haritaya kurulum, tekrar çalıştırılabilir), `onizle.py`, `Tools/Zemin/dis_zemin_import.py`.
Dokular Poly Haven (CC0).

**Haritada değişen mevcut parçalar:** `SM_Cube6` (doğu duvarı) silinip girişli 4 parça kondu; duvardan taşan birkaç iç kiriş/döşeme ucu kısaltıldı. Yedek: `Backup/dis_mekan_20261203/`.

**Kapatmak:** konsolda `mahzen.DisBaslangic 0` (eski gibi holde başlar; kapı kapalı kalır).

**Doğrulandı (tek oyunculu PIE, oyuncu ışınlanarak):** bahçede başlama, anahtar alma, kapının açılması ve kapanması, 45 sn sonra kızın serbest kalması.
**Doğrulanmadı:** yürüyerek oynanış, yazılar ve sesler, co-op, performans, paketli sürüm.

## 8. Giriş mahzeni (03.12)

Bahçede bodrum anahtarı → bodrum kapağı → mahzen (pano, deneme kasası, teyp, çocuk çizimleri, eşya rafı, köpek yatağı; [E] ile incelenir) → merdivenle hole → zemin kapağı kapanır → 75 sn sonra kız serbest. Ön kapı sürgülü. Kurulum: `Tools/DisMekan/mahzen.py`. Görsel: `Docs/ekran/mahzen.jpg`.
