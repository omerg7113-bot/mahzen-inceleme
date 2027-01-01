#include "GirdiBekcisi.h"
#include "EnvanterEkrani.h"
#include "KasetIzleyici.h"
#include "LobiDurumu.h"
#include "MahzenArayuz.h"
#include "OyunDurumu.h"
#include "OyunSonu.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	constexpr float BekleSn = 1.5f;
}

bool UGirdiBekcisi::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* W = Cast<UWorld>(Outer);
	return W && W->IsGameWorld() && W->GetNetMode() != NM_DedicatedServer;
}

TStatId UGirdiBekcisi::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UGirdiBekcisi, STATGROUP_Tickables);
}

void UGirdiBekcisi::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UWorld* W = GetWorld();
	if (!W)
	{
		return;
	}

	const bool bArayuzBekleniyor =
		UOyunDurumu::Mod() != EOyunModu::Oynanis
		|| W->IsPaused()
		|| UGameplayStatics::GetGlobalTimeDilation(W) < 0.5f   // envanter / not / zorluk ekranı
		|| UMahzenArayuz::DuraklatmaAcikMi()
		|| UOyunSonu::Aktif()
		|| KasetAcikMi()
		|| UEnvanterEkrani::Aktif()   // envanterde fare kullanılır (co-op'ta zaman akar)
		|| ALobiDurumu::EkranAcikMi();

	APlayerController* PC = W->GetFirstPlayerController();
	if (bArayuzBekleniyor || !PC || !PC->IsLocalController() || !PC->bShowMouseCursor)
	{
		ImlecSuresi = 0.f;
		return;
	}

	ImlecSuresi += DeltaTime;
	if (ImlecSuresi >= BekleSn)
	{
		ImlecSuresi = 0.f;
		PC->bShowMouseCursor = false;
		PC->SetInputMode(FInputModeGameOnly());
		UE_LOG(LogTemp, Log, TEXT("GirdiBekcisi: oyun akarken imlec takili kalmisti, girdi oyuna geri verildi"));
	}
}
