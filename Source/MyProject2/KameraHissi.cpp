#include "KameraHissi.h"

#include "Camera/CameraComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "OyunDurumu.h"

static TAutoConsoleVariable<float> CVarKameraDuvarPayi(TEXT("mahzen.kamera.duvarpayi"), 18.f,
	TEXT("Kameranin duvara en fazla yaklasabilecegi mesafe (cm)."));

static TAutoConsoleVariable<int32> CVarGovdeGizle(TEXT("mahzen.GovdemiGizle"), 1,
	TEXT("1: kendi govdemizi birinci sahis kamerasinda gizle. 0: goster."));

UKameraHissi::UKameraHissi()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

UKameraHissi* UKameraHissi::Bul(const APawn* Pawn)
{
	return Pawn ? Pawn->FindComponentByClass<UKameraHissi>() : nullptr;
}

UKameraHissi* UKameraHissi::Garanti(APawn* Pawn)
{
	if (!Pawn || !Pawn->IsLocallyControlled() || !Pawn->GetWorld() || Pawn->GetNetMode() == NM_DedicatedServer)
	{
		return nullptr;
	}
	if (UKameraHissi* Var = Bul(Pawn))
	{
		return Var;
	}
	UKameraHissi* C = NewObject<UKameraHissi>(Pawn, TEXT("KameraHissi"));
	C->RegisterComponent();
	return C;
}

void UKameraHissi::BeginPlay()
{
	Super::BeginPlay();
	if (const APawn* P = Cast<APawn>(GetOwner()))
	{
		Kamera = P->FindComponentByClass<UCameraComponent>();
	}
	if (!Kamera) { SetComponentTickEnabled(false); }
}

void UKameraHissi::EndPlay(const EEndPlayReason::Type Sebep)
{
	if (Kamera) { Kamera->ClearAdditiveOffset(); }
	if (Kamera && !SonDelta.IsNearlyZero()) { Kamera->SetRelativeLocation(Kamera->GetRelativeLocation() - SonDelta); }
	SonDelta = FVector::ZeroVector;
	Super::EndPlay(Sebep);
}

void UKameraHissi::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction)
{
	Super::TickComponent(DeltaTime, TickType, TickFunction);
	const APawn* P = Cast<APawn>(GetOwner());
	if (!P || !Kamera) { return; }
	DeltaTime = FMath::Min(DeltaTime, 0.1f);
	Zaman += DeltaTime;

	// Kendi govdemiz (kafa, gozler, omuz) birinci sahis kamerasina girmesin; golgesi kalir. Oyun disinda (olum, menu) gorunur.
	{
		const bool bGizle = CVarGovdeGizle.GetValueOnGameThread() > 0 && UOyunDurumu::Mod() == EOyunModu::Oynanis;
		if (const ACharacter* Govde = Cast<ACharacter>(P))
		{
			if (USceneComponent* Kok = Govde->GetMesh())
			{
				TArray<USceneComponent*> Parcalar;
				Kok->GetChildrenComponents(true, Parcalar);
				Parcalar.Add(Kok);
				for (USceneComponent* S : Parcalar)
				{
					UPrimitiveComponent* Pr = Cast<UPrimitiveComponent>(S);
					if (Pr && Pr->bOwnerNoSee != bGizle)
					{
						Pr->bCastHiddenShadow = true;
						Pr->SetOwnerNoSee(bGizle);
					}
				}
			}
		}
	}

	const bool bAktif = bAcik && UOyunDurumu::Mod() == EOyunModu::Oynanis;
	const ACharacter* Ch = Cast<ACharacter>(P);
	const bool bYerde = !Ch || !Ch->GetCharacterMovement() || Ch->GetCharacterMovement()->IsMovingOnGround();
	const float Hiz = bYerde ? static_cast<float>(P->GetVelocity().Size2D()) : 0.f;

	// yumuşatılmış hareket / koşu oranı
	const float HedefHareket = bAktif ? FMath::Clamp(Hiz / 220.f, 0.f, 1.f) : 0.f;
	const float HedefKosu = bAktif ? FMath::Clamp((Hiz - 230.f) / 140.f, 0.f, 1.f) : 0.f;
	Hareket = FMath::FInterpTo(Hareket, HedefHareket, DeltaTime, 6.f);
	Kosu = FMath::FInterpTo(Kosu, HedefKosu, DeltaTime, 4.f);

	// adım fazı: hıza bağlı (yürürken ~1.7 adım/sn, koşarken ~2.6)
	Faz += DeltaTime * FMath::Lerp(5.6f, 8.5f, Kosu) * Hareket;   // 06.12: ~1.8 adım/sn yürürken, ~2.7 koşarken (eskiden 3.3/5.3, çok hızlıydı)

	// iniş çökmesi: havadan yere değince kamera kısa süre iner
	if (bYerde && !bOncekiYerde) { Inis = FMath::Clamp(FMath::Abs(OncekiZ) / 900.f, 0.2f, 1.f); }
	bOncekiYerde = bYerde;
	OncekiZ = static_cast<float>(P->GetVelocity().Z);
	Inis = FMath::FInterpTo(Inis, 0.f, DeltaTime, 7.f);

	FVector Yeni = FVector::ZeroVector;
	// 06.12 "oyunun içinde hissetme" geçişi: önceki genlikler (0.55-1.05 cm) hissedilmeyecek kadar küçüktü.
	// Kamera dönüşü (roll/pitch) ekle: yürürken yalpalama, yana yürürken eğilme, ivmelenmede hafif öne eğilme.
	static float SLean = 0.f, SIvme = 0.f, SOncekiHizIleri = 0.f;
	float RollDeg = 0.f, PitchDeg = 0.f;
	if (bAktif)
	{
		const float Alfa = Siddet * Hareket;
		const float Genlik = FMath::Lerp(0.4f, 0.65f, Kosu);   // cm (06.12: dikey sallanma, kullanıcı isteğiyle iki kez kısıldı)
		Yeni.Z += FMath::Abs(FMath::Sin(Faz)) * -Genlik * Alfa + Genlik * 0.5f * Alfa;     // her adımda iner
		Yeni.Y += FMath::Sin(Faz) * Genlik * 0.10f * Alfa;                                   // yana salınım neredeyse yok
		// nefes: durağanken yavaş, kalıcı bir salınım (koşu sonrası daha belirgin)
		const float Nefes = (1.f - Hareket) * Siddet;
		Yeni.Z += FMath::Sin(Zaman * 1.15f) * 0.25f * Nefes;
		Yeni.Y += FMath::Sin(Zaman * 0.57f) * 0.12f * Nefes;
		Yeni.Z -= Inis * 6.f * Siddet;

		// yürürken yalpalama (adım fazıyla), her adımda küçük pitch çökmesi
		RollDeg += FMath::Sin(Faz) * FMath::Lerp(0.015f, 0.03f, Kosu) * Alfa;   // yan yalpalama neredeyse yok
		PitchDeg += (FMath::Abs(FMath::Sin(Faz)) - 0.5f) * -FMath::Lerp(0.14f, 0.22f, Kosu) * Alfa;   // her adımda dikey eğilme
		// yana yürürken eğilme + ivmelenmede öne/arkaya hafif eğim (hıza bağlı yumuşatılmış)
		const FVector Hv = P->GetVelocity();
		const float HizYan = static_cast<float>(FVector::DotProduct(Hv, P->GetActorRightVector()));
		const float HizIleri = static_cast<float>(FVector::DotProduct(Hv, P->GetActorForwardVector()));
		SLean = FMath::FInterpTo(SLean, FMath::Clamp(HizYan / 300.f, -1.f, 1.f), DeltaTime, 7.f);
		RollDeg += SLean * 1.4f * Siddet;
		const float Ivme = DeltaTime > KINDA_SMALL_NUMBER ? (HizIleri - SOncekiHizIleri) / DeltaTime : 0.f;
		SIvme = FMath::FInterpTo(SIvme, FMath::Clamp(Ivme, -1500.f, 1500.f), DeltaTime, 9.f);
		PitchDeg += FMath::Clamp(-SIvme * 0.0007f, -1.0f, 1.0f) * Siddet;
		SOncekiHizIleri = HizIleri;
	}
	else { SLean = 0.f; SIvme = 0.f; SOncekiHizIleri = 0.f; }
	Kamera->ClearAdditiveOffset();
	if (!FMath::IsNearlyZero(RollDeg, 0.01f) || !FMath::IsNearlyZero(PitchDeg, 0.01f))
	{
		Kamera->AddAdditiveOffset(FTransform(FRotator(PitchDeg, 0.f, RollDeg)), 0.f);
	}

	// Duvara yaslanınca kamera gövde merkezine doğru çekilir: duvarın arkası görünmez, ekran kararmaz.
	float Cekme = 0.f;
	FVector CekmeYonu = FVector::ZeroVector;
	const USceneComponent* Ust = Kamera->GetAttachParent();
	if (bAktif && Ust && GetWorld())
	{
		const FVector Istenen = Kamera->GetRelativeLocation() - SonDelta + Yeni;
		const FVector Merkez(0.f, 0.f, Istenen.Z);
		const FTransform Tr = Ust->GetComponentTransform();
		FCollisionQueryParams Q(SCENE_QUERY_STAT(KameraDuvar), false, P);
		FHitResult Carpma;
		if (GetWorld()->SweepSingleByChannel(Carpma, Tr.TransformPosition(Merkez), Tr.TransformPosition(Istenen), FQuat::Identity,
			ECC_Camera, FCollisionShape::MakeSphere(CVarKameraDuvarPayi.GetValueOnGameThread()), Q) && !Carpma.bStartPenetrating)
		{
			const FVector Fark = Tr.InverseTransformPosition(Carpma.Location) - Istenen;
			Cekme = static_cast<float>(Fark.Size());
			CekmeYonu = Fark.GetSafeNormal();
		}
	}
	// İçeri anında, dışarı yumuşak.
	DuvarCekme = Cekme >= DuvarCekme ? Cekme : FMath::FInterpTo(DuvarCekme, Cekme, DeltaTime, 8.f);
	if (!CekmeYonu.IsNearlyZero()) { DuvarYonu = CekmeYonu; }
	const FVector YeniDuvar = bAktif ? DuvarYonu * DuvarCekme : FVector::ZeroVector;
	Yeni += YeniDuvar;

	// göreli konuma delta olarak uygula
	Kamera->SetRelativeLocation(Kamera->GetRelativeLocation() - SonDelta + Yeni);
	SonDelta = Yeni;

	// koşarken hafif görüş genişlemesi (başka sistem FOV'u değiştirmişse dokunma)
	const float Mevcut = Kamera->FieldOfView;
	if (SonFov < 0.f || FMath::Abs(Mevcut - SonFov) < 0.6f)
	{
		if (SonFov < 0.f) { TabanFov = Mevcut; }
		const float Hedef = TabanFov + (bAktif ? Kosu * 8.f * Siddet : 0.f);
		const float Yeni_Fov = FMath::FInterpTo(Mevcut, Hedef, DeltaTime, 4.f);
		Kamera->SetFieldOfView(Yeni_Fov);
		SonFov = Yeni_Fov;
	}
	else
	{
		SonFov = -1.f;   // başkası değiştirdi; yeniden taban al
	}
}

static FAutoConsoleCommandWithWorldAndArgs GKameraHissiAc(TEXT("mahzen.kamera.hissi"),
	TEXT("mahzen.kamera.hissi <0|1>: yurume sallanmasi/nefes/kosu FOV ac-kapat."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
	{
		if (UKameraHissi* K = UKameraHissi::Bul(W ? UGameplayStatics::GetPlayerPawn(W, 0) : nullptr))
		{
			if (A.Num() > 0) { K->bAcik = FCString::Atoi(*A[0]) != 0; }
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GKameraHissiSiddet(TEXT("mahzen.kamera.siddet"),
	TEXT("mahzen.kamera.siddet <carpan>: kamera hissi siddeti (1 = varsayilan)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
	{
		if (UKameraHissi* K = UKameraHissi::Bul(W ? UGameplayStatics::GetPlayerPawn(W, 0) : nullptr))
		{
			if (A.Num() > 0) { K->Siddet = FMath::Clamp(FCString::Atof(*A[0]), 0.f, 3.f); }
		}
	}));
