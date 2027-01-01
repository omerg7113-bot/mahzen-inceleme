#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GirdiBekcisi.generated.h"

/**
 * Oyun akarken fare imleci ekranda takılı kalırsa girdiyi oyuna geri verir.
 *
 * Belirti: kamera yalnız fare tuşu BASILIYKEN dönüyor (imleç görünür +
 * "Game And UI" kipi: tıklayınca yakalama). Menü / zorluk ekranı / envanter
 * girdi kipini değiştiriyor; biri geri almazsa oyuncu kilitli kalıyor.
 *
 * Yalnız oyun gerçekten akıyorsa devreye girer: oynanış kipi, duraklatılmamış,
 * zaman akışı normal (envanter, not, zorluk ekranı zamanı dondurur), duraklatma
 * menüsü/oyun sonu/ön salon kapalı. İmleç bu durumda 1,5 sn kesintisiz açık
 * kalırsa kapatılır ve kip "Game Only" yapılır.
 */
UCLASS()
class MYPROJECT2_API UGirdiBekcisi : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

private:
	float ImlecSuresi = 0.f;
};
