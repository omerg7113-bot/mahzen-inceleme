#include "CanSistemi.h"
#include "UyariTekil.h"
#include "EtkilesimIpucuHUD.h"
#include "EnvanterEkrani.h"

#include "LanetSistemi.h"
#include "EtkilesimSunucu.h"
#include "OyunDurumu.h"

#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SLeafWidget.h"
#include "Rendering/DrawElements.h"
#include "Fonts/SlateFontInfo.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	TAutoConsoleVariable<float> CVarCanHasar(TEXT("mahzen.Can.Hasar"), 3.f,
		TEXT("Tasan lanetin tam siddette (1.0) saniyede kac can goturdugu (toplam 100). Iki yandan tasmada siddet 1.5'a kadar cikar."));
	TAutoConsoleVariable<float> CVarCanYenilenme(TEXT("mahzen.Can.Yenilenme"), 0.5f,
		TEXT("Tasmadan uzakken saniyede dolan can (0 = dolmaz; yalniz panzehir)."));
	TAutoConsoleVariable<float> CVarCanYenilenmeGecikme(TEXT("mahzen.Can.YenilenmeGecikme"), 8.f,
		TEXT("Tasmadan cikilinca yenilenme baslamadan once beklenen sure (sn)."));
	TAutoConsoleVariable<float> CVarCanBagisiklik(TEXT("mahzen.Can.Bagisiklik"), 10.f,
		TEXT("Yeniden dogduktan sonra tasma hasarina bagisik kalinan sure (sn)."));

	FAutoConsoleCommandWithWorld CmdCanTani(TEXT("mahzen.Can.Tani"),
		TEXT("Oyuncunun konumu, bolgesi, koridor mu, tasma siddeti ve cani."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* W)
		{
			APawn* P = W ? UGameplayStatics::GetPlayerPawn(W, 0) : nullptr;
			ULanetSistemi* L = W ? W->GetSubsystem<ULanetSistemi>() : nullptr;
			if (!P || !L) { UE_LOG(LogTemp, Warning, TEXT("Can.Tani: pawn/lanet sistemi yok")); return; }
			const UCanBileseni* C = P->FindComponentByClass<UCanBileseni>();
			UE_LOG(LogTemp, Log, TEXT("Can.Tani: %s can=%.1f"), *L->TasmaTani(P->GetActorLocation()), C ? C->Can : -1.f);
		}));

	FAutoConsoleCommandWithWorldAndArgs CmdCanAyarla(TEXT("mahzen.Can.Ayarla"),
		TEXT("mahzen.Can.Ayarla <0..100>: yerel oyuncunun canini ayarlar (sunucu/tek oyunculu)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* W)
		{
			APawn* P = W ? UGameplayStatics::GetPlayerPawn(W, 0) : nullptr;
			UCanBileseni* C = P ? P->FindComponentByClass<UCanBileseni>() : nullptr;
			if (C && Args.Num() > 0 && P->HasAuthority()) { C->Can = FMath::Clamp(FCString::Atof(*Args[0]), 0.f, UCanBileseni::MaksCan); }
		}));
}

UCanBileseni::UCanBileseni()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.f;
	SetIsReplicatedByDefault(true);
}

UCanBileseni* UCanBileseni::Sagla(APawn* Pawn)
{
	if (!Pawn || !Pawn->HasAuthority()) { return nullptr; }
	if (UCanBileseni* Var = Pawn->FindComponentByClass<UCanBileseni>()) { return Var; }
	UCanBileseni* Yeni = NewObject<UCanBileseni>(Pawn, TEXT("CanBileseni"));
	Yeni->SetIsReplicated(true);
	Yeni->RegisterComponent();
	return Yeni;
}

void UCanBileseni::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UCanBileseni, Can);
}

void UCanBileseni::Yenile()
{
	Can = MaksCan;
	TasmadaSure = 0.f;
	Bagisiklik = FMath::Max(0.f, CVarCanBagisiklik.GetValueOnGameThread());
}

void UCanBileseni::Iyilestir(float Miktar)
{
	Can = FMath::Clamp(Can + Miktar, 0.f, MaksCan);
}

void UCanBileseni::Panzehir()
{
	Can = FMath::Min(MaksCan, Can + 60.f);
	TasmadaSure = 0.f;
	Bagisiklik = FMath::Max(Bagisiklik, 12.f);
}

void UCanBileseni::Bildirim(const FString& Metin, const FLinearColor& Renk, float Sure)
{
	if (!GEngine || !GEngine->GameViewport) { return; }
	static TWeakPtr<SWidget> GEski;
	if (TSharedPtr<SWidget> E = GEski.Pin()) { GEngine->GameViewport->RemoveViewportWidgetContent(E.ToSharedRef()); }

	TSharedRef<SWidget> W = SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(FMargin(0.f, 0.f, 0.f, 260.f))
	[
		SNew(STextBlock).Text(FText::FromString(Metin)).Font(FCoreStyle::GetDefaultFontStyle("Bold", 22))
			.ColorAndOpacity(Renk).ShadowOffset(FVector2D(1.f, 1.f)).ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.9f))
	];
	W->SetVisibility(TAttribute<EVisibility>::CreateLambda([]() { return EtkilesimIpucuYardim::MenuAcik(GWorld) ? EVisibility::Collapsed : EVisibility::HitTestInvisible; }));
	GEngine->GameViewport->AddViewportWidgetContent(W, 46);
	GEski = W;
	UyariTekil::Ac(TEXT("Can"), []()
	{
		if (TSharedPtr<SWidget> E = GEski.Pin()) { if (GEngine && GEngine->GameViewport) { GEngine->GameViewport->RemoveViewportWidgetContent(E.ToSharedRef()); } }
	});
	const TWeakPtr<SWidget> Zayif = W;
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Zayif](float)
	{
		if (TSharedPtr<SWidget> P = Zayif.Pin())
		{
			if (GEngine && GEngine->GameViewport) { GEngine->GameViewport->RemoveViewportWidgetContent(P.ToSharedRef()); }
		}
		return false;
	}), FMath::Max(0.5f, Sure));
}

void UCanBileseni::KullanEfekti(const FLinearColor& Renk, float Sure)
{
	if (!GEngine || !GEngine->GameViewport) { return; }
	const FSlateBrush* Beyaz = FCoreStyle::Get().GetBrush("GenericWhiteBox");
	TSharedRef<SBorder> B = SNew(SBorder).BorderImage(Beyaz).BorderBackgroundColor(Renk).Visibility(EVisibility::HitTestInvisible);
	GEngine->GameViewport->AddViewportWidgetContent(B, 47);
	const TWeakPtr<SBorder> Zayif = B;
	TSharedRef<float> Gecen = MakeShared<float>(0.f);
	const float Toplam = FMath::Max(0.2f, Sure);
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Zayif, Gecen, Renk, Toplam](float Dt)
	{
		TSharedPtr<SBorder> P = Zayif.Pin();
		if (!P) { return false; }
		*Gecen += Dt;
		const float T = FMath::Clamp(*Gecen / Toplam, 0.f, 1.f);
		if (T >= 1.f)
		{
			if (GEngine && GEngine->GameViewport) { GEngine->GameViewport->RemoveViewportWidgetContent(P.ToSharedRef()); }
			return false;
		}
		FLinearColor C = Renk;
		C.A = Renk.A * (1.f - T) * (1.f - T);
		P->SetBorderBackgroundColor(C);
		return true;
	}));
}

void UCanBileseni::EndPlay(const EEndPlayReason::Type Neden)
{
	CubukKaldir();
	Super::EndPlay(Neden);
}

void UCanBileseni::TickComponent(float Dt, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(Dt, TickType, ThisTickFunction);
	if (UOyunDurumu::Mod() == EOyunModu::Menu) { return; }
	if (GetOwner() && GetOwner()->HasAuthority()) { SunucuAdimi(FMath::Min(Dt, 0.1f)); }
	YerelCubuk(Dt);
}

void UCanBileseni::SunucuAdimi(float Dt)
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	UWorld* W = GetWorld();
	if (!Pawn || !W || Pawn->IsHidden() || Dt <= 0.f) { return; }   // gizli pawn = ölü izleyici
	ULanetSistemi* L = W->GetSubsystem<ULanetSistemi>();
	if (!L) { return; }

	if (Bagisiklik > 0.f) { Bagisiklik = FMath::Max(0.f, Bagisiklik - Dt); return; }

	const float Siddet = L->TasmaSiddeti(Pawn->GetActorLocation());
	if (Siddet > 0.02f)
	{
		TasmadaSure = 0.f;
		Can = FMath::Max(0.f, Can - CVarCanHasar.GetValueOnGameThread() * Siddet * Dt);
		if (Can <= 0.f)
		{
			UE_LOG(LogTemp, Log, TEXT("Can: %s lanete yenik dustu"), *Pawn->GetName());
			// Mevcut ölüm akışı: ilk can aynı yerde yeniden doğar, son can izleyici/oyun sonu.
			if (UEtkilesimSunucu* E = Pawn->FindComponentByClass<UEtkilesimSunucu>()) { E->OlumTamamlandi(); }
			Yenile();
		}
		return;
	}

	TasmadaSure += Dt;
	const float Yen = CVarCanYenilenme.GetValueOnGameThread();
	if (Yen > 0.f && Can < MaksCan && TasmadaSure >= CVarCanYenilenmeGecikme.GetValueOnGameThread())
	{
		Can = FMath::Min(MaksCan, Can + Yen * Dt);
	}
}

namespace
{
// ---------------------------------------------------------------------------------------------------------------------
// 16.12: Profesyonel can çubuğu. Özel çizimli Slate widget (yalnız bu .cpp; header değişmez):
//  - koyu cam zemin + ince çerçeve, dolgu üstte açık / altta koyu (derinlik), 25/50/75 işaretleri
//  - hasar izi: can düşünce soluk amber bir şerit önce kalır, sonra yavaşça erir
//  - sağlıklıdan ölüme: soluk yeşil → amber → kan kırmızı; düşük canda kalp atışı gibi nabız
//  - lanetin içindeyken çerçeve zehir yeşiline döner ve "LANET" etiketi yanıp söner
// ---------------------------------------------------------------------------------------------------------------------
class SCanCubugu : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SCanCubugu) {}
	SLATE_END_ARGS()

	void Construct(const FArguments&) {}

	void Guncelle(float YeniOran, float YeniSiddet, float Dt)
	{
		Oran = FMath::Clamp(YeniOran, 0.f, 1.f);
		Siddet = FMath::Clamp(YeniSiddet, 0.f, 1.f);
		Zaman += Dt;
		if (Oran >= Iz) { Iz = Oran; IzBekle = 0.f; }
		else
		{
			IzBekle += Dt;
			if (IzBekle > 0.55f) { Iz = FMath::FInterpTo(Iz, Oran, Dt, 2.2f); }
		}
	}

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(Genislik, 44.f); }

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& G, const FSlateRect& Kes, FSlateWindowElementList& Liste,
		int32 Katman, const FWidgetStyle& Stil, bool bEtkin) const override
	{
		const FSlateBrush* Kutu = FCoreStyle::Get().GetBrush("GenericWhiteBox");
		auto Ciz = [&](float X, float Y, float W, float H, const FLinearColor& Renk, int32 K)
		{
			if (W <= 0.f || H <= 0.f) { return; }
			FSlateDrawElement::MakeBox(Liste, Katman + K, G.ToPaintGeometry(FVector2f(W, H), FSlateLayoutTransform(FVector2f(X, Y))),
				Kutu, ESlateDrawEffect::None, Renk);
		};

		const float Y0 = 18.f, Yuk = 14.f, X0 = 0.f, W = Genislik;
		const float Nabiz = Oran < 0.3f ? 0.5f + 0.5f * FMath::Sin(Zaman * (6.f + (0.3f - Oran) * 22.f)) : 0.f;   // can azaldıkça hızlanan nabız

		// Renk: soluk yeşil → amber → kan kırmızı
		const FLinearColor Yesil(0.46f, 0.72f, 0.42f, 1.f), Amber(0.90f, 0.62f, 0.14f, 1.f), Kirmizi(0.78f, 0.07f, 0.06f, 1.f);
		FLinearColor Dolgu = Oran > 0.5f ? FMath::Lerp(Amber, Yesil, (Oran - 0.5f) * 2.f) : FMath::Lerp(Kirmizi, Amber, Oran * 2.f);
		Dolgu = Dolgu * (1.f + 0.35f * Nabiz);
		Dolgu.A = 1.f;

		// çerçeve rengi: normalde soluk gri-sıcak, lanetteyken zehir yeşili, düşük canda kırmızı nabız
		FLinearColor Cerceve(0.55f, 0.52f, 0.47f, 0.75f);
		Cerceve = FMath::Lerp(Cerceve, FLinearColor(0.45f, 0.95f, 0.12f, 0.95f), FMath::Clamp(Siddet * 1.4f, 0.f, 1.f));
		Cerceve = FMath::Lerp(Cerceve, FLinearColor(0.85f, 0.1f, 0.08f, 0.95f), Nabiz * 0.6f);

		// dış gölge + zemin
		Ciz(X0 - 2.f, Y0 - 2.f, W + 4.f, Yuk + 4.f, FLinearColor(0.f, 0.f, 0.f, 0.55f), 0);
		Ciz(X0, Y0, W, Yuk, FLinearColor(0.02f, 0.025f, 0.03f, 0.92f), 1);

		// hasar izi (soluk amber), sonra gerçek dolgu (üst açık / alt koyu)
		const float IzGen = (W - 4.f) * Iz, DolGen = (W - 4.f) * Oran;
		Ciz(X0 + 2.f, Y0 + 2.f, IzGen, Yuk - 4.f, FLinearColor(0.95f, 0.78f, 0.45f, 0.55f), 2);
		Ciz(X0 + 2.f, Y0 + 2.f, DolGen, (Yuk - 4.f) * 0.55f, FLinearColor(Dolgu.R * 1.25f, Dolgu.G * 1.25f, Dolgu.B * 1.25f, 1.f), 3);
		Ciz(X0 + 2.f, Y0 + 2.f + (Yuk - 4.f) * 0.55f, DolGen, (Yuk - 4.f) * 0.45f, FLinearColor(Dolgu.R * 0.62f, Dolgu.G * 0.62f, Dolgu.B * 0.62f, 1.f), 3);
		// dolgunun ucunda ince parlak çizgi
		if (DolGen > 2.f) { Ciz(X0 + 2.f + DolGen - 1.5f, Y0 + 2.f, 1.5f, Yuk - 4.f, FLinearColor(1.f, 1.f, 1.f, 0.55f), 4); }

		// 25/50/75 işaretleri
		for (int32 i = 1; i <= 3; ++i) { Ciz(X0 + 2.f + (W - 4.f) * 0.25f * i - 0.5f, Y0 + 2.f, 1.f, Yuk - 4.f, FLinearColor(0.f, 0.f, 0.f, 0.55f), 5); }

		// ince çerçeve (4 kenar)
		Ciz(X0, Y0, W, 1.f, Cerceve, 6); Ciz(X0, Y0 + Yuk - 1.f, W, 1.f, Cerceve, 6);
		Ciz(X0, Y0, 1.f, Yuk, Cerceve, 6); Ciz(X0 + W - 1.f, Y0, 1.f, Yuk, Cerceve, 6);

		// etiketler
		const FSlateFontInfo Kucuk = FCoreStyle::GetDefaultFontStyle("Bold", 11);
		const FLinearColor Soluk(0.80f, 0.80f, 0.76f, 0.80f);
		FSlateDrawElement::MakeText(Liste, Katman + 7, G.ToPaintGeometry(FVector2f(60.f, 14.f), FSlateLayoutTransform(FVector2f(0.f, 1.f))),
			FString(TEXT("CAN")), Kucuk, ESlateDrawEffect::None, Soluk);
		FSlateDrawElement::MakeText(Liste, Katman + 7, G.ToPaintGeometry(FVector2f(60.f, 14.f), FSlateLayoutTransform(FVector2f(W - 26.f, 1.f))),
			FString::FromInt(FMath::CeilToInt(Oran * 100.f)), Kucuk, ESlateDrawEffect::None, Soluk);
		if (Siddet > 0.08f)
		{
			const float Yanip = 0.55f + 0.45f * FMath::Sin(Zaman * 7.f);
			FSlateDrawElement::MakeText(Liste, Katman + 7, G.ToPaintGeometry(FVector2f(80.f, 14.f), FSlateLayoutTransform(FVector2f(W * 0.5f - 18.f, 1.f))),
				FString(TEXT("LANET")), Kucuk, ESlateDrawEffect::None, FLinearColor(0.55f, 1.f, 0.2f, FMath::Clamp(Siddet * 1.5f, 0.f, 1.f) * Yanip));
		}
		return Katman + 8;
	}

private:
	static constexpr float Genislik = 300.f;
	float Oran = 1.f, Iz = 1.f, IzBekle = 0.f, Siddet = 0.f, Zaman = 0.f;
};

// ---------------------------------------------------------------------------------------------------------------------
// 17.12: Çakmak barı (can çubuğunun üstünde). Çantadaki çakmağın gazı 4 hücre olarak görünür:
//  - çakmak ilk alınınca BOŞ (hücreler sönük, kırmızı çerçeve ve "BOŞ" nabız atar); gaz doldurunca hücreler yanar (kısa parlama)
//  - her yakışta bir hücre söner; sönen hücre kısa süre amber kalıp erir
//  - sağda "GAZ 3/4"; birden fazla çakmak varsa "+N" = diğer çakmaklardaki gaz
//  - çantada çakmak yoksa bar görünmez
// ---------------------------------------------------------------------------------------------------------------------
class SCakmakCubugu : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SCakmakCubugu) {}
	SLATE_END_ARGS()

	void Construct(const FArguments&) {}

	void Guncelle(bool bVarYeni, int32 YakitYeni, int32 YedekYeni, float Dt)
	{
		Zaman += Dt;
		Yedek = YedekYeni;
		if (!bVarYeni) { bVar = false; return; }
		if (!bVar) { Yakit = YakitYeni; Iz = (float)YakitYeni; Dolum = 0.f; bVar = true; }   // ilk bulununca olduğu gibi (boş/dolu) belirir
		else if (YakitYeni != Yakit)
		{
			if (YakitYeni > Yakit) { Dolum = 1.f; Iz = (float)YakitYeni; }   // dolum: hücreler parlayarak yanar
			else { IzBekle = 0.f; }                                         // harcama: kaybolan hücre amber kalıp erir
			Yakit = YakitYeni;
		}
		Dolum = FMath::Max(0.f, Dolum - Dt * 1.6f);
		if ((float)Yakit < Iz)
		{
			IzBekle += Dt;
			if (IzBekle > 0.35f) { Iz = FMath::Max((float)Yakit, Iz - Dt * 2.4f); }
		}
	}

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(Genislik, 30.f); }

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& G, const FSlateRect& Kes, FSlateWindowElementList& Liste,
		int32 Katman, const FWidgetStyle& Stil, bool bEtkin) const override
	{
		const FSlateBrush* Kutu = FCoreStyle::Get().GetBrush("GenericWhiteBox");
		auto Ciz = [&](float X, float Y, float W, float H, const FLinearColor& Renk, int32 K)
		{
			if (W <= 0.f || H <= 0.f) { return; }
			FSlateDrawElement::MakeBox(Liste, Katman + K, G.ToPaintGeometry(FVector2f(W, H), FSlateLayoutTransform(FVector2f(X, Y))),
				Kutu, ESlateDrawEffect::None, Renk);
		};
		const bool bBos = (Yakit <= 0);
		const float Nabiz = bBos ? 0.5f + 0.5f * FMath::Sin(Zaman * 4.5f) : 0.f;
		const float Y0 = 8.f, Yuk = 14.f, X0 = 64.f, HucreG = 34.f, Aralik = 4.f;

		// hücreler
		for (int32 i = 0; i < 4; ++i)
		{
			const float X = X0 + i * (HucreG + Aralik);
			const bool bDolu = i < Yakit;
			const bool bIz = (!bDolu) && ((float)i < Iz - 0.01f);   // az önce harcanan hücre
			Ciz(X - 1.f, Y0 - 1.f, HucreG + 2.f, Yuk + 2.f, bBos ? FLinearColor(0.75f, 0.08f, 0.06f, 0.35f + 0.55f * Nabiz) : FLinearColor(0.f, 0.f, 0.f, 0.6f), 0);
			Ciz(X, Y0, HucreG, Yuk, FLinearColor(0.025f, 0.025f, 0.03f, 0.95f), 1);
			if (bDolu)
			{
				const float P = 1.f + 0.9f * Dolum;
				Ciz(X + 2.f, Y0 + 2.f, HucreG - 4.f, (Yuk - 4.f) * 0.55f, FLinearColor(1.f * P, 0.78f * P, 0.30f * P, 1.f), 3);
				Ciz(X + 2.f, Y0 + 2.f + (Yuk - 4.f) * 0.55f, HucreG - 4.f, (Yuk - 4.f) * 0.45f, FLinearColor(0.85f * P, 0.40f * P, 0.08f * P, 1.f), 3);
			}
			else if (bIz)
			{
				const float A = FMath::Clamp(Iz - (float)i, 0.f, 1.f);
				Ciz(X + 2.f, Y0 + 2.f, HucreG - 4.f, Yuk - 4.f, FLinearColor(0.95f, 0.62f, 0.20f, 0.55f * A), 2);
			}
		}

		// etiketler
		const FSlateFontInfo Kucuk = FCoreStyle::GetDefaultFontStyle("Bold", 10);
		const FLinearColor Soluk(0.80f, 0.80f, 0.76f, 0.80f);
		FSlateDrawElement::MakeText(Liste, Katman + 7, G.ToPaintGeometry(FVector2f(64.f, 14.f), FSlateLayoutTransform(FVector2f(0.f, 8.f))),
			FString(TEXT("ÇAKMAK")), Kucuk, ESlateDrawEffect::None, Soluk);
		const float SolX = X0 + 4 * (HucreG + Aralik) + 4.f;
		FSlateDrawElement::MakeText(Liste, Katman + 7, G.ToPaintGeometry(FVector2f(90.f, 14.f), FSlateLayoutTransform(FVector2f(SolX, 8.f))),
			bBos ? FString(TEXT("BOŞ")) : FString::Printf(TEXT("GAZ %d/4"), Yakit), Kucuk, ESlateDrawEffect::None,
			bBos ? FLinearColor(0.95f, 0.18f, 0.12f, 0.55f + 0.45f * Nabiz) : Soluk);
		if (Yedek > 0)
		{
			FSlateDrawElement::MakeText(Liste, Katman + 7, G.ToPaintGeometry(FVector2f(40.f, 14.f), FSlateLayoutTransform(FVector2f(SolX + 50.f, 8.f))),
				FString::Printf(TEXT("+%d"), Yedek), Kucuk, ESlateDrawEffect::None, FLinearColor(0.80f, 0.80f, 0.76f, 0.5f));
		}
		return Katman + 8;
	}

private:
	static constexpr float Genislik = 300.f;
	bool bVar = false;
	int32 Yakit = 0, Yedek = 0;
	float Iz = 0.f, IzBekle = 0.f, Dolum = 0.f, Zaman = 0.f;
};

TSharedPtr<SCakmakCubugu> GCakmakCubugu;

}

void UCanBileseni::CubukKur()
{
	if (Kok.IsValid() || !GEngine || !GEngine->GameViewport) { return; }
	const FSlateBrush* Beyaz = FCoreStyle::Get().GetBrush("GenericWhiteBox");

	SAssignNew(Sis, SBorder).BorderImage(Beyaz).BorderBackgroundColor(FLinearColor(0.1f, 0.85f, 0.25f, 0.f)).Visibility(EVisibility::HitTestInvisible);

	CubukKutu = SNew(SCanCubugu);
	SAssignNew(GCakmakCubugu, SCakmakCubugu);
	GCakmakCubugu->SetVisibility(EVisibility::Collapsed);
	CubukKutu->SetVisibility(EVisibility::Collapsed);

	SAssignNew(Kok, SOverlay)
		+ SOverlay::Slot()[ Sis.ToSharedRef() ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(FMargin(48.f, 0.f, 0.f, 56.f))[ CubukKutu.ToSharedRef() ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(FMargin(48.f, 0.f, 0.f, 102.f))[ GCakmakCubugu.ToSharedRef() ];
	Kok->SetVisibility(EVisibility::HitTestInvisible);
	GEngine->GameViewport->AddViewportWidgetContent(Kok.ToSharedRef(), 44);
}

void UCanBileseni::CubukKaldir()
{
	if (Kok.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(Kok.ToSharedRef());
	}
	GCakmakCubugu.Reset(); Kok.Reset(); CubukKutu.Reset(); DolguKutu.Reset(); DolguRenk.Reset(); Sis.Reset(); Etiket.Reset();
}

void UCanBileseni::YerelCubuk(float Dt)
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	UWorld* W = GetWorld();
	if (!Pawn || !W || !Pawn->IsLocallyControlled() || W->GetNetMode() == NM_DedicatedServer) { return; }

	// Yerelde şiddet (lanet sistemi her makinede çalışır; istemcide durum eksikse yalnız çubuk, yeşil ton görünmez)
	float Hedef = 0.f;
	if (const ULanetSistemi* L = W->GetSubsystem<ULanetSistemi>()) { Hedef = FMath::Min(L->TasmaSiddeti(Pawn->GetActorLocation()), 1.f); }
	SonSiddet = FMath::FInterpTo(SonSiddet, Hedef, Dt, 2.5f);

	// 15.12: can çubuğu her zaman görünür (önceden yalnız can eksikken ya da taşmadayken çıkıyordu; tam canda hiç görünmediği için "yok" sanılıyordu).
	const bool bGoster = true;
	if (!bGoster && !Kok.IsValid()) { return; }
	CubukKur();
	if (!Kok.IsValid()) { return; }

	Kok->SetVisibility(EtkilesimIpucuYardim::MenuAcik(W) ? EVisibility::Collapsed : EVisibility::HitTestInvisible);   // 23.12: envanterin altinda kalsin
	GosterSayac += Dt;
	CubukKutu->SetVisibility(bGoster ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
	const float Oran = FMath::Clamp(Can / MaksCan, 0.f, 1.f);
	static_cast<SCanCubugu*>(CubukKutu.Get())->Guncelle(Oran, SonSiddet, Dt);
	// 17.12: çakmak barı: çantadaki çakmakların gazı (yakışta ilk gazlı çakmak kullanılır; hepsi boşsa ilki gösterilir).
	if (GCakmakCubugu.IsValid())
	{
		TArray<int32> Yakitlar;
		for (const FString& Ad : UEtkilesimSunucu::CantaOku(Pawn))
		{
			if (Ad.Contains(TEXT("gaz"), ESearchCase::IgnoreCase) || !Ad.Contains(TEXT("akmak"), ESearchCase::IgnoreCase)) { continue; }
			int32 Par = INDEX_NONE;
			Yakitlar.Add(Ad.FindChar(TEXT('('), Par) ? FMath::Clamp(FCString::Atoi(*Ad.Mid(Par + 1)), 0, 4) : 4);
		}
		int32 Aktif = INDEX_NONE, Yedek = 0;
		for (int32 i = 0; i < Yakitlar.Num(); ++i) { if (Yakitlar[i] > 0) { Aktif = i; break; } }
		if (Aktif == INDEX_NONE && Yakitlar.Num() > 0) { Aktif = 0; }
		for (int32 i = 0; i < Yakitlar.Num(); ++i) { if (i != Aktif) { Yedek += Yakitlar[i]; } }
		const bool bVar = (Aktif != INDEX_NONE);
		GCakmakCubugu->SetVisibility(bVar ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
		static_cast<SCakmakCubugu*>(GCakmakCubugu.Get())->Guncelle(bVar, bVar ? Yakitlar[Aktif] : 0, Yedek, Dt);
	}
	// Taşmanın içindeyken ekrana ince yeşil tül; düşük canda kenardan kırmızımsı nabız (hangisi baskınsa o)
	const float Dusuk = FMath::Clamp((0.35f - Oran) / 0.35f, 0.f, 1.f);
	const float Kirmizi = Dusuk * 0.14f * (0.65f + 0.35f * FMath::Sin(GosterSayac * (5.f + Dusuk * 6.f)));
	const float Yesil = SonSiddet * 0.12f;
	Sis->SetBorderBackgroundColor(Kirmizi > Yesil ? FLinearColor(0.55f, 0.02f, 0.02f, Kirmizi) : FLinearColor(0.1f, 0.8f, 0.25f, Yesil));
}
