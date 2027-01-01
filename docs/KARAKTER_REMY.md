# Hazır karakter: Remy (Mixamo) — 22.11.2026

**Karakter:** Mixamo "Remy" (açık saçlı genç erkek, gri tişört, cargo şort, spor ayakkabı). Mixamo'dan "Breathing Idle on Remy" (With Skin, FBX, 30 fps) olarak indirildi: mesh + iskelet + idle animasyonu tek dosyada.
**Kaynaklar baktığım yerler:** Mixamo (3 sayfa karakter) ve Fab (ücretsiz korku/kız karakterler: Zombie Female Nurse, Free Killer Doll, NoEdge/Tony Flanagan kız serileri). İndirilen yalnız Remy.

## Yapılan
- `SourceAssets/Karakter/remy_idle.fbx` (git'e **konmadı**, 29 MB, Adobe içeriği) → `Tools/Mixamo/karakter_aktar.py` ile `/Game/Karakter/` (mesh `remy_idle`, `remy_idle_Skeleton`, `remy_idle_Anim`, materyal ve dokular).
- Haritada Ana Hol'de oyuncu başlangıç noktasının karşısında (1803, 2090, 351), 180 cm boyunda ölçeklenmiş, çarpışmasız, idle döngüsünde duran `AA_Karakter_Remy` aktörü.
- **PIE'de görüldü** (`docs/ekran/karakter_remy.png`): dik, dokular ve saç düzgün, idle oynuyor.

## Dersler
- İlk denemede karakteri `/Game/Mixamo/idle_Skeleton` üzerine kurmuş ve baş aşağı yerleştirmiştim. Sebep mesh/iskelet değil, benim yanlış `Rotator(0,180,0)` kullanmamdı (Python'da sıra roll, pitch, yaw: pitch 180 = ters). Karakter kendi iskeletiyle içe aktarılınca ve rotasyon düzelince sorun kalmadı.
- Remy'nin iskeleti X Bot'unkiyle **aynı asset değil** (`remy_idle_Skeleton`); önceki Mixamo klipleri (kapı, alma, vb.) bu iskelete doğrudan oturmaz, retarget gerekir.

## Yapılmayanlar
- Karakter yalnız haritada **duran dekor**; oyuncu gövdesi (`MhBeden`, SK_Beyefendi) ya da düşman kız (SK_Kiz992) olarak **bağlanmadı**. `MhBeden` kemik adlarına (MetaHuman `spine_01`, `head`...) bağlı; Mixamo kemik adlarıyla çalışması için kod uyarlaması ya da retarget gerekir.
- Yürüme/koşma animasyonu yok (yalnız idle).
- Atmosfere uygunluk (1889 dönemi) bakılmadı: tişört + şort bu döneme uymuyor, "şimdilik" yer tutucu.

## Geri alma
`AA_Karakter_Remy` aktörünü sil, `Content/Karakter/` klasörünü sil.

---
# Remy'yi oyuncu karakteri yapma (22.11, 2. bölüm) — YARIM

**Yapılanlar**
- Mixamo'dan Remy için *Walking* ve *Running* (in place, iskeletsiz) indirildi. Daha önce indirilen 7 klip (idle, kapı, alma, düğme, kol, ip, uzanma) ile birlikte `SourceAssets/Karakter/anim/` → `Tools/Mixamo/karakter_anim_aktar.py` ile Remy'nin iskeleti üzerine `/Game/Karakter/Anim/` içine aktarıldı (retarget gerekmedi, aynı Mixamo hiyerarşisi).
- `MhBeden` (oyuncunun tam gövdesi) artık Remy'yi kullanıyor (Remy varsa beyefendi/MetaHuman yerine): mesh `/Game/Karakter/remy_idle`, klipler idle/walk/run/button/pickup/opendoor/lever. Üç düzeltme:
  1. Mesh ölçeği: Remy 374 birim boyunda; ölçek sınırı 0.7→0.25.
  2. Klipler X Bot oranlarıyla çekildiği için yalnız **dönüşler** klipten alınıyor, kemik konum/ölçeği Remy'nin referans pozundan (aksi halde uzuvlar gerilip sivri parçalar çıkıyordu).
  3. Birinci şahıs: saç ve kirpik bölümleri `M_Gizli` (görünmez, opacity mask 0) materyaliyle gizleniyor; boyun artık sıfıra ölçeklenmiyor (boyun tabanı köşeleri kameraya çekilip siyah bıçak oluşturuyordu).
- Haritadaki dekor `AA_Karakter_Remy` silindi.

**PIE'de görüldü** (`docs/ekran/remy_fp_*.png`): gövde artık çiziliyor; kullanıcının şikâyet ettiği siyah sivri parçalar kalktı. Aşağı bakınca tişörtün **siyah yaka bandı** görünüyor (gerçek geometri).

**Yarım kalanlar (önemli)**
- **Eller hâlâ MetaHuman kolları** (`ElBileseni`, IK + Mixamo/UAL klipleri). `mahzen.el.goster 0` ile gizlenince Remy'nin **kendi kolları görüş alanında değil**; yalnız fener görünüyor. Remy kollarını göstermek için `MhBeden` ofsetinin (`mahzen.mh.ofset`) ayarlanması ya da `ElBileseni`'nin Mixamo kemik adlarına (`Hips/Spine/LeftArm/LeftForeArm/LeftHand/LeftHandIndex1...`) ve T-pose referansına uyarlanması gerekir. İkincisi büyük iş: el IK'sı avuç yönünü A-pose referanstan çıkarıyor.
- Yürürken/koşarken Remy gövdesi, hareket ve kamera-baş kilidi **denenmedi**. Şu an kapı/alma gibi etkileşim klipleri Remy iskeletinde var ama üst-gövde karışımının görünümü doğrulanmadı.
- Fener tutuşu için Mixamo klibi yok (Hazir = idle).
- Co-op'ta diğer oyuncular için (`bUzak`) Remy ile baş görünür ama **test edilmedi**.

**Geri alma:** `Backup/esya_yazi_20261121/MhBeden.cpp.once_remy`, `MhBeden.h.once_remy` (Remy öncesi). Hızlıca Remy'yi kapatmak için `Content/Karakter/remy_idle` varlığını yeniden adlandırmak yeterli (MhBeden bulamayınca beyefendiye döner).

---
# 3. bölüm: MetaHuman kolları kaldırıldı, yalnız Remy'nin fener kolu (22.11)

**İstek:** MetaHuman kollarını sil, sadece Remy kolları olsun, tek kol (fener tutan) görünsün.

**Yapılan**
- `ElBileseni`: kol çizimi artık Remy'nin Mixamo iskeleti üzerinde (`RightShoulder/RightArm/RightForeArm/RightHand/RightHandIndex1..3...`). Remy yoksa eski MetaHuman'a döner. Yalnız **sağ kol** kurulur ve çizilir; sol kol hiç çizilmez.
- Remy mesh ölçeği 0.48 (kol uzunluğu ~56+50 cm, eski MetaHuman'la aynı mertebe), göz noktası Remy'nin `Head` kemiğinden hesaplanır, avuç içi referansı T-pose'a göre aşağı.
- `MhBeden` (tam gövde) yerel oyuncuda artık varsayılan **kapalı** (`bGorunur=false`); uzak oyuncular (co-op) tam gövdeyle görünmeye devam eder.

**PIE'de görüldü** (`docs/ekran/remy_kol_ilk.png`): fener tutan sağ el/kol Remy'nin kendi eli, MetaHuman kolu yok, siyah artefakt yok. Log: `ElBileseni: sag kol hazir, 5 parmak`.

**Bilinen / denenmemiş**
- Etkileşimler (kapı, alma, düğme) eskiden **sol elle** yapılıyordu; sol kol çizilmediği için bu hareketler artık **görünmüyor** (el yalnız fener elinde). Etkileşimi sağ kolla göstermek ayrı karar: fener elini uzatmak ya da sol kolu da açmak.
- Parmak eğrileri ve el yönü Remy'nin T-pose'una uyarlanmadı, fener tutuşu "başparmak yukarı" görünüyor; sapı sarma pozu ince ayar ister.
- Yürürken/koşarken kol sallanması, co-op, farklı pitch'lerde kol durumu denenmedi.

**Geri alma:** `Backup/esya_yazi_20261121/ElBileseni.cpp.once_remykol`, `ElBileseni.h.once_remykol`, `MhBeden.cpp.once_remykol`, `MhBeden.h.once_remykol`.

---
# 4. bölüm: Remy gövdesi görünür (22.11)
İstek: "direkt remy olsun komple". `MhBeden` yerel oyuncuda yeniden **açık** (`bGorunur=true`); Remy'nin sağ omzu gövdeden gizlenir (fener kolu `ElBileseni`'den geldiği için çakışmasın). Sol kol idle klibiyle görünür.
PIE'de görüldü (`docs/ekran/remy_govde_ilk.png`): aşağı bakınca gövde, sol kol ve ayakta duruş görünüyor, siyah artefakt yok. Denenmedi: yürürken/koşarken gövde animasyonu, bacak/ayak görünümü, co-op.
Kapatma: `mahzen.mh.goster 0`.

---
# 5. bölüm: sağ kol = Remy'nin kendi kolu, fener tutma animasyonu (22.11)

**İstek:** "sağ kolda karakterin kendi kolu olsun, fener tutma animasyonu mutlaka vardır".

**Bulunan animasyon:** Mixamo'da "flashlight" araması boş, ama **"Standing Torch" serisi** (meşale/fener tutuş) var: Idle 01, Walk Forward, Run Forward indirildi (Without Skin, 30 fps, Walk/Run "In Place"). Orijinalde meşale **sol elde** olduğu için üçü de **Mirror** işaretiyle yeniden indirildi → sağ el. Dosyalar: `SourceAssets/Karakter/anim/torch_idle|walk|run.fbx` (git dışı), içe aktarım `Tools/Mixamo/karakter_anim_aktar.py` (`ANIM_FILTRE=torch_*`), varlıklar `/Game/Karakter/Anim/torch_*`.

**Kodda (`MhBeden`, `ElBileseni`):**
- Bekle/yürü/koş ve "hazır" üst gövde klipleri artık torch_* (kapı/alma/düğme/kol klipleri aynı kaldı).
- `ElBileseni`'nin ayrı (IK) kolu Remy'de tamamen kapalı; sağ omuz gizleme kaldırıldı. Kol **gövdenin kendi kolu**.
- Fener modeli (`QuantumFlashlight`) her karede Remy'nin sağ avucuna (el + orta parmak kemiği ortası) taşınır. Işık (`QuantumSpotLight`) fenerin çocuğu kalır (Blueprint dönüşünü ona göre yazıyor), yalnız konumu kamera hattındaki eski yerine sabitlenir; böylece ışık hep baktığın yere gider. İnce ayar: `mahzen.mh.fenerofset <ileri> <sağ> <yukarı>`.
- Gövde ofseti Remy için (-4, -22, 6): gövde sola/yukarı, böylece sağ kol görüşün sağ altında, **kafa görüşün dışında**. (Ofset olmadan sağ el görüş dışındaydı, öne alınca kafa önüne geçiyordu.) Ayar: `mahzen.mh.ofset`.

**PIE'de görüldü** (`docs/ekran/remy_torch_*.png`): sağ kol Remy'nin kendi kolu, el fenerin üstünde, ışık yere/koridora gidiyor, siyah artefakt yok. Aşağı bakınca kol ve gövde görünüyor; sağ ayakkabı görünüyor; tişörtün siyah yaka kumaşı da görünüyor (gerçek geometri).

**Denenmedi / açık:** yürürken ve koşarken torch_walk/torch_run görünümü, kapı/alma/düğme etkileşimlerinde (sağ kol üstten klip karışımıyla fener elini mi oynatıyor) görünüm, fener kapalı/açık geçişlerinde modelin elde kalması, fener modelinin parmaklarla tam hizalanması (şu an avuç ortası), co-op'ta diğer oyuncular. Sağ ayak/bacak görünümü ve gövde ofsetinin tüm yaklaşma/duvar durumlarında kafayı gizlemesi ölçülmedi.

**Geri alma:** `Backup/esya_yazi_20261121/*.once_torch` (MhBeden/ElBileseni, torch öncesi) ve `*.once_remykol`.

---
# 6. bölüm: kamera Remy'nin yüzüne sabit (22.11)

**İstek:** "kamerayı tam yüze oturt ve oraya sabitle, hareket kabiliyetini düşürme; her zaman yüzle aynı şekilde hareket etsin".

**Sebep:** Remy'nin göz noktası MetaHuman sabitleriyle (z=164) hesaplanıyordu, yanlıştı; ben de bunu gövdeyi yana kaydırarak (ofset -4,-22,6) örtmüştüm: kamera yüzden 22 cm uzaktaydı.

**Yapılan (`MhBeden`):**
- Göz noktası Remy'nin kendi kemiklerinden: `Head` + `HeadTop_End` arası yarım boy yukarı, kafa boyunun %10'u ileri. Kamera kafatasının ortasında; gözler/dişler yakın kırpma düzleminde kaldığı için görünmüyor. Gövde ofseti sıfır.
- Ölçek kamera yüksekliğinden hesaplanıyor (0.39).
- **Hareket yeteneği değişmedi:** kamera hâlâ oyuncunun normal kamerası (WASD, bakış, eğilme, tüm Blueprint akışları); gövde her karede kafayı kameraya kilitleyerek onu izliyor, kamerayı kendisi sürmüyor.
- Gövde kafayı kameraya kilitlediği için sağ el kadraj dışında kaldı: sağ kol omuzdan ek dönüşle (`KolEk` = pitch 12, yaw 30) içeri/yukarı çevrildi. Ayar: `mahzen.mh.kol <pitch> <yaw> <roll>`.

**Ölçüldü (PIE):** kamera ↔ Head kemiği (-3.8, -1.5, -7.5) cm, HeadTop_End (+0.8,+0.6,+7.4): kamera kafa içinde ortada. Sağ el artık kameranın ~28 ileri, ~13 sağ, ~15 aşağısında (önce 25/29/-20, kadraj kenarı).

**Görüldü** (`docs/ekran/remy_kamera_son.png`): ileri bakışta el + fener alt-sağ ortada; yukarı/yana bakışta kol ve fener görünüyor; aşağı bakışta gövde ve kol.

**Denenmedi:** yürürken/koşarken görünüm ve sarsıntı; eğilme/saklanma/ölüm kamerası; duvara çok yaklaşma; yan/yuvarlanma pozları; co-op. `mahzen.mh.ofset` ve `mahzen.mh.kol` ile elle ayarlanabilir.

**Geri alma:** `Backup/esya_yazi_20261121/MhBeden.cpp.once_kameragoz`.

---
# 7. bölüm: sağ el sabit + fener sapı yumrukta, etkileşimler SOL elle (22.11)

**İstek:** yürürken sağ el geriden gelmesin, fener tam tutulsun; kapı açma / envanter / anahtar bırakma / görevler sol elle, hedef aktörün yerine doğru hareketle.

**Sağ el sabit (`MhBeden`):** üst gövdenin tamamı (omurga + baş + kollar) `torch_idle`'ın 0. karesinde kilitli; yürüme/koşma klipleri yalnız alt gövdeyi (bacakları) oynatır. Kilitli zincir baş ve el için rijit olduğundan el kameraya göre oynamaz. **Ölçüldü:** kamerayı ±15° yatay döndürürken sağ el kameraya göre ~±1.5 cm içinde kaldı. **Yürürken ölçülemedi** (MCP'den hareket girdisi hız üretmedi); gövde mantığı gereği sabit olmalı, gözle doğrulanmadı.

**Fener tutuşu:** fener modeli yumruk merkezine (bilek + orta parmak eklemleri ortalaması) kondu ve elde dik duruyor (ek dönüş pitch 60). Canlı ayar: `mahzen.mh.fenerrot <pitch> <yaw> <roll>`, `mahzen.mh.fenerofset <ileri> <sağ> <yukarı>`. Işık fener modeliyle dönmüyor: konumu kamera hattında, yönü her karede kamera yönüne sabit (ışık yine tam baktığın yere gider; PIE karesinde duvar/pano aydınlanıyor).

**Sol el etkileşimi (`ElBileseni`):** Remy'de ElBileseni artık sol kolu çalıştırır (Remy `LeftShoulder/LeftArm/LeftForeArm/LeftHand` + parmaklar). Gövdenin sol kolu gizli, onun yerine bu kol çizilir; omuz gövdenin omzu. Kol hedef aktörün/sınır kutusunun dünya konumuna 2 kemikli IK ile uzanır; menzil yetmezse omuz en çok 14 cm öne kayar; temas, tutma, geri çekilme fazları ve parmak kıvrımı eskisi gibi (parmak/bilek eğrileri daha önce Mixamo/UAL klibinden çıkarılmıştı: `ElKlipVerisi.h`). Gövdenin kendi üst-gövde etkileşim klipleri Remy'de kapalı (sağ kolu oynatmasın).
Bağlı etkileşimler: kapı (itme), eşya alma/anahtar/mühür/kasa (TusYonlendirici), oda görev nesneleri (GorevSistemi), çekmece/dolap (MobilyaYoneticisi) + yeni: **envanter açılışında** sol el çantaya uzanır, **envanterden eşya bırakırken** sol el öne-aşağıya uzanıp bırakır (EnvanterEkrani). Dolgu ışığı ElBileseni için 0'landı (yakında beyaza patlıyordu), kol çarpanı 1.2 (`mahzen.el.kolcarpan`).

**PIE'de görüldü** (`docs/ekran/remy_sol_el_*.png`): sol el kırmızı sigortayı alıp panele uzanıyor (görev zinciri), el hedefin üstünde; sağ elde fener sabit ve dik; ışık ileri bakıyor.

**Dürüst notlar / denenmedi:**
- **Yeni Mixamo klibi indirilmedi** bu turda: kapı/alma/basma/tutma için daha önce Mixamo/UAL'den çıkarılmış el/bilek verisi kullanılıyor (yeni ayrı "bırakma", "envanter" klibi YOK; bunlar mevcut "alma" duruşuyla yapılıyor). İstersen Mixamo'dan özel klipler (kapı açma, çanta karıştırma, eşya bırakma) indirilip veriye eklenebilir.
- **Gözle görülmedi:** kapı itme, envanter açılış uzanması, eşya bırakma uzanması (kod bağlı, derlendi, test edilmedi); yürürken el; eğilme/saklanma; co-op.
- Uzak hedeflerde (≈75 cm üstü) el menzil sınırında kalır, tam dokunmaz (kol gövde ölçeğinde).
- Sol kol, ElBileseni ölçeği (1.2×) nedeniyle sağdan biraz kalın görünür.

**Geri alma:** `Backup/esya_yazi_20261121/*.once_solel`, `*.once_fenertutus`, `EnvanterEkrani.cpp.once_solel`.
