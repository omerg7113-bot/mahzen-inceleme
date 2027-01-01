#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "DisGiris.generated.h"

/** Yeni haritalar (31.12): oyuncu dış avluda doğar, oyun içeri girince başlar. İlk oyuncu binaya girene kadar kız donuk ve görünmezdir.
 *  Yalnız sunucuda çalışır; haritada "YHOda|Dış avlu" bölgesi yoksa ya da oyuncu içeride doğduysa hiçbir şey yapmaz. */
UCLASS()
class MYPROJECT2_API UDisGiris : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type Tur) const override { return Tur == EWorldType::Game || Tur == EWorldType::PIE; }
	virtual void Tick(float Dt) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UDisGiris, STATGROUP_Tickables); }

private:
	void KiziDondur(bool bDondur);

	struct FKayit { TWeakObjectPtr<class ACharacter> Kiz; bool bGizliydi = false; };
	TArray<FKayit> Kizlar;
	int32 Asama = 0;        // 0 karar, 1 avluda, 2 bitti
	float IceriSure = 0.f;
	float Sayac = 0.f;
};
