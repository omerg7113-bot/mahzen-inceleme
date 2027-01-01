# KARAKOL ilerleme günlüğü

## 15.11 oturum
- Yedek alindi (Saved/HaritaYedek_KARAKOL). Ilk deneme: otomatik kayit cokmesi (StaticFindObject while serializing) -> harita orijinalden geri yuklendi, yeniden kuruldu.
- Yerlesim: Tools/kroki/karakol_uret.py (gercek oda boyutlari, 20 cm duvar araligi, gecit yakinligi >=160 cm). Rapor: docs/KARAKOL/YERLESIM.md.
- Ilk yerlesimde Cocuk Odasi kapisi G1-A gecit seridine bitisikti -> kural eklendi, yeniden kuruldu.
- Merdiven odasi gercekte 1234x262 (rampa dahil) -> istemdeki 300x400 kutuya sigmaz; kapi merkezi (~1864,1100) korunarak oda guney koridorun guneyine uzatildi (iki katta ayni XY).
- Merdiven deligi oda sinirina kirpildi (koridor zeminine tasmasin).
- Kod: UMahzenBolgeler + KapiGrafi koridor kümeleri + AnahtarDagitici küme grupları (200+küme); Build.bat Succeeded (62 sn). Geçit C kapıları (bp_kapı20/35) Mutfak anahtarına bağlandı; kilitli kümedeki anahtar noktaları grup 201/202 etiketlendi.
- Yapılmayan: ışık sızıntı çekimi, PIE yürüyüşü, stat unit, MuhurPanosu/KizHedefSecici/CctvSistemi sabit bağımlılık denetimi.
- 15.11 gece: kullanici krokisine (ss) uymak icin iskelet 1.5x acildi (KAROLCEK=1.5, koridor genisligi 160), ince 30 cm duvar kabugu (dis katı blok yok), dis sis/LocalFog gizlendi, haritadaki artik firca silindi. Salon 1500 cm oldugu icin kat1'de hol guneyine, kat2'de bati disina yerlesti.
