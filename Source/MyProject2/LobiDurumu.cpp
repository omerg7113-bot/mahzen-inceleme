#include "LobiDurumu.h"
#include "MahzenOturum.h"
#include "OyunDurumu.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/BorderSlot.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Containers/Ticker.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Styling/CoreStyle.h"

namespace
{
	const FLinearColor Altin(1.f, 0.82f, 0.35f, 1.f);
	const FLinearColor Soluk(0.75f, 0.72f, 0.66f, 1.f);

	UTextBlock* YaziKur(UWidgetTree* Agac, int32 Boyut, const FLinearColor& Renk)
	{
		UTextBlock* Y = Agac->ConstructWidget<UTextBlock>();
		Y->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), Boyut));
		Y->SetColorAndOpacity(FSlateColor(Renk));
		Y->SetJustification(ETextJustify::Center);
		return Y;
	}

	void LobiEkle(UVerticalBox* Kutu, UWidget* Cocuk, float Ust)
	{
		if (UVerticalBoxSlot* S = Cast<UVerticalBoxSlot>(Kutu->AddChild(Cocuk)))
		{
			S->SetHorizontalAlignment(HAlign_Fill);
			S->SetPadding(FMargin(0.f, Ust, 0.f, 0.f));
		}
	}

	/** Dünya zamanı zorluk ekranında donduğu için gerçek zamanlı tikleyici kullanılır. */
	constexpr float LobiTikAraligi = 0.2f;

	bool GEkranAcik = false;
}

bool ALobiDurumu::EkranAcikMi()
{
	return GEkranAcik;
}

// ─── ÖN SALON AKTÖRÜ ────────────────────────────────────────────────────────

ALobiDurumu::ALobiDurumu()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(5.f);
	PrimaryActorTick.bCanEverTick = false;
}

void ALobiDurumu::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALobiDurumu, Faz);
}

void ALobiDurumu::Baslat(UWorld* Dunya)
{
	if (!Dunya || !Dunya->IsGameWorld() || Dunya->GetNetMode() != NM_ListenServer)
	{
		return;
	}
	// Yalnız yeni co-op oyun: kayıttan devam ya da menü kipinde ön salon yok.
	if (UOyunDurumu::Mod() != EOyunModu::Oynanis || UOyunDurumu::BeklemedeMi())
	{
		return;
	}
	for (TActorIterator<ALobiDurumu> It(Dunya); It; ++It)
	{
		return;   // zaten var
	}
	FActorSpawnParameters Par;
	Par.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Dunya->SpawnActor<ALobiDurumu>(FVector::ZeroVector, FRotator::ZeroRotator, Par);
}

void ALobiDurumu::BeginPlay()
{
	Super::BeginPlay();

	// Steam odası, host'un haritası YÜKLENDİKTEN sonra kurulur. Eskiden menüde kuruluyordu; harita
	// yüklenirken (düşük donanımda yarım dakika) gelen arkadaşın bağlantısı düşüyordu.
	if (HasAuthority())
	{
		if (UMahzenOturum* Oturum = UMahzenOturum::Al(this))
		{
			if (Oturum->OdaKodu().IsEmpty() && !Oturum->KurulumBekliyor())
			{
				Oturum->OturumKur([](bool) {});
			}
		}
	}
	TikTutamaci = FTSTicker::GetCoreTicker().AddTicker(
		FTickerDelegate::CreateUObject(this, &ALobiDurumu::Tikla), LobiTikAraligi);
}

void ALobiDurumu::EndPlay(const EEndPlayReason::Type Neden)
{
	FTSTicker::GetCoreTicker().RemoveTicker(TikTutamaci);
	if (Neden == EEndPlayReason::Destroyed)
	{
		EkraniKapat();   // dünya kapanırken girdi kipine dokunma
	}
	else if (Ekran)
	{
		Ekran->RemoveFromParent();
		Ekran = nullptr;
	}
	Super::EndPlay(Neden);
}

void ALobiDurumu::TamamBasildi()
{
	if (!HasAuthority() || Faz != ELobiFaz::Bekleme)
	{
		return;
	}
	Faz = ELobiFaz::ZorlukSeciliyor;
	ForceNetUpdate();
	EkraniKapat();   // altta bekleyen zorluk ekranı ortaya çıkar
}

bool ALobiDurumu::Tikla(float DeltaTime)
{
	UWorld* W = GetWorld();
	if (!W || !IsValid(this))
	{
		return false;
	}

	// Sunucu: zorluk düğmesi dünyayı tekrar akıttığı an oyun başlamış sayılır.
	if (HasAuthority() && Faz == ELobiFaz::ZorlukSeciliyor
		&& UGameplayStatics::GetGlobalTimeDilation(W) > 0.5f)
	{
		Faz = ELobiFaz::Basladi;
		ForceNetUpdate();
	}

	if (Faz == ELobiFaz::Basladi)
	{
		EkraniKapat();
		return false;   // iş bitti
	}

	// Host: yalnız TAMAM'a kadar gösterilir. Diğerleri: oyun başlayana kadar.
	const bool bGosterilmeli = HasAuthority() ? (Faz == ELobiFaz::Bekleme) : true;
	if (!bGosterilmeli)
	{
		EkraniKapat();
		return true;
	}

	if (!Ekran)
	{
		EkraniKur();
	}
	if (Ekran)
	{
		const AGameStateBase* GS = W->GetGameState();
		const int32 Toplam = GS ? GS->PlayerArray.Num() : 1;
		FString Kod;
		bool bKuruluyor = false;
		if (HasAuthority())
		{
			if (const UMahzenOturum* Oturum = UMahzenOturum::Al(this))
			{
				Kod = Oturum->OdaKodu();
				bKuruluyor = Oturum->KurulumBekliyor();
			}
		}
		Ekran->Guncelle(Faz, Kod, Toplam, bKuruluyor);
	}
	return true;
}

void ALobiDurumu::EkraniKur()
{
	UWorld* W = GetWorld();
	APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
	if (!PC || !PC->IsLocalController())
	{
		return;
	}
	Ekran = CreateWidget<ULobiWidget>(PC);
	if (!Ekran)
	{
		return;
	}
	Ekran->bHost = HasAuthority();
	Ekran->Sahip = this;
	Ekran->AddToViewport(100);   // zorluk ekranının (z=0) üstünde
	GEkranAcik = true;

	PC->bShowMouseCursor = true;
	if (!HasAuthority())
	{
		// Katılan oyuncu bu sırada yürüyüp dünyayla oynamasın.
		FInputModeUIOnly Mod;
		Mod.SetWidgetToFocus(Ekran->TakeWidget());
		PC->SetInputMode(Mod);
		bYerelGirdiDegisti = true;
	}
}

void ALobiDurumu::EkraniKapat()
{
	GEkranAcik = false;
	if (Ekran)
	{
		Ekran->RemoveFromParent();
		Ekran = nullptr;
	}
	if (bYerelGirdiDegisti)
	{
		bYerelGirdiDegisti = false;
		UWorld* W = GetWorld();
		if (APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr)
		{
			PC->SetInputMode(FInputModeGameOnly());
			PC->bShowMouseCursor = false;
		}
	}
}

// ─── ÖN SALON EKRANI ────────────────────────────────────────────────────────

TSharedRef<SWidget> ULobiWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UBorder* Karartma = WidgetTree->ConstructWidget<UBorder>();
		Karartma->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.93f));
		WidgetTree->RootWidget = Karartma;

		UBorder* Kart = WidgetTree->ConstructWidget<UBorder>();
		Kart->SetBrushColor(FLinearColor(0.10f, 0.085f, 0.07f, 1.f));
		Kart->SetPadding(FMargin(90.f, 54.f));
		if (UBorderSlot* S = Cast<UBorderSlot>(Karartma->AddChild(Kart)))
		{
			S->SetHorizontalAlignment(HAlign_Center);
			S->SetVerticalAlignment(VAlign_Center);
		}

		UVerticalBox* Dikey = WidgetTree->ConstructWidget<UVerticalBox>();
		Kart->AddChild(Dikey);

		Baslik = YaziKur(WidgetTree, 44, FLinearColor::White);
		LobiEkle(Dikey, Baslik, 0.f);

		KodYazi = YaziKur(WidgetTree, 96, Altin);
		LobiEkle(Dikey, KodYazi, 22.f);

		Ipucu = YaziKur(WidgetTree, 22, Soluk);
		LobiEkle(Dikey, Ipucu, 14.f);

		Sayi = YaziKur(WidgetTree, 32, FLinearColor::White);
		LobiEkle(Dikey, Sayi, 34.f);

		BtnTamam = WidgetTree->ConstructWidget<UButton>();
		BtnTamam->SetBackgroundColor(FLinearColor(0.45f, 0.10f, 0.08f, 1.f));
		UTextBlock* TamamYazi = YaziKur(WidgetTree, 34, FLinearColor::White);
		TamamYazi->SetText(FText::FromString(TEXT("TAMAM")));
		BtnTamam->AddChild(TamamYazi);
		BtnTamam->OnClicked.AddDynamic(this, &ULobiWidget::TamamTikla);
		LobiEkle(Dikey, BtnTamam, 34.f);
		if (!bHost)
		{
			BtnTamam->SetVisibility(ESlateVisibility::Collapsed);
			KodYazi->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
	return Super::RebuildWidget();
}

void ULobiWidget::Guncelle(ELobiFaz Faz, const FString& Kod, int32 ToplamOyuncu, bool bKuruluyor)
{
	if (!Baslik || !KodYazi || !Ipucu || !Sayi)
	{
		return;
	}

	if (bHost)
	{
		Baslik->SetText(FText::FromString(TEXT("ODA KODUN")));
		KodYazi->SetText(FText::FromString(Kod.IsEmpty() ? FString(bKuruluyor ? TEXT("...") : TEXT("YOK")) : Kod));
		Ipucu->SetText(FText::FromString(!Kod.IsEmpty()
			? TEXT("Arkadaşların ana menüden ODAYA KATIL'a basıp bu kodu yazsın.")
			: (bKuruluyor ? TEXT("Oda kuruluyor, kod birazdan çıkacak...")
			              : TEXT("Steam bağlantısı kurulamadı, arkadaşların bu odaya katılamaz."))));

		const int32 Katilan = FMath::Max(0, ToplamOyuncu - 1);
		Sayi->SetText(FText::FromString(Katilan == 0
			? FString(TEXT("Henüz kimse katılmadı"))
			: FString::Printf(TEXT("%d kişi katıldı"), Katilan)));
		return;
	}

	// Katılan oyuncu
	if (Faz == ELobiFaz::ZorlukSeciliyor)
	{
		Baslik->SetText(FText::FromString(TEXT("HOST MODU SEÇİYOR")));
		Ipucu->SetText(FText::FromString(TEXT("Mod seçilince oyun başlayacak.")));
	}
	else
	{
		Baslik->SetText(FText::FromString(TEXT("ODAYA KATILDIN")));
		Ipucu->SetText(FText::FromString(TEXT("Host'un oyunu başlatması bekleniyor.")));
	}
	Sayi->SetText(FText::FromString(FString::Printf(TEXT("Odada %d kişi var"), FMath::Max(1, ToplamOyuncu))));
}

void ULobiWidget::TamamTikla()
{
	if (ALobiDurumu* A = Sahip.Get())
	{
		A->TamamBasildi();
	}
}
