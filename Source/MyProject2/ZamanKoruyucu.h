#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ZamanKoruyucu.generated.h"

/**
 * Çok oyunculuda dünya zamanının yavaşlamasını (global time dilation) engeller.
 *
 * Sorun: envanter ve not okuma ekranları dünya zamanını 1e-4'e düşürüp geri açıyor (BP_EnvanterPC,
 * BP_Not). Tek oyunculuda bu "duraklatma" gibi çalışıyor, ama co-op'ta zaman dilation'ı herkesi
 * etkiliyor ve ağa yayılıyor: biri envanteri açınca diğer oyuncu eski konumuna "ışınlanıyor",
 * oyun donuyor ve hareket düzeltmeleri (rubber-band) yaşanıyor.
 *
 * Kural: tek oyunculuda hiçbir şey değişmez. Çok oyunculuda zaman, oyun başlayana kadar (ön salon /
 * zorluk ekranı: dünya bilerek donuk) serbest; zorluk seçilip zaman ilk kez normale dönünce oyun
 * "başladı" sayılır ve bundan sonra zaman 1.0'dan düşük kalamaz.
 */
UCLASS()
class MYPROJECT2_API UZamanKoruyucu : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

private:
	bool bDondu = false;     // başlangıçta zaman en az bir kez donduruldu (ön salon / zorluk ekranı)
	double NormalBaslangic = TNumericLimits<double>::Max();   // istemci: zaman ne zamandır normal akıyor
	bool bBasladi = false;   // donuk dönem bitti: oyun akıyor
};
