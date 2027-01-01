#include "KoridorHareketli.h"
#include "GameFramework/Pawn.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "CollisionQueryParams.h"

AKoridorHareketli::AKoridorHareketli()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.0f;
	Pivot = CreateDefaultSubobject<USceneComponent>(TEXT("Pivot"));
	RootComponent = Pivot;
	Pivot->SetMobility(EComponentMobility::Movable);
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Pivot);
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCollisionProfileName(TEXT("NoCollision"));
	Mesh->SetCanEverAffectNavigation(false);
}

void AKoridorHareketli::BeginPlay()
{
	Super::BeginPlay();
	BaslangicKonum = GetActorLocation();
	BaslangicDonus = GetActorQuat();
	if (Faz < 0.0f) Faz = FMath::FRandRange(0.0f, UE_TWO_PI);
	KontrolKalan = FMath::FRandRange(0.0f, 0.3f);
}

void AKoridorHareketli::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld* W = GetWorld();
	if (!W || !W->IsGameWorld()) return;
	Zaman = W->GetTimeSeconds();

	if (Tur == EKorHareketTuru::Sarkac || Tur == EKorHareketTuru::Salincak)
	{
		const float A = Zaman * Frekans * UE_TWO_PI + Faz;
		FRotator Ofs = FRotator::ZeroRotator;
		if (Tur == EKorHareketTuru::Sarkac)
		{
			Ofs.Pitch = FMath::Sin(A) * Genlik;
			Ofs.Roll = FMath::Sin(A * 0.71f + 1.3f) * Genlik * 0.45f;
		}
		else
		{
			Ofs.Pitch = FMath::Sin(A) * Genlik + FMath::Sin(A * 2.0f) * Genlik * 0.12f;
		}
		SetActorRotation(BaslangicDonus * Ofs.Quaternion());
		return;
	}

	// GozdenKacan: yalnizca yerel oyuncu bakmiyorken hareket eder
	APlayerController* PC = W->GetFirstPlayerController();
	if (!PC) return;
	FVector Kam; FRotator KamDon;
	PC->GetPlayerViewPoint(Kam, KamDon);
	const FVector Konum = GetActorLocation();
	const float Mesafe = FVector::Dist(Kam, Konum);

	KontrolKalan -= DeltaTime;
	if (KontrolKalan <= 0.0f)
	{
		KontrolKalan = 0.2f;
		bGoruluyor = false;
		if (Mesafe < MenzilMax * 1.3f)
		{
			const float Nokta = FVector::DotProduct(KamDon.Vector(), (Konum - Kam).GetSafeNormal());
			if (Nokta > GorusEsigi)
			{
				FHitResult Vur;
				FCollisionQueryParams P(SCENE_QUERY_STAT(KorHareketGorus), false, this);
				if (APawn* Pw = PC->GetPawn()) P.AddIgnoredActor(Pw);
				const bool bEngel = W->LineTraceSingleByChannel(Vur, Kam, Konum + FVector(0, 0, 40.0f), ECC_Visibility, P);
				bGoruluyor = !bEngel || Vur.GetActor() == this;
			}
		}
	}
	if (bGoruluyor) return;                                  // bakilirken donar

	if (Mesafe > MenzilMax)
	{
		// uzaktayken yavasca basladigi yere doner
		const FVector Hedef = FMath::VInterpConstantTo(Konum, BaslangicKonum, DeltaTime, KaymaHizi * 0.5f);
		SetActorLocation(Hedef);
		return;
	}
	// oyuncuya don (yalniz yaw)
	const FVector Yon = (Kam - Konum);
	const float HedefYaw = FMath::RadiansToDegrees(FMath::Atan2(Yon.Y, Yon.X));
	FRotator Don = GetActorRotation();
	Don.Yaw = FMath::FixedTurn(Don.Yaw, HedefYaw, DonmeHizi * DeltaTime);
	SetActorRotation(Don);
	// birkac cm yaklas
	if (Mesafe > MenzilMin)
	{
		const FVector Yeni = Konum + Yon.GetSafeNormal2D() * KaymaHizi * DeltaTime;
		// 31.12: oyuncu avludayken sandalye duvardan geçip dışarı çıkıyordu; önünde duvar varsa durur.
		FHitResult Duvar;
		FCollisionQueryParams DP(SCENE_QUERY_STAT(KorHareketDuvar), false, this);
		if (APawn* Pw = PC->GetPawn()) { DP.AddIgnoredActor(Pw); }
		const FVector Yuk(0, 0, 40.0f);
		const bool bDuvar = W->LineTraceSingleByChannel(Duvar, Konum + Yuk, Yeni + Yon.GetSafeNormal2D() * 40.0f + Yuk, ECC_Visibility, DP);
		if (!bDuvar && FVector::Dist2D(Yeni, BaslangicKonum) <= MaksKayma) SetActorLocation(Yeni);
	}
}
