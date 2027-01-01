#include "ZorlukListe.h"

#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Brushes/SlateColorBrush.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "MyCharacter.h"
#include "OyunDurumu.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SConstraintCanvas.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCanvas.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	// YER TUTUCU karakterler: asıl dört karakter belirlenince burası doldurulur.
	const TCHAR* KarakterAd[1] = { TEXT("REMY") };
	const TCHAR* KarakterAciklama[1] = { TEXT("Genç bir gezgin. Karanlıkta yürümeyi sever, fenerini asla yanından ayırmaz.") };
	constexpr int32 KarakterSayisi = 1;
	const TCHAR* ZorlukAd[4] = { TEXT("Kolay"), TEXT("Normal"), TEXT("Zor"), TEXT("Uzman") };
	const TCHAR* ZorlukAciklama[4] = { TEXT("Sakin."), TEXT("Dengeli."), TEXT("Acımasız."), TEXT("Çılgın.") };

	const FLinearColor Krem(0.84f, 0.80f, 0.70f, 1.f);
	const FLinearColor Soluk(0.55f, 0.52f, 0.46f, 1.f);
	const FLinearColor OkRengi(0.50f, 0.46f, 0.36f, 1.f);

	/** Projenin UI fontu (F_Mahzen, serif/daktilo); yüklenemezse çekirdek kalın font. */
	FSlateFontInfo Yazi(int32 Boyut)
	{
		static TWeakObjectPtr<UObject> Font;
		if (!Font.IsValid())
		{
			Font = LoadObject<UObject>(nullptr, TEXT("/Game/Mahzen/UI/F_Mahzen.F_Mahzen"));
		}
		if (Font.IsValid())
		{
			return FSlateFontInfo(Font.Get(), Boyut);
		}
		return FCoreStyle::GetDefaultFontStyle("Bold", Boyut);
	}

	/** Dolu üçgen ok (◀ / ▶): yatay çizgilerle doldurulur; font glifine bağlı değil. */
	class SUcgenOk : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SUcgenOk) : _Sag(true), _Renk(OkRengi) {}
			SLATE_ARGUMENT(bool, Sag)
			SLATE_ARGUMENT(FLinearColor, Renk)
		SLATE_END_ARGS()
		void Construct(const FArguments& A) { bSag = A._Sag; Renk = A._Renk; }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& L, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const FVector2f S = G.GetLocalSize();
			const int32 N = FMath::Max(2, FMath::RoundToInt(S.Y / 1.5f));
			for (int32 i = 0; i <= N; ++i)
			{
				const float t = static_cast<float>(i) / N;               // 0..1 yukarıdan aşağı
				const float Genlik = S.X * (1.f - FMath::Abs(t * 2.f - 1.f));   // ucu ortada
				const float Y = t * S.Y;
				TArray<FVector2f> P;
				if (bSag) { P.Add(FVector2f(0.f, Y)); P.Add(FVector2f(Genlik, Y)); }
				else { P.Add(FVector2f(S.X - Genlik, Y)); P.Add(FVector2f(S.X, Y)); }
				FSlateDrawElement::MakeLines(L, Layer, G.ToPaintGeometry(), P, ESlateDrawEffect::None, Renk, true, 2.f);
			}
			return Layer;
		}
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(22.0, 30.0); }
	private:
		bool bSag = true;
		FLinearColor Renk = OkRengi;
	};

	/** Arka plan fotoğrafı (bahçeden ev). Dosyadan okunur; paket için DefaultGame.ini'de UI/Menu aşamalanır. */
	const FSlateBrush* ArkaFoto()
	{
		static TStrongObjectPtr<UTexture2D> Doku;
		static FSlateBrush Firca;
		if (!Doku.IsValid())
		{
			Doku.Reset(FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir() / TEXT("UI/Menu/ev_arkaplan.jpg")));
			if (Doku.IsValid())
			{
				Firca.DrawAs = ESlateBrushDrawType::Image;
				Firca.ImageSize = FVector2f(1920.f, 1080.f);
				Firca.SetResourceObject(Doku.Get());
			}
		}
		return Doku.IsValid() ? &Firca : nullptr;
	}

	/** Arka plan: fotoğraf + okunurluk için sağa doğru koyulaşan perde (fotoğraf yoksa eski koyu gradyan). */
	class SArkaPlan : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SArkaPlan) {}
		SLATE_END_ARGS()
		void Construct(const FArguments&) {}
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& L, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const FVector2f S = G.GetLocalSize();
			if (const FSlateBrush* Foto = ArkaFoto())
			{
				FSlateDrawElement::MakeBox(L, Layer, G.ToPaintGeometry(), Foto, ESlateDrawEffect::None, FLinearColor::White);
				TArray<FSlateGradientStop> Perde;
				Perde.Add(FSlateGradientStop(FVector2D(0.0, 0.0), FLinearColor(0.f, 0.f, 0.f, 0.22f)));
				Perde.Add(FSlateGradientStop(FVector2D(S.X * 0.52f, 0.0), FLinearColor(0.f, 0.f, 0.f, 0.16f)));
				Perde.Add(FSlateGradientStop(FVector2D(S.X * 0.70f, 0.0), FLinearColor(0.f, 0.f, 0.f, 0.74f)));
				Perde.Add(FSlateGradientStop(FVector2D(S.X, 0.0), FLinearColor(0.f, 0.f, 0.f, 0.86f)));
				FSlateDrawElement::MakeGradient(L, Layer + 1, G.ToPaintGeometry(), Perde, Orient_Vertical, ESlateDrawEffect::None, FVector4f(0, 0, 0, 0));
				return Layer + 1;
			}
			TArray<FSlateGradientStop> Dur;
			Dur.Add(FSlateGradientStop(FVector2D(0.0, 0.0), FLinearColor(0.045f, 0.042f, 0.048f, 1.f)));
			Dur.Add(FSlateGradientStop(FVector2D(S.X * 0.62f, 0.0), FLinearColor(0.018f, 0.017f, 0.020f, 1.f)));
			Dur.Add(FSlateGradientStop(FVector2D(S.X, 0.0), FLinearColor(0.008f, 0.008f, 0.010f, 1.f)));
			FSlateDrawElement::MakeGradient(L, Layer, G.ToPaintGeometry(), Dur, Orient_Vertical, ESlateDrawEffect::None, FVector4f(0, 0, 0, 0));
			// Alt zemin: yukarıdan aşağı hafifçe açılan bant.
			TArray<FSlateGradientStop> Zemin;
			Zemin.Add(FSlateGradientStop(FVector2D(0.0, S.Y * 0.62f), FLinearColor(0.f, 0.f, 0.f, 0.f)));
			Zemin.Add(FSlateGradientStop(FVector2D(0.0, S.Y), FLinearColor(0.05f, 0.048f, 0.05f, 0.55f)));
			FSlateDrawElement::MakeGradient(L, Layer + 1, G.ToPaintGeometry(FVector2f(S.X * 0.64f, S.Y), FSlateLayoutTransform()), Zemin, Orient_Horizontal, ESlateDrawEffect::None, FVector4f(0, 0, 0, 0));
			return Layer + 1;
		}
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(100.0, 100.0); }
	};

	/** Panelin alt kısmındaki sönük sembol (çember + beş köşeli yıldız), Devour'daki sigil gibi. */
	class SSigil : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SSigil) {}
		SLATE_END_ARGS()
		void Construct(const FArguments&) {}
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& L, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const FVector2f S = G.GetLocalSize();
			const FVector2f C = S * 0.5f;
			const float R = FMath::Min(S.X, S.Y) * 0.5f;
			const FLinearColor Renk(0.42f, 0.14f, 0.13f, 0.20f);
			auto Cember = [&](float Yar, float Kal)
			{
				TArray<FVector2f> P;
				for (int32 i = 0; i <= 64; ++i) { const float A = i * 2.f * PI / 64.f; P.Add(C + FVector2f(FMath::Cos(A), FMath::Sin(A)) * Yar); }
				FSlateDrawElement::MakeLines(L, Layer, G.ToPaintGeometry(), P, ESlateDrawEffect::None, Renk, true, Kal);
			};
			Cember(R, 2.f);
			Cember(R * 0.88f, 1.f);
			Cember(R * 0.40f, 1.f);
			TArray<FVector2f> Yildiz;
			for (int32 i = 0; i <= 5; ++i)
			{
				const float A = -PI / 2.f + ((i * 2) % 5) * 2.f * PI / 5.f;
				Yildiz.Add(C + FVector2f(FMath::Cos(A), FMath::Sin(A)) * R * 0.88f);
			}
			FSlateDrawElement::MakeLines(L, Layer, G.ToPaintGeometry(), Yildiz, ESlateDrawEffect::None, Renk, true, 2.f);
			return Layer;
		}
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(300.0, 300.0); }
	};
}

// GEÇİCİ (zaman tasarrufu, 25.11): 1 iken zorluk ekranı hiç görünmez, oyun doğrudan Normal zorlukla başlar.
// Geri getirmek için varsayılanı 0 yap (ya da konsolda `mahzen.ZorlukAtla 0`).
static TAutoConsoleVariable<int32> CVarZorlukAtla(TEXT("mahzen.ZorlukAtla"), 0,
	TEXT("1: zorluk/karakter ekranını atla ve Normal zorlukla doğrudan başla (geçici test kolaylığı), 0: ekranı göster."));

void UZorlukListe::NativeConstruct()
{
	Super::NativeConstruct();
	Guncelle();
	if (CVarZorlukAtla.GetValueOnGameThread() > 0 && GetWorld())
	{
		SeciliZorluk = 4;                 // Uzman
		bBaslatiliyor = true;
		SetVisibility(ESlateVisibility::Collapsed);
		// Seviye Blueprint'inin kurulumu bitsin diye kısa GERÇEK zamanlı gecikme (dünya zamanı donuk: Timer çalışmaz).
		BaslatTicker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this, [this](float) { OyunuGercekteBaslat(); return false; }), 0.25f);
	}
}

void UZorlukListe::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	TxtZorluk.Reset(); TxtZorlukAciklama.Reset(); TxtKarakterAd.Reset(); TxtKarakterAciklama.Reset(); TxtPortre.Reset();
	Karartma.Reset();
	for (TSharedPtr<SBorder>& N : Noktalar) { N.Reset(); }
}

TSharedRef<SWidget> UZorlukListe::OkDugmesi(const FString& Isaret, TFunction<void()> Islem)
{
	return SNew(SButton)
		.ButtonStyle(&OkStili)
		.ContentPadding(FMargin(6.f, 8.f))
		.OnClicked(FOnClicked::CreateWeakLambda(this, [Islem]() { Islem(); return FReply::Handled(); }))
		[
			SNew(SUcgenOk).Sag(Isaret == TEXT(">"))
		];
}

TSharedRef<SWidget> UZorlukListe::RebuildWidget()
{
	PortreDokusu = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/T_Remy_Portre.T_Remy_Portre"));
	BoyDokusu = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/T_Remy_Boy.T_Remy_Boy"));
	BoyFircasi = FSlateBrush();
	BoyFircasi.DrawAs = ESlateBrushDrawType::Image;
	BoyFircasi.ImageSize = FVector2f(407.f, 640.f);
	if (BoyDokusu) { BoyFircasi.SetResourceObject(BoyDokusu); }
	PortreFircasi = FSlateBrush();
	PortreFircasi.DrawAs = ESlateBrushDrawType::Image;
	PortreFircasi.ImageSize = FVector2f(208.f, 195.f);
	if (PortreDokusu) { PortreFircasi.SetResourceObject(PortreDokusu); }

	OkStili = FButtonStyle()
		.SetNormal(FSlateColorBrush(FLinearColor(0.f, 0.f, 0.f, 0.f)))
		.SetHovered(FSlateColorBrush(FLinearColor(1.f, 1.f, 1.f, 0.08f)))
		.SetPressed(FSlateColorBrush(FLinearColor(1.f, 1.f, 1.f, 0.15f)))
		.SetNormalPadding(FMargin(0.f)).SetPressedPadding(FMargin(0.f));
	BaslaStili = FButtonStyle()
		.SetNormal(FSlateColorBrush(FLinearColor(0.24f, 0.015f, 0.025f, 1.f)))
		.SetHovered(FSlateColorBrush(FLinearColor(0.38f, 0.025f, 0.04f, 1.f)))
		.SetPressed(FSlateColorBrush(FLinearColor(0.16f, 0.01f, 0.018f, 1.f)))
		.SetNormalPadding(FMargin(0.f)).SetPressedPadding(FMargin(0.f));

	static const FSlateColorBrush Duz(FLinearColor::White);

	// İnce çerçeveli koyu panel.
	auto Cerceveli = [](TSharedRef<SWidget> Icerik, const FLinearColor& Zemin, const FLinearColor& Kenar, float Kalinlik) -> TSharedRef<SWidget>
	{
		return SNew(SBorder).BorderImage(&Duz).BorderBackgroundColor(Kenar).Padding(Kalinlik)
			[
				SNew(SBorder).BorderImage(&Duz).BorderBackgroundColor(Zemin).Padding(0.f)[ Icerik ]
			];
	};
	const FLinearColor PanelZemin(0.025f, 0.024f, 0.028f, 0.94f);
	const FLinearColor PanelKenar(0.62f, 0.60f, 0.58f, 0.55f);

	// Zorluk göstergesindeki 4 nokta.
	TSharedRef<SHorizontalBox> NoktaSirasi = SNew(SHorizontalBox);
	for (int32 i = 0; i < 4; ++i)
	{
		NoktaSirasi->AddSlot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)
		[
			SNew(SBox).WidthOverride(11.f).HeightOverride(11.f)
			[
				SAssignNew(Noktalar[i], SBorder).BorderImage(&Duz).BorderBackgroundColor(FLinearColor(0.2f, 0.2f, 0.2f, 1.f))
			]
		];
	}

	// Referans tuval 1920x1080; ekran oranına göre ölçeklenir. Konumlar Devour ekran görüntüsünden alındı.
	TSharedRef<SCanvas> Tuval = SNew(SCanvas);

	// Sol üst: geri.
	Tuval->AddSlot().Position(FVector2D(36.0, 14.0)).Size(FVector2D(150.0, 44.0))
	[
		SNew(SButton).ButtonStyle(&OkStili).ContentPadding(FMargin(10.f, 4.f))
		.OnClicked(FOnClicked::CreateWeakLambda(this, [this]()
		{
			if (UWorld* W = GetWorld())
			{
				UOyunDurumu::ModAyarla(EOyunModu::Menu);
				UGameplayStatics::OpenLevel(W, FName(TEXT("AnaMenu")));
			}
			return FReply::Handled();
		}))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 12.f, 0.f)
			[ SNew(SBox).WidthOverride(14.f).HeightOverride(20.f)[ SNew(SUcgenOk).Sag(false).Renk(Soluk) ] ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[ SNew(STextBlock).Text(FText::FromString(TEXT("Geri"))).Font(Yazi(26)).ColorAndOpacity(FSlateColor(Krem)) ]
		]
	];

	// Sol orta: oyuncu etiketi (Devour'daki "Player 1 / Host").
	Tuval->AddSlot().Position(FVector2D(410.0, 235.0)).Size(FVector2D(400.0, 110.0))
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[ SNew(STextBlock).Text(FText::FromString(TEXT("Oyuncu 1"))).Font(Yazi(36)).ColorAndOpacity(FSlateColor(Krem)).ShadowOffset(FVector2D(1, 1)) ]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[ SNew(STextBlock).Text(FText::FromString(TEXT("Sunucu"))).Font(Yazi(36)).ColorAndOpacity(FSlateColor(Krem)).ShadowOffset(FVector2D(1, 1)) ]
	];

	// Sol: tam boy Remy (Devour'da etiketin altında duran karakter).
	Tuval->AddSlot().Position(FVector2D(406.0, 350.0)).Size(FVector2D(407.0, 640.0))
	[ SNew(SImage).Image(&BoyFircasi) ];

	// Sağ panel: "Karakter:" etiketi + kart.
	Tuval->AddSlot().Position(FVector2D(1296.0, 64.0)).Size(FVector2D(300.0, 40.0))
	[ SNew(STextBlock).Text(FText::FromString(TEXT("Karakter:"))).Font(Yazi(28)).ColorAndOpacity(FSlateColor(Krem)) ];

	Tuval->AddSlot().Position(FVector2D(1277.0, 105.0)).Size(FVector2D(579.0, 245.0))
	[
		Cerceveli(SNew(SSpacer), PanelZemin, PanelKenar, 1.f)
	];
	// Portre (kırmızı zeminli kare).
	Tuval->AddSlot().Position(FVector2D(1333.0, 127.0)).Size(FVector2D(208.0, 195.0))
	[
		Cerceveli(
			SNew(SBorder).BorderImage(&Duz).BorderBackgroundColor(FLinearColor(0.20f, 0.025f, 0.035f, 1.f)).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[ SNew(SImage).Image(&PortreFircasi) ],
			FLinearColor(0.2f, 0.02f, 0.03f, 1.f), FLinearColor(0.45f, 0.43f, 0.42f, 0.9f), 2.f)
	];
	Tuval->AddSlot().Position(FVector2D(1565.0, 130.0)).Size(FVector2D(270.0, 44.0))
	[ SAssignNew(TxtKarakterAd, STextBlock).Font(Yazi(36)).ColorAndOpacity(FSlateColor(Krem)) ];
	Tuval->AddSlot().Position(FVector2D(1565.0, 182.0)).Size(FVector2D(268.0, 80.0))
	[ SAssignNew(TxtKarakterAciklama, STextBlock).Font(Yazi(18)).ColorAndOpacity(FSlateColor(Krem)).AutoWrapText(true) ];
	Tuval->AddSlot().Position(FVector2D(1568.0, 274.0)).Size(FVector2D(228.0, 42.0))
	[
		SNew(SButton).ButtonStyle(&OkStili).ContentPadding(FMargin(0.f))
		.HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			Cerceveli(
				SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
				[ SNew(STextBlock).Text(FText::FromString(TEXT("KIYAFET"))).Font(Yazi(28)).ColorAndOpacity(FSlateColor(Krem)) ],
				FLinearColor(0.14f, 0.14f, 0.13f, 1.f), FLinearColor(0.40f, 0.38f, 0.36f, 0.9f), 1.f)
		]
	];
	Tuval->AddSlot().Position(FVector2D(1284.0, 200.0)).Size(FVector2D(40.0, 56.0))
	[ OkDugmesi(TEXT("<"), [this]() { KarakterDegistir(-1); }) ];
	Tuval->AddSlot().Position(FVector2D(1810.0, 200.0)).Size(FVector2D(40.0, 56.0))
	[ OkDugmesi(TEXT(">"), [this]() { KarakterDegistir(1); }) ];

	// "Zorluk:" etiketi + seçici.
	Tuval->AddSlot().Position(FVector2D(1296.0, 372.0)).Size(FVector2D(300.0, 40.0))
	[ SNew(STextBlock).Text(FText::FromString(TEXT("Zorluk:"))).Font(Yazi(28)).ColorAndOpacity(FSlateColor(Krem)) ];
	Tuval->AddSlot().Position(FVector2D(1277.0, 404.0)).Size(FVector2D(579.0, 70.0))
	[
		Cerceveli(SNew(SSpacer), PanelZemin, PanelKenar, 1.f)
	];
	Tuval->AddSlot().Position(FVector2D(1400.0, 404.0)).Size(FVector2D(333.0, 70.0))
	[
		SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[ SAssignNew(TxtZorluk, STextBlock).Font(Yazi(34)).ColorAndOpacity(FSlateColor(Krem)) ]
	];
	Tuval->AddSlot().Position(FVector2D(1284.0, 411.0)).Size(FVector2D(40.0, 56.0))
	[ OkDugmesi(TEXT("<"), [this]() { ZorlukDegistir(-1); }) ];
	Tuval->AddSlot().Position(FVector2D(1810.0, 411.0)).Size(FVector2D(40.0, 56.0))
	[ OkDugmesi(TEXT(">"), [this]() { ZorlukDegistir(1); }) ];
	Tuval->AddSlot().Position(FVector2D(1296.0, 492.0)).Size(FVector2D(540.0, 30.0))
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ NoktaSirasi ]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10.f, 0.f, 0.f, 0.f)
		[ SAssignNew(TxtZorlukAciklama, STextBlock).Font(Yazi(20)).ColorAndOpacity(FSlateColor(Soluk)) ]
	];

	// Alt orta: sönük sigil.
	Tuval->AddSlot().Position(FVector2D(1416.0, 560.0)).Size(FVector2D(300.0, 300.0))
	[ SNew(SSigil) ];

	// Başlat.
	Tuval->AddSlot().Position(FVector2D(1275.0, 964.0)).Size(FVector2D(582.0, 74.0))
	[
		SNew(SBorder).BorderImage(&Duz).BorderBackgroundColor(FLinearColor(0.50f, 0.05f, 0.06f, 1.f)).Padding(2.f)
		[
			SNew(SButton).ButtonStyle(&BaslaStili)
			.HAlign(HAlign_Center).VAlign(VAlign_Center).ContentPadding(FMargin(0.f))
			.OnClicked(FOnClicked::CreateWeakLambda(this, [this]() { OyunuBaslat(); return FReply::Handled(); }))
			[ SNew(STextBlock).Text(FText::FromString(TEXT("OYUNA BAŞLA"))).Font(Yazi(40)).ColorAndOpacity(FSlateColor(Krem)) ]
		]
	];
	Tuval->AddSlot().Position(FVector2D(1780.0, 1046.0)).Size(FVector2D(80.0, 24.0))
	[ SNew(STextBlock).Text(FText::FromString(TEXT("v1.0"))).Font(Yazi(18)).ColorAndOpacity(FSlateColor(Krem)) ];

	return SNew(SOverlay)
		+ SOverlay::Slot()[ SNew(SArkaPlan) ]
		+ SOverlay::Slot()
		[
			SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
			[
				SNew(SBox).WidthOverride(1920.f).HeightOverride(1080.f)[ Tuval ]
			]
		]
		// Başlatılırken kararma.
		+ SOverlay::Slot()
		[
			SAssignNew(Karartma, SBorder).BorderImage(&Duz).BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.f)).Visibility(EVisibility::HitTestInvisible)
		];
}

void UZorlukListe::Guncelle()
{
	if (TxtZorluk.IsValid()) { TxtZorluk->SetText(FText::FromString(ZorlukAd[SeciliZorluk - 1])); }
	if (TxtZorlukAciklama.IsValid()) { TxtZorlukAciklama->SetText(FText::FromString(ZorlukAciklama[SeciliZorluk - 1])); }
	if (TxtKarakterAd.IsValid()) { TxtKarakterAd->SetText(FText::FromString(KarakterAd[SeciliKarakter])); }
	if (TxtKarakterAciklama.IsValid()) { TxtKarakterAciklama->SetText(FText::FromString(KarakterAciklama[SeciliKarakter])); }
	if (TxtPortre.IsValid()) { TxtPortre->SetText(FText::FromString(FString::FromInt(SeciliKarakter + 1))); }
	for (int32 i = 0; i < 4; ++i)
	{
		if (Noktalar[i].IsValid())
		{
			Noktalar[i]->SetBorderBackgroundColor(i < SeciliZorluk ? FLinearColor(0.72f, 0.08f, 0.09f, 1.f) : FLinearColor(0.2f, 0.2f, 0.2f, 1.f));
		}
	}
}

void UZorlukListe::ZorlukDegistir(int32 Yon)
{
	if (bBaslatiliyor) { return; }
	SeciliZorluk = (SeciliZorluk - 1 + Yon + 4) % 4 + 1;
	Guncelle();
}

void UZorlukListe::KarakterDegistir(int32 Yon)
{
	if (bBaslatiliyor) { return; }
	SeciliKarakter = (SeciliKarakter + Yon + KarakterSayisi) % KarakterSayisi;
	Guncelle();
}

void UZorlukListe::OyunuBaslat()
{
	if (bBaslatiliyor || !GetWorld()) { return; }
	bBaslatiliyor = true;
	BaslatTicker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this, [this](float) { OyunuGercekteBaslat(); return false; }), 1.2f);
}

void UZorlukListe::OyunuGercekteBaslat()
{
	// Ekranın Construct'ı dünyayı dondurmuştu (time dilation ~1e-4): oyun akmaya başlasın.
	UGameplayStatics::SetGlobalTimeDilation(this, 1.0f);
	if (AMyCharacter* Karakter = Cast<AMyCharacter>(UGameplayStatics::GetActorOfClass(this, AMyCharacter::StaticClass())))
	{
		Karakter->zorlukdereceleri = SeciliZorluk;
		Karakter->Sayacim();
	}
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		PC->bShowMouseCursor = false;
		UWidgetBlueprintLibrary::SetInputMode_GameOnly(PC);
	}
	RemoveFromParent();
}

void UZorlukListe::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (bBaslatiliyor && Karartma.IsValid())
	{
		KararmaAlfa = FMath::Min(1.f, KararmaAlfa + InDeltaTime / 1.1f);
		Karartma->SetBorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, KararmaAlfa));
	}
}
