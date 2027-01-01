#include "MhBeden.h"
#include "DisMekanYonetici.h"

#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "OyunDurumu.h"
#include "ReferenceSkeleton.h"
#include "Engine/SkeletalMesh.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Materials/MaterialInterface.h"

DEFINE_LOG_CATEGORY_STATIC(LogMh, Log, All);

namespace
{
	constexpr const TCHAR* GMeshYolu = TEXT("/Game/MetaHumans/MH_Kiz/Body/SKM_MH_Kiz_BodyMesh.SKM_MH_Kiz_BodyMesh");
	constexpr const TCHAR* GMeshYoluBey = TEXT("/Game/Oyuncu/Beyefendi/SK_Beyefendi.SK_Beyefendi");   // Grab3D CC0 beyefendi (1889 frak/yelek); varsa o kullanılır
	const TCHAR* GKlipYollariBey[] = {
		TEXT("/Game/BY_Idle_Torch_Loop.BY_Idle_Torch_Loop"),
		TEXT("/Game/BY_Walk_Loop.BY_Walk_Loop"),
		TEXT("/Game/BY_Jog_Fwd_Loop.BY_Jog_Fwd_Loop"),
		TEXT("/Game/BY_Interact.BY_Interact"),
		TEXT("/Game/BY_PickUp_Table.BY_PickUp_Table"),
		TEXT("/Game/BY_Push_Loop.BY_Push_Loop"),
		TEXT("/Game/BY_Interact.BY_Interact"),
		TEXT("/Game/BY_Pistol_Idle_Loop.BY_Pistol_Idle_Loop"),
	};
	// Mixamo "Remy" (oyuncu karakteri, 22.11): kendi iskeletine (remy_idle_Skeleton) aktarılmış Mixamo klipleri. Varsa beyefendi/MetaHuman yerine bu kullanılır.
	constexpr const TCHAR* GMeshYoluRemy = TEXT("/Game/Karakter/remy_idle.remy_idle");
	const TCHAR* GKlipYollariRemy[] = {
		TEXT("/Game/Karakter/Anim/torch_idle.torch_idle"),   // Mixamo "Standing Torch" serisi: fener/meşale tutuş
		TEXT("/Game/Karakter/Anim/torch_walk.torch_walk"),
		TEXT("/Game/Karakter/Anim/torch_run.torch_run"),
		TEXT("/Game/Karakter/Anim/button.button"),
		TEXT("/Game/Karakter/Anim/pickup.pickup"),
		TEXT("/Game/Karakter/Anim/opendoor.opendoor"),
		TEXT("/Game/Karakter/Anim/lever.lever"),
		TEXT("/Game/Karakter/Anim/torch_idle.torch_idle"),   // Hazir: üst gövde her zaman bu (fener tutan kol)
	};
	const FVector GGozRef(0.0, 10.0, 164.0);   // MH bileşen uzayında göz (ref poz): baş kemiği + payı

	const TCHAR* GKlipYollari[] = {
		TEXT("/Game/UAL/MH/UAL1_Idle_Torch_Loop.UAL1_Idle_Torch_Loop"),
		TEXT("/Game/UAL/MH/UAL1_Walk_Loop.UAL1_Walk_Loop"),
		TEXT("/Game/UAL/MH/UAL1_Jog_Fwd_Loop.UAL1_Jog_Fwd_Loop"),
		TEXT("/Game/UAL/MH/UAL1_Interact.UAL1_Interact"),
		TEXT("/Game/UAL/MH/UAL1_PickUp_Table.UAL1_PickUp_Table"),
		TEXT("/Game/UAL/MH/UAL1_Push_Loop.UAL1_Push_Loop"),
		TEXT("/Game/UAL/MH/UAL2_Chest_Open.UAL2_Chest_Open"),
		TEXT("/Game/UAL/MH/UAL1_Pistol_Idle_Loop.UAL1_Pistol_Idle_Loop"),   // Hazir: iki el önde (fener tutuşu), üst gövde her zaman bu
	};

	float Yumusak(float T)
	{
		T = FMath::Clamp(T, 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}
}

UMhBeden::UMhBeden()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

UMhBeden* UMhBeden::Bul(const APawn* Pawn)
{
	return Pawn ? Pawn->FindComponentByClass<UMhBeden>() : nullptr;
}

UMhBeden* UMhBeden::Garanti(APawn* Pawn)
{
	if (!Pawn || !Pawn->GetWorld() || Pawn->GetNetMode() == NM_DedicatedServer)
	{
		return nullptr;
	}
	if (UMhBeden* Var = Bul(Pawn))
	{
		return Var;
	}
	UMhBeden* C = NewObject<UMhBeden>(Pawn, TEXT("MhBeden"));
	C->RegisterComponent();
	return C;
}

FTransform UMhBeden::GovdeDonusumu() const
{
	return Mesh ? Mesh->GetComponentTransform() : FTransform::Identity;
}

void UMhBeden::Oyna(APawn* Pawn, EElPozu Poz, float TutmaSn)
{
	UMhBeden* B = Bul(Pawn);
	if (!B || !B->bHazir || (B->bRemy && !B->bUzak))
	{
		return;   // Remy yerel: etkileşimi sol kol (ElBileseni IK) yapar; sağ kol fener tutar, üst gövde klibi karışmaz
	}
	switch (Poz)
	{
	case EElPozu::Bas:  B->OyunaBasla(Etkilesim, TutmaSn); break;
	case EElPozu::Tut:  B->OyunaBasla(Ac, TutmaSn); break;
	case EElPozu::Al:   B->OyunaBasla(Al, TutmaSn); break;
	case EElPozu::Itme: B->OyunaBasla(It, TutmaSn); break;
	default: break;
	}
}

void UMhBeden::OyunaBasla(EKlip K, float TutmaSn)
{
	OrtuKlip = K;
	OrtuZaman = 0.0;
	OrtuSure = TutmaSn;
}

void UMhBeden::BeginPlay()
{
	Super::BeginPlay();
	bHazir = Kur();
	if (!bHazir)
	{
		UE_LOG(LogMh, Warning, TEXT("MhBeden: kurulamadi (kamera/mesh/animasyon eksik)."));
		SetComponentTickEnabled(false);
	}
}

void UMhBeden::EndPlay(const EEndPlayReason::Type Sebep)
{
	if (Mesh) { Mesh->DestroyComponent(); Mesh = nullptr; }
	if (DolguIsigi) { DolguIsigi->DestroyComponent(); DolguIsigi = nullptr; }
	Super::EndPlay(Sebep);
}

bool UMhBeden::Kur()
{
	APawn* P = Cast<APawn>(GetOwner());
	if (!P)
	{
		return false;
	}
	Kamera = P->FindComponentByClass<UCameraComponent>();
	bUzak = !P->IsLocallyControlled();
	USkeletalMesh* SM = LoadObject<USkeletalMesh>(nullptr, GMeshYoluRemy);
	bRemy = SM != nullptr;
	if (!SM) { SM = LoadObject<USkeletalMesh>(nullptr, GMeshYoluBey); }
	bBey = SM != nullptr;   // Remy ve beyefendi: Mixamo adlı kemikler, ayni yol
	if (!SM) { SM = LoadObject<USkeletalMesh>(nullptr, GMeshYolu); }
	if (!Kamera || !SM || !SM->GetSkeleton())
	{
		return false;
	}
	Klipler.Reset();
	for (const TCHAR* Yol : (bRemy ? TArrayView<const TCHAR* const>(GKlipYollariRemy) : (bBey ? TArrayView<const TCHAR* const>(GKlipYollariBey) : TArrayView<const TCHAR* const>(GKlipYollari))))
	{
		UAnimSequence* S = LoadObject<UAnimSequence>(nullptr, Yol);
		if (!S)
		{
			UE_LOG(LogMh, Warning, TEXT("MhBeden: klip yok: %s"), Yol);
			return false;
		}
		Klipler.Add(S);
	}

	const FReferenceSkeleton& RS = SM->GetRefSkeleton();
	const int32 N = RS.GetNum();
	RefYerel = RS.GetRefBonePose();
	Ebeveyn.SetNum(N);
	IskeletIdx.SetNum(N);
	UstGovde.Init(0, N);
	auto BulKemik = [&RS](std::initializer_list<const TCHAR*> Adlar)
	{
		for (const TCHAR* A : Adlar) { const int32 I = RS.FindBoneIndex(FName(A)); if (I != INDEX_NONE) { return I; } }
		return static_cast<int32>(INDEX_NONE);
	};
	const int32 Spine = BulKemik({TEXT("spine_01"), TEXT("Spine")});
	KemikBas = BulKemik({TEXT("head"), TEXT("Head")});
	KemikBoyun = BulKemik({TEXT("neck_01"), TEXT("neck")});
	KemikSagOrta2 = bRemy ? RS.FindBoneIndex(FName(TEXT("RightHandMiddle2"))) : static_cast<int32>(INDEX_NONE);
	KemikSagOrta3 = bRemy ? RS.FindBoneIndex(FName(TEXT("RightHandMiddle3"))) : static_cast<int32>(INDEX_NONE);
	KemikSagKol = bRemy ? RS.FindBoneIndex(FName(TEXT("RightArm"))) : static_cast<int32>(INDEX_NONE);
	KemikSagEl = bRemy ? RS.FindBoneIndex(FName(TEXT("RightHand"))) : static_cast<int32>(INDEX_NONE);
	KemikSagOrta = bRemy ? RS.FindBoneIndex(FName(TEXT("RightHandMiddle1"))) : static_cast<int32>(INDEX_NONE);
	KemikSagOmuz = bRemy ? RS.FindBoneIndex(FName(TEXT("LeftShoulder"))) : static_cast<int32>(INDEX_NONE);
	USkeleton* Sk = SM->GetSkeleton();
	for (int32 i = 0; i < N; ++i)
	{
		Ebeveyn[i] = RS.GetParentIndex(i);
		IskeletIdx[i] = Sk->GetReferenceSkeleton().FindBoneIndex(RS.GetBoneName(i));
		if (Spine != INDEX_NONE && (i == Spine || (Ebeveyn[i] != INDEX_NONE && UstGovde[Ebeveyn[i]])))
		{
			UstGovde[i] = 1;
		}
	}
	{
		int32 Yok = 0;
		for (int32 x : IskeletIdx) { if (x == INDEX_NONE) { ++Yok; } }
		UE_LOG(LogMh, Log, TEXT("MhBeden: iskelet eslesmesi: %d kemik, %d eslesmedi"), N, Yok);
	}
	if (bRemy)
	{
		SagKolMaske.Init(0, N);
		const int32 SagOmuz = RS.FindBoneIndex(FName(TEXT("RightShoulder")));
		for (int32 i = 0; i < N; ++i)
		{
			if (SagOmuz != INDEX_NONE && (i == SagOmuz || (Ebeveyn[i] != INDEX_NONE && SagKolMaske[Ebeveyn[i]]))) { SagKolMaske[i] = 1; }
		}
	}
	if (KemikBas == INDEX_NONE || KemikBoyun == INDEX_NONE)
	{
		return false;
	}
	// Göz, baş kemiği çerçevesinde (ref poz) ve ölçek: kamera yüksekliği / MetaHuman göz yüksekliği.
	TArray<FTransform> RefComp;
	RefComp.SetNum(N);
	for (int32 i = 0; i < N; ++i)
	{
		RefComp[i] = Ebeveyn[i] == INDEX_NONE ? RefYerel[i] : RefYerel[i] * RefComp[Ebeveyn[i]];
	}
	GozRef = GGozRef;
	MeshYawOfset = 90.f;
	if (bBey)
	{
		// ileri yön: sol ayak bileğinden ayak parmağına (bileşen uzayı); göz: baş kemiği + yukarı/ileri
		const int32 Ayak = BulKemik({TEXT("LeftFoot")});
		const int32 Parmak = BulKemik({TEXT("LeftToeBase")});
		FVector Ileri(0.0, 1.0, 0.0);
		if (Ayak != INDEX_NONE && Parmak != INDEX_NONE)
		{
			Ileri = RefComp[Parmak].GetLocation() - RefComp[Ayak].GetLocation();
			Ileri.Z = 0.0;
			Ileri = Ileri.GetSafeNormal();
			if (Ileri.IsNearlyZero()) { Ileri = FVector(0.0, 1.0, 0.0); }
		}
		MeshYawOfset = static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(Ileri.Y, Ileri.X)));
		GozRef = RefComp[KemikBas].GetLocation() + Ileri * 9.0 + FVector(0.0, 0.0, 9.0);
		UE_LOG(LogMh, Log, TEXT("MhBeden: beyefendi ileri %s yawOfset %.1f gozRef %s"), *Ileri.ToString(), MeshYawOfset, *GozRef.ToString());
	}
	if (bRemy)
	{
		// Remy: göz noktası gerçek kafa kemiklerinden (Head → HeadTop_End); MetaHuman sabitleri Remy'de yanlıştı. Kamera kafatasının içinde,
		// gözlerin biraz gerisinde: yüz parçaları yakın kırpma düzleminde kalır, kamera "tam yüzde" durur.
		const int32 Tepe = BulKemik({TEXT("HeadTop_End")});
		if (Tepe != INDEX_NONE)
		{
			const FVector Bas = RefComp[KemikBas].GetLocation();
			const FVector Yuk = RefComp[Tepe].GetLocation() - Bas;
			const double L = Yuk.Size();
			GozRef = Bas + Yuk * 0.5 + FVector(0.0, 1.0, 0.0) * (0.1 * L);   // mesh ileri yönü +Y
			UE_LOG(LogMh, Log, TEXT("MhBeden: Remy goz noktasi %s (kafa uzunlugu %.1f)"), *GozRef.ToString(), L);
		}
	}
	GozYerelBas = RefComp[KemikBas].InverseTransformPosition(GozRef);
	const double KameraYuk = bUzak ? P->GetSimpleCollisionHalfHeight() * 2.0 * 0.92
		: Kamera->GetComponentLocation().Z - (P->GetActorLocation().Z - P->GetSimpleCollisionHalfHeight());
	// 29.11: kamera göz noktasında kafanın İÇİNDE kalıp göz çeperini/yüz içini gösteriyordu: gövde görüş yönünde 12 cm geri alınır (yakın kırpma 10 cm; yüz tamamen kameranın arkasında kalır).
	// Çalışma anında ayar: mahzen.mh.ofset <x> <y> <z>.
	if (bRemy && !bUzak) { Ofset = FVector(-12.0, 0.0, 0.0); }
	if (bRemy && !bUzak) { KolEk = FRotator(12.0, 30.0, 0.0); }   // sağ kol omuzdan içeri/yukarı: el + fener görüş alanının alt-sağ ortasında   // kamera = göz noktası (yanal/dikey kaydırma yok)
	OlcekMh = FMath::Clamp<float>(static_cast<float>(KameraYuk / GozRef.Z), bRemy ? 0.1f : 0.7f, 1.25f);   // Remy mesh ~374 birim, göz yüksekliği ~340: ölçek kamera yüksekliğine göre

	Mesh = NewObject<UElPoseableMesh>(P, TEXT("MhMesh"));
	Mesh->SetSkinnedAssetAndUpdate(SM);
	Mesh->SetCastShadow(bUzak);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->SetBoundsScale(4.f);
	Mesh->LightingChannels.bChannel0 = bUzak;   // yerel: fener ışığı elleri patlatıyordu, yalnız kanal 1 dolgu ışığı; uzak oyuncu: dünya ışığı
	Mesh->LightingChannels.bChannel1 = !bUzak;
	Mesh->SetupAttachment(P->GetRootComponent());
	Mesh->RegisterComponent();
	if (bRemy && !bUzak)
	{
		// Birinci şahıs: kamera başın içinde. Baş/boyun sıfıra ölçeklenince saç ve kirpik kartları gerilip siyah bıçaklar gibi görünüyordu: bu bölümler gizlenir.
		if (const FSkeletalMeshRenderData* RD = SM->GetResourceForRendering())
		{
			if (RD->LODRenderData.Num() > 0)
			{
				const TArray<FSkeletalMaterial>& Mat = SM->GetMaterials();
				const TArray<FSkelMeshRenderSection>& Bol = RD->LODRenderData[0].RenderSections;
				for (int32 b = 0; b < Bol.Num(); ++b)
				{
					const int32 Slot = Bol[b].MaterialIndex;
					const FString Ad = Mat.IsValidIndex(Slot) ? Mat[Slot].MaterialSlotName.ToString() + (Mat[Slot].MaterialInterface ? Mat[Slot].MaterialInterface->GetName() : FString()) : FString();
					if (Ad.Contains(TEXT("hair"), ESearchCase::IgnoreCase) || Ad.Contains(TEXT("eyelash"), ESearchCase::IgnoreCase) || Ad.Contains(TEXT("eye"), ESearchCase::IgnoreCase))
					{
						UMaterialInterface* Gizli = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Karakter/M_Gizli.M_Gizli"));   // 24.12: static DEĞİL; harita değişince silinen materyale bakıp ikinci oyunda çökertiyordu
						if (Gizli) { Mesh->SetMaterial(Slot, Gizli); }   // hiçbir şey çizmeyen (opacity mask 0) materyal: ShowMaterialSection poseable mesh'te etkisizdi
						Mesh->ShowMaterialSection(Slot, b, false, 0);
						UE_LOG(LogMh, Log, TEXT("MhBeden: bolum gizlendi: %s"), *Ad);
					}
				}
			}
		}
	}

	if (!bUzak)
	{
	DolguIsigi = NewObject<UPointLightComponent>(P, TEXT("MhDolguIsigi"));
	DolguIsigi->SetupAttachment(Kamera);
	DolguIsigi->SetMobility(EComponentMobility::Movable);
	DolguIsigi->SetIntensityUnits(ELightUnits::Candelas);
	DolguIsigi->SetIntensity(0.12f);
	DolguIsigi->SetAttenuationRadius(140.f);
	DolguIsigi->SetLightColor(FLinearColor(1.f, 0.82f, 0.65f));
	DolguIsigi->SetCastShadows(false);
	DolguIsigi->SetRelativeLocation(FVector(10.0, 0.0, -14.0));
	DolguIsigi->LightingChannels.bChannel0 = false;
	DolguIsigi->LightingChannels.bChannel1 = true;
	DolguIsigi->RegisterComponent();
	}

	PozA = RefYerel; PozB = RefYerel; PozLoko = RefYerel; PozNihai = RefYerel;
	UE_LOG(LogMh, Log, TEXT("MhBeden: kuruldu, %d kemik, ölçek %.2f, klip %d"), N, OlcekMh, Klipler.Num());
	return true;
}

void UMhBeden::Ornekle(const UAnimSequence* S, double T, TArray<FTransform>& Cikti) const
{
	const FAnimExtractContext Baglam(T);
	for (int32 i = 0; i < RefYerel.Num(); ++i)
	{
		if (IskeletIdx[i] == INDEX_NONE)
		{
			Cikti[i] = RefYerel[i];
			continue;
		}
		S->GetBoneTransform(Cikti[i], FSkeletonPoseBoneIndex(IskeletIdx[i]), Baglam, GIsEditor);   // editörde ham veri (sıkıştırma hazır olmayabilir), paketlide sıkıştırılmış
		if (bRemy)
		{
			// Klipler X Bot oranlarıyla çekildi: yalnız DÖNÜŞ alınır, kemik konumu/ölçeği Remy'nin kendi referans pozundan (aksi halde uzuvlar gerilir, sivri parçalar çıkar).
			Cikti[i].SetTranslation(RefYerel[i].GetTranslation());
			Cikti[i].SetScale3D(RefYerel[i].GetScale3D());
		}
	}
}

void UMhBeden::Karistir(const TArray<FTransform>& A, const TArray<FTransform>& B, float W, TArray<FTransform>& Cikti, const TArray<uint8>* Maske)
{
	for (int32 i = 0; i < A.Num(); ++i)
	{
		const float Wi = (Maske && !(*Maske)[i]) ? 0.f : W;
		if (Wi <= 0.0001f) { Cikti[i] = A[i]; continue; }
		Cikti[i].Blend(A[i], B[i], Wi);
	}
}

void UMhBeden::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction)
{
	Super::TickComponent(DeltaTime, TickType, TickFunction);
	APawn* P = Cast<APawn>(GetOwner());
	if (!bHazir || !Mesh || !Kamera || !P)
	{
		return;
	}
	// 01.12 co-op "2 Remy" düzeltmesi: istemcide BeginPlay anında kendi pawn'ımızın kontrolcüsü henüz atanmamıştır (IsLocallyControlled false),
	// bu yüzden kendi gövdemiz "uzak oyuncu" olarak kurulur ve tam Remy gövdesi kameranın yanında ikinci Remy olarak çizilir.
	// Yerellik değişince gövdeyi doğru kipte yeniden kur.
	if (P->IsLocallyControlled() == bUzak)
	{
		if (Mesh) { Mesh->DestroyComponent(); Mesh = nullptr; }
		if (DolguIsigi) { DolguIsigi->DestroyComponent(); DolguIsigi = nullptr; }
		bHazir = Kur();
		if (!bHazir) { SetComponentTickEnabled(false); }
		return;
	}
	// Yerel oyuncuda gövde çizilmez (yalnız ElBileseni'nin Remy sağ kolu görünür); uzak oyuncular tam gövdeyle görünür.
	// GEÇİCİ (25.11): yerel oyuncunun kendi gövdesi (sağ kol + fener yumruğu dahil) kadrajdan gizli; uzak oyuncular etkilenmez.
	static TAutoConsoleVariable<int32> CVarYerelGovdeGizle(TEXT("mahzen.YerelGovdeGizle"), 0, TEXT("1: yerel oyuncunun gövdesi/sağ kolu kadrajdan gizli, 0: görünür."));
	const bool bGoster = (bUzak || (bGorunur && CVarYerelGovdeGizle.GetValueOnGameThread() == 0)) && UOyunDurumu::Mod() == EOyunModu::Oynanis;
	Mesh->SetVisibility(bGoster);
	if (DolguIsigi) { DolguIsigi->SetVisibility(bGoster); }
	if (!bGoster)
	{
		return;
	}
	DeltaTime = FMath::Min(DeltaTime, 0.1f);
	// Kamera bu pawn'da değilse (giriş sekansı, menü, dış çekim) gövde dışarıdan görünür: kollar gizlenmez (28.11).
	bool bDisCekim = false;
	if (!bUzak)
	{
		if (const APlayerController* PCx = Cast<APlayerController>(P->GetController()))
		{
			bDisCekim = PCx->GetViewTarget() != P;
			// Kamera pawn'ın kendi bileşeni olsa bile gözden uzaksa (dış/ön çekim) gövde dışarıdan görünür.
			if (!bDisCekim && PCx->PlayerCameraManager)
			{
				bDisCekim = FVector::Dist(PCx->PlayerCameraManager->GetCameraLocation(), P->GetPawnViewLocation()) > 90.0;
			}
		}
	}

	// --- hareket durumu ---
	const bool bSalincakta = ADisMekanYonetici::SalincaktaMi(P);
	const float Hiz = bSalincakta ? 0.f : static_cast<float>(P->GetVelocity().Size2D());
	const EKlip Hedef = Hiz < 15.f ? Bekle : (Hiz < 270.f ? Yuru : Kos);
	if (Hedef != LokoSimdi)
	{
		LokoOnce = LokoSimdi;
		LokoSimdi = Hedef;
		LokoGecis = 0.f;
	}
	LokoGecis = FMath::Min(1.f, LokoGecis + DeltaTime / 0.25f);
	auto Ilerle = [&](EKlip K)
	{
		const float Oran = K == Yuru ? FMath::Clamp(Hiz / 190.f, 0.6f, 1.5f) : (K == Kos ? FMath::Clamp(Hiz / 380.f, 0.7f, 1.4f) : 1.f);
		const double Uz = FMath::Max(0.05f, Klipler[K]->GetPlayLength());
		ZamanLoko[K] = FMath::Fmod(ZamanLoko[K] + DeltaTime * Oran, Uz);
	};
	Ilerle(LokoSimdi);
	if (LokoGecis < 1.f)
	{
		Ilerle(LokoOnce);
		Ornekle(Klipler[LokoOnce], ZamanLoko[LokoOnce], PozA);
		Ornekle(Klipler[LokoSimdi], ZamanLoko[LokoSimdi], PozB);
		Karistir(PozA, PozB, Yumusak(LokoGecis), PozLoko);
	}
	else
	{
		Ornekle(Klipler[LokoSimdi], ZamanLoko[LokoSimdi], PozLoko);
	}

	// Üst gövde her zaman "hazır" duruşunda (kollar önde, fener tutuşu): eller görüş alanında kalır; bacaklar yürüme/koşmadan gelir.
	ZamanLoko[Hazir] = FMath::Fmod(ZamanLoko[Hazir] + DeltaTime, FMath::Max(0.05, static_cast<double>(Klipler[Hazir]->GetPlayLength())));
	Ornekle(Klipler[Hazir], ZamanLoko[Hazir], PozB);
	Karistir(PozLoko, PozB, 1.f, PozA, &UstGovde);
	PozLoko = PozA;

	// --- etkileşim örtüsü (üst gövde) ---
	PozNihai = PozLoko;
	if (OrtuKlip != KlipSayisi)
	{
		OrtuZaman += DeltaTime;
		const double Uz = Klipler[OrtuKlip]->GetPlayLength();
		const double Toplam = FMath::Max<double>(Uz, OrtuSure);
		const double KlipZamani = OrtuKlip == It ? FMath::Fmod(OrtuZaman, FMath::Max(0.05, Uz)) : FMath::Min<double>(OrtuZaman, Uz - 0.01);
		const float Ic = FMath::Min(1.f, static_cast<float>(OrtuZaman / 0.22));
		const float Dis = FMath::Min(1.f, static_cast<float>((Toplam - OrtuZaman) / 0.30));
		OrtuAgirlik = Yumusak(FMath::Min(Ic, Dis));
		if (OrtuZaman >= Toplam)
		{
			OrtuKlip = KlipSayisi;
			OrtuAgirlik = 0.f;
		}
		else
		{
			Ornekle(Klipler[OrtuKlip], KlipZamani, PozB);
			Karistir(PozLoko, PozB, OrtuAgirlik, PozNihai, &UstGovde);
		}
	}

	// Remy: sağ kol (fener) yürüme/koşma klibinden bağımsız, torch_idle'ın sabit anında kalır.
	if (!bUzak && bRemy && UstGovde.Num() == PozNihai.Num() && Klipler.Num() > 0)
	{
		if (!bSagKolDonmusHazir)
		{
			SagKolDonmus = RefYerel;
			Ornekle(Klipler[Klipler.Num() - 1], 0.0, SagKolDonmus);
			bSagKolDonmusHazir = true;
		}
		for (int32 i = 0; i < PozNihai.Num(); ++i)
		{
			if (UstGovde[i]) { PozNihai[i] = SagKolDonmus[i]; }   // omurga + baş + kollar: yürürken/koşarken tüm üst gövde sabit (sağ el kameraya göre oynamaz)
		}
	}

	// Remy: sağ kolu omuz ekleminde ek dönüşle (KolEk) görüş alanına doğru çevir. Bileşen uzayında dönüş, yerel dönüşe ebeveyn çerçevesi üzerinden uygulanır.
	if (!bUzak && bRemy && KemikSagKol != INDEX_NONE && !KolEk.IsNearlyZero())
	{
		FQuat EbeveynComp = FQuat::Identity;
		TArray<int32, TInlineAllocator<16>> Zincir;
		for (int32 e = Ebeveyn[KemikSagKol]; e != INDEX_NONE; e = Ebeveyn[e]) { Zincir.Add(e); }
		for (int32 z = Zincir.Num() - 1; z >= 0; --z) { EbeveynComp = PozNihai[Zincir[z]].GetRotation() * EbeveynComp; }
		const FQuat Ek = KolEk.Quaternion();
		PozNihai[KemikSagKol].SetRotation(EbeveynComp.Inverse() * Ek * EbeveynComp * PozNihai[KemikSagKol].GetRotation());
	}

	// 03.12: kendi gözünden sağ kol kadraja girmesin, sol kolun aynası olsun (şimdilik). Başkaları seni fener tutarken görür.
	if (!bUzak && !bDisCekim && bRemy && SagKolMaske.Num() == PozNihai.Num() && RefYerel.Num() == PozNihai.Num())
	{
		const int32 KN = PozNihai.Num();
		TArray<FTransform> Ref, Simdi;
		Ref.SetNum(KN);
		Simdi.SetNum(KN);
		for (int32 i = 0; i < KN; ++i)
		{
			Ref[i] = Ebeveyn[i] == INDEX_NONE ? RefYerel[i] : RefYerel[i] * Ref[Ebeveyn[i]];
			Simdi[i] = Ebeveyn[i] == INDEX_NONE ? PozNihai[i] : PozNihai[i] * Simdi[Ebeveyn[i]];
		}
		const TArray<FTransform> Kaynak = Simdi;   // sol kolun bu karedeki duruşu
		for (int32 i = 0; i < KN; ++i)
		{
			if (Ebeveyn[i] == INDEX_NONE) { continue; }
			if (SagKolMaske[i])
			{
				FString Ad = Mesh->GetBoneName(i).ToString();
				const int32 Sol = Ad.Contains(TEXT("Right")) ? Mesh->GetBoneIndex(FName(*Ad.Replace(TEXT("Right"), TEXT("Left")))) : static_cast<int32>(INDEX_NONE);
				if (Sol != INDEX_NONE)
				{
					// gövde +Y'ye bakar: yan eksen X, ayna (x, -y, -z, w)
					const FQuat Fark = Kaynak[Sol].GetRotation() * Ref[Sol].GetRotation().Inverse();
					const FQuat Ayna(Fark.X, -Fark.Y, -Fark.Z, Fark.W);
					PozNihai[i].SetRotation((Simdi[Ebeveyn[i]].GetRotation().Inverse() * Ayna * Ref[i].GetRotation()).GetNormalized());
				}
			}
			Simdi[i] = PozNihai[i] * Simdi[Ebeveyn[i]];
		}
	}

	// Salıncakta oturma: uyluk öne (gövde +Y'ye bakar, yan eksen X), baldır aşağı.
	if (bSalincakta && bRemy)
	{
		TArray<FTransform> C;
		C.SetNum(PozNihai.Num());
		for (int32 i = 0; i < PozNihai.Num(); ++i)
		{
			if (Ebeveyn[i] == INDEX_NONE) { C[i] = PozNihai[i]; continue; }
			const FString Ad = Mesh->GetBoneName(i).ToString();
			const float Derece = Ad.EndsWith(TEXT("UpLeg")) ? 82.f : ((Ad.EndsWith(TEXT("LeftLeg")) || Ad.EndsWith(TEXT("RightLeg"))) ? -72.f : 0.f);
			if (Derece != 0.f)
			{
				const FQuat Ek(FVector(1.f, 0.f, 0.f), FMath::DegreesToRadians(Derece));
				const FQuat Simdiki = C[Ebeveyn[i]].GetRotation() * PozNihai[i].GetRotation();
				PozNihai[i].SetRotation((C[Ebeveyn[i]].GetRotation().Inverse() * Ek * Simdiki).GetNormalized());
			}
			C[i] = PozNihai[i] * C[Ebeveyn[i]];
		}
	}

	// --- kamera-baş kilidi: ileri kinematik ile göz konumu ---
	const int32 N = PozNihai.Num();
	static thread_local TArray<FTransform> Comp;
	Comp.SetNum(N);
	for (int32 i = 0; i < N; ++i)
	{
		Comp[i] = Ebeveyn[i] == INDEX_NONE ? PozNihai[i] : PozNihai[i] * Comp[Ebeveyn[i]];
	}
	const FVector GozComp = Comp[KemikBas].TransformPosition(GozYerelBas);

	// Baş/boyun gizli: boyun ölçeği ~0 (altındaki baş da büzülür). Göz konumu YUKARIDA, ölçeklenmemiş pozdan alındı.
	// Remy: boynu sıfıra ölçeklemek, boyun tabanındaki köşeleri kameraya çekip siyah bıçaklar oluşturuyordu; kamera kafanın içinde, yüzler içten bakınca zaten çizilmez.
	if (!bUzak && !bRemy) { PozNihai[KemikBoyun].SetScale3D(FVector(0.001)); }
	// Remy yerel: sol kol gövdeden gizlenir; sol kolu ElBileseni (hedefe uzanan IK kolu) çizer.
	// 01.12: kullanıcı kendini Remy olarak göremedi; kollar artık varsayılan olarak gizlenmez. Eski davranış: `mahzen.YerelKolGizle 1`.
	static TAutoConsoleVariable<int32> CVarYerelKolGizle(TEXT("mahzen.YerelKolGizle"), 0, TEXT("1: yerel oyuncunun Remy kolları kadrajdan gizli, 0: görünür."));
	const bool bKolGizle = CVarYerelKolGizle.GetValueOnGameThread() > 0;
	if (bKolGizle && !bUzak && !bDisCekim && bRemy && KemikSagOmuz != INDEX_NONE) { PozNihai[KemikSagOmuz].SetScale3D(FVector(0.001)); }
	// Kullanıcı isteği (27.11): yerel oyuncuda sağ el/kol kadrajdan kalksın (kol + el + parmaklar ölçekle büzülür).
	if (bKolGizle && !bUzak && !bDisCekim && bRemy && KemikSagKol != INDEX_NONE) { PozNihai[KemikSagKol].SetScale3D(FVector(0.001)); }
   // uzak oyuncunun başı görünür
	for (int32 i = 0; i < N; ++i)
	{
		Mesh->YerelYaz(i, PozNihai[i]);
	}
	Mesh->YerelSifirla();
	if (++KareSayaci == 3 || KareSayaci == 40) { Mesh->MarkRenderStateDirty(); }   // poseable: ilk poz yazıldıktan sonra render durumu yenilenmezse çizilmiyordu

	if (KareSayaci % 120 == 5)
	{
		const int32 El = Mesh->GetBoneIndex(FName(TEXT("hand_r")));
		UE_LOG(LogMh, Log, TEXT("MhBeden: hiz %.0f loko %d ortu %d agirlik %.2f bone %d gozComp %s handR yerel %s"), Hiz, static_cast<int32>(LokoSimdi), static_cast<int32>(OrtuKlip), OrtuAgirlik, El, *GozComp.ToString(), El != INDEX_NONE ? *Comp[El].GetLocation().ToString() : TEXT("-"));
	}
	const float Yaw = bUzak ? P->GetBaseAimRotation().Yaw : P->GetControlRotation().Yaw;
	const FRotator Donus(0.0, Yaw - MeshYawOfset, 0.0);   // mesh +Y'ye bakar
	Mesh->SetWorldScale3D(FVector(OlcekMh));
	if (bUzak)
	{
		// başkasının gövdesi: ayaklar kapsülün tabanında, kamera kilidi yok
		Mesh->SetWorldLocationAndRotation(P->GetActorLocation() - FVector(0.0, 0.0, P->GetSimpleCollisionHalfHeight()), Donus);
		return;
	}
	if (!Kamera) { return; }
	const FTransform KT = Kamera->GetComponentTransform();
	const FVector KaymaDunya = KT.GetUnitAxis(EAxis::X) * Ofset.X + KT.GetUnitAxis(EAxis::Y) * Ofset.Y + FVector::UpVector * Ofset.Z;
	Mesh->SetWorldLocationAndRotation(Kamera->GetComponentLocation() - Donus.RotateVector(GozComp * OlcekMh) + KaymaDunya, Donus);

	// Remy: fener modeli sağ avucun içinde (torch klibi o tutuşu yapar). Işık (QuantumSpotLight) kamera hattına sabitlenir, model eli izler.
	if (bRemy && bGoster && KemikSagEl != INDEX_NONE && KemikSagOrta != INDEX_NONE)
	{
		if (!bFenerBaglandi)
		{
			bFenerBaglandi = true;
			for (UActorComponent* C : P->GetComponents())
			{
				if (UStaticMeshComponent* S = Cast<UStaticMeshComponent>(C)) { if (S->GetName().StartsWith(TEXT("QuantumFlashlight"))) { FenerMesh = S; } }
				else if (USpotLightComponent* L = Cast<USpotLightComponent>(C)) { if (L->GetName().StartsWith(TEXT("QuantumSpotLight"))) { FenerIsik = L; } }
			}
		}
		if (FenerMesh)
		{
			if (FenerGoreceDonus.Equals(FQuat::Identity) && FenerMesh->GetAttachParent()) { FenerGoreceDonus = FenerMesh->GetRelativeRotation().Quaternion(); }
			if (FenerMesh->GetAttachParent())
			{
				FenerMesh->SetWorldRotation(FenerMesh->GetAttachParent()->GetComponentQuat() * FenerGoreceDonus * FenerEk.Quaternion());
			}
			const FTransform MT = Mesh->GetComponentTransform();
			// yumruk merkezi: bilek + orta parmak eklemlerinin ortalaması (sap buradan geçer)
			FVector Merkez = Comp[KemikSagEl].GetLocation() + Comp[KemikSagOrta].GetLocation();
			int32 Say = 2;
			if (KemikSagOrta2 != INDEX_NONE) { Merkez += Comp[KemikSagOrta2].GetLocation(); ++Say; }
			if (KemikSagOrta3 != INDEX_NONE) { Merkez += Comp[KemikSagOrta3].GetLocation(); ++Say; }
			const FVector Avuc = MT.TransformPosition(Merkez / Say);
			const FVector Kayma = KT.GetUnitAxis(EAxis::X) * FenerOfset.X + KT.GetUnitAxis(EAxis::Y) * FenerOfset.Y + FVector::UpVector * FenerOfset.Z;
			FenerMesh->AddWorldOffset(Avuc + Kayma - FenerMesh->Bounds.Origin);
			// Işık fenerin çocuğu kalır (Blueprint dönüşünü her karede ona göre yazıyor); yalnız dünya konumu kamera hattındaki eski yerine sabitlenir.
			// 06.12: ışığın konumunu/yönünü artık UFenerPili yönetiyor (kameraya göre sabit ofset + yay kolu gecikmesi). Burada kameraya
			// eşitlemek gecikmeyi her karede eziyordu ve duvara yaklaşınca ışığı sağa taşıyordu. `mahzen.FenerEskiSistem 0` ile eski davranış.
			IConsoleVariable* CVarEskiMh = IConsoleManager::Get().FindConsoleVariable(TEXT("mahzen.FenerEskiSistem"));
			const bool bFenerPiliYonetiyor = CVarEskiMh && CVarEskiMh->GetInt() > 0;
			if (FenerIsik && FenerMesh->GetAttachParent() && !bFenerPiliYonetiyor)
			{
				FenerIsik->SetWorldLocation(FenerMesh->GetAttachParent()->GetComponentTransform().TransformPosition(FVector(30.0, 6.0, 8.0)));
				FenerIsik->SetWorldRotation(Kamera->GetComponentQuat());   // fener modeli eli izleyip döndüğünde ışık yine tam baktığın yöne gitsin
			}
		}
	}
}

static FAutoConsoleCommandWithWorldAndArgs GMhKol(TEXT("mahzen.mh.kol"),
	TEXT("mahzen.mh.kol <pitch> <yaw> <roll>: Remy sag kolunun omuzda ek donusu (derece, bilesen uzayi)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
	{
		APawn* P = W ? UGameplayStatics::GetPlayerPawn(W, 0) : nullptr;
		if (UMhBeden* B = UMhBeden::Bul(P))
		{
			if (A.Num() > 2) { B->KolEk = FRotator(FCString::Atof(*A[0]), FCString::Atof(*A[1]), FCString::Atof(*A[2])); }
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GMhFenerRot(TEXT("mahzen.mh.fenerrot"),
	TEXT("mahzen.mh.fenerrot <pitch> <yaw> <roll>: fener modelinin eldeki ek donusu (derece)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
	{
		APawn* P = W ? UGameplayStatics::GetPlayerPawn(W, 0) : nullptr;
		if (UMhBeden* B = UMhBeden::Bul(P))
		{
			if (A.Num() > 2) { B->FenerEk = FRotator(FCString::Atof(*A[0]), FCString::Atof(*A[1]), FCString::Atof(*A[2])); }
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GMhFenerOfset(TEXT("mahzen.mh.fenerofset"),
	TEXT("mahzen.mh.fenerofset <ileri> <sag> <yukari>: fener modelinin avuca gore kaymasi (cm, kamera uzayi)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
	{
		APawn* P = W ? UGameplayStatics::GetPlayerPawn(W, 0) : nullptr;
		if (UMhBeden* B = UMhBeden::Bul(P))
		{
			if (A.Num() > 2) { B->FenerOfset = FVector(FCString::Atof(*A[0]), FCString::Atof(*A[1]), FCString::Atof(*A[2])); }
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GMhOfset(TEXT("mahzen.mh.ofset"),
	TEXT("mahzen.mh.ofset <ileri> <sag> <yukari>: govde kaydirmasi (cm, kamera uzayi)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
	{
		APawn* P = W ? UGameplayStatics::GetPlayerPawn(W, 0) : nullptr;
		if (UMhBeden* B = UMhBeden::Bul(P))
		{
			if (A.Num() > 2) { B->Ofset = FVector(FCString::Atof(*A[0]), FCString::Atof(*A[1]), FCString::Atof(*A[2])); }
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GMhGoster(TEXT("mahzen.mh.goster"),
	TEXT("mahzen.mh.goster <0|1>: tam govde MetaHuman'i ac/kapat."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
	{
		APawn* P = W ? UGameplayStatics::GetPlayerPawn(W, 0) : nullptr;
		if (UMhBeden* B = UMhBeden::Bul(P))
		{
			if (A.Num() > 0) { B->bGorunur = FCString::Atoi(*A[0]) != 0; }
		}
	}));
