# Eşya takma, yazı ve el raporu (21.11.2026)

## 1) Yazılar neden "AAAA" görünüyordu — çözüldü
**Sebep:** Not panelinin el yazısı fontu `F_Caveat` (Content/assetler/Notlar/Fontlar) boş bir font varlığıydı: içindeki tipyüzü listesi **hiç yazı tipi dosyası içermiyordu** (`DefaultTypeface=(Fonts=)`). Slate bu durumda her harfi "eksik harf" kutusuyla çiziyor (kutu içinde A). Türkçe karakterle ya da yer tutucu metinle ilgisi yoktu; metin doğruydu.
**Yapılan:** `F_Caveat` içine `Caveat.ttf` yüz varlığı bağlandı (projedeki çalışan `F_Mahzen` ile aynı yapı). Eski hali: `Backup/esya_yazi_20261121/F_Caveat.uasset`.
**PIE'de görüldü:** "DOSYA A" notu artık "…eski maaş bordroları. İşe yaramaz." diye el yazısıyla okunuyor (ş, ı, İ, ç, ö doğru). Önce/sonra: `docs/ekran/yazi_once_AAAA.png`, `yazi_sonra_el_yazisi.png`.
**Taranan:** Projedeki tüm Font varlıkları (F_Mahzen, Staatliches, Teko, Alumni) dolu; tek bozuk olan F_Caveat'ti. **Rakamların** el yazısıyla çıktığı ayrıca bir rakamlı notla denenmedi; `{kod:...}` şifre yer tutucuları kod içinde çözülüyor ve metne yazılıyor (değiştirilmedi).
**Panel:** Kapat tuşu artık iki satır (büyük "[Q] Kapat" + küçük açıklama); önceki tek satır panelin dışına taşıp kesiliyordu. Açılış/kapanış solması ve arka plan bulanıklığı önceki turda eklenmişti (kod var; bu turda bulanıklık karede görüldü).
Fener ile soluk yazının belirginleşme mantığına dokunulmadı; **soluk yazı (fener) akışı bu turda ayrıca denenmedi**.

## 2) Eşyalar yerine takılırken — kök sebep bulundu
**Asıl hata:** Yuvaya eşya takılınca oyun mantığı `Durum`'u sunucuda değiştiriyor ama takılan eşyanın modelini gösteren görünüm yalnızca istemcide (`OnRep_Durum`) güncelleniyordu. Tek oyunculu ve host'ta takılan eşya **hiç çizilmiyordu** — "sadece yazı çıkıyor" şikâyeti buydu. `GorevSistemi.cpp`'de sunucu tarafında da `GorunumuUygula(false)` çağrılıyor (yalnız görünüm).
Eklenenler (hepsi `AGorevNesnesi` görünüm kodu, mantık değişmedi):
| Konu | Durum |
|---|---|
| Takılan eşya oyuncu tarafından yuvaya **kayarak girer** (0.55 sn) | Kodlandı; **sigorta ile PIE'de görüldü** (3 sigorta da panoda, cam/çizgili gövde) |
| Kıvılcım (kısa beyaz-mavi flaş) + yuvada **sönük yeşil LED** (nokta ışık) | Kodlandı; **LED/kıvılcım karede ayrıca seçilemedi** (karelerden biri tamamen karanlık çıktı, nedeni bilinmiyor) |
| Bidon varile doğru **eğilir** (varilin üstünde yeni bidon modeli) | **PIE'de görüldü** (eğik bidon, el uzanmış). Seviye göstergesi **yapılmadı**. |
| Vana çarkı yuvaya otururken döner | Kodlandı; **görülmedi** |
| Fotoğraf yerine oturur | Mantık/model var (küçük kart); kart sepya materyal aldı; **görülmedi**; numara/yanlışta geri çıkma **yapılmadı** |
| VHS kaset oynatıcıya kayar, ışığı yanar | Genel kayma+LED kodu geçerli; **ekranın açılması yapılmadı**, görülmedi |
| Alınan eşya ele doğru kayıp küçülerek kaybolur (0.38 sn) | **PIE'de görüldü** (sigorta elin yanında kayıyor) |
| Jeneratör varili "çalışırken" hafif titrer (`depo.jenerator` bayrağı) | Kodlandı; **görülmedi**; ip geriliyor (mevcut kayma animasyonu) ama "geri dönsün" **yapılmadı** |
| Şifre/tuş panelleri: tuşa basılma, yeşil yanma, kasa açılma | **Yapılmadı** (mevcut panel olduğu gibi) |

## 3) Eller
**Sebep:** Eller 19.11'de isteğin üzerine `bElGorunur = false` ile kapatılmıştı; kod (kollar, parmaklar, uzanma) hazırdı. Yeniden açıldı: `ElBileseni.h` varsayılanları `bElGorunur=true`, boyut 1.35→1.0, dolgu ışığı 3.5→0 (ilk denemede eller beyaza patlamış ve çok büyüktü).
**PIE'de görüldü:** sağ el fener sapında, sol el boşta; eşya alırken, panele ve varile **sol el uzanıyor**. Önce/sonra: `eller_ilk_deneme_beyaz.png`, `eller_sonra.png`, `esya_takma_4kare.png`, `sigorta_takma_sonra.png`, `bidon_varil_sonra.png`.
Zaten bağlıydı (bu turda eklenmedi): alma (E), kapı itme, çekmece/dolap açma (tutma), görev nesneleri (poz: al/tut/it/bas). **Hareket tipi olarak ayrı yapılmayanlar:** şalter indirme, vana çevirme, ip çekme, tuşa basma, kâğıt tutma için özel poz/hareket (hepsi genel "Tut/Bas" pozunu kullanıyor). **Parmak/animasyon kalitesi gözle iyi görünüyor ama yürürken/koşarken denenmedi.**

## Akıcılık
Her karede yalnızca küçük hesap eklendi. PIE'de takılma gözlenmedi; **kare süresi ölçülmedi**.

## Geri alma
- Font: `Backup/esya_yazi_20261121/F_Caveat.uasset` geri kopyala.
- C++: `Backup/esya_yazi_20261121/*.eski` (GorevSistemi.cpp/.h, ElBileseni.h) veya `git revert`.
- Eller: `mahzen.el.goster 0` ile geçici kapanır.
- Bidon materyali: `BaseColorFactor` ayarı sıfırlanır (`Backup/aa_son_20261121/oda_materyal_eski.json`).
- Çerçeve içi fotoğraf kartı: `Gorev_salon.cerceve*` → `dolu_materyal` boşalt.
- Not: `Content/` git dışında olduğu için font ve materyal değişiklikleri commit'te yok.
