#include "MahzenDemo.h"

#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GorevSistemi.h"
#include "HAL/IConsoleManager.h"
#include "TimerManager.h"

static TAutoConsoleVariable<int32> CVarMahzenDemo(
	TEXT("mahzen.Demo"), 0,
	TEXT("1: demo sürümü (yalnız anahtar-kasa-mühür; görev sistemi, görev nesneleri, sürprizler ve asansör kapalı, elektrik açık). 0: tam sürüm (varsayılan)."));

bool MahzenDemoAktif()
{
	return CVarMahzenDemo.GetValueOnAnyThread() > 0;
}

bool UMahzenDemoAltSistemi::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* W = Cast<UWorld>(Outer);
	return W && W->IsGameWorld() && MahzenDemoAktif();
}

void UMahzenDemoAltSistemi::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	// Diğer sistemler (ışık bütçesi, korku ışığı) ilk karelerde ışıkları kaydeder; biraz sonra açıp onların yönetimine bırakırız.
	InWorld.GetTimerManager().SetTimer(IsikTimer, FTimerDelegate::CreateUObject(this, &UMahzenDemoAltSistemi::IsiklariAc), 1.0f, false);
}

void UMahzenDemoAltSistemi::IsiklariAc()
{
	UWorld* W = GetWorld();
	if (!W)
	{
		return;
	}
	int32 Acilan = 0;
	for (TActorIterator<AActor> It(W); It; ++It)
	{
		// "DemoIsikDisi" etiketli ışıklar (kırmızı alarm lambaları: mod atmosferi yönetir) açılmaz.
		if (!GorevElektrikIsigiMi(*It) || It->ActorHasTag(TEXT("DemoIsikDisi")))
		{
			continue;
		}
		TArray<UPointLightComponent*> Isiklar;
		It->GetComponents<UPointLightComponent>(Isiklar);
		for (UPointLightComponent* C : Isiklar)
		{
			if (C && C->Intensity > 0.f && !C->IsA<USpotLightComponent>() && !C->IsVisible())
			{
				C->SetVisibility(true);
				++Acilan;
			}
		}
	}
	UE_LOG(LogTemp, Log, TEXT("MahzenDemo: elektrik acik basladi, %d isik acildi"), Acilan);
}
