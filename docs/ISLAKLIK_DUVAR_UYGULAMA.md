# Zemin ıslaklığı + duvar gerçekçiliği (21.11.2026)

**Dal:** `feature/bebek-cursed` (push yok). Kapsam: yalnız malzeme, decal ve Tools betikleri; replikasyon/RPC/oynanış/kız AI/harita geometrisi değişmedi.
**Ölçüm:** PIE, `HighResShot 1280x720`, 5 sabit nokta/seri; parlaklık = ffmpeg `signalstats` YAVG. Görüntüler: `docs/gorsel/zemin_islak_5nokta.jpg`, `docs/gorsel/duvar_5nokta.jpg`.
**Görev metninde adı geçen ama repoda OLMAYAN:** `KORIDOR_TEMASI.md` (bunun yerine `Tools/Koridor/koridor_tipleri.json` kullanıldı), `mz_islak.py` önceden yoktu (yazıldı).

## Teşhis

### A1 – Zemin ıslaklığı (`M_Mahzen_Zemin`, değişiklikten önce)
- Tek Custom HLSL düğümü. `wet = saturate((M1.g*0.75 + M2.b*0.25 − (0.85 − Islaklik*0.35))*10)` (iki ölçekli dünya gürültüsü); `pud = saturate((wet−0.7)*3.3)*Birikinti`. Roughness `×(1−0.58 wet)`, birikintide `lerp(r, 0.05, pud)`; albedo `×(1−0.3 wet−0.28 pud)`; normal birikintide `×(1−0.9 pud)` yani düzleşiyor. **Yani kuru/nemli/birikinti üç durumu zaten vardı**, ama: derz kanalı eğilimi yok, ıslak kenar halkası yok, bölge kimliği yok, eşikler sabit sayıydı (parametre değil).
- Zemin aktörü yapısı: 15 zemin aktörü, bunlardan `SM_Cube8` (2800×3400 cm) tüm zemin katı kaplıyor; yani **bölge başına ayrı MI atanamıyor**. Bölge ıslaklığı shader içinde dünya koordinatıyla çözüldü.
- Fener speküler ayarı: `Config/DefaultGame.ini` `YansimaOlcegi=0.10` (kodda `SetSpecularScale`). **Bu turda değiştirilmedi** (bkz. Atlananlar).
- Yansıma: GI kapalı (`r.DynamicGlobalIlluminationMethod=0`), `r.ReflectionMethod=1` (Lumen), `r.Lumen.Reflections.MaxRoughnessToTrace=0.4`. Gözle: ıslak zeminde ve kan birikintisinde tavan lambası yansıması **görüldü** (önceki turun editör çekimleri, `zemin_su6`). Bu yüzden `SphereReflectionCapture` / SSR eklenmedi (gerek yok); `MaxRoughnessToTrace` yükseltilmedi.

### B1 – Duvar katmanları (`M_Mahzen_Duvar`)
- Katmanlar **uygulanıyor**: nem bandı (0 – 80+60·M2.r cm), tuz (0-120 cm), yosun, derz çöküklüğü (`mortar`), tavana doğru kararma (`Is`).
- Dağılım (aktör sayısı, MI'ya göre): **Tas_A 156**, Tas_B 2, Tugla_A 2, Tugla_B 1 (toplam 161). Yani duvarların %97'si tek MI; bunun sebebi "hepsi aynı doku olsun" isteği (kasıtlı).
- Tekdüzelik sebebi: uygulanmamış değil **zayıf**: `MI_Mahzen_Duvar_Tas_A` `Islaklik=0.28` → nem bandı albedo'yu yalnız ~%5 koyulaştırıyordu; tuz/yosun yalnız alt 120 cm'de ve yüksek eşikli maskelerle; dikey su izi ve makro ton varyasyonu hiç yoktu; tek ölçekli UV.

## Yapılanlar (alt başlık bazında)

| Başlık | Durum | Not |
|---|---|---|
| A1 teşhis | Yapıldı | Yukarıda |
| A2 zemin katmanları | **Yapıldı** | `Tools/mahzen_master/mz_islak.py`: malzeme YERİNDE yamalandı (silinip yeniden kurulmadı, MI/aktör referansları bozulmadı). Yedek: `M_Mahzen_Zemin_yedek_21_11`. Yeni parametreler: `BirikintiEsik 0.70`, `BirikintiYumusaklik 0.303`, `DerzSu 0.5`, `NemKoyu 0.20`, `PudKoyu 0.18`, `HalkaKoyu 0.15`, `PudPurus 0.06`, `ZoneAna −0.30`, `ZoneServis −0.05`, `ZoneTehl +0.10`, `ZoneOda −0.30`. Derz kanallarında su, birikinti çevresinde koyu halka, nemli film rough ≈ 0.25-0.35, birikinti ≈ 0.06. Pixel shader 422 komut, 8 sampler. |
| A3 bölge ıslaklığı | **Kısmen** | Bölge tablosu `koridor_tipleri.json`'dan HLSL'e yazılıyor (ANA az, SERVİS orta, TEHLİKELİ çok, oda az). `zemin_birikinti_olc.py` yeniden kullanılmadı (numpy/Pillow yok). Kapı ağzı kontrolü decal tarafında (A4). |
| A4 birikinti decal'i | **Yapıldı** | `mz_islak_decal.py`: kapıya <140 cm olan silinir; koridor + kat başına ≤3, koridor dışı ≤24. 170 → **52**. Mevcut `M_Su_Decal` ailesi kullanıldı (yeni asset yok). Kan decal'i (`ZeminKan_*`) ayrı, dokunulmadı. Derinlik şu an 25 cm (decal kutusu), 8-16 cm'e **çekilmedi**. |
| A5 damla/ripple (Niagara) | **ATLANDI** | Projede hazır damla/ripple Niagara sistemi bulunamadı; yeni asset uydurulmadı. |
| A6 ışık ilişkisi | Mevcut | 40 gölgesiz dolgu + 40 emissive tavan paneli (önceki tur) ıslak zeminde yansıyor; yeni ışık eklenmedi. |
| B1 teşhis | Yapıldı | Yukarıda |
| B2 duvar katmanları | **Kısmen** | `mz_duvar_katman.py`: yedek `M_Mahzen_Duvar_yedek_21_11`; yeni `SuIzi` (dikey su izi) ve `MakroTon` (sıcak/soğuk makro varyasyon) parametreleri (varsayılan 0, eski görünüm); Tas_A: Islaklik .28→.60, Tuz .35→.50, Yosun .45→.60, SuIzi .8, MakroTon .2; Tas_B benzer. Pixel shader 385, 8 sampler. **Yapılmayan:** texture bombing, POM/Nanite, 2. mikro normal, köşe aşınması (vertex paint). |
| B3 tavan | Kısmi | Önceki turda MI değerleri (Parlaklik .075, Islaklik .30); shader'a dokunulmadı. |
| B4 mimari detay (`mz_duvar_detay.py`) | **ATLANDI** | Yazılmadı. Süpürgelik/silme zaten `Tools/Duvar/silme_uret.py` ile var (56 aktör); boru kelepçesi/bakım kapağı/sıva dökülmesi decal'i için varlık araştırılmadı. |
| B5 MI çeşitliliği | **ATLANDI** | Kullanıcının "tüm duvarlar aynı doku" isteğiyle çelişir; dokunulmadı. |
| B6 kapılar | **ATLANDI** | Kapı için uygun normal doku yok; asset uydurulmadı. |

## Önce / sonra (PIE, sabit pozlama 0.4)

| Seri | Nokta ort. parlaklık | Not |
|---|---|---|
| Önceki tur (hol/koridor, pitch −8°) | 29.4 (patlama %0.63) | `docs/GORSEL_CILA_UYGULAMA.md` |
| **Zemine bakan (pitch ≈ −32°), yeni ıslaklık** | **18.5** (hol 10.5, doğu 10.4, güney 16.5, batı-kuzey 27.6, sağ 27.8) | karanlık nokta: fener o yöne ışık havuzu yapmıyor |
| **Duvara bakan (pitch ≈ +4°), yeni katmanlar** | **38.2** (hol 46.1, doğu 42.1, güney 41.8, kuzey 22.6, sağ 38.3) | |

**Dürüst sınırlar:** (1) Aynı 6 noktada "önce" serisi alınmadı (yeni malzemeyi yamalamadan önce çekim yapmadım); karşılaştırma önceki turun ölçümleriyle ve gözle. (2) Laplacian varyansı ve speküler parlak piksel oranı **hesaplanmadı** (bu makinede numpy/Pillow yok); betik `islak_duvar_olcum.py` yazıldı, sen çalıştır. (3) `stat unit` (GPU/oyun süresi) **ölçülemedi** → malzeme maliyeti (2 shader: 422 ve 385 komut) ve 52 decal + önceki 150 kir decal'i + 14 kan decal'inin kare süresine etkisi bilinmiyor. (4) Duvar `SuIzi` dikey izleri çekimlerde **seçilemedi** (kareler küçük/karanlık); etkisi doğrulanmadı. (5) Zemin ıslak bölge/kuru bölge speküler farkı sayısal ölçülmedi; gözle ıslak plakalarda parlama var, ama güçlü değil.

## Varsayılan seçimler
- Bölge ıslaklığı `Islaklik(1.0) + ofset`: ANA −0.30, SERVİS −0.05, TEHLİKELİ +0.10, oda −0.30 (kuru/nemli oran ofsetlerle ayarlanır; MI üzerinden değil malzeme varsayılanından, istersen MI'da override edilir).
- Birikinti eşiği/yumuşaklığı eski değerlere (0.70 / 0.303) eşit: eski birikinti coverage'ı korundu; albedo koyulaşması spec'e göre (nemli %20, birikinti %38).
- Fener speküler ölçeği (0.10) değiştirilmedi: kuru yüzeyde "kâğıt" görünümü ve patlama riskini ölçmeden artırmak istemedim.

## Geri alma
- `M_Mahzen_Zemin_yedek_21_11`, `M_Mahzen_Duvar_yedek_21_11` (Content, git'te değil). Betiklerle: `GERI_AL=True` ile `mz_islak.py` / `mz_duvar_katman.py` çalıştır (kodu yedekten geri yazar; duvar MI değerlerini eskiye döndürür). Zemin MI'larının `Islaklik` değeri (1.0) bu turda değişmedi.
- `DefaultEngine.ini` bu turda değişmedi; `SecurityToken` commit'te yok.
- Silinen decal'ler geri gelmez (idempotent azaltma); ama `ZeminSu_*` yeniden üretilebilir (önceki tur betiği commit edilmedi; istenirse yazılır).

## Editörde çalıştıracakların
```python
PROJE = u.SystemLibrary.get_project_directory().replace('\\', '/')
exec(open(PROJE + 'Tools/mahzen_master/mz_islak.py', encoding='utf-8-sig').read())        # PIE kapalı
exec(open(PROJE + 'Tools/mahzen_master/mz_islak_decal.py', encoding='utf-8-sig').read())
exec(open(PROJE + 'Tools/mahzen_master/mz_duvar_katman.py', encoding='utf-8-sig').read())
```
Ölçüm: `py Tools/mahzen_master/islak_duvar_olcum.py --onek <klasör>/<önek>`.

## Açık kalanlar
- Kare süresi önce/sonra; GPU bütçesi.
- Hol ve doğu koridor zemin noktaları karanlık (≈10).
- Damla/ripple, mimari detay decal'leri, kapı normal map, texture bombing/POM.
- Pozlama 0.4'ü doğruladım (PIE'de okundu); önceki turdaki kayıt PPV'ye yazılmamıştı, bu turda yeniden kaydedildi (dosya zamanı 00:41).
