// Fragman modu: tek konsol komutuyla oyundaki tüm ekran yazılarını/HUD'u gizler (görev metni, pil, etkileşim ipuçları,
// debug yazıları). Fragman kaydı alırken kullanılır. Oyun görüntüsü (3B sahne) etkilenmez.
//
//   mahzen.Fragman 1   -> HUD gizli      mahzen.Fragman 0 -> HUD geri
//   mahzen.Fragman     -> durumu yazar

#include "CoreMinimal.h"
#include "HAL/IConsoleManager.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SViewport.h"
#include "Widgets/SWidget.h"
#include "Layout/Children.h"

DEFINE_LOG_CATEGORY_STATIC(LogMahzenFragman, Log, All);

namespace
{
	bool GFragmanAcik = false;
	EVisibility GOncekiGorunum = EVisibility::Visible;

	void FragmanUygula(bool bGizle)
	{
		GFragmanAcik = bGizle;
		if (!GEngine)
		{
			return;
		}
		// Ekrandaki debug yazıları (test mesajları, PrintString).
		GEngine->bEnableOnScreenDebugMessages = !bGizle;

		// Oyun katmanı: görünüm penceresinin içeriği (UMG + Slate HUD parçaları buradadır).
		UGameViewportClient* VP = GEngine->GameViewport;
		if (!VP)
		{
			UE_LOG(LogMahzenFragman, Warning, TEXT("GameViewport yok: once oyunu baslat."));
			return;
		}
		TSharedPtr<SViewport> Pencere = VP->GetGameViewportWidget();
		if (!Pencere.IsValid() || Pencere->GetChildren()->Num() < 1)
		{
			UE_LOG(LogMahzenFragman, Warning, TEXT("Viewport icerigi bulunamadi."));
			return;
		}
		TSharedRef<SWidget> Icerik = Pencere->GetChildren()->GetChildAt(0);
		if (bGizle && Icerik->GetVisibility() != EVisibility::Collapsed) { GOncekiGorunum = Icerik->GetVisibility(); }
		Icerik->SetVisibility(bGizle ? EVisibility::Collapsed : GOncekiGorunum);
		UE_LOG(LogMahzenFragman, Log, TEXT("Fragman modu %s (icerik: %s)"), bGizle ? TEXT("ACIK") : TEXT("KAPALI"), *Icerik->GetTypeAsString());
	}

	FAutoConsoleCommand CmdFragman(
		TEXT("mahzen.Fragman"),
		TEXT("Fragman modu: 1 = HUD ve ekran yazilari gizli, 0 = geri. Argumansiz: durum."),
		FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
		{
			if (Args.Num() == 0)
			{
				UE_LOG(LogMahzenFragman, Log, TEXT("Fragman modu: %s"), GFragmanAcik ? TEXT("ACIK") : TEXT("KAPALI"));
				return;
			}
			FragmanUygula(FCString::Atoi(*Args[0]) != 0);
		}));
}
