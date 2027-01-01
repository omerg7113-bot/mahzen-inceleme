#include "Asansor.h"
#include "MahzenDemo.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "NavAreas/NavArea_Null.h"
#include "NavModifierComponent.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "ElBileseni.h"
#include "EtkilesimIpucuHUD.h"
#include "EtkilesimSunucu.h"
#include "GorevSistemi.h"
#include "MahzenAyar.h"
#include "OyunDurumu.h"

namespace
{
	// TEST: varsayılan 1 (görev şartı kaldırıldı). Yayında 0 yap: asansör "merdiven.tamam" bayrağına bağlanır.
	TAutoConsoleVariable<int32> CVarAsansorKilitsiz(TEXT("mahzen.AsansorKilitsiz"), 1,
		TEXT("1: asansör anahtarsız da çalışır (test), 0: çantada asansör anahtarı gerekir."));

	constexpr float KuleBoy = 529.f;   // zemin katın zemininden üst katın tavanına (886-351 = 535) biraz altı
	constexpr float KolMenzil = 260.f;

	// 30.11: odaya tam oturtma. Oda iç genişliği 224 cm (Y 3127..3351); kule dış yüzü duvara değsin diye direk merkezi 112 - 4.5 = 107.5 (eski 80).
	constexpr float KuleYari = 107.5f;    // kule direklerinin merkezi, yerel Y (±)
	constexpr float KabinYari = 97.5f;    // kabin direklerinin merkezi, yerel Y (±); kule iç yüzünden ~2.5 cm içeride (eski 70)
	constexpr float KanatGen = KuleYari - 2.f;   // kapı kanadı genişliği (eski 78 = 80 - 2)

	/** Oyuncu kabin katında, kapı çizgisinin üstünde mi (tam içeride de tam dışarıda da değil). */
	bool EsikteMi(const FTransform& Kok, const APawn* P, float KabinYuk)
	{
		const FVector Y = Kok.InverseTransformPosition(P->GetActorLocation());
		const float Ayak = Y.Z - P->GetSimpleCollisionHalfHeight();
		return FMath::Abs(Ayak - KabinYuk) < 60.f && FMath::Abs(Y.Y) < KuleYari && Y.X > 45.f && Y.X < 120.f;
	}

	/** Oyuncu tamamen kabinin içinde mi. */
	bool KabindeMi(const FTransform& Kok, const APawn* P, float KabinYuk)
	{
		const FVector Y = Kok.InverseTransformPosition(P->GetActorLocation());
		const float Ayak = Y.Z - P->GetSimpleCollisionHalfHeight();
		return FMath::Abs(Ayak - KabinYuk) < 60.f && FMath::Abs(Y.Y) < KabinYari && Y.X > -80.f && Y.X <= 45.f;
	}

	/** Birim küp (100 cm) örneği: merkez, boyut (cm), yön. */
	void Cubuk(UInstancedStaticMeshComponent* M, const FVector& Merkez, const FVector& Boyut, const FRotator& Yon = FRotator::ZeroRotator)
	{
		M->AddInstance(FTransform(Yon, Merkez, Boyut / 100.f), false);
	}

	/** Açılı çapraz: iki uç arasında uzun bir çubuk (verilen düzlemde). */
	void Capraz(UInstancedStaticMeshComponent* M, const FVector& A, const FVector& B, float Kalinlik)
	{
		const FVector Fark = B - A;
		const float Boy = Fark.Size();
		const FQuat Q = FQuat::FindBetweenNormals(FVector::XAxisVector, Fark.GetSafeNormal());
		M->AddInstance(FTransform(Q, (A + B) * 0.5f, FVector(Boy / 100.f, Kalinlik / 100.f, Kalinlik / 100.f)), false);
	}
}

AAsansor::AAsansor()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicatingMovement(false);
	SetNetUpdateFrequency(20.f);

	ConstructorHelpers::FObjectFinder<UStaticMesh> Kup(TEXT("/Engine/BasicShapes/Cube.Cube"));
	ConstructorHelpers::FObjectFinder<UStaticMesh> Silindir(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	ConstructorHelpers::FObjectFinder<UMaterialInterface> Demir(TEXT("/Game/GorevKit/MI_GK_Demir.MI_GK_Demir"));
	KupMesh = Kup.Object;
	SilindirMesh = Silindir.Object;
	DemirTaban = Demir.Object;

	Kok = CreateDefaultSubobject<USceneComponent>(TEXT("Kok"));
	SetRootComponent(Kok);
	KabinKok = CreateDefaultSubobject<USceneComponent>(TEXT("KabinKok"));
	KabinKok->SetupAttachment(Kok);

	auto ISMYap = [this](const TCHAR* Ad, USceneComponent* Ebeveyn) -> UInstancedStaticMeshComponent*
	{
		UInstancedStaticMeshComponent* M = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Ad);
		M->SetupAttachment(Ebeveyn);
		M->SetStaticMesh(KupMesh);
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetCanEverAffectNavigation(false);
		M->SetMobility(EComponentMobility::Movable);
		return M;
	};
	Kule = ISMYap(TEXT("Kule"), Kok);
	Kabin = ISMYap(TEXT("Kabin"), KabinKok);
	KabinPas = ISMYap(TEXT("KabinPas"), KabinKok);
	for (int32 i = 0; i < 4; ++i)
	{
		KanatISM[i] = ISMYap(*FString::Printf(TEXT("Kanat%d"), i), Kok);
		KanatCarpisma[i] = CreateDefaultSubobject<UBoxComponent>(*FString::Printf(TEXT("KanatCarpisma%d"), i));
		KanatCarpisma[i]->SetupAttachment(KanatISM[i]);
		KanatCarpisma[i]->SetCollisionProfileName(TEXT("BlockAllDynamic"));
		KanatCarpisma[i]->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
		KanatCarpisma[i]->SetCanEverAffectNavigation(false);
	}

	auto SilindirYap = [this](const TCHAR* Ad, USceneComponent* Ebeveyn) -> UStaticMeshComponent*
	{
		UStaticMeshComponent* M = CreateDefaultSubobject<UStaticMeshComponent>(Ad);
		M->SetupAttachment(Ebeveyn);
		M->SetStaticMesh(SilindirMesh);
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetCanEverAffectNavigation(false);
		M->SetMobility(EComponentMobility::Movable);
		return M;
	};
	Halat = SilindirYap(TEXT("Halat"), Kok);
	Makara = SilindirYap(TEXT("Makara"), Kok);
	for (int32 i = 0; i < 3; ++i)
	{
		KolSapi[i] = SilindirYap(*FString::Printf(TEXT("KolSapi%d"), i), i == 0 ? KabinKok : Kok);
		KolHedef[i] = CreateDefaultSubobject<UBoxComponent>(*FString::Printf(TEXT("KolHedef%d"), i));
		KolHedef[i]->SetupAttachment(i == 0 ? KabinKok : Kok);
		KolHedef[i]->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		KolHedef[i]->SetCollisionResponseToAllChannels(ECR_Ignore);
		KolHedef[i]->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		KolHedef[i]->SetCanEverAffectNavigation(false);
		KolHedef[i]->SetHiddenInGame(true);
	}

	// Kabin (hareketli) ve kule yüzleri: yalnız oyuncu/pawn engeli, ışın/navmesh etkilemez.
	auto EngelYap = [this](const TCHAR* Ad, USceneComponent* Ebeveyn, const FVector& Merkez, const FVector& Yaricap) -> UBoxComponent*
	{
		UBoxComponent* B = CreateDefaultSubobject<UBoxComponent>(Ad);
		B->SetupAttachment(Ebeveyn);
		B->SetRelativeLocation(Merkez);
		B->SetBoxExtent(Yaricap);
		B->SetCollisionProfileName(TEXT("BlockAllDynamic"));
		B->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
		B->SetCanEverAffectNavigation(false);
		Engeller.Add(B);
		return B;
	};
	EngelYap(TEXT("KabinTaban"), KabinKok, FVector(0, 0, -1), FVector(74, KabinYari + 4.f, 3));
	EngelYap(TEXT("KabinKuzey"), KabinKok, FVector(0, KabinYari + 2.f, 105), FVector(74, 3, 105));
	EngelYap(TEXT("KabinGuney"), KabinKok, FVector(0, -(KabinYari + 2.f), 105), FVector(74, 3, 105));
	EngelYap(TEXT("KabinBati"), KabinKok, FVector(-72, 0, 105), FVector(3, KabinYari + 4.f, 105));
	EngelYap(TEXT("KuleKuzey"), Kok, FVector(0, KuleYari + 2.f, KuleBoy * 0.5f), FVector(84, 3, KuleBoy * 0.5f));
	EngelYap(TEXT("KuleGuney"), Kok, FVector(0, -(KuleYari + 2.f), KuleBoy * 0.5f), FVector(84, 3, KuleBoy * 0.5f));
	EngelYap(TEXT("KuleBati"), Kok, FVector(-82, 0, KuleBoy * 0.5f), FVector(3, KuleYari + 4.f, KuleBoy * 0.5f));

	// Kız engeli: kule içi iki katta NavArea_Null (kapılar kapalı kalsa da açık olsa da kız asansöre giremez).
	for (int32 i = 0; i < 2; ++i)
	{
		KizEngeli[i] = CreateDefaultSubobject<UBoxComponent>(*FString::Printf(TEXT("KizEngeli%d"), i));
		KizEngeli[i]->SetupAttachment(Kok);
		KizEngeli[i]->SetBoxExtent(FVector(95, KuleYari + 15.f, 110));
		KizEngeli[i]->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		KizEngeli[i]->SetCollisionResponseToAllChannels(ECR_Ignore);
		KizEngeli[i]->SetCanEverAffectNavigation(true);
		KizEngeli[i]->SetHiddenInGame(true);
	}
	NavDegistirici = CreateDefaultSubobject<UNavModifierComponent>(TEXT("NavDegistirici"));
	NavDegistirici->SetAreaClass(UNavArea_Null::StaticClass());
}

void AAsansor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AAsansor, HedefKat);
	DOREPLIFETIME(AAsansor, KabinYuk);
	DOREPLIFETIME(AAsansor, bHareketli);
}

void AAsansor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Kur();
}

void AAsansor::BeginPlay()
{
	Super::BeginPlay();
	if (MahzenDemoAktif())
	{
		Destroy();   // demo yalnız 1. kat: asansör tam sürümde
		return;
	}
	GosterYuk = KabinYuk;
}

void AAsansor::EndPlay(const EEndPlayReason::Type Sebep)
{
	if (IpucuWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(IpucuWidget.ToSharedRef());
	}
	IpucuWidget.Reset();
	Super::EndPlay(Sebep);
}

void AAsansor::Kur()
{
	const float H = KuleBoy;
	const float K = KatFarki;
	for (UInstancedStaticMeshComponent* M : { Kule.Get(), Kabin.Get(), KabinPas.Get() })
	{
		M->ClearInstances();
	}
	for (int32 i = 0; i < 4; ++i) { KanatISM[i]->ClearInstances(); }

	// ---------------- Kule (sabit çelik kafes) ----------------
	// Dört köşe direği.
	for (int32 sx : { -1, 1 })
	{
		for (int32 sy : { -1, 1 })
		{
			Cubuk(Kule, FVector(sx * 80.f, sy * KuleYari, H * 0.5f), FVector(9.f, 9.f, H));
		}
	}
	// Kuzey/güney yüzleri (XZ düzlemi): yatay bağlar + çapraz.
	const int32 Panel = 9;
	for (int32 sy : { -1, 1 })
	{
		for (int32 i = 0; i <= Panel; ++i)
		{
			const float z = H * i / Panel;
			Cubuk(Kule, FVector(0.f, sy * KuleYari, z), FVector(160.f, 5.f, 5.f));
			if (i < Panel)
			{
				const float z2 = H * (i + 1) / Panel;
				const bool bYon = ((i + (sy > 0 ? 0 : 1)) % 2) == 0;
				Capraz(Kule, FVector(bYon ? -80.f : 80.f, sy * KuleYari, z), FVector(bYon ? 80.f : -80.f, sy * KuleYari, z2), 4.f);
			}
		}
	}
	// Batı yüzü (YZ düzlemi).
	for (int32 i = 0; i <= Panel; ++i)
	{
		const float z = H * i / Panel;
		Cubuk(Kule, FVector(-80.f, 0.f, z), FVector(5.f, 2.f * KuleYari, 5.f));
		if (i < Panel)
		{
			const float z2 = H * (i + 1) / Panel;
			const bool bYon = (i % 2) == 0;
			Capraz(Kule, FVector(-80.f, bYon ? -KuleYari : KuleYari, z), FVector(-80.f, bYon ? KuleYari : -KuleYari, z2), 4.f);
		}
	}
	// Doğu (kapı) yüzü: kapı üst bağları + aralarda dikey çubuklar.
	for (float z : { 208.f, 216.f, K - 4.f, K + 4.f, K + 208.f, K + 216.f, H - 3.f })
	{
		Cubuk(Kule, FVector(80.f, 0.f, z), FVector(5.f, 2.f * KuleYari, 5.f));
	}
	const float DikeyAralik = 22.f * KuleYari / 80.f;
	for (int32 i = -3; i <= 3; ++i)
	{
		Cubuk(Kule, FVector(80.f, i * DikeyAralik, (216.f + K - 4.f) * 0.5f), FVector(3.f, 3.f, K - 220.f));
		Cubuk(Kule, FVector(80.f, i * DikeyAralik, (K + 216.f + H) * 0.5f), FVector(3.f, 3.f, H - K - 216.f));
	}
	// Tepe: çaprazlanan iki kiriş + makara yuvası; taban çerçevesi.
	Cubuk(Kule, FVector(0.f, 0.f, H - 3.f), FVector(160.f, 6.f, 6.f));
	Cubuk(Kule, FVector(0.f, 0.f, H - 3.f), FVector(6.f, 2.f * KuleYari, 6.f));
	Cubuk(Kule, FVector(0.f, 0.f, 3.f), FVector(160.f, 5.f, 5.f));
	// Kapı yanı çağırma kolu levhaları (dışarıda, sağ direkte).
	Cubuk(Kule, FVector(87.f, KuleYari, 112.f), FVector(6.f, 16.f, 28.f));
	Cubuk(Kule, FVector(87.f, KuleYari, K + 112.f), FVector(6.f, 16.f, 28.f));

	// ---------------- Kabin (açık, hareketli) ----------------
	for (int32 sx : { -1, 1 })
	{
		for (int32 sy : { -1, 1 })
		{
			Cubuk(Kabin, FVector(sx * 70.f, sy * KabinYari, 109.f), FVector(6.f, 6.f, 218.f));
		}
	}
	const float KabinGen = 2.f * KabinYari + 8.f;   // kabin Y yönündeki kenar boyu (eski 148)
	for (float z : { 22.f, 100.f, 190.f, 216.f })
	{
		Cubuk(Kabin, FVector(0.f, KabinYari, z), FVector(148.f, 4.f, 4.f));
		Cubuk(Kabin, FVector(0.f, -KabinYari, z), FVector(148.f, 4.f, 4.f));
		Cubuk(Kabin, FVector(-70.f, 0.f, z), FVector(4.f, KabinGen, 4.f));
	}
	Cubuk(Kabin, FVector(70.f, 0.f, 216.f), FVector(4.f, KabinGen, 4.f));
	for (int32 i = -4; i <= 4; ++i)
	{
		const float p = i * 15.f;
		const float pY = p * KabinYari / 70.f;
		Cubuk(Kabin, FVector(p, KabinYari, 106.f), FVector(3.f, 3.f, 190.f));
		Cubuk(Kabin, FVector(p, -KabinYari, 106.f), FVector(3.f, 3.f, 190.f));
		Cubuk(Kabin, FVector(-70.f, pY, 106.f), FVector(3.f, 3.f, 190.f));
	}
	// Kabin içi kol kutusu (batı duvarında) + kol levhası.
	Cubuk(KabinPas, FVector(0.f, 0.f, -1.f), FVector(148.f, KabinGen, 5.f));          // taban saçı
	Cubuk(KabinPas, FVector(0.f, 0.f, 221.f), FVector(150.f, KabinGen + 2.f, 4.f));   // tavan saçı
	Cubuk(KabinPas, FVector(-62.f, 0.f, 118.f), FVector(14.f, 28.f, 44.f));        // kol kutusu

	// ---------------- Katlanır demir kapılar (4 kanat) ----------------
	// Kanat orijini: kapı düzleminde, ilgili direğin üstü; çubuklar merkeze doğru uzanır. Y ölçeği küçülünce kanat direğe katlanır.
	for (int32 i = 0; i < 4; ++i)
	{
		const int32 Kat = i / 2;
		const float s = (i % 2 == 0) ? 1.f : -1.f;   // 0: +Y direği, 1: -Y direği
		KanatISM[i]->SetRelativeLocation(FVector(84.f, s * KanatGen, Kat * K + 2.f));
		KanatCarpisma[i]->SetRelativeLocation(FVector(0.f, -s * KanatGen * 0.5f, 100.f));
		KanatCarpisma[i]->SetBoxExtent(FVector(4.f, KanatGen * 0.5f, 100.f));
		for (int32 b = 0; b < 8; ++b)
		{
			Cubuk(KanatISM[i], FVector(0.f, -s * (5.f + b * 13.f), 100.f), FVector(3.f, 3.f, 196.f));
		}
		for (float z : { 4.f, 100.f, 196.f })
		{
			Cubuk(KanatISM[i], FVector(0.f, -s * KanatGen * 0.5f, z), FVector(4.f, KanatGen, 4.f));
		}
		Capraz(KanatISM[i], FVector(0.f, -s * 2.f, 6.f), FVector(0.f, -s * (KanatGen - 2.f), 194.f), 3.f);
	}

	// ---------------- Kol hedefleri ve kız engelleri ----------------
	KolHedef[0]->SetRelativeLocation(FVector(-50.f, 0.f, 124.f));
	KolHedef[0]->SetBoxExtent(FVector(24.f, 26.f, 28.f));
	KolHedef[1]->SetRelativeLocation(FVector(96.f, KuleYari, 116.f));
	KolHedef[1]->SetBoxExtent(FVector(24.f, 22.f, 32.f));
	KolHedef[2]->SetRelativeLocation(FVector(96.f, KuleYari, K + 116.f));
	KolHedef[2]->SetBoxExtent(FVector(24.f, 22.f, 32.f));
	KizEngeli[0]->SetRelativeLocation(FVector(0.f, 0.f, 105.f));
	KizEngeli[1]->SetRelativeLocation(FVector(0.f, 0.f, K + 105.f));

	// Makara ve halat.
	Makara->SetRelativeLocation(FVector(0.f, 0.f, H - 16.f));
	Makara->SetRelativeRotation(FRotator(0.f, 0.f, 90.f));
	Makara->SetRelativeScale3D(FVector(0.36f, 0.36f, 0.12f));

	// ---------------- Malzemeler ----------------
	// Paslı doku: üç eksenli (dünya hizalı) AmbientCG Rust009; yoksa eski düz demir boyaya düşer.
	UMaterialInterface* PasDoku = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_Asansor_Pas.M_Asansor_Pas"));
	auto Boya = [this, PasDoku](UPrimitiveComponent* P, const FLinearColor& Renk, float Metal, float Boyut = 150.f, float Purus = 1.f)
	{
		UMaterialInterface* Taban = PasDoku ? PasDoku : DemirTaban.Get();
		if (!Taban || !P) { return; }
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Taban, this);
		M->SetVectorParameterValue(TEXT("Renk"), Renk);
		M->SetScalarParameterValue(TEXT("Purus"), PasDoku ? Purus : 0.88f);
		M->SetScalarParameterValue(TEXT("Metal"), Metal);
		M->SetScalarParameterValue(TEXT("Boyut"), Boyut);
		M->SetScalarParameterValue(TEXT("IsikGuc"), 0.f);
		const int32 N = P->GetNumMaterials();
		for (int32 i = 0; i < N; ++i) { P->SetMaterial(i, M); }
	};
	// Doku varsa değerler çarpan (beyaz = dokunun kendi rengi), yoksa eski mutlak renkler.
	const bool bD = PasDoku != nullptr;
	const FLinearColor Demir = bD ? FLinearColor(0.42f, 0.38f, 0.36f) : FLinearColor(0.05f, 0.045f, 0.042f);
	const FLinearColor Pas = bD ? FLinearColor(1.f, 0.82f, 0.68f) : FLinearColor(0.19f, 0.075f, 0.035f);
	Boya(Kule, Demir, 0.35f, 140.f, 1.0f);
	Boya(Kabin, Demir, 0.35f, 140.f, 1.0f);
	Boya(KabinPas, Pas, 0.15f, 90.f, 1.1f);      // taban/tavan saçı: iri pas lekeleri
	for (int32 i = 0; i < 4; ++i) { Boya(KanatISM[i], bD ? FLinearColor(0.75f, 0.58f, 0.45f) : FLinearColor(0.09f, 0.05f, 0.03f), 0.25f, 110.f, 1.f); }
	Boya(Halat, bD ? FLinearColor(0.35f, 0.28f, 0.22f) : FLinearColor(0.06f, 0.04f, 0.025f), 0.f, 60.f, 1.f);
	Boya(Makara, Pas, 0.3f, 60.f, 1.f);
	for (int32 i = 0; i < 3; ++i) { Boya(KolSapi[i], bD ? FLinearColor(0.7f, 0.66f, 0.62f) : FLinearColor(0.16f, 0.14f, 0.12f), 0.6f, 50.f, 0.8f); }
	GorunumuGuncelle(0.f);
}

int32 AAsansor::DurduguKat() const
{
	if (bHareketli) { return -1; }
	if (KabinYuk < 2.f) { return 0; }
	if (KabinYuk > KatFarki - 2.f) { return 1; }
	return -1;
}

bool AAsansor::KilitAcikMi() const
{
	if (CVarAsansorKilitsiz.GetValueOnGameThread() > 0) { return true; }
	const AGorevYoneticisi* G = AGorevYoneticisi::Bul(this);
	return G && G->EsyaVar(TEXT("asansor_anahtari"));
}

AAsansor* AAsansor::Bul(const UObject* DunyaBaglami)
{
	return Cast<AAsansor>(UGameplayStatics::GetActorOfClass(DunyaBaglami, AAsansor::StaticClass()));
}

void AAsansor::SunucuKullan(int32 KolNo)
{
	if (!HasAuthority() || bHareketli || !KilitAcikMi())
	{
		return;
	}
	const int32 Simdi = DurduguKat();
	if (Simdi < 0)
	{
		return;
	}
	int32 Hedef = Simdi;
	if (KolNo == 0)
	{
		Hedef = 1 - Simdi;
	}
	else if (KolNo == 1 || KolNo == 2)
	{
		const int32 Cagiran = KolNo - 1;
		if (Cagiran == Simdi) { return; }   // kabin zaten burada
		Hedef = Cagiran;
	}
	else
	{
		return;
	}
	// 22.12: kapi esiginde (yarisi iceride) biri varken kalkma: kabinden geride kalip kuyuya giriyordu.
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APawn* P = It->IsValid() ? (*It)->GetPawn() : nullptr;
		if (P && EsikteMi(GetActorTransform(), P, KabinYuk)) { return; }
	}
	HedefKat = static_cast<uint8>(Hedef);
	bHareketli = true;
	ForceNetUpdate();
}

void AAsansor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (HasAuthority())
	{
		if (bHareketli)
		{
			const float Hedef = HedefKat ? KatFarki : 0.f;
			// Yumuşak kalkış/duruş: iki ucun yakınında yavaşlar, ortada tam hıza çıkar (oyuncu yükselmeyi hisseder).
			const float UctanUzak = FMath::Min(KabinYuk, KatFarki - KabinYuk);
			const float Carpan = FMath::Clamp(UctanUzak / 70.f, 0.15f, 1.f);
			KabinYuk = FMath::FInterpConstantTo(KabinYuk, Hedef, DeltaSeconds, Hiz * Carpan);
			if (FMath::IsNearlyEqual(KabinYuk, Hedef, 0.05f))
			{
				KabinYuk = Hedef;
				bHareketli = false;
				ForceNetUpdate();
			}
		}
		GosterYuk = KabinYuk;

		// 22.12 emniyet: nasil olursa olsun kabinin altinda, kuyuda kalan oyuncu (iceriden cikis yok) kapinin onune alinir.
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			APawn* P = It->IsValid() ? (*It)->GetPawn() : nullptr;
			if (!P) { continue; }
			FVector Y = GetActorTransform().InverseTransformPosition(P->GetActorLocation());
			const float Yari = P->GetSimpleCollisionHalfHeight();
			const float Ayak = Y.Z - Yari;
			// Kabin o katta degilken kapanan kapinin icinde sikisan oyuncu: koridora (disariya) it.
			if (Y.X > 60.f && Y.X < 120.f && FMath::Abs(Y.Y) < KuleYari && FMath::Abs(Ayak - KabinYuk) > 60.f
				&& (FMath::Abs(Ayak) < 30.f || FMath::Abs(Ayak - KatFarki) < 30.f))
			{
				Y.X = 124.f;
				P->SetActorLocation(GetActorTransform().TransformPosition(Y), false, nullptr, ETeleportType::TeleportPhysics);
				continue;
			}
			if (Y.X < -80.f || Y.X > 82.f || FMath::Abs(Y.Y) > KuleYari || Ayak < -30.f || Ayak > KabinYuk - 60.f) { continue; }
			Y.X = 170.f;
			Y.Y = 0.f;
			Y.Z = (Ayak < KatFarki - 60.f ? 0.f : KatFarki) + Yari + 2.f;
			P->SetActorLocation(GetActorTransform().TransformPosition(Y), false, nullptr, ETeleportType::TeleportPhysics);
			UE_LOG(LogTemp, Log, TEXT("Asansor: kuyuda kalan oyuncu disari alindi"));
		}
	}
	else
	{
		GosterYuk = FMath::FInterpConstantTo(GosterYuk, KabinYuk, DeltaSeconds, Hiz * 1.5f);
	}

	GorunumuGuncelle(DeltaSeconds);
	IpucuGuncelle(DeltaSeconds);
}

void AAsansor::GorunumuGuncelle(float Dt)
{
	const float H = KuleBoy;
	KabinKok->SetRelativeLocation(FVector(0.f, 0.f, GosterYuk));

	// Halat: kabin tavanından kule tepesindeki makaraya.
	const float Alt = GosterYuk + 224.f;
	const float Ust = H - 18.f;
	const float Boy = FMath::Max(1.f, Ust - Alt);
	Halat->SetRelativeLocation(FVector(0.f, 0.f, (Alt + Ust) * 0.5f));
	Halat->SetRelativeScale3D(FVector(0.05f, 0.05f, Boy / 100.f));

	// Kapılar: yalnız kabin o katta durmuşken açılır; katlanır (Y ölçeği küçülür).
	const bool bDur = !bHareketli;
	const bool bAcik[2] = { bDur && GosterYuk < 2.f, bDur && GosterYuk > KatFarki - 2.f };
	for (int32 k = 0; k < 2; ++k)
	{
		KanatAcik[k] = FMath::FInterpConstantTo(KanatAcik[k], bAcik[k] ? 1.f : 0.f, Dt > 0.f ? Dt : 1.f, 0.8f);
		for (int32 i = 0; i < 2; ++i)
		{
			const int32 N = k * 2 + i;
			KanatISM[N]->SetRelativeScale3D(FVector(1.f, FMath::Lerp(1.f, 0.1f, KanatAcik[k]), 1.f));
			KanatCarpisma[N]->SetCollisionEnabled((bDur && KanatAcik[k] > 0.6f) ?ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
		}
	}

	// Kollar: tutamak çubuğu pivottan eğilir; hareket sırasında çekili görünür.
	static const FVector Pivot[3] = { FVector(-54.f, 0.f, 124.f), FVector(91.f, KuleYari, 118.f), FVector(91.f, KuleYari, 118.f) };
	for (int32 i = 0; i < 3; ++i)
	{
		const float Hedef = bHareketli ? 55.f : 15.f;
		KolAci[i] = FMath::FInterpTo(KolAci[i], Hedef, Dt > 0.f ? Dt : 1.f, 6.f);
		const float Yon = (i == 0) ? 1.f : 1.f;   // kollar kapı yönüne (+X) doğru eğilir
		const FVector D(FMath::Sin(FMath::DegreesToRadians(KolAci[i])) * Yon, 0.f, FMath::Cos(FMath::DegreesToRadians(KolAci[i])));
		const float Uzun = 30.f;
		FVector P = Pivot[i];
		if (i == 2) { P.Z += KatFarki; }
		KolSapi[i]->SetRelativeLocation(P + D * (Uzun * 0.5f));
		KolSapi[i]->SetRelativeRotation(FQuat::FindBetweenNormals(FVector::UpVector, D));
		KolSapi[i]->SetRelativeScale3D(FVector(0.04f, 0.04f, Uzun / 100.f));
	}
}

int32 AAsansor::KolTara(APlayerController* PC, APawn* Pawn, UPrimitiveComponent*& Bilesen) const
{
	Bilesen = nullptr;
	UWorld* W = GetWorld();
	if (!PC || !W) { return -1; }
	FVector Goz;
	FRotator Bakis;
	PC->GetPlayerViewPoint(Goz, Bakis);
	FCollisionQueryParams QP(SCENE_QUERY_STAT(AsansorKol), false, Pawn);
	FHitResult V;
	if (!W->LineTraceSingleByChannel(V, Goz, Goz + Bakis.Vector() * KolMenzil, ECC_Visibility, QP))
	{
		return -1;
	}
	for (int32 i = 0; i < 3; ++i)
	{
		if (V.GetComponent() == KolHedef[i])
		{
			Bilesen = KolHedef[i];
			return i;
		}
	}
	return -1;
}

void AAsansor::IpucuGuncelle(float Dt)
{
	UWorld* W = GetWorld();
	if (!W || W->GetNetMode() == NM_DedicatedServer || !GEngine || !GEngine->GameViewport)
	{
		return;
	}
	APlayerController* PC = UGameplayStatics::GetPlayerController(W, 0);
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	bool bHedef = false;
	FBox2D Kutu(ForceInit);
	bool bKutu = false;
	FString Eylem;
	float Mesafe = 0.f;
	if (Pawn && UOyunDurumu::Mod() == EOyunModu::Oynanis && FVector::DistSquared(Pawn->GetActorLocation(), GetActorLocation()) < FMath::Square(700.f))
	{
		UPrimitiveComponent* B = nullptr;
		const int32 No = KolTara(PC, Pawn, B);
		if (No >= 0 && B)
		{
			bHedef = true;
			bKutu = EtkilesimIpucuYardim::BilesenKutusu(PC, B, Kutu);
			Mesafe = static_cast<float>(FVector::Dist(Pawn->GetActorLocation(), B->GetComponentLocation()));
			if (!KilitAcikMi()) { Eylem = TEXT("Çalışmıyor"); }
			else if (No == 0) { Eylem = TEXT("Kolu çek"); }
			else { Eylem = (DurduguKat() == No - 1) ? TEXT("Asansör burada") : TEXT("Asansörü çağır"); }
		}
	}
	if (bHedef && !IpucuWidget.IsValid())
	{
		IpucuWidget = SNew(SEtkilesimIpucu);
		GEngine->GameViewport->AddViewportWidgetContent(IpucuWidget.ToSharedRef(), 70);
	}
	if (IpucuWidget.IsValid())
	{
		int32 VX = 0, VY = 0;
		if (PC) { PC->GetViewportSize(VX, VY); }
		IpucuWidget->Ayarla(bHedef, bKutu, Kutu, FVector2D(VX, VY), TEXT("Asansör"), Eylem, UMahzenAyar::TusHarfi(TEXT("NotKapi")), Dt, Mesafe);
		if (!bHedef && IpucuWidget->Sonmus())
		{
			GEngine->GameViewport->RemoveViewportWidgetContent(IpucuWidget.ToSharedRef());
			IpucuWidget.Reset();
		}
	}
}

bool AAsansor::YerelTusla(APawn* Pawn)
{
	if (!Pawn) { return false; }
	AAsansor* A = Bul(Pawn);
	APlayerController* PC = Cast<APlayerController>(Pawn->GetController());
	if (!A || !PC) { return false; }
	UPrimitiveComponent* B = nullptr;
	const int32 No = A->KolTara(PC, Pawn, B);
	if (No < 0 || !B) { return false; }
	if (!A->KilitAcikMi())
	{
		if (AGorevYoneticisi* G = AGorevYoneticisi::Bul(Pawn))
		{
			G->YerelMesaj(TEXT("Asansör çalışmıyor. Anahtarı gerekiyor: merdiven altındaki gizli kapağı aç."), false);
		}
		return true;
	}
	// 22.12: uygun konumda degilken kol calismaz, sebebi soylenir.
	const TCHAR* Uyari = nullptr;
	if (No == 0 && !KabindeMi(A->GetActorTransform(), Pawn, A->KabinYuk))
	{
		Uyari = TEXT("Kabinin içinde değilsin. Tamamen içeri geç.");
	}
	else
	{
		for (TActorIterator<APawn> It(A->GetWorld()); It; ++It)
		{
			if (It->IsPlayerControlled() && EsikteMi(A->GetActorTransform(), *It, A->KabinYuk))
			{
				Uyari = TEXT("Kapıda biri duruyor. İçeri ya da dışarı çekilin.");
			}
		}
	}
	if (Uyari)
	{
		if (AGorevYoneticisi* G = AGorevYoneticisi::Bul(Pawn)) { G->YerelMesaj(Uyari, false); }
		return true;
	}
	UElBileseni::ElUzat(Pawn, B->Bounds.GetBox(), EElPozu::Tut, 0.8f, B);
	if (UEtkilesimSunucu* ES = Pawn->FindComponentByClass<UEtkilesimSunucu>())
	{
		ES->AsansorKullan(A, No);
	}
	else if (A->HasAuthority())
	{
		A->SunucuKullan(No);
	}
	return true;
}

// Test: mahzen.asansor <ic|alt|ust|durum>
static FAutoConsoleCommandWithWorldAndArgs GKomutAsansor(TEXT("mahzen.asansor"),
	TEXT("mahzen.asansor <ic|alt|ust|durum>: asansör kolunu çalıştırır (sunucu/tek oyunculu). Kilit için mahzen.AsansorKilitsiz 1."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Arg, UWorld* W)
	{
		AAsansor* A = W ? AAsansor::Bul(W) : nullptr;
		if (!A) { UE_LOG(LogTemp, Warning, TEXT("mahzen.asansor: dünyada asansör yok")); return; }
		const FString K = Arg.Num() > 0 ? Arg[0].ToLower() : TEXT("durum");
		if (K == TEXT("ic")) { A->SunucuKullan(0); }
		else if (K == TEXT("alt")) { A->SunucuKullan(1); }
		else if (K == TEXT("ust")) { A->SunucuKullan(2); }
		UE_LOG(LogTemp, Display, TEXT("Asansor: kat=%d kilitAcik=%d konum=%s"), A->DurduguKat(), A->KilitAcikMi() ? 1 : 0, *A->GetActorLocation().ToString());
	}));
