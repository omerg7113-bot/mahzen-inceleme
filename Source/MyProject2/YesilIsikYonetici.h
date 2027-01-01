#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "YesilIsikYonetici.generated.h"

class ULightComponent;
class UMaterialInstanceDynamic;

/**
 * Yesil rahatsiz edici isiklari yanip sondurur (kozmetik, yalniz yerel gorunum; replikasyon/RPC yok).
 * Haritada 'YesilTitrek' etiketli aktorleri toplar; 'Grp_<n>' etiketi ayni gruptakileri (isik + parlayan mesh) birlikte surer,
 * 'Desen_<0-3>' etiketi deseni secer:
 *   0 Dusme: genelde acik, ara sira kisa sonme/kekeleme
 *   1 Nefes: yavas sonup parlama
 *   2 Bozuk tup: uzun sonuk -> kisa kekeleme -> acik
 *   3 Kalp atisi: cift darbe
 * Fotosensitivite: en kisa evre 0.12 sn (>~4 Hz kesintisiz yanip sonme yok).
 * Mesh'lerin malzemesi 'Parlak' skaler parametresini okuyorsa o da surulur. Yalnizca oyun dunyasinda calisir.
 * Yerlestirme: Tools/Koridor/yesil_isik.py
 */
UCLASS()
class MYPROJECT2_API AYesilIsikYonetici : public AActor
{
	GENERATED_BODY()

public:
	AYesilIsikYonetici();
	virtual void Tick(float DeltaTime) override;

	/** Bu mesafeden uzaktaki gruplar guncellenmez (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Yesil")
	float GuncellemeMenzili = 4500.0f;

	/** Tum desenlerin hiz carpani. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Yesil")
	float HizCarpani = 1.0f;

protected:
	virtual void BeginPlay() override;

private:
	struct FGrup
	{
		TArray<TWeakObjectPtr<ULightComponent>> Isiklar;
		TArray<float> BazSiddet;
		TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Malzemeler;
		int32 Desen = 0;
		float Faz = 0.0f;
		float Periyot = 4.0f;
		// olay makinesi (Desen 0 ve 2)
		float DurumKalan = 1.0f;
		int32 Durum = 0;
		int32 KalanKekeleme = 0;
		float Deger = 1.0f;
		FVector Merkez = FVector::ZeroVector;
		FRandomStream Rastgele;
	};
	float Hesapla(FGrup& G, float DT, float Zaman) const;
	TArray<FGrup> Gruplar;
};
