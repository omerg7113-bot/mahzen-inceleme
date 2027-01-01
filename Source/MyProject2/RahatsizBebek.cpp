#include "RahatsizBebek.h"

#include "EtkilesimSunucu.h"
#include "FenerPili.h"

#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Math/RotationMatrix.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "Net/UnrealNetwork.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/OutputDeviceNull.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "Sound/SoundBase.h"
#include "UObject/UnrealType.h"
#include "CollisionQueryParams.h"

// =====================================================================================================================
//  AFenerObjesi
// =====================================================================================================================

AFenerObjesi::AFenerObjesi()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);
	SetNetUpdateFrequency(30.0f);
	bAlwaysRelevant = true;

	Kure = CreateDefaultSubobject<USphereComponent>(TEXT("Kure"));
	Kure->InitSphereRadius(7.0f);
	Kure->SetCollisionProfileName(TEXT("PhysicsActor"));
	// Yapıcıda (CDO) SetSimulatePhysics/SetMassOverrideInKg çağırma: GEngine yokken fizik materyali sorgulanıp cook'u hatayla bitiriyordu.
	Kure->BodyInstance.bSimulatePhysics = true;
	Kure->SetCanEverAffectNavigation(false);
	Kure->BodyInstance.bOverrideMass = true;
	Kure->BodyInstance.SetMassOverride(0.4f, true);
	RootComponent = Kure;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Kure);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCanEverAffectNavigation(false);

	Led = CreateDefaultSubobject<UPointLightComponent>(TEXT("Led"));
	Led->SetupAttachment(Kure);
	Led->SetIntensity(0.7f);
	Led->SetAttenuationRadius(200.0f);
	Led->SetLightColor(FLinearColor(0.55f, 0.9f, 1.0f));
	Led->SetCastShadows(false);

	Tags.Add(TEXT("FenerObjesi"));
}

void AFenerObjesi::NavmeshOturt()
{
	bYerlesti = true;
	UNavigationSystemV1* Nav = UNavigationSystemV1::GetCurrent(GetWorld());
	FNavLocation NL;
	if (Nav && Nav->ProjectPointToNavigation(GetActorLocation(), NL, FVector(250.0f, 250.0f, 300.0f)))
	{
		Kure->SetSimulatePhysics(false);
		SetActorLocation(NL.Location + FVector(0.0f, 0.0f, 2.0f));
		return;
	}
	// navmesh dis: sahibin yakinindaki erisilebilir bir noktaya koy
	if (Nav && Magdur.IsValid() && Nav->GetRandomReachablePointInRadius(Magdur->GetActorLocation(), 250.0f, NL))
	{
		Kure->SetSimulatePhysics(false);
		SetActorLocation(NL.Location + FVector(0.0f, 0.0f, 2.0f));
	}
}

void AFenerObjesi::TutAyarla(bool bTut)
{
	bTutuluyor = bTut;
	Kure->SetSimulatePhysics(!bTut);
	if (!bTut) { Yas = 0.0f; DurguSn = 0.0f; bYerlesti = false; }
}

void AFenerObjesi::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Fener dunyadan dusup (KillZ) ya da baska bir sebeple yok edilirse sahibi feneri sonsuza dek kaybetmesin.
	if (EndPlayReason == EEndPlayReason::Destroyed && !bTeslimEdildi && HasAuthority())
	{
		bTeslimEdildi = true;
		if (APawn* P = Magdur.Get())
		{
			if (UFenerPili* F = P->FindComponentByClass<UFenerPili>()) { F->FenerGeriVer(); }
		}
	}
	Super::EndPlay(EndPlayReason);
}

void AFenerObjesi::Teslim()
{
	bTeslimEdildi = true;
	if (APawn* P = Magdur.Get())
	{
		if (UFenerPili* F = P->FindComponentByClass<UFenerPili>())
		{
			F->FenerGeriVer();
		}
	}
	Destroy();
}

void AFenerObjesi::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	LedFaz += DeltaTime;
	if (Led)
	{
		Led->SetIntensity(0.6f);   // sabit parlama (yanip sonme yok)
	}
	// Bebegin elindeki fener YANAR: oyuncunun el fenerinin degerlerinden kopyalanan bir spot isik, oyuncuya dogru bakar.
	// Firlatilinca yere dustugu an soner. Bilesen calisma aninda olusturulur (header degismez, Live Coding uyumlu);
	// yalniz sunucuda/tek oyunculuda kurulur (uzak istemciler yalniz Led parlamasini gorur).
	if (HasAuthority())
	{
		USpotLightComponent* Spot = FindComponentByClass<USpotLightComponent>();
		if (!Spot && GetWorld())
		{
			Spot = NewObject<USpotLightComponent>(this, TEXT("BebekFeneriIsik"));
			Spot->SetupAttachment(Kure);
			Spot->RegisterComponent();
			float Siddet = 4000.0f, Menzil = 1500.0f, Ic = 20.0f, Dis = 50.0f, Sic = 6500.0f; bool bSic = true; FLinearColor Renk = FLinearColor::White;
			for (APawn* P : UEtkilesimSunucu::YasayanOyuncular(this))
			{
				UFenerPili* F = P ? P->FindComponentByClass<UFenerPili>() : nullptr;
				const USpotLightComponent* O = F ? F->FenerBileseni() : nullptr;
				if (O && O->Intensity > 500.0f)
				{
					Siddet = O->Intensity; Menzil = O->AttenuationRadius; Ic = O->InnerConeAngle; Dis = O->OuterConeAngle;
					Renk = O->GetLightColor(); bSic = O->bUseTemperature; Sic = O->Temperature;
					break;
				}
			}
			Spot->SetIntensity(Siddet * 0.6f);
			Spot->SetAttenuationRadius(FMath::Min(Menzil, 1400.0f));
			Spot->SetInnerConeAngle(Ic);
			Spot->SetOuterConeAngle(FMath::Max(Dis, Ic));
			Spot->SetLightColor(Renk);
			Spot->SetUseTemperature(bSic); Spot->SetTemperature(Sic);
			Spot->SetUseInverseSquaredFalloff(true);
			Spot->SetCastShadows(true);
			if (Mesh) { Mesh->SetCastShadow(false); }              // fener govdesi kendi isigini golgelemesin
		}
		if (Spot && Spot->IsVisible())
		{
			if (bTutuluyor)
			{
				// elde: en yakin oyuncunun gozune dogru parlar
				FVector Hedef = Spot->GetComponentLocation() + Spot->GetForwardVector(); float En = TNumericLimits<float>::Max();
				for (APawn* P : UEtkilesimSunucu::YasayanOyuncular(this))
				{
					if (!P) continue;
					const float D = FVector::DistSquared(P->GetPawnViewLocation(), Spot->GetComponentLocation());
					if (D < En) { En = D; Hedef = P->GetPawnViewLocation(); }
				}
				Spot->SetWorldRotation((Hedef - Spot->GetComponentLocation()).Rotation());
			}
			else if (Yas > 0.15f)
			{
				// firlatildi: yere (herhangi bir zemine) degdigi an sonsun
				FHitResult Vur; FCollisionQueryParams Q(SCENE_QUERY_STAT(FenerYereDegdi), false, this);
				const FVector B = GetActorLocation();
				if (bYerlesti || GetWorld()->LineTraceSingleByChannel(Vur, B, B - FVector(0.0f, 0.0f, 9.0f), ECC_WorldStatic, Q))
				{
					Spot->SetVisibility(false);
					if (Led) { Led->SetVisibility(false); }
				}
			}
		}
	}

	if (!HasAuthority() || bTutuluyor) return;

	Yas += DeltaTime;
	// zeminin cok altina dustuyse (bosluk) bekleme: sahibine hemen geri ver
	if (GetActorLocation().Z < -3000.0f) { Teslim(); return; }
	if (!bYerlesti)
	{
		if (Yas > 0.8f && Kure->GetPhysicsLinearVelocity().SizeSquared() < 25.0f) { DurguSn += DeltaTime; }
		else { DurguSn = 0.0f; }
		if (DurguSn > 1.2f || Yas > 8.0f) { NavmeshOturt(); }
	}

	// herhangi bir oyuncu yaklasirsa sahibinin feneri geri verilir (firlatildiktan en az 3 sn sonra: elde dogdugu anda geri verilmesin)
	for (APawn* P : UEtkilesimSunucu::YasayanOyuncular(this))
	{
		if (Yas < 3.0f) { break; }
		if (P && FVector::Dist(P->GetActorLocation(), GetActorLocation()) < AlmaMesafesi + 60.0f)
		{
			if (FVector::Dist(P->GetPawnViewLocation(), GetActorLocation()) < AlmaMesafesi + 70.0f || FVector::Dist(P->GetActorLocation(), GetActorLocation()) < AlmaMesafesi)
			{
				Teslim();
				return;
			}
		}
	}
	if (Yas > ZamanAsimiSn) { Teslim(); }
}

// =====================================================================================================================
//  ARahatsizBebek
// =====================================================================================================================

ARahatsizBebek::ARahatsizBebek()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);
	SetNetUpdateFrequency(40.0f);
	bAlwaysRelevant = true;

	Kok = CreateDefaultSubobject<USceneComponent>(TEXT("Kok"));
	RootComponent = Kok;
	Kok->SetMobility(EComponentMobility::Movable);

	Govde = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Govde"));
	Govde->SetupAttachment(Kok);
	Govde->SetMobility(EComponentMobility::Movable);
	Govde->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Govde->SetCollisionProfileName(TEXT("NoCollision"));
	Govde->SetCanEverAffectNavigation(false);

	Beden = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Beden"));
	Beden->SetupAttachment(Kok);
	Beden->SetMobility(EComponentMobility::Movable);
	Beden->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Beden->SetCollisionProfileName(TEXT("NoCollision"));
	Beden->SetCanEverAffectNavigation(false);
	Beden->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));                       // mesh ileri +Y -> aktor ileri +X
	Beden->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;   // sunucuda da poz (el konumu icin)
	Beden->SetAnimationMode(EAnimationMode::AnimationSingleNode);
}

void ARahatsizBebek::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ARahatsizBebek, AnimId);
	DOREPLIFETIME(ARahatsizBebek, AnimSayac);
}

void ARahatsizBebek::OnRep_Anim() { AnimUygula(); }

void ARahatsizBebek::AnimOyna(uint8 Id)
{
	if (!HasAuthority()) return;
	AnimId = Id;
	AnimSayac = static_cast<uint8>(AnimSayac + 1);
	AnimUygula();                                       // sunucuda OnRep cagrilmaz
}

/** Sicrama suresi (sn): kisa = ani. Sicra klibi bu surede oynar (hiz = 0.5 / sure). Header'a UPROPERTY eklememek icin burada sabit (Live Coding uyumlu). */
static constexpr float SicramaSuresiSn = 0.22f;
static constexpr float TutSuresiSn = 3.0f;      // tutunma fazi suresi: elini uzatip feneri almasi izlensin (Tut klibi bu sureye gore oynar)
static constexpr float TemasAnSn = 1.2f;        // eller feneri tuttugu an: oyuncunun feneri soner, fener bebegin eline gecer
static constexpr float CekisAnSn = 2.0f;        // sert cekis ani
static constexpr float YuzSagaCm = 0.0f;        // yuz kameranin bakis ekseninde (tam ortada)
static FRotator GBakisKilidi = FRotator::ZeroRotator;   // sicrayista kilitlenen bakis yonu: kamera yuze donse de bebek kaymaz

void ARahatsizBebek::AnimUygula()
{
	if (!Beden || !Beden->GetSkeletalMeshAsset()) return;
	UAnimSequence* Seq = nullptr; bool bDongu = true; float Hiz = 1.0f;
	switch (AnimId)
	{
	case ANIM_YURU: Seq = AnimYuru; break;
	case ANIM_KOS: Seq = AnimKos; Hiz = 1.2f; break;
	case ANIM_FIRLAT: Seq = AnimFirlat; bDongu = false; break;
	case ANIM_VUR: Seq = AnimVur; Hiz = 1.8f; break;
	// Koreografi klipleri (bos ise eski klibe duser; hizlar 1.0: sureler koddaki faz surelerine gore kurulu)
	case ANIM_HAZIRLA: Seq = AnimHazirla ? AnimHazirla.Get() : AnimBekle.Get(); bDongu = false; if (AnimHazirla) { Hiz = 0.3f / FMath::Max(ZiplaHazirlikSn, 0.05f); } break;   // cömelme kisa surede biter
	case ANIM_SICRA: Seq = AnimSicra ? AnimSicra.Get() : AnimKos.Get(); bDongu = (AnimSicra == nullptr); if (AnimSicra) { Hiz = 0.5f / FMath::Max(SicramaSuresiSn, 0.05f); } break;
	case ANIM_TUT: Seq = AnimTut ? AnimTut.Get() : AnimVur.Get(); bDongu = (AnimTut == nullptr); Hiz = AnimTut ? (AnimTut->GetPlayLength() / TutSuresiSn) : 1.8f; break;
	case ANIM_GERI: Seq = AnimGeri ? AnimGeri.Get() : AnimKos.Get(); bDongu = (AnimGeri == nullptr); break;
	default: Seq = AnimBekle; break;
	}
	if (!Seq) return;
	Beden->PlayAnimation(Seq, bDongu);
	Beden->SetPlayRate(Hiz);
}

FVector ARahatsizBebek::ElKonumu() const
{
	if (Beden && Beden->GetSkeletalMeshAsset() && Beden->DoesSocketExist(ElKemigi))
	{
		FVector Yon = FVector::ZeroVector;
		if (Beden->DoesSocketExist(DirsekKemigi)) { Yon = (Beden->GetSocketLocation(ElKemigi) - Beden->GetSocketLocation(DirsekKemigi)).GetSafeNormal(); }
		return Beden->GetSocketLocation(ElKemigi) + Yon * FenerPalmCm + GetActorRotation().RotateVector(ElOfseti);
	}
	return GetActorLocation() + FVector(0, 0, 30.0f);
}

FVector ARahatsizBebek::BasKonumu() const
{
	if (Beden && Beden->GetSkeletalMeshAsset() && Beden->DoesSocketExist(YuzKemigi))
	{
		return Beden->GetSocketLocation(YuzKemigi) + GetActorUpVector() * YuzMerkezYukariCm;
	}
	return GetActorLocation() + FVector(0, 0, 40.0f);
}

void ARahatsizBebek::FeneriElAyarla(float DT)
{
	AFenerObjesi* Obj = TutulanFener.Get();
	if (!Obj) return;
	if (!Beden || !Beden->GetSkeletalMeshAsset() || !Beden->DoesSocketExist(ElKemigi)) { Obj->SetActorLocation(ElKonumu()); return; }
	const FVector Sag = Beden->GetSocketLocation(ElKemigi);
	const FVector Sol = Beden->DoesSocketExist(ElKemigiSol) ? Beden->GetSocketLocation(ElKemigiSol) : Sag;
	const FVector Dirsek = Beden->DoesSocketExist(DirsekKemigi) ? Beden->GetSocketLocation(DirsekKemigi) : (Sag - FVector(0, 0, 10.0f));

	// iki elle tutus: yalniz cekisme fazinda (cekisten sonra feneri tek elde, gogsunde tutar)
	const bool bCekisme = (Durum == EBebekDurum::Zipla && ZiplaFaz == 2 && ZiplaT < CekisAnSn + 0.05f);
	IkiElAgirlik = FMath::FInterpTo(IkiElAgirlik, bCekisme ? 1.0f : 0.0f, DT, 14.0f);

	const FVector Yon = (Sag - Dirsek).GetSafeNormal();
	const FVector Yan = FVector::CrossProduct(Yon, FVector::UpVector).GetSafeNormal();
	const float A = FMath::DegreesToRadians(FenerElAcisi);
	const FVector EksenTek = (Yon * FMath::Cos(A) + Yan * FMath::Sin(A)).GetSafeNormal();
	const FVector KonumTek = Sag + Yon * FenerPalmCm + GetActorRotation().RotateVector(ElOfseti);
	FVector EksenIki = (Sol - Sag).GetSafeNormal();
	if (EksenIki.IsNearlyZero()) { EksenIki = EksenTek; }
	const FVector KonumIki = (Sag + Sol) * 0.5f;

	const FVector Konum = FMath::Lerp(KonumTek, KonumIki, IkiElAgirlik);
	FVector Eksen = FMath::Lerp(EksenTek, EksenIki, IkiElAgirlik).GetSafeNormal();
	if (Eksen.IsNearlyZero()) { Eksen = EksenTek; }

	FVector Uzun(1, 0, 0);                                  // fener mesh'inin uzun ekseni (sinirlara gore)
	if (FenerMesh)
	{
		const FVector E = FenerMesh->GetBounds().BoxExtent;
		if (E.Y >= E.X && E.Y >= E.Z) { Uzun = FVector(0, 1, 0); }
		else if (E.Z >= E.X && E.Z >= E.Y) { Uzun = FVector(0, 0, 1); }
	}
	Obj->SetActorLocationAndRotation(Konum, FQuat::FindBetweenNormals(Uzun, Eksen));
}

void ARahatsizBebek::HareketAnimiGuncelle(float DT)
{
	const float Hiz = (DT > KINDA_SMALL_NUMBER) ? FVector::Dist2D(GetActorLocation(), SonKonum) / DT : 0.0f;
	SonKonum = GetActorLocation();
	HareketHizi = FMath::FInterpTo(HareketHizi, Hiz, DT, 8.0f);
	const uint8 Hedef = (HareketHizi > 380.0f) ? ANIM_KOS : ((HareketHizi > 40.0f) ? ANIM_YURU : ANIM_BEKLE);
	if (Hedef != AnimId) { AnimOyna(Hedef); }
}

void ARahatsizBebek::BeginPlay()
{
	Super::BeginPlay();
	AnimUygula();
	if (!HasAuthority()) return;
	{
		const FVector Nv = NavmeshNokta(GetActorLocation() + FVector(0, 0, NavZOfseti), 300.0f);
		SetActorLocation(FVector(Nv.X, Nv.Y, Nv.Z - NavZOfseti));
	}
	ZeminZ = GetActorLocation().Z;
	Durum = EBebekDurum::Bekle;
	DurumKalan = FMath::Max(1.0f, BaslangicBeklemeSn);
}

// ---- yardimcilar ----------------------------------------------------------------------------------------------------

void ARahatsizBebek::OyuncularGuncelle()
{
	Oyuncular.Reset();
	for (APawn* P : UEtkilesimSunucu::YasayanOyuncular(this)) { Oyuncular.Add(P); }
}

APawn* ARahatsizBebek::EnYakinOyuncu(float& OutMesafe) const
{
	APawn* En = nullptr; OutMesafe = TNumericLimits<float>::Max();
	for (const TWeakObjectPtr<APawn>& W : Oyuncular)
	{
		APawn* P = W.Get(); if (!P) continue;
		const float D = FVector::Dist(P->GetActorLocation(), GetActorLocation());
		if (D < OutMesafe) { OutMesafe = D; En = P; }
	}
	return En;
}

void ARahatsizBebek::GorulmeGuncelle()
{
	bGoruluyor = false;
	UWorld* W = GetWorld();
	const FVector Hedef = GetActorLocation() + FVector(0, 0, 30.0f);
	for (const TWeakObjectPtr<APawn>& Wp : Oyuncular)
	{
		APawn* P = Wp.Get(); if (!P) continue;
		const FVector Kam = P->GetPawnViewLocation();
		const float D = FVector::Dist(Kam, Hedef);
		if (D > 4000.0f) continue;
		FRotator Don = P->GetViewRotation();
		if (AController* C = P->GetController()) { Don = C->GetControlRotation(); }
		const float Nokta = FVector::DotProduct(Don.Vector(), (Hedef - Kam).GetSafeNormal());
		if (Nokta < GorusEsigi) continue;
		FHitResult Vur;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(BebekGorus), false, this);
		Q.AddIgnoredActor(P);
		const bool bEngel = W->LineTraceSingleByChannel(Vur, Kam, Hedef, ECC_Visibility, Q);
		if (!bEngel)
		{
			bGoruluyor = true;
			if (bFenerCalabilir && !bGorulduBirKez && D < 1800.0f && Zaman >= BaslangicBeklemeSn) { bGorulduBirKez = true; PusuMerkezi = GetActorLocation(); GorulmeZamani = Zaman; }
			return;
		}
	}
}

FVector ARahatsizBebek::NavmeshNokta(const FVector& Konum, float Ar) const
{
	UNavigationSystemV1* Nav = UNavigationSystemV1::GetCurrent(GetWorld());
	FNavLocation NL;
	if (Nav && Nav->ProjectPointToNavigation(Konum, NL, FVector(Ar, Ar, 300.0f))) { return NL.Location; }
	return Konum;
}

bool ARahatsizBebek::YolKur(const FVector& Hedef)
{
	UNavigationSystemV1* Nav = UNavigationSystemV1::GetCurrent(GetWorld());
	if (!Nav) return false;
	const FVector Bas = NavmeshNokta(FVector(GetActorLocation().X, GetActorLocation().Y, ZeminZ + NavZOfseti), 300.0f);   // navmesh disinda kalsa da yol kurulabilsin
	UNavigationPath* P = Nav->FindPathToLocationSynchronously(GetWorld(), Bas, Hedef, this);
	if (!P || !P->IsValid() || P->IsPartial() || P->PathPoints.Num() < 2) { Yol.Reset(); return false; }
	Yol = P->PathPoints; YolIdx = 1; SonHedef = Hedef; YolYenile = 0.8f;
	return true;
}

bool ARahatsizBebek::Ilerle(float DT, float Hiz)
{
	if (!Yol.IsValidIndex(YolIdx)) return true;
	const FVector Kon = GetActorLocation();
	const FVector P = Yol[YolIdx];
	FVector Fark = FVector(P.X - Kon.X, P.Y - Kon.Y, 0.0f);
	const float Kalan = Fark.Size();
	const float Adim = Hiz * DT;
	FVector Yeni;
	if (Kalan <= Adim) { Yeni = FVector(P.X, P.Y, P.Z); ++YolIdx; }
	else { const FVector Dir = Fark / Kalan; Yeni = FVector(Kon.X + Dir.X * Adim, Kon.Y + Dir.Y * Adim, ZeminZ); }
	ZeminZ = FMath::FInterpTo(ZeminZ, P.Z - NavZOfseti, DT, 12.0f);
	const float OncekiFaz = HopFaz;
	HopFaz += DT * Hiz / 70.0f;
	const float Hop = FMath::Abs(FMath::Sin(HopFaz * PI)) * ZiplamaYuksekligi;
	Yeni.Z = ZeminZ + Hop;
	SetActorLocation(Yeni);
	if (Kalan > 1.0f)
	{
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Fark.Y, Fark.X));
		FRotator R = GetActorRotation(); R.Yaw = FMath::FixedTurn(R.Yaw, Yaw, 540.0f * DT); SetActorRotation(R);
	}
	if (SesAdim && FMath::FloorToInt(OncekiFaz) != FMath::FloorToInt(HopFaz)) { MulticastSes(SesAdim, Yeni); }
	return !Yol.IsValidIndex(YolIdx);
}

void ARahatsizBebek::YuzuDon(const FVector& Hedef, float DT, float Hiz)
{
	const FVector Fark = Hedef - GetActorLocation();
	const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Fark.Y, Fark.X));
	FRotator R = GetActorRotation(); R.Yaw = FMath::FixedTurn(R.Yaw, Yaw, Hiz * DT); SetActorRotation(R);
}

UFenerPili* ARahatsizBebek::FeneriBul(const APawn* P) const
{
	return P ? P->FindComponentByClass<UFenerPili>() : nullptr;
}

APawn* ARahatsizBebek::FenerKurbaniSec() const
{
	APawn* En = nullptr; float EnD = 1800.0f;
	for (const TWeakObjectPtr<APawn>& W : Oyuncular)
	{
		APawn* P = W.Get(); if (!P) continue;
		UFenerPili* F = FeneriBul(P);
		if (!F || F->bFenerCalindi || !F->FenerAcikMi()) continue;
		const float D = FVector::Dist(P->GetActorLocation(), GetActorLocation());
		if (D < EnD) { EnD = D; En = P; }
	}
	return En;
}

bool ARahatsizBebek::RastgeleKacisNoktasi(FVector& Out) const
{
	UNavigationSystemV1* Nav = UNavigationSystemV1::GetCurrent(GetWorld());
	if (!Nav) return false;
	float EnUzak = -1.0f; bool bBulundu = false;
	for (int32 i = 0; i < 10; ++i)
	{
		FNavLocation NL;
		if (!Nav->GetRandomReachablePointInRadius(GetActorLocation(), 1400.0f, NL)) continue;
		float Min = TNumericLimits<float>::Max();
		for (const TWeakObjectPtr<APawn>& W : Oyuncular) { if (APawn* P = W.Get()) { Min = FMath::Min(Min, FVector::Dist(P->GetActorLocation(), NL.Location)); } }
		if (Min > EnUzak) { EnUzak = Min; Out = NL.Location; bBulundu = true; }
	}
	return bBulundu;
}

AActor* ARahatsizBebek::DevrilirBul() const
{
	float D0; APawn* Yakin = EnYakinOyuncu(D0); if (!Yakin) return nullptr;
	TArray<TPair<float, AActor*>> Adaylar;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* A = *It;
		if (!A->ActorHasTag(TEXT("Devrilir"))) continue;
		UPrimitiveComponent* Pr = Cast<UPrimitiveComponent>(A->GetRootComponent());
		if (!Pr || !Pr->IsSimulatingPhysics()) continue;
		const float D = FVector::Dist(A->GetActorLocation(), Yakin->GetActorLocation());
		if (D > DevirMenzili || D < 150.0f) continue;
		Adaylar.Add(TPair<float, AActor*>(D, A));
	}
	if (Adaylar.Num() == 0) return nullptr;
	Adaylar.Sort([](const TPair<float, AActor*>& A, const TPair<float, AActor*>& B) { return A.Key < B.Key; });
	return Adaylar[FMath::RandRange(0, FMath::Min(Adaylar.Num(), 4) - 1)].Value;
}

AActor* ARahatsizBebek::KapiBul() const
{
	float D0; APawn* Yakin = EnYakinOyuncu(D0); if (!Yakin) return nullptr;
	TArray<AActor*> Adaylar;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* A = *It;
		if (!A->GetClass()->GetName().StartsWith(TEXT("bp_kap"))) continue;
		FBoolProperty* Acik = FindFProperty<FBoolProperty>(A->GetClass(), TEXT("bAcik"));
		FBoolProperty* Muhur = FindFProperty<FBoolProperty>(A->GetClass(), TEXT("bMuhurlenmis"));
		if (!Acik || !Acik->GetPropertyValue_InContainer(A)) continue;
		if (Muhur && Muhur->GetPropertyValue_InContainer(A)) continue;
		bool bYakinOyuncu = false;
		for (const TWeakObjectPtr<APawn>& W : Oyuncular) { if (APawn* P = W.Get()) { if (FVector::Dist(P->GetActorLocation(), A->GetActorLocation()) < 130.0f) bYakinOyuncu = true; } }
		if (bYakinOyuncu) continue;                               // kapi agzindaki oyuncuyu kilitleme
		const float D = FVector::Dist(A->GetActorLocation(), Yakin->GetActorLocation());
		if (D < 900.0f && D > 150.0f) Adaylar.Add(A);
	}
	return Adaylar.Num() ? Adaylar[FMath::RandRange(0, Adaylar.Num() - 1)] : nullptr;
}

// ---- ag ----------------------------------------------------------------------------------------------------------------

void ARahatsizBebek::MulticastSes_Implementation(USoundBase* Ses, FVector Konum)
{
	if (Ses) { UGameplayStatics::PlaySoundAtLocation(this, Ses, Konum); }
}

void ARahatsizBebek::MulticastKapiKapat_Implementation(AActor* Kapi)
{
	if (!Kapi) return;
	FBoolProperty* Muhur = FindFProperty<FBoolProperty>(Kapi->GetClass(), TEXT("bMuhurlenmis"));
	if (Muhur && Muhur->GetPropertyValue_InContainer(Kapi)) return;
	FOutputDeviceNull Cikti;
	Kapi->CallFunctionByNameWithArguments(TEXT("SertceKapat"), Cikti, nullptr, true);
}

// ---- durum makinesi ----------------------------------------------------------------------------------------------------

void ARahatsizBebek::DurumDegistir(EBebekDurum Yeni, float SureSn)
{
	Durum = Yeni; DurumKalan = SureSn; Yol.Reset(); YolIdx = 0; YolYenile = 0.0f;
	switch (Yeni)
	{
	case EBebekDurum::Zipla:
		Kurban = FenerKurbaniSec();
		if (!Kurban.IsValid()) { Durum = EBebekDurum::Bekle; DurumKalan = 4.0f; return; }
		ZiplaFaz = 0; ZiplaT = 0.0f; IkiElAgirlik = 0.0f;
		AnimOyna(ANIM_HAZIRLA);
		MulticastSes(SesZipla, GetActorLocation());
		break;
	case EBebekDurum::Kacis:
		if (!RastgeleKacisNoktasi(KacisHedefi)) { Durum = EBebekDurum::Bekle; DurumKalan = 4.0f; }
		break;
	case EBebekDurum::Devir:
		HedefEsya = DevrilirBul();
		if (!HedefEsya.IsValid()) { Durum = EBebekDurum::Bekle; DurumKalan = 3.0f; }
		break;
	case EBebekDurum::Kapi:
		HedefEsya = KapiBul();
		if (!HedefEsya.IsValid()) { Durum = EBebekDurum::Bekle; DurumKalan = 3.0f; }
		break;
	default: break;
	}
}

void ARahatsizBebek::SonrakiDurumSec()
{
	float Mesafe; APawn* Yakin = EnYakinOyuncu(Mesafe);
	const bool bFenerFirsati = bFenerCalabilir && Zaman > BaslangicBeklemeSn && (Zaman - SonFenerZamani) > FenerCalmaAraligiSn && FenerKurbaniSec() != nullptr;
	const bool bDevirFirsati = bDevirebilir && DevrilirBul() != nullptr;
	const bool bKapiFirsati = false;   // 07.12: bebek artik oyuncunun uzerine/onune kapi kapatmaz (kullanici istegi)
	const bool bKaybolFirsati = bKaybolabilir && !bGoruluyor && Yakin && Mesafe > 800.0f;

	struct FAgirlik { EBebekDurum D; float A; };
	TArray<FAgirlik> L;
	L.Add({ EBebekDurum::Bekle, 7.0f });   // 07.12: daha sakin (kullanici: bebek asiri aktif)
	L.Add({ EBebekDurum::Bak, 3.0f });
	L.Add({ EBebekDurum::Takip, Yakin ? 2.0f : 0.0f });
	L.Add({ EBebekDurum::Zipla, 0.0f });                                   // saldiri yalniz "bir kez gor, uzaklas, geriye don" duzeniyle baslar
	L.Add({ EBebekDurum::Devir, bDevirFirsati ? 1.0f : 0.0f });
	L.Add({ EBebekDurum::Kapi, bKapiFirsati ? 3.2f : 0.0f });
	L.Add({ EBebekDurum::Kaybol, bKaybolFirsati ? 1.2f : 0.0f });
	float Toplam = 0.0f; for (const FAgirlik& A : L) Toplam += A.A;
	float R = FMath::FRandRange(0.0f, Toplam);
	EBebekDurum Secilen = EBebekDurum::Bekle;
	for (const FAgirlik& A : L) { if (R <= A.A) { Secilen = A.D; break; } R -= A.A; }

	switch (Secilen)
	{
	case EBebekDurum::Bekle: DurumDegistir(Secilen, FMath::FRandRange(12.0f, 28.0f)); break;
	case EBebekDurum::Bak:   DurumDegistir(Secilen, FMath::FRandRange(6.0f, 12.0f)); break;
	case EBebekDurum::Takip: DurumDegistir(Secilen, FMath::FRandRange(8.0f, 16.0f)); break;
	case EBebekDurum::Zipla: bSaldiriKasti = true; DurumDegistir(EBebekDurum::Takip, 45.0f); break;   // once pusu, gorulunce saldirir
	case EBebekDurum::Devir: DurumDegistir(Secilen, 25.0f); break;
	case EBebekDurum::Kapi:  DurumDegistir(Secilen, 25.0f); break;
	case EBebekDurum::Kaybol: DurumDegistir(Secilen, 1.0f); break;
	default: break;
	}
}

void ARahatsizBebek::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld* W = GetWorld();
	if (!W || !W->IsGameWorld() || !HasAuthority()) return;
	Zaman = W->GetTimeSeconds();

	OyuncuKalan -= DeltaTime;
	if (OyuncuKalan <= 0.0f) { OyuncuKalan = 0.25f; OyuncularGuncelle(); }
	if (Oyuncular.Num() == 0) return;
	GorulmeKalan -= DeltaTime;
	if (GorulmeKalan <= 0.0f) { GorulmeKalan = 0.12f; GorulmeGuncelle(); }
	DurumKalan -= DeltaTime;
	YolYenile -= DeltaTime;
	if (Durum != EBebekDurum::Zipla && Durum != EBebekDurum::Kaybol && FenerFirsatiniDene(DeltaTime)) return;   // pusu tetigi her durumda

	switch (Durum)
	{
	case EBebekDurum::Bekle: BekleTick(DeltaTime); break;
	case EBebekDurum::Bak: BakTick(DeltaTime); break;
	case EBebekDurum::Takip: TakipTick(DeltaTime); break;
	case EBebekDurum::Zipla: ZiplaTick(DeltaTime); break;
	case EBebekDurum::Kacis: KacisTick(DeltaTime); break;
	case EBebekDurum::Devir: DevirTick(DeltaTime); break;
	case EBebekDurum::Kapi: KapiTick(DeltaTime); break;
	case EBebekDurum::Kaybol: KaybolTick(); break;
	}
	if (Durum != EBebekDurum::Zipla) { HareketAnimiGuncelle(DeltaTime); }
}

bool ARahatsizBebek::FenerFirsatiniDene(float DT)
{
	// Korku duzeni: oyuncu bebegi BIR KEZ gorur. Sonra odadan cikip uzaklasir; DONUP geriye baktigi ilk an bebek karsisinda
	// belirir (gorus alaninda) ve ustune atlayip feneri kapar. Bebege tekrar bakmak gerekmez.
	if (!bFenerCalabilir || Zaman < FMath::Max(BaslangicBeklemeSn, 90.0f) || (Zaman - SonFenerZamani) < FMath::Max(FenerCalmaAraligiSn, 150.0f)) return false;
	APawn* K = FenerKurbaniSec();
	if (!K) { return false; }
	if (!bGorulduBirKez)
	{
		// Oyuncu bebegi gormese de zaman gecince pusu kurulur: oyuncunun SU ANKI yeri merkez olur; 600 cm uzaklasip geriye donunce bebek gelir.
		const float Referans = FMath::Max(SonFenerZamani, BaslangicBeklemeSn);
		if (Zaman - Referans > FMath::Max(OtomatikPusuSn, 80.0f)) { bGorulduBirKez = true; PusuMerkezi = K->GetActorLocation(); GorulmeZamani = Zaman; }
		return false;
	}
	if (Zaman - GorulmeZamani > PusuZamanAsimiSn) { bGorulduBirKez = false; return false; }

	const FVector Kon = K->GetActorLocation();
	if (FVector::Dist2D(Kon, PusuMerkezi) < OdadanCikmaMesafesi) return false;              // henuz ayni odada/yakininda
	if (Durum != EBebekDurum::Takip) { DurumDegistir(EBebekDurum::Takip, 45.0f); }          // sessizce pesinden gelir

	FVector Ileri = K->GetViewRotation().Vector(); Ileri.Z = 0.0f; Ileri = Ileri.GetSafeNormal();
	FVector YonPusu = (PusuMerkezi - Kon); YonPusu.Z = 0.0f; YonPusu = YonPusu.GetSafeNormal();
	if (FVector::DotProduct(Ileri, YonPusu) < GeriBakmaEsigi) return false;                 // henuz geriye donmedi

	// Geriye dondu: bebek tam karsisinda (gorus alaninda) belirir
	UNavigationSystemV1* Nav = UNavigationSystemV1::GetCurrent(GetWorld());
	const FVector Kam = K->GetPawnViewLocation();
	const float Mesafeler[3] = { 260.0f, 200.0f, 150.0f };       // yakin belirir: sicrayis ani olsun
	for (float M : Mesafeler)
	{
		FVector Aday = Kon + Ileri * M;
		FNavLocation NL;
		if (!Nav || !Nav->ProjectPointToNavigation(Aday, NL, FVector(120.0f, 120.0f, 200.0f))) continue;
		FHitResult Vur; FCollisionQueryParams Q(SCENE_QUERY_STAT(BebekBelir), false, this); Q.AddIgnoredActor(K);
		if (GetWorld()->LineTraceSingleByChannel(Vur, Kam, NL.Location + FVector(0, 0, 40.0f), ECC_Visibility, Q)) continue;   // araya duvar giriyor
		ZeminZ = NL.Location.Z - NavZOfseti;
		SetActorLocation(FVector(NL.Location.X, NL.Location.Y, ZeminZ));
		SetActorRotation(FRotator(0.0f, FMath::RadiansToDegrees(FMath::Atan2(Kon.Y - NL.Location.Y, Kon.X - NL.Location.X)), 0.0f));
		bGorulduBirKez = false;
		// Rastgele sahne: her pusuda feneri kapmaz. %35 fener kapma, %35 belirip kacma, %30 belirip bakma + kaybolma.
		const float Sahne = FMath::FRand();
		if (false && Sahne < 0.35f)   // 07.12: bebek feneri KAPMAZ (kayitta fener geri gelmedi, oyun oynanamaz oldu)
		{
			DurumDegistir(EBebekDurum::Zipla, 20.0f);
			return Durum == EBebekDurum::Zipla;
		}
		AnimOyna(ANIM_BEKLE);
		SonFenerZamani = Zaman - FenerCalmaAraligiSn + 25.0f;      // sonraki sahne en az ~25 sn + otomatik pusu suresi sonra
		bBakSonrasiVar = true;
		BakSonrasi = (Sahne < 0.70f) ? EBebekDurum::Kacis : EBebekDurum::Kaybol;
		DurumDegistir(EBebekDurum::Bak, FMath::FRandRange(1.4f, 2.6f));
		return true;
	}
	return false;
}

void ARahatsizBebek::BekleTick(float DT)
{
	if (DurumKalan <= 0.0f) SonrakiDurumSec();
}

void ARahatsizBebek::BakTick(float DT)
{
	float M; APawn* P = EnYakinOyuncu(M);
	if (bBakSonrasiVar) { if (P) YuzuDon(P->GetActorLocation(), DT, 360.0f); }   // belirdi: oyuncuya donuk durur
	else if (P && !bGoruluyor) YuzuDon(P->GetActorLocation(), DT, 140.0f);       // bakilirken donar
	if (DurumKalan <= 0.0f)
	{
		if (bBakSonrasiVar)
		{
			bBakSonrasiVar = false;
			if (BakSonrasi == EBebekDurum::Kacis) { DurumDegistir(EBebekDurum::Kacis, 12.0f); }
			else { DurumDegistir(EBebekDurum::Kaybol, 1.0f); }
		}
		else { SonrakiDurumSec(); }
	}
}

void ARahatsizBebek::TakipTick(float DT)
{
	float M; APawn* P = EnYakinOyuncu(M);
	if (!P) { SonrakiDurumSec(); return; }
	if (!bGoruluyor)
	{
		if (M > MinMesafe + 25.0f)
		{
			if (Yol.Num() == 0 || YolYenile <= 0.0f || FVector::Dist(SonHedef, P->GetActorLocation()) > 160.0f) { YolKur(NavmeshNokta(P->GetActorLocation())); }
			Ilerle(DT, TakipHizi);
		}
		else
		{
			YuzuDon(P->GetActorLocation(), DT, 240.0f);
			}
	}
	if (DurumKalan <= 0.0f) SonrakiDurumSec();
}

// ---- fener kapma koreografisi ---------------------------------------------------------------------------------------

void ARahatsizBebek::FenerYarat(APawn* Mag, const FVector& El)
{
	if (!GetWorld()) return;
	FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AFenerObjesi* Obj = GetWorld()->SpawnActor<AFenerObjesi>(AFenerObjesi::StaticClass(), El, FRotator::ZeroRotator, SP);
	if (!Obj) return;
	Obj->SahipAyarla(Mag);
	if (FenerMesh) { Obj->Mesh->SetStaticMesh(FenerMesh); Obj->Mesh->SetWorldScale3D(FVector(FenerOlcek)); }
	Obj->TutAyarla(true);                                   // bebegin elinde: fizik kapali
	TutulanFener = Obj;
}

FVector ARahatsizBebek::FirlatmaHedefiSec(APawn* Mag) const
{
	// kurbanin erisebilecegi, uzakta bir nokta (kapali kapilarin ardi navmesh'te kapali: erisilemeyen yere atilmaz)
	UNavigationSystemV1* Nav = UNavigationSystemV1::GetCurrent(GetWorld());
	FVector Son = Mag->GetActorLocation() + Mag->GetActorForwardVector() * 450.0f;
	if (!Nav) return Son;
	for (int32 i = 0; i < 14; ++i)
	{
		FNavLocation NL;
		if (!Nav->GetRandomReachablePointInRadius(Mag->GetActorLocation(), 1200.0f, NL)) continue;
		if (FVector::Dist2D(NL.Location, Mag->GetActorLocation()) < 450.0f) continue;
		UNavigationPath* P = Nav->FindPathToLocationSynchronously(GetWorld(), Mag->GetActorLocation(), NL.Location, Mag);
		if (!P || !P->IsValid() || P->IsPartial()) continue;
		return NL.Location;
	}
	return Son;
}

void ARahatsizBebek::FenerFirlatBaslat()
{
	AFenerObjesi* Obj = TutulanFener.Get();
	if (!Obj) return;
	Obj->TutAyarla(false);                                  // fizik acik, 3 sn geri verme korumasi baslar
	const FVector Bas = Obj->GetActorLocation();
	FVector Hiz;
	if (!UGameplayStatics::SuggestProjectileVelocity_CustomArc(this, Hiz, Bas, FirlatmaHedefi + FVector(0, 0, 12.0f), 0.0f, 0.25f))
	{
		Hiz = (FirlatmaHedefi - Bas).GetSafeNormal() * 600.0f + FVector(0, 0, 350.0f);
	}
	Obj->Kure->SetPhysicsLinearVelocity(Hiz);
	Obj->Kure->SetPhysicsAngularVelocityInDegrees(FVector(FMath::FRandRange(-400.0f, 400.0f), FMath::FRandRange(-400.0f, 400.0f), FMath::FRandRange(-400.0f, 400.0f)));
	MulticastSes(SesKikirda, Bas);
	TutulanFener.Reset();
}

void ARahatsizBebek::KameraCek(APawn* Mag, const FVector& Hedef, float DT, float Hiz, float Titre)
{
	APlayerController* PC = Mag ? Cast<APlayerController>(Mag->GetController()) : nullptr;
	if (!PC) return;
	const FRotator Hedef2 = (Hedef - Mag->GetPawnViewLocation()).Rotation();
	FRotator Yeni = FMath::RInterpTo(PC->GetControlRotation(), Hedef2, DT, Hiz);
	Yeni.Yaw += FMath::FRandRange(-Titre, Titre);
	Yeni.Pitch += FMath::FRandRange(-Titre, Titre);
	Yeni.Roll = 0.0f;
	PC->SetControlRotation(Yeni);
	if (!PC->IsLocalController()) { PC->ClientSetRotation(Yeni); }
}

void ARahatsizBebek::ZiplaIptal(APawn* Mag)
{
	if (AFenerObjesi* Obj = TutulanFener.Get()) { Obj->Destroy(); }
	TutulanFener.Reset();
	if (bFenerAlindi) { if (UFenerPili* F = FeneriBul(Mag)) { F->FenerGeriVer(); } }
	bFenerAlindi = false;
	SetActorRotation(FRotator(0.0f, GetActorRotation().Yaw, 0.0f));
	AnimOyna(ANIM_BEKLE);
	DurumDegistir(EBebekDurum::Kacis, 12.0f);
}

void ARahatsizBebek::ZiplaTick(float DT)
{
	APawn* Mag = Kurban.Get();
	UFenerPili* F = FeneriBul(Mag);
	if (!Mag || !F || (!bFenerAlindi && F->bFenerCalindi) || DurumKalan <= 0.0f) { ZiplaIptal(Mag); return; }
	ZiplaT += DT;
	const FVector MagKon = Mag->GetActorLocation();
	const FVector El = Mag->GetPawnViewLocation() + Mag->GetViewRotation().Vector() * 40.0f + FVector(0, 0, -28.0f);
	const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(MagKon.Y - GetActorLocation().Y, MagKon.X - GetActorLocation().X));

	if (ZiplaFaz == 0)                                   // 0) hazirlik: gorunur, titrer, kurbana doner
	{
		YuzuDon(MagKon, DT, 1600.0f);                    // donus bitmesini beklemeden atlar (sicrayista zaten kurbana doner)
		FVector K = GetActorLocation(); K.Z = ZeminZ + FMath::Abs(FMath::Sin(ZiplaT * 40.0f)) * 2.0f; SetActorLocation(K);
		if (ZiplaT > ZiplaHazirlikSn) { ZiplaFaz = 1; ZiplaT = 0.0f; ZiplaBaslangic = GetActorLocation(); GBakisKilidi = Mag->GetViewRotation(); AnimOyna(ANIM_SICRA); }
	}
	else if (ZiplaFaz == 1)                              // 1) sicrama: kosar pozda havada kurbanin eline
	{
		const float A = FMath::Clamp(ZiplaT / FMath::Max(SicramaSuresiSn, 0.05f), 0.0f, 1.0f);
		// hedef: yuzun merkezi kameranin YuzMesafesi onune oturur (jumpscare gibi: yuz kameraya yapisir)
		const FRotator BakisR = GBakisKilidi;
		const FVector YuzHedef = Mag->GetPawnViewLocation() + BakisR.Vector() * YuzMesafesi + FRotationMatrix(BakisR).GetScaledAxis(EAxis::Y) * YuzSagaCm - FVector(0, 0, YuzAsagiCm);
		const FVector Bitis = YuzHedef - (BasKonumu() - GetActorLocation());
		SetActorLocation(FMath::Lerp(ZiplaBaslangic, Bitis, FMath::InterpEaseIn(0.0f, 1.0f, A, 1.6f)) + FVector(0, 0, FMath::Sin(A * PI) * 45.0f));   // hizlanarak, alcak yayla
		SetActorRotation(FRotator(-15.0f * FMath::Sin(A * PI), Yaw, 0.0f));          // one egilerek atlar, inerken yuz kameraya doner
		if (A >= 1.0f)
		{
			bFenerAlindi = false;                        // fener henuz oyuncuda: bebek elini uzatip alacak (TemasAnSn)
			MulticastSes(SesDevir, El);                  // carpma sesi
			ZiplaFaz = 2; ZiplaT = 0.0f;
			AnimOyna(ANIM_TUT);                          // iki elle yakalayip sert cekis (0.45 sn'de), feneri gogsune alir
		}
	}
	else if (ZiplaFaz == 2)                              // 2) tutunma: feneri eline alip cekistirir, kamera bebege cekilir
	{
		const FVector Titre(FMath::FRandRange(-1.2f, 1.2f), FMath::FRandRange(-1.2f, 1.2f), FMath::FRandRange(-1.2f, 1.2f));
		const FRotator BakisR = GBakisKilidi;
		const FVector YuzHedef = Mag->GetPawnViewLocation() + BakisR.Vector() * YuzMesafesi + FRotationMatrix(BakisR).GetScaledAxis(EAxis::Y) * YuzSagaCm - FVector(0, 0, YuzAsagiCm);
		SetActorLocation(YuzHedef - (BasKonumu() - GetActorLocation()) + Titre);     // yuz kameraya yapisik, sarsilir
		SetActorRotation(FRotator(FMath::FRandRange(-4.0f, 4.0f), Yaw + FMath::FRandRange(-8.0f, 8.0f), FMath::FRandRange(-6.0f, 6.0f)));
		FeneriElAyarla(DT);
		KameraCek(Mag, BasKonumu() - FVector(0, 0, 4.0f), DT, 5.0f, 0.8f);     // kamera yavasca kiza doner: kizin yuzu goruntunun ortasi
		if (!bFenerAlindi && ZiplaT >= TemasAnSn)           // eller feneri tuttu: oyuncunun feneri soner, fener bebegin eline gecer (iki elle cekisme)
		{
			FenerYarat(Mag, El);
			F->FenerCal(); bFenerAlindi = true;
			MulticastSes(SesKikirda, El);
		}
		if (ZiplaT >= TutSuresiSn)
		{
			ZiplaFaz = 3; ZiplaT = 0.0f; ZiplaBaslangic = GetActorLocation();
			ZiplaBitis = NavmeshNokta(MagKon + Mag->GetActorForwardVector() * 220.0f); ZiplaBitis.Z -= NavZOfseti;
			FirlatmaHedefi = FirlatmaHedefiSec(Mag);
			AnimOyna(ANIM_GERI);
		}
	}
	else if (ZiplaFaz == 3)                              // 3) feneri tutarak geriye sicrar
	{
		const float A = FMath::Clamp(ZiplaT / 0.4f, 0.0f, 1.0f);
		const FVector P = FMath::Lerp(ZiplaBaslangic, ZiplaBitis, A) + FVector(0, 0, FMath::Sin(A * PI) * 45.0f);
		SetActorLocation(P);
		const float HedefYaw = FMath::RadiansToDegrees(FMath::Atan2(FirlatmaHedefi.Y - P.Y, FirlatmaHedefi.X - P.X));
		SetActorRotation(FRotator(0.0f, FMath::FInterpTo(GetActorRotation().Yaw, HedefYaw, DT, 12.0f), 0.0f));
		FeneriElAyarla(DT);
		if (A >= 1.0f) { ZiplaFaz = 4; ZiplaT = 0.0f; ZeminZ = ZiplaBitis.Z; SetActorLocation(FVector(P.X, P.Y, ZeminZ)); AnimOyna(ANIM_FIRLAT); }
	}
	else                                                 // 4) firlatma animasyonu: kol geri savrulur, birakma aninda fener firlar
	{
		const float HedefYaw = FMath::RadiansToDegrees(FMath::Atan2(FirlatmaHedefi.Y - GetActorLocation().Y, FirlatmaHedefi.X - GetActorLocation().X));
		SetActorRotation(FRotator(0.0f, FMath::FInterpTo(GetActorRotation().Yaw, HedefYaw, DT, 14.0f), 0.0f));
		if (AFenerObjesi* Obj = TutulanFener.Get())
		{
			if (ZiplaT < FirlatBirakmaSn) { FeneriElAyarla(DT); }
			else { FenerFirlatBaslat(); }                // birakma kareleri: fizik acilir ve hizlanir
		}
		if (ZiplaT >= FirlatmaSuresiSn)
		{
			bFenerAlindi = false;
			SonFenerZamani = Zaman + 60.0f;   // feneri sik kapmasin: sonraki sahne en az ~105 sn sonra
			DurumDegistir(EBebekDurum::Kacis, 14.0f);
		}
	}
}

void ARahatsizBebek::KacisTick(float DT)
{
	if (Yol.Num() == 0 || YolYenile <= -3.0f) { if (!YolKur(KacisHedefi)) { DurumDegistir(EBebekDurum::Bekle, FMath::FRandRange(4.0f, 9.0f)); return; } }
	const bool bVardi = Ilerle(DT, KacisHizi);
	if (bVardi || DurumKalan <= 0.0f) { DurumDegistir(EBebekDurum::Bekle, FMath::FRandRange(4.0f, 10.0f)); }
}

void ARahatsizBebek::DevirTick(float DT)
{
	AActor* E = HedefEsya.Get();
	if (!E || DurumKalan <= 0.0f) { DurumDegistir(EBebekDurum::Bekle, 4.0f); return; }
	const float D = FVector::Dist2D(E->GetActorLocation(), GetActorLocation());
	if (D > 130.0f)
	{
		if (Yol.Num() == 0 || YolYenile <= 0.0f) { if (!YolKur(NavmeshNokta(E->GetActorLocation(), 300.0f))) { DurumDegistir(EBebekDurum::Bekle, 4.0f); return; } }
		Ilerle(DT, TakipHizi * 1.4f);
		return;
	}
	if (UPrimitiveComponent* Pr = Cast<UPrimitiveComponent>(E->GetRootComponent()))
	{
		FVector Dir = (E->GetActorLocation() - GetActorLocation()); Dir.Z = 0.0f; Dir = Dir.GetSafeNormal() + FVector(0, 0, 0.55f);
		Pr->WakeAllRigidBodies();
		Pr->AddImpulse(Dir.GetSafeNormal() * DevirGucu, NAME_None, true);
		Pr->AddAngularImpulseInDegrees(FVector(FMath::FRandRange(-300.0f, 300.0f), FMath::FRandRange(-300.0f, 300.0f), FMath::FRandRange(-300.0f, 300.0f)), NAME_None, true);
	}
	MulticastSes(SesDevir, E->GetActorLocation());
	DurumDegistir(EBebekDurum::Kacis, 9.0f);
}

void ARahatsizBebek::KapiTick(float DT)
{
	AActor* K = HedefEsya.Get();
	if (!K || DurumKalan <= 0.0f) { DurumDegistir(EBebekDurum::Bekle, 4.0f); return; }
	const float D = FVector::Dist2D(K->GetActorLocation(), GetActorLocation());
	if (D > 210.0f)
	{
		if (Yol.Num() == 0 || YolYenile <= 0.0f) { if (!YolKur(NavmeshNokta(K->GetActorLocation(), 350.0f))) { DurumDegistir(EBebekDurum::Bekle, 4.0f); return; } }
		Ilerle(DT, TakipHizi * 1.4f);
		return;
	}
	MulticastKapiKapat(K);
	MulticastSes(SesKapi, K->GetActorLocation());
	DurumDegistir(EBebekDurum::Kacis, 8.0f);
}

void ARahatsizBebek::KaybolTick()
{
	// gozden uzakta, oyuncuya yakin bir noktaya (gorus hattinin disinda) isinlan
	float M; APawn* P = EnYakinOyuncu(M);
	UNavigationSystemV1* Nav = UNavigationSystemV1::GetCurrent(GetWorld());
	if (P && Nav && !bGoruluyor)
	{
		for (int32 i = 0; i < 16; ++i)
		{
			FNavLocation NL;
			if (!Nav->GetRandomReachablePointInRadius(P->GetActorLocation(), 1800.0f, NL)) continue;
			if (FVector::Dist(NL.Location, P->GetActorLocation()) < 700.0f) continue;
			bool bGorunur = false;
			for (const TWeakObjectPtr<APawn>& W : Oyuncular)
			{
				APawn* Q = W.Get(); if (!Q) continue;
				FHitResult Vur; FCollisionQueryParams QP(SCENE_QUERY_STAT(BebekKaybol), false, this); QP.AddIgnoredActor(Q);
				if (!GetWorld()->LineTraceSingleByChannel(Vur, Q->GetPawnViewLocation(), NL.Location + FVector(0, 0, 60), ECC_Visibility, QP)) { bGorunur = true; break; }
			}
			if (bGorunur) continue;
			ZeminZ = NL.Location.Z - NavZOfseti; SetActorLocation(FVector(NL.Location.X, NL.Location.Y, ZeminZ));
			break;
		}
	}
	DurumDegistir(EBebekDurum::Bekle, FMath::FRandRange(5.0f, 12.0f));
}
