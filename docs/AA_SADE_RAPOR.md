# AA sade rapor (21.11.2026)

**Kısaca:** Bu turda sadece iki küçük şey yaptım ve oyunda ölçtüm. Maddelerin çoğunu (duvar, zemin, tavan, kapı detayı, süpürgelik/korniş, fener modeli, el, toz, film greni, dekor) **yapmadım**. Her biri ayrı, ölçülmesi gereken büyük iş; tahminle "yaptım" demek istemedim.

## Yapılanlar
1. **Tavan lamba panelleri** (40 adet, `M_LambaPanel` -> `MI_LambaPanel_Soguk` / `_Sicak`): beyaza patlıyordu (Güç 5). Güç 1.0-1.1'e indi, renkler: soğuk = yeşilimsi-mavi, sıcak = turuncu-sarı.
   - **Oyunda ölçüldü** (PIE, aynı 8 nokta, 1280x720): 255'e yakın (>245) piksel oranı 0.002 -> 0.000. Ortalama parlaklık ~1.5 -> ~1.3 (gerçek fark küçük, karanlık korundu).
   - Gözle: panel hâlâ açık renkli bir dikdörtgen, ama beyaz değil, yeşilimsi.
2. **Koridor lamba gövdeleri** (10 silindir): gri varsayılan materyal yerine yeni koyu metal `M_Lamba_Kasa_Koyu`. Editörde okundu, oyunda ayrıca bakılmadı.

## Hesaba katılan bulgu
- Fener açıkken zemin 1-2 m ötede bile çok az görünüyor (karelerde ortalama parlaklık ~1.5/255, kararan alan %93). Son commitlerde fener menzili ve alanını bilerek küçültmüşsün, o yüzden fener ayarına **dokunmadım**; ama "fenerle gittiğin yeri görme" isteğin için bu değere bir bak.

## Yapılmayanlar
Hata taraması (roughness, z-fighting, gömülü eşya, bulanık doku), lamba halesi/kurum/kablo, yanıp sönen lamba sınırı, duvar-zemin-tavan-kapı detayları, süpürgelik/korniş, fener/el modeli, kamera sallanması, sis/toz/grain, dekor.

## Akıcılık
Kare süresi **bu turda ölçmedim** (`stat unit` alınmadı). Yapılan değişiklikler yalnız parametre ve materyal atamasıdır, maliyet artırmaz, ama ölçülmedi.

## Geri alma
- `Backup/aa_son_20261121/lambapanel_mi_eski.json`: eski Renk/Güç değerleri. `MI_LambaPanel_*` üzerinde bu değerleri geri yaz.
- Gövde materyali: 10 `Dk_Koridor_*` silindirinde materyali `/Engine/EngineMaterials/DefaultMaterial` yap.

## Ekranlar
`docs/ekran/s_once_*.png` ve `s_sonra_*.png` (8 sabit nokta).
Git: yerel commit, push yok. `Content/` git dışı, SecurityToken satırı eklenmedi.

## Ek (aynı gün): dik panel + avize/floresan ışığı
- **20 dik duran lamba paneli** (pitch 90 ile ayakta duruyordu) yatay konuma getirildi (pitch/roll 0, yaw korundu). Eski açılar: `Backup/aa_son_20261121/isik_duzeltme.json` ("dik").
- **Işığı olmayan 29 armatüre** (22 floresan, 7 avize) gölgesiz nokta ışık eklendi (`AA_Isik_Flor_*` soğuk yeşilimsi, `AA_Isik_Avize_*` sıcak; şiddet 1.2, menzil 420, mevcut ışıklarla aynı değerler). Geri almak için bu adlı aktörleri sil.
- **PIE'de görüldü:** doğu koridorunda panel yatay, yanıyor, patlayan piksel 0. Ortalama parlaklık ~1.3-2.7 (karanlık korundu). Kare süresi ölçülmedi.

## Ek 2: ışık dengesi (koridor + fener + ortam)
- **Koridor/hol ışıkları:** önceki turlarda kapatılan (IsikYariya etiketli) 37 aktör geri açıldı (`geri()`). Hol ışıkları kırmızı tonda (eski karar).
- **Ortam (PPV ambient cubemap):** 0 -> 1.0, soğuk mavi-gri ton (eski değer 3.5 fazla bulunmuştu).
- **Fener (Config/DefaultGame.ini, editör YENİDEN BAŞLATILINCA geçerli):** ProfilSiddetOlcegi 3.33->4.7, Menzil/Koridor/Oda 700->1600, Salon 900->2200, Merdiven 600->1300, DolguOrani 0->0.05, AltDolguYuzde 0->3. Eski ini: `Backup/aa_son_20261121/DefaultGame.ini.once_isik`. Ini değişikliği commit'lenmedi (SecurityToken riski).
- **PIE'de ölçüldü** (şiddet için `mahzen.FenerProfilOlcek 1.4` vekil olarak; menzil/dolgu ini'de, ölçülmedi): hol fener kapalı ort. parlaklık 1.5 -> 4.1, kırmızı duvar/zemin dokusu görünür; patlayan piksel 0. Bir karede (hol, fener açık) ışıklar sönük çıktı, nedeni araştırılmadı (oyun olayı olabilir). Kare süresi ölçülmedi.
- Kareler: `docs/ekran/s_denge_*.png`.
