#include "LambaSalinimi.h"
#include "Components/LightComponent.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"

ALambaSalinimi::ALambaSalinimi()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Kok"));
}

void ALambaSalinimi::BeginPlay()
{
	Super::BeginPlay();
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		TArray<ULightComponent*> Bilesenler;
		It->GetComponents<ULightComponent>(Bilesenler);
		for (ULightComponent* L : Bilesenler)
		{
			if (!L || L->Mobility == EComponentMobility::Static) continue;
			if (bSadeceGolgeAtanlar && !L->CastShadows) continue;
			// Sabit mobility ise yalnizca hareketli yapilabilirse sallanir; fener (karakter) haric.
			if (It->IsA<APawn>()) continue;
			FSalinen S;
			S.Isik = L;
			S.Baslangic = L->GetRelativeLocation();
			S.Faz = FMath::FRandRange(0.0f, UE_TWO_PI);
			S.Hiz = FMath::FRandRange(0.75f, 1.35f);
			S.Yon = FMath::FRandRange(0.0f, UE_TWO_PI);
			Isiklar.Add(S);
		}
	}
}

void ALambaSalinimi::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Zaman += DeltaTime;
	for (FSalinen& S : Isiklar)
	{
		ULightComponent* L = S.Isik.Get();
		if (!L) continue;
		const float A = Zaman * Frekans * S.Hiz * UE_TWO_PI + S.Faz;
		const float D = FMath::Sin(A) * Genlik;
		const float D2 = FMath::Sin(A * 0.63f + 1.7f) * Genlik * 0.5f;
		const FVector Ofset(FMath::Cos(S.Yon) * D + FMath::Sin(S.Yon) * D2, FMath::Sin(S.Yon) * D - FMath::Cos(S.Yon) * D2, 0.0f);
		L->SetRelativeLocation(S.Baslangic + Ofset);
	}
}

