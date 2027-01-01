#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "KizAnahtarFirlatma.generated.h"

class UAnimationAsset;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class UCameraShakeBase;
class AMyCharacter;

UENUM()
enum class EKizFirlatmaAsamasi : uint8
{
	Yok,
	Donus,        // anahtara döner
	YerdenAlma,   // eğilip anahtarı alır
	Hedefe,       // oyuncuya döner
	Firlatma,     // fırlatır
	KapiYaklas,   // mühürlü kapının önüne yürür
	KapiVur,      // kapıya tepeden vurur (çekiçle çivi çakar gibi)
};

/**
 * Korku olayı: kız yerdeki bir anahtarı eğilip alır ve oyuncuya doğru fırlatır.
 * Anahtar oyuncunun kafasının hemen yanından geçer, geçerken kamera sallanır; sonra yere düşer ve normal
 * bir anahtar gibi alınabilir. Hasar vermez.
 *
 * Kurulum: `kızyurume` Blueprint'ine ekle. Mantık sunucuda, animasyon herkeste (Asama çoğaltılır).
 * Test: konsol `mahzen.test.firlat` (anahtar yoksa/uzaksa kızın önüne bir anahtar getirir).
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent, DisplayName = "Kiz Anahtar Firlatma"))
class MYPROJECT2_API UKizAnahtarFirlatma : public UActorComponent
{
	GENERATED_BODY()

public:
	UKizAnahtarFirlatma();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Sunucuda: olayı başlatır (şartlar aranmaz). Başlarsa true. */
	bool Baslat(AActor* Anahtar, APawn* Hedef);

	bool Mesgul() const { return Asama != EKizFirlatmaAsamasi::Yok; }

	/** Kendiliğinden tetiklenme (uygun anahtar + uzaktaki oyuncu görünce). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KizAnahtar")
	bool bOtomatik = true;

	/**
	 * TEST SAHNESİ: kız ZARARSIZ olur (öldürmez, kımıldamaz), oyun başlayınca oyuncunun `TestMesafeCm` önüne ışınlanır,
	 * önüne `TestAnahtarSayisi` anahtar konur ve tek tek eğilip alıp oyuncuya fırlatır; anahtarlar bitince yenilenir.
	 * Yayında KAPALI olmalı.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KizAnahtar|Test")
	bool bTestModu = false;
	/** Test sahnesi ANAHTAR yerine KAPIYA VURMA olsun: kız önündeki bir kapının önüne konur ve tekrar tekrar vurur. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KizAnahtar|Test")
	bool bTestKapi = true;
	/** Oyun başında kızın ilk modunun (gizli bekleme) süresi bu kadar saniyeye indirilir. 0 = dokunma. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KizAnahtar|Test", meta = (ClampMin = "0"))
	float IlkModSuresiSn = 3.f;
	/** İki fırlatma arası bekleme (sn). */
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Test", meta = (ClampMin = "0"))
	float TestTekrarSn = 0.5f;
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Test", meta = (ClampMin = "1", ClampMax = "30"))
	int32 TestAnahtarSayisi = 8;
	/** Kız oyuncunun bu kadar (cm) önünde durur (görüş açıksa). */
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Test", meta = (ClampMin = "300"))
	float TestMesafeCm = 650.f;

	/** Uygun fırsatta olayın gerçekleşme olasılığı (0..1). */
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Otomatik", meta = (ClampMin = "0", ClampMax = "1"))
	float OtomatikSans = 0.4f;

	/** Olaylar arası en az bekleme (sn) ve oyun başından ilk olaya kadar bekleme. */
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Otomatik", meta = (ClampMin = "0"))
	float BeklemeSn = 150.f;
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Otomatik", meta = (ClampMin = "0"))
	float IlkBeklemeSn = 60.f;

	/** Anahtar kızdan bu aralıkta (yatay cm) olmalı. */
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Otomatik")
	float AnahtarMinCm = 60.f;
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Otomatik")
	float AnahtarMaxCm = 260.f;

	/** Oyuncu kızdan bu aralıkta ve görüş açık olmalı (cm). */
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Otomatik")
	float OyuncuMinCm = 450.f;
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Otomatik")
	float OyuncuMaxCm = 1100.f;

	/** Eğilme animasyonunda elin anahtarı kavradığı an (sn) ve animasyonun oynatma hızı. */
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Zamanlama", meta = (ClampMin = "0.05"))
	float KavramaSn = 0.6f;

	/** Eğilirken sağ elin kavradığı nokta (kız aktörüne göre, cm): ileri ve sağ. Kız anahtara bu noktayı oturtarak yaklaşır. */
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Zamanlama")
	float AlmaIleriCm = 36.f;
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Zamanlama")
	float AlmaYanCm = 24.f;

	/** Anahtara yürüyüş hızı (cm/sn). */
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Zamanlama", meta = (ClampMin = "20"))
	float YaklasmaHizi = 220.f;
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Zamanlama", meta = (ClampMin = "0.2"))
	float AlmaHizi = 1.25f;

	/** Fırlatma animasyonunda anahtarın elden çıktığı an (sn) ve toplam süre. */
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Zamanlama", meta = (ClampMin = "0.05"))
	float BirakmaSn = 0.70f;
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Zamanlama", meta = (ClampMin = "0.1"))
	float FirlatmaSuresiSn = 1.25f;

	/** Fırlatma animasyonunun oynatma çarpanı (2 = iki kat hızlı); bırakma anı ve toplam süre de buna bölünür. */
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Zamanlama", meta = (ClampMin = "0.5"))
	float FirlatmaHizi = 2.f;

	/** Dönüş hızı (derece/sn). */
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Zamanlama", meta = (ClampMin = "30"))
	float DonusHizi = 260.f;

	/** Anahtar hedef noktadan bu kadar (cm) yana kaçırılır: kafaya çarpmaz ama çok yakından geçer. */
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Firlatma", meta = (ClampMin = "0"))
	float HedefSapmaCm = 0.f;

	/** Fırlatma hızı (cm/sn): yay buna göre hesaplanır. 1500 ≈ insan fırlatışı (alçak, hızlı yay). */
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Firlatma", meta = (ClampMin = "600", ClampMax = "4000"))
	float FirlatmaHiziCm = 2300.f;

	/** Hedef noktanın gözden dikey kayması (cm, negatif = aşağı). Anahtar kameranın üstünden geçiyorsa daha negatif yap. */
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Firlatma")
	float HedefYukseklikCm = -18.f;

	/** Anahtar oyuncunun gözüne bu kadar (cm) yaklaşınca kamera sallanır. */
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Kamera", meta = (ClampMin = "10"))
	float SarsintiMesafeCm = 50.f;
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Kamera", meta = (ClampMin = "0"))
	float SarsintiSiddeti = 1.4f;

	/** Elde anahtarın duruşu (hand_r soketine göre). */
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|El")
	FVector ElKonum = FVector(0.f, 0.f, 0.f);
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|El")
	FRotator ElDonus = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Varlik")
	TSoftObjectPtr<UAnimationAsset> YerdenAlAnim;
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Varlik")
	TSoftObjectPtr<UAnimationAsset> FirlatAnim;

	/** Test: kızın önüne bir anahtar getirip en yakın oyuncuya fırlattırır. */
	static void TestCalistir(UWorld* Dunya);

	// ---- MÜHÜRLÜ KAPIYA VURMA --------------------------------------------------------------------------------
	/** Mühürlü bir kapının ötesinde oyuncu varsa, kız kapının önüne gelip tepeden vurur; vuruş sesini YALNIZ içerideki oyuncu duyar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KizAnahtar|Kapi")
	bool bKapiOtomatik = true;
	/** Kapı kızdan bu kadar (cm) yakınsa ve ötesinde oyuncu varsa vurmaya başlar. */
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Kapi", meta = (ClampMin = "100"))
	float KapiAramaMesafesi = 450.f;
	/** Oyuncu kapıya bu kadar (cm) yakınsa "içeride" sayılır. */
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Kapi", meta = (ClampMin = "100"))
	float KapiOyuncuMesafesi = 800.f;
	/** İki vurma seansı arası en az bekleme (sn). */
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Kapi", meta = (ClampMin = "0"))
	float KapiBeklemeSn = 45.f;
	/** Bir seansta kaç kez vurur (aralık). */
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Kapi", meta = (ClampMin = "1"))
	int32 KapiVurusMin = 6;
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Kapi", meta = (ClampMin = "1"))
	int32 KapiVurusMax = 9;
	/** Vuruş hızı çarpanı (1 = animasyonun hızı, 1.2 s'de bir vuruş). */
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Kapi", meta = (ClampMin = "0.4", ClampMax = "2"))
	float KapiHizi = 1.f;
	/** Kız kapı düzleminin bu kadar (cm) önünde durur (kolları kısa: elin kapıya yetişmesi için yakın; kapsül kapıya hafif gömülebilir). */
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Kapi", meta = (ClampMin = "15"))
	float KapiDurakCm = 24.f;
	/** Her 3 vuruşluk kalıptan sonraki duraklama (sn): "tok tok tok ... tok tok tok". */
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Kapi", meta = (ClampMin = "0"))
	float KapiDuraklamaSn = 0.9f;
	/** Vuruş sesi şiddeti (yalnız hedef oyuncuya, 2B). */
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Kapi", meta = (ClampMin = "0"))
	float KapiSesSiddeti = 2.2f;

	/** Vuruşu duyan DİĞER oyuncular (odanın dışındakiler): her biri kendi kulaklığında, kızın o anki YÖNÜNDEN (sağ/sol/arka/yukarı/aşağı) sert bir tokmak duyar. */
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Kapi", meta = (ClampMin = "0"))
	float KapiSesSiddetiDiger = 1.6f;
	UPROPERTY(EditAnywhere, Category = "KizAnahtar|Kapi")
	TSoftObjectPtr<UAnimationAsset> KapiVurAnim;

	/** Test: oyuncuya en yakın kapıyı seçer, kızı onun karşı yüzüne koyup vurdurur (kapı mühürlü olmasa da). */
	static void TestKapiCalistir(UWorld* Dunya);
	bool KapiBaslat(AActor* KapiAktor, APawn* HedefOyuncu);

private:
	UFUNCTION()
	void OnRep_Asama();

	void AsamaDegistir(EKizFirlatmaAsamasi Yeni);
	void AsamayiUygula();                       // her makinede: animasyonu ayarlar
	void Dondur();                              // sunucu: hareketi kes
	bool YonDon(const FVector& HedefKonum, float DeltaTime);   // true = baktı
	void Birak();                               // anahtarı elden çıkar, fırlat
	void Otomatik(double Simdi);
	void KapiOtomatik(double Simdi);
	/** Vuruş kalıbı: Gecen (sn) -> animasyon zamanı, faz, döngü no, vuruyor mu. 3 vuruş + duraklama. */
	void KapiKalibi(float Gecen, float& AnimZamani, float& Faz, int32& DonguNo, bool& bVuruyor) const;
	void KapiSesiCal();
	static bool KapiGeometri(const AActor* KapiAktor, FVector& Merkez, FVector& Normal);
	void TestSahnesiGuncelle(double Simdi, float DeltaTime);
	bool TestSahnesiKur();                      // kızı yerleştirir + anahtarları dizer
	void TestAnahtarlariUret();
	AActor* UygunAnahtarBul(float MinCm, float MaxCm) const;
	USkeletalMeshComponent* KizMesh() const;
	UStaticMeshComponent* AnahtarMesh() const;

	UPROPERTY(ReplicatedUsing = OnRep_Asama)
	EKizFirlatmaAsamasi Asama = EKizFirlatmaAsamasi::Yok;

	UPROPERTY()
	TObjectPtr<UAnimationAsset> OncekiAnim;
	float OncekiHiz = 1.f;
	bool bYakalandi = false;
	TEnumAsByte<EMovementMode> OncekiMod = MOVE_Walking;

	UPROPERTY()
	TObjectPtr<AActor> Anahtar;
	UPROPERTY()
	TObjectPtr<APawn> Hedef;

	double AsamaBas = 0.0;
	TWeakObjectPtr<AActor> TestKapi;            // test sahnesinin kapısı
	bool bIlkModAyarlandi = false;
	double BeginZamani = 0.0;
	bool TestKapiSahnesiKur();
	TWeakObjectPtr<AActor> Kapi;                // vurulan kapı
	FVector KapiDurak = FVector::ZeroVector;    // kızın duracağı yer
	float KapiBakisYaw = 0.f;
	int32 KapiVurusHedef = 0;
	int32 KapiVurusSayisi = 0;
	int32 SonVurusDongusu = -1;
	double KapiSonrakiIzin = 0.0;
	float DuraYaw = 0.f;                        // anahtara yaklaşırken sabitlenen yön
	bool bDuraYawVar = false;
	double YerelAsamaBas = 0.0;                // bu makinede aşamanın başladığı an (animasyon konumu için)
	uint8 OncekiAnimTick = 0;                   // EVisibilityBasedAnimTickOption (olay boyunca AlwaysTickPoseAndRefreshBones)
	TArray<TWeakObjectPtr<AActor>> TestAnahtarlari;     // henüz fırlatılmamış test anahtarları
	TArray<TWeakObjectPtr<AActor>> TestAtilanlar;       // fırlatılmış olanlar (sonra temizlenir)
	FVector TestKizKonumu = FVector::ZeroVector;        // kızın sahnedeki yeri (her fırlatma arasında buraya döner)
	FRotator TestKizDonusu = FRotator::ZeroRotator;
	bool bSahneKuruldu = false;
	double SahneYenilemeZamani = 0.0;
	double SonrakiIzin = 0.0;
	double SonKontrol = 0.0;
	bool bTutuyor = false;
	bool bFirlatildi = false;
	bool bSarsildi = false;
	double UcusBas = 0.0;
	FVector OncekiAnahtarKonum = FVector::ZeroVector;
	bool bOncekiVar = false;
	float OncekiLinDamping = 0.01f;
	float OncekiAngDamping = 0.0f;
};
