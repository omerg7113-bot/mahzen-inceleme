#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LanetTasma.generated.h"

class UInstancedStaticMeshComponent;

/**
 * Lanetin duvarlardan koridora TAŞMASI (15.12): lanetli odanın koridora sızan bölgesinde alçak, yeşil, kıpırdayan duman.
 * Yalnız görüntü (replikasyon yok, her makinede yerelde çizilir). Hasar mantığı ULanetSistemi::TasmaSiddeti + UCanBileseni'nde.
 * Noktalar ve ağırlıklar ULanetSistemi'nden gelir: ağırlığı büyük hücrelerde daha sık ve daha büyük puf doğar,
 * böylece sınırı yumuşak, merkezi yoğun bir kuşak oluşur (koridorun yaklaşık yarısı).
 * Materyal: /Game/Lanet/M_YesilDuman (AYesilDuman ile ortak).
 */
UCLASS()
class MYPROJECT2_API ALanetTasmaDumani : public AActor
{
	GENERATED_BODY()

public:
	ALanetTasmaDumani();

	/** Taşma hücreleri (dünya konumu, zemin seviyesi) ve şiddetleri; Guc 0..1 taşmanın yükselme durumu. */
	void Ayarla(const TArray<FVector>& YeniNoktalar, const TArray<float>& YeniAgirliklar, float YeniGuc);

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	struct FPuf
	{
		FVector Konum = FVector::ZeroVector;
		FVector Hiz = FVector::ZeroVector;
		float Yas = 0.f;
		float Omur = 0.f;    // 0 = ölü
		float R0 = 40.f;
		float Roll = 0.f;
		float Donme = 0.f;
		float Tohum = 0.f;
	};

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UInstancedStaticMeshComponent> Sprite;

	TArray<FPuf> Puflar;
	TArray<FVector> Noktalar;
	TArray<float> Agirliklar;
	TArray<float> Birikim;   // ağırlıkların kümülatif toplamı (ağırlıklı seçim)
	float Guc = 0.f;
	float Zaman = 0.f;
	float DogumBirikimi = 0.f;
	float Isinma = 0.f;
};
