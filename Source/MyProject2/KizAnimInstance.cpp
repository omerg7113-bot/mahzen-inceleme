#include "KizAnimInstance.h"

#include "AIController.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "AnimationRuntime.h"
#include "BoneContainer.h"
#include "BonePose.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "HAL/IConsoleManager.h"
#include "MyCharacter.h"
#include "NavigationData.h"
#include "Navigation/PathFollowingComponent.h"

namespace
{
	/** Kızın retarget edilmiş yerinde döngüleri: bir döngüde kat edilen gerçek mesafe (cm, mesh ölçeği 0.4 dahil). */
	// Ölçüm (Kiz_YuruIP / Kiz_KosIP): yere basan ayağın mesh içinde geri kayma hızı kök hızının ~%90'ı:
	// yürüme 360 birim/sn, koşma 931 birim/sn (mesh ölçeği 0.4 ile cm/sn). Faz buna göre ilerler -> ayak yerde kaymaz.
	constexpr float GYuruCmSn = 150.f;
	constexpr float GKosCmSn = 380.f;
	/** Bu hızın (cm/sn) altında bekleme, üstünde yürüme; bundan sonra koşmaya geçiş. */
	constexpr float GYuruBaslangic = 12.f;
	constexpr float GYuruTam = 55.f;
	constexpr float GKosBaslangic = 240.f;
	constexpr float GKosTam = 330.f;

	float Smooth01(float X)
	{
		X = FMath::Clamp(X, 0.f, 1.f);
		return X * X * (3.f - 2.f * X);
	}

	// Konsol: mahzen.kiz.animdurum  -> kızın animasyon durumunu loga yazar (teşhis)
	static FAutoConsoleCommandWithWorld GAnimDurum(
		TEXT("mahzen.kiz.animdurum"),
		TEXT("Kizin animasyon ornegi durumunu loga yazar."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* Dunya)
		{
			if (!Dunya)
			{
				return;
			}
			for (TActorIterator<AMyCharacter> It(Dunya); It; ++It)
			{
				if (USkeletalMeshComponent* Mesh = It->GetMesh())
				{
					if (const UKizAnimInstance* Inst = Cast<UKizAnimInstance>(Mesh->GetAnimInstance()))
					{
						UE_LOG(LogTemp, Log, TEXT("KizAnim durum: %s"), *Inst->DurumOzeti());
					}
					else
					{
						UE_LOG(LogTemp, Warning, TEXT("KizAnim durum: anim ornegi KizAnimInstance degil"));
					}
				}
			}
		}));

	// Konsol: mahzen.kiz.bakis <yaw> <pitch>   (kapatmak için: mahzen.kiz.bakis kapat)
	static FAutoConsoleCommandWithWorldAndArgs GBakisTest(
		TEXT("mahzen.kiz.bakis"),
		TEXT("Kizin bakisini zorlar: <yaw> <pitch> derece (yaw + = kizin sagi). 'kapat' ile normale doner."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Dunya)
		{
			if (!Dunya)
			{
				return;
			}
			for (TActorIterator<AMyCharacter> It(Dunya); It; ++It)
			{
				if (USkeletalMeshComponent* Mesh = It->GetMesh())
				{
					if (UKizAnimInstance* Inst = Cast<UKizAnimInstance>(Mesh->GetAnimInstance()))
					{
						if (Args.Num() == 0 || Args[0].Equals(TEXT("kapat"), ESearchCase::IgnoreCase))
						{
							Inst->BakisiZorla(false, 0.f, 0.f);
						}
						else
						{
							Inst->BakisiZorla(true, FCString::Atof(*Args[0]), Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.f);
						}
					}
				}
			}
		}));
}

/** Proxy'ye geçen anlık değerler (oyun iş parçacığında doldurulur, çalışan iş parçacığında okunur). */
struct FKizAnimKare
{
	bool bGecerli = false;
	const UAnimSequence* Bekle = nullptr;
	const UAnimSequence* Yuru = nullptr;
	const UAnimSequence* Kos = nullptr;
	float BekleZaman = 0.f, YuruZaman = 0.f, KosZaman = 0.f;
	float BekleAg = 1.f, YuruAg = 0.f, KosAg = 0.f;
	const UAnimSequence* OlayAnim[2] = {nullptr, nullptr};
	float OlayZaman[2] = {0.f, 0.f};
	float OlayAg[2] = {0.f, 0.f};
	int32 AktifSlot = 0;
	float BakisYaw = 0.f, BakisPitch = 0.f, BakisAg = 1.f;
	bool bJsBas = false;
	float JsYaw = 0.f, JsPitch = 0.f, JsRoll = 0.f;
	const UAnimSequence* JsSeq = nullptr;
	float JsSeqZaman = 0.f;
};

struct FKizAnimProxy : public FAnimInstanceProxy
{
	FKizAnimProxy() = default;
	explicit FKizAnimProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}

	FKizAnimKare Kare;

	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override
	{
		FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);
		if (const UKizAnimInstance* Inst = Cast<UKizAnimInstance>(InAnimInstance))
		{
			Inst->KareyiHazirla(Kare);
		}
	}

	virtual bool Evaluate(FPoseContext& Output) override;
};

namespace
{
	// Jumpscare baş dönüşü: yaw/pitch/roll DOĞRUDAN (yumuşatma yok), yalnız omurga üstü + boyun + baş; mesh uzayında (ileri +Y, yukarı +Z, sağ -X).
	void JsBasUygula(FCompactPose& Pose, float Yaw, float Pitch, float Roll)
	{
		const FBoneContainer& BC = Pose.GetBoneContainer();
		struct FPay { const TCHAR* Ad; float Oran; };
		static const FPay Zincir[] = {{TEXT("spine_04"), 0.05f}, {TEXT("spine_05"), 0.10f}, {TEXT("neck_01"), 0.25f}, {TEXT("neck_02"), 0.25f}, {TEXT("head"), 0.35f}};
		for (const FPay& P : Zincir)
		{
			const int32 MeshIdx = BC.GetPoseBoneIndexForBoneName(FName(P.Ad));
			if (MeshIdx == INDEX_NONE) { continue; }
			const FCompactPoseBoneIndex CI = BC.MakeCompactPoseIndex(FMeshPoseBoneIndex(MeshIdx));
			if (!CI.IsValid()) { continue; }
			FQuat ParentCS = FQuat::Identity;
			{
				TArray<FCompactPoseBoneIndex, TInlineAllocator<24>> Ata;
				for (FCompactPoseBoneIndex A = BC.GetParentBoneIndex(CI); A.IsValid(); A = BC.GetParentBoneIndex(A)) { Ata.Add(A); }
				for (int32 i = Ata.Num() - 1; i >= 0; --i) { ParentCS = ParentCS * Pose[Ata[i]].GetRotation(); }
			}
			const FQuat Delta = FQuat(FVector(0.f, 0.f, 1.f), FMath::DegreesToRadians(Yaw * P.Oran))
				* FQuat(FVector(1.f, 0.f, 0.f), FMath::DegreesToRadians(Pitch * P.Oran))
				* FQuat(FVector(0.f, 1.f, 0.f), FMath::DegreesToRadians(Roll * P.Oran));
			FTransform& T = Pose[CI];
			T.SetRotation((ParentCS.Inverse() * Delta * ParentCS * T.GetRotation()).GetNormalized());
		}
	}

	void BakisUygula(FCompactPose& Pose, float Yaw, float Pitch)
	{
		if (FMath::IsNearlyZero(Yaw, 0.05f) && FMath::IsNearlyZero(Pitch, 0.05f))
		{
			return;
		}
		const FBoneContainer& BC = Pose.GetBoneContainer();
		struct FPay { const TCHAR* Ad; float Oran; };
		static const FPay Zincir[] = {{TEXT("spine_05"), 0.08f}, {TEXT("neck_01"), 0.22f}, {TEXT("neck_02"), 0.28f}, {TEXT("head"), 0.42f}};

		for (const FPay& P : Zincir)
		{
			const int32 MeshIdx = BC.GetPoseBoneIndexForBoneName(FName(P.Ad));
			if (MeshIdx == INDEX_NONE)
			{
				continue;
			}
			const FCompactPoseBoneIndex CI = BC.MakeCompactPoseIndex(FMeshPoseBoneIndex(MeshIdx));
			if (!CI.IsValid())
			{
				continue;
			}
			// Ebeveynin bileşen uzayındaki dönüşü.
			FQuat ParentCS = FQuat::Identity;
			{
				TArray<FCompactPoseBoneIndex, TInlineAllocator<24>> Ata;
				for (FCompactPoseBoneIndex A = BC.GetParentBoneIndex(CI); A.IsValid(); A = BC.GetParentBoneIndex(A))
				{
					Ata.Add(A);
				}
				for (int32 i = Ata.Num() - 1; i >= 0; --i)
				{
					ParentCS = ParentCS * Pose[Ata[i]].GetRotation();
				}
			}
			// Dünya (mesh) uzayında delta: önce eğim (X ekseni), sonra yaw (Z ekseni). Mesh: ileri +Y, yukarı +Z, sağ -X.
			const FQuat Delta = FQuat(FVector(0.f, 0.f, 1.f), FMath::DegreesToRadians(Yaw * P.Oran))
				* FQuat(FVector(1.f, 0.f, 0.f), FMath::DegreesToRadians(Pitch * P.Oran));
			FTransform& T = Pose[CI];
			const FQuat YeniYerel = ParentCS.Inverse() * Delta * ParentCS * T.GetRotation();
			T.SetRotation(YeniYerel.GetNormalized());
		}
	}
}

bool FKizAnimProxy::Evaluate(FPoseContext& Output)
{
	Output.ResetToRefPose();
	if (!Kare.bGecerli)
	{
		return true;
	}

	auto Ornekle = [](const UAnimSequence* Seq, float Zaman, FPoseContext& Hedef) -> bool
	{
		if (!Seq)
		{
			return false;
		}
		const float Uzun = Seq->GetPlayLength();
		const float T = FMath::Clamp(Zaman, 0.f, Uzun);
		Hedef.ResetToRefPose();
		FAnimExtractContext Ctx(static_cast<double>(T), false);
		FAnimationPoseData Data(Hedef.Pose, Hedef.Curve, Hedef.CustomAttributes);
		Seq->GetAnimationPose(Data, Ctx);
		return true;
	};
	auto Karistir = [](FPoseContext& A, FPoseContext& B, float W)
	{
		if (W <= 0.001f)
		{
			return;
		}
		if (W >= 0.999f)
		{
			A.Pose = B.Pose;
			return;
		}
		for (FCompactPoseBoneIndex I : A.Pose.ForEachBoneIndex())
		{
			A.Pose[I].BlendWith(B.Pose[I], W);
		}
	};

	FPoseContext Tmp(this);

	// 1) Hareket: bekleme -> + yürüme -> + koşma
	if (!Ornekle(Kare.Bekle, Kare.BekleZaman, Output))
	{
		Output.ResetToRefPose();
	}
	if (Kare.YuruAg > 0.001f && Ornekle(Kare.Yuru, Kare.YuruZaman, Tmp))
	{
		const float Payda = Kare.BekleAg + Kare.YuruAg;
		Karistir(Output, Tmp, Payda > 0.001f ? Kare.YuruAg / Payda : 1.f);
	}
	if (Kare.KosAg > 0.001f && Ornekle(Kare.Kos, Kare.KosZaman, Tmp))
	{
		Karistir(Output, Tmp, Kare.KosAg);
	}

	// 2) Olay animasyonları: önce sönen slot, sonra aktif slot (yeni olay eskinin üstüne biner)
	for (int32 Sira = 0; Sira < 2; ++Sira)
	{
		const int32 S = (Sira == 0) ? 1 - Kare.AktifSlot : Kare.AktifSlot;
		if (Kare.OlayAnim[S] && Kare.OlayAg[S] > 0.001f && Ornekle(Kare.OlayAnim[S], Kare.OlayZaman[S], Tmp))
		{
			Karistir(Output, Tmp, Smooth01(Kare.OlayAg[S]));
		}
	}

	// 2b) Hemşire duruş düzeltmesi (28.11): kollar gövdeye daha yakın (çaprazlık azalır), kafa hafif aşağı (yukarı bakmasın). Olay animasyonu baskınken azalır.
	{
		static TAutoConsoleVariable<float> CVarKolDuz(TEXT("mahzen.kiz.kolduz"), 12.0f, TEXT("Kiz: ust kollari govdeye yaklastirma acisi (derece, 0 = kapali)."));
		static TAutoConsoleVariable<float> CVarKafaPitch(TEXT("mahzen.kiz.kafapitch"), -23.0f, TEXT("Kiz: kafa egimi duzeltmesi (derece, eksi = asagi, 0 = kapali)."));
		const float OlayBaskin = FMath::Max(Smooth01(Kare.OlayAg[0]), Smooth01(Kare.OlayAg[1]));
		const float DuzK = 1.0f - OlayBaskin;
		const float KolAci = CVarKolDuz.GetValueOnAnyThread() * DuzK;
		if (!FMath::IsNearlyZero(KolAci, 0.05f))
		{
			const FBoneContainer& BC = Output.Pose.GetBoneContainer();
			struct FKol { const TCHAR* Ad; float Isaret; };
			static const FKol Kollar[] = {{TEXT("upperarm_l"), 1.0f}, {TEXT("upperarm_r"), -1.0f}};
			for (const FKol& K : Kollar)
			{
				const int32 MeshIdx = BC.GetPoseBoneIndexForBoneName(FName(K.Ad));
				if (MeshIdx == INDEX_NONE) { continue; }
				const FCompactPoseBoneIndex CI = BC.MakeCompactPoseIndex(FMeshPoseBoneIndex(MeshIdx));
				if (!CI.IsValid()) { continue; }
				FQuat ParentCS = FQuat::Identity;
				{
					TArray<FCompactPoseBoneIndex, TInlineAllocator<24>> Ata;
					for (FCompactPoseBoneIndex A = BC.GetParentBoneIndex(CI); A.IsValid(); A = BC.GetParentBoneIndex(A)) { Ata.Add(A); }
					for (int32 i = Ata.Num() - 1; i >= 0; --i) { ParentCS = ParentCS * Output.Pose[Ata[i]].GetRotation(); }
				}
				// Bileşen uzayında Y (ileri) ekseni etrafında: sol kol (+X) için pozitif açı kolu gövdeye yaklaştırır, sağ kol ters.
				const FQuat Delta(FVector(0.f, 1.f, 0.f), FMath::DegreesToRadians(KolAci * K.Isaret));
				FTransform& T = Output.Pose[CI];
				T.SetRotation((ParentCS.Inverse() * Delta * ParentCS * T.GetRotation()).GetNormalized());
			}
		}
		BakisUygula(Output.Pose, Kare.BakisYaw * Kare.BakisAg, (Kare.BakisPitch * Kare.BakisAg) + CVarKafaPitch.GetValueOnAnyThread() * DuzK);
		if (Kare.bJsBas)
		{
			JsBasUygula(Output.Pose, Kare.JsYaw, Kare.JsPitch, Kare.JsRoll);
		}
		if (Kare.JsSeq && Ornekle(Kare.JsSeq, Kare.JsSeqZaman, Tmp))
		{
			// Jumpscare kafa animasyonu: yalnız omurga üstü/boyun/baş kemiklerinin yerel dönüşü animasyondan alınır.
			const FBoneContainer& BC2 = Output.Pose.GetBoneContainer();
			static const TCHAR* const Kemikler[] = {TEXT("spine_04"), TEXT("spine_05"), TEXT("neck_01"), TEXT("neck_02"), TEXT("head")};
			for (const TCHAR* Ad : Kemikler)
			{
				const int32 MeshIdx = BC2.GetPoseBoneIndexForBoneName(FName(Ad));
				if (MeshIdx == INDEX_NONE) { continue; }
				const FCompactPoseBoneIndex CI2 = BC2.MakeCompactPoseIndex(FMeshPoseBoneIndex(MeshIdx));
				if (CI2.IsValid()) { Output.Pose[CI2].SetRotation(Tmp.Pose[CI2].GetRotation()); }
			}
		}
		return true;
	}
}

// ---------------------------------------------------------------------------------------------------------------

FAnimInstanceProxy* UKizAnimInstance::CreateAnimInstanceProxy()
{
	return new FKizAnimProxy(this);
}

void UKizAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy)
{
	delete static_cast<FKizAnimProxy*>(InProxy);
}

void UKizAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	// Kullanıcı kararı (28.11): kız yerine Hemşire (ZombieFemale) mesh'i. İskelet ZombieFemale ise retarget edilmiş N_Kiz_* dizileri kullanılır.
	const USkeletalMeshComponent* MeshB = GetSkelMeshComponent();
	const USkeletalMesh* MeshAsset = MeshB ? MeshB->GetSkeletalMeshAsset() : nullptr;
	const bool bHemsire = MeshAsset && MeshAsset->GetPathName().Contains(TEXT("ZombieFemale"));
	BekleAnim = LoadObject<UAnimSequence>(nullptr, bHemsire ? TEXT("/Game/NurseAnim/N_Kiz_Bekle.N_Kiz_Bekle") : TEXT("/Game/KizAnim/Kiz_Bekle.Kiz_Bekle"));
	YuruAnim = LoadObject<UAnimSequence>(nullptr, bHemsire ? TEXT("/Game/NurseAnim/N_Kiz_YuruIP.N_Kiz_YuruIP") : TEXT("/Game/KizAnim/Kiz_YuruIP.Kiz_YuruIP"));
	KosAnim = LoadObject<UAnimSequence>(nullptr, bHemsire ? TEXT("/Game/NurseAnim/N_Kiz_KosIP.N_Kiz_KosIP") : TEXT("/Game/KizAnim/Kiz_KosIP.Kiz_KosIP"));
	if (!BekleAnim || !YuruAnim)
	{
		UE_LOG(LogTemp, Warning, TEXT("KizAnim: hareket animasyonlari yuklenemedi (bekle=%d yuru=%d kos=%d)"), BekleAnim ? 1 : 0, YuruAnim ? 1 : 0, KosAnim ? 1 : 0);
	}
}

void UKizAnimInstance::OlayAyarla(UAnimSequence* Anim, float Zaman)
{
	if (Anim)
	{
		if (OlayAnimlar[AktifSlot] != Anim)
		{
			const int32 Diger = 1 - AktifSlot;
			OlayAnimlar[Diger] = Anim;
			OlayAg[Diger] = 0.f;
			OlayHedef[Diger] = 1.f;
			OlayHedef[AktifSlot] = 0.f;
			AktifSlot = Diger;
		}
		OlayZaman[AktifSlot] = Zaman;
		OlayHedef[AktifSlot] = 1.f;
	}
	else
	{
		OlayHedef[0] = 0.f;
		OlayHedef[1] = 0.f;
	}
}

void UKizAnimInstance::JsAnimAyarla(const UAnimSequence* Seq, float Zaman)
{
	JsSeq = Seq;
	JsSeqZaman = Zaman;
}

void UKizAnimInstance::JsBasAyarla(bool bAktif, float Yaw, float Pitch, float Roll)
{
	bJsBas = bAktif;
	JsBasYaw = Yaw;
	JsBasPitch = Pitch;
	JsBasRoll = Roll;
}

void UKizAnimInstance::BakisiZorla(bool bAktif, float Yaw, float Pitch)
{
	bBakisZorla = bAktif;
	ZorlaYaw = Yaw;
	ZorlaPitch = Pitch;
}

void UKizAnimInstance::OlaylariIsle(float Dt)
{
	for (int32 i = 0; i < 2; ++i)
	{
		const bool bGiris = OlayHedef[i] > OlayAg[i];
		const float Sure = FMath::Max(0.05f, bGiris ? OlayGirisSn : OlayCikisSn);
		OlayAg[i] = FMath::FInterpConstantTo(OlayAg[i], OlayHedef[i], Dt, 1.f / Sure);
		if (OlayAg[i] <= 0.001f && OlayHedef[i] <= 0.f)
		{
			OlayAg[i] = 0.f;
			if (i != AktifSlot)
			{
				OlayAnimlar[i] = nullptr;
			}
		}
	}
}

void UKizAnimInstance::KareyiHazirla(FKizAnimKare& Out) const
{
	Out.bGecerli = BekleAnim != nullptr;
	Out.Bekle = BekleAnim;
	Out.Yuru = YuruAnim;
	Out.Kos = KosAnim;
	Out.BekleAg = BekleAg;
	Out.YuruAg = YuruAg;
	Out.KosAg = KosAg;
	Out.BekleZaman = BekleAnim ? FMath::Fmod(BekleZaman, FMath::Max(0.1f, BekleAnim->GetPlayLength())) : 0.f;
	Out.YuruZaman = YuruAnim ? FMath::Fmod(Faz, 1.f) * YuruAnim->GetPlayLength() : 0.f;
	Out.KosZaman = KosAnim ? FMath::Fmod(Faz, 1.f) * KosAnim->GetPlayLength() : 0.f;
	for (int32 i = 0; i < 2; ++i)
	{
		Out.OlayAnim[i] = OlayAnimlar[i];
		Out.OlayZaman[i] = OlayZaman[i];
		Out.OlayAg[i] = OlayAg[i];
	}
	Out.AktifSlot = AktifSlot;
	Out.BakisYaw = BakisYaw;
	Out.BakisPitch = BakisPitch;
	Out.BakisAg = (bJsBas || JsSeq.IsValid()) ? 0.f : (1.f - 0.85f * Smooth01(OlayAgirligi()));
	Out.JsSeq = JsSeq.Get();
	Out.JsSeqZaman = JsSeqZaman;
	Out.bJsBas = bJsBas;
	Out.JsYaw = JsBasYaw;
	Out.JsPitch = JsBasPitch;
	Out.JsRoll = JsBasRoll;
}

void UKizAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	APawn* Sahip = TryGetPawnOwner();
	if (!Sahip || DeltaSeconds <= KINDA_SMALL_NUMBER)
	{
		return;
	}
	const float Dt = FMath::Min(DeltaSeconds, 0.1f);
	ToplamZaman += Dt;

	// Hız: konum farkından (CMC kapalıyken kinematik yürüyüşü de yakalar). Işınlanmayı hız sayma.
	const FVector Konum = Sahip->GetActorLocation();
	if (bIlkKare)
	{
		OncekiKonum = Konum;
		bIlkKare = false;
	}
	const float Fark = (Konum - OncekiKonum).Size2D();
	OncekiKonum = Konum;
	float HamHiz = Fark / DeltaSeconds;
	if (Fark > 150.f)   // ışınlanma/sıçrama
	{
		HamHiz = HizPuruzsuz;
	}
	HizPuruzsuz = FMath::FInterpTo(HizPuruzsuz, FMath::Min(HamHiz, 1200.f), Dt, 12.f);
	const float Hiz = HizPuruzsuz;

	// Hareket ağırlıkları
	const float YuruMiktar = Smooth01((Hiz - GYuruBaslangic) / (GYuruTam - GYuruBaslangic));
	const float KosMiktar = KosAnim ? Smooth01((Hiz - GKosBaslangic) / (GKosTam - GKosBaslangic)) : 0.f;
	BekleAg = 1.f - YuruMiktar;
	YuruAg = YuruMiktar * (1.f - KosMiktar);
	KosAg = YuruMiktar * KosMiktar;
	BekleZaman += Dt;

	// Faz: gidilen yol / bir döngünün gerçek yolu -> ayaklar yerde kaymaz
	if (YuruAnim)
	{
		const float YuruDongu = GYuruCmSn * YuruAnim->GetPlayLength();
		const float KosDongu = KosAnim ? GKosCmSn * KosAnim->GetPlayLength() : YuruDongu;
		const float Dongu = FMath::Lerp(YuruDongu, KosDongu, KosMiktar);
		if (YuruMiktar > 0.01f && Dongu > 1.f)
		{
			Faz = FMath::Fmod(Faz + Hiz * Dt / Dongu, 1.f);
		}
	}

	OlaylariIsle(Dt);
	BakisiGuncelle(Dt, Konum, Hiz);
}

FString UKizAnimInstance::DurumOzeti() const
{
	return FString::Printf(TEXT("hiz %.0f bekle %.2f yuru %.2f kos %.2f faz %.2f olay %.2f bakis %.0f/%.0f"), HizPuruzsuz, BekleAg, YuruAg, KosAg, Faz,
		OlayAgirligi(), BakisYaw, BakisPitch);
}

void UKizAnimInstance::BakisiGuncelle(float Dt, const FVector& Konum, float Hiz)
{
	APawn* Sahip = TryGetPawnOwner();
	UWorld* W = GetWorld();
	if (!Sahip || !W)
	{
		return;
	}
	const FRotator ActorYonu(0.f, Sahip->GetActorRotation().Yaw, 0.f);
	USkeletalMeshComponent* Mesh = GetSkelMeshComponent();
	const FVector Bas = Mesh ? Mesh->GetSocketLocation(TEXT("head")) : Konum + FVector(0, 0, 57.f);
	const double Simdi = W->GetTimeSeconds();

	float YawHedef = 0.f, PitchHedef = 0.f;
	float Hiz2 = 6.f;   // bakışın döndüğü hız

	// A) Hareket yönüne önden bakış: hız yönü ile gövde yönü arasındaki açı (gövde geç döner, kafa önce)
	FVector Vel = Sahip->GetVelocity();
	Vel.Z = 0.f;
	if (Vel.Size() > 25.f)
	{
		const FVector Yerel = ActorYonu.UnrotateVector(Vel.GetSafeNormal());
		const float Aci = FMath::RadiansToDegrees(FMath::Atan2(Yerel.Y, Yerel.X));
		YawHedef = FMath::Clamp(Aci, -MaksBakisYaw, MaksBakisYaw);
	}

	// B) Yol köşesi: köşeye yaklaşırken dönülecek yeni yöne bak (yalnız sunucuda yapay zekâ var)
	if (const AAIController* AI = Cast<AAIController>(Sahip->GetController()))
	{
		if (const UPathFollowingComponent* PFC = AI->GetPathFollowingComponent())
		{
			if (PFC->GetStatus() == EPathFollowingStatus::Moving && PFC->GetPath().IsValid())
			{
				const TArray<FNavPathPoint>& Noktalar = PFC->GetPath()->GetPathPoints();
				const int32 Idx = PFC->GetNextPathIndex();
				if (Noktalar.IsValidIndex(Idx) && Noktalar.IsValidIndex(Idx + 1))
				{
					const FVector Kose = Noktalar[Idx].Location;
					const FVector Sonra = Noktalar[Idx + 1].Location;
					const float KoseMesafe = FVector::Dist2D(Konum, Kose);
					const FVector GelenYon = (Kose - Konum).GetSafeNormal2D();
					const FVector GidenYon = (Sonra - Kose).GetSafeNormal2D();
					const float DonusAci = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(GelenYon, GidenYon), -1.f, 1.f)));
					if (KoseMesafe < KoseOnBakisMesafesi && DonusAci > 25.f)
					{
						const FVector Yerel = ActorYonu.UnrotateVector((Sonra - Konum).GetSafeNormal2D());
						const float Aci = FMath::RadiansToDegrees(FMath::Atan2(Yerel.Y, Yerel.X));
						const float Oran = 1.f - KoseMesafe / KoseOnBakisMesafesi;   // köşeye yaklaştıkça artar
						YawHedef = FMath::Clamp(FMath::Lerp(YawHedef, Aci, FMath::Clamp(0.35f + Oran, 0.f, 1.f)), -MaksBakisYaw, MaksBakisYaw);
						Hiz2 = 8.f;
					}
				}
			}
		}
	}

	// C) Oyuncu: yakında/yanında/beliren oyuncuya kafayı çevir, kısa süre tut, sonra bırak
	if (Simdi - SonOyuncuTarama > 0.1)
	{
		SonOyuncuTarama = Simdi;
		float EnYakin = OyuncuBakisMesafesi;
		bool bBulundu = false, bBeliren = false;
		for (TActorIterator<APawn> It(W); It; ++It)
		{
			APawn* P = *It;
			if (!P || P == Sahip || P->IsHidden() || !P->GetPlayerState())
			{
				continue;
			}
			const FVector Hedef = P->GetPawnViewLocation();
			const FVector Yerel = ActorYonu.UnrotateVector(Hedef - Bas);
			const float Mesafe = Yerel.Size();
			const float Aci = FMath::RadiansToDegrees(FMath::Atan2(Yerel.Y, Yerel.X));
			// Beliren: kısa sürede çok yaklaştı ya da bir anda çok yakında
			float* Onceki = OncekiMesafe.Find(P);
			const bool bYaklasti = Onceki && (*Onceki - Mesafe) > 120.f;
			OncekiMesafe.Add(P, Mesafe);
			if (Mesafe < EnYakin && FMath::Abs(Aci) < 140.f)
			{
				EnYakin = Mesafe;
				GlanceYaw = FMath::Clamp(Aci, -MaksBakisYaw, MaksBakisYaw);
				GlancePitch = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Yerel.Z, FVector2D(Yerel.X, Yerel.Y).Size())), -MaksBakisPitch, MaksBakisPitch);
				bBulundu = true;
				bBeliren = bYaklasti || Mesafe < 280.f;
			}
		}
		if (bBulundu)
		{
			GlanceSon = Simdi;
			bGlanceYakin = bBeliren;
		}
	}
	if (Simdi - GlanceSon < 0.9)
	{
		YawHedef = GlanceYaw;
		PitchHedef = GlancePitch;
		Hiz2 = bGlanceYakin ? 14.f : 7.f;
	}

	// D) Canlı durma: çok hafif, yavaş baş salınımı (donuk durmasın)
	YawHedef += 3.5f * FMath::Sin(ToplamZaman * 0.55f) + 1.8f * FMath::Sin(ToplamZaman * 1.35f + 1.1f);
	PitchHedef += 1.8f * FMath::Sin(ToplamZaman * 0.7f + 0.4f);

	if (bBakisZorla)
	{
		YawHedef = ZorlaYaw;
		PitchHedef = ZorlaPitch;
		Hiz2 = 12.f;
	}
	YawHedef = FMath::Clamp(YawHedef, -MaksBakisYaw, MaksBakisYaw);
	PitchHedef = FMath::Clamp(PitchHedef, -MaksBakisPitch, MaksBakisPitch);

	BakisYaw = FMath::FInterpTo(BakisYaw, YawHedef, Dt, Hiz2);
	BakisPitch = FMath::FInterpTo(BakisPitch, PitchHedef, Dt, Hiz2);
}
