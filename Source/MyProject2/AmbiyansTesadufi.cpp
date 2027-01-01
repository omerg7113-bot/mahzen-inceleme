#include "AmbiyansTesadufi.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "KizSesSistemi.h"
#include "MyCharacter.h"
#include "UObject/UnrealType.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

namespace
{
	TAutoConsoleVariable<int32> CVarAmbiyansTesadufi(
		TEXT("mahzen.AmbiyansTesadufi"), 1,
		TEXT("1: tesadufi tek seferlik ambiyans sesleri acik, 0: kapali."));
	TAutoConsoleVariable<float> CVarAmbiyansSeviye(
		TEXT("mahzen.AmbiyansSeviye"), 1.0f,
		TEXT("Tesadufi ambiyans seslerinin genel seviye carpani (0-1)."));
}

AAmbiyansTesadufi::AAmbiyansTesadufi()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;   // yalnız yerel ses; ağ trafiği yok
	SetReplicatingMovement(false);
	SetCanBeDamaged(false);
}

void AAmbiyansTesadufi::BeginPlay()
{
	Super::BeginPlay();
	const UWorld* W = GetWorld();
	if (!W || W->GetNetMode() == NM_DedicatedServer)
	{
		return;   // dedicated sunucuda ses yok
	}
	Zamanla();
}

void AAmbiyansTesadufi::EndPlay(const EEndPlayReason::Type Neden)
{
	GetWorldTimerManager().ClearTimer(Zamanlayici);
	Super::EndPlay(Neden);
}

void AAmbiyansTesadufi::Zamanla()
{
	const float En = FMath::Max(1.0f, MinAralik);
	const float Ek = FMath::Max(En, MaxAralik);
	GetWorldTimerManager().SetTimer(Zamanlayici, this, &AAmbiyansTesadufi::Tetiklendi, FMath::FRandRange(En, Ek), false);
}

void AAmbiyansTesadufi::Tetiklendi()
{
	if (CalmaIzniVar())
	{
		HemenCal();   // başarısız olsa da bir sonrakini zamanla
	}
	Zamanla();
}

bool AAmbiyansTesadufi::CalmaIzniVar() const
{
	const UWorld* W = GetWorld();
	APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
	const APawn* Oyuncu = PC ? PC->GetPawn() : nullptr;
	if (!Oyuncu)
	{
		return false;
	}
	const AMyCharacter* Kiz = nullptr;
	float EnYakin = TNumericLimits<float>::Max();
	for (TActorIterator<AMyCharacter> It(W); It; ++It)
	{
		const float D = FVector::DistSquared(It->GetActorLocation(), Oyuncu->GetActorLocation());
		if (D < EnYakin)
		{
			EnYakin = D;
			Kiz = *It;
		}
	}
	// 31.12: kızsız haritada (Mezbaha, Okul, Otel) hiç çalmıyordu; kızlıda da ses başına 2 dk'dan uzun sürüyordu. Damla gibi sık seslere dokunma.
	static TAutoConsoleVariable<float> CVarOlasilik(TEXT("mahzen.AmbiyansOlasilik"), 0.75f, TEXT("Seyrek ortam seslerinin calma olasiligi (0-1)."));
	const float Olasilik = MinAralik >= 15.f ? FMath::Max(TakipciOlasilik, CVarOlasilik.GetValueOnGameThread()) : TakipciOlasilik;
	if (!Kiz)
	{
		ModSeviyeCarpani = 1.0f;
		return FMath::FRand() < Olasilik;
	}
	FString Mod;
	if (const FStrProperty* P = FindFProperty<FStrProperty>(Kiz->GetClass(), TEXT("GuncelModAdi")))
	{
		Mod = P->GetPropertyValue_InContainer(Kiz);
	}
	if (Mod.Equals(TEXT("Hayalet"), ESearchCase::IgnoreCase))
	{
		// Hayalet: ambiyans seyrek ve kısık (08.11: eskiden hiç yoktu)
		ModSeviyeCarpani = 0.6f;
		return FMath::FRand() < Olasilik * 0.6f && !Kiz->JumpscareAktifMi();
	}
	ModSeviyeCarpani = 1.0f;
	if (Kiz->JumpscareAktifMi())
	{
		return false;
	}
	if (const UKizSesSistemi* KS = W->GetSubsystem<UKizSesSistemi>())
	{
		if (KS->KahkahaCaliyorMu())
		{
			return false;   // kahkaha sürerken üstüne ses binmesin
		}
	}
	if (FMath::Sqrt(EnYakin) < KizYakinSessizYaricap)
	{
		return false;   // kız yakınken sahne onun: ambiyans araya girmez
	}
	if (Mod.Equals(TEXT("Agresif"), ESearchCase::IgnoreCase))
	{
		return true;
	}
	return FMath::FRand() < Olasilik;   // Takipçi (ve bilinmeyen mod): kısmen
}

bool AAmbiyansTesadufi::KonumSec(const FVector& Merkez, FVector& Cikti) const
{
	const float En = FMath::Max(100.0f, MinMesafe);
	const float Ek = FMath::Max(En + 50.0f, MaxMesafe);
	UNavigationSystemV1* Nav = bNavmeshUzerinde ? FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()) : nullptr;

	for (int32 Deneme = 0; Deneme < 8; ++Deneme)
	{
		const float Aci = FMath::FRandRange(0.0f, 2.0f * PI);
		const float Mesafe = FMath::FRandRange(En, Ek);
		const FVector Aday = Merkez + FVector(FMath::Cos(Aci) * Mesafe, FMath::Sin(Aci) * Mesafe, 0.0f);
		if (Nav)
		{
			FNavLocation Proje;
			if (Nav->ProjectPointToNavigation(Aday, Proje, FVector(200.0f, 200.0f, 250.0f)))
			{
				if (FVector::Dist2D(Proje.Location, Merkez) >= En * 0.8f)   // oyuncunun yanına düşmesin
				{
					Cikti = Proje.Location + FVector(0.0f, 0.0f, 120.0f);   // göğüs/baş hizası
					return true;
				}
			}
		}
		else
		{
			Cikti = Aday;
			return true;
		}
	}
	return false;
}

bool AAmbiyansTesadufi::HemenCal()
{
	if (CVarAmbiyansTesadufi.GetValueOnGameThread() <= 0 || Sesler.Num() == 0)
	{
		return false;
	}
	UWorld* W = GetWorld();
	if (!W || W->GetNetMode() == NM_DedicatedServer)
	{
		return false;
	}
	APlayerController* PC = W->GetFirstPlayerController();
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (!Pawn)
	{
		return false;
	}

	// Geçerli sesler arasından art arda aynı olmayanı seç.
	TArray<int32> Gecerli;
	for (int32 I = 0; I < Sesler.Num(); ++I)
	{
		if (Sesler[I])
		{
			Gecerli.Add(I);
		}
	}
	if (Gecerli.Num() == 0)
	{
		return false;
	}
	int32 Sec = Gecerli[FMath::RandRange(0, Gecerli.Num() - 1)];
	if (Gecerli.Num() > 1 && Sec == SonSes)
	{
		Sec = Gecerli[(Gecerli.IndexOfByKey(Sec) + 1) % Gecerli.Num()];
	}

	FVector Konum;
	if (!KonumSec(Pawn->GetActorLocation(), Konum))
	{
		return false;
	}

	SonSes = Sec;
	const float Perde = FMath::FRandRange(FMath::Min(PerdeMin, PerdeMax), FMath::Max(PerdeMin, PerdeMax));
	const float Genel = FMath::Clamp(CVarAmbiyansSeviye.GetValueOnGameThread(), 0.0f, 1.0f);
	UGameplayStatics::PlaySoundAtLocation(this, Sesler[Sec], Konum, FRotator::ZeroRotator, Seviye * Genel * ModSeviyeCarpani, Perde, 0.0f, Sonum);
	if (bLogla)
	{
		UE_LOG(LogTemp, Display, TEXT("AmbiyansTesadufi: %s konum=(%.0f,%.0f,%.0f) mesafe=%.0f seviye=%.2f perde=%.2f"),
			*Sesler[Sec]->GetName(), Konum.X, Konum.Y, Konum.Z, FVector::Dist(Konum, Pawn->GetActorLocation()), Seviye * Genel, Perde);
	}
	return true;
}

#if !UE_BUILD_SHIPPING
// TEST KOMUTU: dünyadaki AAmbiyansTesadufi aktörlerinde hemen bir ses çalar (PIE'de). Yalnız non-shipping.
static FAutoConsoleCommandWithWorld GAmbiyansTetikleKomutu(
	TEXT("mahzen.AmbiyansTetikle"),
	TEXT("Tesadufi ambiyans aktorunde hemen bir ses calar (PIE'de)."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* W)
	{
		int32 Adet = 0;
		int32 Calan = 0;
		if (W)
		{
			for (TActorIterator<AAmbiyansTesadufi> It(W); It; ++It)
			{
				++Adet;
				if (It->HemenCal())
				{
					++Calan;
				}
			}
		}
		UE_LOG(LogTemp, Display, TEXT("mahzen.AmbiyansTetikle: %d aktor, %d ses calindi (aktor yoksa haritaya AmbiyansTesadufi yerlestir; ses yoksa 'Sesler' dizisini doldur)"), Adet, Calan);
	}));
#endif
