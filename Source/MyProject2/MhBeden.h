#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ElBileseni.h"
#include "MhBeden.generated.h"

class UAnimSequence;
class UCameraComponent;
class UPointLightComponent;
class UStaticMeshComponent;
class USpotLightComponent;

/**
 * Tam gövde MetaHuman (MH_Kiz) birinci şahıs gövdesi + Quaternius UAL animasyonları (retarget edilmiş, /Game/UAL/MH).
 *
 * AnimBP YOK: animasyon örnekleri UAnimSequence::GetBoneTransform ile alınır, yürüme/koşma/bekleme arası yumuşak geçişle ve
 * etkileşim (uzan/al/it/bas) üst-gövde örtüsüyle karıştırılıp poseable mesh'e yazılır. Gövde, baş kemiği (göz) kamerayla
 * çakışacak biçimde her karede yerleştirilir (kamera-baş kilidi); baş/boyun ölçeği ~0 olduğundan kamera içeriden görmez.
 * Yalnız yerel oyuncuda oluşur. mahzen.mh.goster 0/1 ile açılıp kapanır.
 */
UCLASS()
class MYPROJECT2_API UMhBeden : public UActorComponent
{
	GENERATED_BODY()

public:
	UMhBeden();

	static UMhBeden* Garanti(APawn* Pawn);
	static UMhBeden* Bul(const APawn* Pawn);

	/** ElBileseni (sol kol) gövdeyle aynı çerçevede çizilsin: gövde mesh'inin dünya dönüşümü ve ölçeği. */
	bool GovdeHazir() const { return bHazir && bRemy && Mesh; }
	FTransform GovdeDonusumu() const;
	float OlcekAl() const { return OlcekMh; }
	/** Etkileşim animasyonu: poza göre klip seçilir, TutmaSn kadar üstte kalır. */
	static void Oyna(APawn* Pawn, EElPozu Poz, float TutmaSn);

	bool bGorunur = true;
	/** Gövde kaydırması, kamera uzayında (ileri, sağ, yukarı) cm: eller görüş alanında yükselsin diye. mahzen.mh.ofset x y z */
	FVector Ofset = FVector(-16.0, 0.0, -2.0);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Sebep) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction) override;

private:
	enum EKlip : uint8 { Bekle, Yuru, Kos, Etkilesim, Al, It, Ac, Hazir, KlipSayisi };

	bool Kur();
	void Ornekle(const UAnimSequence* S, double T, TArray<FTransform>& Cikti) const;
	static void Karistir(const TArray<FTransform>& A, const TArray<FTransform>& B, float W, TArray<FTransform>& Cikti, const TArray<uint8>* Maske = nullptr);
	void OyunaBasla(EKlip K, float TutmaSn);

	UPROPERTY(Transient) TObjectPtr<UElPoseableMesh> Mesh;
	UPROPERTY(Transient) TObjectPtr<UPointLightComponent> DolguIsigi;
	UPROPERTY(Transient) TArray<TObjectPtr<UAnimSequence>> Klipler;
	UPROPERTY(Transient) TObjectPtr<UCameraComponent> Kamera;

	TArray<int32> IskeletIdx;           // mesh kemiği -> iskelet kemiği
	TArray<FTransform> RefYerel;        // referans yerel pozlar
	TArray<int32> Ebeveyn;
	TArray<uint8> UstGovde;             // 1 = spine_01 ve altı (kollar dahil)
	int32 KemikBas = INDEX_NONE, KemikBoyun = INDEX_NONE, KemikSagOmuz = INDEX_NONE;
	FVector GozYerelBas = FVector::ZeroVector;   // göz konumu, baş kemiği çerçevesinde
	float OlcekMh = 1.f;
	bool bHazir = false;
	bool bBey = false;          // Grab3D beyefendi modeli (Mixamo adlı kemikler)
	bool bRemy = false;         // Mixamo Remy (oyuncu karakteri)
	TArray<uint8> SagKolMaske;          // 1 = RightShoulder ve altı (sağ kol + parmaklar)
	TArray<FTransform> SagKolDonmus;    // fener tutuş: torch_idle 0. an, yürüme/koşma kolu sallamasın
	bool bSagKolDonmusHazir = false;
	int32 KemikSagKol = INDEX_NONE, KemikSagEl = INDEX_NONE, KemikSagOrta = INDEX_NONE;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> FenerMesh;   // pawn'ın fener modeli: Remy'nin sağ avucuna taşınır (ışık kameraya bağlı kalır)
	UPROPERTY(Transient) TObjectPtr<USpotLightComponent> FenerIsik;
	bool bFenerBaglandi = false;
	FQuat FenerGoreceDonus = FQuat::Identity;
	int32 KemikSagOrta2 = INDEX_NONE, KemikSagOrta3 = INDEX_NONE;
public:
	FRotator KolEk = FRotator::ZeroRotator;   // Remy sağ kolu: bileşen uzayında ek dönüş (pitch, yaw, roll derece); eli görüşe sokmak için
	FVector FenerOfset = FVector::ZeroVector;
	FRotator FenerEk = FRotator(60.0, 0.0, 0.0);   // fener modelinin elde ek dönüşü (fenerin kendi ekseninde)   // avuç içine göre (kamera uzayı, cm): ileri, sağ, yukarı
private:
	FVector GozRef = FVector(0.0, 10.0, 164.0);
	float MeshYawOfset = 90.f;   // mesh ileri yönü (derece, XY): kontrol yaw'ından çıkarılır
	bool bUzak = false;   // başka oyuncunun gövdesi (co-op): baş görünür, kamera kilidi yok
	int32 KareSayaci = 0;

	// hareket durumu
	EKlip LokoSimdi = Bekle, LokoOnce = Bekle;
	float LokoGecis = 1.f;
	double ZamanLoko[KlipSayisi] = { 0, 0, 0, 0, 0, 0, 0, 0 };
	// etkileşim örtüsü
	EKlip OrtuKlip = KlipSayisi;
	double OrtuZaman = 0.0;
	float OrtuSure = 0.f;
	float OrtuAgirlik = 0.f;
	TArray<FTransform> PozA, PozB, PozLoko, PozNihai;
};
