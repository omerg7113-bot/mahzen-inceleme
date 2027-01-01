# Dogrulama - Harita KARAKOL

Betik: `Tools/kroki/harita_dogrula.py` (editor Python). Kroki: `Tools/kroki/kroki_KARAKOL.json`.

| Test | Sonuc | Ayrinti |
|---|---|---|
| K1/K2 kapi: her kapinin bir yani koridor, bir yani oda | GEÇTİ | 28 kapi, hatali 0 |
| K2 oda basina 1-2 kapi | GEÇTİ | {'1/Depo': 1, '1/Giriş': 1, '1/Güvenlik Odası': 1, '1/Koridor': 2, '1/Kütüphane': 1, '1/Lavabo': 1, '1/Merdiven': 1, '1/Mutfak': 1, '1/Ofis': 1, '1/Salon': 1, '1/Tapınak': 1, '1/Yatak Odası': 1, '1/Çocuk Odası': 1, '2/Depo': 1, '2/Giriş': 1, '2/Güvenlik Odası': 1, '2/Koridor': 2, '2/Kütüphane': 1, ' |
| Oda-oda kapi sayisi | GEÇTİ | 0 |
| Her kapinin anahtar kimligi dolu | GEÇTİ | bos: [] |
| K7 kapi bosluklari 90x200 gecilebilir (yapi blogu yok) | GEÇTİ | engelli: [] |
| Oda-oda gecis: oda cevresi kapi disinda kapali (line trace) | GEÇTİ | 0 aciklik: [] |
| TargetPoint/anahtar/kasa/muhur/PlayerStart yurunebilir alanda | GEÇTİ | 0 dolu alanda: [] |
| Navmesh: baslangictan kapilara yol (editor, ilk 6 kapi) | KALDI | yolsuz: ['bp_kapı17', 'bp_kapı6', 'bp_kapı32', 'bp_kapı5', 'bp_kapı27'] (navmesh editorde kurulu olmayabilir) |
