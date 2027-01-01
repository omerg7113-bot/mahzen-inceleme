#include "DisGiris.h"

#include "AIController.h"
#include "BrainComponent.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "MahzenHarita.h"
#include "MyCharacter.h"

void UDisGiris::Tick(float Dt)
{
	Super::Tick(Dt);
	UWorld* W = GetWorld();
	if (Asama == 2 || !W || W->GetNetMode() == NM_Client) { return; }
	const UMahzenHaritaAltSistemi* H = W->GetSubsystem<UMahzenHaritaAltSistemi>();
	if (!H || !H->Hazir()) { return; }

	Sayac -= Dt;
	if (Sayac > 0.f) { return; }
	Sayac = 0.25f;

	int32 Avluda = 0, Iceride = 0;
	for (FConstPlayerControllerIterator It = W->GetPlayerControllerIterator(); It; ++It)
	{
		const APawn* P = It->Get() ? It->Get()->GetPawn() : nullptr;
		if (!P) { continue; }
		const int32 B = H->BolgeNo(P->GetActorLocation());
		if (B == INDEX_NONE) { continue; }
		(H->BolgeAdi(B).StartsWith(TEXT("Dış avlu")) ? Avluda : Iceride)++;
	}
	if (Avluda + Iceride == 0) { return; }

	if (Asama == 0)
	{
		Asama = Iceride > 0 ? 2 : 1;
		if (Asama == 1) { UE_LOG(LogTemp, Display, TEXT("DisGiris: oyuncu avluda, kiz bekliyor")); }
	}
	if (Asama != 1) { return; }

	IceriSure = Iceride > 0 ? IceriSure + 0.25f : 0.f;
	if (IceriSure > 1.f)
	{
		KiziDondur(false);
		Asama = 2;
		UE_LOG(LogTemp, Display, TEXT("DisGiris: iceri girildi, oyun basladi"));
		return;
	}
	KiziDondur(true);   // sonradan doğan kız da yakalansın
}

/** ADisMekanYonetici::KiziDondur ile aynı yöntem (ev bahçesinde sınandı). */
void UDisGiris::KiziDondur(bool bDondur)
{
	if (bDondur)
	{
		for (TActorIterator<AMyCharacter> It(GetWorld()); It; ++It)
		{
			ACharacter* C = *It;
			if (!Kizlar.ContainsByPredicate([C](const FKayit& K) { return K.Kiz.Get() == C; }))
			{
				FKayit K; K.Kiz = C; K.bGizliydi = C->IsHidden();
				Kizlar.Add(K);
			}
		}
	}
	for (const FKayit& K : Kizlar)
	{
		ACharacter* C = K.Kiz.Get();
		if (!C) { continue; }
		C->SetActorHiddenInGame(bDondur ? true : K.bGizliydi);
		C->SetActorEnableCollision(!bDondur);
		C->SetActorTickEnabled(!bDondur);
		C->CustomTimeDilation = bDondur ? 0.0001f : 1.f;
		if (UCharacterMovementComponent* M = C->GetCharacterMovement())
		{
			if (bDondur) { M->DisableMovement(); }
			else { M->SetMovementMode(MOVE_Walking); }
		}
		if (AAIController* AI = Cast<AAIController>(C->GetController()))
		{
			if (bDondur) { AI->StopMovement(); }
			if (UBrainComponent* B = AI->GetBrainComponent())
			{
				if (bDondur) { B->PauseLogic(TEXT("DisGiris")); }
				else { B->ResumeLogic(TEXT("DisGiris")); }
			}
			AI->SetActorTickEnabled(!bDondur);
		}
	}
	if (!bDondur) { Kizlar.Reset(); }
}
