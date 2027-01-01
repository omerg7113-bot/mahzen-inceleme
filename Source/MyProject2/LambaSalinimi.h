#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LambaSalinimi.generated.h"

class ULightComponent;

/**
 * Haritadaki golge atan nokta isiklarini cok hafif sallar (tavan lambasi salinimi).
 * Her isik kendi fazinda, ~0.15-0.3 Hz ile birkac cm kayar; golgeler "nefes alir".
 * Sadece oyun dunyasinda (PIE/oyun) calisir, editorde sahne degismez.
 */
UCLASS()
class MYPROJECT2_API ALambaSalinimi : public AActor
{
	GENERATED_BODY()

public:
	ALambaSalinimi();
	virtual void Tick(float DeltaTime) override;

	/** Salinim genligi (cm, yatay). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Salinim")
	float Genlik = 6.0f;

	/** Ortalama frekans (Hz). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Salinim")
	float Frekans = 0.22f;

	/** Yalnizca golge atan isiklar sallanir (golgesizlerde fark gorunmez). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Salinim")
	bool bSadeceGolgeAtanlar = true;

protected:
	virtual void BeginPlay() override;

private:
	struct FSalinen
	{
		TWeakObjectPtr<ULightComponent> Isik;
		FVector Baslangic = FVector::ZeroVector;
		float Faz = 0.0f;
		float Hiz = 1.0f;
		float Yon = 0.0f;
	};
	TArray<FSalinen> Isiklar;
	float Zaman = 0.0f;
};
