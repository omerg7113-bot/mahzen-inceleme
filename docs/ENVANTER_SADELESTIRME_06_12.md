# Envanter sadeleştirme — 06.12

Yalnız görünüm ve sekmeler değişti. Çalışma mantığı, eşya verisi, co-op eşitlemesi, RPC/replication imzaları ve başlık dosyaları aynı kaldı (Live Coding ile derlenebilmesi için de yalnız fonksiyon gövdeleri değişti).

## Değişenler
- **`EnvanterEkrani.cpp`**
  - Sekmeler: yalnız "ANAHTARLAR n" ve "MÜHÜRLER n/N". GÖREVLER ve NOTLAR sekmeleri yok (Sol/Sağ tuşu artık 2 sayfa arasında döner).
  - Palet: `#0b0908` zemin, `#0f0c0b` paneller, `#2a211c` çerçeve, `#cfc6b8` ana yazı, `#6f655b` yardımcı yazı, `#8f1d1d` tek vurgu. Altın/turuncu yok.
  - Liste: yalnız sahip olunan eşyalar, tek sütun, odaya göre gruplu (harf aralıklı küçük başlık). Her satırda ince çerçeveli daire içinde oda harfi + ad. Boş oda satırları, satır numaraları ve "1-9 ile seç" yazısı ekranda yok (rakam tuşu mantığı kodda duruyor). Boşsa "Henüz anahtar yok." / "Henüz mühür yok."
  - Kullanılan eşya: sönük gri satır + sağda küçük gri "kullanıldı". Yeşil etiket yok.
  - Alt kart: seçili eşya adı (büyük, kalın) + tek satır işlevi. "Toplandığı yer" / "Henüz kullanılmadı" satırları kaldırıldı.
  - Kısayollar: yalnız `↑ ↓ Seç`, `Tab 1. / 2. kat`, `G Fırlat`, `E Kapat`.
  - Üç yazı boyutu (26 / 19 / 15), kalın yalnız başlık ve seçili eşya adında. Bozuk "â…" karakterleri ve aynı cümlenin iki kez yazılması (eski ipucu döngüsü) kalktı.
- **`HaritaEkrani.cpp`** (yalnız envanterde gömülü kat planı; H haritası parşömen kalır): düz koyu zemin, açık gri ince duvarlar, kenar vinyeti, küçük sönük oda adları, küçük "N. KAT", tek satır legend (● açık ○ kilitli ● mühürlü), asma kilit yerine gri halka, açık kapı küçük mat yeşil, mühür diskleri küçük. Kırmızı "MÜHÜR…" başlığı gömülü planda yok. Seçili eşyanın vurgusu yeşil yerine kemik rengi. Genel renk sabitleri `G…` önekiyle yeniden adlandırıldı (yerel gölgelenme derleme hatasıydı).
- **`GorevSistemi.cpp`**: açılış mesajına "Taşıdıkların için I tuşuna bas." eklendi. Not yazısındaki "Envanter > NOTLAR" ve yorumlardaki "GÖREVLER sayfası" ifadeleri güncellendi.

## Notlar'a ipucu yazan görevler (görev tablosundan)
| Görev | Notlar'a yazılan |
|---|---|
| `cocuk.bloklar` | çocuk çizimindeki 4 haneli sayı |
| `cocuk.muzik` | müzik kutusu melodisi (3 sayı) |
| `salon.saat` | soluk yazıdaki saat rakamı (fener ışığıyla) |
| `kutuphane.silindir` | silindir şifresi (fener ışığıyla) |
| `ofis.dosya` | Dosya B'deki telefon numarası |
| `guvenlik.kaset` | kasa şifresi (kaset kaydı) |
| `tapinak.mumlar` | 5 haneli mum sırası (yıldız çizimi) |
| `guvenlik.tamam` | Notlar'daki şifreyi okur (yazmaz) |

## İpuçları nereye taşındı
- Oyuncu ipucunu okuyunca `AGorevYoneticisi::NotEkle` zaten ekranda uzun süre görünen bir mesaj gösteriyor (değişmedi), ayrıca not listesine yazıyor (değişmedi).
- Notlar sekmesi kalktığı için son üç ipucu envanterde seçili eşyanın altındaki açıklama alanında **"Bulunan ipucu: …"** satırları olarak gösterilir. Böylece oyuncu tekrar bakabilir ve görev çözülebilir kalır. Hiçbir ipucu silinmedi; `AGorevYoneticisi::Notlar` aynen duruyor.
- Haritada şu an `Gorev_*` nesnesi olmadığı için bu ipuçları oyunda hiç üretilmiyor olabilir. Bunu oyunda doğrulamadım.
- Görev adımları yalnız sol üstteki AMAÇ kutusunda (27.11'den beri gizli kalmaya devam ediyor; bu iş onu değiştirmedi).

## Doğrulama durumu
- Üç dosya, UE'nin kendi derleme komutuyla (`cl`) hatasız derlendi ve Live Coding derlemesi başarılı.
- **Oyunda denenmedi:** ekran görüntüsü (boş / 6 anahtar + 2 mühür, 1280x720 ve 1920x1080), yazı kesilmesi, G ile fırlatma, Tab ile kat değiştirme, envanter açıkken duraklama. PIE'de arayüz görüntüsü bu ortamdan alınamıyor.
- Live Coding yaması: editör kapanırsa `Build.bat` ile tam derleme gerekir.
