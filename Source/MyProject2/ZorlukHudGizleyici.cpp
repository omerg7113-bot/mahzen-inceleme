#include "ZorlukHudGizleyici.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Engine/World.h"
#include "FenerPiliWidget.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "Blueprint/UserWidget.h"

namespace
{
	TAutoConsoleVariable<int32> CVarZorlukHudGizle(
		TEXT("mahzen.ZorlukHudGizle"), 1,
		TEXT("1: zorluk secim ekrani acikken oyun HUD'i (pil, 'Q Ac' ipucu) gizlenir, 0: gizlenmez."));

	// Zorluk ekrani widget sinifinin adi (/Game/blueprint/NewWidgetBlueprint).
	bool ZorlukEkraniMi(const UUserWidget* W)
	{
		return W && W->GetClass()->GetName().StartsWith(TEXT("NewWidgetBlueprint"));
	}

	bool HudParcasiMi(const UUserWidget* W)
	{
		return W && (W->IsA<UFenerPiliWidget>() || W->GetClass()->GetName().Contains(TEXT("EtkilesimIpucu")));
	}
}

bool UZorlukHudGizleyici::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* W = Cast<UWorld>(Outer);
	return W && W->IsGameWorld() && W->GetNetMode() != NM_DedicatedServer;
}

void UZorlukHudGizleyici::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	TickerTutamaci = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UZorlukHudGizleyici::Guncelle), 0.f);
}

void UZorlukHudGizleyici::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(TickerTutamaci);
	Geri();
	Super::Deinitialize();
}

void UZorlukHudGizleyici::Geri()
{
	for (const TPair<TWeakObjectPtr<UUserWidget>, ESlateVisibility>& Kayit : Gizlenen)
	{
		if (UUserWidget* W = Kayit.Key.Get())
		{
			W->SetVisibility(Kayit.Value);
		}
	}
	Gizlenen.Reset();
}

void UZorlukHudGizleyici::YasakliEkraniKaldir()
{
	TArray<UUserWidget*> Hepsi;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(this, Hepsi, UUserWidget::StaticClass(), true);
	bool bGorunurdu = false;
	for (UUserWidget* W : Hepsi)
	{
		if (ZorlukEkraniMi(W) && W->IsInViewport())
		{
			bGorunurdu |= W->IsVisible();
			W->RemoveFromParent();
		}
	}
	if (!bGorunurdu)
	{
		return;
	}
	// Ekranın Construct'ı dünyayı dondurup girdiyi UI'a vermişti: geri ver.
	UE_LOG(LogTemp, Warning, TEXT("ZorlukHud: zorluk secildikten sonra ekran yeniden cikti, sokuldu (zaman/girdi geri verildi)"));
	UGameplayStatics::SetGlobalTimeDilation(this, 1.0f);
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->bShowMouseCursor = false;
	}
}

void UZorlukHudGizleyici::Tara(bool& bZorlukEkraniVar)
{
	bZorlukEkraniVar = false;
	TArray<UUserWidget*> Hepsi;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(this, Hepsi, UUserWidget::StaticClass(), true);
	for (UUserWidget* W : Hepsi)
	{
		if (ZorlukEkraniMi(W) && W->IsInViewport() && W->IsVisible())   // seçimden sonra widget bazen kaldırılmadan Collapsed oluyor
		{
			bZorlukEkraniVar = true;
			break;
		}
	}
	if (!bZorlukEkraniVar)
	{
		return;
	}
	for (UUserWidget* W : Hepsi)
	{
		if (HudParcasiMi(W))
		{
			const TWeakObjectPtr<UUserWidget> Anahtar(W);
			if (!Gizlenen.Contains(Anahtar))
			{
				Gizlenen.Add(Anahtar, W->GetVisibility());   // gerçek (ilk) görünürlüğü sakla
			}
			W->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

bool UZorlukHudGizleyici::Guncelle(float DeltaTime)
{
	if (CVarZorlukHudGizle.GetValueOnGameThread() <= 0)
	{
		if (Gizlenen.Num() > 0)
		{
			Geri();
		}
		bEkranVardi = false;
		return true;
	}

	// Seçim tespiti (ekranın görünürlüğüne bağlı değil): ekran donuk dünyada görüldüyse ve zaman sonradan akmaya başladıysa zorluk seçilmiştir.
	const bool bDonuk = UGameplayStatics::GetGlobalTimeDilation(this) < 0.5f;
	if (bEkranVardi && bDonuk)
	{
		bGordu = true;
	}
	if (bGordu && !bDonuk && !bSecildi)
	{
		bSecildi = true;
		UE_LOG(LogTemp, Log, TEXT("ZorlukHud: zorluk secildi (zaman akti), ekran artik yasak"));
	}

	if (bSecildi)
	{
		YasakliEkraniKaldir();   // oyun akarken zorluk ekranı hiçbir sebeple geri gelemez (her kare)
	}

	const double Simdi = FPlatformTime::Seconds();   // gerçek zaman (dünya zamanı zorluk ekranında donuk)
	if (Simdi - SonTaramaZamani >= 0.25)
	{
		SonTaramaZamani = Simdi;
		bool bVar = false;
		Tara(bVar);
		if (bVar != bEkranVardi)
		{
			bEkranVardi = bVar;
			UE_LOG(LogTemp, Log, TEXT("ZorlukHud: zorluk ekrani %s, gizlenen HUD parcasi=%d"), bVar ? TEXT("ACIK") : TEXT("KAPANDI"), Gizlenen.Num());
			if (!bVar)
				{
					// Ekran kapanirken zaman akiyorsa oyuncu zorluk secmistir (bekleme sirasinda dilation ~1e-4).
					if (UGameplayStatics::GetGlobalTimeDilation(this) >= 0.5f)
					{
						bSecildi = true;
					}
					Geri();   // ekran kapandı: HUD eski görünürlüğüne döner
			}
		}
		return true;
	}

	// Ara karelerde: etkileşim ipucu kendi görünürlüğünü sürekli yeniden yazar, bilinenleri gizli tut.
	if (bEkranVardi)
	{
		for (TPair<TWeakObjectPtr<UUserWidget>, ESlateVisibility>& Kayit : Gizlenen)
		{
			if (UUserWidget* W = Kayit.Key.Get())
			{
				if (W->GetVisibility() != ESlateVisibility::Collapsed)
				{
					W->SetVisibility(ESlateVisibility::Collapsed);
				}
			}
		}
	}
	return true;
}
