#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

/**
 * Devour (2021 ilk sürüm) tarzı fener göstergesi (29.11): sağ üstte mor parlamalı yuvarlak halka, içinde tebeşirle çizilmiş
 * diyagonal fener simgesi. Halka yayı pil yüzdesini gösterir (üstten saat yönünde dolu), fener kapalıyken soluk, pil az iken
 * (kırmızı eşik) kırmızıya döner ve yanıp söner. Yalnız oynanış kipinde çizilir. Resim varlığı yok: hepsi çizgi/poligon.
 */
class SDevourFenerHalka : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SDevourFenerHalka) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);

	/** Her karede/değişimde çağrılır. Yuzde 0..1, Renk: pil rengi (UFenerPili::Renk). */
	void Ayarla(float InYuzde, bool bInFenerAcik, const FLinearColor& InRenk);

	/** Sol üstte gösterilen taşınan eşya (görev çantasındaki son eşyanın kimliği, örn. "sigorta_k"); boşsa simge yok. */
	void EsyaAyarla(const FString& InEsyaId) { EsyaId = InEsyaId; }

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(100.0, 100.0); }

private:
	float Yuzde = 1.f;
	bool bFenerAcik = false;
	FLinearColor PilRengi = FLinearColor::White;
	FString EsyaId;
	/** Fener açılıp kapanırken yumuşak geçiş (0 kapalı, 1 açık). */
	mutable float AcikAlfa = 0.f;
};
