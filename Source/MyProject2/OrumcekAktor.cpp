#include "OrumcekAktor.h"

#include "Animation/AnimationAsset.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInterface.h"

namespace
{
	/** Zemine bu kadar (cm) yakın dururuz; modelin ayakları zeminde. */
	constexpr float GZeminPayi = 0.f;
	/** Önündeki engel/boşluk bu kadar ileride (cm) yoklanır. */
	constexpr float GIleriYoklama = 18.f;
	/** Zemin yüksekliği bir adımda en çok bu kadar değişebilir (cm); fazlası boşluk/duvar sayılır. */
	constexpr float GEnFazlaBasamak = 8.f;
}

AOrumcekAktor::AOrumcekAktor()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = false;
	SetReplicateMovement(false);
	SetCanBeDamaged(false);

	USceneComponent* Kok = CreateDefaultSubobject<USceneComponent>(TEXT("Kok"));
	SetRootComponent(Kok);

	Govde = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Govde"));
	Govde->SetupAttachment(Kok);
	Govde->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Govde->SetGenerateOverlapEvents(false);
	Govde->SetCanEverAffectNavigation(false);
	Govde->bReceivesDecals = false;
	Govde->CastShadow = true;
	Govde->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;

	OrumcekMesh = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(TEXT("/Game/Orumcek/Eski/Spider_Old.Spider_Old")));
	YurumeAnim = TSoftObjectPtr<UAnimationAsset>(FSoftObjectPath(TEXT("/Game/Orumcek/Eski/Spider_Old_Anim_Armature_Walking.Spider_Old_Anim_Armature_Walking")));
	BekleAnim = TSoftObjectPtr<UAnimationAsset>(FSoftObjectPath(TEXT("/Game/Orumcek/Eski/Spider_Old_Anim_Armature_Idle.Spider_Old_Anim_Armature_Idle")));
	Materyal = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Orumcek/M_OrumcekKoyu.M_OrumcekKoyu")));
}

void AOrumcekAktor::BeginPlay()
{
	Super::BeginPlay();

	if (USkeletalMesh* Mesh = OrumcekMesh.LoadSynchronous())
	{
		Govde->SetSkeletalMeshAsset(Mesh);
	}
	YurumeYuklu = YurumeAnim.LoadSynchronous();
	BekleYuklu = BekleAnim.LoadSynchronous();
	if (UMaterialInterface* Mat = Materyal.LoadSynchronous())
	{
		Govde->SetMaterial(0, Mat);
	}
	Govde->SetRelativeScale3D(FVector(Olcek));
	Govde->SetRelativeRotation(FRotator(0.f, ModelYawFarki, 0.f));

	HedefYaw = GetActorRotation().Yaw;
	bYuruyor = true;
	DurumBitis = GetWorld()->GetTimeSeconds() + FMath::FRandRange(3.f, 7.f);
	AnimasyonuSec(true);
}

void AOrumcekAktor::AnimasyonuSec(bool bYuruyorYeni)
{
	UAnimationAsset* Anim = bYuruyorYeni ? YurumeYuklu.Get() : BekleYuklu.Get();
	if (!Anim)
	{
		return;
	}
	Govde->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	Govde->PlayAnimation(Anim, true);
	Govde->SetPlayRate(bYuruyorYeni ? FMath::Max(0.1f, YurumeOynatmaHizi * HizCm / 24.f) : 1.f);
	// Animasyonlar birbirine hizalanmasın: rastgele kareden başla.
	Govde->SetPosition(FMath::FRandRange(0.f, FMath::Max(0.01f, Anim->GetPlayLength())), false);
}

float AOrumcekAktor::ZeminZBul(const FVector& Nokta, bool& bVar) const
{
	FHitResult H;
	FCollisionQueryParams Param(SCENE_QUERY_STAT(OrumcekZemin), false, this);
	bVar = GetWorld()->LineTraceSingleByChannel(H, Nokta + FVector(0, 0, 20.f), Nokta - FVector(0, 0, 40.f), ECC_Visibility, Param);
	return bVar ? H.ImpactPoint.Z : Nokta.Z;
}

void AOrumcekAktor::YeniYonSec(bool bTamTur)
{
	// Engelde: geri dönmeye yakın büyük bir dönüş; serbestken: küçük sapma.
	const float Sapma = bTamTur ? FMath::FRandRange(100.f, 180.f) : FMath::FRandRange(-35.f, 35.f);
	const float Isaret = FMath::RandBool() ? 1.f : -1.f;
	HedefYaw = FRotator::NormalizeAxis(GetActorRotation().Yaw + (bTamTur ? Isaret * Sapma : Sapma));
}

void AOrumcekAktor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UWorld* Dunya = GetWorld();
	if (!Dunya || Dunya->IsPaused())
	{
		return;
	}
	const double Simdi = Dunya->GetTimeSeconds();

	// Durum değişimi: yürü <-> dur.
	if (Simdi >= DurumBitis)
	{
		bYuruyor = !bYuruyor;
		DurumBitis = Simdi + (bYuruyor ? FMath::FRandRange(3.f, 8.f) : FMath::FRandRange(1.f, 3.5f));
		if (bYuruyor)
		{
			YeniYonSec(false);
		}
		AnimasyonuSec(bYuruyor);
	}

	// Yönü yumuşakça hedefe çevir (dururken de çok yavaş dönebilir).
	{
		FRotator Donus = GetActorRotation();
		Donus.Yaw = FMath::FixedTurn(Donus.Yaw, HedefYaw, (bYuruyor ? 140.f : 20.f) * DeltaSeconds);
		SetActorRotation(Donus);
	}

	if (!bYuruyor)
	{
		return;
	}

	const FVector Mevcut = GetActorLocation();
	const FVector Ileri = GetActorForwardVector();
	FCollisionQueryParams Param(SCENE_QUERY_STAT(OrumcekYol), false, this);

	// 1) Önde duvar/kapı var mı (zemine yakın yükseklikte, biraz yukarıdan)?
	FHitResult H;
	const FVector Yukari(0, 0, 4.f);
	if (Dunya->LineTraceSingleByChannel(H, Mevcut + Yukari, Mevcut + Yukari + Ileri * GIleriYoklama, ECC_Visibility, Param))
	{
		YeniYonSec(true);
		return;
	}

	// 2) Bir adım sonraki nokta: zemin var mı ve yüksekliği makul mü?
	const FVector Sonraki = Mevcut + Ileri * HizCm * DeltaSeconds;
	bool bZeminVar = false;
	const float ZeminZ = ZeminZBul(Sonraki, bZeminVar);
	const FVector Uzak = Mevcut + Ileri * GIleriYoklama;
	bool bUzakVar = false;
	const float UzakZ = ZeminZBul(Uzak, bUzakVar);
	if (!bZeminVar || !bUzakVar || FMath::Abs(ZeminZ - Mevcut.Z) > GEnFazlaBasamak || FMath::Abs(UzakZ - Mevcut.Z) > GEnFazlaBasamak)
	{
		YeniYonSec(true);
		return;
	}

	SetActorLocation(FVector(Sonraki.X, Sonraki.Y, ZeminZ + GZeminPayi), false);
}

// Test: oyuncunun 200 cm önüne bir örümcek koyar.
static FAutoConsoleCommandWithWorldAndArgs GOrumcekTest(
	TEXT("mahzen.test.orumcek"),
	TEXT("Oyuncunun onune (200 cm) bir ambiyans orumcegi koyar."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Dunya)
	{
		APlayerController* PC = Dunya ? Dunya->GetFirstPlayerController() : nullptr;
		if (!PC || !PC->GetPawn())
		{
			return;
		}
		FVector Goz; FRotator Bakis;
		PC->GetPlayerViewPoint(Goz, Bakis);
		FVector Yon = Bakis.Vector(); Yon.Z = 0.f; Yon.Normalize();
		FVector Nokta = Goz + Yon * 200.f;
		FHitResult H;
		FCollisionQueryParams Param(SCENE_QUERY_STAT(OrumcekTest), false, PC->GetPawn());
		if (Dunya->LineTraceSingleByChannel(H, Nokta, Nokta - FVector(0, 0, 300.f), ECC_Visibility, Param))
		{
			Nokta = H.ImpactPoint;
		}
		FActorSpawnParameters SP;
		SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Dunya->SpawnActor<AOrumcekAktor>(AOrumcekAktor::StaticClass(), Nokta, FRotator(0.f, Bakis.Yaw + 180.f, 0.f), SP);
	}));
