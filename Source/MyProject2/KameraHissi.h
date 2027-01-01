#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "KameraHissi.generated.h"

class UCameraComponent;

/**
 * Birinci şahıs kamera hissi (AAA korku oyunlarındaki "ağırlık"): yürürken/koşarken baş sallanması, boştayken nefes salınımı,
 * koşarken hafif görüş genişlemesi (FOV). Yalnız yerel oyuncuda. Kamera göreli konumuna delta olarak biner
 * (önceki delta çıkarılıp yenisi eklenir), böylece başka sistemlerin kamera değişikliklerini bozmaz.
 * Konsol: mahzen.kamera.hissi 0|1 (kapat/aç), mahzen.kamera.siddet <çarpan>.
 */
UCLASS()
class MYPROJECT2_API UKameraHissi : public UActorComponent
{
	GENERATED_BODY()

public:
	UKameraHissi();
	static UKameraHissi* Garanti(APawn* Pawn);
	static UKameraHissi* Bul(const APawn* Pawn);

	bool bAcik = true;
	float Siddet = 1.f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Sebep) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction) override;

private:
	UPROPERTY(Transient) TObjectPtr<UCameraComponent> Kamera;
	FVector SonDelta = FVector::ZeroVector;
	float Faz = 0.f;          // adım fazı (radyan)
	float Hareket = 0.f;      // 0..1 yumuşatılmış hareket oranı
	float Kosu = 0.f;         // 0..1 yumuşatılmış koşu oranı
	float Zaman = 0.f;
	float SonFov = -1.f;
	float TabanFov = 90.f;
	float OncekiZ = 0.f;
	float Inis = 0.f;         // iniş çökmesi
	FVector DuvarYonu = FVector::ZeroVector;
	float DuvarCekme = 0.f;
	bool bOncekiYerde = true;
};
