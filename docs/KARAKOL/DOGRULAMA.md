# KARAKOL doğrulama (15.11)
| Test | Sonuç | Ayrıntı |
|---|---|---|
| Kapı yanları (1 yan koridor, 1 yan oda; geçitlerde iki yan koridor) | GEÇTİ | 28 kapı, hatalı 0 |
| Oda-oda kapısı | GEÇTİ | 0 |
| Oda çevresi line trace (kapı dışı açıklık) | GEÇTİ | 0 açıklık |
| Kapı boşlukları 90×200 | GEÇTİ | engelli 0 (Salon kasası 187 cm kaydırıldı) |
| TargetPoint/anahtar/kasa/PlayerStart yürünebilir alanda | GEÇTİ | 59 nesne 25–42 cm içeri alındı |
| Delik taraması (6244 ışın) | GEÇTİ* | 9 açık ışın, hepsi segment ucundaki duvar yüzü üstünde başlayan dejenere ışınlar; gerçek delik yok |
| Çakışma (oda–oda ≥20 cm, oda–koridor ≥20 cm) | GEÇTİ | üretici kuralı; blok dolgusu ortak duvarı kapalı tutar |
| Navmesh (kapılar kapalı) | KISMEN | kat 1 ve 2'de 10/11 oda önüne yol; Tapınak kilitli geçit C arkasında (beklenen). Merdiven rampası navmesh'te bağlanmadı → PIE'de elle doğrulanmalı (KUSURLU olabilir) |
| Oda-oda (navmesh) | KALDI* | editörde kapalı kapılar navmesh'i her zaman kesmiyor (Salon↔Güvenlik, Güvenlik↔Çocuk); fiziksel kapı/duvar kapalı |
| Çözülebilirlik (offline, 5000 tohum) | GEÇTİ | %100, K8 ihlali 0 |
| Işık sızıntısı HighResShot, PIE yürüyüşü, stat unit | YAPILMADI | MCP'den PIE/ekran yakalama güvenilir değil |
