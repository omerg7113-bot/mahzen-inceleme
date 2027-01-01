#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"
#include "Styling/SlateBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"

class UPrimitiveComponent;
class AActor;
class APawn;
class APlayerController;

/**
 * Etkileşim ipucu (17.11, AA/AAA düzeni): ekran ortasında nişan halkası+noktası, sağında eşya adı (siyah kenarlı beyaz) ve
 * [tuş] eylem satırı; hedefin ekran izdüşümüne oturan ince köşe çerçevesi. Yumuşak belirme/kaybolma.
 * Tek HUD: hem mobilya (AMobilyaYoneticisi) hem eski Blueprint etkileşim hedefleri bunu kullanır.
 */
class SEtkilesimIpucu : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SEtkilesimIpucu) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);

	/** Her karede çağrılır. Hedef yoksa bHedef=false (Alfa söner). PikselKutu: viewport pikseli. */
	void Ayarla(bool bHedef, bool bKutuVar, const FBox2D& PikselKutu, const FVector2D& ViewportPiksel, const FString& Isim, const FString& Eylem, const FString& Tus, float DeltaSn, float Mesafe = 0.f);

	/** Tamamen sönmüş mü (widget kaldırılabilir). */
	bool Sonmus() const { return Alfa <= 0.001f && !bHedef; }

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(100.0, 100.0); }

private:
	bool bHedef = false;
	bool bKutuVar = false;
	bool bGosterVar = false;
	FString KutuKimlik;
	float Alfa = 0.f;
	FBox2D Kutu = FBox2D(ForceInit);
	FVector2D Viewport = FVector2D(1920.0, 1080.0);
	FString Isim, Eylem, Tus;
	FSlateRoundedBoxBrush ZeminFirca = FSlateRoundedBoxBrush(FLinearColor(0.f, 0.f, 0.f, 0.60f), 9.0f);
	FSlateRoundedBoxBrush TusFirca = FSlateRoundedBoxBrush(FLinearColor(0.02f, 0.02f, 0.02f, 0.85f), 5.0f, FLinearColor::White, 2.0f);
};

namespace EtkilesimIpucuYardim
{
	/** Envanter, H haritasi ya da duraklatma menusu acik mi: oyun ici yazilar o sirada gizlenir. */
	bool MenuAcik(const UWorld* W);

	/** Bileşenin (yerel kutu köşeleri dönüşümlü) viewport piksel dikdörtgeni; görünür nokta yoksa false. */
	bool BilesenKutusu(APlayerController* PC, UPrimitiveComponent* Bilesen, FBox2D& Kutu);

	/** Aktörün görünür statik/iskelet mesh bileşenlerinin birleşik piksel dikdörtgeni. */
	bool AktorKutusu(APlayerController* PC, AActor* Aktor, FBox2D& Kutu);

	/** LAZER: kamera ortasından (oyuncu bakışı) Visibility kanalında ince ışın; ilk çarpan aktör (yoksa null). */
	AActor* LazerAktoru(APlayerController* PC, APawn* Pawn, float Menzil);

	/** İki aktör aynı nesne mi (aynı aktör, ata/çocuk ya da sahip ilişkisi). */
	bool AktorEslesir(const AActor* A, const AActor* B);

	/**
	 * Blueprint hedefi (H) şu an alınabilir/kullanılabilir mi. Normalde lazerin değdiği eşya H ile eşleşmeli.
	 * Çekmece / dolap kapağı içine konmuş anahtarlarda: kap KAPALIYSA false; AÇIKSA lazerin kabın herhangi bir yerine
	 * (gövde, iç duvar, çekmece) değmesi yeter (anahtarın küçük çarpışması yüzünden alınamama sorununu önler).
	 */
	bool HedefErisilebilir(APlayerController* PC, APawn* Pawn, AActor* H, float Menzil);

	/** Eski Blueprint etkileşim bileşeninin (BPC_EtkilesimVurgu) kendi seçtiği hedef ve metinleri. */
	bool BPHedefOku(APawn* Pawn, AActor*& Hedef, FString& Eylem, FString& Tus, bool& bGorunur);

	/** AÇIK çekmece/dolap içinde, oyuncunun bakışında alınabilir en iyi anahtar (yoksa null). */
	AActor* KapAnahtariBul(APlayerController* PC, APawn* Pawn, float Menzil);

	/** Tuşa basıldığında: Blueprint hedefi lazerin değdiği eşyayla aynı DEĞİLSE true (etkileşim engellenir). */
	bool BPHedefiLazerleUyusmuyor(APawn* Pawn, float Menzil);
}
