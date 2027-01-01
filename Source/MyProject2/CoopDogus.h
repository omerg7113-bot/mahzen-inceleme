#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "CoopDogus.generated.h"

/**
 * Co-op doğuş noktaları. Haritada tek PlayerStart var ve kuran onun üstünde durduğu için ikinci oyuncu (0,0,0)'da doğup
 * boşluğa düşüyordu. Sunucu açılışta o noktanın çevresinde, aynı zeminde, arada duvar olmayan boş yerler bulup ek
 * PlayerStart koyar. Haritaya dokunulmaz; tek oyunculuda hiçbir şey yapmaz.
 */
UCLASS()
class MYPROJECT2_API UCoopDogus : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

private:
	void Dene();

	int32 Kalan = 3;      // en çok 4 oyuncu: haritadaki 1 + ek 3
	int32 Deneme = 0;
	TArray<FVector> Yerler;
	FTimerHandle Zamanlayici;
};
