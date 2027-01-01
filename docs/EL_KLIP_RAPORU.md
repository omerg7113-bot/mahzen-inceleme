# Hazır animasyondan el hareketi (21.11.2026)

**Mixamo:** indirilemedi. Mixamo Adobe hesabı girişi ister; ben giriş yapamam ve bu oturumda tarayıcı aracım yok. `Tools/Mixamo/OKU_BENI.txt` önceki oturumdan duruyor (hangi klip hangi adla).
**Yerine:** projede zaten MH_Kiz'e retarget edilmiş UAL klipleri (`/Game/UAL/MH`, Quaternius CC0) kullanıldı.

## Ne yapıldı
- `Tools/Klip/el_klip_cikar.py` (editörde çalışır): klibi örnekler, karakterin ileri/sağ yönünü ayak kemiklerinden bulur, **bilek konumu ve beş parmağın kıvrımını** 24 kareye çıkarır, `Source/MyProject2/ElKlipVerisi.h` olarak yazar. Yeni (Mixamo) klip eklemek için listeye asset yolunu yazıp betiği tekrar çalıştır.
- `ElBileseni`: sol elin etkileşim parmakları artık bu klibin zaman çizgisini izliyor: uzanırken açık/kıvrık, temasta kavrar ya da dürter, bırakırken açılır. Kapatmak için konsol: `mahzen.el.klip 0`.

| Eylem | Klip | Etki |
|---|---|---|
| Al (eşya, not) | UAL1_PickUp_Table | uzanırken yarı açık, temasta kavrama (kıvrım ~0.95) |
| Bas (düğme, panel) | UAL1_Interact | işaret parmağı açık (0.17), diğerleri kapalı: dürtme |
| Tut (kulp, çekmece, kol) | UAL2_Chest_Open | tam kavrama |
| İt (kapı) | UAL1_Push_Loop | yarı açık avuç (~0.4) |

**PIE'de görüldü:** dört poz ayrı ayrı denendi, parmaklar belirgin biçimde farklı (`docs/ekran/el_klip_pozlar_4.png`).

## Yapılmayanlar
- Bilek/kol **yörüngesi** klipten alınmadı (veri çıkarıldı ama kullanılmıyor; uzanma hâlâ mevcut IK yayı).
- Fener tutuşu değişmedi (UAL1_Idle_Torch_Loop verisi çıkarıldı ama kullanılmadı).
- Kapı **açma** için ayrı klip yok (kapı = itme pozu); vana çevirme, ip çekme ayrı klip almadı (Tut kullanıyor).
- Kolun omza bağlanması (kol gövdesiz) yapılmadı.
- Hareketin süresi/hız eşlemesi basit (uzan, tut, dön fazları klip zamanına doğrusal eşleniyor).

## Geri alma
`mahzen.el.klip 0` ya da `git revert` (ElBileseni.cpp, ElKlipVerisi.h).

---
# Mixamo bağlandı (aynı gün, 2. bölüm)

**Nasıl:** Kullanıcı Mixamo'ya giriş yaptı; ben Chrome eklentisiyle (yalnız yeni bir sekmede) X Bot için klipleri seçip indirdim: *Breathing Idle* (With Skin), *Opening Door Inwards*, *Picking Up Object*, *Button Pushing*, *Pulling Lever*, *Pulling A Rope*, *Reaching Out* (hepsi FBX Binary, 30 fps, anahtar kare azaltma yok). Dosyalar `Tools/Mixamo/` altında (git'e **konmadı**, Adobe içeriği). Aramada `valve`, `crank`, `flashlight`, `read` için uygun klip çıkmadı.

**Aktarım/retarget (`Tools/Mixamo/mixamo_aktar.py`, düzeltildi):** 3 hata vardı: retarget fabrikası adı (`IKRetargetFactory`), toplu içe aktarma komut satırında eşzamansız kalıyordu (tek tek yapıldı), retarget adımı komut satırında Slate gerektirdiği için çöküyordu. İçe aktarma komut satırında, **retarget editörde** yapıldı: `IK_Mixamo` rig'i + `RTG_Mixamo_MH` (default op yığını `add_default_ops` ile eklenip zincirler eşlendi, hedef `/Game/UAL/IK_MH_Kiz`). Sonuç: `/Game/Mixamo/MH/MH_*` (7 klip, hareketli, kol/bilek yolları doğrulandı).

**El sistemine bağlama:** Mixamo klipleri parmak ayrıntısı taşımıyor (X Bot parmakları neredeyse sabit), ama kol/bilek yörüngesi iyi. Bu yüzden **parmaklar UAL'den, bilek yolu Mixamo'dan**: Al→`MH_pickup`, Bas→`MH_button`, Tut→`MH_lever`, İt→`MH_opendoor`. `ElBileseni`: uzanırken ve geri çekilirken bilek, klibin temas anına göre farkının hafifletilmiş (0.3×, en çok 10 cm) hâli kadar kayar; temas anında fark sıfır. Konsol: `mahzen.el.klipKonum 0` yalnız bilek yolunu kapatır, `mahzen.el.klip 0` parmakları.

**PIE'de görüldü** (`docs/ekran/mixamo_el_8kare.png`, 4 eylem × uzanma/temas): her poz ayrı; bilek yolu ayrıca iki durumda (açık/kapalı) **karşılaştırılmadı**, yalnız genel doğallığına bakıldı.

**Kalanlar:** `MH_pull` (ip) ve `MH_reach` aktarıldı ama bir eyleme bağlanmadı (ip/jeneratör için ayrı poz türü yok). Vana için klip bulunamadı (kol çekme kullanılıyor). Mixamo'daki "Breathing Idle" (`MH_idle_Anim`) kullanılmadı. Kız (SK_Kiz992) için retarget kurulmadı.
