#include "MahzenFragman.h"

#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Engine/World.h"
#include "FenerPiliWidget.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"

#if !UE_BUILD_SHIPPING

namespace
{
	TAutoConsoleVariable<int32> CVarFragmanModu(
		TEXT("mahzen.FragmanModu"), 0,
		TEXT("1: fragman/ekran goruntusu modu (HUD gizli, sabit pozlama, titreme/sarsinti kapali, mikrofon/debug kapali). 0: normal. Yalniz non-shipping."));

	// Fragman moduna girerken yazılacak değerler (ad, değer). Yoksa (CVar bulunamazsa) atlanır.
	struct FFragmanAyar { const TCHAR* Ad; const TCHAR* Deger; };
	const FFragmanAyar FragmanAyarlari[] =
	{
		{ TEXT("mahzen.Pozlama"),            TEXT("1") },   // sabit (manual + bias)
		{ TEXT("mahzen.JsSarsintiCarpani"),  TEXT("0") },   // jumpscare kamera sarsintisi yok
		{ TEXT("mahzen.FenerPilTitreme"),    TEXT("0") },   // pil titremesi yok
		{ TEXT("mahzen.FenerKizTitreme"),    TEXT("0") },   // kiz yakinken fener titremesi yok
		{ TEXT("mahzen.MikAlgila"),          TEXT("0") },   // mikrofon dinlenmesin
		{ TEXT("mahzen.JumpscareDongu"),     TEXT("0") },   // test dongusu kapali
		{ TEXT("mahzen.DebugMetin"),         TEXT("0") },   // ekran debug yazilari kapali
	};

	bool FragmanHudParcasiMi(const UUserWidget* W)
	{
		return W && (W->IsA<UFenerPiliWidget>() || W->GetClass()->GetName().Contains(TEXT("EtkilesimIpucu")));
	}

	bool GFragmanAcik = false;
}

bool MahzenFragmanAktif()
{
	return GFragmanAcik;
}

bool UMahzenFragman::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* W = Cast<UWorld>(Outer);
	return W && W->IsGameWorld() && W->GetNetMode() != NM_DedicatedServer;
}

void UMahzenFragman::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	TickerTutamaci = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UMahzenFragman::Guncelle), 0.f);
}

void UMahzenFragman::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(TickerTutamaci);
	if (bAcik)
	{
		Kapat();
	}
	Super::Deinitialize();
}

void UMahzenFragman::Ac()
{
	bAcik = true;
	GFragmanAcik = true;
	EskiDegerler.Reset();
	for (const FFragmanAyar& A : FragmanAyarlari)
	{
		if (IConsoleVariable* CV = IConsoleManager::Get().FindConsoleVariable(A.Ad))
		{
			EskiDegerler.Add(A.Ad, CV->GetString());
			CV->Set(A.Deger, ECVF_SetByConsole);
		}
	}
	UE_LOG(LogTemp, Log, TEXT("Fragman: ACIK (%d CVar degistirildi)"), EskiDegerler.Num());
}

void UMahzenFragman::Kapat()
{
	for (const TPair<FString, FString>& K : EskiDegerler)
	{
		if (IConsoleVariable* CV = IConsoleManager::Get().FindConsoleVariable(*K.Key))
		{
			CV->Set(*K.Value, ECVF_SetByConsole);
		}
	}
	EskiDegerler.Reset();
	HudGeri();
	bAcik = false;
	GFragmanAcik = false;
	UE_LOG(LogTemp, Log, TEXT("Fragman: KAPALI (CVar'lar ve HUD geri yuklendi)"));
}

void UMahzenFragman::HudGeri()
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

void UMahzenFragman::HudTara()
{
	TArray<UUserWidget*> Hepsi;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(this, Hepsi, UUserWidget::StaticClass(), true);
	for (UUserWidget* W : Hepsi)
	{
		if (FragmanHudParcasiMi(W))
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

bool UMahzenFragman::Guncelle(float DeltaTime)
{
	const bool bIstenen = CVarFragmanModu.GetValueOnGameThread() > 0;
	if (bIstenen && !bAcik)
	{
		Ac();
	}
	else if (!bIstenen && bAcik)
	{
		Kapat();
	}
	if (!bAcik)
	{
		return true;
	}

	const double Simdi = FPlatformTime::Seconds();
	if (Simdi - SonTaramaZamani >= 0.25)
	{
		SonTaramaZamani = Simdi;
		HudTara();   // sonradan yaratılan HUD parçaları da gizlensin
	}
	else
	{
		// Etkileşim ipucu görünürlüğünü sürekli yeniden yazar: bilinenleri gizli tut.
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

#else   // Shipping: komut ve alt sistem yok

bool MahzenFragmanAktif()
{
	return false;
}

bool UMahzenFragman::ShouldCreateSubsystem(UObject* Outer) const { return false; }
void UMahzenFragman::Initialize(FSubsystemCollectionBase& Collection) { Super::Initialize(Collection); }
void UMahzenFragman::Deinitialize() { Super::Deinitialize(); }
bool UMahzenFragman::Guncelle(float DeltaTime) { return false; }
void UMahzenFragman::Ac() {}
void UMahzenFragman::Kapat() {}
void UMahzenFragman::HudTara() {}
void UMahzenFragman::HudGeri() {}

#endif
