# Kayıt analizi — 07.12 (10 dk ekran kaydı, 4.890 kare)

Yöntem: video 8 kare/sn ile 4.890 kareye bölündü; her karede parlaklık, siyah/patlak piksel oranı, doygunluk, kırmızı oranı ve kare farkı hesaplandı. Yaklaşık 80 kareye ayrıca gözle bakıldı. Ses, akıcılık ve korku hissi ölçülmedi (`?`). Puanlar yorumdur.

Ölçümler: ortalama parlaklık 27.7/255; kareler %28 neredeyse siyah, %11.9 patlak, %38.5 okunur; doygunluk 10; 570. sn'den sonra tam siyah (fener yok).

| # | Başlık | AA | Öğrenci | Kanıt | Düzeltme fikri |
|---|---|---|---|---|---|
| | **IŞIK / GÖRÜNTÜ** | | | | |
| 1 | Genel parlaklık dengesi | 3/10 | 5/10 | Ort. parlaklık 28/255; 30 sn dilimleri 0.6 ile 79 arası | PPV otomatik pozlama alt/üst sınırını daralt; beyaz yüzeyleri koyulaştır |
| 2 | Karanlık oranı | 5/10 | 7/10 | Karelerin %28'i siyah, %38'i okunur | Korku için uygun; yalnız ilk 8 sn'lik siyah yükleme ekranını fade ile yumuşat |
| 3 | Fener patlaması (beyaz yüzey) | 3/10 | 5/10 | 480–540 sn banyoda kareler %52–63 patlak | Fayans/porselen albedo x0.55; fener şiddetini yakın beyaz yüzeyde kıs |
| 4 | Fener konisi | 5/10 | 7/10 | Taşta yumuşak, ahşap kapıda sert beyaz leke | Kapı malzemesi albedo/roughness; koni kenar yumuşaklığı sabit kalsın |
| 5 | Meşale ışığı | 3/10 | 5/10 | Küçük turuncu noktalar, çevreyi aydınlatmıyor | Meşale ışığına yarıçap + hafif titreme; kapalı olan 600 cd ayarını yeniden dene |
| 6 | Ay / mavi ton | 4/10 | 6/10 | Doygunluk 10: mavilik kareden görünmüyor | Ambient cubemap tint + PN_*_Ay'ı yeniden devreye al (kullanıcı sevmişti) |
| 7 | Renk paleti | 4/10 | 6/10 | Kırmızı piksel %0.27, neredeyse tek renk | Tek vurgu rengi (kan kırmızısı) için renk dereceleme; sıcak/soğuk ayrımı |
| 8 | Pozlama adaptasyonu | 4/10 | 6/10 | Ani parlaklık sıçramaları: 54, 79, 166, 201 sn (±55) | Auto exposure hızını yumuşat (adapt up/down) |
| 9 | Gölge kalitesi | ? | ? | Kareden ölçülemedi | stat unit ile gölgeli ışık sayısı/maliyet bak |
| 10 | Sis / hacimsel ışık | ? | ? | Belirgin sis görünmüyor | Hafif exponential height fog; fener volumetric scattering sınırlı |
| 11 | Yükleme / açılış geçişi | 4/10 | 6/10 | İlk 8 sn tam siyah | Fade-in; yükleme yazısı ya da logo |
| | **MEKÂN / MALZEME** | | | | |
| 12 | Taş duvar dokusu | 6/10 | 9/10 | Tutarlı, fener altında inandırıcı | Dokunma |
| 13 | Taş zemin | 6/10 | 9/10 | Çatlak ve kabartma okunuyor | Dokunma |
| 14 | Banyo fayans / beyaz malzeme | 3/10 | 5/10 | En patlak bölüm; ayrıntı yok | Albedo koyulaştır, roughness artır, kir/leke decal |
| 15 | Ahşap kapılar | 5/10 | 8/10 | İyi ama fener altında yanık beyaza dönüyor | Albedo koyulaştır |
| 16 | Kapı çerçeveleri | 5/10 | 7/10 | Ahşap yapıldı; üstü beyaz kalmış kareler var | Çerçeve üst parçasını kontrol et |
| 17 | Halı / parke | 5/10 | 8/10 | Halı iyi; parke kare sayısı az | Dokunma |
| 18 | Duvar kiri / kan | 5/10 | 7/10 | Seyrek, bazı yerlerde şerit gibi | Daha fazla ve rastgele dağıtılmış leke |
| 19 | Oda çeşitliliği | 5/10 | 8/10 | Taş, parke, fayans, halı ayırt ediliyor | Her odaya imza malzeme |
| 20 | Oda dolgunluğu | 4/10 | 6/10 | Banyo dolu, çoğu oda boş | Her odaya 5–8 sahne eşyası (temaya göre) |
| 21 | Anahtar bulunabilirliği | 5/10 | 7/10 | Çekmece içi anahtarlar açılınca görünüyor; kayıtta sonradan görünme şikâyeti | Anahtar konumlarına hafif parıltı/ses ipucu |
| 22 | Eşya detayı | 5/10 | 8/10 | Kasa/lavabo/varil iyi | Aynı kalitede daha çok eşya |
| | **KARAKTER / KORKU** | | | | |
| 23 | Bebek modeli | 5/10 | 8/10 | Yakın planda kan, kurdele, dikiş çok iyi | Dokunma |
| 24 | Bebek aktifliği | 3/10 | 5/10 | Pusu ve fener kapma çok sık, oynanamaz hale getirdi | Yapıldı: fener kapma kapalı, sakinleştirildi |
| 25 | Jumpscare (80. sn) | 5/10 | 8/10 | Kare farkı 98, ardından 82–88 sn siyah | Süre/ses referansı Devour ile karşılaştır |
| 26 | Jumpscare ritmi | 4/10 | 6/10 | Kayıtta 1 net jumpscare, 10 dk için seyrek | Yoğunluk eğrisi (mühür arttıkça) |
| 27 | Kız modeli | ? | ? | Kayıtta net görünmedi | Ayrı test kaydı |
| 28 | Kız animasyonu | ? | ? | Kayıtta net görünmedi | Ayrı test kaydı |
| 29 | Ceset / küvet sahnesi | 5/10 | 8/10 | Küvette beyazımsı gövde, atmosferik | Işık patlamasını gider |
| | **ARAYÜZ** | | | | |
| 30 | Etkileşim etiketi | 5/10 | 7/10 | Sade ama küçük; 'Anahtar' yazıyordu | Yapıldı: anahtar adı yazılmıyor; boyut artır |
| 31 | Etkileşim çerçeve çizgileri | 3/10 | 5/10 | Kapı/kasa çevresinde ince beyaz çizgiler görünüyor | Eski BPC_EtkilesimVurgu bileşenini kapat |
| 32 | Anahtar bildirimi | 6/10 | 8/10 | Sağ altta temiz Devour tarzı | Boyut %20 büyüt |
| 33 | Hedef mesajı | 3/10 | 5/10 | Alt ortada çok küçük/ince, aydınlıkta kayboluyor | Büyüt, gölge/arka bant ekle |
| 34 | Kapı kilit uyarısı | 4/10 | 6/10 | Cümleler bp_kapı grafiğinde, boyut küçük | Uyarıyı C++ HUD'a taşı (tam derleme), büyüt |
| 35 | Mühür sayacı | 5/10 | 7/10 | Sağ üstte okunur | Mühürleyince kısa parlama (yapıldı) |
| 36 | Mor simge | 3/10 | 5/10 | Amacı anlaşılmıyor | Ne olduğunu belirle: etiket ver ya da kaldır |
| 37 | Mod duyurusu | 3/10 | 5/10 | Üstte küçük beyaz yazı, korku katmıyor | Daha büyük, kırmızı, kısa titreme |
| 38 | Envanter ekranı | ? | ? | Kayıtta açılmadı | Ayrı kayıt |
| 39 | Harita ekranı | ? | ? | Kayıtta açılmadı | Ayrı kayıt |
| 40 | Yazı tipi okunabilirliği | 4/10 | 6/10 | Genelde küçük ve ince | Tüm HUD yazılarına +20% |
| | **SİSTEM / OYNANIŞ** | | | | |
| 41 | Anahtar/mühür sistemi derinliği | 8/10 | 10/10 | Devour/Pacify'da bu kombinasyon yok | Dokunma |
| 42 | Soft lock güvenliği | 7/10 | 9/10 | 400 dağıtımda 0 bitirilemez (ölçüm) | Oyunda gerçek doğrulama |
| 43 | Oyuncuya anlatma | 3/10 | 6/10 | Mesaj var ama küçük/geç | İlk odada oynatarak öğreten akış |
| 44 | Zorluk eğrisi / mod | 4/10 | 6/10 | Oyun Agresif başlıyordu | Yapıldı: başlangıç Agresif engellendi, olasılık x0.6 |
| 45 | Mühür anı geri bildirimi | 3/10 | 5/10 | Yalnız yazı; ses/ışık tepkisi yok | Kapı kapanış sesi, ışık titremesi, kısa ekran vurgusu |
| 46 | Kız anahtar fırlatma | 5/10 | 8/10 | Log'da 2 kez, anahtar yer değiştirir | Karar bekliyor (kalsın mı) |
| 47 | Tempo / gerilim ritmi | 4/10 | 6/10 | Sakin ile yoğun dilimler var ama kontrolsüz | Gerilim eğrisi: mühür arttıkça yoğunluk |
| 48 | Kamera / yürüme hissi | ? | ? | Kareden ölçülemez | Kullanıcı testi |
| 49 | Ses | ? | ? | Videoda ölçmedim | Ayrı dinleme analizi |
| 50 | Performans / akıcılık | ? | ? | stat unit yoktu | stat unit ile kayıt |

Puanlı 41 başlıkta ortalama: AA 4.4/10, öğrenci 6.7/10.
