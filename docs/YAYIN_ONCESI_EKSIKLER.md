# Yayın öncesi eksikler ve açık işler (16.11.2026)

Bu belge, o güne kadar yapılanların "bitti sayılmaması" gereken kısımlarını toplar. Sayılar kaba tahmindir; oyun baştan sona
oynanarak ölçülmemiştir. Kaynak: proje notları ve 16.11 oturumunun PIE testleri.

Kaba hazırlık: arkadaş testi hazır, ücretsiz kısa demo ~%60, ticari 1.0 ~%35–40.

## 1. Yayını durduran işler

1. **Test modları açık.** 47 kapıda `TestModu_KilitsizAc=True`, kızda `bTestModu` açık. Yayın sürümünde kapatılacak.
2. **Doğrulanmamış değişiklikler** (PIE'de görülmedi): görsel paketi 14.11, netlik paketi, mahzen yüzey/detay, mahzen dönüşümü 15.11,
   duvar/zemin gerçeklik katmanı, duvar detayı (süpürgelik/decal), güvenlik ekranları, harita ekranı (H), CCTV Faz 4,
   güvenlik odası, kız anahtar fırlatma/animasyon son hâli, halı, jumpscare boğma sekansı, kız 992k rig.
3. **Performans ölçülmedi.** Gölgeli ışık yükü yüksek, VRAM/RAM sorunları, editör çökmeleri; GPU süresi hiç ölçülmedi.
   Hedef donanım listesi ve `stat unit` ölçümü yok.
4. **Shipping derlemesi yok.** Yalnızca Development paketlendi. AppID hâlâ 480 (test). Mağaza sayfası, SteamPipe yok.
5. **Açık oynanış hataları:**
   - Günlükte her açılışta `MahzenHarita: BU TOHUM BASLANGICTA BITIRILEMEZ` hatası; çıkmaz ekranı bastırılıyor (olası soft lock).
   - Kız bakmayan oyuncunun yanında dakikalarca bekleyebiliyor.
   - Aynı mod art arda gelebiliyor.
   - Kız mod değişince eski tetik noktasına gitmeye devam ediyor.
   - Oyun başında ~20 sn mod adı boş (kız öldürmüyor).
6. **Harita yükleme.** Editörde World Partition haritası kısmi yükleniyor (2480/3347 aktör): eksik duvar/zemin/kapı.
   `Content/Python/init_unreal.py` bunu otomatik düzeltiyor. Paketli sürümde sorun olup olmadığı ölçülmedi.
7. **Lisans denetimi yok.** Fab, itch, OpenGameArt, Tripo, MetaHuman varlıklarının ticari yayına uygunluğu doğrulanmadı.

## 2. Eksik özellikler

- İstemcide mod geri sayımı ve sayaç widget'ları yok; oyuncu adları ve sesli sohbet yok.
- Host düşünce oyun biter (host migration yok).
- Kayıt/DEVAM ET yalnız host'un konumunu kaydeder.
- Sonradan giren oyuncu için oyun sonu koruması yok.
- 2. kat navmesh ve kapı/anahtar grafiği, koridor açma (15.11) sonrası doğrulanmadı.
- Fener pili hiç dolmuyor (120 sn'de ölüyor); pil toplama/doldurma kararı bekliyor.
- Pano kalan kartlar: m21/m36 (fener), m43 (kurulamadı).

## 3. Yaramaz bebek (Cursed Doll) — bekleyenler

Yapıldı: Fab `cursed_doll` Blender'da riglendi (`/Game/BebekAnim/Cursed/SKM_CursedDoll`), 8 klip betikle üretildi
(`Tools/BebekAnim`), C++ sıçrama/tutuş/fırlatma akışı, yanan fener, yere düşünce sönme, yüzün kameraya yapışması.

Doğrulanmadı veya açık:
- Pozların oyunda nasıl göründüğü (kol açıları, fenerin elde duruşu, geçişler); editör animasyonu tick'lemediği için yalnız çubuk figür önizlemesi var.
- Bebeğin kolları kısa (~14 cm) ve parmaksız; tutuşta fener ile eller arasında birkaç cm fark olabilir.
- Fener ışığı yalnız sunucuda/tek oyunculuda kuruluyor (uzak istemciler yalnız LED parlamasını görür).
- Jumpscare'deki ekran bulanıklığı (DOF) bebek sıçrayışında yok.
- Kullanıcı "fener yanıp sönüyor" dedi; PIE'de yeniden üretilemedi. Şüpheliler: kız yakınken fener titremesi (tasarım), bebeğin fener nesnesi (LED sinüsü kaldırıldı, ışık bütçesi artık dokunmuyor). Kullanıcıdan `mahzen.FenerKizTitreme 0` testi bekleniyor.
- Oyun başında BP `FenerAcik=True` iken ışık kapalı görünüyor (başlangıç tutarsızlığı); çalma/geri verme anında senkron düzeltildi.
- Fab glTF materyalleri Translucent idi; Opaque/Masked'e çevrildi (Fab materyal instance'ları değişti).

## 4. Küçük kusurlar

- Son canlı oyuncu çıkınca oyun sonu 'Jumpscare' türüyle geliyor (sebep yazısı yanlış).
- Yeni menü yazıları varsayılan fontta (F_Mahzen değil).
- `ModAtmosferi` güneş hedef sabitleri hâlâ 10 yazıyor; editörde direction light şiddeti 0 olduğu için etkisiz.

## 5. Önerilen sıra

1. Yeni özellik ekleme dondurulsun.
2. Demo tanımlansın (oda sayısı, çıkış kapısı, 10–15 dk) ve test modları kapatılsın.
3. Shipping paketi alınıp 3–5 yabancıya oynatılsın.
4. En büyük 10 sorun düzeltilsin, performans ölçülsün.
5. Steam mağaza sayfası açılsın.
