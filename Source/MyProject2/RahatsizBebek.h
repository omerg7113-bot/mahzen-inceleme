#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RahatsizBebek.generated.h"

class UStaticMeshComponent;
class UStaticMesh;
class USphereComponent;
class UPointLightComponent;
class USoundBase;
class UFenerPili;
class USkeletalMeshComponent;
class UAnimSequence;

/** Yaramaz bebegin anlik durumu (yalniz sunucuda). */
UENUM(BlueprintType)
enum class EBebekDurum : uint8
{
	Bekle,      // odada/koridorda oylece bekler
	Bak,        // oyuncuya doner (gozden kacan: bakilinca donar)
	Takip,      // oyuncuyu pesinden izler (bakilinca donar)
	Zipla,      // oyuncunun feneri uzerine ziplar, elinden alir, firlatir
	Kacis,      // bir seyler yaptiktan sonra uzaklasir
	Devir,      // yakinindaki fizikli bir esyayi devirir
	Kapi,       // acik bir kapiyi cart diye kapatir
	Kaybol      // gozden uzakta baska bir noktaya "isinlanir"
};

/**
 * Bebegin elinden aldigi fener. Fizikle firlatilir, navmesh'e oturur, yeniden bulunana dek oyuncunun feneri acilmaz.
 * Oyuncu (herhangi biri) yaklasinca (110 cm) sahibine geri verilir; zaman asimi dolarsa kendiliginden geri verilir
 * (kilitlenme olmasin). Yalniz sunucu mantigi calistirir; hareket kopyalanir.
 */
UCLASS()
class MYPROJECT2_API AFenerObjesi : public AActor
{
	GENERATED_BODY()

public:
	AFenerObjesi();
	virtual void Tick(float DeltaTime) override;

	/** Sahibi (fenerin calindigi oyuncu). */
	void SahipAyarla(APawn* Sahip) { Magdur = Sahip; }

	/** Bebegin elindeyken true: fizik kapali, geri verme/yerlesme calismaz. Birakilinca fizik acilir ve 3 sn koruma yeniden baslar. */
	void TutAyarla(bool bTut);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fener")
	TObjectPtr<USphereComponent> Kure;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fener")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fener")
	TObjectPtr<UPointLightComponent> Led;

	/** Bulunamazsa bu surede (sn) feneri sahibine kendiliginden geri verir. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fener")
	float ZamanAsimiSn = 60.0f;

	/** Bu mesafede (cm) bir oyuncu yaklasirsa fener geri verilir. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fener")
	float AlmaMesafesi = 170.0f;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void NavmeshOturt();
	void Teslim();
	bool bTeslimEdildi = false;

	TWeakObjectPtr<APawn> Magdur;
	float Yas = 0.0f;
	float DurguSn = 0.0f;
	bool bYerlesti = false;
	float LedFaz = 0.0f;
	bool bTutuluyor = false;
};

/**
 * Yaramaz, gicik ve etkilesimli bebek (tek). Kararlar yalniz sunucuda; hareket kopyalanir, sesler multicast.
 * Davranislar: bekler, bakar, oyuncu bakmiyorken pesinden gelir (bakilinca donar), ziplayip el fenerini alir ve firlatir,
 * yakindaki fizikli esyalari (etiket "Devrilir") devirir, acik kapilari carparak kapatir, gozden uzakta isinlanir.
 * Carpismasi yok (oyuncuyu/kizi engellemez). Anahtar/muhur/kasa esyalarina dokunmaz; kilitli/muhurlu kapiyi acmaz.
 * Yerlestirme: Tools/Koridor/bebek_yarat.py
 */
UCLASS()
class MYPROJECT2_API ARahatsizBebek : public AActor
{
	GENERATED_BODY()

public:
	ARahatsizBebek();
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bebek")
	TObjectPtr<USceneComponent> Kok;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bebek")
	TObjectPtr<UStaticMeshComponent> Govde;

	/** Iskeletli bebek govdesi (varsa Govde yerine bu gorunur). Mesh ileri +Y oldugu icin -90 yaw ile dondurulur. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bebek")
	TObjectPtr<USkeletalMeshComponent> Beden;

	// --- Animasyonlar (Python ile atanir): hepsi iskeletli bebege (KillerDoll iskeleti) ait ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Anim") TObjectPtr<UAnimSequence> AnimBekle;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Anim") TObjectPtr<UAnimSequence> AnimYuru;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Anim") TObjectPtr<UAnimSequence> AnimKos;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Anim") TObjectPtr<UAnimSequence> AnimFirlat;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Anim") TObjectPtr<UAnimSequence> AnimVur;
	/** Fener kapma koreografisi (Tools/BebekAnim): her faz icin ayri klip. Bos kalirsa eski kliplere duser. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Anim") TObjectPtr<UAnimSequence> AnimHazirla;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Anim") TObjectPtr<UAnimSequence> AnimSicra;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Anim") TObjectPtr<UAnimSequence> AnimTut;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Anim") TObjectPtr<UAnimSequence> AnimGeri;
	/** Feneri tutan el kemigi ve eldeki fener ofseti (kemik uzayi degil dunya yonu: cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Anim") FName ElKemigi = TEXT("hand_r");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Anim") FVector ElOfseti = FVector(0.0f, 0.0f, 0.0f);
	/** Sol el / dirsek kemigi (iki elle tutus ve fener yonu icin) ve kafa kemigi. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Anim") FName ElKemigiSol = TEXT("hand_l");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Anim") FName DirsekKemigi = TEXT("lowerarm_r");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Anim") FName YuzKemigi = TEXT("head");
	/** Sicrayista yuz kameraya yapisir: kafa merkezinin kameraya uzakligi (cm), asagi kaymasi (cm), kafa kemiginden kafa merkezine yukari mesafe (cm, olcekli). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Anim") float YuzMesafesi = 38.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Anim") float YuzAsagiCm = 4.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Anim") float YuzMerkezYukariCm = 11.5f;
	/** Fener: ayanin kemik yonunde ne kadar ileride (cm) ve tek elde kolun yonuyle yaptigi aci (derece). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Anim") float FenerPalmCm = 2.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Anim") float FenerElAcisi = 70.0f;
	/** Firlatma animasyonunda feneri biraktigi an (sn) ve animasyonun toplam suresi (sn). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Anim") float FirlatBirakmaSn = 0.70f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Anim") float FirlatmaSuresiSn = 1.40f;

	static constexpr uint8 ANIM_BEKLE = 0;
	static constexpr uint8 ANIM_YURU = 1;
	static constexpr uint8 ANIM_KOS = 2;
	static constexpr uint8 ANIM_FIRLAT = 3;
	static constexpr uint8 ANIM_VUR = 4;
	static constexpr uint8 ANIM_HAZIRLA = 5;
	static constexpr uint8 ANIM_SICRA = 6;
	static constexpr uint8 ANIM_TUT = 7;
	static constexpr uint8 ANIM_GERI = 8;

	/** Calinan fener objesinin gorunumu. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Fener")
	TObjectPtr<UStaticMesh> FenerMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Fener")
	float FenerOlcek = 1.0f;

	// --- Sesler (Python ile atanir; bos olabilir) ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Ses") TObjectPtr<USoundBase> SesZipla;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Ses") TObjectPtr<USoundBase> SesKikirda;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Ses") TObjectPtr<USoundBase> SesDevir;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Ses") TObjectPtr<USoundBase> SesKapi;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Ses") TObjectPtr<USoundBase> SesAdim;

	// --- Ayarlar ---
	/** Oyun basinda bu kadar sn hicbir sey yapmaz (oyuncu ortama alissin). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Ayar") float BaslangicBeklemeSn = 20.0f;
	/** Iki fener calma arasi en az sure. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Ayar") float FenerCalmaAraligiSn = 45.0f;
	/** Zipla/fener calma kapali ise sadece rahatsiz eder. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Ayar") bool bFenerCalabilir = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Ayar") bool bDevirebilir = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Ayar") bool bKapiKapatabilir = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Ayar") bool bKaybolabilir = true;
	/** Takip hizi (cm/sn) bakilmiyorken; kacis hizi. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Ayar") float TakipHizi = 230.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Ayar") float KacisHizi = 520.0f;
	/** Oyuncuya bundan fazla yaklasmaz (cm); fener calmaya hazirlaniyorsa daha da yaklasabilir. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Ayar") float MinMesafe = 140.0f;
	/** Oyuncunun gorus konisi esigi (nokta carpimi, 0.35 ~ 70 derece). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Ayar") float GorusEsigi = 0.35f;
	/** Devirme icin etiketli esyayi arama menzili (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Ayar") float DevirMenzili = 900.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Ayar") float DevirGucu = 420.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Ayar") float ZiplamaYuksekligi = 0.0f;
	/** Navmesh yuzeyi zeminden bu kadar yukaridir (cm); bebek zemine otursun diye cikarilir. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Ayar") float NavZOfseti = 8.0f;
	/** Fener icin sicrama menzili (cm): bebek bu mesafeden de ziplayabilir, bakilsa da. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Ayar") float ZiplamaMenzili = 450.0f;
	/** Menzildeyken saniye basina fener kapma sansi (0.9 = ~1 sn icinde). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Ayar") float FenerAtilmaOlasiligi = 0.9f;
	/** Saldiri (fener icin sicrama) YALNIZ oyuncu bebegi gordugu an ve bu mesafeden (cm) yakinsa baslar: bebek gozden uzakta pusuya yaklasir, sen donunce atlar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Ayar") float SaldiriMenzili = 700.0f;
	/** Saldirida sicramadan once kisa hazirlik (sn): bebek gorunur, titrer, atlar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Ayar") float ZiplaHazirlikSn = 0.55f;
	/** Pusu: oyuncu bebegi gordukten sonra bu mesafeden (cm) fazla uzaklasirsa (odadan cikarsa) tetik kurulur. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Ayar") float OdadanCikmaMesafesi = 600.0f;
	/** Oyuncu bebegi hic gormese bile bu kadar sn (son fener kapmadan / oyun basindan) sonra pusu kurulur: uzaklasip geriye donunce bebek gelir. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Ayar") float OtomatikPusuSn = 35.0f;
	/** Geriye bakma esigi (nokta carpimi): bebegin ilk gorulduGu yone bu kadar donunce saldirir (0.55 ~ 57 derece). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Ayar") float GeriBakmaEsigi = 0.55f;
	/** Pusu bu sure icinde tetiklenmezse (sn) unutulur. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bebek|Ayar") float PusuZamanAsimiSn = 120.0f;

	UFUNCTION(BlueprintPure, Category = "Bebek") EBebekDurum DurumAl() const { return Durum; }

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION()
	void OnRep_Anim();

	/** Sunucunun sectigi animasyon (kopyalanir): herkes kendi makinesinde oynatir. */
	UPROPERTY(ReplicatedUsing = OnRep_Anim)
	uint8 AnimId = 0;
	UPROPERTY(ReplicatedUsing = OnRep_Anim)
	uint8 AnimSayac = 0;

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastSes(USoundBase* Ses, FVector Konum);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastKapiKapat(AActor* Kapi);

private:
	// --- durum makinesi ---
	void DurumDegistir(EBebekDurum Yeni, float SureSn);
	void SonrakiDurumSec();
	void BekleTick(float DT);
	void BakTick(float DT);
	void TakipTick(float DT);
	void ZiplaTick(float DT);
	void KacisTick(float DT);
	void DevirTick(float DT);
	void KapiTick(float DT);
	void KaybolTick();
	/** Fener acik bir oyuncu yakindaysa (ZiplamaMenzili) ve sure dolduysa saniyede ~FenerAtilmaOlasiligi sansla Zipla durumuna gecer. */
	bool FenerFirsatiniDene(float DT);

	// --- yardimcilar ---
	void OyuncularGuncelle();
	void GorulmeGuncelle();
	APawn* EnYakinOyuncu(float& OutMesafe) const;
	bool YolKur(const FVector& Hedef);
	/** Yolda ilerler; hedefe vardiysa true. Ziplama titresimi eklenir. */
	bool Ilerle(float DT, float Hiz);
	void YuzuDon(const FVector& Hedef, float DT, float Hiz);
	FVector NavmeshNokta(const FVector& Konum, float Ar = 250.0f) const;
	bool RastgeleKacisNoktasi(FVector& Out) const;
	AActor* DevrilirBul() const;
	AActor* KapiBul() const;
	APawn* FenerKurbaniSec() const;
	void FenerYarat(APawn* Mag, const FVector& El);
	FVector FirlatmaHedefiSec(APawn* Mag) const;
	void FenerFirlatBaslat();
	void KameraCek(APawn* Mag, const FVector& Hedef, float DT, float Hiz, float Titre);
	void ZiplaIptal(APawn* Mag);
	void AnimOyna(uint8 Id);
	void AnimUygula();
	void HareketAnimiGuncelle(float DT);
	FVector ElKonumu() const;
	/** Yuzun (kafanin) merkezi: kafa kemigi + yukari. Sicrayista bu nokta kameranin onune oturtulur. */
	FVector BasKonumu() const;
	/** Calinan feneri el kemiklerine oturtur: iki elle tutarken iki elin arasinda, sonra sag elin ayasinda (kemik yonune gore doner). */
	void FeneriElAyarla(float DT);
	FVector SonKonum = FVector::ZeroVector;
	float HareketHizi = 0.0f;
	UFenerPili* FeneriBul(const APawn* P) const;

	EBebekDurum Durum = EBebekDurum::Bekle;
	float DurumKalan = 5.0f;
	float Zaman = 0.0f;
	float SonFenerZamani = -1000.0f;
	float GorulmeKalan = 0.0f;
	float OyuncuKalan = 0.0f;
	bool bGoruluyor = false;
	bool bSaldiriKasti = false;      // (eski) kullanilmiyor
	bool bGorulduBirKez = false;     // oyuncu bebegi bir kez gordu: pusu kuruldu
	FVector PusuMerkezi = FVector::ZeroVector;   // bebegin ilk gorulduGu yer
	float GorulmeZamani = 0.0f;
	float ZeminZ = 0.0f;
	float HopFaz = 0.0f;

	TArray<TWeakObjectPtr<APawn>> Oyuncular;
	TArray<FVector> Yol;
	int32 YolIdx = 0;
	FVector SonHedef = FVector::ZeroVector;
	float YolYenile = 0.0f;

	// hedefler
	TWeakObjectPtr<AActor> HedefEsya;
	TWeakObjectPtr<APawn> Kurban;
	FVector KacisHedefi = FVector::ZeroVector;

	// zipla evreleri: 0 hazirlik, 1 sicrama, 2 inis
	int32 ZiplaFaz = 0;
	float ZiplaT = 0.0f;
	float IkiElAgirlik = 0.0f;          // 1: fener iki elin arasinda (cekisme), 0: sag elde
	FVector ZiplaBaslangic = FVector::ZeroVector;
	FVector ZiplaBitis = FVector::ZeroVector;
	FVector FirlatmaHedefi = FVector::ZeroVector;
	TWeakObjectPtr<class AFenerObjesi> TutulanFener;
	bool bFenerAlindi = false;

	// "Belir" sahnesi sonrasi: bebek karsida belirip kisa bakar, sonra bu duruma gecer (Kacis / Kaybol)
	bool bBakSonrasiVar = false;
	EBebekDurum BakSonrasi = EBebekDurum::Bekle;
};
