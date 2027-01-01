#include "HayvanSahnesi.h"

#include "Animation/AnimSequence.h"
#include "Components/AudioComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DisMekanYonetici.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Animation/AnimSequenceBase.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "MyCharacter.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	enum ESes { SKarga1, SKarga2, SKarga3, SKanat1, SKanat2, SKanat3, SHirlama, SHirlamaUzun, SHavlama1, SHavlama2, SUluma, SCakal, SSirtlan1, SSirtlan2, SZincir1, SZincir2, SBaykus, SGece, SSayi };
	const TCHAR* SesAdlari[SSayi] = { TEXT("H_Karga1"), TEXT("H_Karga2"), TEXT("H_Karga3"), TEXT("H_Kanat1"), TEXT("H_Kanat2"), TEXT("H_Kanat3"),
		TEXT("H_Hirlama"), TEXT("H_HirlamaUzun"), TEXT("H_Havlama1"), TEXT("H_Havlama2"), TEXT("H_Uluma"), TEXT("H_Cakal"),
		TEXT("H_Sirtlan1"), TEXT("H_Sirtlan2"), TEXT("H_Zincir1"), TEXT("H_Zincir2"), TEXT("H_Baykus"), TEXT("H_Gece") };

	const FVector Kazik(3830.f, 3160.f, 350.f);
	const FVector KopekEvi(3905.f, 3085.f, 350.f);
	constexpr float ZincirBoyu = 235.f;
	constexpr float KopekOlcek = 0.060f;
	constexpr float KargaOlcek = 0.78f;
	constexpr float LabOlcek = 0.66f;
	const FVector LabBaslangic(5165.f, 2295.f, 349.f);

	// anahtarın olası beş yerine göre köpeğin duracağı nokta (kulübede Grimhound'dan uzakta kalır)
	FVector LabHedef(int32 AnahtarNo)
	{
		switch (AnahtarNo)
		{
		case 0: return FVector(3640.f, 2815.f, 349.f);
		case 1: return FVector(4120.f, 1285.f, 349.f);
		case 2: return FVector(3450.f, 1500.f, 349.f);
		case 3: return FVector(4300.f, 2815.f, 349.f);
		default: return FVector(3085.f, 2330.f, 349.f);
		}
	}
}
AHayvanSahnesi::AHayvanSahnesi()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Kok"));

#define BUL(Hedef, Tur, Yol) { static ConstructorHelpers::FObjectFinder<Tur> F(TEXT(Yol)); Hedef = F.Object; }
	BUL(KargaMes, USkeletalMesh, "/Game/AnimalVarietyPack/Crow/Meshes/SK_Crow.SK_Crow");
	BUL(KopekMes, USkeletalMesh, "/Game/Hayvanlar/Grimhound/grimhound_rig/SkeletalMeshes/grimhound_rig.grimhound_rig");
	BUL(KopekAnim, UAnimSequence, "/Game/Hayvanlar/Grimhound/grimhound_rig/SkeletalMeshes/grimhound_rig_Anim.grimhound_rig_Anim");
	BUL(LabMes, USkeletalMesh, "/Game/Hayvanlar/Labrador/Labrador_AllAnimations/SkeletalMeshes/Labrador_AllAnimations.Labrador_AllAnimations");
	BUL(FareMes, USkeletalMesh, "/Game/Hayvanlar/Fare2/SK_Fare.SK_Fare");
	BUL(FareAnim, UAnimSequence, "/Game/Hayvanlar/Fare2/SK_Fare_Anim.SK_Fare_Anim");
	for (const TCHAR* Ad : { TEXT("IdleLookAround"), TEXT("IdleScratchWing"), TEXT("IdleStretchWings"), TEXT("EatSomething"), TEXT("Hop"), TEXT("TakeOff"), TEXT("Fly"), TEXT("Glide") })
	{
		const FString Yol = FString::Printf(TEXT("/Game/AnimalVarietyPack/Crow/Animations/ANIM_Crow_%s.ANIM_Crow_%s"), Ad, Ad);
		ConstructorHelpers::FObjectFinder<UAnimSequence> F(*Yol);
		KargaAnim.Add(F.Object);
	}
	for (const TCHAR* Ad : { TEXT("Idle"), TEXT("Walk"), TEXT("Trot"), TEXT("Sniff"), TEXT("Sit"), TEXT("Sit_Idle"), TEXT("Bark"), TEXT("Lie_Down"), TEXT("Lie_Idle") })
	{
		const FString Yol = FString::Printf(TEXT("/Game/Hayvanlar/Labrador/Labrador_AllAnimations/SkeletalMeshes/%s.%s"), Ad, Ad);
		ConstructorHelpers::FObjectFinder<UAnimSequence> F(*Yol);
		LabAnim.Add(F.Object);
	}	BUL(HalkaMes, UStaticMesh, "/Game/Hayvanlar/Mesh/DM_Halka.DM_Halka");
	BUL(DirekMes, UStaticMesh, "/Game/Mahzen/DisMekan/Mesh/DM_Direk.DM_Direk");
	BUL(KureMes, UStaticMesh, "/Engine/BasicShapes/Sphere.Sphere");
	BUL(KapMes, UStaticMesh, "/Game/Dungeon/Meshes/Props/SM_Dungeon_bowl.SM_Dungeon_bowl");

	BUL(GozKizil, UMaterialInterface, "/Game/Hayvanlar/MI_Goz_Kizil.MI_Goz_Kizil");
#undef BUL
	Sesler.SetNum(SSayi);
	for (int32 i = 0; i < SSayi; ++i)
	{
		const FString Yol = FString::Printf(TEXT("/Game/Hayvanlar/Ses/%s.%s"), SesAdlari[i], SesAdlari[i]);
		ConstructorHelpers::FObjectFinder<USoundBase> F(*Yol);
		Sesler[i] = F.Object;
	}
}

void AHayvanSahnesi::BeginPlay()
{
	Super::BeginPlay();
	Mesafe = NewObject<USoundAttenuation>(this);
	Mesafe->Attenuation.bAttenuate = true;
	Mesafe->Attenuation.bSpatialize = true;
	Mesafe->Attenuation.AttenuationShapeExtents = FVector(280.f, 0.f, 0.f);
	Mesafe->Attenuation.FalloffDistance = 3200.f;
}

UStaticMeshComponent* AHayvanSahnesi::Mes(USceneComponent* Ust, UStaticMesh* M, UMaterialInterface* Mat)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetMobility(EComponentMobility::Movable);
	C->SetStaticMesh(M);
	if (Mat) { C->SetMaterial(0, Mat); }
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCanEverAffectNavigation(false);
	C->bReceivesDecals = false;
	C->LightingChannels.bChannel1 = true;
	C->SetupAttachment(Ust ? Ust : GetRootComponent());
	C->RegisterComponent();
	return C;
}

USkeletalMeshComponent* AHayvanSahnesi::Iskelet(USkeletalMesh* M, float Olcek)
{
	USkeletalMeshComponent* C = NewObject<USkeletalMeshComponent>(this);
	C->SetMobility(EComponentMobility::Movable);
	C->SetSkeletalMeshAsset(M);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCanEverAffectNavigation(false);
	C->bReceivesDecals = false;
	C->LightingChannels.bChannel1 = true;
	C->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	C->SetupAttachment(GetRootComponent());
	C->RegisterComponent();
	C->SetWorldScale3D(FVector(Olcek));
	C->SetBoundsScale(2.f);
	C->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	return C;
}

void AHayvanSahnesi::Oynat(USkeletalMeshComponent* C, UAnimSequence* A, float Zaman)
{
	if (!C || !A) { return; }
	if (C->AnimationData.AnimToPlay != A)
	{
		C->SetAnimation(A);
		C->AnimationData.AnimToPlay = A;
		C->Stop();
	}
	C->SetPosition(Zaman, false);
}

void AHayvanSahnesi::Cal(USoundBase* S, const FVector& Yer, float Ses, float Perde)
{
	if (S)
	{
		UGameplayStatics::PlaySoundAtLocation(this, S, Yer, Ses, Perde, 0.f, Mesafe);
	}
}

bool AHayvanSahnesi::EnYakinOyuncu(const FVector& Yer, FVector& OutKonum, float& OutMesafe) const
{
	OutMesafe = BIG_NUMBER;
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		if (It->GetPlayerState() && !It->IsHidden() && !It->IsA<AMyCharacter>())
		{
			const float M = FVector::Dist2D(It->GetActorLocation(), Yer);
			if (M < OutMesafe)
			{
				OutMesafe = M;
				OutKonum = It->GetActorLocation();
			}
		}
	}
	return OutMesafe < BIG_NUMBER;
}

void AHayvanSahnesi::Kur()
{
	bKuruldu = true;
	// tünekler: direk, çit, kuyu çatısı, salıncak kirişi, veranda saçağı, tabela ve yerde yem arayanlar
	const FVector4 Yerler[] = {
		FVector4(5000, 2218, 576, 10), FVector4(4720, 600, 505, 80), FVector4(5600, 2720, 503, 175), FVector4(4100, 1050, 612, 40),
		FVector4(3350, 1185, 583, -20), FVector4(2985, 1880, 662, 0), FVector4(5108, 1752, 486, 20), FVector4(4290, 2790, 350, 130),
		FVector4(4345, 2725, 350, -60), FVector4(4205, 2360, 350, 60), FVector4(4560, 600, 505, 100), FVector4(3760, 1500, 350, -140) };
	for (const FVector4& Y : Yerler)
	{
		FKarga K;
		K.Yer = FVector(Y.X, Y.Y, Y.Z);
		K.Yaw = Y.W;
		K.bYerde = Y.Z < 380.f;
		K.Mesh = Iskelet(KargaMes, KargaOlcek * FMath::FRandRange(0.9f, 1.1f));
		K.Mesh->SetWorldLocationAndRotation(K.Yer, FRotator(0.f, K.Yaw - 90.f, 0.f));
		K.Faz = FMath::FRandRange(0.f, 6.28f);
		Tunekler.Add(K);
	}
	// evin üstünde dönen sürü
	for (int32 i = 0; i < 11; ++i)
	{
		FKarga K;
		K.Mesh = Iskelet(KargaMes, FMath::FRandRange(1.7f, 2.4f));
		K.Mesh->SetBoundsScale(4.f);
		K.Yaricap = FMath::FRandRange(380.f, 950.f);
		K.Yukseklik = FMath::FRandRange(1180.f, 1750.f);
		K.Hiz = FMath::FRandRange(0.28f, 0.55f);
		K.Aci = FMath::FRandRange(0.f, 6.28f);
		K.Faz = FMath::FRandRange(0.f, 6.28f);
		K.AnimZaman = FMath::FRandRange(0.f, 1.f);
		Suru.Add(K);
	}
	// rehber köpek: minibüsün yanında oturur
	Lab = Iskelet(LabMes, LabOlcek);
	LabKonum = LabBaslangic;
	LabYaw = -25.f;
	// kulübenin fareleri
	for (int32 i = 0; i < 3; ++i)
	{
		FFare F;
		F.Mesh = Iskelet(FareMes, FMath::FRandRange(0.85f, 1.1f));
		F.Mesh->SetVisibility(false);
		F.Gecikme = i * 0.28f;
		F.Yol = { FVector(3425.f + i * 18.f, 3335.f, 357.f), FVector(3500.f + i * 14.f, 3180.f - i * 10.f, 357.f), FVector(3520.f, 3085.f, 350.f),
			FVector(3330.f - i * 25.f, 3075.f, 350.f), FVector(3285.f - i * 30.f, 3340.f + i * 20.f, 350.f) };
		Fareler.Add(F);
	}	// zincirli köpek
	UStaticMeshComponent* Direk = Mes(nullptr, DirekMes);
	Direk->SetWorldLocation(Kazik);
	Direk->SetWorldScale3D(FVector(0.7f, 0.7f, 0.36f));
	UStaticMeshComponent* Kap = Mes(nullptr, KapMes);
	Kap->SetWorldLocation(Kazik + FVector(95.f, -30.f, 0.f));
	for (int32 i = 0; i < 30; ++i)
	{
		Zincir.Add(Mes(nullptr, HalkaMes));
	}
	Kopek = Iskelet(KopekMes, KopekOlcek);
	KopekKonum = KopekEvi;
	KopekYaw = -10.f;
	for (int32 i = 0; i < 2; ++i)
	{
		KopekGoz[i] = Mes(nullptr, KureMes, GozKizil);
		KopekGoz[i]->SetWorldScale3D(FVector(0.036f));
		KopekGoz[i]->SetCastShadow(false);
	}
}

void AHayvanSahnesi::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const ADisMekanYonetici* Y = ADisMekanYonetici::Bul(GetWorld());
	if (!Y || Y->AsamaNo() == 0)
	{
		return;
	}
	if (!bKuruldu)
	{
		Kur();
	}
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);
	Gecen += Dt;
	// kapı arkadan çarpınca dışarısı bir an ayağa kalkar
	if (!bCarpma && Y->AsamaNo() == 4)
	{
		bCarpma = true;
		Cal(Sesler[SUluma], FVector(3500.f, 2050.f, 480.f), 2.2f, 0.82f);
		Cal(Sesler[SHavlama2], KopekKonum, 1.8f, 0.7f);
		Cal(Sesler[SKarga3], FVector(2900.f, 2050.f, 800.f), 1.8f, 0.9f);
		for (FKarga& K : Tunekler)
		{
			if (K.UcusSure < 0.f && K.Donus <= 0.f) { K.Kalkis = FMath::FRandRange(0.1f, 0.9f); K.Bas = FVector(2700.f, 2050.f, 450.f); }
		}
	}
	KargaTick(Dt);
	SuruTick(Dt);
	KopekTick(Dt);
	LabradorTick(Dt);
	FareTick(Dt);
	SesTick(Dt);
}

void AHayvanSahnesi::KargaTick(float Dt)
{
	for (FKarga& K : Tunekler)
	{
		FVector P;
		float M;
		const bool bVar = EnYakinOyuncu(K.Yer, P, M);
		if (K.Donus > 0.f)
		{
			K.Donus -= Dt;
			if (K.Donus <= 0.f)
			{
				if (bVar && M < 1100.f) { K.Donus = 8.f; }
				else
				{
					K.Mesh->SetVisibility(true);
					K.Mesh->SetWorldLocationAndRotation(K.Yer, FRotator(0.f, K.Yaw - 90.f, 0.f));
					K.KlipSure = 0.f;
				}
			}
			continue;
		}
		if (K.UcusSure < 0.f)
		{
			K.KlipSure -= Dt;
			if (K.KlipSure <= 0.f)
			{
				// tünekte bakınır, kanadını kaşır, gerinir; yerdekiler ayrıca gagalar ve seker
				K.Klip = K.bYerde ? (FMath::FRand() < 0.55f ? 3 : (FMath::FRand() < 0.5f ? 4 : 0)) : (FMath::FRand() < 0.65f ? 0 : FMath::RandRange(1, 2));
				const float Uz = KargaAnim.IsValidIndex(K.Klip) && KargaAnim[K.Klip] ? KargaAnim[K.Klip]->GetPlayLength() : 1.f;
				K.KlipSure = Uz * (K.Klip == 3 || K.Klip == 4 ? FMath::RandRange(1, 3) : 1);
				K.AnimZaman = 0.f;
			}
			K.AnimZaman += Dt;
			if (KargaAnim.IsValidIndex(K.Klip) && KargaAnim[K.Klip]) { Oynat(K.Mesh, KargaAnim[K.Klip], FMath::Fmod(K.AnimZaman, KargaAnim[K.Klip]->GetPlayLength())); }
			if (K.Kalkis < 0.f && bVar && M < (K.bYerde ? 520.f : 430.f))
			{
				K.Kalkis = 0.02f;
				K.Bas = P;
				for (FKarga& D : Tunekler)   // komşular da ürker
				{
					if (&D != &K && D.UcusSure < 0.f && D.Donus <= 0.f && D.Kalkis < 0.f && FVector::Dist(D.Yer, K.Yer) < 330.f)
					{
						D.Kalkis = FMath::FRandRange(0.15f, 0.7f);
						D.Bas = P;
					}
				}
			}
			if (K.Kalkis >= 0.f)
			{
				K.Kalkis -= Dt;
				if (K.Kalkis < 0.f)
				{
					K.UcusSure = 0.f;
					K.Yon = ((K.Yer - K.Bas).GetSafeNormal2D() + FVector(FMath::FRandRange(-0.6f, 0.6f), FMath::FRandRange(-0.6f, 0.6f), 0.f)).GetSafeNormal2D();
					K.Mesh->SetBoundsScale(4.f);
					Cal(Sesler[SKanat1 + FMath::RandRange(0, 2)], K.Yer, 1.5f, FMath::FRandRange(0.85f, 1.15f));
					if (FMath::FRand() < 0.7f) { Cal(Sesler[SKarga1 + FMath::RandRange(0, 2)], K.Yer, 1.3f, FMath::FRandRange(0.88f, 1.1f)); }
				}
			}
			continue;
		}
		K.UcusSure += Dt;
		const float T = K.UcusSure;
		const FVector Yan = FVector::CrossProduct(K.Yon, FVector::UpVector);
		const float Ivme = FMath::Max(0.f, T - 0.35f);
		const FVector Yer = K.Yer + K.Yon * (60.f * T + 190.f * Ivme * Ivme) + FVector::UpVector * (70.f * T + 200.f * Ivme) + Yan * FMath::Sin(T * 2.7f + K.Faz) * 40.f * Ivme;
		K.Mesh->SetWorldLocationAndRotation(Yer, FRotator(0.f, K.Yon.Rotation().Yaw - 90.f + FMath::Sin(T * 2.7f + K.Faz) * 14.f, 0.f));
		const float KalkisUz = KargaAnim.IsValidIndex(5) && KargaAnim[5] ? KargaAnim[5]->GetPlayLength() : 1.3f;
		if (T < KalkisUz) { Oynat(K.Mesh, KargaAnim[5], T); }
		else if (KargaAnim[6]) { Oynat(K.Mesh, KargaAnim[6], FMath::Fmod(T * 1.25f, KargaAnim[6]->GetPlayLength())); }
		if (T > 4.8f)
		{
			K.UcusSure = -1.f;
			K.Kalkis = -1.f;
			K.Donus = FMath::FRandRange(40.f, 80.f);
			K.Mesh->SetVisibility(false);
		}
	}
}

void AHayvanSahnesi::SuruTick(float Dt)
{
	const FVector Merkez(3150.f, 2100.f, 0.f);
	const float Acele = bCarpma ? 1.8f : 1.f;
	for (FKarga& K : Suru)
	{
		K.Aci += K.Hiz * Acele * Dt;
		const float R = K.Yaricap + 90.f * FMath::Sin(Gecen * 0.37f + K.Faz);
		const FVector P = Merkez + FVector(FMath::Cos(K.Aci) * R, FMath::Sin(K.Aci) * R * 1.35f, K.Yukseklik + 80.f * FMath::Sin(Gecen * 0.8f + K.Faz * 2.f));
		const FVector Teget(-FMath::Sin(K.Aci), FMath::Cos(K.Aci) * 1.35f, 0.f);
		K.Mesh->SetWorldLocationAndRotation(P, FRotator(12.f, Teget.Rotation().Yaw - 90.f, 0.f));
		const bool bSuzul = FMath::Sin(Gecen * 0.9f + K.Faz * 3.f) > 0.45f && !bCarpma;
		UAnimSequence* A = KargaAnim.IsValidIndex(7) ? KargaAnim[bSuzul ? 7 : 6] : nullptr;
		if (A)
		{
			K.AnimZaman += Dt * Acele;
			Oynat(K.Mesh, A, FMath::Fmod(K.AnimZaman, A->GetPlayLength()));
		}
	}
}
void AHayvanSahnesi::KopekTick(float Dt)
{
	FVector P = FVector::ZeroVector;
	float M;
	const bool bVar = EnYakinOyuncu(Kazik, P, M) && P.X < 5620.f && P.X > 2675.f;
	if (Duello >= 0.f && !bKopekSustu)
	{
		P = LabKonum;                       // karşısında artık Labrador var
	}
	const bool bFarkinda = !bKopekSustu && (Duello >= 0.f || (bVar && M < 780.f));
	AtilmaBekleme -= Dt;
	HirlamaBekleme -= Dt;

	float HedefYaw = -10.f;
	if (bFarkinda) { HedefYaw = (P - KopekKonum).Rotation().Yaw; }
	KopekYaw = FMath::RInterpTo(FRotator(0.f, KopekYaw, 0.f), FRotator(0.f, HedefYaw, 0.f), Dt, Atilma >= 0.f ? 14.f : 3.5f).Yaw;

	if (!bKopekSustu && Atilma < 0.f && AtilmaBekleme <= 0.f && ((Duello < 0.f && bVar && M < 470.f) || (Duello > 0.5f && Duello < 2.4f)))
	{
		Atilma = 0.f;
		AtilmaYon = (P - Kazik).GetSafeNormal2D();
		Cal(Sesler[FMath::RandBool() ? SHavlama1 : SHavlama2], KopekKonum, 2.2f, FMath::FRandRange(0.68f, 0.8f));
		Cal(Sesler[SZincir1], Kazik, 1.8f, 0.85f);
	}

	FVector Hedef = bKopekSustu ? FVector(3925.f, 3250.f, 349.f) : KopekEvi;
	float Egim = bKopekSustu ? -7.f : 0.f;      // sinmiş: başı yerde
	float AnimHizi = bFarkinda ? 1.9f : (bKopekSustu ? 0.4f : 0.7f);
	if (Atilma >= 0.f)
	{
		Atilma += Dt;
		if (Atilma < 1.35f)
		{
			// zincirin sonuna kadar fırlar, gerilir, boğuşur
			Hedef = Kazik + AtilmaYon * ZincirBoyu;
			Egim = Atilma < 0.3f ? 10.f : 19.f + 5.f * FMath::Sin(Atilma * 31.f);
			AnimHizi = 3.4f;
		}
		else
		{
			Atilma = -1.f;
			AtilmaBekleme = FMath::FRandRange(2.4f, 4.2f);
			Cal(Sesler[SZincir2], Kazik, 1.2f, 0.9f);
		}
	}
	else if (bFarkinda)
	{
		Hedef = Kazik + (P - Kazik).GetSafeNormal2D() * 120.f;
		if (HirlamaBekleme <= 0.f)
		{
			Cal(Sesler[M < 600.f ? SHirlamaUzun : SHirlama], KopekKonum, 1.4f, 0.72f);
			HirlamaBekleme = M < 600.f ? 6.5f : 3.4f;
		}
	}
	KopekKonum = FMath::VInterpTo(KopekKonum, Hedef, Dt, Atilma >= 0.f ? 11.f : 2.2f);
	FVector Titreme = FVector::ZeroVector;
	if (Atilma > 0.3f) { Titreme = FVector(FMath::FRandRange(-3.f, 3.f), FMath::FRandRange(-3.f, 3.f), FMath::Abs(FMath::Sin(Atilma * 23.f)) * 9.f); }

	const FRotator Yon(0.f, KopekYaw, 0.f);
	const FQuat Sah(FRotationMatrix(Yon).GetUnitAxis(EAxis::Y), FMath::DegreesToRadians(-Egim));   // ön kısım kalkar
	Kopek->SetWorldLocationAndRotation(KopekKonum + Titreme + FVector(0.f, 0.f, Egim * 0.9f), Sah * FRotator(0.f, KopekYaw - 90.f, 0.f).Quaternion());
	KopekAnimZaman = FMath::Fmod(KopekAnimZaman + Dt * AnimHizi, 2.45f);
	Oynat(Kopek, KopekAnim, KopekAnimZaman);

	const FVector Ileri = Yon.Vector();
	const FVector Sag = FRotationMatrix(Yon).GetUnitAxis(EAxis::Y);
	const FName GozKemik[2] = { TEXT("Eye_L_7"), TEXT("Eye_R_8") };
	const bool bKirp = !bFarkinda && FMath::Frac(Gecen * 0.23f) > (bKopekSustu ? 0.35f : 0.93f);
	for (int32 i = 0; i < 2; ++i)
	{
		FVector G = Kopek->GetBoneIndex(GozKemik[i]) != INDEX_NONE ? Kopek->GetBoneLocation(GozKemik[i])
			: KopekKonum + Ileri * 115.f + Sag * (i ? 9.f : -9.f) + FVector(0.f, 0.f, 105.f);
		G += Ileri * 3.5f + Sag * (i ? 1.2f : -1.2f);
		KopekGoz[i]->SetWorldLocation(G);
		KopekGoz[i]->SetWorldScale3D(FVector(bFarkinda ? 0.05f : 0.034f));
		KopekGoz[i]->SetVisibility(!bKirp);
	}

	// zincir: kazıktan boyna sarkan halkalar; atılınca gerilir
	const FVector A = Kazik + FVector(0.f, 0.f, 62.f);
	const FName Boyun(TEXT("Neck_12"));
	const FVector B = Kopek->GetBoneIndex(Boyun) != INDEX_NONE ? Kopek->GetBoneLocation(Boyun) : KopekKonum + FVector(0.f, 0.f, 85.f);
	const float Sarkma = FMath::Clamp((ZincirBoyu + 40.f - FVector::Dist(A, B)) * 0.6f, 2.f, 110.f);
	auto Nokta = [&](float T)
	{
		FVector N = FMath::Lerp(A, B, T);
		N.Z = FMath::Max(352.f, N.Z - Sarkma * FMath::Sin(PI * T));
		return N;
	};
	for (int32 i = 0; i < Zincir.Num(); ++i)
	{
		const float T0 = static_cast<float>(i) / Zincir.Num(), T1 = static_cast<float>(i + 1) / Zincir.Num();
		const FVector P0 = Nokta(T0), P1 = Nokta(T1);
		FRotator R = (P1 - P0).Rotation();
		R.Roll = (i % 2) ? 90.f : 8.f;
		Zincir[i]->SetWorldLocationAndRotation((P0 + P1) * 0.5f, R);
		Zincir[i]->SetWorldScale3D(FVector(FMath::Max(1.2f, FVector::Dist(P0, P1) / 6.8f), 1.9f, 1.9f));
	}
}

void AHayvanSahnesi::LabOynat(int32 Klip, float Dt, float Hiz)
{
	if (!LabAnim.IsValidIndex(Klip) || !LabAnim[Klip]) { return; }
	if (LabKlip != Klip) { LabKlip = Klip; LabZaman = 0.f; }
	LabZaman += Dt * Hiz;
	const float Uz = LabAnim[Klip]->GetPlayLength();
	const bool bBirKez = Klip == 4 || Klip == 7;   // oturma ve yatma son karede kalır
	Oynat(Lab, LabAnim[Klip], bBirKez ? FMath::Min(LabZaman, Uz - 0.02f) : FMath::Fmod(LabZaman, Uz));
}

void AHayvanSahnesi::LabradorTick(float Dt)
{
	ADisMekanYonetici* Yon = ADisMekanYonetici::Bul(GetWorld());
	if (!Yon || !Lab) { return; }
	const int32 Asama = Yon->AsamaNo();
	FVector P = LabKonum + FVector(100.f, 0.f, 0.f);
	float M;
	const bool bVar = EnYakinOyuncu(LabKonum, P, M);
	LabSure += Dt;
	LabHavlama -= Dt;

	auto YolKur = [this](const FVector& Hedef)
	{
		LabYol.Reset();
		if (LabKonum.X > 4990.f && Hedef.X < 4990.f) { LabYol.Add(FVector(5085.f, 2050.f, 349.f)); LabYol.Add(FVector(4870.f, 2050.f, 349.f)); }
		if (Hedef.X < 3800.f && LabKonum.X > 4200.f) { LabYol.Add(FVector(4120.f, 2230.f, 349.f)); }
		LabYol.Add(Hedef);
		LabNokta = 0;
		LabSure = 0.f;
	};
	const FVector Veranda(3300.f, 1625.f, 349.f);   // bodrum kapağının başı
	auto GorevYolu = [&]()
	{
		if (Asama == 1) { LabDurum = 1; YolKur(LabHedef(Yon->AnahtarNo())); }
		else if (Asama == 2) { LabDurum = 1; YolKur(Veranda); }
		else { LabDurum = 3; YolKur(Veranda); }
	};
	if (Asama != LabAsama)
	{
		LabAsama = Asama;
		LabSure = 0.f;
		if (LabDurum != 4 && Asama >= 2)
		{
			GorevYolu();
			if (Asama == 2) { Yon->Soyle(TEXT("Köpek bodrum kapağına yöneliyor."), 4.f); }
			if (Asama == 3) { Yon->Soyle(TEXT("Köpek kapağın başında durdu. Aşağı inmek istemiyor."), 6.f); }
		}
	}

	// --- canavar hırlayınca Labrador araya girer ve onu susturur ---
	FVector C;
	float Cm;
	const bool bCanavaraYakin = EnYakinOyuncu(Kazik, C, Cm) && Cm < 720.f && C.X < 4990.f && C.X > 2675.f;
	if (!bKopekSustu && LabDurum != 4 && Asama >= 1 && Asama <= 2 && bCanavaraYakin)
	{
		LabDurum = 4;
		Duello = -1.f;
		FVector Siper = Kazik + (C - Kazik).GetSafeNormal2D() * 335.f;
		if (Siper.X < 3700.f && Siper.Y > 3000.f) { Siper = FVector(3760.f, 2830.f, 349.f); }
		Siper.Z = 349.f;
		YolKur(Siper);
		Cal(Sesler[SHavlama2], LabKonum, 1.4f, 1.05f);
		Yon->Soyle(TEXT("Köpek araya girmek için atılıyor!"), 3.f);
	}

	float HedefYaw = LabYaw;
	const bool bYolda = LabNokta < LabYol.Num();

	if (LabDurum == 0)
	{
		// minibüsün yanında oturup bekler; yaklaşınca kalkıp öne düşer
		HedefYaw = bVar ? (P - LabKonum).Rotation().Yaw : -25.f;
		LabOynat(5, Dt);
		if (Asama == 1 && bVar && M < 330.f)
		{
			GorevYolu();
			Cal(Sesler[SHavlama2], LabKonum, 0.9f, 1.18f);
			Yon->Soyle(TEXT("Bu köpek size bir şey göstermek istiyor. Peşinden gidin."), 6.f);
		}
	}
	else if (bYolda)
	{
		const FVector Sonraki = LabYol[LabNokta];
		const bool bSavunma = LabDurum == 4;
		const bool bKapiBekle = !bSavunma && LabKonum.X > 5000.f && Sonraki.X < 5000.f && !(bVar && FVector::Dist2D(P, FVector(5000.f, 2050.f, 0.f)) < 380.f);
		const bool bYurur = bSavunma || (!bKapiBekle && (LabAsama >= 3 || (bVar && M < 520.f)));
		if (bYurur)
		{
			const float Hiz = bSavunma ? 380.f : 190.f;
			const FVector F = Sonraki - LabKonum;
			if (F.Size2D() <= Hiz * Dt + 4.f) { LabKonum = Sonraki; ++LabNokta; LabSure = 0.f; }
			else { LabKonum += F.GetSafeNormal2D() * Hiz * Dt; }
			if (!F.IsNearlyZero()) { HedefYaw = F.Rotation().Yaw; }
			LabOynat(2, Dt, bSavunma ? 1.7f : 0.95f);
		}
		else
		{
			// geride kalanı sessizce bekler, dönüp bakar; uzun sürerse bir kez çağırır
			if (bVar) { HedefYaw = (P - LabKonum).Rotation().Yaw; }
			if (LabHavlama < 0.f && bVar && M < 1600.f) { LabHavlama = 11.f; Cal(Sesler[SHavlama2], LabKonum, 0.7f, 1.2f); }
			LabOynat(0, Dt);
		}
	}
	else if (LabDurum == 4)
	{
		// yüzleşme: canavarın karşısına dikilip havlar; sonunda öteki siner
		Duello = Duello < 0.f ? 0.f : Duello + Dt;
		HedefYaw = (KopekKonum - LabKonum).Rotation().Yaw;
		LabOynat(6, Dt, 1.35f);
		if (LabHavlama < 0.f && Duello < 4.2f) { LabHavlama = 1.1f; Cal(Sesler[SHavlama2], LabKonum, 1.6f, FMath::FRandRange(0.95f, 1.12f)); }
		if (!bKopekSustu && Duello > 3.6f)
		{
			bKopekSustu = true;
			Atilma = -1.f;
			Cal(Sesler[SHirlama], KopekKonum, 0.8f, 1.45f);       // incelip kesilen hırıltı
			Cal(Sesler[SZincir2], Kazik, 1.0f, 0.8f);
		}
		if (Duello > 5.2f)
		{
			Duello = -1.f;
			LabHavlama = 9.f;
			Yon->Soyle(TEXT("Hırıltı kesildi. Canavar sindi."), 4.5f);
			bAnahtarSoylendi = false;
			GorevYolu();
		}
	}
	else if (LabDurum == 1 && Asama == 1)
	{
		LabDurum = 2;
		LabSure = 0.f;
	}
	else if (LabDurum == 2 && Asama == 1)
	{
		// anahtarın yanında: burnunu anahtara doğrultur, koklar ve havlayıp gösterir
		HedefYaw = (Yon->AnahtarYeri() - LabKonum).Rotation().Yaw;
		if (!bAnahtarSoylendi) { bAnahtarSoylendi = true; Yon->Soyle(TEXT("Köpek bir şey buldu. Gösterdiği yere bakın."), 6.f); }
		const float D = FMath::Fmod(LabSure, 6.f);
		if (D < 2.8f) { LabOynat(3, Dt); }
		else
		{
			LabOynat(6, Dt);
			if (LabHavlama < 0.f) { LabHavlama = 5.5f; Cal(Sesler[SHavlama2], LabKonum, 0.9f, 1.15f); }
		}
	}
	else if (LabDurum == 3)
	{
		if (Asama == 3)
		{
			HedefYaw = (FVector(2900.f, 1450.f, 349.f) - LabKonum).Rotation().Yaw;
			if (LabHavlama < 0.f) { LabHavlama = 3.4f; Cal(Sesler[FMath::RandBool() ? SHirlama : SHavlama2], LabKonum, 0.9f, 1.2f); }
			LabOynat(6, Dt);
		}
		else if (LabSure < 6.f) { HedefYaw = (FVector(2900.f, 1450.f, 349.f) - LabKonum).Rotation().Yaw; if (LabHavlama < 0.f) { LabHavlama = 2.8f; Cal(Sesler[SHavlama2], LabKonum, 1.2f, 1.1f); } LabOynat(6, Dt); }
		else if (LabSure < 9.3f) { LabOynat(7, Dt); }
		else { LabOynat(8, Dt); }
	}
	else
	{
		if (bVar) { HedefYaw = (P - LabKonum).Rotation().Yaw; }
		LabOynat(5, Dt);
	}

	LabYaw = FMath::RInterpTo(FRotator(0.f, LabYaw, 0.f), FRotator(0.f, HedefYaw, 0.f), Dt, 7.f).Yaw;
	FVector Ciz = LabKonum;
	if (Ciz.X < 2978.f && Ciz.Y > 1740.f && Ciz.Y < 2360.f) { Ciz.Z = 356.f; }
	Lab->SetWorldLocationAndRotation(Ciz, FRotator(0.f, LabYaw - 90.f, 0.f));
}
void AHayvanSahnesi::FareTick(float Dt)
{
	if (!bFareKacti)
	{
		FVector P;
		float M;
		if (EnYakinOyuncu(FVector(3500.f, 3080.f, 350.f), P, M) && M < 330.f)
		{
			bFareKacti = true;   // oyun başına bir kez
			for (FFare& F : Fareler) { F.T = 0.f; }
		}
		return;
	}
	for (FFare& F : Fareler)
	{
		if (F.T < 0.f) { continue; }
		F.T += Dt;
		float Yol = (F.T - F.Gecikme) * 215.f;
		if (Yol < 0.f) { continue; }
		bool bBitti = true;
		for (int32 i = 0; i + 1 < F.Yol.Num(); ++i)
		{
			const FVector A = F.Yol[i], B = F.Yol[i + 1];
			const float Uz = FVector::Dist(A, B);
			if (Yol <= Uz)
			{
				const FVector Yan = FVector::CrossProduct((B - A).GetSafeNormal2D(), FVector::UpVector);
				F.Mesh->SetWorldLocationAndRotation(FMath::Lerp(A, B, Yol / Uz) + Yan * FMath::Sin(F.T * 13.f + F.Gecikme * 9.f) * 5.f, FRotator(0.f, (B - A).Rotation().Yaw - 90.f, 0.f));
				F.Mesh->SetVisibility(true);
				bBitti = false;
				break;
			}
			Yol -= Uz;
		}
		if (FareAnim) { Oynat(F.Mesh, FareAnim, FMath::Fmod(F.T * 1.3f, FareAnim->GetPlayLength())); }
		if (bBitti) { F.Mesh->SetVisibility(false); F.T = -1.f; }
	}
}
void AHayvanSahnesi::SesTick(float Dt)
{
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC)
	{
		return;
	}
	FVector Goz;
	FRotator Bakis;
	PC->GetPlayerViewPoint(Goz, Bakis);
	const bool bDisarida = Goz.X > 2675.f || Goz.X < -290.f || Goz.Y < 375.f || Goz.Y > 4440.f;
	if (bDisarida && (!Gece || !Gece->IsPlaying()) && Sesler[SGece])
	{
		Gece = UGameplayStatics::SpawnSound2D(this, Sesler[SGece], 0.28f);
	}
	if (Gece)
	{
		Gece->SetVolumeMultiplier(bDisarida ? 0.28f : 0.001f);
	}
	if (!bDisarida)
	{
		return;
	}
	KargaSes -= Dt;
	BaykusSes -= Dt;
	CakalSes -= Dt;
	if (KargaSes <= 0.f)
	{
		const FKarga& K = Suru[FMath::RandRange(0, Suru.Num() - 1)];
		Cal(Sesler[SKarga1 + FMath::RandRange(0, 2)], K.Mesh->GetComponentLocation(), 1.4f, FMath::FRandRange(0.85f, 1.1f));
		KargaSes = FMath::FRandRange(4.f, 11.f);
	}
	if (BaykusSes <= 0.f)
	{
		Cal(Sesler[SBaykus], FVector(4720.f, 3300.f, 620.f), 1.3f, FMath::FRandRange(0.92f, 1.05f));
		BaykusSes = FMath::FRandRange(24.f, 45.f);
	}
	if (CakalSes <= 0.f)
	{
		Cal(Sesler[SCakal], Goz + FVector(FMath::FRandRange(-1500.f, 1500.f), FMath::FRandRange(-1500.f, 1500.f), 200.f), 0.8f, FMath::FRandRange(0.8f, 0.95f));
		CakalSes = FMath::FRandRange(45.f, 90.f);
	}
}
