# Kız davranış analizi ve saldırganlık (29.12)

Yöntem: sanal oyuncu, 3 kat hızlı oyun, zorluk 3, saniyede 4 kayıt. Kapılar açık ev 20 dk, kapılar kilitli ev 10 dk; önce ve sonra aynı tohum.
Kayıtlar: `Saved/KizOlc/once_*.csv`, `Saved/KizOlc/son_*.csv`. Araçlar: `Tools/Kiz/`.

| Ölçü | Açık ev önce | Açık ev sonra | Kilitli önce | Kilitli sonra |
|---|---|---|---|---|
| Ekranda görünme (sn/dk) | 0,4 | 1,5 | 2,5 | 1,4 |
| Karşılaşma (10 dk) | 8 | 19,5 | 14 | 13 |
| En uzun görünmeme (sn) | 233 | 105 | 110 | 154 |
| Kovalama (10 dk) | 3 | 13 | 9 | 14 |
| Yakalanma (10 dk) | 4,5 | 11 | 4 | 10 |
| Durduğu süre (%) | 37 | 11 | 11 | 11 |
| 6 sn üstü duruş (adet) | 29 | 0 | 0 | 0 |
| Hayalet / Agresif payı (%) | 37 / 0 | 9 / 10 | 27 / 0 | 10 / 10 |

Bulunan sebepler
1. Görüş zamanlayıcısı oyunlar arasında sıfırlanmıyordu: editörde ikinci oyundan itibaren C++ görüşü uzun süre çalışmıyordu.
2. Merdiven kapısı kapalıyken kız, oyuncunun tam üstündeki/altındaki odada dikiliyordu.
3. Merdiven uçlarında açık kapı kanadına takılıyordu.
4. Lanet yapılmadan Agresif hiç gelmiyordu; Hayalet üst üste gelebiliyordu.
5. Her modda oyuncudan (300) yavaştı (200-240).

Ayarlar (konsol): mahzen.KizSaldirgan 0 (hız, yaklaşma, siluet ve donma bekçisini kapatır), KizHizTakipci 280, KizHizAgresif 335, KizHizDevriye 200,
KizHizAgresifArama 260, KizTakipciYakin 1100, KizAgresifYakin 700, KizHayaletYakin 1300, KizSiluetAra 13, KizBakisSn 1.1, KizIsinmaDk 4,
ModDengesi.HayaletSn 26, ModDengesi.AgresifIlkDk 2.5, ModDengesi.AgresifTaban 0.45. Kod yedeği: Saved/Doku/kod_yedek_saldirgan.
Sınır: sanal oyuncu gerçek oyuncu değil (bazen kızın üstüne koşar); co-op ve elle oynanmadı.
