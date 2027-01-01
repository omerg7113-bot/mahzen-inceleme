#include "FenerPiliWidget.h"

#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

void UFenerPiliWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!RecSure && !RecNokta)
	{
		return;
	}

	const double Simdi = FPlatformTime::Seconds();
	if (RecBaslangic < 0.0)
	{
		RecBaslangic = Simdi;
	}
	const double Gecen = Simdi - RecBaslangic;

	if (RecSure)
	{
		// Videodaki gibi SS:DD:ss (saat yok; dakika:saniye:yüzde-saniye)
		const int32 Dk = FMath::FloorToInt(Gecen / 60.0) % 100;
		const int32 Sn = FMath::FloorToInt(FMath::Fmod(Gecen, 60.0));
		const int32 Yz = FMath::FloorToInt(FMath::Fmod(Gecen, 1.0) * 100.0);
		RecSure->SetText(FText::FromString(FString::Printf(TEXT("%02d:%02d:%02d"), Dk, Sn, Yz)));
	}
	if (RecNokta)
	{
		// Yarım saniyede bir yanıp söner
		RecNokta->SetRenderOpacity(FMath::Fmod(Gecen, 1.0) < 0.5 ? 1.f : 0.f);
	}
}

void UFenerPiliWidget::Guncelle(float Yuzde, FLinearColor Renk)
{
	const float Doluluk = FMath::Clamp(Yuzde, 0.f, 1.f);

	if (PilCubugu)
	{
		PilCubugu->SetPercent(Doluluk);
		PilCubugu->SetFillColorAndOpacity(Renk);
	}

	if (PilYazisi)
	{
		// Yüzde yukarı yuvarlanmıyor: 0.4% kalmışken "%1" yazması yanıltıcı olur.
		const int32 Tam = FMath::FloorToInt(Doluluk * 100.f + 0.5f);
		// Retro sayaç görünümü: üç hane sıfır dolgulu, yazı genişliği hiç oynamıyor.
		PilYazisi->SetText(FText::FromString(FString::Printf(TEXT("%03d%%"), Tam)));
		PilYazisi->SetColorAndOpacity(FSlateColor(Renk));
	}

	if (PilBasi)
	{
		PilBasi->SetColorAndOpacity(Renk);
	}

	// Düşük pil biçim ipucu (BP animasyonu): yalnız durum değişince, tek çağrı.
	const bool bDusuk = Doluluk < DusukPilEsigi;
	if (bDusuk != bSonDusukPil)
	{
		bSonDusukPil = bDusuk;
		DusukPil(bDusuk);
	}
}
