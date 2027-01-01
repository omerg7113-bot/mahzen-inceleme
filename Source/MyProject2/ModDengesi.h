#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ModDengesi.generated.h"

class AMyCharacter;

/**
 * Kizin mod zarina (kizyurume BP: ModHesaplaBP -> GelecekModAdi) kural koyar (04.12).
 *
 *  1. Agresif, kapanan muhur sayisiyla orantili gelir: 0 muhurde hic, `mahzen.ModDengesi.MuhurHedef` muhurde BP'nin
 *     kendi zorluk tablosundaki oran (zar degismez; Agresif cikarsa kabul olasiligi = muhur / hedef).
 *  2. Agresif'ten sonra iki mod Agresif gelmez.
 *  3. Bir muhur kapandiktan sonraki ilk zar Agresif gelmez (kisa sakinlik).
 *  4. Oyuncu sessiz oynadiysa (zar araliginda < EnAzOlay eylem) Agresif kabul olasiligi SessizCarpan ile azalir.
 *
 * Reddedilen Agresif, Hayalet/Takipci arasindan rastgele biriyle degistirilir. GelecekModAdi 5 sn once duyuruldugu icin
 * degisiklik duyurudan ONCE yapilir. Ag: ozellik replike ise yalniz sunucu yazar.
 */
UCLASS()
class MYPROJECT2_API UModDengesi : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Kapanmis (bMuhurlenmis) kapi sayisi. */
	int32 MuhurSayisi() const;

	/** Konsol/log icin: sayilar ve son kararlar. */
	FString Ozet() const;

private:
	AMyCharacter* KizBul();
	void AdlariTopla(AMyCharacter* Kiz);
	bool AgresifMi(const FString& Mod) const;

	TWeakObjectPtr<AMyCharacter> Kiz;
	FString SonGuncel;
	FString Onceki;
	FString SonGelecek;
	bool bSakinlik = false;
	int32 SonMuhur = 0;
	int32 SonOlay = 0;
	float MuhurSaati = 0.f;
	float KizAramaSaati = 0.f;
	TArray<FString> DigerModlar;     // Agresif disindaki mod adlari (BP'den okunur)
	int32 Reddedilen = 0;
	int32 Kabul = 0;
	FString SonKarar;
};
