# Görsel çila uygulaması (20–21.11.2026)

**Kapsam:** ışık, malzeme, HUD, atmosfer. Replikasyon, RPC, oynanış, kız AI, anahtar dağıtımı ve harita geometrisi değişmedi.
**Dal:** `feature/bebek-cursed` (push yok). Ölçümler PIE'de (gerçek oyun, fener açık), `HighResShot 1280x720`, 5 sabit nokta.

## Ölçüm yöntemi ve sınırı
- 5 nokta: hol, doğu koridor, güney koridor, kuzey, batı-kuzey (`Content/Python/tur.py` içindeki `NOKTALAR`; Content git'te değil).
- Parlaklık: ffmpeg `signalstats` YAVG (0-255, sınırlı aralık nedeniyle Rec.709 luma'dan ~1-2 birim sapabilir). Patlama: luma>245 piksel oranı. Aynı ölçümü numpy/Pillow ile yapan betik: `Tools/Koridor/gorsel_olcum.py`.
- **Yapılamayan:** Laplacian varyansı bu turda hesaplanmadı (Python numpy/Pillow bu makinede yok). `stat unit` (GPU/oyun süresi) MCP'den okunamadı; **kare süresi ölçülmedi**.

## Önce / sonra (5 nokta ortalaması)

| Durum | Pozlama (min=max) | Ort. parlaklık | Patlama (>245) |
|---|---|---|---|
| Önce (kayıtlı) | 1.0 | **11.2** | %0.18 |
| Sonra | 0.4 | **29.4** | %0.63 |

Nokta bazında (sonra): batı-kuzey 70.0, kuzey 42.4, güney koridor 19.4, doğu koridor 11.2, hol 3.9. Hedef (25-35 ve %2 altı) **ortalamada tuttu; nokta bazında tutmadı**: hol ve doğu koridor hâlâ karanlık (fener o yöne bakmıyorken ışık havuzu yok). Bunu pozlamayı daha da açarak zorlamadım (kural: hedefi tutturamazsan nedenini yaz): batı-kuzey zaten 70'e çıkıyor, daha fazla açma orayı patlatır. Asıl çözüm bölgesel ışık havuzu (`koridor_isik.py`, aşağıda).

## Aşamalar

### 1. Işık
- **a)** `Config/DefaultGame.ini` `[MahzenFenerAyar]`: fener konumu kamera-yerelinde omuz hizasına ve yana: `FenerOfsetIleri 47→40`, `Sag 22→34`, `Yukari -18→-24`. Parametreler zaten `UMahzenFenerAyar`'daydı; hedefe bakma (merkezleme) mantığı korundu (`MerkezlemeOrani 0.5`). **Oyunda gözle doğrulanmadı.**
- **b)** Patlamayı sınırlama: `KismaUssu 1.3→1.6` (yakın yüzeyde daha çok kısılır), `ProfilSiddetOlcegi 8→6.5`. `YansimaOlcegi` 0.10 (zaten düşük) kaldı.
- **c)** Gölge tarafı tabanı: `mahzen.IsikKalitesi=1` (Lumen) ile A/B **ölçülmedi**; seçim yapılmadı. Mevcut ucuz gölgesiz dolgu ışıkları (`Dolgu_*`, 40 adet, iki katta) ve 40 tavan lambası paneli (`LambaPanel_*`, emissive) duruyor. `OrtamYuzde` 0 kaldı.
- **d)** `Tools/Koridor/koridor_isik.py` **zaten vardı** (commit e4088a1; Dk_Koridor_*_I* siler/yeniden üretir, parça başı en çok 1 gölgeli/titreyen lamba). Yeniden yazılmadı. Kullanıcı editörde çalıştırır (komut aşağıda).

### 2. Malzeme
- **b)** Tavan sıvası (`MI_Mahzen_Tavan_Siva`): `Parlaklik 0.09→0.075`, `Islaklik 0.50→0.30`.
- **d)** Kan: `M_Kan_Decal` taban rengi koyulaştırıldı; `ZeminKan_*` 84 → 14 (hol/koridor başına en çok 1-2). Önceki turda eklenen 170 su birikintisi (`ZeminSu_*`) ve 150 kir decal'i (`ZeminKirYeni_*`) duruyor.
- **a)** Duvar/zemin/tavan kir-nem-yosun decal'i: bu turda **yeni eklenmedi** (150 `ZeminKirYeni` + 170 `ZeminSu` zaten var; koridor başı ≈4 hedefi ölçülmedi). Vertex paint denenmedi.
- **c)** Kapı normal map: **ATLANDI** (projede kapıya uygun hazır normal doku bulunamadı; yeni asset uydurulmadı).
- Bu değişiklikler Content içinde; tekrarlanabilir betik: `Tools/Koridor/malzeme_cila.py`.

### 3. HUD (`Source/MyProject2/GorevSistemi.cpp`)
- **a)** Görev kutusu tek satır: `GÖREVLER n/11 — istediğin odadan başla` ve odadaysa `AMAÇ — <Oda>: <ipucu>`. "Bitmeyenler" listesi HUD'dan kalktı (liste Envanter > GÖREVLER sayfasında zaten var; H harita ekranına taşınmadı).
- **b)** Etkileşim ipucu tek yerde: alt kenardaki ikinci yazı kapatıldı; ad+eylem+tuş nişan çerçevesinin etiketinde (SEtkilesimIpucu).
- **c)** AMAÇ kutusu sol kenar boşluğu 150→176 px (pil "%100" yazısını örtmesin), genişlik 560→760. 1330x640 ve 1920x1080'de **gözle kontrol edilmedi**; pil widget'ı (`FenerPiliWidget`) kenar kesilmesi değiştirilmedi.
- Derlendi (`GorevSistemi.cpp` 1/4 derleme birimi, hata yok); oyunda doğrulanmadı.
- Yerelleştirme anahtarlarına dokunulmadı (metinler bu dosyada düz FString idi).

### 4. Fener modeli
**ATLANDI:** projede basit el/kol modeli ve animasyonu dışında kullanılabilir yeni varlık yok; sentetik çözüm uydurulmadı. Not: `ElBileseni` (MetaHuman kolları) ve `KameraHissi` (yürüme sallanması) zaten kodlu; fenerin kamerayı gecikmeli takibi `FenerPili`'de mevcut.

### 5. Atmosfer
Yeni değişiklik yok. Vinyet/gren/kromatik `[MahzenFenerAyar]` Gor* değerlerinde (0.4 / 0.12 / 0.15); hacimsel sis ve toz `koridor_isik.py` içinde (`SIS_ACIK`, `TOZ_ACIK`). Sabit pozlama (min=max) korundu, yalnız değeri 1.0→0.4.

## Varsayılan seçimler
- Pozlama 0.4: 1.0 (kayıtlı) çok karanlıktı (ort. 11), 0.22 çok parlaktı; hedef bandın ortası.
- Kan sayısı 14: hol + koridor sayısı (≈8) × 1-2.
- GI açılmadı: ölçüm yapılmadığı için maliyet kararı verilemedi.

## Geri alma
- `Config/DefaultGame.ini.yedek_20_11`, `Config/DefaultEngine.ini.yedek_20_11` (git'e girmez, `*.yedek_*` ignore). Geri almak: `copy Config\DefaultGame.ini.yedek_20_11 Config\DefaultGame.ini`.
- **DefaultEngine.ini'deki `SecurityToken` satırı asla commit edilmedi** (bu turda DefaultEngine.ini'ye dokunulmadı).
- Pozlama 1.0'a dönmek için `malzeme_cila.py` içinde `POZLAMA = 1.0` yapıp çalıştır.

## Kullanıcının editörde çalıştıracağı komutlar
```python
PROJE = u.SystemLibrary.get_project_directory().replace('\\', '/')
exec(open(PROJE + 'Tools/Koridor/malzeme_cila.py', encoding='utf-8-sig').read())   # PIE kapalı
exec(open(PROJE + 'Tools/Koridor/koridor_isik.py', encoding='utf-8-sig').read())   # koridor ışık havuzları
```
Ölçüm: PIE'de 5 noktadan `HighResShot 1280x720` al, sonra `py Tools/Koridor/gorsel_olcum.py --onek <klasor>/<onek>`.

## Açık kalanlar
- Kare süresi (stat unit) önce/sonra ölçülmedi; 40 dolgu + 40 panel + ~330 decal maliyeti bilinmiyor.
- Hol (3.9) ve doğu koridor (11.2) noktaları karanlık.
- 5 kümeye ve 2. kata navmesh yolu yok (gezinti videosunda ışınlama kullanıldı).
- Fener ofset değişikliği oyunda görülmedi.
