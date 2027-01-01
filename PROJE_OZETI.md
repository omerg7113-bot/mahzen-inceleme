# Mahzen: proje özeti (önce bunu oku)

Unreal Engine 5.6 ve C++ ile yapılan, birinci şahıs, 1-4 kişilik co-op korku oyunu. Öğrenci projesi, geliştirme sürüyor (Ocak 2027).

## Durum
| Harita | Ana fikir | Durum |
|---|---|---|
| Mahzen (ev) | Odaların lanet eşyasını bul, kapıya as, yak; kızdan kaç | Oynanıyor |
| Karakol | Güvenlik kayıtlarını izle; kayıttaki saat, anahtar dolabının şifresidir | Baştan sona oynanıyor; co-op denenmedi |
| Yurt / okul | Zil çalınca odaya gir, kapıyı kapat | Bina hazır, kural yalnız tasarım |
| Mezbaha | - | Bina hazır, oynanış yok |
| Otel | Hikâyenin finali | Bina hazır, oynanış yok |

## Nereye bakmalı?
- `Source/MyProject2/`: oyunun C++ kodu
  - `KarakolDava.*`, `KarakolDagitim.cpp`, `KasetIzleyici.*`, `SelimGiris.cpp`: Karakol bölümü
  - `LanetSistemi.cpp`, `AnahtarDagitici.*`, `KizHedefSecici.*`: ev bölümü ve düşman
  - `EtkilesimSunucu.cpp`: co-op'ta sunucu kararları
- `docs/HIKAYE.md`: hikâye (sürpriz bozar)
- `docs/KARAKOL_TASARIM.md`, `docs/YURT_TASARIM.md`: bölüm tasarımları
- `Tools/`: haritaları ve modelleri üreten Python betikleri

Modeller, dokular ve haritalar bu kopyada yok; oyun yalnız bu dosyalarla derlenip açılmaz. README'nin oyun özeti yalnız ev haritasını anlatır.

## Yorum istenen konular
1. Kodun düzeni ve okunabilirliği
2. Oyun fikirlerinin özgünlüğü ve haritaların birbirini tamamlaması
3. Bir öğrenci projesi için kapsam: ne bitirilmeli, ne kesilmeli?
4. Hikâyedeki boşluklar
