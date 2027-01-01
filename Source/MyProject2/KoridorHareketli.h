#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KoridorHareketli.generated.h"

class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EKorHareketTuru : uint8
{
	/** Tavandan/duvardan asili sey: pivotu etrafinda sarkac gibi sallanir (zincir, saat, asili bebek, kandil). */
	Sarkac,
	/** Zeminden sallanan sey: one-arkaya sallanir (sallanan sandalye, oyuncak at). */
	Salincak,
	/** Sadece OYUNCU BAKMIYORKEN hareket eder: yavasca oyuncuya doner ve birkac cm yaklasir (bebek, sandalye). Bakinca donar. */
	GozdenKacan
};

/**
 * Koridor ambiyans hareketi: kendi basina hareket eden esyalar (kozmetik, yalnizca yerel gorunum; kopyalama/RPC yok).
 * Oyun dunyasinda (PIE/oyun) calisir, editorde sahne degismez. Carpisma ve navmesh etkisi yok.
 * Yerlestirme: Tools/Koridor/koridor_hareket.py
 */
UCLASS()
class MYPROJECT2_API AKoridorHareketli : public AActor
{
	GENERATED_BODY()

public:
	AKoridorHareketli();
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hareket")
	TObjectPtr<USceneComponent> Pivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hareket")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hareket")
	EKorHareketTuru Tur = EKorHareketTuru::Sarkac;

	/** Salinim genligi (derece). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hareket|Salinim")
	float Genlik = 8.0f;

	/** Salinim frekansi (Hz). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hareket|Salinim")
	float Frekans = 0.25f;

	/** Faz (rad); negatifse BeginPlay'de rastgele. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hareket|Salinim")
	float Faz = -1.0f;

	/** GozdenKacan: oyuncu bu mesafeden uzaktaysa hareket etmez (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hareket|GozdenKacan")
	float MenzilMax = 1800.0f;

	/** GozdenKacan: oyuncuya bundan fazla yaklasmaz (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hareket|GozdenKacan")
	float MenzilMin = 160.0f;

	/** GozdenKacan: yaklasma hizi (cm/sn). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hareket|GozdenKacan")
	float KaymaHizi = 14.0f;

	/** GozdenKacan: baslangic noktasindan en fazla bu kadar uzaklasir (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hareket|GozdenKacan")
	float MaksKayma = 90.0f;

	/** GozdenKacan: oyuncuya donme hizi (derece/sn). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hareket|GozdenKacan")
	float DonmeHizi = 30.0f;

	/** GozdenKacan: gorus konisi esigi (nokta carpimi; 0.45 ~ 63 derece). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hareket|GozdenKacan")
	float GorusEsigi = 0.45f;

protected:
	virtual void BeginPlay() override;

private:
	FVector BaslangicKonum = FVector::ZeroVector;
	FQuat BaslangicDonus = FQuat::Identity;
	float KontrolKalan = 0.0f;
	bool bGoruluyor = false;
	float Zaman = 0.0f;
};
