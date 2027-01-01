#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "OrumcekAktor.generated.h"

class USkeletalMeshComponent;
class USkeletalMesh;
class UAnimationAsset;
class UMaterialInterface;

/**
 * Ambiyans örümceği: zeminde rastgele gezer, arada durur. Tamamen YEREL ve zararsız:
 * çoğaltılmaz, çarpışması yok, öldürmez, yapay zekâ/ses olayı üretmez.
 *
 * Hareket: yürüme animasyonu döngüde oynar; aktör ileri doğru ilerler, zemine ışınla yapışır,
 * önünde engel (duvar/kapı) ya da zeminde boşluk varsa rastgele döner. Arada durur (Idle animasyonu).
 * Haritaya el ile yerleştirilebilir ya da `mahzen.test.orumcek` ile oyuncunun önüne konur.
 */
UCLASS()
class MYPROJECT2_API AOrumcekAktor : public AActor
{
	GENERATED_BODY()

public:
	AOrumcekAktor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Yürüme hızı (cm/sn). */
	UPROPERTY(EditAnywhere, Category = "Orumcek", meta = (ClampMin = "1"))
	float HizCm = 24.f;

	/** Model ölçeği (ham model yaklaşık 20 m; 0.012 ≈ 24 cm açıklık). */
	UPROPERTY(EditAnywhere, Category = "Orumcek", meta = (ClampMin = "0.001"))
	float Olcek = 0.012f;

	/** Modelin "ileri" yönünü aktörün ileri yönüne çevirmek için yaw farkı (derece). */
	UPROPERTY(EditAnywhere, Category = "Orumcek")
	float ModelYawFarki = 0.f;

	/** Yürüme animasyonunun oynatma hızı hız ile birlikte bu çarpanla ölçeklenir. */
	UPROPERTY(EditAnywhere, Category = "Orumcek", meta = (ClampMin = "0.1"))
	float YurumeOynatmaHizi = 1.f;

	UPROPERTY(EditAnywhere, Category = "Orumcek|Varlik")
	TSoftObjectPtr<USkeletalMesh> OrumcekMesh;
	UPROPERTY(EditAnywhere, Category = "Orumcek|Varlik")
	TSoftObjectPtr<UAnimationAsset> YurumeAnim;
	UPROPERTY(EditAnywhere, Category = "Orumcek|Varlik")
	TSoftObjectPtr<UAnimationAsset> BekleAnim;
	UPROPERTY(EditAnywhere, Category = "Orumcek|Varlik")
	TSoftObjectPtr<UMaterialInterface> Materyal;

private:
	void AnimasyonuSec(bool bYuruyor);
	void YeniYonSec(bool bTamTur);
	float ZeminZBul(const FVector& Nokta, bool& bVar) const;

	UPROPERTY()
	TObjectPtr<USkeletalMeshComponent> Govde;

	UPROPERTY()
	TObjectPtr<UAnimationAsset> YurumeYuklu;
	UPROPERTY()
	TObjectPtr<UAnimationAsset> BekleYuklu;

	bool bYuruyor = true;
	double DurumBitis = 0.0;
	float HedefYaw = 0.f;
};
