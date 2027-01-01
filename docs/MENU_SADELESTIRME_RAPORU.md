# Menü sadeleştirme (22.11) — YARIM

**Seçimler (kullanıcı):** zorluk = dikey liste; ana menü = sola yaslı liste; ayarlar = sekmeli sade.

**Yapıldı**
- **Ana menü (`W_AnaMenu`)**: 13 öğe sağdan sola yaslandı (x=%7,5, hizalama sol), metinler sola hizalı, sürüm yazısı sağ alta alındı (ÇIKIŞ ile çakışıyordu). PIE'de görüldü.
- **Zorluk ekranı (`/Game/blueprint/NewWidgetBlueprint`)**: kartlar, yüzde oranları, alt başlık, alt yazı silindi (Ad_*, Aciklama_*, Oran_*, Tehlike_*, Panel, AltBaslik, AltBilgi). Yerine: sol üstte "ZORLUK" + çizgi, 4 satırlık dikey liste (KOLAY/NORMAL/ZOR/UZMAN), yanında tek kelimelik açıklama (`Txt_Aciklama`) ve 4 tehlike noktası (`Pip_1..4`). Üzerine gelinen satır vurgulanır (yeni C++ `UZorlukListe`; widget buna reparent edildi, tıklama/başlatma BP grafiğinde aynı kaldı). PIE'de görüldü: liste, Normal vurgusu, 2 kırmızı nokta, "Dengeli.". Hizalama düzeltmesi (satırları sola yaslama, açıklamayı listeye yaklaştırma) **sonradan yapıldı, PIE'de tekrar bakılmadı**.
- Hover'ın (fareyle satır değiştirince vurgu/açıklama/nokta değişimi) PIE'de gerçek fareyle denenmesi **yapılmadı**.

**Yapılmadı**
- Ayarlar (`W_Ayarlar`) değiştirilmedi.
- Ana menüde sağda oda/oyuncu paneli yok (mevcut ayrı ön salon duruyor).
- Eşya taşıma (kendi ekranında el/fener/eşya yok, yalnız ikon; uzak oyuncuda sol elde eşya) yazılmadı.

**Geri alma:** `Backup/menu_20261122/` (W_AnaMenu, W_Ayarlar, NewWidgetBlueprint .uasset, MenuWidget .cpp/.h). `ZorlukListe.h/.cpp` yeni dosyalar; geri almak için widget'ı `UserWidget`'a reparent etmek yeterli.
