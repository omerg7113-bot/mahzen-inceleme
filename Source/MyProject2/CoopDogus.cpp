#include "CoopDogus.h"

#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"

bool UCoopDogus::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UCoopDogus::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (InWorld.GetNetMode() != NM_ListenServer && InWorld.GetNetMode() != NM_DedicatedServer)
	{
		return;
	}
	Dene();
	if (Kalan > 0)
	{
		// Harita parçaları henüz yüklenmemiş olabilir.
		InWorld.GetTimerManager().SetTimer(Zamanlayici, FTimerDelegate::CreateUObject(this, &UCoopDogus::Dene), 0.5f, true);
	}
}

void UCoopDogus::Dene()
{
	UWorld* W = GetWorld();
	if (!W) { return; }

	const APlayerStart* Asil = nullptr;
	for (TActorIterator<APlayerStart> It(W); It; ++It)
	{
		if (!It->ActorHasTag(TEXT("CoopEk"))) { Asil = *It; break; }
	}
	if (Asil)
	{
		const UCapsuleComponent* AK = Asil->GetCapsuleComponent();
		const float R = FMath::Max(34.f, AK ? AK->GetScaledCapsuleRadius() : 0.f);
		const float H = FMath::Max(88.f, AK ? AK->GetScaledCapsuleHalfHeight() : 0.f);
		const FVector Merkez = Asil->GetActorLocation();
		const FCollisionShape Kapsul = FCollisionShape::MakeCapsule(R + 4.f, H);

		FCollisionQueryParams Q(SCENE_QUERY_STAT(CoopDogus), false);
		for (TActorIterator<APawn> It(W); It; ++It) { Q.AddIgnoredActor(*It); }
		FHitResult V;
		float TabanZ = Merkez.Z - H;
		if (W->LineTraceSingleByChannel(V, Merkez, Merkez - FVector(0, 0, 300), ECC_Pawn, Q)) { TabanZ = V.ImpactPoint.Z; }

		for (float Uzak = 120.f; Uzak <= 420.f && Kalan > 0; Uzak += 60.f)
		{
			for (int32 i = 0; i < 16 && Kalan > 0; ++i)
			{
				const FVector Yon = FRotator(0.f, i * 22.5f, 0.f).Vector();
				FVector P(Merkez.X + Yon.X * Uzak, Merkez.Y + Yon.Y * Uzak, Merkez.Z);
				bool bYakin = false;
				for (const FVector& Y : Yerler) { bYakin |= FVector::Dist2D(Y, P) < 110.f; }
				if (bYakin) { continue; }
				// Aynı düzlükte zemin olsun (merdiven boşluğu / çukur değil).
				if (!W->LineTraceSingleByChannel(V, P, P - FVector(0, 0, 300), ECC_Pawn, Q) || FMath::Abs(V.ImpactPoint.Z - TabanZ) > 12.f) { continue; }
				P.Z = V.ImpactPoint.Z + H + 3.f;
				// Arada duvar/kapı yok ve yer boş.
				const FVector Bas(Merkez.X, Merkez.Y, P.Z);
				if (W->SweepTestByChannel(Bas, P, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(20.f, H - 10.f), Q)) { continue; }
				if (W->OverlapBlockingTestByChannel(P, FQuat::Identity, ECC_Pawn, Kapsul, Q)) { continue; }

				FActorSpawnParameters S;
				S.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				if (APlayerStart* Ek = W->SpawnActor<APlayerStart>(APlayerStart::StaticClass(), P, Asil->GetActorRotation(), S))
				{
					Ek->Tags.Add(FName(TEXT("CoopEk")));
					Yerler.Add(P);
					--Kalan;
					UE_LOG(LogTemp, Log, TEXT("CoopDogus: ek dogus noktasi %s"), *P.ToCompactString());
				}
			}
		}
	}
	if (Kalan <= 0 || ++Deneme >= 20)
	{
		if (Kalan > 0) { UE_LOG(LogTemp, Warning, TEXT("CoopDogus: %d dogus noktasi icin yer bulunamadi"), Kalan); }
		W->GetTimerManager().ClearTimer(Zamanlayici);
	}
}
