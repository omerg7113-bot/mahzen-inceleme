# MAHZEN — 60 saniyelik Steam fragmanı planı

Amaç: Steam sayfasında autoplay izleyen biri 60 saniyede şunu anlasın:
**"Bebek seni avlıyor, odalar mühürlü, arkadaşınla kaçıyorsun."**

Kurallar (Steam / araştırma): ilk 2-5 sn gerçek oyun, logo ile açma. Ses kapalı da anlaşılsın
(kısa yazılar). Sonda net çağrı: Wishlist. Teknik: 16:9, en az 1080p, MP4 H.264.

## Kurgu (zaman çizelgesi)

| Süre | Sahne | Yazı / Ses |
|---|---|---|
| 0-4 | Karanlık koridor, fener ışığı yavaş ilerler (ilk kare oyun). | Kalp atışı, uzaktan damla. Yazı yok. |
| 4-12 | Kapı açılır, balmumu mühür yakın plan, anahtar alınır, mühür kırılır. | "Her kapı mühürlü." |
| 12-20 | Oda keşfi: fener, VHS, günlük, kasa. Fener titrer. | "Evde yalnız değilsin." Sessizlik, tek nota. |
| 20-30 | Bebek koridorun sonunda belirir. Oyuncu dolaba saklanır, bebek önünden geçer. | Sessizlik, adım sesi, nefes. |
| 30-42 | Co-op: iki oyuncu, biri anahtarı atar, kapı çarpar, birlikte koşarlar. | "Birlikte kaç." Tempo artar. |
| 42-52 | Kovalama, hızlı kesmeler. **Kütüphane rafı kapının önüne devrilir**, kitaplar savrulur. | Bas darbe, gürültülü çarpma. |
| 52-55 | Jumpscare (yüz kameraya yapışır), sert kesme, siyah ekran. | Çığlık, sonra tam sessizlik. |
| 55-60 | MAHZEN logosu, "Wishlist now on Steam". | Düşük drone, logo sesi. |

Not: Demo tarihi kesinleşmeden yazıya tarih koymayacağız ("Demo coming soon" yeter).

## Çekilecek kayıtlar (temiz, HUD'suz)

Mevcut ekran kayıtları test kayıtları: görev yazıları ve editör arayüzü görünüyor, çözünürlükler düşük.
Fragman için yeni kayıt gerekiyor. Gerekli klipler (her biri 10-20 sn, fazla çek, ben keserim):

1. Koridor yürüyüşü, fener (3 farklı koridor)
2. Kapı açılışı + balmumu mühür yakın plan + mühür kırma
3. Anahtar alma
4. Fener titremesi (pil azalıyor)
5. Oda keşfi: kasa açma, VHS, günlük
6. Bebek uzakta görünür (koridor sonu)
7. Dolapta saklanma, bebek geçer
8. Co-op: iki oyuncu birlikte (en az 2 klip)
9. Anahtar fırlatma / kapıya vurma
10. Kovalama, koşma
11. Kütüphane rafı devrilme (sürpriz)
12. Jumpscare / yakalanma
13. Dış/ana hol geniş açı (atmosfer)

Kayıt ayarı: oyun tam ekran, 1920x1080 ya da üstü, HUD kapalı, kendi mouse imleci görünmesin.

## Teknik iş listesi

- [ ] **Fragman modu:** konsol komutuyla HUD, görev yazıları, pil göstergesi ve etkileşim ipuçlarını gizle (ben yazarım, derleme gerekir).
- [ ] Kayıt: sen çekersin (OBS ya da Windows Game Bar, 1080p/60).
- [ ] Kurgu: ben ffmpeg ile keser, birleştirir, yazı ve geçişleri koyarım.
- [ ] Ses: oyunun kendi seslerinden (kalp, adım, jumpscare, çarpma) bir karışım; müzik telifsiz/kendi üretimimiz olmalı.
- [ ] Logo: Mahzen logosu/başlık tasarımı gerekiyor (şu an yok).
- [ ] Son kontrol: 1080p, ses seviyesi, ilk 5 sn, son çağrı.

## Açık kararlar

- Ton: ciddi korku mu, arkadaşlarla gülünen korku mu? (Ben ciddi ama co-op sahnelerinde
  tepkileri öne çıkaran bir karışım öneriyorum.)
- Müzik: kendi sentezimiz mi (oyunun menü müziği gibi), telifsiz kütüphane mi?
- Logo/başlık yazı tipi.
