#include "HalusinasyonKiz.h"

#include "Animation/AnimationAsset.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	// Gerçek kızın mesh bileşeniyle aynı yerleşim (kızyurume / CharacterMesh0).
	const FVector GMeshKonum(-2.f, 0.f, -80.f);
	const FRotator GMeshDonus(0.f, -90.f, 0.f);
	const FVector GMeshOlcek(0.4f, 0.4f, 0.4f);

	/** Deterministik 0..1 gürültü (sin-hash). */
	float Hash(float X)
	{
		return FMath::Frac(FMath::Sin(X * 12.9898f) * 43758.5453f);
	}
}

AHalusinasyonKiz::AHalusinasyonKiz()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = false;
	SetReplicateMovement(false);
	SetCanBeDamaged(false);

	Kok = CreateDefaultSubobject<USceneComponent>(TEXT("Kok"));
	SetRootComponent(Kok);

	Govde = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Govde"));
	Govde->SetupAttachment(Kok);
	Govde->SetRelativeLocation(GMeshKonum);
	Govde->SetRelativeRotation(GMeshDonus);
	Govde->SetRelativeScale3D(GMeshOlcek);
	Govde->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Govde->SetGenerateOverlapEvents(false);
	Govde->SetCanEverAffectNavigation(false);
	Govde->bReceivesDecals = false;
	Govde->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Govde->SetVisibility(false);
}

void AHalusinasyonKiz::Baslat(USkeletalMesh* Mesh, UAnimationAsset* Anim, UMaterialInterface* Materyal,
	const FVector& BakilacakKonum, float KalmaSn, float GirisSn, float CikisSn, float BakinceKaybolSnDeger,
	float YakinCikisCmDeger)
{
	BakinceKaybolSn = BakinceKaybolSnDeger;
	YakinCikisCm = YakinCikisCmDeger;
	Giris = FMath::Max(0.03f, GirisSn);
	Kalma = FMath::Max(0.1f, KalmaSn);
	Cikis = FMath::Max(0.03f, CikisSn);

	FVector Yon = BakilacakKonum - GetActorLocation();
	Yon.Z = 0.f;
	if (!Yon.IsNearlyZero())
	{
		SetActorRotation(FRotator(0.f, Yon.Rotation().Yaw, 0.f));
	}

	if (Mesh)
	{
		Govde->SetSkeletalMeshAsset(Mesh);
	}
	if (Anim)
	{
		// Donmuş poz: animasyonu rastgele bir karede durdur (hareket etmez).
		Govde->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		Govde->PlayAnimation(Anim, false);
		Govde->SetPlayRate(0.f);
		Govde->SetPosition(FMath::FRandRange(0.f, FMath::Max(0.01f, Anim->GetPlayLength())), false);
	}
	if (Materyal)
	{
		Materyali = Govde->CreateDynamicMaterialInstance(0, Materyal);
	}

	ParametreYaz(0.f, 1.f);
	Govde->SetVisibility(true);
	bBasladi = true;
	Gecen = 0.f;
}

float AHalusinasyonKiz::Titret(float Ilerleme, float Zaman)
{
	// Bloklar rastgele düşerek dolar/boşalır: rampa + rastgele kopmalar.
	const float H = Hash(FMath::FloorToFloat(Zaman * 40.f));
	return FMath::Clamp(Ilerleme * 1.35f - H * 0.45f, 0.f, 1.f);
}

void AHalusinasyonKiz::ParametreYaz(float Gorunurluk, float Glitch)
{
	if (Materyali)
	{
		Materyali->SetScalarParameterValue(TEXT("Gorunurluk"), Gorunurluk);
		Materyali->SetScalarParameterValue(TEXT("Glitch"), Glitch);
	}
	if (Govde)
	{
		Govde->SetVisibility(Gorunurluk > 0.001f);
	}
}

void AHalusinasyonKiz::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bBasladi)
	{
		return;
	}

	Gecen += DeltaSeconds;

	// Oyuncu çok yaklaştıysa ya da doğrudan bakıp duruyorsa erken söner.
	if (!bErkenCikis && Gecen > Giris)
	{
		if (const APlayerCameraManager* Kamera = UGameplayStatics::GetPlayerCameraManager(this, 0))
		{
			const FVector Goz = Kamera->GetCameraLocation();
			const FVector Hedef = GetActorLocation() - Goz;
			const float Mesafe = Hedef.Size();
			const float Cos = Mesafe > 1.f ? FVector::DotProduct(Kamera->GetCameraRotation().Vector(), Hedef / Mesafe) : 1.f;
			BakilmaSuresi = (Cos > 0.96f) ? BakilmaSuresi + DeltaSeconds : 0.f;
			if ((YakinCikisCm > 0.f && Mesafe < YakinCikisCm) || (BakinceKaybolSn > 0.f && BakilmaSuresi > BakinceKaybolSn))
			{
				bErkenCikis = true;
				ErkenCikisBasi = Gecen;
				UE_LOG(LogTemp, Log, TEXT("Halusinasyon: erken cikis (mesafe %.0f cm, bakilma %.2f sn)"), Mesafe, BakilmaSuresi);
			}
		}
	}
	if (bErkenCikis && Gecen < Giris + Kalma)
	{
		Gecen = Giris + Kalma;   // doğrudan çıkış aşamasına atla
	}

	const float Toplam = Giris + Kalma + Cikis;
	if (Gecen < Giris)
	{
		ParametreYaz(Titret(Gecen / Giris, Gecen), 1.f);
	}
	else if (Gecen < Giris + Kalma)
	{
		// tam görünür; ara sıra kısa glitch sıçramaları
		const float G = Hash(FMath::FloorToFloat(Gecen * 18.f)) > 0.86f ? 0.75f : 0.12f;
		ParametreYaz(1.f, G);
	}
	else if (Gecen < Toplam)
	{
		const float Ilerleme = 1.f - (Gecen - Giris - Kalma) / Cikis;
		ParametreYaz(Titret(Ilerleme, Gecen), 1.f);
	}
	else
	{
		UE_LOG(LogTemp, Log, TEXT("Halusinasyon: sahte kiz yok oldu (%.2f sn omur)"), Gecen);
		Destroy();
	}
}
