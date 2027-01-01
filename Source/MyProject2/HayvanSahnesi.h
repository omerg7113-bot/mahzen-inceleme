#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HayvanSahnesi.generated.h"

class UAnimSequence;
class UAudioComponent;
class UMaterialInterface;
class USceneComponent;
class USkeletalMesh;
class USkeletalMeshComponent;
class USoundAttenuation;
class USoundBase;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * Bahçedeki hayvanlar (yalnız görsel ve ses; her makinede yerel çalışır, ADisMekanYonetici doğurur):
 * rehber Labrador, tünemiş/havalanan ve evin üstünde dönen kargalar, kulübenin yanında zincirli köpek,
 * kulübeden bir kez kaçışan fareler, baykuş ve gece sesleri. Hiçbiri zarar vermez, çarpışmaz.
 */
UCLASS(NotPlaceable)
class MYPROJECT2_API AHayvanSahnesi : public AActor
{
	GENERATED_BODY()

public:
	AHayvanSahnesi();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	struct FKarga
	{
		USkeletalMeshComponent* Mesh = nullptr;
		FVector Yer = FVector::ZeroVector;
		FVector Bas = FVector::ZeroVector;
		FVector Yon = FVector::ForwardVector;
		float AnimZaman = 0.f;
		int32 Klip = 0;
		float KlipSure = 0.f;
		float Kalkis = -1.f;     // havalanmaya kalan gecikme
		float UcusSure = -1.f;
		float Donus = 0.f;       // geri dönüşe kalan
		float Faz = 0.f;
		float Yaw = 0.f;
		bool bYerde = false;
		// sürü
		float Yaricap = 0.f, Yukseklik = 0.f, Hiz = 0.f, Aci = 0.f;
	};
	struct FFare
	{
		USkeletalMeshComponent* Mesh = nullptr;
		TArray<FVector> Yol;
		float Gecikme = 0.f;
		float T = -1.f;
		float AnimZaman = 0.f;
	};

	void Kur();
	UStaticMeshComponent* Mes(USceneComponent* Ust, UStaticMesh* M, UMaterialInterface* Mat = nullptr);
	USkeletalMeshComponent* Iskelet(USkeletalMesh* M, float Olcek);
	void Oynat(USkeletalMeshComponent* C, UAnimSequence* A, float Zaman);
	void Cal(USoundBase* S, const FVector& Yer, float Ses, float Perde = 1.f);
	bool EnYakinOyuncu(const FVector& Yer, FVector& OutKonum, float& OutMesafe) const;

	void KargaTick(float Dt);
	void SuruTick(float Dt);
	void KopekTick(float Dt);
	void LabradorTick(float Dt);
	void FareTick(float Dt);
	void SesTick(float Dt);
	void LabOynat(int32 Klip, float Dt, float Hiz = 1.f);

	UPROPERTY() USkeletalMesh* KargaMes = nullptr;
	UPROPERTY() TArray<UAnimSequence*> KargaAnim;    // 0 LookAround, 1 Scratch, 2 Stretch, 3 Eat, 4 Hop, 5 TakeOff, 6 Fly, 7 Glide
	UPROPERTY() USkeletalMesh* KopekMes = nullptr;
	UPROPERTY() UAnimSequence* KopekAnim = nullptr;
	UPROPERTY() USkeletalMesh* LabMes = nullptr;
	UPROPERTY() TArray<UAnimSequence*> LabAnim;      // 0 Idle, 1 Walk, 2 Trot, 3 Sniff, 4 Sit, 5 Sit_Idle, 6 Bark, 7 Lie_Down, 8 Lie_Idle
	UPROPERTY() USkeletalMesh* FareMes = nullptr;
	UPROPERTY() UAnimSequence* FareAnim = nullptr;
	UPROPERTY() UStaticMesh* HalkaMes = nullptr;
	UPROPERTY() UStaticMesh* DirekMes = nullptr;
	UPROPERTY() UStaticMesh* KureMes = nullptr;
	UPROPERTY() UStaticMesh* KapMes = nullptr;
	UPROPERTY() UMaterialInterface* GozKizil = nullptr;
	UPROPERTY() TArray<USoundBase*> Sesler;
	UPROPERTY() USoundAttenuation* Mesafe = nullptr;
	UPROPERTY() UAudioComponent* Gece = nullptr;

	TArray<FKarga> Tunekler;
	TArray<FKarga> Suru;
	TArray<FFare> Fareler;

	USkeletalMeshComponent* Lab = nullptr;
	FVector LabKonum = FVector::ZeroVector;
	float LabYaw = 0.f;
	float LabZaman = 0.f;
	float LabHavlama = 4.f;
	float LabSure = 0.f;      // bulunduğu durumda geçen süre
	int32 LabKlip = -1;
	int32 LabDurum = 0;       // 0 bekler (oturur), 1 yol gösterir, 2 hedefte, 3 verandada
	int32 LabAsama = -1;
	int32 LabNokta = 0;
	TArray<FVector> LabYol;
	float Duello = -1.f;      // köpek-canavar karşılaşmasının süresi
	bool bKopekSustu = false;
	bool bAnahtarSoylendi = false;

	USkeletalMeshComponent* Kopek = nullptr;
	UStaticMeshComponent* KopekGoz[2] = { nullptr, nullptr };
	TArray<UStaticMeshComponent*> Zincir;
	FVector KopekKonum = FVector::ZeroVector;
	float KopekYaw = 0.f;
	float KopekAnimZaman = 0.f;
	float Atilma = -1.f;
	float AtilmaBekleme = 0.f;
	float HirlamaBekleme = 0.f;
	FVector AtilmaYon = FVector::ForwardVector;

	bool bKuruldu = false;
	bool bCarpma = false;
	float KargaSes = 3.f, BaykusSes = 12.f, CakalSes = 35.f;
	bool bFareKacti = false;
	float Gecen = 0.f;
};
