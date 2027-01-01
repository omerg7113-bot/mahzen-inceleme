#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/WeakObjectPtr.h"
#include "KorkuIsikSistemi.generated.h"

class ULightComponent;

/**
 * Kız yakınken dünya ışıkları titrer ve ara sıra kısa süre söner (Dead Space / Alien: Isolation tarzı "ışığı geç göster").
 * Yalnız "DolguIsigi" etiketli aktörlerin ışıklarına dokunur; yalnız Oynanis modunda, yerel oyuncuda. Taban şiddeti ilk görüldüğünde saklanır.
 * Konsol: mahzen.isik.titreme 0|1, mahzen.isik.titreme.menzil <cm>, mahzen.isik.titreme.siddet <0..1>.
 */
UCLASS()
class MYPROJECT2_API UKorkuIsikSistemi : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

private:
	struct FIsik
	{
		TWeakObjectPtr<ULightComponent> Bilesen;
		float Taban = 0.f;
		float Faz = 0.f;
		float SonmeKalan = 0.f;
	};
	void Topla();
	void Geri();

	TArray<FIsik> Isiklar;
	float ToplaZamani = -100.f;
	float Zaman = 0.f;
	bool bDegisti = false;
};
