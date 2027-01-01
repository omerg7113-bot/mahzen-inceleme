#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "MahzenDemo.generated.h"

/**
 * DEMO SÜRÜMÜ ANAHTARI (30.11): `mahzen.Demo 1` iken oyun yalnız anahtar-kasa-mühür döngüsünü sunar.
 * Tam sürümde (varsayılan 0) hiçbir şey değişmez.
 *
 * Demoda kapanan sistemler: görev yöneticisi + görev nesneleri + görev sürprizleri + asansör.
 * Görev yöneticisi yoksa zafer yalnız mühürlere bağlıdır (UMahzenHarita::MuhurSonrasiDegerlendir),
 * elektrik kesintisi de uygulanmaz (GorevElektrikVarMi yönetici yoksa true döner).
 * Elektrik açık başlar: haritada kapalı gelen koridor/oda ışıkları UMahzenDemoAltSistemi ile açılır.
 *
 * Demo paketi için: DefaultEngine.ini [SystemSettings] altına `mahzen.Demo=1` yazılır (tam sürümde satır yok / 0).
 */
MYPROJECT2_API bool MahzenDemoAktif();

/** Demo: dünya başlayınca elektrikli ışıkları (görev sistemi olmadığı için) açar. Tam sürümde hiçbir şey yapmaz. */
UCLASS()
class MYPROJECT2_API UMahzenDemoAltSistemi : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

private:
	void IsiklariAc();
	FTimerHandle IsikTimer;
};
