#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Types/SlateEnums.h"
#include "KodGiris.generated.h"

class UButton;
class UEditableText;
class UTextBlock;

/**
 * Oda kodu giriş penceresi (ana menü "ODAYA KATIL").
 *
 * Tamamen C++'ta kurulur (editörde widget yok): koyu zemin, beyaz kalın yazı,
 * kutu her zaman okunur. Kod 5 karakterle sınırlı ve otomatik BÜYÜK harf olur.
 * KATIL düğmesi / Enter: kod 5 haneli değilse uyarır, değilse
 * `UMahzenOturum::OturumAraVeKatil` ile arar; sonuç (bulundu / bulunamadı)
 * altındaki durum yazısında görünür. GERİ / Escape kapatır.
 */
UCLASS()
class MYPROJECT2_API UKodGirisWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometri, const FKeyEvent& Olay) override;

private:
	UPROPERTY() TObjectPtr<UEditableText> Kutu;
	UPROPERTY() TObjectPtr<UTextBlock> Durum;
	UPROPERTY() TObjectPtr<UButton> BtnKatil;
	UPROPERTY() TObjectPtr<UButton> BtnGeri;

	bool bDuzeltiyor = false;

	UFUNCTION() void KatilTikla();
	UFUNCTION() void GeriTikla();
	UFUNCTION() void MetinDegisti(const FText& Metin);
	UFUNCTION() void MetinOnaylandi(const FText& Metin, ETextCommit::Type Yontem);

	void DurumYaz(const FString& Metin, const FLinearColor& Renk);
};
