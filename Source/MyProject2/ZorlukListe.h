#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Styling/SlateTypes.h"
#include "Containers/Ticker.h"
#include "ZorlukListe.generated.h"

class UButton;
class UTextBlock;
class UImage;
class STextBlock;
class SBorder;

/**
 * Karakter + zorluk seçim ekranı (24.11, Devour tarzı): koyu, sakin, düz zeminli; sağda panel —
 * karakter kartı (◀ ▶), zorluk seçici (◀ Normal ▶), kırmızı "OYUNA BAŞLA".
 * Görünümün TAMAMI Slate ile bu sınıfta kurulur (RebuildWidget); /Game/blueprint/NewWidgetBlueprint'in tasarımcı ağacı kullanılmaz.
 * Başlatma: zorluk karaktere yazılır, 1.2 sn kararma, sonra `AMyCharacter::Sayacim()` (eski BP akışının aynısı).
 * Karakterler henüz YER TUTUCU (4 adet); asıl karakterler belirlenince KarakterAd/KarakterAciklama dizileri doldurulur.
 */
UCLASS()
class MYPROJECT2_API UZorlukListe : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

	// Eski tasarımcı ağacından kalanlar (artık kullanılmıyor, geriye uyumluluk için).
	UPROPERTY(meta = (BindWidgetOptional)) UButton* Btn_easy;
	UPROPERTY(meta = (BindWidgetOptional)) UButton* Btn_normal;
	UPROPERTY(meta = (BindWidgetOptional)) UButton* Btn_hard;
	UPROPERTY(meta = (BindWidgetOptional)) UButton* Btn_expert;
	UPROPERTY(meta = (BindWidgetOptional)) UTextBlock* Txt_Aciklama;
	UPROPERTY(meta = (BindWidgetOptional)) UImage* Pip_1;
	UPROPERTY(meta = (BindWidgetOptional)) UImage* Pip_2;
	UPROPERTY(meta = (BindWidgetOptional)) UImage* Pip_3;
	UPROPERTY(meta = (BindWidgetOptional)) UImage* Pip_4;

private:
	TSharedRef<SWidget> OkDugmesi(const FString& Isaret, TFunction<void()> Islem);
	void Guncelle();
	void ZorlukDegistir(int32 Yon);
	void KarakterDegistir(int32 Yon);
	void OyunuBaslat();
	void OyunuGercekteBaslat();

	int32 SeciliZorluk = 4;    // 1 Kolay, 2 Normal, 3 Zor, 4 Uzman
	int32 SeciliKarakter = 0;   // 0..3
	bool bBaslatiliyor = false;
	float KararmaAlfa = 0.f;
	FTSTicker::FDelegateHandle BaslatTicker;   // gerçek zaman (dünya zamanı zorluk ekranında donuk, ~1e-4: Timer çalışmaz)

	/** Karakter portresi (Remy fotoğrafı): doku GC'den korunur, fırça RebuildWidget'ta kurulur. */
	UPROPERTY(Transient) TObjectPtr<class UTexture2D> PortreDokusu;
	FSlateBrush PortreFircasi;
	UPROPERTY(Transient) TObjectPtr<class UTexture2D> BoyDokusu;   // soldaki tam boy Remy (Devour: "Oyuncu 1 / Sunucu" altındaki karakter)
	FSlateBrush BoyFircasi;

	FButtonStyle OkStili;
	FButtonStyle BaslaStili;

	TSharedPtr<STextBlock> TxtZorluk, TxtZorlukAciklama, TxtKarakterAd, TxtKarakterAciklama, TxtPortre;
	TSharedPtr<SBorder> Karartma;
	TSharedPtr<SBorder> Noktalar[4];
};
