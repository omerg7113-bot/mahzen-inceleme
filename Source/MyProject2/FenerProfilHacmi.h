#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Volume.h"
#include "MahzenFenerAyar.h"
#include "FenerProfilHacmi.generated.h"

/**
 * Elle yerleştirilen fener profili hacmi. Oyuncu içindeyken fener bu hacmin mekân profilini kullanır
 * (şiddet/koni/menzil: Project Settings > Mahzen Fener > Mekan Profilleri).
 *
 * Otomatik sistem (UMahzenHaritaAltSistemi bölge adı + alanı) çoğu yeri zaten doğru sınıflar; bu hacim
 * yalnız ondan ayrılması gereken yerler içindir (ör. koridorun içinde kalan 1. kat merdiveni).
 * Editörde: Place Actors > Volumes > Fener Profil Hacmi, sonra Mekan'ı seç.
 * Hacim, çarpışma/oyun etkisi olmayan salt-okunur bir bölgedir; replikasyon yok, yalnız yerel ışık okur.
 */
UCLASS(meta = (DisplayName = "Fener Profil Hacmi"))
class MYPROJECT2_API AFenerProfilHacmi : public AVolume
{
	GENERATED_BODY()

public:
	AFenerProfilHacmi();

	/** Bu hacmin içindeyken kullanılacak mekân profili. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fener")
	EFenerMekan Mekan = EFenerMekan::Merdiven;

	bool Kapsiyor(const FVector& Konum) const { return EncompassesPoint(Konum); }
};
