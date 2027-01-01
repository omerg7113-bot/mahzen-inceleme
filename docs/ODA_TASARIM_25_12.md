# Oda içi tasarım (25.12) — betikte hazır, haritaya KAYDEDİLMEDİ (dosya kilidi)

Kaynak: `Saved/Zemin24/yerlesim.json` (2028 aktör), `Saved/Zemin24/katalog.json` (3871 mesh). Duvar kâğıtları, zemin, tavan ve fener aynı kalır.

## Bulunan sorunlar
1. 2. kat neredeyse birebir 1. katın kopyası: aynı eşya, aynı koordinat.
2. Yemek masası (salon) ve mutfak masasının çevresinde sandalye yok.
3. Dönem karışık: düz ekran TV, bulaşık makinesi, modüler dolap, metal ranza, dizüstü ile antika yan yana.
4. 1. kat salonda TV dolabı doğu duvarından ~85 cm açıkta.
5. Ofiste iki yassı sandık kitaplıkların önünü kapatıyor.
6. 1. kat çocuk odasında iki halı üst üste; iki çalışma masası bitişik.
7. Uzun salon (484x1541) bölgelere ayrılmamış.

## Ana fikir
- 1. kat: ailenin yaşadığı kat. Düzenli, sıcak, birden bırakılmış.
- 2. kat: olayın geçtiği kat. Aynı aile, ama eşya devrik, örtülü, eksik; tarikat izi artıyor.

## Yerleşim kuralları
- Her odada bir odak (şömine, yatak, sunak) ve ona dönük bir grup.
- Yürüme yolu en az 110 cm; kapı önünde 120 cm boşluk; anahtar noktasına erişim kapanmaz.
- Büyük eşya duvara 2-5 cm; sandalyeler masaya hafif açılı.
- Her yüzeyde 3-5 küçük eşya, farklı boyda; oda başına tek küçük hikâye.

## Odalar
| Oda | 1. kat | 2. kat |
|---|---|---|
| Salon | Şömine: Sofa_01, ArmChair_01, coffee_table_round. Orta: piyano + tabure. Kuzey: dining_table + 6 dining_chair_02, vitrin. Düz ekran yerine tüplü TV | Koltuklar örtülü, bir yemek sandalyesi devrik, masa tek kişilik kurulu, piyano yok |
| Kütüphane | Pilot aynen kalır | Yemek takımı yerine okuma köşesi: round_wooden_table_01, 2 gallinera_chair, yere inmiş kitaplar |
| Mutfak | Kuzine odak; bulaşık makinesi kalkar; masaya 4 painted_wooden_chair_01; tezgâhta kap kacak | stovetop + painted_wooden_cabinet_02; masa duvara itilmiş, tek tabure |
| Yatak | GothicBed_01, iki yanda ClassicNightstand_01; ayakucunda sandık, karşısında ayna ve GothicCommode_01 | vintage_day_bed, tek komodin, açık bavul: aceleyle toplanma |
| Çocuk | Metal ranza yerine old_bed_frame; tek SchoolDesk_01 + SchoolChair_01; oyuncak rafı, sallanan sandalye pencerede | Boş yatak iskeleti, tahtaya dönük sandalyeler, tekerlekli sandalye pencereye bakar |
| Ofis | antique_desk odak, arkasında kitaplıklar, önünde iki misafir sandalyesi; sandıklar kalkar | Çekmeceler karıştırılmış, dosya dolabı devrik, duvarda notlar |
| Lavabo | Küvet + ayak havlusu, dolaplı lavabo ile ayna hizalı, hasır sepet | Ayna kırık, tabure küvetin yanında, havlular yerde |
| Depo | Duvar boyu wooden_bookshelf_worn, fıçılar köşede tek küme, orta açık | Sandıklar kapıya yığılmış gibi, geçiş 120 cm açık |
| Güvenlik | Ekranlar, Gv_* aynen; dizüstü ve ikinci tabure kalkar, masalar toplanır | Kablolar sarkık, koltuk devrik |
| Tapınak | Sunak odanın ekseninde, iki yanda kandelabr, önünde 4 sıra bank | Banklar devrik, ortada tek sandalye |
| Merdiven | ClassicConsole_01, ayna, askılık | Konsol boş, tablo yamuk |

## Dokunulmayacaklar (koda bağlı)
old_bath, retro_patterned_curtain, antique_desk_drawer_*, rustic_desk_drawer_*, nightstand_drawer_*, tv_stand_door_*, Gv_*, wooden_bookcases_with_books, wooden_storage_shelf, bebeğin olduğu fbx/scene grupları (önce ne olduğuna bakılacak). Çekmeceli takım taşınırsa gövde + bütün parçalar birlikte.

## Sıra
1. Bilgisayar yeniden başlatılır (takılı test süreci, bellek).
2. Yedek: Saved/Yedek_25_12_mobilya.
3. Önceki işin eksik kontrolü (oda_yol.py, kareler, oda_fps.py).
4. Odalar tek tek: yerleştir, kare al, yol ölç. Eski eşya gizlenir, silinmez.

## Kurulum (25.12 09:05)
- 19 oda editörde kuruldu, editör içi karelerle bakıldı (1. kat kütüphane pilotu ile iki merdivene dokunulmadı). Son hâl: `Tools/Odalar/mobilya_plan.py` (yerler), `mobilya.py` (uygulayıcı). Yukarıdaki tablo ilk fikirdir; yürüme yolu için sandalye sayıları azaltıldı.
- Yol ölçümü `yol_hepsi.py`: 353 hedef, 21 erişilemeyen; çoğu eski ağır mobilyanın dibinde. 2salon K4_106 odalar.py şöminesinin altında kaldı.
- Halılar: desen dünya merkezine göre çiziliyor; `hali_ortala()` düzeltir. Eğik duran üç halı düzleştirildi.
- YENİDEN BAŞLATINCA: ODA='1salon,1mutfak,1yatak,1cocuk,1ofis,1lavabo,1depo,1guvenlik,1tapinak' sonra '2salon,2mutfak,2yatak,2cocuk,2ofis,2lavabo,2depo,2guvenlik,2tapinak,2kutuphane'; kaydet; kirli 0 olduğunu gör; test oyununda bak.

## Oyun açılışında 1 dk donma (25.12 09:08)
- Çökme değildi. Bölge taraması 40 -> 43 -> 50 bölge; minik ceplere düşen lanetler ulaşılamaz sayıldı, 50 yeniden dağıtım ~64 sn sürdü.
- Düzeltme: MahzenHarita.cpp Kur(), 1-4 hücrelik cepler yok sayılır. DERLENDİ 09:16 (eski DLL kilitliydi, `UnrealEditor-MyProject2.eski_25_12.dll` adıyla duruyor; yeniden başlatınca silinebilir). Mobilyalı oyunda ölçüldü: 50 yerine 1 deneme.
- Denetim: oyun açıkken `Tools/Odalar/cep_*.py`. Doğrulama: günlükte "cozulemez dagitim 50" çıkmamalı; `mahzen.tohumtest 20`.
