#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "ElBileseni.generated.h"

class UCameraComponent;
class USpotLightComponent;
class UPointLightComponent;
class UStaticMeshComponent;

/** Ellerin parmak duruşu. */
UENUM()
enum class EElPozu : uint8
{
	Rahat,   // hafif kıvrık, dinlenme
	Fener,   // fener sapını kavramış
	Tut,     // kulp / kol / kadran kavrama
	Itme,    // açık avuç (kapı itme)
	Bas,     // işaret parmağı uzak, diğerleri kıvrık (düğme)
	Al       // eşya almak için yarı kapalı
};

/** Birinci şahıs kullanma animasyonları (KullanmaAnim.cpp). */
UENUM()
enum class EKullanma : uint8
{
	Yok,
	Panzehir,   // şırınga sol ön kola batırılır
	Gaz,        // tüp çakmağa bastırılır
	Pil,        // pil fenerin arkasına sürülür
	Yak,        // çakmak çakılır, alev lanete götürülür
	As,         // lanet askıya takılır
	Al,         // lanet askıdan alınır
	Kilit       // anahtar kilide girer, döner
};

/**
 * Oyuncunun gerçek eli/kolu: MetaHuman (MH_Kiz) gövdesinin yalnız kolları birinci şahıs kamerasına bağlanır.
 *
 *  - Animasyon blueprint'i YOK: kollar kodla çözülür (iki kemikli IK) ve parmaklar bükülür.
 *  - Sağ el feneri tutar (fener modelinin sapına kilitli; fenerin sarkma/sallanması ele de yansır).
 *  - Sol el boşta hafifçe sallanır; bir şeyle etkileşince nesneye uzanır, tutar/iter/basar, nesne hareket ederse onunla gider
 *    (çekmece açılırken el çekmeceyle gelir), sonra geri çekilir.
 *  - Yalnız YEREL oyuncuda oluşur (AGorevYoneticisi::Tick garantiler); başkaları görmez.
 *
 * Tuzak: Poseable mesh'in bileşen-uzayı dönüşümleri bir sonraki yenilemede güncellenir; bu yüzden kemik dönüşümleri kendi
 * ileri kinematiğimizle hesaplanıp YEREL dönüşümler olarak yazılır (UElPoseableMesh::YerelYaz).
 */
UCLASS()
class UElPoseableMesh : public UPoseableMeshComponent
{
	GENERATED_BODY()

public:
	void YerelYaz(int32 Idx, const FTransform& T)
	{
		if (BoneSpaceTransforms.IsValidIndex(Idx))
		{
			BoneSpaceTransforms[Idx] = T;
		}
	}
	void YerelSifirla() { MarkRefreshTransformDirty(); }
};

UCLASS()
class MYPROJECT2_API UElBileseni : public UActorComponent
{
	GENERATED_BODY()

public:
	UElBileseni();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Sebep) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction) override;

	/** Yerel oyuncunun pawn'ında yoksa kurar. Menü kipinde / sunucuda (başsız) kurmaz. */
	static UElBileseni* Garanti(APawn* Pawn);
	static UElBileseni* Bul(const APawn* Pawn);

	/** Fener ışığı şu an yanıyor mu (yerel). */
	static bool FenerAcik(const APawn* Pawn);

	/** Nişan alınan kutuya uzanır: hedef noktası bakış ışınının kutuyla kesiştiği yer. Takip: hareket eden bileşen (çekmece vb.). */
	static void ElUzat(APawn* Pawn, const FBox& Kutu, EElPozu Poz, float TutmaSn, USceneComponent* Takip = nullptr);

	/** Aynı, bir aktörün sınır kutusuna. */
	static void ElUzatAktor(APawn* Pawn, AActor* Aktor, EElPozu Poz, float TutmaSn, USceneComponent* Takip = nullptr);

	/**
	 * Kullanma animasyonunu başlatır; Etki temas anında bir kez çağrılır (hareket kesilirse hiç çağrılmaz).
	 * false: animasyon oynatılamadı (kapalı, el yok, başka hareket sürüyor) - çağıran etkiyi kendisi hemen uygular.
	 */
	static bool KullanmaBaslat(APawn* Pawn, EKullanma Tur, TFunction<void()> Etki, USceneComponent* Hedef = nullptr, const FVector& HedefYerel = FVector::ZeroVector);
	static bool KullanmaSuruyor(const APawn* Pawn);
	void KullanmaBitir();

	// ---- ayarlar (konsol: mahzen.el.*) ----
	float MeshOlcegi = 1.0f;
	float KolOlcekCarpani = 1.2f;                  // Remy: sol kol uzanma menzili için gövdeden bu kadar büyük (mahzen.el.kolcarpan)                       // MetaHuman kolları kısa; uzanma menzili için büyütülür
	FVector KameraGoreGeri = FVector(-4.f, 0.f, 0.f);
	/** Eller kapalı (kullanıcı isteği 19.11): kollar çizilmez, IK çalışmaz; fener ayarları (speküler) korunur. mahzen.el.goster 1 ile açılır. */
	bool bElGorunur = true;
	float DolguSiddeti = 0.5f;                     // ellere özel zayıf dolgu ışığı (candela)

	/** Ölçek / kayma değişince kameraya göre yerleşimi yeniden uygular. */
	void YerlesimiUygula();
	void DolguUygula();
	void FenerAyariUygula();
	float FenerSpekuler = 0.10f;                    // fener ışığının speküler (yansıma) ölçeği

	/** Sağ/sol elin son hesaplanan bilek-yerel dönüşümü (test: eller gerçekten hedefte mi). */
	bool ElDunyaKonumu(bool bSag, FVector& Bilek) const;
	bool HazirMi() const { return bHazir; }

private:
	struct FParmak
	{
		int32 Idx[4] = { INDEX_NONE, INDEX_NONE, INDEX_NONE, INDEX_NONE };   // metakarpal (yoksa NONE), 01, 02, 03
		FTransform RefYerel[4];
		FVector Eksen[4] = { FVector::RightVector, FVector::RightVector, FVector::RightVector, FVector::RightVector };
		int32 Tur = 0;          // 0 işaret, 1 orta, 2 yüzük, 3 serçe, 4 başparmak
		int32 Adet = 3;         // sürülen eklem sayısı (01..03)
	};

	struct FKol
	{
		bool bSag = true;
		int32 Clav = INDEX_NONE, Upper = INDEX_NONE, Lower = INDEX_NONE, Hand = INDEX_NONE;
		FTransform RefYerelUpper, RefYerelLower, RefYerelHand;
		FTransform RefClav;                 // klavikula bileşen dönüşümü (sabit)
		FQuat RefRotUpper = FQuat::Identity, RefRotLower = FQuat::Identity, RefRotHand = FQuat::Identity;
		FVector Omuz = FVector::ZeroVector, DirsekRef = FVector::ZeroVector, BilekRef = FVector::ZeroVector;
		float L1 = 1.f, L2 = 1.f;
		float IndexUzun = 16.f;   // bilekten işaret parmağı ucuna (mesh birimi)
		float OrtaTaban = 8.f;    // bilekten orta parmak tabanına (avuç uzunluğu)
		FVector Ileri0 = FVector::ForwardVector;   // referans elde bilekten parmaklara yön
		FVector Avuc0 = FVector::UpVector;          // referans avuç içi normali
		FVector Pole = FVector::DownVector;
		TArray<FParmak> Parmaklar;
		float Kivrim[5] = { 0.25f, 0.25f, 0.25f, 0.25f, 0.2f };   // anlık (yumuşatılmış)
		FVector HedefBilek = FVector::ZeroVector;                  // son hesaplanan (hata ayıklama)
		FVector Dirsek = FVector::ZeroVector;                      // son hesaplanan (bileşen uzayı)
		FVector TutamYerel = FVector::ZeroVector;                  // başparmak ile işaret ucunun ortası, el kemiği çerçevesinde
		FTransform HandComp = FTransform::Identity;
	};

	bool Kur();
	void KolKur(FKol& K, bool bSag);
	void KolCoz(FKol& K, const FVector& BilekComp, const FVector& IleriComp, const FVector& AvucComp, const float Hedef[5], float DeltaTime);
	static void PozuAl(EElPozu P, float Cikti[5]);

	// Dünya <-> mesh bileşen uzayı
	FVector DunyaKonumdan(const FVector& D) const;
	FVector DunyaYondenComp(const FVector& D) const;

	FVector KameraYerel(const FVector& K) const;   // kamera uzayı (X ileri, Y sağ, Z yukarı) -> dünya
	FVector KameraYon(const FVector& K) const;

	void FenerHedefi(FVector& Bilek, FVector& Ileri, FVector& Avuc) const;
	void SolHedef(float Zaman, FVector& Bilek, FVector& Ileri, FVector& Avuc, float Hedef[5]);

	// ---- kullanma animasyonu (KullanmaAnim.cpp) ----
	void KullanmaTick(float Dt);
	void PropKur(int32 I, const TCHAR* Yol);
	void AlevGoster(bool bAcik, const FVector& Uc);
	void KulSesCal(int32 Sira, const TCHAR* Ad, float Siddet, float Perde);
	void KulCoz(FKol& K, const FVector& Bilek, const FVector& F, const FVector& A, const float Kiv[5], float Dt);
	void KulKavra(FKol& K, const FVector& G, const FVector& Bas, const FVector& F0, double R, const float Kiv[5], float Dt);
	void KulTutam(FKol& K, const FVector& P, const FVector& F0, const FVector& Bas, float Dt);
	void SagKolGizle();
	EKullanma KulTur = EKullanma::Yok;
	float KulZaman = 0.f;
	int32 KulKare = 0;
	uint32 KulSes = 0;
	bool bKulEtki = false;
	TFunction<void()> KulEtki;
	TWeakObjectPtr<USceneComponent> KulHedef;
	FVector KulHedefYerel = FVector::ZeroVector;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Prop0;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Prop1;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Alev;
	UPROPERTY(Transient) TObjectPtr<UPointLightComponent> AlevIsigi;

	UPROPERTY(Transient) TObjectPtr<UElPoseableMesh> Mesh;
	UPROPERTY(Transient) TObjectPtr<UCameraComponent> Kamera;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Fener;
	UPROPERTY(Transient) TObjectPtr<USpotLightComponent> Isik;
	UPROPERTY(Transient) TObjectPtr<UPointLightComponent> DolguIsigi;

	FKol Sag, Sol;
	bool bHazir = false;
	bool bOnKosulVar = false;
	bool bMixamo = false;   // Remy (Mixamo adlı kemikler): yalnız sağ (fener) kol çizilir
	float Zaman = 0.f;
	float HareketOrani = 0.f;
	int32 KareSayaci = 0;

	// Etkileşim (sol el)
	enum class EFaz : uint8 { Yok, Uzan, Tut, Don };
	EFaz Faz = EFaz::Yok;
	float FazZamani = 0.f;
	float TutmaSuresi = 0.4f;
	EElPozu EtkPozu = EElPozu::Tut;
	FVector EtkHedefDunya = FVector::ZeroVector;
	FVector EtkNormal = FVector::BackwardVector;
	TWeakObjectPtr<USceneComponent> EtkTakip;
	FVector EtkTakipYerel = FVector::ZeroVector;
	float EtkAgirlik = 0.f;   // 0 boşta, 1 temas
	float EtkBoyut = 8.f;     // nesnenin en ince boyutu (cm): kavrama genişliği ve bilek geri çekilmesi
	FVector OmuzKayma = FVector::ZeroVector;   // menzil yetmeyince omuzlar hedefe doğru eğilir (dünya)
	FVector MeshBaz = FVector::ZeroVector;     // mesh'in kameraya göre taban konumu

	void EtkBaslat(const FVector& Hedef, const FVector& Normal, EElPozu Poz, float TutmaSn, USceneComponent* Takip);
};
