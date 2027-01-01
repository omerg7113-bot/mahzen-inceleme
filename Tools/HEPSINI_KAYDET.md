Yeniden baslatinca (takili surec gidince) sirayla, MCP execute_python ile. P = u.SystemLibrary.get_project_directory()
0. Dosya kilidi bos mu bak (Content/Mahzen/Materyal/M_Mahzen_Duvar.uasset). Harita temiz mi (kirli 0).
1. Tools/Odalar/mobilya.py  GERI=False, ODA='1salon,1mutfak,1yatak,1cocuk,1ofis,1lavabo,1depo,1guvenlik,1tapinak'
2. Tools/Odalar/mobilya.py  GERI=False, ODA='2salon,2mutfak,2yatak,2cocuk,2ofis,2lavabo,2depo,2guvenlik,2tapinak,2kutuphane'
3. Tools/Kapi/ev_kapisi.py  UYGULA=True; KAYDET=True
4. Tools/Zemin/ust_kat_25_12.py  GERI=False; KAYDET=True (ZTIP=4, DTIP=2 varsayilan) -> KAYIT [True, True, True]
5. Haritayi ve kalan kirli paketleri kaydet (MI_H_* halilar dahil), kirli 0 0 gor.
6. Oyun: kare suresi temiz bellekle olc; 2salon K4_106 noktasi; mahzen.ModTest ini'de yok, istenirse 3.

## ONCE DERLE (25.12 aksam eklendi)
Isik sistemi, kirmizi alarm, kizin gorunmezlik duzeltmesi ve esya dagitimi yalniz Live Coding ile yuklendi. Yeniden baslattiktan sonra EDITOR ACILMADAN tam derleme (Build.bat MyProject2Editor Win64 Development) yapilmali, sonra editor acilip yukaridaki adimlar uygulanmali.

## DUVAR KAGIDI YIRTIKLARI (25.12 aksam)
KAYDET=True ile Tools/Kutuphane/kagit_guncelle.py calistir (M_EskiKagit). Eski hal: Saved/Yedek_25_12_yirtik. Dosya kilidi yuzunden 17:09 da kaydedilemedi.

## BEBEK (25.12 aksam)
SADECE_BEBEK=True ile Tools/Koridor/bebek_yarat.py calistir (Dk_Bebek_Yaramaz, 1. kat Cocuk odasi), sonra haritayla kaydet.
Kiz ve kapi kilidi DefaultEngine.ini icinde: DusmanKapali=0, OdaTestModu=0 (diskte, kalici).

## GORUNMEZ ENGELLER (25.12 aksam) - MOBILYADAN SONRA CALISTIR
Mobilya adimlari bitince Tools/Odalar/carpisma_duzelt.py calistir (98 parca), sonra haritayi kaydet. Dogrulama: PIE icinde gizli ve carpisan tek parca Merdiven_Rampa olmali.

## DORT HARITA (29.12 aksam) - EV KAYDINDAN SONRA
Kullanici istegi: derle, editoru ac, dort haritayi oyunda tek tek gezsin. Ev kaydi bitince her biri icin /Game/FirstPerson/Maps/{Karakol,Mezbaha,Okul,Otel} olustur (Tools/Haritalar/karakol_kur.py + haritalar_kur.py), PlayerStart + PostProcess + kapilar acik (OdaTestModu) + kiz yok, kaydet; oyunda yurunebildigini PIE ile dogrula. Karakol Z sozlugu: Bodrum 356, Zemin kat 648 (digerlerinden sonra kurulursa Z yeniden doldurulmali).
29.12 18:20: acik editorde iki bina eklenince bellek 27 GB oldu, PIE baslatilmadi, binalar kaldirildi.
