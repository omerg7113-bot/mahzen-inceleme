#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "AyIsigiSistemi.generated.h"

class ULightComponent;
class AMyCharacter;

/**
 * Pencere onlerindeki ay isiklari (etiket "AyIsigi": golgesiz, soguk mavi dusuk siddetli SpotLight'lar, 04.12).
 * Bu sistem onlari yonetir: Agresif modda soner (kirmizi alarm hissi), diger modlarda cok yavas, hafif dalgalanir (bulut gecisi).
 * Etiketler ayrica bu isiklari IsikButcesi ("FenerObjesi") ve elektrik kesintisi ("ElektrikDisi") disinda tutar.
 * Siddet carpani: `mahzen.ay.siddet` (1 = haritadaki siddet).
 */
UCLASS()
class MYPROJECT2_API UAyIsigiSistemi : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

private:
	struct FAy
	{
		TWeakObjectPtr<ULightComponent> Isik;
		float Baz = 0.f;
		float Faz = 0.f;
	};

	void Tara();
	bool AgresifMi();

	TArray<FAy> Isiklar;
	TWeakObjectPtr<AMyCharacter> Kiz;
	float TaraSaati = 99.f;
	float Zaman = 0.f;
	float Seviye = 1.f;     // 0..1 moda gore yumusak
};
