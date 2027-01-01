# Görsel çila: durum ve doğrulama raporu (21.11.2026)

Kaynaklar: `git log 95f728c..HEAD`, `git diff --stat`, `docs/GORSEL_CILA_UYGULAMA.md`, `docs/ISLAKLIK_DUVAR_UYGULAMA.md`, `docs/YAYIN_ONCESI_EKSIKLER.md`, bu oturumun PIE çekimleri (`%TEMP%\on_*, p04_*, iz_*, dv_*.png`). Bu raporu yazarken kod, materyal, ayar veya harita değiştirilmedi.
Not: `docs/KORIDOR_TEMASI.md`, `docs/DEKOR_KONTROL_LISTESI.md` bu raporda okunmadı / `KORIDOR_TEMASI.md` repoda yok.

## 1. Özet
Işık ve HUD ayarları kodlandı, zemin/duvar malzemeleri editörde yamalandı ve derlendi, ama PIE'de yalnız kaba bir göz kontrolü yapıldı. **Hiçbir hedef (parlaklık, patlama, speküler, kare süresi) tam olarak ölçülüp tutturulmadı.**
- Yapıldı: fener ofseti/kısma ayarı, sabit pozlama 0.4, tavan/kan malzeme ayarı, kan decal azaltma, HUD tek satır, zemin ıslaklık v2 (shader), duvar katman v2 (shader), su birikinti decal düzenleme, 3 ölçüm/betik dosyası.
- Yapılmadı: fener modeli, kapı normal map, damla/ripple, mimari detay betiği, GI ölçümü, `stat unit`, Laplacian ve speküler oranı.
- "Çalışıyor" diyebildiğim tek şey: iki shader derlendi (`ps=422` ve `ps=385`) ve PIE'de çizildi.

## 2. Yapılanlar

| Alan | Ne değişti | Dosya / commit | Durum (kanıt) |
|---|---|---|---|
| Fener | Ofset 47/22/-18 → 40/34/-24; `KismaUssu` 1.3→1.6; `ProfilSiddetOlcegi` 8→6.5 | `Config/DefaultGame.ini` / f3a4981 | **Kodlandı.** PIE'de fener modeli göründü (`docs/gorsel/*.jpg`), omuz hizası etkisi **doğrulanmadı**. |
| Işık | 40 `Dolgu_*` + 40 `LambaPanel_*` (önceki tur, Content) | Content (git dışı) | Editörde çalıştırıldı; PIE kareleri: `%TEMP%\zemin_su6.png` (panel yansıması). Commit yok. |
| Pozlama | Sabit pozlama min=max 1.0 → 0.4 | `Tools/Koridor/malzeme_cila.py` / 282d697; level PPV (Content) | PIE'de 0.4 okundu (log: `poz 0.4000000059604645`); PPV dosyası 00:41'de yazıldı. |
| Malzeme | Tavan `Parlaklik .09→.075`, `Islaklik .5→.3`; kan rengi koyu; kan decal 84→14 | `malzeme_cila.py` (282d697), Content | Editörde çalıştırıldı (log: `kan decal: 84 -> 14`). Görsel etkisi **doğrulanmadı**. |
| Islaklık (zemin) | Derz suyu, ıslak kenar halkası, bölge ofsetleri, 11 yeni parametre | `Tools/mahzen_master/mz_islak.py` / bef91b0 | Editörde çalıştırıldı; shader derlendi (`ps=422, samp=8`, 30 girdi bağlı). PIE kareleri: `docs/gorsel/zemin_islak_5nokta.jpg`. Yansıma gücü **ölçülmedi**. |
| Islaklık (decal) | Su decal 170→52, kapı ağzı temizliği | `mz_islak_decal.py` / d0d221d | Editörde çalıştırıldı (log: `170 -> 52`). |
| Duvar | `SuIzi`, `MakroTon`; Tas_A/B nem/tuz/yosun artışı | `mz_duvar_katman.py` / 2491a44 | Editörde çalıştırıldı; shader derlendi (`ps=385, samp=8`). PIE: `docs/gorsel/duvar_5nokta.jpg`; dikey su izleri karede **seçilemedi**. |
| Tavan | Yalnız MI değerleri | `malzeme_cila.py` | Shader değişmedi; görsel doğrulama yok. |
| Kapı | Hiç değişmedi | – | **Yapılmadı** (normal doku yok). |
| HUD | AMAÇ tek satır, "Bitmeyenler" kalktı, alt çift yazı kapatıldı, sol boşluk 176 px | `Source/MyProject2/GorevSistemi.cpp` / 0f2fbb3 | Derlendi (`Result: Succeeded`). **PIE'de görülmedi** (HUD değişikliğinden sonra gezinti videosu alınmadı). |
| Atmosfer | Yeni değişiklik yok (vinyet/gren ini'de, sis/toz `koridor_isik.py`'de) | – | Kapsam dışı kaldı. |
| Ölçüm betikleri | `gorsel_olcum.py`, `islak_duvar_olcum.py` | b7ea615, 9e7b403 | **Yazıldı, çalıştırılmadı** (bu makinede numpy/Pillow yok). Sayılar ffmpeg `signalstats` ile alındı. |

## 3. Önce / sonra ölçümleri
Yöntem sınırı: ffmpeg `signalstats` YAVG (sınırlı aralık; Rec.709 luma'dan 1-2 birim sapabilir), 1280x720 `HighResShot`. **Seriler farklı noktalar/eğimler kullandı** (tam aynı 6 nokta değil).

| Seri (5 nokta) | Pozlama | Ort. parlaklık | Patlama (>245) | Laplacian | Speküler | Dosya |
|---|---|---|---|---|---|---|
| `on` (eski) | 1.0 | 11.17 (0.9 / 2.2 / 3.7 / 15.5 / 33.6) | %0.18 | ölçülmedi | ölçülmedi | `%TEMP%\on_*.png` |
| `p04` | 0.4 | 29.38 (70.0 / 11.2 / 19.4 / 3.9 / 42.4) | %0.63 | ölçülmedi | ölçülmedi | `%TEMP%\p04_*.png` |
| `iz` (zemine bakan) | 0.4 | 18.5 (10.5 / 10.4 / 16.5 / 27.6 / 27.8) | ölçülmedi | ölçülmedi | ölçülmedi | `%TEMP%\iz_*.png` |
| `dv` (duvara bakan) | 0.4 | 38.2 (46.1 / 42.1 / 41.8 / 22.6 / 38.3) | ölçülmedi | ölçülmedi | ölçülmedi | `%TEMP%\dv_*.png` |
| `stat unit` (GPU/oyun) | – | **ölçülmedi** | | | | MCP'den okunamadı |

Ölçmek için (kendi makinende, `pip install numpy pillow` sonrası):
`py Tools/Koridor/gorsel_olcum.py --onek C:/Users/<sen>/AppData/Local/Temp/iz`
`py Tools/mahzen_master/islak_duvar_olcum.py --onek C:/Users/<sen>/AppData/Local/Temp/iz`
`stat unit` için PIE'de konsola `stat unit` yaz, hol/koridor/oda noktasında 10 sn değerleri not et.

## 4. Hedeflere karşı durum

| Hedef | Durum | Gerekçe |
|---|---|---|
| Ort. parlaklık 25-35 | **Kısmen / karışık** | `p04` serisi 29.4 tuttu; zemine bakan seri 18.5 **tutmadı**; duvara bakan 38.2 **aştı**. Nokta bazında hol 3.9-10 çok karanlık. |
| Patlayan piksel < %2 | **Tuttu (yalnız p04'te)** | %0.63; `iz`/`dv`'de hesaplanmadı. |
| Islak bölgede belirgin speküler artış | **Ölçülmedi** | Gözle: ıslak plakada hafif parlama var, güçlü değil (tahmin). |
| Kare süresi bozulmaması | **Ölçülmedi** | `stat unit` yok. |

## 5. Atlananlar ve yapılamayanlar
- **ATLANDI:** fener el/kol modeli (kullanılabilir varlık yok); kapı normal map (doku yok); damla/ripple Niagara (sistem yok); `mz_duvar_detay.py` (yazılmadı); duvar MI çeşitliliği (kullanıcının tek doku isteği); GI açık/kapalı A/B ölçümü; vertex paint; texture bombing/POM.
- **Bulunamadı:** `docs/KORIDOR_TEMASI.md`.
- **Editörde hâlâ çalıştırılmayanlar:** `Tools/Koridor/koridor_isik.py` (eski betik; bu turda çalıştırılmadı). Yeni 3 betik (`mz_islak.py`, `mz_islak_decal.py`, `mz_duvar_katman.py`) ve `malzeme_cila.py` bu oturumda zaten çalıştırıldı.
- **Çalıştırma komutu:** `PROJE = u.SystemLibrary.get_project_directory().replace('\\','/')` sonra `exec(open(PROJE + 'Tools/<klasör>/<betik>.py', encoding='utf-8-sig').read())` (PIE kapalı).

## 6. Kural uyumu

| Madde | Cevap | Kanıt |
|---|---|---|
| (a) SecurityToken commit'te var mı | **Bu işin commit'lerinde hayır; ama GEÇMİŞTE EVET** | `git log -p 95f728c..HEAD -- Config/DefaultEngine.ini`: 0 eşleşme. **DÜZELTME (21.11):** token değeri `95f728c` (bu işten ÖNCEKİ commit) içindeki takipli `Config/DefaultEngine.ini`'de zaten var; push etmeden önce token'ı geçmişten temizle/yenile. |
| (b) Content/ git'e girmiş mi | **Hayır** | `git ls-files Content` = 0; diff'te `Content/` yok. |
| (c) Replikasyon/RPC, kız AI, anahtar dağıtımı, harita geometrisi | **Hayır (bu işte değişmedi); ama dikkat** | Kaynak diff'te yalnız `GorevSistemi.cpp/.h` var; dosya git'te **ilk kez** eklendi, bu yüzden içindeki `Replicated`/`NetMulticast` satırları diff'te "yeni" görünür (önceden yazılmıştı). Bu iş içindeki tek düzenleme HUD satırlarıdır. `AnahtarDagitici.*` vb. çalışma kopyasında değişik ama **commit edilmedi** (önceki turlardan). Harita geometrisi bu raporun işinde değişmedi (decal/malzeme hariç). |
| (d) Push yapılmış mı | **Hayır** | `git status -sb`: `feature/bebek-cursed...origin/feature/bebek-cursed [ahead 8]`. |
| (e) Config yedeği + geri alma | **Evet** | `Config/DefaultGame.ini.yedek_20_11`, `DefaultEngine.ini.yedek_20_11` (git'te yok, `*.yedek_*` ignore); geri alma `docs/GORSEL_CILA_UYGULAMA.md` ve `ISLAKLIK_DUVAR_UYGULAMA.md`'de. |

Ek bulgu: `f3a4981` ini commit'i, dosyadaki **önceki bekleyen ayarları** da içerdi (`YansimaOlcegi`, `GorBloom` vb.). Ayrıca ilk dört commit mesajı raporları "ekledi" dese de rapor dosyaları o commit'lere girmemişti; bu commit'te eklendi.

## 7. Riskler ve bilinen sorunlar
- **Performans:** 40 dolgu + 40 panel + 52 su + 150 kir + 14 kan decal + 2 yeni shader; kare süresi ölçülmedi (en büyük risk).
- **Yansıma (GI kapalı):** `r.DynamicGlobalIlluminationMethod=0`, `r.ReflectionMethod=1`, `MaxRoughnessToTrace=0.4`. Editör çekiminde tavan lambası yansıması **görüldü** (`%TEMP%\zemin_su6.png`); PIE'de ayrıca ölçülmedi.
- **Fener ve pozlama:** Kayıtlı pozlama 1.0'da PIE'de fener neredeyse hiç ışık vermedi (gözle); 0.4 ile düzeldi. Fener patlaması 0.4'te `p04`'te %0.63. Fener ofseti değişikliği gözle değerlendirilmedi.
- **Kapı ağzı/birikinti:** Decal'ler için kapıya <140 cm filtre var; **shader kaynaklı ıslak alan** kapı ağzında olabilir (filtre yok).
- **Navmesh:** 5 küme ve 2. kat için yol bulunamadı (gezinti betiği ışınlandı). Decal ve ışık navmesh'i değiştirmez (tahmin).
- **Test modları:** `YAYIN_ONCESI_EKSIKLER.md`'ye göre 47 kapıda `TestModu_KilitsizAc` ve kızda `bTestModu` açık; bu oturumda `KapiyiKullan` anahtarsız çalıştı (kapılar açıldı). Kapatılmadı.
- **Takipsiz önemli dosyalar:** `Tools/Duvar/*`, `KorkuIsikSistemi.*`, `KameraHissi.*`, `MhBeden.*`, `ElBileseni.*` git'te değil; kaybolursa duvar yeniden kurulumu tekrarlanamaz.
- **Lisans:** Fab/itch/OpenGameArt/Tripo/MetaHuman denetimi yapılmadı (belgeye göre açık).
- **Fiziksel yedek:** `M_Mahzen_Zemin_yedek_21_11`, `M_Mahzen_Duvar_yedek_21_11` Content'te, git'te değil; yedeklenmezse kaybolur. Ayrıca `_test_tmp`, `_test2`, `_test3` deneme asset'leri Content'te kaldı.

## 8. Geri alma

| Grup | Talimat |
|---|---|
| Fener/ini | `git revert f3a4981` veya `copy Config\DefaultGame.ini.yedek_20_11 Config\DefaultGame.ini` |
| Pozlama/tavan/kan | `malzeme_cila.py` içinde `POZLAMA=1.0` ve eski değerleri yazıp çalıştır; kan decal silinenleri geri gelmez |
| HUD | `git revert 0f2fbb3` (dosya ilk kez eklendiği için dosyayı siler; dikkat) ya da elle eski satırları geri yaz |
| Zemin ıslaklığı | `GERI_AL = True` ile `mz_islak.py` ya da `M_Mahzen_Zemin_yedek_21_11` kodunu geri yaz |
| Su decal | Geri alınamaz (silindi); yeniden üretim betiği commit edilmedi |
| Duvar | `GERI_AL = True` ile `mz_duvar_katman.py` (MI değerleri `ESKI_MI`'ye döner) |

## 9. Sonraki adımlar
1. **(Sen)** PIE'de 6 noktaya bak, `stat unit` değerlerini yaz (kare süresi).
2. **(Sen)** Ölçüm betiklerini numpy/Pillow ile çalıştırıp Laplacian ve speküler oranlarını doldur.
3. Takipsiz dosyaları (`Tools/Duvar`, `KorkuIsikSistemi`, `KameraHissi`, `MhBeden`, `ElBileseni`) commit'le.
4. Hol ve doğu koridorun karanlık noktaları için `koridor_isik.py`'yi çalıştırıp yeniden ölç.
5. Test modlarını kapat (`TestModu_KilitsizAc`, `bTestModu`).
6. Fener speküler (`YansimaOlcegi`) ve zemin `Zone*` değerlerini ölçerek ayarla.
7. Lisans denetimi.

## 10. Kullanıcı kontrol listesi
- [ ] Editör: `koridor_isik.py`, gerekiyorsa `malzeme_cila.py` (PIE kapalı).
- [ ] PIE 6 nokta: hol zemini, duvar yakın çekim, duvar-zemin birleşimi, oda zemini, tavan, ıslak bölge.
- [ ] `stat unit` (GPU / game ms) not al.
- [ ] Ekran görüntüleri `docs/gorsel/` altına; ölçüm betiklerini çalıştır.
- [ ] HUD: 1330x640 ve 1920x1080'de pil yazısı, AMAÇ kutusu, alt yazı.
- [ ] Push öncesi: `git status`, token satırı, `Content/` yok, testmodu kapalı, takipsiz dosyalar commit'li.
