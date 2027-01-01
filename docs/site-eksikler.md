# Web sitesi: eksikler, çelişkiler ve doğrulanmamış maddeler

Bu not `site/` klasöründeki sitenin yazımı sırasında çıkan açık işleri toplar. Site metni için bilgi kaynağı olarak
`README.md`, `docs/` ve oyunun kodu kullanıldı. Belge ile kod çeliştiğinde kod esas alındı.

## 1. Belge ile kod arasındaki çelişkiler (site kodu esas aldı)

| Konu | Belgede (eski) | Sitede (güncel oyun) |
|---|---|---|
| Amaç | `README.md` ve `docs/OYUN_KURALLARI.md`: "20 mührü topla ve çık", 20 kasa, 20 mühür | 22 oda lanetlenir. Kasa ve mühür akışı yerini lanet eşyası, çakmak ve çakmak gazına bıraktı. Kasa mantığı sitede yok. |
| Oda sayısı | README: her katta 10 oda, toplam 20 | Her katta 11 oda (Güvenlik Odası eklendi), toplam 22. Oda anahtarı sayısı 20 olarak kaldı. |
| Düşman adı | README ve kural belgesi: "bebek", üç mod | Ana düşman "kız". "Bebek" ayrı, yaramaz bir düşman (fener çalmaya çalışır). |
| Tuşlar | `OYUN_KURALLARI.md`: Q anahtar/mühür topla, T kasa, E mühürle | Kodda (`MahzenAyar.cpp` fabrika ayarları): Q al/kullan, F not-kapı, E laneti as ve yak, I envanter, K fener, G anahtar bırak. T "kullanılmıyor". H, P, V sabit. |
| Görev | README ve bazı belgelerde görev ekranı | Oyunda görev yok, amaç lanetlemek. Sitede "görev sistemi yok" yazıyor. |
| Mühür sayısı | 22 mi 20 mi | Oda: 22, oda anahtarı: 20. Kodda lanet sayısı, haritadaki benzersiz `GerekliMuhurAdi` değerlerinden dinamik sayılıyor. |

`README.md` ve `docs/OYUN_KURALLARI.md` bu çalışmada değiştirilmedi (README'ye yalnızca site satırı eklendi). Eski kalan kısımlar için güncelleme gerekiyor.

## 2. Sitede "Yakında" yazan bilgiler

- Çıkış tarihi, fiyat, sistem gereksinimleri, demo, yaş sınıflandırması, desteklenen diğer diller
- Steam sayfası, YouTube, Instagram, TikTok, iletişim e-postası (hepsi `site/ayarlar.js` içinde, boş)
- Hikâye metni (oyunda bir giriş sahnesi var, ama sürpriz içerdiği için sitede yok)
- Yatak Odası, Çocuk Odası, Lavabo, Mutfak, Salon ve Kütüphane atmosferleri (kaynakta yok)
- Logo
- Renk körlüğü ayarı (kodda yok)
- Güvenlik kameraları (kodda hazırlık aşamasında)

## 3. Kodda doğrulanmamış ya da yalnızca belgeye dayanan maddeler

Bunlar sitede yazıyor ama oyunda gözle doğrulanmadı. Oyunu oynayarak kontrol edilmeli:

- **Mod yüzdeleri** (Kolay %40/%40/%20 … Uzman %17,5/%17,5/%65): `docs/OYUN_KURALLARI.md` ve `docs/ZORLUK_EKRANI.md`. Kızın Blueprint tablosundan elle kopyalanmış, kodda ayrı doğrulanmadı.
- **5 saniyelik uyarı, yaklaşık 120 derece görüş konisi, "bakıldığında öldürme" kuralı:** eski belgeden. Kodda ayrıca kontrol edilmedi.
- **Hayalet modunun davranışı:** sitede yalnızca "en sakin mod, ortam sesleri kısık" yazıyor. Kodda ambiyans ayarı bunu destekliyor, ama kızın bu modda tam olarak ne yaptığı doğrulanmadı.
- **Takipçi (kendi katında) ve Agresif (iki katta, geniş menzil):** `KizHedefSecici.cpp` yorumuna ve belgeye dayanıyor.
- **Laneti askıdan alınca duman solar ve kapı açılır:** kod yazıldı ve duman temizliği komutla doğrulandı, gerçek "askıdan al" yolu oyunda denenmedi.
- **Lanetleme akışı (E ile as ve yak):** tuş adı kodda "Laneti as ve yak". Asma ve yakmanın tek tuşla mı, iki adımda mı olduğu oyunda doğrulanmadı.
- **Envanter:** sekme adları (Eşyalar, Anahtarlar, Lanetler), yön tuşlarıyla gezinme, `E / F` kullan ipucu ve Tab ile kat değiştirme kodda var. Envanter açıkken oyunun durup durmadığı yazılmadı (belgede çelişkili).
- **Mikrofon:** `KizSesSistemi.cpp` yalnızca anlık ses şiddetine bakıyor, kayıt ve gönderim yok. Ayar kutusu `bMikAlgila` olarak kayıtlı.
- **Fotosensitivite:** ayar kodda var. Sitede yazan "poz aralığı uzar, dönme açıları küçülür" kod yorumundan alındı.
- **Fener süresi (yaklaşık 4 dk 20 sn):** o günkü ayardan. Değişirse site güncellenmeli.
- **Panzehir (%60 can, kısa koruma), çakmak gazı (1 gaz = 4 yakış), kapı önünde yaklaşık 2 metre görüş:** oyun içi ayar değerleri, değişirse site güncellenmeli.
- **Co-op:** Steam Listen Server. "Host çıkarsa oyun biter", "kayıt yalnızca host'un konumunu tutar" ve "oyuncu adları ve sesli sohbet yok" `docs/YAYIN_ONCESI_EKSIKLER.md` (16.11) kaynaklı. Oyuncu başına eşya artışı kodda var, sayıları sitede verilmedi.
- **Yaramaz bebek:** fener çalmaya çalıştığı akış kodda var, görseli oyunda doğrulanmadı.
- **Oda anahtarları:** "bir anahtar kendi kapısının arkasına konmaz" README'den. Çözülebilirlik denetimi kodda var.
- **Saklanma (V) ve 20 sn nefes:** kodda var.

## 4. Görseller

- Sitedeki 6 kare (`site/assets/oda-*.jpg`: Tapınak, Kütüphane, Çocuk odası, Yatak odası, Ofis, Salon) 17 Aralık 2026'da editör görünümünden, oyuncu gözü yüksekliğinde alındı. Yalnızca bitmiş sayılan odalar kullanıldı. Toplam yaklaşık 1 MB.
- Aydınlatma ışık aktörü eklenmeden yapıldı: SkyLight şiddeti, dolaylı ışık çarpanı ve pozlama geçici yükseltildi, sonra eski değerlerine (SkyLight 0, pozlama -1,7 / 50 / 600) döndürüldü. Bu kareler gerçek oyun ışığını birebir yansıtmaz.
- Yayın öncesi gerçek oynanış kayıtlarından alınan karelerle değiştirilmeli. `site/assets/` içindeki dosya adları aynı kalırsa HTML değişmeden güncellenir (liste `G` dizisinde).
- Karelerde hata ayıklama yazısı ve editör arayüzü olanlar seçilmedi.

## 5. Yazı miktarı ve kalite notları

- İstek 8.000–10.000 kelimeydi. Kaynakta olmayan şey yazılmasın diye site daha kısa kaldı: Türkçe yaklaşık 3.300, İngilizce yaklaşık 4.300 kelime. Bilgi arttıkça sayfalar genişletilmeli.
- **Renk kontrastı:** istenen palette `#6f655b` (sönük yazı) koyu zeminde yaklaşık 3,5:1 ve `#8f1d1d` (vurgu) yazı olarak yaklaşık 2,2:1 veriyor, normal metin için yetersiz. Bu yüzden vurgu yalnızca düğme zemini, kenarlık ve işaretlerde kullanıldı, sönük renk metin için hiç kullanılmadı.
- Hareketli efekt yok, `prefers-reduced-motion` saygı görüyor.

## 6. Yer tutucular

- `sitemap.xml` ve `robots.txt` içinde adres `https://SITE-ADRESI/` olarak duruyor. Yayın adresi belli olunca değiştirilmeli.
- `og:image` göreli yol. Bazı paylaşım önizlemeleri mutlak adres ister, yayın adresi belli olunca `https://.../assets/konak-gece.jpg` biçimine çevrilmeli.
- Yayınlanacak adres `ayarlar.js` içindeki `adres` alanına yazılabilir (şimdilik kullanılmıyor).

## 7. Oyun tarafında yayın öncesi hatırlatma

- Kayıt için kız ve bebek test amacıyla kapatılmıştı (`mahzen.Test.KizBebekYok`). Yayın sürümünde bunun kapalı olduğundan emin olunmalı, yoksa site anlatımıyla oyun uyuşmaz.
- Bu not kapsamında oyunun hiçbir dosyası değiştirilmedi.

## Yayınlama (5 satır, şu an devrede değil)

1. `site/` klasörünü ayrı, herkese açık bir depoya (örneğin `mahzen-site`) kopyala. Bu depoda oyundan hiçbir dosya olmasın.
2. `site/ayarlar.js` içini doldur: Steam adresi, çıkış tarihi, sosyal adresler, e-posta, yayın adresi.
3. `sitemap.xml` ve `robots.txt` içindeki `https://SITE-ADRESI/` değerini gerçek adresle değiştir, `og:image` adreslerini mutlak yap.
4. GitHub'da Settings → Pages bölümünde `main` dalının kök klasörünü seç. `404.html` kendiliğinden kullanılır.
5. Yayından sonra `index.html` ve `en/index.html`'i açıp TR/EN geçişini, görselleri ve "Yakında" yazan yerleri elle kontrol et.

## 8. Etkileşimli gösterimler (site/mekanik.js)

- "Bir odayı lanetle" ve "Fener" gösterimleri öğretici örnektir. Sayılar (can azalma hızı, pil süresi) oyundaki değerler değil, görsel bir örnektir. Kural kısmı (gaz 4 yakış, askıya as, çakmakla yak, panzehir +%60, lanet geri alınır) oyunun kurallarını anlatıyor ve bölüm 3'teki doğrulanmamış maddelerle aynı sınırlara sahip.
- Hareket yalnızca yavaş geçiş ve süzülme (sis, sallanan lanet, belirme). Titreme ve ani flaş yok. `prefers-reduced-motion` açıksa hareket kapanır, gösterimler hâlâ çalışır.
- Sis rengi donuk bir yeşil. İstenen palette yeşil yoktu, mekaniği anlatmak için yalnızca gösterimde ve sis katmanında kullanıldı.

## Kız ve bebek sayfası (kiz-ve-bebek.html) — 17.12

Sayfa kaynak koddan ve geliştirme notlarından yazıldı. Oyunda görsel olarak doğrulanmayanlar:
- Kızın görünüşü (hemşire kıyafeti) editördeki aktöre göre yazıldı, oyun içinde değişmiş olabilir.
- Fener tepkisi (dönüp bakma, birkaç adım, alışma) ve anahtar fırlatma ile kapıya vurma mantık olarak ölçüldü, görsel olarak denenmedi.
- "Lanetlenip kilitlenmiş kapıdan geçemez" cümlesi, kilitli kapının dolaşım ağında kapalı sayılmasına dayanıyor. Lanetli kapıyla oyunda denenmedi.
- Bebeğin pusu zinciri ve diğer davranışları (bekler, bakar, peşinden gelir, kaçar, eşya devirir, kaybolur) kodda tanımlı, görünümü ve fenerin geri verilmesi görsel olarak doğrulanmadı.
- Sayfada kız ve bebek görseli yok. Oyun içinde, kız ve bebek görünür olarak alınmış kareler eklenecek.
- Kız ve bebek tanıtım videosunda yok. Sayfanın başında bu not var.

## Döndürülebilir kız ve bebek görünümü (17.12)
- Görünümler editörde alınan 24'er karelik kare dizisidir (15 derece adım), ışıksız "doku rengi" çıktısıdır. Oyundaki karanlık ışıkta farklı görünürler.
- Kız bekleme animasyonunun ilk karesinde duruyor (başı hafif geriye eğik). Oyunda bu poz görünmeyebilir.
- Üç boyutlu model dosyası (GLB/FBX) siteye konmadı, indirilebilir değil. Modellerin dağıtım lisansı doğrulanmadığı için kare dizisi seçildi.
- Karelerin kaynağı: `ZombieFemale_NurseOutfit` ve `SKM_CursedDoll`. Yeniden üretmek için editörde geçici aktör kurup sahne yakalaması gerekir.
