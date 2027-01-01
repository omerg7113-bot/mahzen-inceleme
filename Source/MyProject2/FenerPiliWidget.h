#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "FenerPiliWidget.generated.h"

class UImage;
class UProgressBar;
class UTextBlock;

/**
 * Sol altta duran pil göstergesi. Kendi tiki YOK — değer değiştikçe `UFenerPili`
 * çağırır (tek tik kaynağı, ana menüde de boşa çalışmaz).
 *
 * UMG Designer'daki widget adları aşağıdakilerle BİREBİR aynı olmalı.
 * Sadece `PilCubugu` zorunlu; diğerleri silinse de widget çalışır.
 */
UCLASS()
class MYPROJECT2_API UFenerPiliWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Doluluk (0..1) ve eşiklere göre belirlenen rengi uygular. */
	UFUNCTION(BlueprintCallable, Category = "Pil", meta = (DisplayName = "Pili Güncelle"))
	void Guncelle(float Yuzde, FLinearColor Renk);

	/**
	 * Pil `DusukPilEsigi`'nin altına inince (true) ya da üstüne çıkınca (false) BİR KEZ çağrılır. Yanıp sönme / "!" / "BOŞ" gibi
	 * biçim ipuçları (renk körlüğü için) UMG animasyonuyla Blueprint'te yapılır. Replikasyon/RPC yok, yalnız yerel görünüm.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Pil", meta = (DisplayName = "Düşük Pil"))
	void DusukPil(bool bDusuk);

	/** Bu doluluğun (0..1) altı "düşük pil" sayılır (varsayılan = kırmızı eşik). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pil", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DusukPilEsigi = 0.15f;

	/** Pil kutusunun içindeki dolum çubuğu. */
	UPROPERTY(meta = (BindWidget))
	UProgressBar* PilCubugu = nullptr;

	/** "%100" yazısı. */
	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* PilYazisi = nullptr;

	/** Pilin sağındaki küçük uç (simge görünümü için). */
	UPROPERTY(meta = (BindWidgetOptional))
	UImage* PilBasi = nullptr;

	/** Kamera vizörü: kırmızı REC noktası (yanıp söner) ve "00:00:00" sayaç yazısı. */
	UPROPERTY(meta = (BindWidgetOptional))
	UImage* RecNokta = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* RecSure = nullptr;

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	double RecBaslangic = -1.0;
	bool bSonDusukPil = false;   // `DusukPil` yalnız durum değişince çağrılsın
};
