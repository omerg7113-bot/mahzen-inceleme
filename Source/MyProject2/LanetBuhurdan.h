#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LanetBuhurdan.generated.h"

class ALocalFogVolume;
class UNiagaraComponent;
class UPointLightComponent;
class UStaticMeshComponent;

/**
 * Lanet Buhurdanı (13.12 prototipi): zincirli tütsü kabı gibi duran, yakılınca
 * KAYNAĞINDAN duman püskürten ve çevresinde büyüyen bir lanet sisi başlatan nesne.
 * Sis oda geneline aynı anda dolmaz; buhurdandan başlayıp yarıçapı büyür.
 *
 * Test: `mahzen.Lanetle` (haritadaki buhurdanları yakar; yoksa bakılan yere bir tane koyar),
 * `mahzen.Lanetle temizle` (söndürür). Ayarlar: mahzen.Sis.* CVar'ları.
 */
UCLASS()
class MYPROJECT2_API ALanetBuhurdan : public AActor
{
	GENERATED_BODY()

public:
	ALanetBuhurdan();

	/** Buhurdanı yakar, sis büyümeye başlar. */
	UFUNCTION(BlueprintCallable, Category = "Lanet")
	void Lanetle();

	/** Söndürür, sis çekilir ve yok olur. */
	UFUNCTION(BlueprintCallable, Category = "Lanet")
	void Sondur();

	UFUNCTION(BlueprintPure, Category = "Lanet")
	bool Yaniyor() const { return bYaniyor; }

protected:
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Neden) override;

private:
	void SisiGuncelle(float Oran);

	UPROPERTY(VisibleAnywhere, Category = "Lanet")
	TObjectPtr<UStaticMeshComponent> Govde;

	UPROPERTY(VisibleAnywhere, Category = "Lanet")
	TObjectPtr<UPointLightComponent> Kor;

	UPROPERTY(VisibleAnywhere, Category = "Lanet")
	TObjectPtr<UNiagaraComponent> Duman;

	UPROPERTY(Transient)
	TObjectPtr<ALocalFogVolume> Sis;

	UPROPERTY(Transient)
	TObjectPtr<AActor> SisIsigi;

	bool bYaniyor = false;
	float Zaman = 0.f;      // yakıldığından beri
	float Cekilme = 0.f;    // 0..1, söndürülünce sis çekilirken
	bool bCekiliyor = false;
};
