# Oda görev cilası raporu (21.11.2026)

**Dürüst özet:** İstenen 9 maddeden yalnızca **madde 1'in (hata düzeltme) büyük kısmını** yaptım. Madde 2-9 (görev yazısı arayüzü, eşya modelleri, animasyonlar, "elektrik geldi" anı, görev bitişi, ses, dekor, yön bulma) **yapılmadı**: bunlar C++/UMG/animasyon işi, derleme ve çok tur test ister; tek turda yarım-yamalak yapmak yerine hiç dokunmadım. Oyun mantığı, şifreler, co-op ve düşman değişmedi.

## Madde 1 — yapılanlar
| Konu | Ne yapıldı | Durum |
|---|---|---|
| Salon monitöründe editör ekran görüntüsü + "KMC" | Monitörün önüne konmuş `Ekran_Kaydı_2026-02-03...` MediaPlate aktörü (ekran kaydı videosu oynatıyordu) gizlendi (silinmedi). TV'nin ekran yuvasına grenli statik materyal (`MI_Gv_Sinyal`) verildi. | **PIE'de görüldü**: ekran grenli statik. Kalan: TV çerçevesindeki küçük baskı logo ("CMC"/"KMC" benzeri) mesh dokusuna gömülü, **kaldırılmadı**. |
| Güvenlik monitörleri düz yeşil kare | 16 `Gv_Ekr*` düzlemine `MI_Gv_Sinyal` (mevcut `M_CctvCrt` ile grenli/çizgili parazit) atandı. Kaymış olan ekran düzlemleri (Gv_Ekrm0/m3 serisi) TV camına oturtuldu. | **PIE'de görüldü** (güvenlik masası, 2 monitör). Yanıp sönen animasyonu kare görüntüden doğrulanamadı; materyalde senkron/parazit zamanla değişiyor ("yanıp söner" **ölçülmedi**). Doğu (E) monitörleri ve 2. kat kopyaları gözle kontrol **edilmedi**. |
| Salon TV kasası beyaza patlıyor | `M_Tv_Govde_Eski` koyu materyal 4 slottan 2'sine denendi; doğru slot bulunamadı | **YARIM**: yan/arka yüz hâlâ açık beyaz. Slot 3-4 atandı (etkisi küçük), slot 5 denenmedi. |
| Şömine etiketi | Haritada şömine **yok**; "soluk yazı" bir karton kutunun üstünde. Etiket kutuya uydu: nesne adı "Kutunun üstündeki soluk yazı" yapıldı. İpucu metni (`GorevSistemi.cpp:1590`) da değişti — **derleme gerekir**, derlenmedi. Betikler (`gorev_tasarim.py`, `gorev_yerlestir.py`) güncellendi. | Seviye verisi kaydedildi; C++ metni **yalnız koda yazıldı**. |
| İngilizce yazılar | "CAUTION WET FLOOR" bulunamadı. Bulunanlar: duvar kan yazıları (`KanYazi_*`: I SEE YOU, LEAVE THE SEALS, DON'T LOOK BEHIND, IT'S HERE, RUN) — **decal dokusu olduğundan yeni doku gerekir, yapılmadı**; 2 adet `TextRenderActor` "First Person Template" (harita dışı kalıntı) — dokunulmadı. | **Yapılmadı.** |

## Gözlem
`Gv_Ekr*` ekranları M_CctvCrt'nin `Goruntu` dokusuna bağlı değil (parazit modunda); gerçek kamera görüntüsü yok.

## Akıcılık
Yeni materyal parazit ve çizgi hesaplıyor (16 küçük düzlem). **Kare süresi ölçülmedi**; PIE'de takılma gözlenmedi.

## Geri alma
- `Backup/aa_son_20261121/gv_ekran_eski.json`: Gv_Ekr* eski materyal yolları (`MI_G_CRT_Turkuaz`). `gv_ekran_konum_eski.json`: konumu değişen düzlemlerin eski konumu (E serisi geri alındı).
- `salon_tv_slotlar_eski.json`: Salon TV'nin eski 6 materyal yolu.
- MediaPlate `Ekran_Kaydı_2026-02-03_024254`: Outliner'da "Hidden" kapat.
- Nesne adı: `Gorev_salon.yazi` → `isim` = "Şömine üstündeki soluk yazı".
- Dosyalar: `git revert` ile GorevSistemi.cpp.

## Ekranlar
`docs/ekran/g_ekran_gv2.png` (monitör kayması, önce), `g_son_gv.png` (sonra), `g_ekran_tv2.png`/`g_son_tv.png`/`g_son2_tv.png` (Salon TV).
Git: yerel commit, push yok, Content git dışı.

---
# 2. TUR (aynı gün): "diğerlerine de dokun" — madde 2-9

**Derleme:** C++ iki kez derlendi (başarılı), editör yeniden açıldı. Aşağıda "PIE'de görüldü" = engine'in kendi ekran karesiyle (`shot showui`, yalnız oyun/editör penceresi) doğrulandı.

## Madde 2 — görev yazısı ve ekran yazıları (`GorevSistemi.cpp`, `EtkilesimIpucuHUD.cpp`)
| İş | Durum |
|---|---|
| Sol üst AMAÇ kutusu: yazı 17→25 punto kalın, zemin %55→%80 koyu, solda amber çizgi, genişlik 760→1000 | **PIE'de görüldü** |
| Yeni amaçta birkaç sn parlak, sonra soluklaşma (renk 3 sn tam, 4 sn'de sönüyor) | Kodlandı, derlendi; **soluklaşma zamanla görülmedi** |
| "Aldın / Bunun için ... lazım" kutusu: yazı 20→26 kalın, genişlik 1000, bilgi=sarı çizgi, engel=kırmızı çizgi (daha doygun, 9 px) | Kodlandı; **PIE'de yalnız "Elektrik geldi!" bilgi kutusu görüldü** (sarı çizgi, büyük) |
| Etkileşim yazısı: isim 25→32, eylem 19→27, tuş 17→25 punto | Kodlandı, derlendi; **PIE'de ayrıca bakılmadı** |
| Basılı tutma: çubuk yerine daire şeklinde dolan gösterge (`SDaireGosterge`) | Kodlandı, derlendi; **görülmedi** (test zinciri basılı tutma yapmıyor) |
| Not paneli: arkada bulanıklık + loş perde (açılışta belirir), kapanırken 0.22 sn soluyor, kapat yazısı 15→20 punto kalın | Kodlandı, derlendi; **görülmedi** |
| Kilit/şifre paneli için ayrı yumuşak açılma | **Yapılmadı** (not paneline yapıldı, şifre kutusuna dokunulmadı) |

## Madde 5 — "elektrik geldi" anı
Depo görevinin son bayrağı (`depo.tamam`) yerel olarak yanınca: lambalar önce söner, sonra anahtardan dışa doğru 0.07 sn arayla titreyerek yanar, 7. lamba çırpınıp söner, kamera ~1.7 sn hafif titrer, ekranın üst kısmında büyük "ELEKTRİK GELDİ" yazısı çıkar, `WAV_LightFlicker02` çalar. **PIE'de görüldü:** büyük yazı + kart. **Lamba dalgası:** ilk sürümde yalnız 3 lamba yakalandı (görünür olanlar); görünürlük şartı kaldırıldı, **yeniden derlenmiş hâli test edilmedi**. Kamera titremesi ve lambaların sırayla yanması gözle **görülmedi** (kare yakalamayla doğrulanamaz).

## Madde 6 — görev bitişi
Yeni biten her görev için sağdan kayarak gelen "GÖREV TAMAMLANDI / Depo 1/11" kartı + kısa sıcak ekran parlaması + sayaç nabzı (sol üst kutu %10 büyüyüp küçülür) + `WAV_ui-complete` sesi. Kilit açılınca "KİLİT AÇILDI" kartı. **PIE'de kart görüldü.** Kasa/kutu açılma animasyonu ve Salon sonu özel ödül anı: **yapılmadı** (yalnız genel kart+parlama).

## Madde 7 — ses
Mevcut ve zaten bağlı: tuş doğru/yanlış/bip, kaset takma, ip gıcırtısı, çekmece aç/kapat (mobilya sistemi), metal tıklama, kağıt, kasa mandalı. Bu turda eklenen: görev tamamlandı sesi, elektrik lamba sesi. **Projede olmayan:** bidon boşaltma, sigorta kıvılcımı için özel kayıt (Fire_Sparks01 var ama bağlanmadı), jeneratör motoru öksürme/çalışma, elektrik gelirken uzaktan uğultu ve "dolgun oda sesi". Ses uydurmadım.

## Madde 3 — eşyalar
| Konu | Durum |
|---|---|
| Salon kırmızı düğme → pirinç | Yapıldı, **PIE'de görüldü** (küçük pirinç/krem düğme). Etiket eklenmedi. |
| Depo varil/bidon fazla mavi | Rengi yeşilimsi-kahve paslıya çekecek ton değeri verildi (`BaseColorFactor` 2.4/1.1/0.4); ilk deneme (0.5) hâlâ mavi kalmıştı, **yeni değer görülmedi**. |
| Sigorta panosu küçük | Yapıldı: yuvaların arkasına koyu metal pano kutusu, altlarında renkli işaretler (sarı/mavi/kırmızı), üstte "SİGORTA PANOSU" yazısı. **PIE'de görüldü.** "İ" harfi yazı fontunda biraz kutu gibi çıkıyor. Eksik yuvada yanıp sönen LED **yapılmadı** (yuva durumuna bağlamak kod ister). Cam sigorta modeli **yapılmadı**. |
| Salon fotoğraflar sepya | Fotoğraf kartlarına prosedürel sepya+vinyet materyali verildi (silik yüz/numara için doku gerekir; **doku içe aktarma editörü çökertti, vazgeçildi**). **Görülmedi.** |
| Boş çerçeveler | Çerçeve koyu ahşap, iç sepya tonu değeri verildi; ilk deneme iç kısmı siyah bırakmıştı, **yeni değer görülmedi**. |
| Güvenlik masa/çekmece beyaza patlıyor | Masa tonu gri-yeşile çekildi; **PIE'de görüldü** (soluk gri-yeşil, patlama yok). |
| VHS kasetler | İncelemede zaten siyah plastik + kâğıt etiket görünüyor; **değiştirilmedi** (neyin "parlak yeşil" olduğu bulunamadı). |
| Depo kırmızı kablo | Haritada bulunamadı, yapılmadı. |
| Saat tuş takımı yeri/büyüklüğü | **Yapılmadı.** |

## Madde 4 — animasyonlar
Çekmece kayması mevcut mobilya sistemiyle zaten var. Kaset/sigorta/bidon/ip/tuş basma/çerçeve kayması/okurken kamera yaklaşması animasyonları **yapılmadı** (el/rig animasyonu işi).

## Madde 8 — yaşanmışlık
17 çarpışmasız dekor eklendi (`AA_Dekor_*`): Güvenlik masada kahve fincanı + 3 kâğıt + devrik sandalye; Depo 2 sandık, alet kutusu, 2 çuval, karton; Salon devrik sandalye, kitap, çay fincanı, 2 kâğıt; "YÜKSEK GERİLİM" duvar yazısı. İlk yerleşimde kâğıt meshleri 1.6-2 m çıktı, 32 cm'ye küçültüldü. **Yalnız Güvenlik masası PIE'de görüldü** (kâğıtlar küçültülmeden önce); diğer odalar, küçültülmüş hâller ve yazının yönü **görülmedi**. Vardiya çizelgesi, zincir, yağ lekesi **yapılmadı**.

## Madde 9 — yön bulma
80 sn boyunca hiçbir görev bayrağı değişmezse tek seferlik "Takıldıysan: <amaç>" mesajı (kodlandı, derlendi, **görülmedi**). Hedef nesne yakınında hafif ışık/ses ipucu **yapılmadı**.

## Akıcılık
Yeni kod her karede küçük listeler dolaşıyor; **kare süresi ölçülmedi**. PIE'de takılma gözlenmedi.

## Geri alma (2. tur)
- Yeni aktörler: `AA_Dekor_*`, `AA_Pano_*`, `AA_Depo_YuksekGerilim` (liste: `Backup/aa_son_20261121/aa_yeni_aktorler.json`). Sil.
- Materyal tonları: `Backup/aa_son_20261121/oda_materyal_eski.json` (hepsi "override yoktu" → `BaseColorFactor`/`RoughnessFactor` parametrelerini sıfırla).
- C++: `git revert` (GorevSistemi.h/.cpp, EtkilesimIpucuHUD.cpp).
- Ses/yardımcı: `Tools/gorev_canli.py` — görev zincirini PIE'de oyuncu nesnelerin önüne giderek oynatan test aracı.

## Bir hata (açıklama)
Test sırasında iki kez ekran bölgesi kaydı kullandım; ilkinde VS Code, ikincisinde başka bir pencere yakalandı (kişisel içerik). Dosyaları hemen sildim, projeye girmedi. Sonrasında yalnız oyunun kendi karesini kullandım.
