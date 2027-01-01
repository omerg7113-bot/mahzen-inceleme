#include "JumpscareOnizleme.h"

#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Curves/CurveFloat.h"
#include "Curves/CurveVector.h"
#include "Engine/SkeletalMesh.h"
#include "MahzenJumpscareAyar.h"
#include "KizAnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimInstance.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// Hemşire baş kemiği (head) yerel uzayında yüz ölçüleri: MyCharacter.h'deki FlasYuzYerel* ile aynı.
	const FVector GYuzKonum(6.183, 9.624, 0.0);
	const FVector GYuzIleri(0.0639, 0.998, 0.0);
	const FVector GYuzYukari(0.998, -0.0639, 0.0);
}

AJumpscareOnizleme::AJumpscareOnizleme()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	Kok = CreateDefaultSubobject<USceneComponent>(TEXT("Kok"));
	SetRootComponent(Kok);

	OyuncuKamerasi = CreateDefaultSubobject<UCameraComponent>(TEXT("OyuncuKamerasi"));
	OyuncuKamerasi->SetupAttachment(Kok);
	OyuncuKamerasi->SetRelativeLocation(FVector::ZeroVector);
	OyuncuKamerasi->bUsePawnControlRotation = false;

	YuzIsigi = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("YuzIsigi"));
	YuzIsigi->SetupAttachment(OyuncuKamerasi);
	YuzIsigi->SetMobility(EComponentMobility::Movable);
	YuzIsigi->LightingChannels.bChannel0 = false;
	YuzIsigi->LightingChannels.bChannel1 = true;
	YuzIsigi->LightingChannels.bChannel2 = false;
	YuzIsigi->SetAtmosphereSunLight(false);

	{
		static ConstructorHelpers::FObjectFinder<UStaticMesh> IrisMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
		static ConstructorHelpers::FObjectFinder<UMaterialInterface> IrisMat(TEXT("/Game/Jumpscare/M_JumpscareIris.M_JumpscareIris"));
		IrisSol = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("IrisSol"));
		IrisSag = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("IrisSag"));
		for (UStaticMeshComponent* S : {IrisSol.Get(), IrisSag.Get()})
		{
			S->SetupAttachment(Kok);
			S->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			S->SetCastShadow(false);
			if (IrisMesh.Succeeded()) { S->SetStaticMesh(IrisMesh.Object); }
			if (IrisMat.Succeeded()) { S->SetMaterial(0, IrisMat.Object); }
		}
	}
	KaranlikKure = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("KaranlikKure"));
	KaranlikKure->SetupAttachment(Kok);
	KaranlikKure->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	KaranlikKure->SetCastShadow(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> KureMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (KureMesh.Succeeded()) { KaranlikKure->SetStaticMesh(KureMesh.Object); }
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> KureMat(TEXT("/Game/Jumpscare/M_JumpscareKaranlik.M_JumpscareKaranlik"));   // opak + unlit + iki yüzlü siyah
	if (KureMat.Succeeded()) { KaranlikKure->SetMaterial(0, KureMat.Object); }

	Kiz = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Kiz"));
	Kiz->SetupAttachment(Kok);
	Kiz->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Kiz->SetRelativeScale3D(FVector(0.9f));
	// Oyundaki kızın animasyon sistemi: kafa/boyun dönüşü (gövde sabit) önizlemede de aynı çalışsın.
	Kiz->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	Kiz->SetAnimInstanceClass(UKizAnimInstance::StaticClass());
#if WITH_EDITOR
	Kiz->SetUpdateAnimationInEditor(true);
#endif
	Kiz->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> Mesh(TEXT("/Game/ZombieFemale/Asset/Meshes/ZombieFemale_NurseOutfit.ZombieFemale_NurseOutfit"));
	if (Mesh.Succeeded())
	{
		Kiz->SetSkeletalMesh(Mesh.Object);
	}
}

void AJumpscareOnizleme::EgrileriAyardanYukle()
{
	const UMahzenJumpscareAyar* C = UMahzenJumpscareAyar::Al();
	if (!DonusEgrisi) { DonusEgrisi = C->DonusEgrisi.LoadSynchronous(); }
	if (!KonumEgrisi) { KonumEgrisi = C->KonumEgrisi.LoadSynchronous(); }
	if (!CeneEgrisi) { CeneEgrisi = C->CeneEgrisi.LoadSynchronous(); }
}

void AJumpscareOnizleme::VarsayilanAnahtarlariYaz()
{
	EgrileriAyardanYukle();
	const UMahzenJumpscareAyar* C = UMahzenJumpscareAyar::Al();
	const float Sure = FMath::Max(0.3f, C->SupurmeSn);
	const float Yarim = C->SupurmeAciDerece * 0.5f;

	auto Anahtar = [](FRichCurve& Egri, float T0, float V0, float T1, float V1)
	{
		Egri.Reset();
		const FKeyHandle A = Egri.AddKey(T0, V0);
		const FKeyHandle B = Egri.AddKey(T1, V1);
		Egri.SetKeyInterpMode(A, RCIM_Cubic);
		Egri.SetKeyInterpMode(B, RCIM_Cubic);
		Egri.SetKeyTangentMode(A, RCTM_Auto);
		Egri.SetKeyTangentMode(B, RCTM_Auto);
		Egri.AutoSetTangents();
	};

	if (DonusEgrisi)
	{
		Anahtar(DonusEgrisi->FloatCurves[0], 0.0f, -Yarim, Sure, Yarim);   // yaw: -75 -> +75
		Anahtar(DonusEgrisi->FloatCurves[1], 0.0f, 0.0f, Sure, 0.0f);      // roll
		Anahtar(DonusEgrisi->FloatCurves[2], 0.0f, 0.0f, Sure, 0.0f);      // pitch
		DonusEgrisi->MarkPackageDirty();
	}
	if (KonumEgrisi)
	{
		Anahtar(KonumEgrisi->FloatCurves[0], 0.0f, 0.0f, Sure, 0.0f);      // yan (cm)
		Anahtar(KonumEgrisi->FloatCurves[1], 0.0f, 0.0f, Sure, 0.0f);      // dikey (cm)
		Anahtar(KonumEgrisi->FloatCurves[2], 0.0f, 0.0f, Sure, 0.0f);      // mesafe oranı
		KonumEgrisi->MarkPackageDirty();
	}
	if (CeneEgrisi)
	{
		Anahtar(CeneEgrisi->FloatCurve, 0.0f, 0.95f, Sure, 0.95f);
		CeneEgrisi->MarkPackageDirty();
	}
}

namespace
{
	void AnahtarYaz(FRichCurve& Egri, float T, float V)
	{
		Egri.UpdateOrAddKey(T, V);
		const FKeyHandle H = Egri.FindKey(T, 0.001f);
		if (Egri.IsKeyHandleValid(H))
		{
			Egri.SetKeyInterpMode(H, RCIM_Cubic);
			Egri.SetKeyTangentMode(H, RCTM_Auto);
		}
		Egri.AutoSetTangents();
	}
}

void AJumpscareOnizleme::PozuAnahtarOlarakEkle()
{
	EgrileriAyardanYukle();
	const float Ts = FMath::Max(0.0f, OnizlemeZamani - FMath::Max(0.05f, UMahzenJumpscareAyar::Al()->GelisSn));
	if (DonusEgrisi)
	{
		AnahtarYaz(DonusEgrisi->FloatCurves[0], Ts, ElleYaw);
		AnahtarYaz(DonusEgrisi->FloatCurves[1], Ts, ElleRoll);
		AnahtarYaz(DonusEgrisi->FloatCurves[2], Ts, EllePitch);
		DonusEgrisi->MarkPackageDirty();
	}
	if (KonumEgrisi)
	{
		AnahtarYaz(KonumEgrisi->FloatCurves[0], Ts, ElleYan);
		AnahtarYaz(KonumEgrisi->FloatCurves[1], Ts, ElleDikey);
		AnahtarYaz(KonumEgrisi->FloatCurves[2], Ts, ElleMesafe);
		KonumEgrisi->MarkPackageDirty();
	}
	if (CeneEgrisi)
	{
		AnahtarYaz(CeneEgrisi->FloatCurve, Ts, ElleCene);
		CeneEgrisi->MarkPackageDirty();
	}
	UE_LOG(LogTemp, Display, TEXT("JumpscareOnizleme: anahtar eklendi t=%.2f (kiz kameraya vardiktan sonraki sn)"), Ts);
}

void AJumpscareOnizleme::AnahtariSil()
{
	EgrileriAyardanYukle();
	const float Ts = FMath::Max(0.0f, OnizlemeZamani - FMath::Max(0.05f, UMahzenJumpscareAyar::Al()->GelisSn));
	auto Sil = [Ts](FRichCurve& Egri)
	{
		const FKeyHandle H = Egri.FindKey(Ts, 0.05f);
		if (Egri.IsKeyHandleValid(H)) { Egri.DeleteKey(H); Egri.AutoSetTangents(); }
	};
	if (DonusEgrisi) { for (int32 i = 0; i < 3; ++i) { Sil(DonusEgrisi->FloatCurves[i]); } DonusEgrisi->MarkPackageDirty(); }
	if (KonumEgrisi) { for (int32 i = 0; i < 3; ++i) { Sil(KonumEgrisi->FloatCurves[i]); } KonumEgrisi->MarkPackageDirty(); }
	if (CeneEgrisi) { Sil(CeneEgrisi->FloatCurve); CeneEgrisi->MarkPackageDirty(); }
}

void AJumpscareOnizleme::EgridenPozuOku()
{
	EgrileriAyardanYukle();
	const float Ts = FMath::Max(0.0f, OnizlemeZamani - FMath::Max(0.05f, UMahzenJumpscareAyar::Al()->GelisSn));
	if (DonusEgrisi) { const FVector D = DonusEgrisi->GetVectorValue(Ts); ElleYaw = D.X; ElleRoll = D.Y; EllePitch = D.Z; }
	if (KonumEgrisi) { const FVector K = KonumEgrisi->GetVectorValue(Ts); ElleYan = K.X; ElleDikey = K.Y; ElleMesafe = K.Z; }
	if (CeneEgrisi) { ElleCene = CeneEgrisi->GetFloatValue(Ts); }
}

void AJumpscareOnizleme::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (bEgrileriAyardanYukle)
	{
		EgrileriAyardanYukle();
	}
	PozuUygula(OnizlemeZamani);
}

#if WITH_EDITOR
void AJumpscareOnizleme::PostEditChangeProperty(FPropertyChangedEvent& Olay)
{
	Super::PostEditChangeProperty(Olay);
	PozuUygula(OnizlemeZamani);
}
#endif

void AJumpscareOnizleme::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bOynat)
	{
		const UMahzenJumpscareAyar* C = UMahzenJumpscareAyar::Al();
		const float Toplam = FMath::Max(0.3f, C->GelisSn) + FMath::Max(0.3f, C->SupurmeSn) + 0.3f;
		OnizlemeZamani = FMath::Fmod(OnizlemeZamani + DeltaSeconds, Toplam);
	}
	PozuUygula(OnizlemeZamani);   // eğriler editörde elle değiştirilirken de anında güncellenir
}

// Oyundaki AMyCharacter::YsYuzKilitle ile aynı hesap (mesafe, ekran konumu, kamera ekseninde dönüş), eğrilerden beslenir.
void AJumpscareOnizleme::PozuUygula(float Zaman)
{
	if (!Kiz || !OyuncuKamerasi || !Kiz->GetSkeletalMeshAsset())
	{
		return;
	}
	const UMahzenJumpscareAyar* C = UMahzenJumpscareAyar::Al();
	OyuncuKamerasi->SetFieldOfView(C->SahneFov);

	// Kameradaki (oyundaki) görünüm: siyah küre + yüz ışığı + vinyet/renk kayması.
	{
		const bool bG = bOyunGorunumu;
		if (KaranlikKure)
		{
			KaranlikKure->SetVisibility(bG && C->bKaranlikKure);   // yarıçap aşağıda (Mesafe hesaplandıktan sonra) kızın mesafesine göre ayarlanır
		}
		if (YuzIsigi)
		{
			YuzIsigi->SetVisibility(bG);
			YuzIsigi->SetIntensity(C->YuzIsikSiddeti * C->YuzIsikCarpani);
			YuzIsigi->SetLightColor(C->YuzIsikRengi);
			YuzIsigi->SetCastShadows(C->bYuzIsikGolge);
			YuzIsigi->SetRelativeRotation(FRotator(C->YuzIsikEgim, 0.0f, 0.0f));
		}
		if (Kiz)
		{
			Kiz->SetLightingChannels(!bG, true, false);   // oyunda kız yalnız kanal 1'de aydınlanır
		}
		FPostProcessSettings& PP = OyuncuKamerasi->PostProcessSettings;
		PP.bOverride_VignetteIntensity = bG;
		PP.VignetteIntensity = C->Vinyet;
		PP.bOverride_SceneFringeIntensity = bG;
		PP.SceneFringeIntensity = C->RenkKaymasi;
		OyuncuKamerasi->PostProcessBlendWeight = 1.0f;
	}

	const float Gelis = FMath::Max(0.05f, C->GelisSn);
	const float Ilerleme = FMath::Clamp(Zaman / Gelis, 0.0f, 1.0f);
	const float Egri = FMath::Pow(Ilerleme, FMath::Max(1.0f, C->GelisEgrisi));
	const float Ts = FMath::Max(0.0f, Zaman - Gelis);

	FVector Donus = FVector::ZeroVector;   // X yaw, Y roll, Z pitch
	FVector Konum = FVector::ZeroVector;   // X yan cm, Y dikey cm, Z mesafe oranı
	float Cene = 0.95f;
	if (bElleModu)
	{
		Donus = FVector(ElleYaw, ElleRoll, EllePitch);
		Konum = FVector(ElleYan, ElleDikey, ElleMesafe);
		Cene = ElleCene;
	}
	else if (C->KafaAnahtarlari.Num() > 0)
	{
		const FJumpscareAnahtar K = UMahzenJumpscareAyar::TabloDegeri(C->KafaAnahtarlari, Ts);
		Donus = FVector(K.Yaw, K.Roll, K.Pitch);
		Konum = FVector(K.Yan, K.Dikey, K.Mesafe);
		Cene = K.Cene;
	}
	else
	{
		if (DonusEgrisi) { Donus = DonusEgrisi->GetVectorValue(Ts); }
		if (KonumEgrisi) { Konum = KonumEgrisi->GetVectorValue(Ts); }
		if (CeneEgrisi) { Cene = CeneEgrisi->GetFloatValue(Ts); }
	}

	const float En = 9.0f / 16.0f;
	const float Th = FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(OyuncuKamerasi->FieldOfView, 20.0f, 150.0f) * 0.5f));
	const float SonMesafeTaban = (C->MesafeCm > 0.5f) ? C->MesafeCm : C->YuzGenislikCm / (2.0f * Th * FMath::Max(0.3f, C->YuzGenislikOrani));
	const float SonMesafe = FMath::Max(1.0f, SonMesafeTaban) * FMath::Max(0.3f, 1.0f + Konum.Z);
	const float Mesafe = FMath::Lerp(FMath::Max(SonMesafe, C->GelisMesafeCm), SonMesafe, Egri);
	const float EkranY = 2.0f * Th * Mesafe * En;
	{
		FPostProcessSettings& DP = OyuncuKamerasi->PostProcessSettings;
		const bool bB = bOyunGorunumu && C->bArkaPlanBulanik;
		DP.bOverride_DepthOfFieldFocalDistance = bB;
		DP.bOverride_DepthOfFieldFstop = bB;
		DP.bOverride_DepthOfFieldSensorWidth = bB;
		DP.DepthOfFieldFocalDistance = FMath::Max(Mesafe, 5.0f);
		DP.DepthOfFieldFstop = C->ArkaPlanFStop;
		DP.DepthOfFieldSensorWidth = C->ArkaPlanSensorMm;
	}
	if (KaranlikKure)
	{
		KaranlikKure->SetWorldScale3D(FVector(FMath::Max(40.0f, Mesafe + C->KaranlikKureYaricapCm) / 50.0f));
		KaranlikKure->SetWorldLocation(OyuncuKamerasi->GetComponentLocation());
	}

	const FVector KamKonum = OyuncuKamerasi->GetComponentLocation();
	const FQuat KamQ = OyuncuKamerasi->GetComponentQuat();
	const FVector Ileri = KamQ.GetForwardVector();
	const FVector Sag = KamQ.GetRightVector();
	const FVector Yukari = KamQ.GetUpVector();
	const FVector YuzHedef = KamKonum + Ileri * Mesafe + Sag * (Konum.X * Egri)
		+ Yukari * ((0.5f - C->GozYuksekligiOrani) * EkranY + Konum.Y * Egri);

	const bool bKafaSadece = C->bKafaSadece;
	bool bAnimOynuyor = false;
	if (bKafaSadece)
	{
		// Gövde sabit: kız bileşeni kameraya bakar (mesh ileri = +Y), poz yalnız boyun/baş kemiklerine verilir.
		Kiz->SetWorldRotation(FRotationMatrix::MakeFromYZ(-Ileri, Yukari).ToQuat());
		if (C->bKafaAnimKullan && C->KafaAnimasyonu.IsValid())
		{
			// Kafa animasyonunu doğrudan oynat (tek düğüm): önizleme = oyunda oynayacak animasyon.
			if (UAnimSequence* Seq = Cast<UAnimSequence>(C->KafaAnimasyonu.TryLoad()))
			{
				if (Kiz->GetAnimationMode() != EAnimationMode::AnimationSingleNode || Kiz->AnimationData.AnimToPlay != Seq)
				{
					Kiz->SetAnimationMode(EAnimationMode::AnimationSingleNode);
					Kiz->SetAnimation(Seq);
				}
				Kiz->SetPosition(FMath::Clamp(Ts, 0.0f, Seq->GetPlayLength()), false);
				Kiz->TickAnimation(0.0f, false);
				Kiz->RefreshBoneTransforms();
				bAnimOynuyor = true;
			}
		}
	}
	const FTransform BT = Kiz->GetSocketTransform(TEXT("head"), RTS_World);
	const FQuat BQ = BT.GetRotation();
	const FVector YuzMerkez = BT.TransformPosition(GYuzKonum);
	const FVector YuzIleri = BQ.RotateVector(GYuzIleri.GetSafeNormal());
	const FVector YuzYukari = BQ.RotateVector(GYuzYukari.GetSafeNormal());
	const FQuat Su = FRotationMatrix::MakeFromXZ(YuzIleri, YuzYukari).ToQuat();
	const FQuat Taban = FRotationMatrix::MakeFromXZ(-Ileri, Yukari).ToQuat();
	const FQuat Sal = FRotator(Donus.Z * Egri, Donus.X * Egri, Donus.Y * Egri).Quaternion();
	const FQuat Hedefq = (KamQ * Sal * KamQ.Inverse() * Taban).GetNormalized();
	const FQuat Delta = (Hedefq * Su.Inverse()).GetNormalized();

	if (bKafaSadece)
	{
		if (!bAnimOynuyor)
		if (UKizAnimInstance* Inst = Cast<UKizAnimInstance>(Kiz->GetAnimInstance()))
		{
			Inst->JsBasAyarla(true, Donus.X * Egri * C->KafaYawIsaret, Donus.Z * Egri * C->KafaPitchIsaret, Donus.Y * Egri * C->KafaRollIsaret);
		}
		Kiz->SetWorldLocation(Kiz->GetComponentLocation() + (YuzHedef - YuzMerkez));
	}
	else
	{
		const FVector BilesenKonum = Kiz->GetComponentLocation();
		const FQuat BilesenQ = Kiz->GetComponentQuat();
		const FVector YeniKonum = YuzMerkez + Delta.RotateVector(BilesenKonum - YuzMerkez) + (YuzHedef - YuzMerkez);
		Kiz->SetWorldLocationAndRotation(YeniKonum, (Delta * BilesenQ).GetNormalized());
	}

	// Kırmızı iris: göz merkezi (baş kemiği yerel) + kameraya doğru kayma; oyundaki hesapla aynı.
	{
		const FTransform BasT = Kiz->GetSocketTransform(TEXT("head"), RTS_World);
		const FVector Yan = FVector::CrossProduct(GYuzYukari.GetSafeNormal(), GYuzIleri.GetSafeNormal()).GetSafeNormal();
		for (int32 I = 0; I < 2; ++I)
		{
			UStaticMeshComponent* S = (I == 0) ? IrisSol.Get() : IrisSag.Get();
			if (!S) { continue; }
			S->SetVisibility(bOyunGorunumu && C->bIrisKirmizi);
			const float Isaret = (I == 0) ? -1.0f : 1.0f;
			const FVector Yerel = GYuzKonum + Yan * (Isaret * 0.5f * C->GozAraligiCm) - GYuzIleri.GetSafeNormal() * C->GozYaricapCm;
			const FVector Goz = BasT.TransformPosition(Yerel);
			const FVector Yon = (KamKonum - Goz).GetSafeNormal();
			S->SetWorldLocation(Goz + Yon * (C->GozYaricapCm + C->IrisYaricapCm * 0.35f));
			S->SetWorldScale3D(FVector(FMath::Max(0.05f, C->IrisYaricapCm * 2.0f) / 100.0f));
		}
	}

	// Çene: oyundakiyle aynı eşleme (CeneKapanmaMin ile CeneAcik arası).
	Kiz->SetMorphTarget(TEXT("JawOpen"), FMath::Clamp(FMath::Lerp(C->CeneKapanmaMin, C->CeneAcik, bAnimOynuyor ? 1.0f : Cene), 0.0f, FMath::Max(1.0f, C->CeneAcik)));
}
