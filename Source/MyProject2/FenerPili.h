#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FenerPili.generated.h"

class USpotLightComponent;
class UFenerPiliWidget;

/**
 * El fenerinin pili. Telefon şarjı mantığı: dolu başlar, fener AÇIKKEN yavaş
 * yavaş azalır, KAPALIYKEN hiç azalmaz. Bitince fener zorla kapanır ve bir daha
 * açılmaz (pil dolana kadar).
 *
 * Fenerin açık/kapalı olduğunu `QuantumSpotLight`in görünürlüğünden okur —
 * Blueprint'te aç/kapa zinciri zaten sadece `Set Visibility` yapıyor
 * (`FenerAcik` bayrağı + Set Visibility). Pil bitince o bayrağı da reflection
 * ile false'a çeker, yoksa oyuncunun bir sonraki tuşu "kapat" sayılırdı.
 *
 * ÇOK OYUNCULU: ışığı aç/kapa tuşu yalnız sahibi olan istemcide çalışır. Bu
 * bileşen o istemcinin ışık durumunu sunucuya bildirir (`ServerFenerDurumu`),
 * sunucu pili TÜKETİR (tek gerçek burada) ve herkese yayar:
 *  - `bFenerAcikSunucu`: herkese; diğer oyuncuların ekranında bu pawn'ın feneri
 *    görünsün diye ışığı açıp kapatır.
 *  - `Yuzde`: yalnız sahibine; HUD ve "pil bitti, ışığı kapat" için.
 * Tek oyunculu oyunda hepsi yerelde çalışır, davranış eskisiyle aynıdır.
 * Kızın hedef seçicisi (`UKizHedefSecici`) sunucuda `FenerAcikMi()` ve
 * `KalanYuzde()` ile her oyuncunun fenerini okur.
 *
 * Ekrandaki gösterge `GostergeSinifi` doluysa YALNIZ yerel oyuncunun
 * pawn'ında oluşturulup viewport'a eklenir; Blueprint'te hiçbir bağlantı
 * gerekmez.
 *
 * Kurulum: bu bileşeni `BP_FirstPersonCharacter`a ekle, `GostergeSinifi`ni
 * `WBP_FenerPili` yap. Fener bileşeni ayrıca aranmaz, sahibin ilk
 * SpotLightComponent'i kullanılır.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent, DisplayName = "Fener Pili"))
class MYPROJECT2_API UFenerPili : public UActorComponent
{
	GENERATED_BODY()

public:
	UFenerPili();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Sebep) override;
	virtual void TickComponent(float DeltaSeconds, ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Dolu pil kaç saniye ışık verir. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pil", meta = (ClampMin = "1.0"))
	float ToplamSureSaniye = 120.f;

	/** Fener yakın bir yüzeye bakınca şiddeti ters-kare yasasına göre kısar (yüzey düz beyaza yanmasın). */
	UPROPERTY(EditAnywhere, Category = "Yakin Yuzey")
	bool bYakinlikAzalt = true;

	/** Oyun modunun (ModAtmosferi) fener parlaklık çarpanı. Şiddeti tek yerden (bu bileşen) yazmak için buraya bırakılır. */
	float ModParlaklikCarpani = 1.f;

	/** Oyun modunun (ModAtmosferi) fener koni çarpanı (1 = etkisiz). Koniyi tek yerden (bu bileşen) yazmak için buraya bırakılır. */
	float ModKoniCarpani = 1.f;

	/** Mekân profilleri açık mı (şiddet/koni/menzili bu bileşen yazar; ModAtmosferi koniye doğrudan dokunmaz). */
	bool ProfilAktif() const;

	/** Gece görüşü patlaması sürerken true (görünüm post-process'i grain/tint'e dokunmasın diye). Yalnız yerel ekran. */
	static bool GeceGorusuAktif;

	/** Bu mesafede (cm) ve ötesinde fener tam şiddette; daha yakında şiddet mesafenin karesiyle düşer. */
	UPROPERTY(EditAnywhere, Category = "Yakin Yuzey", meta = (ClampMin = "30.0"))
	float ReferansMesafe = 600.f;

	/** Çok yakında bile şiddetin düşebileceği en düşük oran. */
	UPROPERTY(EditAnywhere, Category = "Yakin Yuzey", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MinSiddetOrani = 0.002f;

	/** Şiddet geçişinin yumuşaklığı (büyük = hızlı). */
	UPROPERTY(EditAnywhere, Category = "Yakin Yuzey", meta = (ClampMin = "0.5"))
	float YakinYumusatma = 6.f;

	/** Kız ÇOK yakınken fener titrer (söner-yanar): yavaş ve düzensiz, strobe DEĞİL; yaklaştıkça sıklaşır ve derinleşir.
	 *  Yalnız yerel oyuncunun ekranı. Fotosensitivite ayarı (FlasAzalt) açıksa titreme yok. */
	UPROPERTY(EditAnywhere, Category = "Kiz Titreme")
	bool bKizYakinTitreme = true;

	/** Kız bu mesafeden (cm) yakınsa titreme başlar. Ölüm mesafesi ~100 cm. */
	UPROPERTY(EditAnywhere, Category = "Kiz Titreme", meta = (ClampMin = "100.0"))
	float TitremeMesafe = 550.f;

	/** Titremede en düşük şiddet oranı (0 = tam söner). */
	UPROPERTY(EditAnywhere, Category = "Kiz Titreme", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float TitremeMinOran = 0.07f;

	/** Yere (ya da aşağıya) bakınca fener alanı daralıyor: konik ışık yere yakın olduğu için küçük bir daire çiziyor ve IES profili açıyı daha da kısıyor.
	 *  Açıkken fenerin üstüne, bakış aşağı indikçe yavaşça açılan GENİŞ, gölgesiz bir dolgu ışığı eklenir (ana fener ve hareket sistemi değişmez).
	 *  Yalnız yerel ekran; replikasyon yok. */
	UPROPERTY(EditAnywhere, Category = "Yere Bakis")
	bool bYereBakisGenislet = true;

	/** Dolgu ışığı bu bakış açısında (derece, aşağı) belirmeye başlar ve YereBakisTam'da tam gücüne ulaşır. */
	UPROPERTY(EditAnywhere, Category = "Yere Bakis", meta = (ClampMin = "0.0", ClampMax = "90.0"))
	float YereBakisBaslangic = 8.0f;

	UPROPERTY(EditAnywhere, Category = "Yere Bakis", meta = (ClampMin = "1.0", ClampMax = "90.0"))
	float YereBakisTam = 35.0f;

	/** Tam güçteki dolgu şiddeti, ana fener şiddetinin oranı. Çok yükseltme: yerde beyaza patlar. */
	UPROPERTY(EditAnywhere, Category = "Yere Bakis", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float YereBakisSiddetOrani = 0.8f;

	/** Dolgu ışığının iç / dış koni açıları (derece). Dış koni motor sınırı gereği en çok 80. */
	UPROPERTY(EditAnywhere, Category = "Yere Bakis", meta = (ClampMin = "5.0", ClampMax = "80.0"))
	float YereBakisIcKoni = 28.0f;

	UPROPERTY(EditAnywhere, Category = "Yere Bakis", meta = (ClampMin = "10.0", ClampMax = "80.0"))
	float YereBakisDisKoni = 78.0f;

	/** Dolgu ışığının erişimi (cm). Yere bakıldığında kısa yeter; küçük tutmak maliyeti düşürür. */
	UPROPERTY(EditAnywhere, Category = "Yere Bakis", meta = (ClampMin = "100.0"))
	float YereBakisMenzil = 1300.0f;

	/** Pil azalınca fener titrer (kız titremesiyle AYNI sistem, ayrı çarpan: ikisi birlikte olursa daha karanlık olanı geçerli).
	 *  Yalnız yerel ekran; replikasyon yok, yalnız çoğaltılmış `Yuzde` okunur. FlasAzalt açıksa titreme yok. */
	UPROPERTY(EditAnywhere, Category = "Pil Titreme")
	bool bPilTitreme = true;

	/** Pil bu oranın (0..1) ALTINA düşünce titreme başlar; sıfıra yaklaştıkça sıklaşır ve derinleşir. */
	UPROPERTY(EditAnywhere, Category = "Pil Titreme", meta = (ClampMin = "0.01", ClampMax = "1.0"))
	float PilTitremeEsigi = 0.20f;

	/** Pil bitmeden hemen önceki en düşük şiddet oranı (kız titremesinden yumuşak: tam sönmez). */
	UPROPERTY(EditAnywhere, Category = "Pil Titreme", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PilTitremeMinOran = 0.25f;

	/** Titreme hızı çarpanı (1 = varsayılan, kız titremesinden biraz yavaş başlar). */
	UPROPERTY(EditAnywhere, Category = "Pil Titreme", meta = (ClampMin = "0.1", ClampMax = "5.0"))
	float PilTitremeHizi = 1.0f;

	/** Bu yüzdenin ALTINDA gösterge turuncuya döner. */
	UPROPERTY(EditAnywhere, Category = "Pil", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float TuruncuEsik = 0.30f;

	/** Bu yüzdenin ALTINDA gösterge kırmızıya döner. */
	UPROPERTY(EditAnywhere, Category = "Pil", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float KirmiziEsik = 0.15f;

	/** Ekrana basılacak gösterge (WBP_FenerPili). Boşsa arayüz oluşturulmaz. */
	UPROPERTY(EditAnywhere, Category = "Pil")
	TSubclassOf<UFenerPiliWidget> GostergeSinifi;

	/** Kalan pil, 0..1 arası. Sunucu yazar, sahibine yayılır. */
	UPROPERTY(ReplicatedUsing = OnRep_Yuzde, VisibleAnywhere, BlueprintReadOnly, Category = "Pil")
	float Yuzde = 1.f;

	/** Ceset jumpscare gibi olaylar: bu saniyeye (FPlatformTime::Seconds) kadar fener düzensiz titrer. Yalnız yerel ekran, replikasyon yok. */
	double ZorlaTitremeBitis = 0.0;
	/** Ceset sahnesi: ZorlaFenerCarpanBitis (FPlatformTime::Seconds) dolana kadar fener siddeti bu carpanla carpilir (0 = sonuk). Sure dolunca kendiliginden 1 olur. */
	float ZorlaFenerCarpan = 1.f;
	double ZorlaFenerCarpanBitis = 0.0;

	UFUNCTION(BlueprintPure, Category = "Pil", meta = (DisplayName = "Kalan Pil Yüzdesi"))
	float KalanYuzde() const { return Yuzde; }

	UFUNCTION(BlueprintPure, Category = "Pil", meta = (DisplayName = "Pil Bitti mi"))
	bool Bitti() const { return Yuzde <= 0.f; }

	/** Bebek (ya da baska bir sey) feneri elinden aldi: pil dolu olsa da acilamaz. Sunucu yazar, sahibine yayilir. */
	UPROPERTY(ReplicatedUsing = OnRep_FenerCalindi, VisibleAnywhere, BlueprintReadOnly, Category = "Pil")
	bool bFenerCalindi = false;

	/** Feneri calar (yalniz sunucuda). Isik sonar, geri verilene kadar acilamaz. */
	UFUNCTION(BlueprintCallable, Category = "Pil", meta = (DisplayName = "Fener Cal"))
	void FenerCal();

	/** Feneri geri verir (yalniz sunucuda). */
	UFUNCTION(BlueprintCallable, Category = "Pil", meta = (DisplayName = "Fener Geri Ver"))
	void FenerGeriVer();

	/** Fener kullanilamaz mi (pil bitti ya da calindi). */
	bool Engelli() const { return Yuzde <= 0.f || bFenerCalindi; }

	/** Pili doldurur. 1 = tam dolu. Yalnız sunucuda etkilidir. (İleride pil toplama eşyası için.) */
	UFUNCTION(BlueprintCallable, Category = "Pil", meta = (DisplayName = "Pili Doldur"))
	void Doldur(float Miktar = 1.f);

	/** Sahibi öldü: pili sıfırlar, ışığı herkes için söndürür. Yalnız sunucuda etkilidir. */
	UFUNCTION(BlueprintCallable, Category = "Pil", meta = (DisplayName = "Oldu Kapat"))
	void OlduKapat();

	/** Eşiklere göre yeşil / turuncu / kırmızı. */
	UFUNCTION(BlueprintPure, Category = "Pil", meta = (DisplayName = "Pil Rengi"))
	FLinearColor Renk() const;

	/**
	 * Fener açık mı. Sunucuda sahibin bildirdiği gerçek durum, istemcide ışığın
	 * görünürlüğü. Kızın seçicisi bunu sunucuda okur.
	 */
	bool FenerAcikMi() const;

	/** Fenerin ışık bileşeni (BeginPlay'den önce null olabilir). */
	const USpotLightComponent* FenerBileseni() const { return Fener.Get(); }

protected:
	/** Sahibin ışığı açıp kapattığı yerden sunucuya bildirilir. */
	UFUNCTION(Server, Reliable)
	void ServerFenerDurumu(bool bAcik);

	UFUNCTION()
	void OnRep_Yuzde();

	UFUNCTION()
	void OnRep_FenerCalindi();

	UFUNCTION()
	void OnRep_FenerAcik();

	/** Sunucudaki gerçek fener durumu; herkese yayılır. */
	UPROPERTY(ReplicatedUsing = OnRep_FenerAcik)
	bool bFenerAcikSunucu = false;

private:
	/** Işık bileşeninin görünürlük bayrağı. */
	bool FenerIsikAcikMi() const;

	/** Yerel oyuncunun pawn'ı mı (tek oyunculuda hep true). */
	bool YerelMi() const;

	/** Işığı söndürür ve sahibin `FenerAcik` bayrağını da false yapar. */
	void FeneriKapat();

	/** Oyuncunun elindeki fener MODELİ (spot ışığın ebeveyni): çalınınca elden gider, geri verilince döner. Yalnız yerel ekran. */
	void ElFeneriGorunur(bool bGorunur);

	/** Yerel oyuncuysa ve henüz kurulmadıysa göstergeyi oluşturur. */
	void GostergeKur();

	void GostergeGuncelle();

	/** Devour tarzı sağ üst fener halkası (Slate, resim yok); yerel oyuncuda bir kez kurulur. */
	void HalkaKur();
	TSharedPtr<class SDevourFenerHalka> Halka;

	TWeakObjectPtr<USpotLightComponent> Fener;

	// Mekâna göre fener profili (yalnız yerel ekran): hedef profile yumuşak geçiş, düşük pil zayıflatması.
	float ProfSiddet = -1.f;    // geçişli (anlık) profil değerleri; -1 = henüz başlatılmadı
	float ProfIc = 0.f;
	float ProfDis = 0.f;
	float ProfMenzil = 0.f;
	float PilFaktor = 0.f;      // 0 = pil normal, 1 = düşük pil zayıflatması tam
	float MekanSayac = 0.f;     // mekân aramasını 0.25 sn'de bir yap
	int32 MekanHedef = 1;       // EFenerMekan (1 = Oda)
	TMap<int32, int32> BolgeSinifi;   // bölge no -> EFenerMekan (adı/alanı bir kez hesaplanır)
	int32 MekanBul();
	void MekanProfilGuncelle(float DeltaSeconds, USpotLightComponent* F);

	/** Yakınlık kısmasının uyguladığı oran ve kısmadan önceki şiddet (ilk Tick'te şablondan okunur). */
	float TemelSiddet = -1.f;
	TWeakObjectPtr<class UPointLightComponent> YakinNokta;   // karakterin hep açık nokta ışığı: o da yakın yüzeyde patlıyordu
	float TemelNoktaSiddet = -1.f;
	float YakinOran = 1.f;
	/** Kız yakınlık titremesi: en yakın görünür kızın mesafesi (0.2 sn'de bir yenilenir) ve zaman sayacı. */
	float KizMesafe = -1.f;
	float KizAramaSayac = 0.f;
	float TitremeZaman = 0.f;
	float PilTitremeZaman = 0.f;   // pil titremesinin kendi Perlin zamanı (kız titremesiyle çakışmaz)

	/** Yere bakış dolgu ışığı: ana fenere bağlanan ek, gölgesiz geniş spot. Çalışma anında bir kez oluşturulur. */
	TWeakObjectPtr<USpotLightComponent> YerDolgu;
	float YerFaktor = 0.f;
	float YerJsKontrol = 0.f;   // jumpscare taraması 0.2 sn'de bir
	bool bYerJs = false;
	void YerDolguGuncelle(USpotLightComponent* Ana, float AnaSiddet, float DeltaSeconds);

	// Işık takımı (yalnız yerel oyuncu, gölgesiz, çalışma anında oluşur): kamera altı dolgu, ortam tabanı, sahte sekme.
	// Gölge atan ışık sayısı ARTMAZ (yalnız ana fener gölge atar).
	TWeakObjectPtr<class UPointLightComponent> AltDolgu;
	TWeakObjectPtr<class UPointLightComponent> OrtamIsigi;
	TWeakObjectPtr<class UPointLightComponent> Sekme;
	float SekmeFaktor = 0.f;
	bool bKanalAyarlandi = false;   // yerel oyuncuda kol/fener meshi ışık kanalı 1'e taşındı
	bool bUzakAyarlandi = false;    // uzaktaki oyuncunun feneri hafifletildi
	void IsikTakimiGuncelle(USpotLightComponent* Ana, float AnaSiddet, bool bVurdu, const FVector& VNokta, const FVector& VNormal, float DeltaSeconds);
	void KanalAyarla(USpotLightComponent* Ana);
	UPointLightComponent* NoktaIsigiYap(class USceneComponent* Ebeveyn, const FVector& Goreli);


	float EnYakinKizMesafesi();
	TWeakObjectPtr<class AMyCharacter> EnYakinKiz;
	/** Gece görüşü patlaması: fener kız yakınken söndüğü kısa anda ekran yeşilimsi kamera görüntüsüne düşer, kızın gözleri parlar. */
	float GeceGorusuKalan = 0.f;
	bool bOncekiDip = false;
	bool bGGUygulandi = false;
	bool bGGEskiTintVar = false;
	FLinearColor GGEskiTint = FLinearColor::White;
	bool bGGEskiGrainVar = false;
	float GGEskiGrain = 0.f;
	bool bGGEskiPozVar = false;
	float GGEskiPoz = 0.f;
	void GeceGorusuUygula(class UCameraComponent* Kam, bool bAc);
	TWeakObjectPtr<UFenerPiliWidget> Gosterge;

	/** Sunucuya en son bildirilen ışık durumu (yalnız yerel pawn'da anlamlı). */
	bool bBildirilen = false;
	/** Blueprint `FenerAcik` bayrağı doğuşta ışıkla bir kez eşlendi mi. */
	bool bBayrakEslendi = false;
};


