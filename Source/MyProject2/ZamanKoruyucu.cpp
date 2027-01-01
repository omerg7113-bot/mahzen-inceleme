#include "ZamanKoruyucu.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "LobiDurumu.h"
#include "HAL/PlatformTime.h"

bool UZamanKoruyucu::ShouldCreateSubsystem(UObject* Outer) const
{
	// Ağ modu dünya kurulurken henüz belli olmayabilir (istemci): burada ayırma, Tick'te bak.
	const UWorld* W = Cast<UWorld>(Outer);
	return W && W->IsGameWorld();
}

TStatId UZamanKoruyucu::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UZamanKoruyucu, STATGROUP_Tickables);
}

void UZamanKoruyucu::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UWorld* W = GetWorld();
	if (!W || W->GetNetMode() == NM_Standalone)
	{
		return;   // tek oyunculu: envanter zamanı dondurabilir
	}

	const float Dilation = UGameplayStatics::GetGlobalTimeDilation(W);

	if (!bBasladi)
	{
		// Oyun sürerken katılan istemci donuk dönemi hiç görmez; bekçi hiç başlamıyor, ilk envanter açılışı oyunu donduruyordu.
		// Lobi "başladı" diyorsa (ya da lobisiz, kayıttan süren oyunda zaman 5 sn'dir normal akıyorsa) oyun başlamıştır.
		bool bLobiVar = false, bLobiBasladi = false;
		for (TActorIterator<ALobiDurumu> It(W); It; ++It)
		{
			bLobiVar = true;
			bLobiBasladi = It->OyunBasladiMi();
			break;
		}
		const double Simdi = FPlatformTime::Seconds();
		if (Dilation < 0.9f || W->GetNetMode() != NM_Client) { NormalBaslangic = Simdi; }
		const bool bIstemciHazir = !bLobiVar && Simdi - NormalBaslangic > 5.0;

		if (Dilation < 0.5f)
		{
			bDondu = true;
		}
		else if (Dilation >= 0.9f && (bLobiBasladi || bIstemciHazir))
		{
			bBasladi = true;
			UE_LOG(LogTemp, Log, TEXT("ZamanKoruyucu: oyun zaten suruyor, zaman artik yavaslatilamaz (cok oyunculu)"));
		}
		else if (bDondu && Dilation >= 0.9f)
		{
			bBasladi = true;
			UE_LOG(LogTemp, Log, TEXT("ZamanKoruyucu: oyun basladi, zaman artik yavaslatilamaz (cok oyunculu)"));
		}
		return;
	}

	if (Dilation < 0.99f)
	{
		UE_LOG(LogTemp, Log, TEXT("ZamanKoruyucu: zaman %.5f'e dusuruldu (envanter/not?), 1.0'a geri alindi"), Dilation);
		UGameplayStatics::SetGlobalTimeDilation(W, 1.0f);
	}
}
