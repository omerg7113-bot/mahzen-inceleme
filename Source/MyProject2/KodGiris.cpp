#include "KodGiris.h"
#include "MahzenOturum.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/BorderSlot.h"
#include "Components/Button.h"
#include "Components/EditableText.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Styling/CoreStyle.h"

namespace
{
	constexpr int32 KodUzunlugu = 5;

	FSlateFontInfo Yazitipi(int32 Boyut)
	{
		return FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), Boyut);
	}

	UTextBlock* YaziKur(UWidgetTree* Agac, const TCHAR* Metin, int32 Boyut, const FLinearColor& Renk)
	{
		UTextBlock* Y = Agac->ConstructWidget<UTextBlock>();
		Y->SetText(FText::FromString(Metin));
		Y->SetFont(Yazitipi(Boyut));
		Y->SetColorAndOpacity(FSlateColor(Renk));
		Y->SetJustification(ETextJustify::Center);
		return Y;
	}

	UButton* DugmeKur(UWidgetTree* Agac, const TCHAR* Etiket, const FLinearColor& Zemin)
	{
		UButton* D = Agac->ConstructWidget<UButton>();
		D->SetBackgroundColor(Zemin);
		D->AddChild(YaziKur(Agac, Etiket, 30, FLinearColor::White));
		return D;
	}

	UVerticalBoxSlot* Ekle(UVerticalBox* Kutu, UWidget* Cocuk, float Ust)
	{
		UVerticalBoxSlot* S = Cast<UVerticalBoxSlot>(Kutu->AddChild(Cocuk));
		if (S)
		{
			S->SetHorizontalAlignment(HAlign_Fill);
			S->SetPadding(FMargin(0.f, Ust, 0.f, 0.f));
		}
		return S;
	}
}

// ─── ODA KODU GİRİŞİ ────────────────────────────────────────────────────────

TSharedRef<SWidget> UKodGirisWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		// Tam ekran karartma
		UBorder* Karartma = WidgetTree->ConstructWidget<UBorder>();
		Karartma->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.88f));
		WidgetTree->RootWidget = Karartma;

		// Ortadaki kart
		UBorder* Kart = WidgetTree->ConstructWidget<UBorder>();
		Kart->SetBrushColor(FLinearColor(0.10f, 0.085f, 0.07f, 1.f));
		Kart->SetPadding(FMargin(60.f, 44.f));
		if (UBorderSlot* S = Cast<UBorderSlot>(Karartma->AddChild(Kart)))
		{
			S->SetHorizontalAlignment(HAlign_Center);
			S->SetVerticalAlignment(VAlign_Center);
		}

		UVerticalBox* Dikey = WidgetTree->ConstructWidget<UVerticalBox>();
		Kart->AddChild(Dikey);

		Ekle(Dikey, YaziKur(WidgetTree, TEXT("ODA KODU"), 46, FLinearColor::White), 0.f);
		Ekle(Dikey, YaziKur(WidgetTree, TEXT("Arkadaşının söylediği 5 haneli kodu yaz"), 20,
			FLinearColor(0.75f, 0.72f, 0.66f, 1.f)), 8.f);

		// Kod kutusu: açık zemin üstüne SİYAH yazı değil, KOYU zemin üstüne BEYAZ yazı.
		USizeBox* Olcu = WidgetTree->ConstructWidget<USizeBox>();
		Olcu->SetWidthOverride(560.f);
		Olcu->SetHeightOverride(104.f);
		UBorder* KutuZemin = WidgetTree->ConstructWidget<UBorder>();
		KutuZemin->SetBrushColor(FLinearColor(0.02f, 0.02f, 0.02f, 1.f));
		KutuZemin->SetPadding(FMargin(20.f, 8.f));
		Olcu->AddChild(KutuZemin);

		Kutu = WidgetTree->ConstructWidget<UEditableText>();
		Kutu->SetHintText(FText::FromString(TEXT("_ _ _ _ _")));
		Kutu->SetFont(Yazitipi(58));
		Kutu->SetJustification(ETextJustify::Center);
		Kutu->WidgetStyle.ColorAndOpacity = FSlateColor(FLinearColor::White);
		Kutu->OnTextChanged.AddDynamic(this, &UKodGirisWidget::MetinDegisti);
		Kutu->OnTextCommitted.AddDynamic(this, &UKodGirisWidget::MetinOnaylandi);
		if (UBorderSlot* S = Cast<UBorderSlot>(KutuZemin->AddChild(Kutu)))
		{
			S->SetVerticalAlignment(VAlign_Center);
			S->SetHorizontalAlignment(HAlign_Fill);
		}
		Ekle(Dikey, Olcu, 28.f);

		Durum = YaziKur(WidgetTree, TEXT(""), 22, FLinearColor(1.f, 0.82f, 0.35f, 1.f));
		Ekle(Dikey, Durum, 18.f);

		BtnKatil = DugmeKur(WidgetTree, TEXT("KATIL"), FLinearColor(0.45f, 0.10f, 0.08f, 1.f));
		BtnKatil->OnClicked.AddDynamic(this, &UKodGirisWidget::KatilTikla);
		Ekle(Dikey, BtnKatil, 26.f);

		BtnGeri = DugmeKur(WidgetTree, TEXT("GERİ"), FLinearColor(0.20f, 0.18f, 0.16f, 1.f));
		BtnGeri->OnClicked.AddDynamic(this, &UKodGirisWidget::GeriTikla);
		Ekle(Dikey, BtnGeri, 12.f);
	}
	return Super::RebuildWidget();
}

void UKodGirisWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UMahzenOturum* Oturum = UMahzenOturum::Al(this))
	{
		Oturum->OnDurum.AddWeakLambda(this, [this](const FString& Metin)
		{
			DurumYaz(Metin, FLinearColor(1.f, 0.82f, 0.35f, 1.f));
		});
	}
	if (Kutu)
	{
		Kutu->SetKeyboardFocus();
	}
}

FReply UKodGirisWidget::NativeOnKeyDown(const FGeometry& Geometri, const FKeyEvent& Olay)
{
	if (Olay.GetKey() == EKeys::Escape)
	{
		GeriTikla();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(Geometri, Olay);
}

void UKodGirisWidget::DurumYaz(const FString& Metin, const FLinearColor& Renk)
{
	if (Durum)
	{
		Durum->SetText(FText::FromString(Metin));
		Durum->SetColorAndOpacity(FSlateColor(Renk));
	}
}

void UKodGirisWidget::MetinDegisti(const FText& Metin)
{
	// Boşluk/işaretleri at, BÜYÜK harfe çevir, 5 karaktere kırp.
	if (bDuzeltiyor || !Kutu)
	{
		return;
	}
	FString Temiz;
	for (const TCHAR C : Metin.ToString())
	{
		if (FChar::IsAlnum(C) && Temiz.Len() < KodUzunlugu)
		{
			Temiz.AppendChar(FChar::ToUpper(C));
		}
	}
	if (Temiz != Metin.ToString())
	{
		bDuzeltiyor = true;
		Kutu->SetText(FText::FromString(Temiz));
		bDuzeltiyor = false;
	}
}

void UKodGirisWidget::MetinOnaylandi(const FText& Metin, ETextCommit::Type Yontem)
{
	if (Yontem == ETextCommit::OnEnter)
	{
		KatilTikla();
	}
}

void UKodGirisWidget::KatilTikla()
{
	const FString Kod = Kutu ? Kutu->GetText().ToString().TrimStartAndEnd().ToUpper() : FString();
	const FLinearColor Uyari(1.f, 0.35f, 0.3f, 1.f);

	if (Kod.Len() != KodUzunlugu)
	{
		DurumYaz(FString::Printf(TEXT("Kod %d haneli olmalı."), KodUzunlugu), Uyari);
		return;
	}
	UMahzenOturum* Oturum = UMahzenOturum::Al(this);
	if (!Oturum)
	{
		DurumYaz(TEXT("Oturum sistemi yok."), Uyari);
		return;
	}
	if (!Oturum->SteamAktifMi())
	{
		DurumYaz(TEXT("Katılmak için Steam açık ve giriş yapılmış olmalı."), Uyari);
		return;
	}
	DurumYaz(TEXT("Aranıyor..."), FLinearColor::White);
	Oturum->OturumAraVeKatil(Kod);   // sonucu OnDurum ile bu yazıya gelir
}

void UKodGirisWidget::GeriTikla()
{
	RemoveFromParent();
}
