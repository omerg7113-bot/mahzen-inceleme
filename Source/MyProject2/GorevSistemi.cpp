#include "GorevSistemi.h"
#include "AudioFunctionLibrary.h"
#include "UyariTekil.h"
#include "AktorEtiket.h"
#include "EnvanterEkrani.h"
#include "MahzenDemo.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Brushes/SlateImageBrush.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "KameraHissi.h"
#include "ElBileseni.h"
#include "FenerPili.h"
#include "MhBeden.h"
#include "EtkilesimIpucuHUD.h"
#include "EtkilesimSunucu.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Math/RandomStream.h"
#include "Net/UnrealNetwork.h"
#include "MahzenAyar.h"
#include "MahzenHarita.h"
#include "OyunDurumu.h"
#include "Sound/SoundBase.h"
#include "Styling/CoreStyle.h"
#include "UObject/ConstructorHelpers.h"
#include "Components/LightComponent.h"
#include "Engine/PointLight.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Rendering/DrawElements.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/Layout/SBackgroundBlur.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SCompoundWidget.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/IInputProcessor.h"
#include "Input/Reply.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

DEFINE_LOG_CATEGORY_STATIC(LogGorev, Log, All);

// ============================================================================================
// Şifre paneli (Kilit türü): rakamlar klavyeden yazılır, Enter onaylar, Esc kapatır.
// ============================================================================================

class SGorevKilidi : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SGorevKilidi) {}
		SLATE_ARGUMENT(FString, Baslik)
		SLATE_ARGUMENT(int32, Uzunluk)
		SLATE_ARGUMENT(TFunction<void(const FString&)>, Gonder)
		SLATE_ARGUMENT(TFunction<void()>, Kapat)
		SLATE_ARGUMENT(TFunction<void()>, Bip)
	SLATE_END_ARGS()

	void Construct(const FArguments& A)
	{
		Uzunluk = FMath::Max(1, A._Uzunluk);
		Gonder = A._Gonder;
		Kapat = A._Kapat;
		Bip = A._Bip;
		const FSlateFontInfo Buyuk = FCoreStyle::GetDefaultFontStyle("Bold", 54);
		const FSlateFontInfo Orta = FCoreStyle::GetDefaultFontStyle("Bold", 24);
		const FSlateFontInfo Kucuk = FCoreStyle::GetDefaultFontStyle("Regular", 18);

		TSharedRef<SHorizontalBox> Kutular = SNew(SHorizontalBox);
		for (int32 i = 0; i < Uzunluk; ++i)
		{
			Kutular->AddSlot().AutoWidth().Padding(8.f, 0.f)
			[
				SNew(SBox).WidthOverride(84.f).HeightOverride(110.f)
				[
					SNew(SBorder)
					.BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox"))
					.BorderBackgroundColor_Lambda([this, i]() { return i == Girilen.Len() ? FLinearColor(0.35f, 0.26f, 0.08f, 1.f) : FLinearColor(0.07f, 0.06f, 0.06f, 1.f); })
					.HAlign(HAlign_Center).VAlign(VAlign_Center)
					[
						SNew(STextBlock).Font(Buyuk).ColorAndOpacity(FSlateColor(FLinearColor(0.95f, 0.9f, 0.75f)))
						.Text_Lambda([this, i]() { return FText::FromString(Girilen.IsValidIndex(i) ? FString::Chr(Girilen[i]) : FString(TEXT("_"))); })
					]
				]
			];
		}

		ChildSlot
		[
			SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox"))
				.BorderBackgroundColor(FLinearColor(0.02f, 0.015f, 0.015f, 0.94f))
				.Padding(FMargin(48.f, 36.f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(STextBlock).Font(Orta).ColorAndOpacity(FSlateColor(FLinearColor(0.82f, 0.64f, 0.30f))).Text(FText::FromString(A._Baslik.ToUpper()))
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 24.f, 0.f, 20.f)
					[
						Kutular
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(STextBlock).Font(Orta).ColorAndOpacity_Lambda([this]() { return FSlateColor(Dogru ? FLinearColor(0.5f, 1.f, 0.55f) : FLinearColor(1.f, 0.45f, 0.35f)); })
						.Text_Lambda([this]() { return FText::FromString(Mesaj); })
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 16.f, 0.f, 0.f)
					[
						SNew(STextBlock).Font(Kucuk).ColorAndOpacity(FSlateColor(FLinearColor(0.6f, 0.56f, 0.5f)))
						.Text(FText::FromString(TEXT("Rakamları klavyeden yaz   •   Enter: onayla   •   Backspace: sil   •   Q / Esc: vazgeç")))
					]
				]
			]
		];
	}

	void MesajYaz(const FString& M, bool bDogru) { Mesaj = M; Dogru = bDogru; }
	void Temizle() { Girilen.Reset(); }

	virtual bool SupportsKeyboardFocus() const override { return true; }

	virtual FReply OnKeyDown(const FGeometry&, const FKeyEvent& E) override
	{
		return TusIsle(E.GetKey());
	}

	FReply TusIsle(const FKey K)
	{
		if (K == EKeys::Escape || K == EKeys::Q || K == EKeys::F || K == EKeys::E || K == EKeys::Tab)
		{
			if (Kapat) { Kapat(); }
			return FReply::Handled();
		}
		if (K == EKeys::BackSpace)
		{
			if (Girilen.Len() > 0) { Girilen.LeftChopInline(1); }
			Mesaj.Reset();
			return FReply::Handled();
		}
		if (K == EKeys::Enter)
		{
			if (Girilen.Len() == Uzunluk)
			{
				MesajYaz(TEXT("Deneniyor..."), true);
				if (Gonder) { Gonder(Girilen); }
			}
			else
			{
				MesajYaz(FString::Printf(TEXT("%d haneli bir kod gir."), Uzunluk), false);
			}
			return FReply::Handled();
		}
		static const FKey Rakamlar[10] = { EKeys::Zero, EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine };
		static const FKey NumRakamlar[10] = { EKeys::NumPadZero, EKeys::NumPadOne, EKeys::NumPadTwo, EKeys::NumPadThree, EKeys::NumPadFour, EKeys::NumPadFive, EKeys::NumPadSix, EKeys::NumPadSeven, EKeys::NumPadEight, EKeys::NumPadNine };
		for (int32 i = 0; i < 10; ++i)
		{
			if ((K == Rakamlar[i] || K == NumRakamlar[i]) && Girilen.Len() < Uzunluk)
			{
				Girilen.AppendChar(static_cast<TCHAR>(TEXT('0') + i));
				if (Bip) { Bip(); }
				Mesaj.Reset();
				return FReply::Handled();
			}
		}
		return FReply::Handled();   // diğer tuşlar oyuna geçmesin
	}

private:
	int32 Uzunluk = 4;
	FString Girilen;
	FString Mesaj;
	bool Dogru = true;
	TFunction<void(const FString&)> Gonder;
	TFunction<void()> Kapat;
	TFunction<void()> Bip;
};

class FNotGirdiIsleyici : public IInputProcessor
{
public:
	TFunction<void()> Kapat;
	virtual void Tick(const float, FSlateApplication&, TSharedRef<ICursor>) override {}
	virtual bool HandleKeyDownEvent(FSlateApplication&, const FKeyEvent& E) override
	{
		const FKey K = E.GetKey();
		if (!E.IsRepeat() && (K == EKeys::Escape || K == EKeys::Q || K == EKeys::F || K == EKeys::E || K == EKeys::Tab || K == EKeys::Enter || K == EKeys::SpaceBar))
		{
			if (Kapat) { Kapat(); }
		}
		return true;
	}
	virtual const TCHAR* GetDebugName() const override { return TEXT("NotGirdi"); }
};

class FKilitGirdiIsleyici : public IInputProcessor
{
public:
	TWeakPtr<SGorevKilidi> Panel;
	virtual void Tick(const float, FSlateApplication&, TSharedRef<ICursor>) override {}
	virtual bool HandleKeyDownEvent(FSlateApplication&, const FKeyEvent& E) override
	{
		TSharedPtr<SGorevKilidi> P = Panel.Pin();
		if (!P.IsValid()) { return false; }
		if (!E.IsRepeat()) { P->TusIsle(E.GetKey()); }
		return true;   // panel açıkken hiçbir tuş oyuna/editöre gitmesin (Esc dahil)
	}
	virtual const TCHAR* GetDebugName() const override { return TEXT("KilitGirdi"); }
};

// Okuma paneli: koyu perde + kağıt rengi kart (RE/Alan Wake not okuma düzeni): küçük başlık, ayraç, büyük el yazısı metni, altta kapatma tuşu.
static TSharedRef<SWidget> NotPaneliYap(const FString& Baslik, const FString& Metin, const FString& KapatTus, const FSlateBrush* KagitFircasi, const FSlateFontInfo& ElYazisi)
{
	const FLinearColor Kagit(0.78f, 0.70f, 0.52f, 1.f);
	const FLinearColor Murekkep(0.13f, 0.08f, 0.04f, 1.f);
	return SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox"))
		.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.72f))
		.HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).MinDesiredWidth(560.f).MaxDesiredWidth(720.f)
			[
				SNew(SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox"))
				.BorderBackgroundColor(FLinearColor(0.25f, 0.16f, 0.08f, 1.f))
				.Padding(FMargin(5.f))
				[
					SNew(SBorder)
					.BorderImage(KagitFircasi ? KagitFircasi : FCoreStyle::Get().GetBrush("GenericWhiteBox"))
					.BorderBackgroundColor(KagitFircasi ? FLinearColor::White : Kagit)
					.Padding(FMargin(60.f, 40.f, 54.f, 30.f))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
						[
							SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 15)).ColorAndOpacity(FSlateColor(FLinearColor(0.42f, 0.18f, 0.10f))).Text(FText::FromString(Baslik.ToUpper()))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 10.f, 0.f, 16.f)
						[
							SNew(SBox).HeightOverride(2.f)[ SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox")).BorderBackgroundColor(FLinearColor(0.35f, 0.25f, 0.14f, 0.7f)) ]
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock).Font(ElYazisi).ColorAndOpacity(FSlateColor(Murekkep)).AutoWrapText(true).LineHeightPercentage(1.1f).Text(FText::FromString(Metin))
						]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 26.f, 0.f, 0.f)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
							[
								SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 22)).ColorAndOpacity(FSlateColor(FLinearColor(0.25f, 0.17f, 0.09f))).Text(FText::FromString(FString::Printf(TEXT("[%s]  Kapat"), *KapatTus)))
							]
							+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 4.f, 0.f, 0.f)
							[
								SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 16)).ColorAndOpacity(FSlateColor(FLinearColor(0.3f, 0.21f, 0.12f))).Text(FText::FromString(TEXT("Not, Envanterde \"Bulunan ipucu\" olarak saklanır")))
							]
						]
					]
				]
			]
		];
}

// ============================================================================================
// AGorevNesnesi
// ============================================================================================

AGorevNesnesi::AGorevNesnesi()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(10.f);

	Kok = CreateDefaultSubobject<USceneComponent>(TEXT("Kok"));
	SetRootComponent(Kok);

	Govde = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Govde"));
	Govde->SetupAttachment(Kok);
	Govde->SetMobility(EComponentMobility::Movable);
	Govde->SetCollisionProfileName(TEXT("BlockAll"));
	Govde->SetRelativeScale3D(FVector(0.3f));

	DoluGovde = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoluGovde"));
	DoluGovde->SetupAttachment(Kok);
	DoluGovde->SetMobility(EComponentMobility::Movable);
	DoluGovde->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DoluGovde->SetVisibility(false);

	ParlamaIsigi = CreateDefaultSubobject<UPointLightComponent>(TEXT("ParlamaIsigi"));
	ParlamaIsigi->SetupAttachment(DoluGovde);
	ParlamaIsigi->SetMobility(EComponentMobility::Movable);
	ParlamaIsigi->SetCastShadows(false);
	ParlamaIsigi->SetAttenuationRadius(85.f);
	ParlamaIsigi->SetIntensity(0.f);
	ParlamaIsigi->SetVisibility(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Kup(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Kup.Succeeded())
	{
		Govde->SetStaticMesh(Kup.Object);
	}
}

void AGorevNesnesi::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AGorevNesnesi, Durum);
}

void AGorevNesnesi::TelsizGorunur(bool bGorunur)
{
	for (UStaticMeshComponent* P : TelsizParcalari)
	{
		if (P) { P->SetVisibility(bGorunur); }
	}
}

void AGorevNesnesi::TelsizKur()
{
	if (!Govde || !Kok) { return; }
	for (UStaticMeshComponent* P : TelsizParcalari)
	{
		if (P) { P->DestroyComponent(); }
	}
	TelsizParcalari.Reset();

	// Gerçek tarama modeli (Fab). Dik duran model (taban z=0, boy 14.6 cm) sırtüstü yatırılır.
	if (UStaticMesh* Tarama = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Fab/Walkie_Talkie_-_Raw_Scan/walkie_talkie_raw_scan/StaticMeshes/walkie_talkie_raw_scan.walkie_talkie_raw_scan")))
	{
		const float Kt = 1.25f;
		Govde->SetStaticMesh(Tarama);
		Govde->SetMaterial(0, nullptr);
		Govde->SetRelativeScale3D(FVector(Kt));
		Govde->SetRelativeRotation(FRotator(0.f, 0.f, -90.f));
		Govde->SetRelativeLocation(FVector(0.f, -7.3f * Kt, 1.7f * Kt));
		return;
	}

	UStaticMesh* Kup =LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Silindir = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UMaterialInterface* Taban = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/GorevKit/MI_GK_Demir.MI_GK_Demir"));
	if (!Kup || !Silindir || !Taban) { return; }

	const float K = 1.25f;   // gerçek el telsizinden biraz büyük: rafta net seçilsin (gövde 8 x 15 x 3.8 cm)
	auto Boya = [&](const FLinearColor& Renk, float Purus, float Metal, float Isik) -> UMaterialInstanceDynamic*
	{
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Taban, this);
		M->SetVectorParameterValue(TEXT("Renk"), Renk);
		M->SetScalarParameterValue(TEXT("Purus"), Purus);
		M->SetScalarParameterValue(TEXT("Metal"), Metal);
		M->SetScalarParameterValue(TEXT("IsikGuc"), Isik);
		return M;
	};
	UMaterialInstanceDynamic* Siyah = Boya(FLinearColor(0.012f, 0.012f, 0.014f), 0.55f, 0.f, 0.f);
	UMaterialInstanceDynamic* Koyu = Boya(FLinearColor(0.004f, 0.004f, 0.005f), 0.7f, 0.f, 0.f);
	UMaterialInstanceDynamic* Turuncu = Boya(FLinearColor(0.85f, 0.22f, 0.01f), 0.4f, 0.f, 0.f);
	UMaterialInstanceDynamic* Yesil = Boya(FLinearColor(0.1f, 0.9f, 0.2f), 0.3f, 0.f, 3.f);

	// Gövde = Govde bileşeni: sırtüstü yatar, uzun kenar +Y, yüz yukarı.
	Govde->SetStaticMesh(Kup);
	Govde->SetMaterial(0, Siyah);
	Govde->SetRelativeScale3D(FVector(6.4f * K, 12.f * K, 3.0f * K) / 100.f);
	Govde->SetRelativeRotation(FRotator::ZeroRotator);
	Govde->SetRelativeLocation(FVector(0.f, 0.f, 1.5f * K));

	auto Parca = [&](UStaticMesh* M, const FVector& Konum, const FVector& Boy, const FRotator& R, UMaterialInterface* Mat)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
		C->SetStaticMesh(M);
		C->SetMaterial(0, Mat);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false);
		C->SetupAttachment(Kok);
		C->SetRelativeLocation(Konum * K);
		C->SetRelativeRotation(R);
		C->SetRelativeScale3D(Boy * K / 100.f);
		C->RegisterComponent();
		TelsizParcalari.Add(C);
	};
	// Pil kutusu (arka alt kalınlık)
	Parca(Kup, FVector(0.f, -3.2f, 3.6f), FVector(6.6f, 5.6f, 1.2f), FRotator::ZeroRotator, Siyah);
	// Anten (sol köşe, uzun kenar yönünde)
	Parca(Silindir, FVector(-1.5f, 11.6f, 2.0f), FVector(0.9f, 0.9f, 11.f), FRotator(0.f, 0.f, 90.f), Siyah);
	// İki döner düğme (üst uç yüzünden çıkar)
	Parca(Silindir, FVector(-0.4f, 6.7f, 2.0f), FVector(1.7f, 1.7f, 1.5f), FRotator(0.f, 0.f, 90.f), Koyu);
	Parca(Silindir, FVector(1.9f, 6.5f, 2.0f), FVector(1.2f, 1.2f, 1.1f), FRotator(0.f, 0.f, 90.f), Koyu);
	// Hoparlör ızgarası: ince koyu yarıklar
	for (int32 i = 0; i < 4; ++i)
	{
		Parca(Kup, FVector(0.f, 1.2f + i * 1.35f, 3.05f), FVector(4.2f, 0.4f, 0.15f), FRotator::ZeroRotator, Koyu);
	}
	// Alt panel (ızgara) + ön yüzde soluk etiket
	Parca(Kup, FVector(0.f, -1.0f, 3.05f), FVector(4.4f, 1.6f, 0.12f), FRotator::ZeroRotator, Koyu);
	Parca(Kup, FVector(0.f, 4.9f, 3.05f), FVector(2.2f, 0.5f, 0.1f), FRotator::ZeroRotator, Boya(FLinearColor(0.35f, 0.35f, 0.33f), 0.6f, 0.2f, 0.f));
	// Yan turuncu düğmeler (PTT) ve yeşil gösterge ışığı
	Parca(Kup, FVector(-3.3f, 1.6f, 1.7f), FVector(0.45f, 2.4f, 1.1f), FRotator::ZeroRotator, Turuncu);
	Parca(Kup, FVector(-3.3f, -1.4f, 1.7f), FVector(0.45f, 2.8f, 1.4f), FRotator::ZeroRotator, Siyah);
	Parca(Kup, FVector(1.5f, 5.5f, 3.05f), FVector(0.6f, 0.6f, 0.15f), FRotator::ZeroRotator, Yesil);
}

void AGorevNesnesi::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (Kimlik.ToString().StartsWith(TEXT("ofis.telsiz")))
	{
		TelsizKur();   // prosedürel el telsizi: Mesh/Olcek özellikleri yok sayılır
		return;
	}
	if (Govde)
	{
		if (Mesh)
		{
			Govde->SetStaticMesh(Mesh);
		}
		if (Materyal)
		{
			Govde->SetMaterial(0, Materyal);
		}
		Govde->SetRelativeScale3D(GovdeOlcegi);
		Govde->SetRelativeRotation(GovdeDonusu);
		Govde->SetRelativeLocation(GovdeKonumu);
	}
	if (DoluGovde)
	{
		DoluGovde->SetStaticMesh(DoluMesh);
		if (DoluMateryal)
		{
			DoluGovde->SetMaterial(0, DoluMateryal);
		}
		DoluGovde->SetRelativeLocationAndRotation(DoluKonum, DoluDonus);
		DoluGovde->SetRelativeScale3D(DoluOlcek);
		DoluGovde->SetVisibility(Durum > 0 && DoluMesh != nullptr);
	}
}

void AGorevNesnesi::BeginPlay()
{
	Super::BeginPlay();
	if (MahzenDemoAktif())
	{
		Destroy();   // demo: görev nesneleri yok (görev dinamiği tam sürümde)
		return;
	}
	BaslangicKonum = Govde->GetRelativeLocation();
	BaslangicDonus = Govde->GetRelativeRotation().Quaternion();
	bBaslangicAlindi = true;
	bGorunurDurum = GorunurBayrak.IsNone();   // bayraklı ödül eşyaları gizli başlar
	Oran = HedefOran();
	GorunumuUygula(true);
}

float AGorevNesnesi::HedefOran() const
{
	switch (Tur)
	{
	case EGorevTuru::Kadran: return static_cast<float>(Durum);
	case EGorevTuru::Sayac:  return FMath::Clamp(static_cast<float>(Durum) / FMath::Max(1, GerekliBasis), 0.f, 1.f);
	default:
		if (Durum > 0) { return 1.f; }
		return YerelIlerleme >= 0.f ? FMath::Clamp(YerelIlerleme, 0.f, 1.f) : 0.f;   // basılı tutarken çevirme/çekme animasyonu ilerler
	}
}

void AGorevNesnesi::GorunumuUygula(bool bAnimasyonsuz)
{
	if (!Govde)
	{
		return;
	}
	if (!bAnimasyonsuz && Durum > 0 && OncekiDurum == 0)
	{
		const double Simdi = FPlatformTime::Seconds();
		if (Tur == EGorevTuru::EsyaYuvasi && DoluMesh) { DoluAnimBaslangic = Simdi; }
		if (Tur == EGorevTuru::EsyaAl) { AlmaAnimBaslangic = Simdi; bAlmaAktif = true; }
	}
	OncekiDurum = Durum;
	if (DoluGovde)
	{
		DoluGovde->SetVisibility(Durum > 0 && DoluMesh != nullptr);
	}
	if (Tur == EGorevTuru::EsyaAl)
	{
		const bool bAlindi = Durum > 0;
		const bool bGor = GorunurBayrak.IsNone() || bGorunurDurum;   // ödül eşyası bayrak gelene kadar gizli kalır (her çağrıda saygı gösterilir)
		Govde->SetVisibility((!bAlindi || bAlmaAktif) && bGor);
		TelsizGorunur(!bAlindi && bGor);
		Govde->SetCollisionEnabled((bAlindi || !bGor) ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	}
	if (bAnimasyonsuz)
	{
		Oran = HedefOran();
	}
}

void AGorevNesnesi::OnRep_Durum()
{
	GorunumuUygula(false);
}

void AGorevNesnesi::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bBaslangicAlindi || !Govde)
	{
		return;
	}

	// Ödül eşyası: GorunurBayrak verilene kadar gizli ve çarpışmasız, verilince "belirir".
	if (!GorunurBayrak.IsNone())
	{
		if (!YoneticiOnbellek.IsValid()) { YoneticiOnbellek = AGorevYoneticisi::Bul(this); }
		const bool bGor = YoneticiOnbellek.IsValid() && YoneticiOnbellek->BayrakVar(GorunurBayrak);
		if (bGor != bGorunurDurum || Govde->IsVisible() != bGor)
		{
			bGorunurDurum = bGor;
			Govde->SetVisibility(bGor);
			TelsizGorunur(bGor && Durum == 0);
			Govde->SetCollisionEnabled(bGor ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
			if (DoluGovde) { DoluGovde->SetVisibility(bGor && DoluGovde->GetStaticMesh() != nullptr); }
		}
		if (!bGor) { return; }
	}

	const float Hedef = HedefOran();
	if (!FMath::IsNearlyEqual(Oran, Hedef, 0.001f))
	{
		const float Hiz = FMath::Max(1.f, Tur == EGorevTuru::Kadran ? static_cast<float>(KadranKonumSayisi - 1) : 1.f)
			/ FMath::Max(0.05f, AnimasyonSuresi);
		Oran = FMath::FInterpConstantTo(Oran, Hedef, DeltaSeconds, Hiz);
	}

	// Dönüş merkezine göre: P + Q (K0 - P) + kayma ; Q = Oran'a ölçeklenmiş dönüş.
	const FQuat Q = FRotator(DonusOtele.Pitch * Oran, DonusOtele.Yaw * Oran, DonusOtele.Roll * Oran).Quaternion();
	const FVector P = BaslangicKonum + DonusMerkeziOtele;
	const FVector Konum = P + Q.RotateVector(BaslangicKonum - P) + KaymaOtele * (Tur == EGorevTuru::Kadran ? 0.f : Oran);
	// Jeneratör çalışırken depo varili hafifçe titrer.
	FVector Titreme = FVector::ZeroVector;
	if (Kimlik == FName(TEXT("depo.jen_depo")))
	{
		if (!YoneticiOnbellek.IsValid()) { YoneticiOnbellek = AGorevYoneticisi::Bul(this); }
		if (YoneticiOnbellek.IsValid() && YoneticiOnbellek->BayrakVar(FName(TEXT("depo.jenerator"))))
		{
			const float T = static_cast<float>(FPlatformTime::Seconds());
			Titreme = FVector(FMath::Sin(T * 61.f) * 0.18f, FMath::Cos(T * 47.f) * 0.18f, FMath::Sin(T * 73.f) * 0.12f);
		}
	}
	Govde->SetRelativeLocationAndRotation(Konum + Titreme, Q * BaslangicDonus);

	const double Simdi = FPlatformTime::Seconds();
	APawn* Yerel = GetWorld() ? UGameplayStatics::GetPlayerPawn(GetWorld(), 0) : nullptr;

	// Yuvaya yerleştirilen eşya oyuncu tarafından kayarak girer; bidon eğilir, çark döner; kıvılcım + yuvada LED.
	if (DoluGovde && DoluMesh && Tur == EGorevTuru::EsyaYuvasi)
	{
		if (Durum > 0)
		{
			const float Yas = static_cast<float>(Simdi - DoluAnimBaslangic);
			FVector Konum2 = DoluKonum;
			FRotator Donus2 = DoluDonus;
			if (Yas >= 0.f && Yas < 1.3f)
			{
				const float K = FMath::Clamp(Yas / 0.55f, 0.f, 1.f);
				const float E = 1.f - FMath::Pow(1.f - K, 3.f);
				FVector Yon(38.0, 0.0, 10.0);
				if (Yerel)
				{
					FVector D = Yerel->GetActorLocation() - GetActorLocation();
					D.Z = 0.0;
					if (!D.IsNearlyZero()) { Yon = GetActorTransform().InverseTransformVectorNoScale(D.GetSafeNormal()) * 38.0 + FVector(0.0, 0.0, 10.0); }
				}
				Konum2 = DoluKonum + Yon * (1.f - E);
				if (Kimlik == FName(TEXT("depo.jen_depo")))
				{
					Donus2.Roll += -68.f * FMath::Sin(PI * FMath::Clamp(Yas / 1.2f, 0.f, 1.f));   // bidon varile doğru eğilir
				}
				else if (Kimlik.ToString().Contains(TEXT("carki")))
				{
					Donus2.Roll += 270.f * (1.f - FMath::Clamp(Yas / 0.9f, 0.f, 1.f));          // çark yuvaya otururken döner
				}
			}
			DoluGovde->SetRelativeLocationAndRotation(Konum2, Donus2);
			if (ParlamaIsigi)
			{
				const bool bKivilcim = Yas >= 0.5f && Yas < 0.8f;
				ParlamaIsigi->SetVisibility(true);
				ParlamaIsigi->SetLightColor(bKivilcim ? FLinearColor(0.75f, 0.85f, 1.f) : FLinearColor(0.2f, 1.f, 0.35f));
				ParlamaIsigi->SetIntensity(bKivilcim ? 6.f : (Yas >= 0.8f ? 0.5f : 0.f));
			}
		}
		else if (ParlamaIsigi)
		{
			ParlamaIsigi->SetVisibility(false);
		}
	}

	// Alınan eşya elin olduğu yere doğru kayıp küçülerek kaybolur.
	if (Tur == EGorevTuru::EsyaAl && bAlmaAktif)
	{
		const float Yas = static_cast<float>(Simdi - AlmaAnimBaslangic);
		if (Yas < 0.38f && Yerel)
		{
			const float E = 1.f - FMath::Pow(1.f - FMath::Clamp(Yas / 0.38f, 0.f, 1.f), 3.f);
			const FVector ElHedefi = Yerel->GetPawnViewLocation() + Yerel->GetControlRotation().Vector() * 28.0 + FVector(0.0, 0.0, -20.0);
			Govde->SetWorldLocation(FMath::Lerp(Govde->GetComponentLocation(), ElHedefi, E));
			Govde->SetRelativeScale3D(GovdeOlcegi * FMath::Lerp(1.f, 0.25f, E));
		}
		else
		{
			bAlmaAktif = false;
			Govde->SetRelativeScale3D(GovdeOlcegi);
			Govde->SetVisibility(false);
		}
	}
}

bool AGorevNesnesi::Etkilesilebilir() const
{
	if (!GorunurBayrak.IsNone() && !bGorunurDurum)
	{
		return false;   // ödül eşyası henüz belirmedi
	}
	if (Tur != EGorevTuru::EsyaAl && !NotMetni.IsEmpty() && Durum > 0)
	{
		return true;   // çözülmüş nesne: notu/kodu TEKRAR okunabilir (tek seferlik kalmasın)
	}
	switch (Tur)
	{
	case EGorevTuru::EsyaAl:
	case EGorevTuru::EsyaYuvasi:
	case EGorevTuru::Kol:
	case EGorevTuru::Kilit:
	case EGorevTuru::Basili:
		return Durum == 0;
	case EGorevTuru::Gizli:
		return Durum == 0;
	case EGorevTuru::Sayac:
		return Durum < GerekliBasis;
	default:
		return true;
	}
}

FString AGorevNesnesi::EylemMetni() const
{
	FString E = Eylem.ToString();
	if (Tur != EGorevTuru::EsyaAl && Durum > 0 && !NotMetni.IsEmpty())
	{
		return TEXT("Tekrar oku");
	}
	if (E.IsEmpty())
	{
		switch (Tur)
		{
		case EGorevTuru::Dugme:      E = TEXT("Kullan"); break;
		case EGorevTuru::Kol:        E = TEXT("Kolu çevir"); break;
		case EGorevTuru::Kadran:     E = TEXT("Çevir"); break;
		case EGorevTuru::EsyaAl:     E = TEXT("Al"); break;
		case EGorevTuru::EsyaYuvasi: E = TEXT("Yerleştir"); break;
		case EGorevTuru::Sayac:      E = TEXT("Çek"); break;
		case EGorevTuru::Okunur:     E = TEXT("İncele"); break;
		case EGorevTuru::Kilit:      E = TEXT("Kodu gir"); break;
		case EGorevTuru::Basili:     E = TEXT("Basılı tut"); break;
		case EGorevTuru::Gizli:      E = TEXT("Fener ışığını tut"); break;
		}
	}
	return E;
}

FString AGorevNesnesi::GerekenTus() const
{
	const TCHAR* Eylem2 = TEXT("Etkilesim");
	if (Tur == EGorevTuru::Okunur || (Durum > 0 && !NotMetni.IsEmpty())) { Eylem2 = TEXT("NotKapi"); }
	if (Tur == EGorevTuru::Gizli && Durum == 0) { Eylem2 = TEXT("Fener"); }
	FString T = UMahzenAyar::TusHarfi(Eylem2);
	if (T.IsEmpty())
	{
		T = (Tur == EGorevTuru::Okunur || (Durum > 0 && !NotMetni.IsEmpty())) ? TEXT("F") : (Tur == EGorevTuru::Gizli && Durum == 0) ? TEXT("Fener") : TEXT("Q");
	}
	return T;
}

FString AGorevNesnesi::IpucuSatiri() const
{
	const FString E = EylemMetni();
	const FString Ad = Isim.ToString();
	const FString Tus = FString::Printf(TEXT("[%s]"), *GerekenTus());
	return Ad.IsEmpty() ? FString::Printf(TEXT("%s %s"), *Tus, *E) : FString::Printf(TEXT("%s\n%s %s"), *Ad, *Tus, *E);
}

int32 AGorevNesnesi::KadranHedefi() const
{
	const int32 N = FMath::Max(2, KadranKonumSayisi);
	if (KodAdi.IsEmpty())
	{
		return ((KadranHedef % N) + N) % N;
	}
	if (AGorevYoneticisi* Y = AGorevYoneticisi::Bul(this))
	{
		const FString Kod = Y->KodAl(KodAdi, FMath::Max(KodUzunlugu, KodHane + 1));
		if (Kod.IsValidIndex(KodHane) && FChar::IsDigit(Kod[KodHane]))
		{
			return (Kod[KodHane] - TEXT('0')) % N;
		}
	}
	return 0;
}

void AGorevNesnesi::Bildir(const FString& Mesaj, bool bBasarili)
{
	MulticastGeriBildirim(Mesaj, bBasarili);
}

// Etkileşim türüne/nesneye göre ses (her şey aynı metal tıkırtısı olmasın). Yol boşsa varsayılan.
static const TCHAR* GorevSesYolu(const AGorevNesnesi* N, bool bBasarili)
{
	const FString K = N->Kimlik.ToString();
	const bool bVar = K.Contains(TEXT("vana"));
	if (!bBasarili)
	{
		return N->Tur == EGorevTuru::Kilit ? TEXT("/Game/Audio/Gorev/tus_yanlis.tus_yanlis") : TEXT("/Game/Audio/SFX/impactMetal_light_000.impactMetal_light_000");
	}
	switch (N->Tur)
	{
	case EGorevTuru::Okunur:     return TEXT("/Game/Audio/Gorev/kagit.kagit");
	case EGorevTuru::Gizli:      return TEXT("/Game/Audio/Gorev/gizli_belirme.gizli_belirme");
	case EGorevTuru::Kilit:      return K.Contains(TEXT("kasa")) ? TEXT("/Game/Audio/Gorev/kasa_mandal.kasa_mandal") : TEXT("/Game/Audio/Gorev/tus_dogru.tus_dogru");
	case EGorevTuru::EsyaYuvasi: return K.Contains(TEXT("kaset")) ? TEXT("/Game/Audio/Gorev/kaset_takma.kaset_takma") : TEXT("/Game/Audio/Gorev/yerlestir.yerlestir");
	case EGorevTuru::EsyaAl:     return TEXT("/Game/Audio/SFX/handleCoins.handleCoins");
	case EGorevTuru::Dugme:      return TEXT("/Game/Audio/SFX/metalClick.metalClick");
	case EGorevTuru::Kadran:     return TEXT("/Game/Audio/SFX/metalClick.metalClick");
	case EGorevTuru::Sayac:      return TEXT("/Game/Audio/Gorev/ip_gicirti.ip_gicirti");
	case EGorevTuru::Basili:
		if (bVar)                                    { return TEXT("/Game/Audio/Gorev/vana_gicirti.vana_gicirti"); }
		if (K.EndsWith(TEXT(".ip")))                 { return TEXT("/Game/Audio/Gorev/ip_gicirti.ip_gicirti"); }
		if (K.Contains(TEXT("ayna")))                { return TEXT("/Game/Audio/Gorev/bez_silme.bez_silme"); }
		if (K.Contains(TEXT("gramofon")) || K.Contains(TEXT("muzik"))) { return TEXT("/Game/Audio/Gorev/gramofon.gramofon"); }
		if (K.Contains(TEXT("karistir")) || K.Contains(TEXT("ocak")) || K.Contains(TEXT("tencere"))) { return TEXT("/Game/Audio/Gorev/su_akisi.su_akisi"); }
		return TEXT("/Game/Audio/SFX/metalLatch.metalLatch");
	default:                     return TEXT("/Game/Audio/SFX/metalLatch.metalLatch");
	}
}

void AGorevNesnesi::MulticastGeriBildirim_Implementation(const FString& Mesaj, bool bBasarili)
{
	UWorld* W = GetWorld();
	if (!W || W->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	if (AGorevYoneticisi* Y = AGorevYoneticisi::Bul(this))
	{
		if (!Mesaj.IsEmpty())
		{
			// Mesaj yalnız menzildeki yerel oyuncuya (uzaktaki oyuncunun işlemi herkesin ekranına yazılmasın).
			const APlayerController* PC = UGameplayStatics::GetPlayerController(W, 0);
			const APawn* P = PC ? PC->GetPawn() : nullptr;
			if (P && FVector::Dist(P->GetActorLocation(), GetActorLocation()) < 900.0)
			{
				if (Mesaj.StartsWith(TEXT(":")))
				{
					Y->NotPaneliAc(Isim.ToString(), Mesaj.Mid(5));
				}
				else
				{
					Y->YerelMesaj(Mesaj, bBasarili);
				}
			}
		}
	}
	USoundBase* S = Ses;
	const bool bNotMesaji = Mesaj.StartsWith(TEXT(":")) && Tur != EGorevTuru::Okunur;   // ikinci (not) bildirimi ikinci ses çalmasın
	if (!S && !bNotMesaji)
	{
		S = LoadObject<USoundBase>(nullptr, GorevSesYolu(this, bBasarili));
	}
	if (S)
	{
		UGameplayStatics::PlaySoundAtLocation(W, S, GetActorLocation(), bBasarili ? 1.f : 0.5f, bBasarili ? 1.f : 0.7f);
	}
}

void AGorevNesnesi::Bitir()
{
	AGorevYoneticisi* Y = AGorevYoneticisi::Bul(this);
	if (!Y)
	{
		return;
	}
	if (!VerilenBayrak.IsNone())
	{
		Y->BayrakVer(VerilenBayrak);
	}
	if (!NotMetni.IsEmpty())
	{
		const FString Cozulmus = Y->MetniCoz(NotMetni);
		Y->NotEkle(Cozulmus);
		// Notu ekranda da göster (okuyamıyorum şikâyeti): uzun süre kalır, Notlar defterine de yazılır.
		Bildir(FString(TEXT(":")) + Cozulmus, true);
	}
}

void AGorevNesnesi::SunucuKullan(APawn* Kim)
{
	if (!HasAuthority())
	{
		return;
	}
	AGorevYoneticisi* Y = AGorevYoneticisi::Bul(this);
	if (!Y || !Etkilesilebilir())
	{
		return;
	}

	if (Durum > 0 && Tur != EGorevTuru::Okunur && Tur != EGorevTuru::Dugme && Tur != EGorevTuru::Sayac && Tur != EGorevTuru::Kadran)
	{
		return;   // çözülmüş: yalnız istemci notu tekrar gösterir; eşya yeniden tüketilmesin
	}
	for (const FName& B : GerekenBayraklar)
	{
		if (!Y->BayrakVar(B))
		{
			Bildir(HataMesaji, false);
			return;
		}
	}

	switch (Tur)
	{
	case EGorevTuru::EsyaAl:
		if (VerilenEsya == FName(TEXT("pil")))
		{
			// Pil kutusu: cantaya girmez, alanin fenerini hemen doldurur (sunucuda; bilesen yuzdeyi herkese/sahibine yayar).
			if (UFenerPili* Pil = Kim ? Kim->FindComponentByClass<UFenerPili>() : nullptr)
			{
				Pil->Doldur(1.f);
			}
		}
		else
		{
			Y->EsyaEkle(VerilenEsya);
		}
		Durum = 1;
		GorunumuUygula(false);
		{
			FString Msj = BasariMesaji;
			if (Msj.IsEmpty())
			{
				const FGorevEsyaBilgisi* Bilgi = (VerilenEsya == FName(TEXT("pil"))) ? nullptr : AGorevYoneticisi::EsyaBilgisi(VerilenEsya);
				Msj = Bilgi ? FString::Printf(TEXT("Aldın: %s\n→ %s"), Bilgi->Ad, Bilgi->Nereye) : FString::Printf(TEXT("Aldın: %s"), *Isim.ToString());
					if (VerilenEsya == FName(TEXT("pil")))
					{
						Msj = TEXT("Pil taktın.\nFener tamamen doldu.");
					}
			}
			Bildir(Msj, true);
		}
		Bitir();
		break;

	case EGorevTuru::EsyaYuvasi:
		if (!GerekenEsya.IsNone() && !Y->EsyaCikar(GerekenEsya))
		{
			FString Msj = EsyaYokMesaji;
			if (const FGorevEsyaBilgisi* Bilgi = AGorevYoneticisi::EsyaBilgisi(GerekenEsya))
			{
				Msj = FString::Printf(TEXT("Bunun için «%s» lazım.\nBulunduğu yer: %s"), Bilgi->Ad, Bilgi->Nerede);
			}
			Bildir(Msj, false);
			return;
		}
		Durum = 1;
		Bildir(BasariMesaji, true);
		Bitir();
		break;

	case EGorevTuru::Dugme:
		Durum = Durum > 0 ? 0 : 1;
		if (Durum > 0)
		{
			Bildir(BasariMesaji, true);
			Bitir();
		}
		else
		{
			if (!VerilenBayrak.IsNone())
			{
				Y->BayrakAl(VerilenBayrak);
			}
			Bildir(TEXT(""), true);
		}
		break;

	case EGorevTuru::Kol:
		Durum = 1;
		Bildir(BasariMesaji, true);
		Bitir();
		break;

	case EGorevTuru::Sayac:
		++Durum;
		if (Durum >= GerekliBasis)
		{
			Bildir(BasariMesaji, true);
			Bitir();
		}
		else
		{
			Bildir(TEXT(""), true);
		}
		break;

	case EGorevTuru::Kadran:
	{
		Durum = (Durum + 1) % FMath::Max(2, KadranKonumSayisi);
		const bool bDogru = Durum == KadranHedefi();
		if (!VerilenBayrak.IsNone())
		{
			if (bDogru) { Y->BayrakVer(VerilenBayrak); } else { Y->BayrakAl(VerilenBayrak); }
		}
		Bildir(TEXT(""), true);
		break;
	}

	case EGorevTuru::Okunur:
	case EGorevTuru::Basili:
	case EGorevTuru::Gizli:
		Durum = 1;
		Bildir(BasariMesaji, true);
		Bitir();
		break;

	case EGorevTuru::Kilit:
		break;   // kodlar SunucuKodGir ile gelir
	}
	// Sunucuda/tek oyuncuda OnRep_Durum çağrılmaz: takılan eşya, açılan kapak vb. görünümünü burada uygula.
	GorunumuUygula(false);
}

void AGorevNesnesi::SunucuKodGir(APawn* Kim, const FString& Kod)
{
	AGorevYoneticisi* Y = HasAuthority() ? AGorevYoneticisi::Bul(this) : nullptr;
	if (!Y || Tur != EGorevTuru::Kilit || Durum != 0)
	{
		return;
	}
	for (const FName& B : GerekenBayraklar)
	{
		if (!Y->BayrakVar(B))
		{
			Bildir(HataMesaji, false);
			return;
		}
	}
	const FString Dogru = Y->KodAl(KodAdi, FMath::Max(1, KodUzunlugu));
	if (Kod == Dogru)
	{
		Durum = 1;
		GorunumuUygula(false);
		Bildir(BasariMesaji.IsEmpty() ? FString(TEXT("Kilit açıldı.")) : BasariMesaji, true);
		Bitir();
	}
	else
	{
		Bildir(TEXT("Yanlış kod."), false);
	}
}

// ============================================================================================
// AGorevYoneticisi
// ============================================================================================

AGorevYoneticisi::AGorevYoneticisi()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(5.f);
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Kok")));
}

void AGorevYoneticisi::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AGorevYoneticisi, Bayraklar);
	DOREPLIFETIME(AGorevYoneticisi, Esyalar);
	DOREPLIFETIME(AGorevYoneticisi, Notlar);
	DOREPLIFETIME(AGorevYoneticisi, Kodlar);
	DOREPLIFETIME(AGorevYoneticisi, Tohum);
}

AGorevYoneticisi* AGorevYoneticisi::Bul(const UObject* DunyaBaglami)
{
	UWorld* W = GEngine ? GEngine->GetWorldFromContextObject(DunyaBaglami, EGetWorldErrorMode::ReturnNull) : nullptr;
	if (!W)
	{
		return nullptr;
	}
	for (TActorIterator<AGorevYoneticisi> It(W); It; ++It)
	{
		return *It;
	}
	return nullptr;
}

AGorevYoneticisi* AGorevYoneticisi::Kur(UWorld* Dunya)
{
	if (!Dunya || !Dunya->IsGameWorld() || Dunya->GetNetMode() == NM_Client)
	{
		return nullptr;
	}
	if (AGorevYoneticisi* Var = Bul(Dunya))
	{
		return Var;
	}
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	return Dunya->SpawnActor<AGorevYoneticisi>(AGorevYoneticisi::StaticClass(), FTransform::Identity, P);
}

void AGorevYoneticisi::BeginPlay()
{
	Super::BeginPlay();
	if (MahzenDemoAktif())
	{
		// Demo: yönetici yok => zafer yalnız mühürlere bağlı, elektrik kesintisi uygulanmaz, görev ipucu ekranı kurulmaz.
		Destroy();
		return;
	}
	if (HasAuthority())
	{
		Tohum = FMath::Rand() & 0x7fffffff;
	}
	if (GetNetMode() != NM_DedicatedServer)
	{
		IpucuKur();
	}
}

void AGorevYoneticisi::EndPlay(const EEndPlayReason::Type Sebep)
{
	IpucuKaldir();
	Super::EndPlay(Sebep);
}

void AGorevYoneticisi::BayrakVer(FName Bayrak)
{
	if (HasAuthority() && !Bayrak.IsNone() && !Bayraklar.Contains(Bayrak))
	{
		Bayraklar.Add(Bayrak);
		UE_LOG(LogGorev, Log, TEXT("GOREV bayrak +%s"), *Bayrak.ToString());
		// Bir görev tamamlandıysa zafer şartı (mühürler + görevler) yeniden değerlendirilir.
		for (const FGorevTanimi& G : Tablo())
		{
			if (TamamBayragi(G) == Bayrak)
			{
				UMahzenHarita::MuhurSonrasiDegerlendir(this);
				break;
			}
		}
	}
}

void AGorevYoneticisi::BayrakAl(FName Bayrak)
{
	if (HasAuthority() && Bayraklar.Remove(Bayrak) > 0)
	{
		UE_LOG(LogGorev, Log, TEXT("GOREV bayrak -%s"), *Bayrak.ToString());
	}
}

void AGorevYoneticisi::EsyaEkle(FName Esya)
{
	if (HasAuthority() && !Esya.IsNone())
	{
		Esyalar.Add(Esya);
	}
}

bool AGorevYoneticisi::EsyaCikar(FName Esya)
{
	if (!HasAuthority())
	{
		return false;
	}
	const int32 I = Esyalar.Find(Esya);
	if (I == INDEX_NONE)
	{
		return false;
	}
	Esyalar.RemoveAt(I);
	return true;
}

void AGorevYoneticisi::NotEkle(const FString& Metin)
{
	if (HasAuthority() && !Metin.IsEmpty())
	{
		Notlar.AddUnique(Metin);
	}
}

FString AGorevYoneticisi::KodAl(const FString& Ad, int32 Uzunluk)
{
	for (const FGorevKodu& K : Kodlar)
	{
		if (K.Ad == Ad)
		{
			return K.Deger;
		}
	}
	if (!HasAuthority())
	{
		return FString::ChrN(FMath::Max(1, Uzunluk), TEXT('?'));
	}
	FRandomStream R(Tohum ^ static_cast<int32>(GetTypeHash(Ad)));
	FGorevKodu Yeni;
	Yeni.Ad = Ad;
	for (int32 i = 0; i < FMath::Clamp(Uzunluk, 1, 8); ++i)
	{
		Yeni.Deger.AppendChar(static_cast<TCHAR>(TEXT('0') + R.RandRange(0, 9)));
	}
	Kodlar.Add(Yeni);
	UE_LOG(LogGorev, Log, TEXT("GOREV kod %s = %s"), *Ad, *Yeni.Deger);
	return Yeni.Deger;
}

FString AGorevYoneticisi::MetniCoz(const FString& Metin)
{
	FString Sonuc;
	int32 I = 0;
	while (I < Metin.Len())
	{
		const int32 Bas = Metin.Find(TEXT("{kod:"), ESearchCase::IgnoreCase, ESearchDir::FromStart, I);
		if (Bas == INDEX_NONE)
		{
			Sonuc += Metin.Mid(I);
			break;
		}
		const int32 Son = Metin.Find(TEXT("}"), ESearchCase::IgnoreCase, ESearchDir::FromStart, Bas);
		if (Son == INDEX_NONE)
		{
			Sonuc += Metin.Mid(I);
			break;
		}
		Sonuc += Metin.Mid(I, Bas - I);
		TArray<FString> Parca;
		Metin.Mid(Bas + 5, Son - Bas - 5).ParseIntoArray(Parca, TEXT(":"), true);
		if (Parca.Num() >= 1)
		{
			// {kod:Ad:Uzunluk} ya da {kod:Ad:Uzunluk:Baslangic:Adet} (şifrenin yalnız bir kısmı)
			const FString Kod = KodAl(Parca[0], Parca.Num() >= 2 ? FCString::Atoi(*Parca[1]) : 4);
			Sonuc += Parca.Num() >= 4 ? Kod.Mid(FCString::Atoi(*Parca[2]), FCString::Atoi(*Parca[3])) : Kod;
		}
		I = Son + 1;
	}
	return Sonuc;
}

// ---- yerel nişan -----------------------------------------------------------------------

AGorevNesnesi* AGorevYoneticisi::NisanAlinan(const APawn* Pawn)
{
	if (!Pawn)
	{
		return nullptr;
	}
	UWorld* W = Pawn->GetWorld();
	const APlayerController* PC = Cast<APlayerController>(Pawn->GetController());
	const AGorevYoneticisi* Y = Bul(Pawn);
	if (!W || !PC || !Y)
	{
		return nullptr;
	}

	FVector Goz;
	FRotator Rot;
	PC->GetPlayerViewPoint(Goz, Rot);
	const FVector Yon = Rot.Vector();

	AGorevNesnesi* EnIyi = nullptr;
	double EnIyiSkor = 1e9;
	for (TActorIterator<AGorevNesnesi> It(W); It; ++It)
	{
		AGorevNesnesi* N = *It;
		UStaticMeshComponent* G = N->GovdeBilesen();
		if (!G || !N->Etkilesilebilir())
		{
			continue;
		}
		const FBoxSphereBounds B = G->Bounds;
		const double R = FMath::Max<double>(B.SphereRadius * 1.0, 38.0);   // affedici hedefleme: çapraz durunca da tutsun
		const FVector Ac = B.Origin - Goz;
		const double D = Ac.Size();
		if (D - R > Y->EtkilesimMenzili || D < 1.0)
		{
			continue;
		}
		const double Aci = FMath::Acos(FMath::Clamp(FVector::DotProduct(Yon, Ac / D), -1.0, 1.0));
		const double Izin = FMath::Atan(R / D) + FMath::DegreesToRadians(14.0);
		if (Aci > Izin)
		{
			continue;
		}
		const double Skor = Aci / Izin + D * 0.0005;
		if (Skor < EnIyiSkor)
		{
			// Görüş: arada duvar/başka nesne olmasın.
			FCollisionQueryParams QP(SCENE_QUERY_STAT(GorevNisan), true, Pawn);
			FHitResult V;
			const FVector Hedef = G->Bounds.GetBox().GetClosestPointTo(Goz);
			const double HedefMesafe = FVector::Dist(Goz, Hedef);
			// Yalnız nesnenin ÖNÜNDE (bir şey araya girmişse) engelli say. Eksen hizalı kutunun en yakın noktası çapraz durunca nesnenin
			// dışına düşer ve ışın arkadaki duvara çarpardı; o durumda nesne yine seçilir.
			if (W->LineTraceSingleByChannel(V, Goz, Hedef + (Hedef - Goz).GetSafeNormal() * 30.0, ECC_Visibility, QP)
				&& V.GetActor() != N && V.Distance < HedefMesafe - 30.0)
			{
				continue;
			}
			EnIyi = N;
			EnIyiSkor = Skor;
		}
	}
	return EnIyi;
}

bool AGorevYoneticisi::YerelTusla(APawn* Pawn)
{
	AGorevNesnesi* N = NisanAlinan(Pawn);
	if (!N)
	{
		return false;
	}
	AGorevYoneticisi* Y = Bul(Pawn);

	// Çözülmüş ve notu olan her nesne: notu tekrar göster (kod kaybolmasın).
	if (Y && N->Durum > 0 && !N->NotMetni.IsEmpty() && N->Tur != EGorevTuru::EsyaAl)
	{
		Y->NotPaneliAc(N->Isim.ToString(), Y->MetniCoz(N->NotMetni));
		return true;
	}

	// Ön koşul (bayraklar) yerelde de bilinir: eksikse hemen nedenini söyle.
	auto OnKosulTamam = [&]() -> bool
	{
		for (const FName& B : N->GerekenBayraklar)
		{
			if (Y && !Y->BayrakVar(B))
			{
				Y->YerelMesaj(N->HataMesaji, false);
				return false;
			}
		}
		return true;
	};

	// El animasyonu: nesneye uzan, türüne göre tut/bas/al; hareket eden gövdeyle birlikte gider.
	if (UStaticMeshComponent* G = N->GovdeBilesen())
	{
		EElPozu Poz = EElPozu::Tut;
		float Sure = 0.7f;
		switch (N->Tur)
		{
		case EGorevTuru::Dugme:      Poz = EElPozu::Bas; Sure = 0.5f; break;
		case EGorevTuru::EsyaAl:     Poz = EElPozu::Al;  Sure = 0.45f; break;
		case EGorevTuru::EsyaYuvasi: Poz = EElPozu::Tut; Sure = 0.6f; break;
		case EGorevTuru::Okunur:     Poz = EElPozu::Al;  Sure = 0.8f; break;
		case EGorevTuru::Sayac:      Poz = EElPozu::Tut; Sure = 0.6f; break;
		case EGorevTuru::Kilit:      Poz = EElPozu::Bas; Sure = 0.6f; break;
		case EGorevTuru::Basili:     Poz = EElPozu::Tut; Sure = N->BasiliSure + 0.4f; break;
		case EGorevTuru::Gizli:      Poz = EElPozu::Itme; Sure = 0.5f; break;
		default:                     Poz = EElPozu::Tut; Sure = FMath::Max(0.7f, N->AnimasyonSuresi + 0.3f); break;
		}
		UElBileseni::ElUzat(Pawn, G->Bounds.GetBox(), Poz, Sure, G);
	}

	// --- yeni etkileşim türleri (istemci tarafı) ---
	if (N->Tur == EGorevTuru::Kilit)
	{
		if (Y && OnKosulTamam())
		{
			Y->KilitAc(N);
		}
		return true;
	}
	if (N->Tur == EGorevTuru::Basili)
	{
		if (Y && OnKosulTamam())
		{
			Y->TutNesne = N;
			Y->TutSure = 0.f;
			Y->bTusBasili = true;   // bırakılınca YerelBirak sıfırlar; Tick ilerletir
			if (USoundBase* Bs = LoadObject<USoundBase>(nullptr, GorevSesYolu(N, true)))
			{
				UGameplayStatics::PlaySoundAtLocation(Pawn->GetWorld(), Bs, N->GetActorLocation(), 0.9f);
			}
		}
		return true;
	}
	if (N->Tur == EGorevTuru::Gizli && N->Durum > 0)
	{
		if (Y)
		{
			Y->NotPaneliAc(N->Isim.ToString(), Y->MetniCoz(N->NotMetni));
		}
		return true;
	}
	if (N->Tur == EGorevTuru::Gizli)
	{
		if (Y && OnKosulTamam())
		{
			Y->YerelMesaj(TEXT("Soluk bir yazı var. Fener ışığını buraya tutup bekle."), true);
		}
		return true;
	}

	if (UEtkilesimSunucu* ES = Pawn->FindComponentByClass<UEtkilesimSunucu>())
	{
		ES->GorevKullan(N);
	}
	else if (Pawn->HasAuthority())
	{
		N->SunucuKullan(Pawn);
	}
	return true;
}

void AGorevYoneticisi::YerelBirak(APawn* Pawn)
{
	if (AGorevYoneticisi* Y = Bul(Pawn))
	{
		Y->bTusBasili = false;
		if (Y->TutNesne.IsValid() && Y->TutNesne->Durum == 0)
		{
			Y->TutNesne->YerelIlerleme = -1.f;
		}
		Y->TutNesne.Reset();
		Y->TutSure = 0.f;
		Y->IlerlemeYazisi = FText::GetEmpty();
	}
}

void AGorevYoneticisi::KilitKodGonder(const FString& Kod)
{
	AGorevNesnesi* N = KilitNesne.Get();
	APawn* Pawn = GetWorld() ? UGameplayStatics::GetPlayerPawn(GetWorld(), 0) : nullptr;
	if (!N || !Pawn)
	{
		return;
	}
	if (UEtkilesimSunucu* ES = Pawn->FindComponentByClass<UEtkilesimSunucu>())
	{
		ES->GorevKodGir(N, Kod);
	}
	else if (Pawn->HasAuthority())
	{
		N->SunucuKodGir(Pawn, Kod);
	}
	KilitGonderZamani = FPlatformTime::Seconds();
}

void AGorevYoneticisi::KilitAc(AGorevNesnesi* N)
{
	UWorld* W = GetWorld();
	APlayerController* PC = W ? UGameplayStatics::GetPlayerController(W, 0) : nullptr;
	if (!N || !PC || !GEngine || !GEngine->GameViewport || KilitWidget.IsValid())
	{
		return;
	}
	KilitNesne = N;
	KilitGonderZamani = -1.0;
	const int32 Uz = FMath::Max(1, N->KodUzunlugu);
	TSharedRef<SGorevKilidi> K = SNew(SGorevKilidi)
		.Baslik(N->Isim.ToString())
		.Uzunluk(Uz)
		.Gonder([this](const FString& Kod) { KilitKodGonder(Kod); })
		.Kapat([this]() { KilitKapat(); })
		.Bip([this]()
		{
			if (UWorld* Dunya = GetWorld())
			{
				if (USoundBase* Bs = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Gorev/tus_bip.tus_bip"))) { UGameplayStatics::PlaySound2D(Dunya, Bs, 0.8f); }
			}
		});
	KilitWidget = K;
	GEngine->GameViewport->AddViewportWidgetContent(K, 90);
	TSharedRef<FKilitGirdiIsleyici> Isl = MakeShared<FKilitGirdiIsleyici>();
	Isl->Panel = K;
	KilitGirdi = Isl;
	FSlateApplication::Get().RegisterInputPreProcessor(Isl, 0);
	PC->SetIgnoreMoveInput(true);
	PC->SetIgnoreLookInput(true);
	bTusBasili = false;
}

void AGorevYoneticisi::KilitKapat()
{
	if (KilitWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(KilitWidget.ToSharedRef());
	}
	KilitWidget.Reset();
	KilitNesne.Reset();
	if (KilitGirdi.IsValid() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(KilitGirdi);
	}
	KilitGirdi.Reset();
	if (UWorld* W = GetWorld())
	{
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(W, 0))
		{
			PC->SetIgnoreMoveInput(false);
			PC->SetIgnoreLookInput(false);
		}
	}
}

void AGorevYoneticisi::NotPaneliAc(const FString& Baslik, const FString& Metin)
{
	UWorld* W = GetWorld();
	APlayerController* PC = W ? UGameplayStatics::GetPlayerController(W, 0) : nullptr;
	if (!PC || !GEngine || !GEngine->GameViewport || NotWidget.IsValid() || KilitWidget.IsValid())
	{
		return;
	}
	FString Tus = UMahzenAyar::TusHarfi(TEXT("NotKapi"));
	if (Tus.IsEmpty()) { Tus = TEXT("F"); }
	if (!NotKagitDoku)
	{
		NotKagitDoku = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/T_NotKagidi.T_NotKagidi"));
	}
	if (!NotFont)
	{
		NotFont = LoadObject<UFont>(nullptr, TEXT("/Game/assetler/Notlar/Fontlar/F_Caveat.F_Caveat"));
	}
	if (NotKagitDoku && !NotKagitFircasi.IsValid())
	{
		NotKagitFircasi = MakeShared<FSlateBrush>();
		NotKagitFircasi->SetResourceObject(NotKagitDoku);
		NotKagitFircasi->ImageSize = FVector2f(512.f, 512.f);
		NotKagitFircasi->DrawAs = ESlateBrushDrawType::Image;
	}
	const FSlateFontInfo ElYazisi = NotFont ? FSlateFontInfo(NotFont, 34) : FCoreStyle::GetDefaultFontStyle("Italic", 26);
	CilaWidgetKaldir();   // önceki panelin solan kalıntısı varsa hemen sil
	// Arkadaki oyun hafif bulanık + loş (açılışta/kapanışta panelle birlikte yumuşakça belirir).
	NotArka = SNew(SBackgroundBlur)
		.BlurStrength(4.f)
		.bApplyAlphaToBlur(true)
		.Padding(FMargin(0.f))
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Fill)
		[
			SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox")).BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.35f))
		];
	NotArka->SetRenderOpacity(0.f);
	GEngine->GameViewport->AddViewportWidgetContent(NotArka.ToSharedRef(), 91);
	NotWidget = NotPaneliYap(Baslik, Metin, Tus, NotKagitFircasi.Get(), ElYazisi);
	NotAcilisZamani = FPlatformTime::Seconds();
	NotWidget->SetRenderTransformPivot(FVector2D(0.5, 0.5));
	NotWidget->SetRenderOpacity(0.f);
	GEngine->GameViewport->AddViewportWidgetContent(NotWidget.ToSharedRef(), 92);
	TSharedRef<FNotGirdiIsleyici> Isl = MakeShared<FNotGirdiIsleyici>();
	TWeakObjectPtr<AGorevYoneticisi> Zayif(this);
	Isl->Kapat = [Zayif]() { if (Zayif.IsValid()) { Zayif->NotPaneliKapat(); } };
	NotGirdi = Isl;
	FSlateApplication::Get().RegisterInputPreProcessor(Isl, 0);
	PC->SetIgnoreMoveInput(true);
	PC->SetIgnoreLookInput(true);
}

void AGorevYoneticisi::NotPaneliKapat()
{
	if (NotWidget.IsValid())
	{
		// Hemen silme: CilaYurut 0.22 sn'de soldurup kaldırır.
		NotSoluyor = NotWidget;
		NotKapanisZamani = FPlatformTime::Seconds();
	}
	NotWidget.Reset();
	if (NotGirdi.IsValid() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(NotGirdi);
	}
	NotGirdi.Reset();
	if (UWorld* W = GetWorld())
	{
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(W, 0))
		{
			PC->SetIgnoreMoveInput(false);
			PC->SetIgnoreLookInput(false);
		}
	}
}

FString AGorevYoneticisi::NisanKimligiOku() const
{
	APawn* P = GetWorld() ? UGameplayStatics::GetPlayerPawn(GetWorld(), 0) : nullptr;
	const AGorevNesnesi* N = P ? NisanAlinan(P) : nullptr;
	return N ? N->Kimlik.ToString() : FString();
}

bool AGorevYoneticisi::YerelHedefVar(APawn* Pawn)
{
	return NisanAlinan(Pawn) != nullptr;
}

// ---- ekran yazısı ----------------------------------------------------------------------

/** Basılı tutma göstergesi: ince koyu halka + üstünde dolan sıcak yay. Oran dışarıdaki bir float'tan okunur. */
class SDaireGosterge : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SDaireGosterge) {}
	SLATE_END_ARGS()

	void Construct(const FArguments&) {}

	const float* OranPtr = nullptr;

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(112.0, 112.0); }

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override
	{
		const FVector2f Boy = AllottedGeometry.GetLocalSize();
		const FVector2f Orta = Boy * 0.5f;
		const float R = FMath::Min(Boy.X, Boy.Y) * 0.5f - 8.f;
		const float Oran = OranPtr ? FMath::Clamp(*OranPtr, 0.f, 1.f) : 0.f;
		auto Yay = [&](float Bitis, const FLinearColor& Renk, float Kalin, int32 Katman)
		{
			const int32 N = FMath::Max(2, FMath::CeilToInt(72.f * Bitis) + 1);
			TArray<FVector2f> Nokta;
			Nokta.Reserve(N);
			for (int32 i = 0; i < N; ++i)
			{
				const float A = -HALF_PI + 2.f * PI * Bitis * (static_cast<float>(i) / static_cast<float>(N - 1));
				Nokta.Add(Orta + FVector2f(FMath::Cos(A), FMath::Sin(A)) * R);
			}
			FSlateDrawElement::MakeLines(OutDrawElements, Katman, AllottedGeometry.ToPaintGeometry(), Nokta, ESlateDrawEffect::None, Renk, true, Kalin);
		};
		Yay(1.f, FLinearColor(0.f, 0.f, 0.f, 0.65f), 12.f, LayerId);
		Yay(1.f, FLinearColor(0.35f, 0.33f, 0.28f, 0.9f), 6.f, LayerId + 1);
		if (Oran > 0.01f)
		{
			Yay(Oran, FLinearColor(1.f, 0.82f, 0.38f, 1.f), 8.f, LayerId + 2);
		}
		return LayerId + 3;
	}
};

// 20.12: düşmanları (kız, bebek, halüsyon kızı) oyun sırasında kaldırır. Harita verisine dokunmaz; 0 yapınca hepsi geri gelir.
static TAutoConsoleVariable<int32> CVarDusmanKapali(
	TEXT("mahzen.DusmanKapali"), 1,
	TEXT("1: kiz, bebek ve halusinasyon kizi oyun basinda kaldirilir (gerilmeden gezmek/test icin). 0: normal oyun. Yeni oyundan once ayarla."),
	ECVF_Default);

// 20.12: envanter açıkken ekran altı mesajı / ipucu / görev kartı gizlenir (18.12 kaydında envanter yazılarının üstüne biniyordu).
static bool EnvanterAcikMiGY(const UWorld* W)
{
	const APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
	if (!PC) { return false; }
	const FBoolProperty* P = FindFProperty<FBoolProperty>(PC->GetClass(), TEXT("EnvanterAcikMi"));
	return P && P->GetPropertyValue_InContainer(PC);
}

void AGorevYoneticisi::YerelMesaj(const FString& Mesaj, bool bBasarili)
{
	TWeakObjectPtr<AGorevYoneticisi> Zayif(this);
	UyariTekil::Ac(TEXT("Gorev"), [Zayif]() { if (Zayif.IsValid()) { Zayif->MesajBitisi = 0.0; } });
	MesajYazisi = FText::FromString(Mesaj);
	MesajRengi = bBasarili ? FLinearColor(0.98f, 0.80f, 0.30f) : FLinearColor(0.95f, 0.22f, 0.18f);
	MesajBitisi = FPlatformTime::Seconds() + FMath::Clamp(3.0 + Mesaj.Len() * 0.05, 3.0, 9.0);   // uzun metin daha uzun kalır (20.12: 16 sn -> 9 sn tavan; 18.12 kaydında 13 sn ekranda kalıyordu)
}

void AGorevYoneticisi::IpucuKur()
{
	if (IpucuWidget.IsValid() || !GEngine || !GEngine->GameViewport)
	{
		return;
	}
	const FSlateFontInfo Kalin = FCoreStyle::GetDefaultFontStyle("Bold", 21);   // 07.12: hedef satiri buyutuldu (15 Regular cok kucuktu)
	UFont* MesajFontNesnesi = LoadObject<UFont>(nullptr, TEXT("/Game/Mahzen/UI/F_Mahzen.F_Mahzen"));
	const FSlateFontInfo MesajFontu = MesajFontNesnesi ? FSlateFontInfo(MesajFontNesnesi, 28) : FCoreStyle::GetDefaultFontStyle("Regular", 26);
	IpucuWidget = SNew(SBox)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(0.f, 0.f, 0.f, 120.f))
		.Visibility(EVisibility::HitTestInvisible)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
			[
				// Devour tarzı altyazı (29.11): kutu/şerit yok; alt ortada sade, gölgeli, daktilo/serif yazı. Başarısızlıkta hafif kırmızı tonlu.
				SNew(SBox).MaxDesiredWidth(1100.f)
				[
					SNew(STextBlock)
					.Font(MesajFontu)
					.AutoWrapText(true)
					.Justification(ETextJustify::Center)
					.ShadowOffset(FVector2D(1.5f, 1.5f))
					.ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.95f))
					.ColorAndOpacity_Lambda([this]() { return FSlateColor(FMath::Lerp(FLinearColor(0.96f, 0.96f, 0.94f), MesajRengi, (MesajRengi.R > 0.9f && MesajRengi.G < 0.3f) ? 0.45f : 0.0f)); })
					.Text_Lambda([this]() { return MesajYazisi; })
					.Visibility_Lambda([this]() { return (MesajYazisi.IsEmpty() || FPlatformTime::Seconds() > MesajBitisi || EnvanterAcikMiGY(GetWorld())) ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
				]
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock)
				.Font(Kalin)
				.Justification(ETextJustify::Center)
				.ShadowOffset(FVector2D(1.f, 1.f))
				.ColorAndOpacity(FSlateColor(FLinearColor(0.93f, 0.89f, 0.80f)))
				.Text_Lambda([this]() { return IpucuYazisi; })
				.Visibility_Lambda([this]() { return (IpucuYazisi.IsEmpty() || EnvanterAcikMiGY(GetWorld())) ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
			]
		];
	GEngine->GameViewport->AddViewportWidgetContent(IpucuWidget.ToSharedRef(), 71);

	// Sol üst: sürekli "AMAÇ" kutusu (bulunduğun odanın ya da sıradaki görevin ilk eksik adımı).
	AmacWidget = SNew(SBox)
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Top)
		.Padding(FMargin(176.f, 22.f, 0.f, 0.f))   // pil göstergesinin (sol üst, "%100" yazısı dahil) sağında: üst üste binmesin

		.Visibility(EVisibility::HitTestInvisible)
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox"))
			.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.40f))   // koyu zemin: yazı arkada kaybolmaz
			.Padding(FMargin(0.f))
			.Visibility_Lambda([this]() { return EVisibility::Collapsed; })   // 27.11: sol ustteki AMAC kutusu kullanici istegiyle kaldirildi
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SBox).WidthOverride(6.f)[ SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox")).BorderBackgroundColor(FLinearColor(0.95f, 0.78f, 0.38f)) ]
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(16.f, 12.f, 20.f, 12.f)
				[
					SNew(SBox).MaxDesiredWidth(460.f)
					[
						SNew(STextBlock)
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 25))
						.AutoWrapText(true)
						.ShadowOffset(FVector2D(2.f, 2.f))
						.ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.9f))
						// Yeni amaçta birkaç saniye parlak, sonra hafifçe soluk.
						.ColorAndOpacity_Lambda([this]()
						{
							const float Yas = static_cast<float>(FPlatformTime::Seconds() - AmacDegisimZamani);
							const float Parlak = FMath::Clamp(1.f - (Yas - 3.f) / 4.f, 0.f, 1.f);   // 0-3 sn tam parlak, 3-7 sn soluklaşır
							const float K = FMath::Lerp(0.74f, 1.f, Parlak);
							return FSlateColor(FLinearColor(1.f * K, 0.90f * K, 0.62f * K, 1.f));
						})
						.Text_Lambda([this]() { return AmacYazisi; })
					]
				]
			]
		];
	GEngine->GameViewport->AddViewportWidgetContent(AmacWidget.ToSharedRef(), 70);

	// Beyaz köşe çerçevesi + nişan halkası (diğer etkileşimlerle aynı HUD): bakılan görev nesnesinin üstüne oturur.
	CerceveWidget = SNew(SEtkilesimIpucu);
	GEngine->GameViewport->AddViewportWidgetContent(CerceveWidget.ToSharedRef(), 69);

	// Basılı tutma ilerlemesi (ekran ortasının altı): daire şeklinde dolan gösterge + altında kısa etiket.
	TSharedRef<SDaireGosterge> Daire = SNew(SDaireGosterge);
	Daire->OranPtr = &IlerlemeOrani;
	IlerlemeWidget = SNew(SBox)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.Padding(FMargin(0.f, 190.f, 0.f, 0.f))
		.Visibility(EVisibility::HitTestInvisible)
		[
			SNew(SVerticalBox)
			.Visibility_Lambda([this]() { return IlerlemeYazisi.IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				Daire
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 6.f, 0.f, 0.f)
			[
				SNew(STextBlock)
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 14))
				.ShadowOffset(FVector2D(1.f, 1.f))
				.ColorAndOpacity(FSlateColor(FLinearColor(1.f, 0.95f, 0.75f)))
				.Text_Lambda([this]() { return IlerlemeYazisi; })
			]
		];
	GEngine->GameViewport->AddViewportWidgetContent(IlerlemeWidget.ToSharedRef(), 68);

	// Görev tamamlandı kartı (sağ kenar, kısa kayarak gelir).
	KartWidget = SNew(SBox)
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Top)
		.Padding(FMargin(0.f, 60.f, 20.f, 0.f))
		.Visibility(EVisibility::HitTestInvisible)
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox"))
			.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.40f))
			.Padding(FMargin(0.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SBox).WidthOverride(3.f)[ SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox")).BorderBackgroundColor(FLinearColor(0.45f, 0.85f, 0.45f)) ]
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(10.f, 6.f, 14.f, 6.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 14)).ColorAndOpacity(FSlateColor(FLinearColor(0.55f, 0.92f, 0.50f)))
						.Text_Lambda([this]() { return KartBaslik; })
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
					[
						SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 16)).ColorAndOpacity(FSlateColor(FLinearColor(0.96f, 0.93f, 0.85f)))
						.Text_Lambda([this]() { return KartAlt; })
					]
				]
			]
		];
	KartWidget->SetRenderOpacity(0.f);
	GEngine->GameViewport->AddViewportWidgetContent(KartWidget.ToSharedRef(), 73);

	// "Elektrik geldi" yazısı: ekranın üst üçte birinde, büyük ve tek başına.
	ElektrikWidget = SNew(SBox)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Top)
		.Padding(FMargin(0.f, 90.f, 0.f, 0.f))
		.Visibility(EVisibility::HitTestInvisible)
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox"))
			.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.35f))
			.Padding(FMargin(22.f, 9.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 22)).ColorAndOpacity(FSlateColor(FLinearColor(1.f, 0.86f, 0.52f)))
					.ShadowOffset(FVector2D(2.f, 2.f)).Text(FText::FromString(TEXT("ELEKTRİK GELDİ")))
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 8.f, 0.f, 0.f)
				[
					SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 14)).ColorAndOpacity(FSlateColor(FLinearColor(0.93f, 0.90f, 0.82f)))
					.Text(FText::FromString(TEXT("Binanın ışıkları teker teker yanıyor...")))
				]
			]
		];
	ElektrikWidget->SetRenderOpacity(0.f);
	GEngine->GameViewport->AddViewportWidgetContent(ElektrikWidget.ToSharedRef(), 74);

	// Ödül anı: kısa, ekran kenarından sıcak bir parlama.
	FlashWidget = SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox"))
		.BorderBackgroundColor(FLinearColor(1.f, 0.8f, 0.4f, 0.30f))
		.Visibility(EVisibility::HitTestInvisible);
	FlashWidget->SetRenderOpacity(0.f);
	GEngine->GameViewport->AddViewportWidgetContent(FlashWidget.ToSharedRef(), 66);
}

void AGorevYoneticisi::IpucuKaldir()
{
	if (IpucuWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(IpucuWidget.ToSharedRef());
	}
	if (IlerlemeWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(IlerlemeWidget.ToSharedRef());
	}
	IlerlemeWidget.Reset();
	KilitKapat();
	NotPaneliKapat();
	CilaWidgetKaldir();
	for (TSharedPtr<SWidget>* Wd : { &KartWidget, &ElektrikWidget, &FlashWidget })
	{
		if (Wd->IsValid() && GEngine && GEngine->GameViewport) { GEngine->GameViewport->RemoveViewportWidgetContent(Wd->ToSharedRef()); }
		Wd->Reset();
	}
	if (CerceveWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(CerceveWidget.ToSharedRef());
	}
	CerceveWidget.Reset();
	if (AmacWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(AmacWidget.ToSharedRef());
	}
	AmacWidget.Reset();
	IpucuWidget.Reset();
}

// ---- Devour tarzi esya alma bildirimi (06.12): sag altta, iki ince cizgi arasinda anahtar simgesi + ad (videodan olculdu:
// ~0.5 sn belirir, ~4.2 sn kalir, ~0.7 sn solar; kaymaz). Durum fonksiyon-yerel statik: yeni uye/UPROPERTY yok (Live Coding uyumlu).
namespace
{
	class SAnahtarSimge : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SAnahtarSimge) {}
		SLATE_END_ARGS()
		void Construct(const FArguments&) {}
		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& G, const FSlateRect& Kes, FSlateWindowElementList& Out, int32 LayerId, const FWidgetStyle& Stil, bool bParentEnabled) const override
		{
			const FLinearColor Renk = FLinearColor(0.92f, 0.92f, 0.89f, 0.95f) * Stil.GetColorAndOpacityTint();
			const FVector2f Orta(29.f, 17.f);
			const float A = FMath::DegreesToRadians(-28.f);
			auto Don = [&](float X, float Y)
			{
				const float dx = X - Orta.X, dy = Y - Orta.Y;
				return Orta + FVector2f(dx * FMath::Cos(A) - dy * FMath::Sin(A), dx * FMath::Sin(A) + dy * FMath::Cos(A));
			};
			TArray<FVector2f> Halka;
			for (int32 i = 0; i <= 20; ++i)
			{
				const float Aci = i * (2.f * PI / 20.f);
				Halka.Add(Don(9.f + FMath::Cos(Aci) * 6.5f, 17.f + FMath::Sin(Aci) * 6.5f));
			}
			TArray<FVector2f> Govde; Govde.Add(Don(15.5f, 17.f)); Govde.Add(Don(51.f, 17.f));
			TArray<FVector2f> Dis1; Dis1.Add(Don(43.f, 17.f)); Dis1.Add(Don(43.f, 26.f));
			TArray<FVector2f> Dis2; Dis2.Add(Don(49.f, 17.f)); Dis2.Add(Don(49.f, 23.f));
			const FPaintGeometry PG = G.ToPaintGeometry();
			FSlateDrawElement::MakeLines(Out, LayerId, PG, Halka, ESlateDrawEffect::None, Renk, true, 2.2f);
			FSlateDrawElement::MakeLines(Out, LayerId, PG, Govde, ESlateDrawEffect::None, Renk, true, 2.2f);
			FSlateDrawElement::MakeLines(Out, LayerId, PG, Dis1, ESlateDrawEffect::None, Renk, true, 2.2f);
			FSlateDrawElement::MakeLines(Out, LayerId, PG, Dis2, ESlateDrawEffect::None, Renk, true, 2.2f);
			return LayerId + 1;
		}
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(60.0, 40.0); }
	};

	struct FAnahtarBildirim2
	{
		TSharedPtr<SBox> Kok;
		const UGameViewportClient* VP = nullptr;
		FString Yazi;
		FString Kat;
		double Basla = -100.0;
		const APawn* Izlenen = nullptr;
		TArray<FString> Onceki;
	};
	FAnahtarBildirim2& AnahtarBildirimDurumu2() { static FAnahtarBildirim2 D; return D; }

	TArray<FString> AnahtarCantasiOkuB(const APawn* P)
	{
		TArray<FString> Sonuc;
		if (!P) { return Sonuc; }
		if (const FArrayProperty* Dizi = FindFProperty<FArrayProperty>(P->GetClass(), TEXT("anahtarcantası")))
		{
			if (const FStrProperty* Eleman = CastField<FStrProperty>(Dizi->Inner))
			{
				FScriptArrayHelper Yardim(Dizi, Dizi->ContainerPtrToValuePtr<void>(P));
				for (int32 i = 0; i < Yardim.Num(); ++i) { Sonuc.Add(Eleman->GetPropertyValue(Yardim.GetRawPtr(i))); }
			}
		}
		return Sonuc;
	}

	void AnahtarBildirimiGuncelle(const APawn* Pawn)
	{
		FAnahtarBildirim2& D = AnahtarBildirimDurumu2();
		if (!Pawn || !GEngine || !GEngine->GameViewport) { return; }
		if (!D.Kok.IsValid() || D.VP != GEngine->GameViewport)
		{
			UFont* F = LoadObject<UFont>(nullptr, TEXT("/Game/Mahzen/UI/F_Mahzen.F_Mahzen"));
			const FSlateFontInfo Font = F ? FSlateFontInfo(F, 30) : FCoreStyle::GetDefaultFontStyle("Regular", 28);
			const FSlateFontInfo KucukFont = F ? FSlateFontInfo(F, 21) : FCoreStyle::GetDefaultFontStyle("Regular", 20);
			auto Cizgi = []() -> TSharedRef<SWidget>
			{
				return SNew(SBox).HeightOverride(1.5f)
				[
					SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox")).BorderBackgroundColor(FLinearColor(0.88f, 0.88f, 0.85f, 0.60f))
				];
			};
			FAnahtarBildirim2* Dp = &D;
			D.Kok = SNew(SBox).HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(FMargin(48.f, 0.f, 0.f, 142.f)).Visibility(EVisibility::HitTestInvisible)
			[
				SNew(SBox).WidthOverride(430.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[ Cizgi() ]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox")).BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.f)).Padding(FMargin(0.f, 26.f, 0.f, 28.f))
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(34.f, 0.f, 6.f, 0.f))[ SNew(SAnahtarSimge) ]
							+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).HAlign(HAlign_Fill).Padding(FMargin(4.f, 0.f, 26.f, 0.f))
							[
								SNew(SVerticalBox)
								+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
								[
									SNew(STextBlock).Font(KucukFont).Justification(ETextJustify::Center).ColorAndOpacity(FSlateColor(FLinearColor(0.78f, 0.77f, 0.74f)))
									.ShadowOffset(FVector2D(1.f, 1.f)).ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.9f))
									.Visibility_Lambda([Dp]() { return Dp->Kat.IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
									.Text_Lambda([Dp]() { return FText::FromString(Dp->Kat); })
								]
								+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0.f, 3.f, 0.f, 0.f))
								[
									SNew(STextBlock).Font(Font).AutoWrapText(true).Justification(ETextJustify::Center).ColorAndOpacity(FSlateColor(FLinearColor(0.93f, 0.92f, 0.89f)))
									.ShadowOffset(FVector2D(1.5f, 1.5f)).ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.9f))
									.Text_Lambda([Dp]() { return FText::FromString(Dp->Yazi); })
								]
							]
						]
					]
					+ SVerticalBox::Slot().AutoHeight()[ Cizgi() ]
				]
			];
			D.Kok->SetRenderOpacity(0.f);
			GEngine->GameViewport->AddViewportWidgetContent(D.Kok.ToSharedRef(), 72);
			D.VP = GEngine->GameViewport;
		}
		// yeni giren anahtar? (oyun/olu yeniden basladiginda taban yeniden alinir, acilista bildirim cikmaz)
		const TArray<FString> Simdi = AnahtarCantasiOkuB(Pawn);
		if (D.Izlenen != Pawn) { D.Izlenen = Pawn; D.Onceki = Simdi; }
		else
		{
			// 17.12: yalnız YENİ İSİM değil, aynı isimden her yeni eşya bildirilsin (ikinci çakmak gazı, ikinci pil sessiz kalıyordu).
			// Çakmağın adı gaza göre değişir ("Çakmak (3)"), bu yüzden hepsi "Çakmak" sayılır; gaz kullanınca sahte bildirim çıkmaz.
			auto NormAd = [](const FString& A) -> FString
			{
				return (A.StartsWith(TEXT("Çakmak (")) || A.StartsWith(TEXT("çakmak ("))) ? FString(TEXT("Çakmak")) : A;
			};
			TMap<FString, int32> OncekiSay, SimdiSay;
			for (const FString& O : D.Onceki) { OncekiSay.FindOrAdd(NormAd(O))++; }
			for (const FString& S : Simdi) { SimdiSay.FindOrAdd(NormAd(S))++; }
			for (const FString& Ad : Simdi)
			{
				const FString Nk = NormAd(Ad);
				if (!Ad.IsEmpty() && SimdiSay.FindRef(Nk) > OncekiSay.FindRef(Nk))
				{
					SimdiSay.FindOrAdd(Nk) = OncekiSay.FindRef(Nk);   // bu isim için bir kez bildir
					FString Y = Ad;
					Y.ReplaceInline(TEXT("mührü"), TEXT("laneti"), ESearchCase::IgnoreCase);
					if (Y.StartsWith(TEXT("Çakmak (")) || Y.StartsWith(TEXT("çakmak ("))) { Y = TEXT("Çakmak"); }
					D.Kat.Reset();
					// 20.12: kullanıcı isteği: eşya neyse adı yazılsın (anahtar, lanet, çakmak, gaz, pil...). 18.12'deki genel "Anahtar"/"Lanet"/"Eşya" metni kaldırıldı.
					// "1. Kat " öneki küçük satıra (D.Kat) alınır, kalan ad büyük yazılır.
					if (Y.Len() > 7 && FChar::IsDigit(Y[0]) && Y.Mid(1, 6) == TEXT(". Kat "))
					{
						D.Kat = Y.Left(6);
						Y = Y.Mid(7);
					}
					if (Y.IsEmpty()) { Y = TEXT("Eşya"); }
					TCHAR& Ilk = Y[0];
					Ilk = (Ilk == TEXT('i')) ? TEXT('İ') : FChar::ToUpper(Ilk);
					D.Yazi = Y;
					D.Basla = FPlatformTime::Seconds();
				}
			}
			D.Onceki = Simdi;
		}
		const double T = FPlatformTime::Seconds() - D.Basla;
		float O = 0.f;
		if (T >= 0.0 && T < 0.5) { O = static_cast<float>(T / 0.5); }
		else if (T >= 0.5 && T < 4.7) { O = 1.f; }
		else if (T >= 4.7 && T < 5.4) { O = 1.f - static_cast<float>((T - 4.7) / 0.7); }
		D.Kok->SetRenderOpacity(UEnvanterEkrani::Aktif() ? 0.f : O);   // 23.12: envanterin ustune binmesin
	}
}

// ---- 06.12 yonlendirme: sag ustte "MUHUR n / N" sayaci, ilk anahtar / ilk muhur ipuclari, muhur ani bildirimi.
// Durum fonksiyon-yerel statik (Live Coding uyumlu; yeni uye/UPROPERTY yok).
namespace
{
	struct FOgretmen3
	{
		TSharedPtr<SBox> Sayac;
		const UGameViewportClient* VP = nullptr;
		FString Yazi;
		const APawn* Izlenen = nullptr;
		TArray<FString> Onceki;
		bool bIlkAnahtar = false;
		bool bIlkMuhur = false;
		int32 SonMuhurlenen = -1;
		double SonOlcum = -100.0;
		double ParlaZamani = -100.0;
	};
	FOgretmen3& Ogretmen3Durumu() { static FOgretmen3 D; return D; }

	void OgretmenGuncelle(AGorevYoneticisi* GY, const APawn* Pawn)
	{
		FOgretmen3& D = Ogretmen3Durumu();
		if (!GY || !Pawn || !GEngine || !GEngine->GameViewport) { return; }
		if (!D.Sayac.IsValid() || D.VP != GEngine->GameViewport)
		{
			UFont* F = LoadObject<UFont>(nullptr, TEXT("/Game/Mahzen/UI/F_Mahzen.F_Mahzen"));
			const FSlateFontInfo Font = F ? FSlateFontInfo(F, 24) : FCoreStyle::GetDefaultFontStyle("Regular", 22);
			FOgretmen3* Dp = &D;
			D.Sayac = SNew(SBox).HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(FMargin(0.f, 26.f, 44.f, 0.f)).Visibility(EVisibility::HitTestInvisible)
			[
				SNew(STextBlock).Font(Font).ColorAndOpacity(FSlateColor(FLinearColor(0.90f, 0.89f, 0.85f)))
				.ShadowOffset(FVector2D(1.5f, 1.5f)).ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.9f))
				.Text_Lambda([Dp]() { return FText::FromString(Dp->Yazi); })
			];
			D.Sayac->SetRenderOpacity(0.f);
			GEngine->GameViewport->AddViewportWidgetContent(D.Sayac.ToSharedRef(), 71);
			D.VP = GEngine->GameViewport;
		}
		const double Simdi = FPlatformTime::Seconds();
		if (D.Izlenen != Pawn) { D.Izlenen = Pawn; D.Onceki = AnahtarCantasiOkuB(Pawn); D.SonMuhurlenen = -1; }
		// ilk anahtar / ilk muhur ipucu (oyun basina bir kez)
		const TArray<FString> Simdiki = AnahtarCantasiOkuB(Pawn);
		for (const FString& Ad : Simdiki)
		{
			if (Ad.IsEmpty() || D.Onceki.Contains(Ad)) { continue; }
			static bool bIlkCakmak = false;   // yalniz bu oturum: ilk cakmak mesaji bir kez (D yapisina alan eklemek tam derleme ister)
			if (Ad.Contains(TEXT("mühr"), ESearchCase::IgnoreCase) || Ad.Contains(TEXT("buhurdan"), ESearchCase::IgnoreCase))
			{
				if (!D.bIlkMuhur)
				{
					D.bIlkMuhur = true;
					GY->YerelMesaj(TEXT("Bir lanet buldun. Bir kapının dışındaki askılığa asıp çakmakla yakarsan oda lanetlenir.\nBütün odaları lanetlemelisin, ama kendini içeride bırakma."), true);
				}
			}
			else if (Ad.Contains(TEXT("akmak"), ESearchCase::IgnoreCase))
			{
				if (!bIlkCakmak)
				{
					bIlkCakmak = true;
					GY->YerelMesaj(TEXT("Çakmağın gazı yok. Gaz bul, envanterden (I) çakmağa doldur."), true);
				}
			}
			else if (!D.bIlkAnahtar)
			{
				D.bIlkAnahtar = true;
				GY->YerelMesaj(TEXT("Bu anahtar bir kapıyı açar.\nKilitli kapılar kendi anahtarını ister."), true);
			}
		}
		D.Onceki = Simdiki;
		// sayac: yarim saniyede bir olc
		if (Simdi - D.SonOlcum > 0.5)
		{
			D.SonOlcum = Simdi;
			const int32 Muh = UMahzenHarita::MuhurlenenSayisi(GY);
			const int32 Top = UMahzenHarita::ToplamMuhurSayisi(GY);
			D.Yazi = Top > 0 ? FString::Printf(TEXT("LANETLİ ODA  %d / %d"), Muh, Top) : FString();
			if (D.SonMuhurlenen >= 0 && Muh > D.SonMuhurlenen)
			{
				D.ParlaZamani = Simdi;
				GY->YerelMesaj(FString::Printf(TEXT("Oda lanetlendi. %d/%d"), Muh, Top), true);
			}
			D.SonMuhurlenen = Muh;
			// 23.12: son 4 lanette 2 dk ilerleme yoksa lanetlenmemis bir odanin adini soyle (sirayla).
			static double SonIlerleme = 0.0;
			static int32 SonSayi = -1, Sira = 0;
			if (Muh != SonSayi || Simdi < SonIlerleme) { SonSayi = Muh; SonIlerleme = Simdi; }
			if (Top > 0 && Top - Muh > 0 && Top - Muh <= 4 && Simdi - SonIlerleme > 120.0)
			{
				SonIlerleme = Simdi;
				TSet<FString> Tum, Yanan;
				for (TActorIterator<AActor> It(GY->GetWorld()); It; ++It)
				{
					const AActor* A = *It;
					if (!A->GetClass()->GetName().StartsWith(TEXT("bp_kap"))) { continue; }
					const FStrProperty* AP = FindFProperty<FStrProperty>(A->GetClass(), TEXT("GerekliMuhurAdi"));
					const FString Ad = AP ? AP->GetPropertyValue_InContainer(A) : FString();
					if (Ad.IsEmpty()) { continue; }
					Tum.Add(Ad);
					const FBoolProperty* MP = FindFProperty<FBoolProperty>(A->GetClass(), TEXT("bMuhurlenmis"));
					if (MP && MP->GetPropertyValue_InContainer(A)) { Yanan.Add(Ad); }
				}
				TArray<FString> Kalan = Tum.Difference(Yanan).Array();
				Kalan.Sort();
				if (Kalan.Num() > 0)
				{
					FString Oda = Kalan[Sira++ % Kalan.Num()];
					Oda.RemoveFromEnd(TEXT(" mührü"));
					GY->YerelMesaj(FString::Printf(TEXT("İpucu: henüz lanetlenmeyen oda: %s. (Kalan %d)"), *Oda, Top - Muh), true);
				}
			}
		}
		const float Parla = FMath::Clamp(1.f - static_cast<float>((Simdi - D.ParlaZamani) / 3.0), 0.f, 1.f);
		D.Sayac->SetRenderOpacity(D.Yazi.IsEmpty() || EtkilesimIpucuYardim::MenuAcik(GY->GetWorld()) ? 0.f : 0.78f + 0.22f * Parla);
	}
}

void AGorevYoneticisi::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UWorld* W = GetWorld();
	if (!W || W->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	if (NotWidget.IsValid())
	{
		const float T = FMath::Clamp(static_cast<float>((FPlatformTime::Seconds() - NotAcilisZamani) / 0.12), 0.f, 1.f);
		const float E = 1.f - FMath::Pow(1.f - T, 3.f);   // yumuşak yavaşlayan açılış
		NotWidget->SetRenderOpacity(E);
		if (NotArka.IsValid()) { NotArka->SetRenderOpacity(E); }
	}
	FText Yeni;
	const APlayerController* PC = UGameplayStatics::GetPlayerController(W, 0);
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (Pawn && UOyunDurumu::Mod() == EOyunModu::Oynanis)
	{
		UElBileseni::Garanti(Pawn);   // MetaHuman kolları/elleri (yerel oyuncu)
		for (TActorIterator<APawn> It(W); It; ++It)
		{
			APawn* Dijer = *It;
			if (Dijer && Dijer != Pawn && Dijer->GetPlayerState())
			{
				UMhBeden::Garanti(Dijer);   // co-op: diger oyuncular tam govdeli insan olarak gorunur
			}
		}
		UKameraHissi::Garanti(Pawn);   // yürüme sallanması, nefes, koşu FOV
		AnahtarBildirimiGuncelle(Pawn);   // Devour tarzı anahtar alma bildirimi (sağ alt)
		OgretmenGuncelle(this, Pawn);   // hedef sayacı, ilk anahtar/mühür ipuçları, mühür anı
		UMhBeden::Garanti(Pawn);   // tam gövde MetaHuman + UAL animasyonları
		if (const AGorevNesnesi* N = NisanAlinan(Pawn))
		{
			// Alt yazı KAPALI: ad + eylem + tuş, nişan çerçevesinin etiketinde (SEtkilesimIpucu) zaten yazılı; çift yazı olmasın.
			if (SonNisanKimligi != N->Kimlik)
			{
				SonNisanKimligi = N->Kimlik;
				UE_LOG(LogGorev, Log, TEXT("GOREV nisan: %s"), *N->Kimlik.ToString());
			}
		}
		else
		{
			SonNisanKimligi = NAME_None;
		}
	}
	IpucuYazisi = Yeni;

	// Beyaz çerçeve: bakılan görev nesnesinin ekran izdüşümü (biraz genişletilmiş); alt metin yerine adı+eylemi HUD yazar.
	if (CerceveWidget.IsValid())
	{
		const AGorevNesnesi* Hedef = (Pawn && UOyunDurumu::Mod() == EOyunModu::Oynanis) ? NisanAlinan(Pawn) : nullptr;
		FBox2D Kutu(ForceInit);
		bool bKutu = false;
		int32 VX = 0, VY = 0;
		if (PC)
		{
			PC->GetViewportSize(VX, VY);
		}
		if (Hedef && PC)
		{
			bKutu = EtkilesimIpucuYardim::BilesenKutusu(const_cast<APlayerController*>(PC), Hedef->GovdeBilesen(), Kutu);
			if (bKutu)
			{
				Kutu.Min -= FVector2D(14.0, 14.0);   // küçük nesnelerde (topuz, düğme) çerçeve rahat görünsün
				Kutu.Max += FVector2D(14.0, 14.0);
			}
		}
		const FString Tus = Hedef ? Hedef->GerekenTus() : FString();
		CerceveWidget->Ayarla(Hedef != nullptr, bKutu, Kutu, FVector2D(VX, VY), Hedef ? Hedef->Isim.ToString() : FString(), Hedef ? Hedef->EylemMetni() : FString(), Tus, DeltaSeconds, (Hedef && Pawn) ? static_cast<float>(FVector::Dist(Pawn->GetActorLocation(), Hedef->GetActorLocation())) : 0.f);
	}

	// --- Basılı tutma / fener ile gizli yazı / şifre paneli sonucu (yerel oyuncu) ---
	{
		const double Simdi = FPlatformTime::Seconds();
		AGorevNesnesi* Bakilan = (Pawn && UOyunDurumu::Mod() == EOyunModu::Oynanis && !KilitWidget.IsValid()) ? NisanAlinan(Pawn) : nullptr;
		FString Ilerleme;
		// Daire göstergesi oranı IlerlemeOrani'ndan okur; yazı yalnız kısa etiket + yüzde.
		auto Cubuk = [this](float O, const TCHAR* Ad) -> FString
		{
			IlerlemeOrani = FMath::Clamp(O, 0.f, 1.f);
			return FString::Printf(TEXT("%s  %d%%"), Ad, FMath::RoundToInt(IlerlemeOrani * 100.f));
		};
		auto Gonder = [&](AGorevNesnesi* Hedef)
		{
			if (UEtkilesimSunucu* ES = Pawn ? Pawn->FindComponentByClass<UEtkilesimSunucu>() : nullptr)
			{
				ES->GorevKullan(Hedef);
			}
			else if (Pawn && Pawn->HasAuthority())
			{
				Hedef->SunucuKullan(Pawn);
			}
		};

		// basılı tutma: tuş basılı + aynı nesneye bakılıyor olmalı
		if (TutNesne.IsValid())
		{
			AGorevNesnesi* TN = TutNesne.Get();
			if (!bTusBasili || Bakilan != TN)
			{
				if (TN->Durum == 0) { TN->YerelIlerleme = -1.f; }
				TutNesne.Reset();
				TutSure = 0.f;
			}
			else
			{
				TutSure += DeltaSeconds;
				const float O = FMath::Clamp(TutSure / FMath::Max(0.3f, TN->BasiliSure), 0.f, 1.f);
				TN->YerelIlerleme = O;
				Ilerleme = Cubuk(O, TEXT("Basılı tut"));
				if (O >= 1.f)
				{
					Gonder(TN);
					TutNesne.Reset();
					bTusBasili = false;
					TutSure = 0.f;
					Ilerleme.Reset();
				}
			}
		}

		// gizli yazı: fener açık + nesneye bakılıyor → süre dolunca ortaya çıkar
		bool bGizliOnKosul = Bakilan && Bakilan->Tur == EGorevTuru::Gizli && Bakilan->Durum == 0 && UElBileseni::FenerAcik(Pawn);
		if (bGizliOnKosul)
		{
			for (const FName& B : Bakilan->GerekenBayraklar)
			{
				if (!BayrakVar(B)) { bGizliOnKosul = false; break; }
			}
		}
		if (bGizliOnKosul)
		{
			if (GizliNesne != Bakilan) { GizliNesne = Bakilan; GizliSure = 0.f; }
			GizliSure += DeltaSeconds;
			const float O = FMath::Clamp(GizliSure / FMath::Max(0.3f, Bakilan->BasiliSure), 0.f, 1.f);
			if (Ilerleme.IsEmpty()) { Ilerleme = Cubuk(O, TEXT("Yazı belirginleşiyor")); }
			if (O >= 1.f)
			{
				Gonder(Bakilan);
				GizliSure = -4.f;   // sunucudan yanıt gelene kadar tekrar göndermesin
			}
		}
		else
		{
			GizliNesne.Reset();
			if (GizliSure > 0.f) { GizliSure = 0.f; }
		}
		IlerlemeYazisi = FText::FromString(Ilerleme);

		// şifre paneli: doğruysa kapan, yanlışsa mesaj
		if (KilitWidget.IsValid())
		{
			AGorevNesnesi* KN = KilitNesne.Get();
			if (!KN || KN->Durum > 0)
			{
				if (KN) { KartGoster(TEXT("KİLİT AÇILDI"), KN->Isim.ToString(), true); }
				KilitKapat();
			}
			else if (KilitGonderZamani > 0.0 && Simdi - KilitGonderZamani > 1.0)
			{
				TSharedPtr<SGorevKilidi> K = StaticCastSharedPtr<SGorevKilidi>(KilitWidget);
				K->Temizle();
				K->MesajYaz(TEXT("Yanlış kod."), false);
				KilitGonderZamani = -1.0;
			}
		}
	}

	// Oyuna başlayınca bir kez: amaç ve yardım nerede.
	if (Pawn && UOyunDurumu::Mod() == EOyunModu::Oynanis && !bBaslangicMesaji)
	{
		OynanisSuresi += DeltaSeconds;
		if (OynanisSuresi > 8.f)
		{
			bBaslangicMesaji = true;
			// 31.12: evin görevi yalnız evde yazılır; Karakol'da da çıkıp oyuncuya yanlış amaç söylüyordu.
			if (UAudioFunctionLibrary::HaritaNo(this) <= 0) YerelMesaj(TEXT("Bu evi susturmak için bütün odaları lanetle.\nÇakmak ve lanetleri bul; laneti kapının dışındaki askılığa as ve çakmakla yak. Kıza yakalanma.\nTaşıdıkların için I tuşuna bas."), true);
			MesajBitisi = FPlatformTime::Seconds() + 8.0;   // 20.12: 12 sn -> 8 sn (3:41 kaydında 16 sn ekranda kalıyordu)
		}
	}

	// 20.12: mahzen.DusmanKapali=1 iken kız, rahatsız bebek ve halüsyon kızı her saniye taranıp yok edilir (BP zamanlayıcıları/ölüm denetimi de onlarla gider).
	if (CVarDusmanKapali.GetValueOnGameThread() != 0 && GetWorld() && GetWorld()->GetNetMode() != NM_Client)
	{
		static double SSonDusmanTarama = 0.0;
		const double Simdi2 = FPlatformTime::Seconds();
		if (Simdi2 - SSonDusmanTarama > 1.0)
		{
			SSonDusmanTarama = Simdi2;
			TArray<AActor*> Silinecek;
			for (TActorIterator<AActor> It(GetWorld()); It; ++It)
			{
				const FString Sinif = It->GetClass()->GetName();
				if (Sinif.Contains(TEXT("kızyurume"), ESearchCase::IgnoreCase) || Sinif.Contains(TEXT("RahatsizBebek"), ESearchCase::IgnoreCase) || Sinif.Contains(TEXT("HalusinasyonKiz"), ESearchCase::IgnoreCase))
				{
					Silinecek.Add(*It);
				}
			}
			for (AActor* A : Silinecek)
			{
				UE_LOG(LogTemp, Log, TEXT("DusmanKapali: %s kaldirildi."), *A->GetName());
				A->Destroy();
			}
		}
	}

	// 20.12: İLK ANAHTAR İPUCU. 18.12 ve 20.12 kayıtlarında oyuncu dakikalarca çekmece arıyor, ilk oda anahtarının
	// koridorda durduğunu bilmiyordu. 90 sn içinde oda anahtarı (güvenlik hariç) çantaya girmezse yönünü söyler (en çok 3 kez, 75 sn arayla).
	{
		static const APawn* SIpucuPawn = nullptr;
		static double SOyunSn = 0.0;
		static int32 SIpucuSayisi = 0;
		if (Pawn != SIpucuPawn) { SIpucuPawn = Pawn; SOyunSn = 0.0; SIpucuSayisi = 0; }
		if (Pawn && UOyunDurumu::Mod() == EOyunModu::Oynanis && SIpucuSayisi < 3)
		{
			SOyunSn += DeltaSeconds;
			if (SOyunSn > 90.0 + 75.0 * SIpucuSayisi)
			{
				++SIpucuSayisi;
				bool bOdaAnahtariVar = false;
				for (const FString& Ad : AnahtarCantasiOkuB(Pawn))
				{
					if (Ad.Contains(TEXT("anahtar"), ESearchCase::IgnoreCase) && !Ad.Contains(TEXT("güvenlik"), ESearchCase::IgnoreCase)) { bOdaAnahtariVar = true; }
				}
				UWorld* Dunya = GetWorld();
				UMahzenHaritaAltSistemi* Harita = Dunya ? Dunya->GetSubsystem<UMahzenHaritaAltSistemi>() : nullptr;
				if (bOdaAnahtariVar)
				{
					SIpucuSayisi = 3;   // artık gerek yok
				}
				else if (Harita && Harita->Hazir())
				{
					const AActor* EnYakin = nullptr;
					double EnYakinUzak = TNumericLimits<double>::Max();
					for (TActorIterator<AActor> It(Dunya); It; ++It)
					{
						const AActor* A = *It;
						if (!A->GetClass()->GetName().Contains(TEXT("bm_key"), ESearchCase::IgnoreCase)) { continue; }
						FString Ad;
						if (const FProperty* P = A->GetClass()->FindPropertyByName(FName(TEXT("anahtarısmı")))) { P->ExportText_InContainer(0, Ad, A, A, nullptr, PPF_None); }
						if (!Ad.Contains(TEXT("anahtar"), ESearchCase::IgnoreCase) || Ad.Contains(TEXT("güvenlik"), ESearchCase::IgnoreCase)) { continue; }
						if (!Harita->BolgeAdi(Harita->BolgeNo(A->GetActorLocation())).Contains(TEXT("oridor"), ESearchCase::IgnoreCase)) { continue; }   // yalnız koridordakiler: kilitli odadakini göstermek yanıltır
						const double Uzak = FVector::Dist2D(A->GetActorLocation(), Pawn->GetActorLocation());
						if (Uzak < EnYakinUzak) { EnYakinUzak = Uzak; EnYakin = A; }
					}
					if (EnYakin)
					{
						const FVector Fark = EnYakin->GetActorLocation() - Pawn->GetActorLocation();
						const float HedefYaw = FMath::RadiansToDegrees(FMath::Atan2(Fark.Y, Fark.X));
						const AController* Kontrol = Pawn->GetController();
						const float Goreli = FRotator::NormalizeAxis(HedefYaw - (Kontrol ? Kontrol->GetControlRotation().Yaw : Pawn->GetActorRotation().Yaw));
						const float Mutlak = FMath::Abs(Goreli);
						const TCHAR* Yon = Mutlak < 30.f ? TEXT("tam karşında") : Mutlak < 75.f ? (Goreli > 0.f ? TEXT("sağ önünde") : TEXT("sol önünde")) : Mutlak < 120.f ? (Goreli > 0.f ? TEXT("sağında") : TEXT("solunda")) : TEXT("arkanda");
						YerelMesaj(FString::Printf(TEXT("İpucu: ilk anahtar ana koridorda, %s, yaklaşık %d metre.\nMobilyanın üstüne, yanına ya da çekmecesine bak."), Yon, FMath::Max(1, FMath::RoundToInt(static_cast<float>(EnYakinUzak) / 100.f))), true);
					}
				}
			}
		}
	}

	// AMAÇ metni: yarım saniyede bir güncellenir; menü kipinde ve giriş sekansında gizli.
	const double Simdi = FPlatformTime::Seconds();
	if (Simdi - SonAmacZamani > 0.5)
	{
		SonAmacZamani = Simdi;
		AmacYazisi = (Pawn && UOyunDurumu::Mod() == EOyunModu::Oynanis) ? FText::FromString(AmacMetni(Pawn)) : FText::GetEmpty();
	}
	CilaYurut(Pawn, DeltaSeconds);
}

// ---- görünüm cilası (21.11) --------------------------------------------------------------

void AGorevYoneticisi::CilaWidgetKaldir()
{
	if (GEngine && GEngine->GameViewport)
	{
		if (NotSoluyor.IsValid()) { GEngine->GameViewport->RemoveViewportWidgetContent(NotSoluyor.ToSharedRef()); }
		if (NotArka.IsValid()) { GEngine->GameViewport->RemoveViewportWidgetContent(NotArka.ToSharedRef()); }
	}
	NotSoluyor.Reset();
	NotArka.Reset();
}

void AGorevYoneticisi::KartGoster(const FString& Baslik, const FString& Alt, bool bFlas)
{
	KartBaslik = FText::FromString(Baslik);
	KartAlt = FText::FromString(Alt);
	KartZamani = FPlatformTime::Seconds();
	if (bFlas) { FlashZamani = KartZamani; }
	if (UWorld* W = GetWorld())
	{
		if (USoundBase* Bs = LoadObject<USoundBase>(nullptr, TEXT("/Game/ResidentHorrorV1/Audio/WavFiles/WAV_ui-complete-243461.WAV_ui-complete-243461")))
		{
			UGameplayStatics::PlaySound2D(W, Bs, 0.55f);   // görev tamamlandı / kilit açıldı kısa onay sesi
		}
	}
}

namespace
{
	/** Koridor/hol ışığı mı: dolgu/koridor dekor ışıkları ada göre, lamba/avize/aplikler koridor dikdörtgenlerine göre (iki kat aynı x,y). */
	bool KoridorIsigiMi(const AActor* A)
	{
		if (!A) { return false; }
		const FString Ad = MzEtiket(A);
		// 25.11 (kullanıcı): elektrikle çalışabilecek HER ışık elektrik gelene kadar kapalı (koridor, oda, güvenlik odası, ekran ışıkları).
		// Hariç: oyuncu/ona bağlı ışıklar (fener), bebeğin feneri, alev ışıkları (mum/kandelabr/fener lambası), kırmızı alarm lambaları
		// (mod atmosferi yönetir), kamera sistemlerinin kendi ışıkları.
		// 30.11: "ElektrikDisi" etiketi = elektrikten bağımsız yanar (meşale/alev ışıkları). Ad editör etiketine bağlı olduğu için paketli oyunda boş döner; etiket paketli oyunda da çalışır.
		if (A->IsA<APawn>() || A->GetAttachParentActor() || A->ActorHasTag(TEXT("FenerObjesi")) || A->ActorHasTag(TEXT("ElektrikDisi"))
			|| Ad.StartsWith(TEXT("Fener")) || Ad.Contains(TEXT("Mum")) || Ad.Contains(TEXT("Kandelabr")) || Ad.Contains(TEXT("Candle")) || Ad.Contains(TEXT("Ates")))
		{
			return false;
		}
		const FString Sinif = A->GetClass()->GetName();
		if (Sinif.Contains(TEXT("Cctv")) || Sinif.Contains(TEXT("GuvenlikKamera")))
		{
			return false;
		}
		return true;
	}
}

bool GorevElektrikIsigiMi(const AActor* A) { return KoridorIsigiMi(A); }

namespace
{
	/** Elektrik için kapatılan ışıkların özgün şiddetleri (KorkuIsik/YesilIsik/IsikButcesi/ModAtmosferi gibi sistemler sıfırlamasın diye). */
	TMap<TWeakObjectPtr<const ULightComponent>, float> GElektrikHedef;
}

bool GorevElektrikHedefOku(const ULightComponent* L, float& Hedef)
{
	if (const float* H = L ? GElektrikHedef.Find(TWeakObjectPtr<const ULightComponent>(L)) : nullptr)
	{
		Hedef = *H;
		return true;
	}
	return false;
}

bool GorevElektrikVarMi(const UObject* Dunya)
{
	const AGorevYoneticisi* Y = Dunya ? AGorevYoneticisi::Bul(Dunya) : nullptr;
	return !Y || Y->ElektrikTamam();
}

bool AGorevYoneticisi::ElektrikTamam() const
{
	return BayrakVar(FName(TEXT("depo.tamam"))) && bElektrikOnceki && ElektrikIsiklari.Num() == 0 && FPlatformTime::Seconds() >= ElektrikKesikBitis;
}

void AGorevYoneticisi::ElektrikKesintisi(float Sure)
{
	ElektrikKesikBitis = FPlatformTime::Seconds() + Sure + 0.6;
}

void AGorevYoneticisi::MeshleriKapat()
{
	if (bMeshKapali) { return; }
	UMaterialInterface* Taban = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/GorevKit/MI_GK_Demir.MI_GK_Demir"));
	if (!Taban) { return; }
	UMaterialInstanceDynamic* Karanlik = UMaterialInstanceDynamic::Create(Taban, this);
	Karanlik->SetVectorParameterValue(TEXT("Renk"), FLinearColor(0.01f, 0.01f, 0.012f));
	Karanlik->SetScalarParameterValue(TEXT("Purus"), 0.85f);
	Karanlik->SetScalarParameterValue(TEXT("Metal"), 0.f);
	Karanlik->SetScalarParameterValue(TEXT("IsikGuc"), 0.f);
	for (FElektrikMesh& M : ElektrikMeshleri)
	{
		if (UMeshComponent* C = M.Bilesen.Get())
		{
			for (int32 i = 0; i < C->GetNumMaterials(); ++i) { C->SetMaterial(i, Karanlik); }
		}
	}
	bMeshKapali = true;
}

void AGorevYoneticisi::MeshleriAc(bool bTitreyerek)
{
	if (!bMeshKapali) { return; }
	for (FElektrikMesh& M : ElektrikMeshleri)
	{
		if (UMeshComponent* C = M.Bilesen.Get())
		{
			for (int32 i = 0; i < M.Orijinal.Num(); ++i) { C->SetMaterial(i, M.Orijinal[i].Get()); }
		}
	}
	bMeshKapali = false;
	(void)bTitreyerek;
}

void AGorevYoneticisi::KoridorIsiklariHazirla(bool bKapat)
{
	UWorld* W = GetWorld();
	if (!W) { return; }
	KoridorIsiklari.Reset();
	ElektrikMeshleri.Reset();
	bMeshKapali = false;
	GElektrikHedef.Reset();
	// Elektrikle çalışan emissive lamba/ekran/televizyon mesh'leri (ışık bileşeni olmasa da Lumen'de yansır): ada göre bulunur.
	static const TCHAR* EmissiveOnekler[] = { TEXT("LambaPanel"), TEXT("KirmiziLamba"), TEXT("Gv_Flor"), TEXT("Gv_TV"), TEXT("Gv_Ekrm"), TEXT("Gv_EkrE") };
	for (TActorIterator<AActor> It(W); It; ++It)
	{
		const FString Ad = MzEtiket(*It);
		bool bEmissive = false;
		for (const TCHAR* O : EmissiveOnekler) { if (Ad.StartsWith(O)) { bEmissive = true; break; } }
		if (!bEmissive) { continue; }
		TArray<UStaticMeshComponent*> Meshler;
		It->GetComponents<UStaticMeshComponent>(Meshler);
		for (UStaticMeshComponent* C : Meshler)
		{
			if (!C) { continue; }
			FElektrikMesh M;
			M.Bilesen = C;
			for (int32 i = 0; i < C->GetNumMaterials(); ++i) { M.Orijinal.Add(C->GetMaterial(i)); }
			ElektrikMeshleri.Add(M);
		}
	}
	if (bKapat) { MeshleriKapat(); }
	for (TActorIterator<AActor> It(W); It; ++It)
	{
		if (!KoridorIsigiMi(*It)) { continue; }
		TArray<UPointLightComponent*> Isiklar;
		It->GetComponents<UPointLightComponent>(Isiklar);
		for (UPointLightComponent* C : Isiklar)
		{
			if (C && C->Intensity > 0.f && !C->IsA<USpotLightComponent>())
			{
				FElektrikIsigi E;
				E.Bilesen = C;
				E.Hedef = C->Intensity;
				KoridorIsiklari.Add(E);
				GElektrikHedef.Add(TWeakObjectPtr<const ULightComponent>(C), C->Intensity);
				if (bKapat) { C->SetIntensity(0.f); }
			}
		}
	}
	UE_LOG(LogGorev, Log, TEXT("GOREV elektrikli isik: %d adet, emissive mesh: %d, %s"), KoridorIsiklari.Num(), ElektrikMeshleri.Num(), bKapat ? TEXT("kapatildi (elektrik yok)") : TEXT("acik"));
}

void AGorevYoneticisi::ElektrikBaslat(APawn* Pawn)
{
	UWorld* W = GetWorld();
	if (!W || !Pawn) { return; }
	TArray<TPair<float, ULightComponent*>> Liste;
	const FVector P = Pawn->GetActorLocation();
	if (KoridorIsiklari.Num() > 0)
	{
		// Kapalı tutulan koridor ışıkları: yakından uzağa dalga halinde, hepsi özgün şiddetine yanar.
		TArray<TPair<float, FElektrikIsigi>> Sirali;
		for (const FElektrikIsigi& K : KoridorIsiklari)
		{
			if (ULightComponent* C = K.Bilesen.Get()) { Sirali.Emplace(FVector::Dist(P, C->GetComponentLocation()), K); }
		}
		Sirali.Sort([](const TPair<float, FElektrikIsigi>& A, const TPair<float, FElektrikIsigi>& B) { return A.Key < B.Key; });
		ElektrikIsiklari.Reset();
		for (int32 i = 0; i < Sirali.Num(); ++i)
		{
			FElektrikIsigi E = Sirali[i].Value;
			E.Gecikme = 0.9f + 0.06f * FMath::Min(i, 70);
			E.bPatlar = (i == 6);   // bir lamba çırpınır ama sonunda yanar
			ElektrikIsiklari.Add(E);
		}
		if (USoundBase* Bs = LoadObject<USoundBase>(nullptr, TEXT("/Game/ResidentHorrorV1/Audio/WavFiles/WAV_LightFlicker02.WAV_LightFlicker02")))
		{
			UGameplayStatics::PlaySound2D(W, Bs, 0.9f);
		}
		ElektrikBaslangic = FPlatformTime::Seconds();
		MeshGeriZamani = ElektrikBaslangic + 1.0;   // emissive lamba/ekranlar ilk ışık dalgasıyla birlikte açılır
		UE_LOG(LogGorev, Log, TEXT("GOREV elektrik sekansi: %d lamba (koridor listesi)"), ElektrikIsiklari.Num());
		return;
	}
	for (TActorIterator<AActor> It(W); It; ++It)
	{
		const FString Ad = It->GetName();
		if (It->IsA<APawn>() || Ad.StartsWith(TEXT("Fener")) || Ad.StartsWith(TEXT("Gv_")) || Ad.StartsWith(TEXT("GVN")))
		{
			continue;
		}
		TArray<UPointLightComponent*> Isiklar;
		It->GetComponents<UPointLightComponent>(Isiklar);
		for (UPointLightComponent* C : Isiklar)
		{
			if (C && C->Intensity > 0.f && !C->IsA<USpotLightComponent>())
			{
				Liste.Emplace(FVector::Dist(P, C->GetComponentLocation()), C);
			}
		}
	}
	Liste.Sort([](const TPair<float, ULightComponent*>& A, const TPair<float, ULightComponent*>& B) { return A.Key < B.Key; });
	ElektrikIsiklari.Reset();
	const int32 Adet = FMath::Min(Liste.Num(), 56);
	for (int32 i = 0; i < Adet; ++i)
	{
		FElektrikIsigi E;
		E.Bilesen = Liste[i].Value;
		E.Hedef = Liste[i].Value->Intensity;
		E.Gecikme = 0.9f + 0.07f * i;       // anahtardan dışa doğru dalga
		E.bPatlar = (i == 6);               // bir lamba titreyip patlar
		Liste[i].Value->SetIntensity(0.f);  // önce kısa karanlık
		ElektrikIsiklari.Add(E);
	}
	if (USoundBase* Bs = LoadObject<USoundBase>(nullptr, TEXT("/Game/ResidentHorrorV1/Audio/WavFiles/WAV_LightFlicker02.WAV_LightFlicker02")))
	{
		UGameplayStatics::PlaySound2D(W, Bs, 0.9f);   // lambaların tak tak yanma sesi
	}
	ElektrikBaslangic = FPlatformTime::Seconds();
	UE_LOG(LogGorev, Log, TEXT("GOREV elektrik sekansi: %d lamba"), Adet);
}

void AGorevYoneticisi::CilaYurut(APawn* Pawn, float Dt)
{
	const double Simdi = FPlatformTime::Seconds();
	UWorld* W = GetWorld();
	APlayerController* PC = W ? UGameplayStatics::GetPlayerController(W, 0) : nullptr;
	const bool bOyun = Pawn && UOyunDurumu::Mod() == EOyunModu::Oynanis;

	// 1) Not paneli kapanırken yumuşakça solar.
	if (NotSoluyor.IsValid())
	{
		const float A = FMath::Clamp(1.f - static_cast<float>(Simdi - NotKapanisZamani) / 0.22f, 0.f, 1.f);
		NotSoluyor->SetRenderOpacity(A);
		if (NotArka.IsValid()) { NotArka->SetRenderOpacity(A); }
		if (A <= 0.f) { CilaWidgetKaldir(); }
	}

	// 2) Yeni amaç: kutu birkaç sn parlak kalır (renk lambda'sı AmacDegisimZamani'ndan okur).
	{
		const FString Metin = AmacYazisi.ToString();
		if (Metin != SonAmacMetni)
		{
			if (!Metin.IsEmpty()) { AmacDegisimZamani = Simdi; }
			SonAmacMetni = Metin;
		}
	}

	// 3) Biten görevler: yeni biten olunca kart + sayaç animasyonu.
	if (bOyun)
	{
		TSet<FString> Simdiki;
		for (const FGorevTanimi& T : Tablo())
		{
			bool bBitti = true;
			for (const FGorevAdimi& A : T.Adimlar)
			{
				if (!BayrakVar(FName(A.Bayrak))) { bBitti = false; break; }
			}
			if (bBitti) { Simdiki.Add(FString(T.Oda)); }
		}
		if (bBitenHazir)
		{
			for (const FString& Oda : Simdiki)
			{
				if (!BitenOdalar.Contains(Oda))
				{
					KartGoster(TEXT("GÖREV TAMAMLANDI"), FString::Printf(TEXT("%s   %d/%d"), *Oda, Simdiki.Num(), Tablo().Num()), true);
					SayacZamani = Simdi;
				}
			}
		}
		BitenOdalar = Simdiki;
		bBitenHazir = true;

		// Elektrik geldi: depo görevinin son bayrağı yerel olarak yeni yandığında bir kez.
		const bool bElektrik = BayrakVar(FName(TEXT("depo.tamam")));
		if (!bElektrikHazir)
		{
			bElektrikHazir = true;
			KoridorIsiklariHazirla(!bElektrik);   // elektrik yoksa başta hiçbir koridor ışığı yanmaz
		}
		else if (bElektrik && !bElektrikOnceki) { ElektrikBaslat(Pawn); }
		bElektrikOnceki = bElektrik;
	}

	// 3b) Takılma ipucu: 80 sn boyunca hiçbir bayrak değişmediyse, hafif bir not satırı (bir kez; ilerleyince sıfırlanır).
	if (bOyun)
	{
		if (Bayraklar.Num() != SonBayrakSayisi)
		{
			SonBayrakSayisi = Bayraklar.Num();
			SonIlerlemeZamani = Simdi;
			bTakilmaIpucuVerildi = false;
		}
		else if (!bTakilmaIpucuVerildi && Simdi - SonIlerlemeZamani > 80.0 && !NotWidget.IsValid() && !KilitWidget.IsValid())
		{
			bTakilmaIpucuVerildi = true;
			const FString Ipucu = AmacMetni(Pawn);
			if (!Ipucu.IsEmpty()) { YerelMesaj(FString::Printf(TEXT("Takıldıysan: %s"), *Ipucu), true); }
		}
	}

	// 4) Sayaç (sol üst amaç kutusu) küçük bir "tık" yapar.
	if (AmacWidget.IsValid())
	{
		const float Yas = static_cast<float>(Simdi - SayacZamani);
		const float Nabiz = (Yas >= 0.f && Yas < 0.6f) ? FMath::Sin(PI * Yas / 0.6f) : 0.f;
		AmacWidget->SetRenderTransformPivot(FVector2D(0.0, 0.5));
		AmacWidget->SetRenderTransform(FSlateRenderTransform(FScale2D(1.f + 0.10f * Nabiz)));
	}

	// 5) Görev kartı: sağdan kayarak gelir, 3.6 sn kalır, solar.
	if (KartWidget.IsValid())
	{
		const float Yas = static_cast<float>(Simdi - KartZamani);
		if (Yas < 0.f || Yas > 4.2f)
		{
			KartWidget->SetRenderOpacity(0.f);
		}
		else
		{
			const float Gel = FMath::Clamp(Yas / 0.35f, 0.f, 1.f);
			const float E = 1.f - FMath::Pow(1.f - Gel, 3.f);
			const float Git = FMath::Clamp((4.2f - Yas) / 0.6f, 0.f, 1.f);
			KartWidget->SetRenderOpacity(EnvanterAcikMiGY(W) ? 0.f : E * Git);
			KartWidget->SetRenderTransform(FSlateRenderTransform(FVector2D((1.f - E) * 340.0, 0.0)));
		}
	}

	// 6) Ödül parlaması: kısa sıcak vurgu.
	if (FlashWidget.IsValid())
	{
		const float Yas = static_cast<float>(Simdi - FlashZamani);
		FlashWidget->SetRenderOpacity((Yas >= 0.f && Yas < 0.9f) ? FMath::Square(1.f - Yas / 0.9f) : 0.f);
	}

	// 7) Elektrik geldi sekansı: lambalar dalga halinde yanar, biri patlar, kamera titrer, yazı çıkar.
	if (ElektrikIsiklari.Num() > 0)
	{
		const float T = static_cast<float>(Simdi - ElektrikBaslangic);
		float SonBitis = 0.f;
		for (FElektrikIsigi& E : ElektrikIsiklari)
		{
			ULightComponent* C = E.Bilesen.Get();
			if (!C) { continue; }
			const float t = T - E.Gecikme;
			float K = 0.f;
			if (t >= 0.f)
			{
				if (t < 0.6f)
				{
					K = (t / 0.6f) * (FMath::Frac(t * 13.f) > 0.45f ? 1.f : 0.25f);   // titreyerek yanar
				}
				else if (E.bPatlar)
				{
					K = (t < 1.1f) ? (FMath::Frac(t * 25.f) > 0.5f ? 1.8f : 0.f) : 1.f;   // çırpınır, sonra yanık kalır
				}
				else
				{
					K = 1.f;
				}
			}
			C->SetIntensity(E.Hedef * K);
			SonBitis = FMath::Max(SonBitis, E.Gecikme + 1.2f);
		}
		{
			// Kalici kayma olmasin: girdi biriktirmek yerine ofsetin degisimi uygulanir, bitince geri alinir.
			static FVector2D Uygulanan = FVector2D::ZeroVector;
			const bool bAktif = PC && T > 0.9f && T < 2.6f;
			if (PC && (bAktif || !Uygulanan.IsNearlyZero(0.0001f)))
			{
				const float G = bAktif ? (1.f - FMath::Abs(T - 1.7f) / 0.8f) * 0.3f : 0.f;   // derece, ortada en guclu
				const FVector2D Yeni = bAktif ? FVector2D(FMath::Sin(T * 53.f) * G, FMath::Cos(T * 41.f) * G) : FVector2D::ZeroVector;
				FRotator R = PC->GetControlRotation();
				R.Pitch += Yeni.X - Uygulanan.X;
				R.Yaw += Yeni.Y - Uygulanan.Y;
				PC->SetControlRotation(R);
				Uygulanan = Yeni;
			}
		}
		if (ElektrikWidget.IsValid())
		{
			const float Yas = T - 1.0f;
			float A = 0.f;
			if (Yas > 0.f && Yas < 5.f) { A = FMath::Clamp(Yas / 0.4f, 0.f, 1.f) * FMath::Clamp((5.f - Yas) / 0.8f, 0.f, 1.f); }
			ElektrikWidget->SetRenderOpacity(A);
		}
		if (T > SonBitis + 0.5f && T > 6.f)
		{
			ElektrikIsiklari.Reset();
			if (ElektrikWidget.IsValid()) { ElektrikWidget->SetRenderOpacity(0.f); }
			bElektrikDogrula = true;
			ElektrikDogrulaZamani = Simdi + 1.5;   // diğer sistemler devralsın, sonra denetle
		}
	}

	// Sekans bittikten 1.5 sn sonra BİR KEZ denetim: şiddeti özgün değerin altında kalan ışık ve özgün materyalinde olmayan lamba/ekran düzeltilir (ve loglanır).
	if (bElektrikDogrula && Simdi >= ElektrikDogrulaZamani && ElektrikIsiklari.Num() == 0 && Simdi >= ElektrikKesikBitis + 0.8)
	{
		// 3 kez (sekans sonu +1.5 / +5.5 / +13.5 sn): durum günlüğü + özgün değerin altında kalan ışıkları düzelt. Günlük: "GOREV elektrik dogrulama".
		ElektrikDogrulaZamani = Simdi + (ElektrikDiagSayac == 0 ? 4.0 : 8.0);
		if (++ElektrikDiagSayac >= 3) { bElektrikDogrula = false; ElektrikDiagSayac = 0; }
		int32 DuzeltilenIsik = 0, DuzeltilenMesh = 0, Gorunen = 0, Sifir = 0;
		TArray<TPair<float, FString>> EnYakin;
		const FVector OP = Pawn ? Pawn->GetActorLocation() : FVector::ZeroVector;
		for (const FElektrikIsigi& K : KoridorIsiklari)
		{
			if (ULightComponent* L = K.Bilesen.Get())
			{
				if (L->IsVisible()) { ++Gorunen; }
				if (L->Intensity < K.Hedef * 0.05f) { ++Sifir; }
				if (Pawn)
				{
					const float D = static_cast<float>(FVector::Dist(OP, L->GetComponentLocation()));
					if (D < 900.f) { EnYakin.Emplace(D, FString::Printf(TEXT("%s g=%d I=%.2f/H=%.2f"), *GetNameSafe(L->GetOwner()), L->IsVisible() ? 1 : 0, L->Intensity, K.Hedef)); }
				}
				if (K.Hedef > 0.f && L->Intensity < K.Hedef * 0.9f) { L->SetIntensity(K.Hedef); ++DuzeltilenIsik; }
			}
		}
		EnYakin.Sort([](const TPair<float, FString>& A, const TPair<float, FString>& B) { return A.Key < B.Key; });
		for (int32 i = 0; i < EnYakin.Num() && i < 5; ++i) { UE_LOG(LogGorev, Log, TEXT("GOREV elektrik yakin isik %.0fcm: %s"), EnYakin[i].Key, *EnYakin[i].Value); }
		UE_LOG(LogGorev, Log, TEXT("GOREV elektrik durum: gorunur %d, siddeti ~0 olan %d, duzeltilen %d / %d"), Gorunen, Sifir, DuzeltilenIsik, KoridorIsiklari.Num());
		for (FElektrikMesh& M : ElektrikMeshleri)
		{
			UMeshComponent* C = M.Bilesen.Get();
			if (!C) { continue; }
			bool bDuzeltti = false;
			for (int32 i = 0; i < M.Orijinal.Num() && i < C->GetNumMaterials(); ++i)
			{
				if (UMaterialInterface* O = M.Orijinal[i].Get()) { if (C->GetMaterial(i) != O) { C->SetMaterial(i, O); bDuzeltti = true; } }
			}
			if (bDuzeltti) { ++DuzeltilenMesh; }
		}
		UE_LOG(LogGorev, Log, TEXT("GOREV elektrik dogrulama: %d isik, %d mesh duzeltildi (toplam %d / %d)"), DuzeltilenIsik, DuzeltilenMesh, KoridorIsiklari.Num(), ElektrikMeshleri.Num());
	}

	// Elektrik yokken: diğer sistemlerin (titreşim, bütçe, mod atmosferi) açıp bıraktığı ışıklar her karede tekrar söndürülür; emissive lambalar elektrikle birlikte döner.
	if (bOyun && KoridorIsiklari.Num() > 0)
	{
		const bool bElk = BayrakVar(FName(TEXT("depo.tamam")));
		if (!bElk)
		{
			for (const FElektrikIsigi& K : KoridorIsiklari)
			{
				if (ULightComponent* L = K.Bilesen.Get()) { if (L->Intensity > 0.01f) { L->SetIntensity(0.f); } }
			}
		}
		else if (bMeshKapali && MeshGeriZamani > 0.0 && Simdi >= MeshGeriZamani)
		{
			MeshleriAc(false);
		}
	}
}

// ---- görev tablosu ---------------------------------------------------------------------

FName AGorevYoneticisi::TamamBayragi(const FGorevTanimi& T)
{
	return T.Adimlar.Num() > 0 ? FName(T.Adimlar.Last().Bayrak) : NAME_None;
}

const TArray<FGorevTanimi>& AGorevYoneticisi::Tablo()
{
	static TArray<FGorevTanimi> T;
	if (T.Num() > 0)
	{
		return T;
	}
	// Bayrak adları haritadaki AGorevNesnesi örnekleriyle birebir eşleşir. Üçüncü alan: oyuncuya "şimdi ne yapmalıyım" cümlesi.
	T.Add({ TEXT("Depo"), TEXT("Elektrik Panosu"), TEXT("Binanın elektriğini geri ver."), {
		{ TEXT("depo.sigorta1"), TEXT("Kırmızı sigortayı tak"), TEXT("Depoda kutunun üstündeki KIRMIZI sigortayı al, duvardaki sigorta panosunda kırmızı yuvaya tak.") },
		{ TEXT("depo.sigorta2"), TEXT("Mavi sigortayı tak"), TEXT("Depoda kutunun üstündeki MAVİ sigortayı al, panoda mavi yuvaya tak.") },
		{ TEXT("depo.sigorta3"), TEXT("Sarı sigortayı tak"), TEXT("Depoda kutunun üstündeki SARI sigortayı al, panoda sarı yuvaya tak.") },
		{ TEXT("depo.yakit"), TEXT("Jeneratöre yakıt koy"), TEXT("Depodaki yakıt bidonunu al ve jeneratörün deposuna (büyük varil) doldur.") },
		{ TEXT("depo.jenerator"), TEXT("Jeneratörün ipini çek"), TEXT("Duvardan sarkan ipe bak, basılı tutarak çek: jeneratör çalışır.") },
		{ TEXT("depo.tamam"), TEXT("Şalteri indir"), TEXT("3 sigorta takılı ve jeneratör çalışırken panodaki ana şalteri basılı tutarak indir. Elektrik gelir.") } } });
	T.Add({ TEXT("Çocuk Odası"), TEXT("Bebek Evi"), TEXT("Müzik kutusunu tamir et."), {
		{ TEXT("cocuk.bloklar"), TEXT("Blokları doğru kelimeye diz"), TEXT("Çocuk çizimini oku (Notlar'a 4 haneli sayı yazılır). Blok kutusunun tuş panelini [Q/F] ile aç, sayıyı klavyeden yaz, Enter.") },
		{ TEXT("cocuk.muzik"), TEXT("Müzik kutusunun pimlerini diz"), TEXT("3 renkli pimi al, müzik kutusunun aynı renkli yuvalarına tak; kolu basılı tutarak çevir. Melodi (3 sayı) Notlar'a yazılır.") },
		{ TEXT("cocuk.tamam"), TEXT("Treni çalıştır"), TEXT("Müzik çaldıktan sonra oyuncağa basılı tutarak dokun.") } } });
	T.Add({ TEXT("Salon"), TEXT("Aile Duvarı"), TEXT("Duvar saatinin kilidini aç."), {
		{ TEXT("salon.foto"), TEXT("Fotoğrafları doğru yerlere as"), TEXT("Salonda 3 fotoğraf (kutu üstünde) ve 3 boş çerçeve var. Fotoğraf N'yi N numaralı çerçeveye tak, sonra 'Duvarı kontrol et' düğmesine bas.") },
		{ TEXT("salon.saat"), TEXT("Saati kur"), TEXT("Kutunun üstündeki soluk yazıya fener ışığını tutup bekle (Notlar'a yazılır). Saat panelini aç, o rakamı gir.") },
		{ TEXT("salon.tamam"), TEXT("Plağı çal"), TEXT("Saat doğruyken radyoyu (gramofonu) basılı tutarak çalıştır.") } } });
	T.Add({ TEXT("Yatak Odası"), TEXT("Ayna ve Günlük"), TEXT("Sandığı açıp günlüğü tamamla."), {
		{ TEXT("yatak.sayfalar"), TEXT("Günlük sayfalarını topla"), TEXT("Odadaki 3 günlük sayfasını (kutu üstünde) oku; biri sandığın şifresini verir. Sonra günlük kitabına bak.") },
		{ TEXT("yatak.ayna"), TEXT("Işığı işarete tut"), TEXT("Tuvalet masası aynasına fener ışığını tutup bekle: bir iz belirir.") },
		{ TEXT("yatak.tamam"), TEXT("Sandığı aç"), TEXT("Sandık kilidinin panelini aç, günlükteki 3 haneli şifreyi gir.") } } });
	T.Add({ TEXT("Kütüphane"), TEXT("Sırlı Raf"), TEXT("Gizli bölmeyi aç."), {
		{ TEXT("kutuphane.sira"), TEXT("Kitapları doğru sırayla çek"), TEXT("Raf üstündeki notu oku, 4 kitabı o sırayla çek: mavi, siyah, kırmızı, yeşil cilt.") },
		{ TEXT("kutuphane.silindir"), TEXT("Şifre silindirini çöz"), TEXT("Duvardaki soluk yazıya fener ışığını tut (şifre Notlar'a yazılır). Silindir kilidinin panelini aç, şifreyi gir.") },
		{ TEXT("kutuphane.tamam"), TEXT("Mühür kasasını aç"), TEXT("Mühür kasasını basılı tutarak aç.") } } });
	T.Add({ TEXT("Ofis"), TEXT("Dosya ve Telefon"), TEXT("Telefondan gelen kodu al."), {
		{ TEXT("ofis.dosya"), TEXT("Doğru dosyayı bul"), TEXT("Masadaki 3 dosyayı aç: telefon numarasının yazdığı dosya (Dosya B) Notlar'a numarayı yazar.") },
		{ TEXT("ofis.telefon"), TEXT("Numarayı çevir"), TEXT("Telefonun tuş takımını aç, numarayı klavyeden yaz, Enter.") },
		{ TEXT("ofis.tamam"), TEXT("Çekmece kilidini aç"), TEXT("Telefonu çevirdikten sonra kilitli çekmeceyi aç.") } } });
	T.Add({ TEXT("Güvenlik Odası"), TEXT("Kayıtlar"), TEXT("Kamera kayıtlarından kasa kodunu çıkar."), {
		{ TEXT("guvenlik.kaset"), TEXT("Kaseti oynatıcıya tak"), TEXT("Odadaki VHS kasetini al, kaset oynatıcıya tak. Kayıt kasa şifresini söyler (Notlar'a yazılır).") },
		{ TEXT("guvenlik.tamam"), TEXT("Kasayı aç"), TEXT("Kasanın tuş panelini [Q/F] ile aç, Notlar'daki 4 haneli şifreyi yaz, Enter.") } } });
	T.Add({ TEXT("Lavabo"), TEXT("Buğulu Ayna"), TEXT("Aynadaki yazıyı oku."), {
		{ TEXT("lavabo.vanalar"), TEXT("Vanaları doğru sırayla aç"), TEXT("Odadaki vana çarkını al, yuvaya tak. Vanaları basılı tutarak sırayla çevir: sol, orta, sağ.") },
		{ TEXT("lavabo.ayna"), TEXT("Aynayı sil"), TEXT("Buğulu aynayı basılı tutarak sil.") },
		{ TEXT("lavabo.tamam"), TEXT("Cesedin uzattığı anahtarlardan birini seç"), TEXT("Aynayı sildikten sonra ceset iki anahtar uzatır: birini al, diğeri kaybolur.") } } });
	T.Add({ TEXT("Mutfak"), TEXT("Tarif"), TEXT("Yarım kalan akşam yemeğini tamamla."), {
		{ TEXT("mutfak.tarif"), TEXT("Buzdolabındaki tarifi oku"), TEXT("Duvardaki tarif kâğıdını oku.") },
		{ TEXT("mutfak.malzeme"), TEXT("Malzemeleri tencereye koy"), TEXT("Kutuların üstündeki 3 konserveyi/tuz kutusunu al, 3 tencereye birer birer koy, kepçeyi basılı tutarak karıştır.") },
		{ TEXT("mutfak.ocak"), TEXT("Ocağı yak"), TEXT("Ocak düğmesini basılı tutarak yak.") },
		{ TEXT("mutfak.tamam"), TEXT("Yemeği masaya koy"), TEXT("Yemek hazırken tabağı masaya koy.") } } });
	T.Add({ TEXT("Merdiven"), TEXT("Karşı Ağırlık"), TEXT("Merdiven altındaki kapağı aç."), {
		{ TEXT("merdiven.plaka"), TEXT("Varili basınç plakasına koy"), TEXT("Varili al, zemindeki basınç plakasına koy.") },
		{ TEXT("merdiven.kollar"), TEXT("Kolları çevir"), TEXT("İki kolu da basılı tutarak indir, sonra kasnak kilidini çek.") },
		{ TEXT("merdiven.tamam"), TEXT("Kapağı aç"), TEXT("Gizli kapağı basılı tutarak kaldır; çıkan asansör anahtarını al.") } } });
	T.Add({ TEXT("Tapınak"), TEXT("Final Ritüeli"), TEXT("Tüm odaların ipuçlarını birleştir."), {
		{ TEXT("tapinak.mumlar"), TEXT("Mumları doğru sırayla yak"), TEXT("Odadaki mumu sunağa koy, kibriti al. Duvardaki soluk yıldız çizimine fener ışığını tut (Notlar). Mum panelini aç, 5 haneli sırayı gir.") },
		{ TEXT("tapinak.kafatasi"), TEXT("Kafatasını sunağa koy"), TEXT("Kutunun üstündeki kafatasını al, sunağa koy.") },
		{ TEXT("tapinak.tamam"), TEXT("Mühür taşını al"), TEXT("Ritüel bitince mühür taşını al.") } } });
	return T;
}

// ---- çanta eşyaları + amaç metni -------------------------------------------------------

const FGorevEsyaBilgisi* AGorevYoneticisi::EsyaBilgisi(FName Id)
{
	static const FGorevEsyaBilgisi Liste[] = {
		{ TEXT("telsiz"), TEXT("Telsiz"), TEXT("Ofis"), TEXT("Takım arkadaşlarınla iletişim için (kullanımı sonra)") },
		{ TEXT("levye"), TEXT("Levye"), TEXT("Yatak odası (tuvalet masası çekmecesi)"), TEXT("Mühürlü bir kapıyı kırmak için (kullanımı sonra)") },
		{ TEXT("sigorta_k"), TEXT("Kırmızı sigorta"), TEXT("Depo"), TEXT("Depodaki sigorta panosunun kırmızı yuvası") },
		{ TEXT("sigorta_m"), TEXT("Mavi sigorta"), TEXT("Depo"), TEXT("Depodaki sigorta panosunun mavi yuvası") },
		{ TEXT("sigorta_s"), TEXT("Sarı sigorta"), TEXT("Depo"), TEXT("Depodaki sigorta panosunun sarı yuvası") },
		{ TEXT("yakit"), TEXT("Yakıt bidonu"), TEXT("Depo"), TEXT("Depodaki jeneratörün deposu (büyük varil)") },
		{ TEXT("vana_carki"), TEXT("Vana çarkı"), TEXT("Lavabo"), TEXT("Lavabodaki vana yuvası") },
		{ TEXT("kaset"), TEXT("VHS kaseti"), TEXT("Güvenlik odası"), TEXT("Güvenlik odasındaki kaset oynatıcı") },
		{ TEXT("ofis_anahtari"), TEXT("Çekmece anahtarı"), TEXT("Ofis"), TEXT("(ödül)") },
		{ TEXT("foto1"), TEXT("Fotoğraf 1"), TEXT("Salon"), TEXT("Salondaki 1 numaralı çerçeve") },
		{ TEXT("foto2"), TEXT("Fotoğraf 2"), TEXT("Salon"), TEXT("Salondaki 2 numaralı çerçeve") },
		{ TEXT("foto3"), TEXT("Fotoğraf 3"), TEXT("Salon"), TEXT("Salondaki 3 numaralı çerçeve") },
		{ TEXT("kibrit"), TEXT("Kibrit"), TEXT("Tapınak"), TEXT("Tapınaktaki 'Mumları yak' kolu") },
		{ TEXT("mum"), TEXT("Mum"), TEXT("Tapınak"), TEXT("Tapınaktaki sunak (mum yuvası)") },
		{ TEXT("kafatasi"), TEXT("Kafatası"), TEXT("Tapınak"), TEXT("Tapınaktaki sunak") },
		{ TEXT("pim0"), TEXT("Müzik kutusu pimi (kırmızı)"), TEXT("Çocuk odası"), TEXT("Müzik kutusunun kırmızı yuvası") },
		{ TEXT("pim1"), TEXT("Müzik kutusu pimi (mavi)"), TEXT("Çocuk odası"), TEXT("Müzik kutusunun mavi yuvası") },
		{ TEXT("pim2"), TEXT("Müzik kutusu pimi (sarı)"), TEXT("Çocuk odası"), TEXT("Müzik kutusunun sarı yuvası") },
		{ TEXT("varil"), TEXT("Varil"), TEXT("Merdiven"), TEXT("Merdivendeki basınç plakası") },
		{ TEXT("malzeme0"), TEXT("Konserve (balık)"), TEXT("Mutfak"), TEXT("Mutfaktaki tencerelerden biri") },
		{ TEXT("malzeme1"), TEXT("Konserve"), TEXT("Mutfak"), TEXT("Mutfaktaki tencerelerden biri") },
		{ TEXT("malzeme2"), TEXT("Tuz kutusu"), TEXT("Mutfak"), TEXT("Mutfaktaki tencerelerden biri") },
		{ TEXT("lavabo_anahtari"), TEXT("Küvet anahtarı"), TEXT("Lavabo"), TEXT("(ödül)") },
		{ TEXT("muhur_tasi"), TEXT("Mühür taşı"), TEXT("Tapınak"), TEXT("(ödül)") },
		{ TEXT("asansor_anahtari"), TEXT("Asansör anahtarı"), TEXT("Merdiven"), TEXT("Asansörü çalıştırır (ödül)") },
	};
	for (const FGorevEsyaBilgisi& B : Liste)
	{
		if (Id == FName(B.Id))
		{
			return &B;
		}
	}
	return nullptr;
}

FString AGorevYoneticisi::AmacMetni(const APawn* Pawn) const
{
	FString Bulunan;
	if (const UWorld* W = GetWorld())
	{
		if (Pawn)
		{
			if (UMahzenHaritaAltSistemi* H = W->GetSubsystem<UMahzenHaritaAltSistemi>())
			{
				if (H->Hazir())
				{
					const int32 B = H->BolgeNo(Pawn->GetActorLocation());
					if (B != INDEX_NONE)
					{
						Bulunan = H->BolgeAdi(B);
					}
				}
			}
		}
	}

	auto IlkEksik = [this](const FGorevTanimi& T) -> const FGorevAdimi*
	{
		for (const FGorevAdimi& A : T.Adimlar)
		{
			if (!BayrakVar(FName(A.Bayrak)))
			{
				return &A;
			}
		}
		return nullptr;
	};

	// 1) Bulunduğun odanın görevi sürüyorsa onu göster.
	if (!Bulunan.IsEmpty())
	{
		for (const FGorevTanimi& T : Tablo())
		{
			if (Bulunan.Contains(T.Oda, ESearchCase::IgnoreCase))
			{
				if (const FGorevAdimi* A = IlkEksik(T))
				{
					// Tek satır: görev başlığı atıldı (görev adımları yalnız bu AMAÇ metninde; envanterde görev sekmesi yok).
					(void)A; return FString();   // 17.12: görev sistemi kullanılmıyor, görev ipucu gösterilmez
				}
			}
		}
	}
	// 2) Değilse: görevler istenen sırayla, istenen zamanda yapılır. Bitmemişleri listele.
	{
		FString Liste;
		int32 Biten = 0;
		for (const FGorevTanimi& T : Tablo())
		{
			if (IlkEksik(T))
			{
				Liste += (Liste.IsEmpty() ? TEXT("") : TEXT(", ")) + FString(T.Oda);
			}
			else
			{
				++Biten;
			}
		}
		if (Liste.IsEmpty())
		{
			return FString();   // 17.12: görev sistemi kullanılmıyor, oyuncuya görev metni gösterilmez
		}
		// "Bitmeyenler" listesi HUD'dan kaldırıldı (görsel gürültü); envanterde görev sekmesi de yok (06.12).
		return FString();
	}
}


// ============================================================================================
// Konsol komutları (test)
// ============================================================================================

namespace
{
	UWorld* OyunDunyasi(UWorld* W)
	{
		return (W && W->IsGameWorld()) ? W : nullptr;
	}

	FAutoConsoleCommandWithWorldAndArgs GKomutDurum(TEXT("mahzen.gorev.durum"),
		TEXT("Gorev bayraklari, ortak canta, notlar, kodlar ve nesneleri loga dokar."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* W)
		{
			AGorevYoneticisi* Y = AGorevYoneticisi::Bul(OyunDunyasi(W));
			if (!Y)
			{
				UE_LOG(LogGorev, Warning, TEXT("GOREV: yonetici yok"));
				return;
			}
			int32 Nesne = 0;
			for (TActorIterator<AGorevNesnesi> It(W); It; ++It) { ++Nesne; }
			UE_LOG(LogGorev, Log, TEXT("GOREV durum: %d nesne, %d not, %d esya"), Nesne, Y->NotlariOku().Num(), Y->EsyalariOku().Num());
			for (const FGorevTanimi& T : AGorevYoneticisi::Tablo())
			{
				FString Satir;
				for (const FGorevAdimi& A : T.Adimlar)
				{
					Satir += Y->BayrakVar(FName(A.Bayrak)) ? TEXT("[x]") : TEXT("[ ]");
				}
				UE_LOG(LogGorev, Log, TEXT("  %-16s %s"), T.Oda, *Satir);
			}
			for (const FName& E : Y->EsyalariOku()) { UE_LOG(LogGorev, Log, TEXT("  esya: %s"), *E.ToString()); }
			for (const FString& N : Y->NotlariOku()) { UE_LOG(LogGorev, Log, TEXT("  not: %s"), *N); }
		}));

	FAutoConsoleCommandWithWorldAndArgs GKomutBayrak(TEXT("mahzen.gorev.bayrak"),
		TEXT("mahzen.gorev.bayrak <ad> [sil]: bayrak verir/alir (sunucu)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
		{
			AGorevYoneticisi* Y = AGorevYoneticisi::Bul(OyunDunyasi(W));
			if (Y && A.Num() > 0)
			{
				if (A.Num() > 1) { Y->BayrakAl(FName(*A[0])); } else { Y->BayrakVer(FName(*A[0])); }
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GKomutKod(TEXT("mahzen.gorev.kod"),
		TEXT("mahzen.gorev.kod <ad> [uzunluk]: sifreyi loga yazar."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
		{
			AGorevYoneticisi* Y = AGorevYoneticisi::Bul(OyunDunyasi(W));
			if (Y && A.Num() > 0)
			{
				UE_LOG(LogGorev, Log, TEXT("GOREV kod %s = %s"), *A[0], *Y->KodAl(A[0], A.Num() > 1 ? FCString::Atoi(*A[1]) : 4));
			}
		}));


	FAutoConsoleCommandWithWorldAndArgs GKomutKodGir(TEXT("mahzen.gorev.kodgir"),
		TEXT("mahzen.gorev.kodgir <kimlik> <kod>: sifre panelini 0. oyuncu adina dener (test)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
		{
			if (!OyunDunyasi(W) || A.Num() < 2) { return; }
			APawn* Pawn = UGameplayStatics::GetPlayerPawn(W, 0);
			for (TActorIterator<AGorevNesnesi> It(W); It; ++It)
			{
				if (It->Kimlik == FName(*A[0]))
				{
					It->SunucuKodGir(Pawn, A[1]);
					UE_LOG(LogGorev, Log, TEXT("GOREV kodgir: %s durum=%d"), *A[0], It->Durum);
					return;
				}
			}
		}));
	FAutoConsoleCommandWithWorldAndArgs GKomutKullan(TEXT("mahzen.gorev.kullan"),
		TEXT("mahzen.gorev.kullan <kimlik> [adet]: nesneyi 0. oyuncu adina kullanir (test)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
		{
			if (!OyunDunyasi(W) || A.Num() == 0)
			{
				return;
			}
			const int32 Adet = A.Num() > 1 ? FMath::Max(1, FCString::Atoi(*A[1])) : 1;
			APawn* Pawn = UGameplayStatics::GetPlayerPawn(W, 0);
			for (TActorIterator<AGorevNesnesi> It(W); It; ++It)
			{
				if (It->Kimlik == FName(*A[0]))
				{
					for (int32 i = 0; i < Adet; ++i) { It->SunucuKullan(Pawn); }
					UE_LOG(LogGorev, Log, TEXT("GOREV kullan: %s durum=%d"), *A[0], It->Durum);
					return;
				}
			}
			UE_LOG(LogGorev, Warning, TEXT("GOREV kullan: '%s' kimlikli nesne yok"), *A[0]);
		}));
}

namespace
{
	FAutoConsoleCommandWithWorldAndArgs GKomutAmac(TEXT("mahzen.gorev.amac"),
		TEXT("AMAC kutusundaki metni loga yazar."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* W)
		{
			AGorevYoneticisi* Y = AGorevYoneticisi::Bul(W);
			APawn* P = W ? UGameplayStatics::GetPlayerPawn(W, 0) : nullptr;
			if (Y)
			{
				UE_LOG(LogGorev, Log, TEXT("GOREV amac: %s"), *Y->AmacMetni(P).Replace(TEXT("\n"), TEXT(" | ")));
			}
		}));
}
