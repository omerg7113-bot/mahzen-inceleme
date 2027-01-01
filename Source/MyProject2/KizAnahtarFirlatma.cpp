#include "KizAnahtarFirlatma.h"
#include "DisMekanYonetici.h"

#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "HalusinasyonBileseni.h"
#include "KizAnimInstance.h"
#include "Animation/AnimationAsset.h"
#include "Camera/CameraShakeBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EtkilesimSunucu.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "MyCharacter.h"
#include "Net/UnrealNetwork.h"
#include "OyunDurumu.h"
#include "OyunSonu.h"

namespace
{
	/** Anahtar Blueprint'i (bm_key). Bulunamazsa olay hiç başlamaz. */
	UClass* AnahtarSinifi()
	{
		static TWeakObjectPtr<UClass> Onbellek;
		if (!Onbellek.IsValid())
		{
			Onbellek = LoadClass<AActor>(nullptr, TEXT("/Game/bm_key.bm_key_C"));
		}
		return Onbellek.Get();
	}

	/** Test sahnesinin hedefi: sunucudaki yerel oyuncu (host); yoksa yaşayan ilk oyuncu. */
	APawn* TestOyuncusu(UWorld* W)
	{
		if (W)
		{
			if (const APlayerController* PC = W->GetFirstPlayerController())
			{
				if (APawn* P = PC->GetPawn())
				{
					return P;   // başlangıçta gizli olsa da hedeftir (test sahnesi oyun başlar başlamaz kurulsun)
				}
			}
			for (APawn* P : UEtkilesimSunucu::YasayanOyuncular(W))
			{
				if (P)
				{
					return P;
				}
			}
		}
		return nullptr;
	}

	/** Yerde (elde/envanterde değil) duran anahtar mı? */
	bool YerdeMi(const AActor* A)
	{
		if (!A || A->IsHidden() || A->GetAttachParentActor() || A->IsActorBeingDestroyed())
		{
			return false;
		}
		UStaticMeshComponent* M = A->FindComponentByClass<UStaticMeshComponent>();
		if (!M || !M->IsVisible() || M->GetCollisionEnabled() == ECollisionEnabled::NoCollision)
		{
			return false;
		}
		// Yerde sabit duran (fizik kapalı) ya da düşüp durulmuş (simülasyon açık, yavaş) anahtar.
		return !M->IsSimulatingPhysics() || M->GetPhysicsLinearVelocity().SizeSquared() < 100.f * 100.f;
	}
}

UKizAnahtarFirlatma::UKizAnahtarFirlatma()
{
	PrimaryComponentTick.bCanEverTick = true;
	// Aktörün kendi Tick'inden SONRA çalışsın: kızın Blueprint'i hareket/oynatma hızını yazdıktan sonra biz üstüne yazarız.
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
	SetIsReplicatedByDefault(true);

	YerdenAlAnim = TSoftObjectPtr<UAnimationAsset>(FSoftObjectPath(TEXT("/Game/KizAnim/Kiz_Egil.Kiz_Egil")));
	FirlatAnim = TSoftObjectPtr<UAnimationAsset>(FSoftObjectPath(TEXT("/Game/KizAnim/Kiz_Firlat.Kiz_Firlat")));
	KapiVurAnim = TSoftObjectPtr<UAnimationAsset>(FSoftObjectPath(TEXT("/Game/KizAnim/Kiz_Vur.Kiz_Vur")));
}

void UKizAnahtarFirlatma::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UKizAnahtarFirlatma, Asama);
}

void UKizAnahtarFirlatma::BeginPlay()
{
	Super::BeginPlay();
	// Hemşire mesh'i kullanılıyorsa retarget edilmiş dizilere geç (28.11).
	if (const USkeletalMeshComponent* KM = KizMesh())
	{
		if (const USkeletalMesh* SM = KM->GetSkeletalMeshAsset())
		{
			if (SM->GetPathName().Contains(TEXT("ZombieFemale")))
			{
				YerdenAlAnim = TSoftObjectPtr<UAnimationAsset>(FSoftObjectPath(TEXT("/Game/NurseAnim/N_Kiz_Egil.N_Kiz_Egil")));
				FirlatAnim = TSoftObjectPtr<UAnimationAsset>(FSoftObjectPath(TEXT("/Game/NurseAnim/N_Kiz_Firlat.N_Kiz_Firlat")));
				KapiVurAnim = TSoftObjectPtr<UAnimationAsset>(FSoftObjectPath(TEXT("/Game/NurseAnim/N_Kiz_Vur.N_Kiz_Vur")));
			}
		}
	}
	// Olay animasyonları önceden yüklensin (TickComponent'te .Get() kullanılıyor).
	YerdenAlAnim.LoadSynchronous();
	FirlatAnim.LoadSynchronous();
	KapiVurAnim.LoadSynchronous();
	BeginZamani = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	SonrakiIzin = GetWorld() ? GetWorld()->GetTimeSeconds() + (bTestModu ? 1.f : IlkBeklemeSn) : 0.0;
}

USkeletalMeshComponent* UKizAnahtarFirlatma::KizMesh() const
{
	const ACharacter* C = Cast<ACharacter>(GetOwner());
	return C ? C->GetMesh() : nullptr;
}

UStaticMeshComponent* UKizAnahtarFirlatma::AnahtarMesh() const
{
	return Anahtar ? Anahtar->FindComponentByClass<UStaticMeshComponent>() : nullptr;
}

void UKizAnahtarFirlatma::OnRep_Asama()
{
	AsamayiUygula();
}

void UKizAnahtarFirlatma::AsamaDegistir(EKizFirlatmaAsamasi Yeni)
{
	Asama = Yeni;
	AsamaBas = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	AsamayiUygula();
}

void UKizAnahtarFirlatma::AsamayiUygula()
{
	USkeletalMeshComponent* Mesh = KizMesh();
	if (!Mesh)
	{
		return;
	}

	YerelAsamaBas = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;

	if (Asama != EKizFirlatmaAsamasi::Yok && !bYakalandi)
	{
		// Ekranda görünmese de poz güncellensin (sunucu/uzaktaki kız dahil).
		OncekiAnimTick = static_cast<uint8>(Mesh->VisibilityBasedAnimTickOption);
		Mesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		bYakalandi = true;
	}

	// Olay animasyonlarını TickComponent KizAnimInstance'a bildirir. Burada yalnız olay bitişi:
	if (Asama == EKizFirlatmaAsamasi::Yok && bYakalandi)
	{
		Mesh->VisibilityBasedAnimTickOption = static_cast<EVisibilityBasedAnimTickOption>(OncekiAnimTick);
		if (UKizAnimInstance* Inst = Cast<UKizAnimInstance>(Mesh->GetAnimInstance()))
		{
			Inst->OlayAyarla(nullptr, 0.f);   // çapraz geçişle hareket animasyonuna (bekleme/yürüme) dön
		}
		bYakalandi = false;
	}
}

void UKizAnahtarFirlatma::Dondur()
{
	// Kızın Blueprint'i hareketsiz kalınca "sıkıştım" sanıp kızı rastgele yana kaydırıyor (SikismaSayaci -> Add Actor World Offset).
	// Olay ve test sahnesi sırasında kız bilerek duruyor: sayaç hep sıfırda tutulur.
	if (FProperty* P = GetOwner()->GetClass()->FindPropertyByName(TEXT("SikismaSayaci")))
	{
		if (FIntProperty* I = CastField<FIntProperty>(P))
		{
			I->SetPropertyValue_InContainer(GetOwner(), 0);
		}
	}
	if (ACharacter* C = Cast<ACharacter>(GetOwner()))
	{
		if (UCharacterMovementComponent* M = C->GetCharacterMovement())
		{
			M->StopMovementImmediately();
			if (M->MovementMode != MOVE_None)
			{
				OncekiMod = M->MovementMode;
				M->DisableMovement();
			}
		}
		if (AController* Ctl = C->GetController())
		{
			Ctl->StopMovement();
		}
	}
}

bool UKizAnahtarFirlatma::YonDon(const FVector& HedefKonum, float DeltaTime)
{
	AActor* Sahip = GetOwner();
	FVector Yon = HedefKonum - Sahip->GetActorLocation();
	Yon.Z = 0.f;
	if (Yon.IsNearlyZero())
	{
		return true;
	}
	FRotator R = Sahip->GetActorRotation();
	const float HedefYaw = Yon.Rotation().Yaw;
	R.Yaw = FMath::FixedTurn(R.Yaw, HedefYaw, DonusHizi * DeltaTime);
	Sahip->SetActorRotation(R);
	return FMath::Abs(FRotator::NormalizeAxis(R.Yaw - HedefYaw)) < 6.f;
}

bool UKizAnahtarFirlatma::Baslat(AActor* AnahtarAktor, APawn* HedefOyuncu)
{
	UWorld* W = GetWorld();
	if (!W || !GetOwner()->HasAuthority() || Mesgul() || !AnahtarAktor || !HedefOyuncu)
	{
		return false;
	}
	Anahtar = AnahtarAktor;
	Hedef = HedefOyuncu;
	bTutuyor = false;
	bFirlatildi = false;
	bSarsildi = false;
	bDuraYawVar = false;
	// Anahtara yaklaşırken kızın kapsülü anahtara takılmasın.
	if (UPrimitiveComponent* Kok = Cast<UPrimitiveComponent>(GetOwner()->GetRootComponent()))
	{
		Kok->IgnoreActorWhenMoving(Anahtar, true);
	}
	UE_LOG(LogTemp, Log, TEXT("KizAnahtar: basladi, anahtar %s, hedef %s"), *GetNameSafe(AnahtarAktor), *GetNameSafe(HedefOyuncu));
	AsamaDegistir(EKizFirlatmaAsamasi::Donus);
	return true;
}

void UKizAnahtarFirlatma::Birak()
{
	UStaticMeshComponent* M = AnahtarMesh();
	USkeletalMeshComponent* Mesh = KizMesh();
	if (!M || !Mesh || !Hedef)
	{
		return;
	}
	// Başlangıç: el konumu, ama kızın kapsülünün DIŞINDA (içinden başlarsa kapsüle çarpıp kısa düşer).
	FVector Basla = Mesh->GetSocketLocation(TEXT("hand_r"));
	{
		const FVector HedefGoz = this->Hedef->GetPawnViewLocation();
		const FVector Disari = (HedefGoz - GetOwner()->GetActorLocation()).GetSafeNormal2D();
		const float Yaricap = Cast<ACharacter>(GetOwner()) ? Cast<ACharacter>(GetOwner())->GetCapsuleComponent()->GetScaledCapsuleRadius() : 34.f;
		const FVector Merkez = GetOwner()->GetActorLocation();
		if ((Basla - Merkez).Size2D() < Yaricap + 14.f)
		{
			const float Z = Basla.Z;
			Basla = Merkez + Disari * (Yaricap + 14.f);
			Basla.Z = Z;
		}
	}
	Anahtar->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	Anahtar->SetActorLocation(Basla, false, nullptr, ETeleportType::TeleportPhysics);
	M->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	M->SetSimulatePhysics(true);
	M->SetEnableGravity(true);
	M->SetUseCCD(true);   // hızlı ince anahtar oyuncunun kapsülünün içinden geçmesin
	if (UPrimitiveComponent* Kok = Cast<UPrimitiveComponent>(GetOwner()->GetRootComponent()))
	{
		Kok->IgnoreActorWhenMoving(Anahtar, false);
	}
	// Uçuşta sönüm olmasın: hesaplanan yay tutsun (yere düşünce eski değerler geri gelir).
	OncekiLinDamping = M->GetLinearDamping();
	OncekiAngDamping = M->GetAngularDamping();
	M->SetLinearDamping(0.f);
	M->SetAngularDamping(0.05f);

	// Anahtar oyuncunun kapsülüne çarpabilsin (yüze isabet edip düşsün).
	M->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);

	// Hedef: oyuncunun gözü (kamera). Yürüyen oyuncuyu önden vur; HedefSapmaCm > 0 ise o kadar yana kaçır.
	const FVector GozHam = this->Hedef->GetPawnViewLocation();
	const float Ucus = FVector::Dist(Basla, GozHam) / FMath::Max(1.f, FirlatmaHiziCm);
	FVector Goz = GozHam + this->Hedef->GetVelocity() * Ucus * 0.9f;
	Goz.Z += HedefYukseklikCm;
	const FVector Ileri = (Goz - Basla).GetSafeNormal2D();
	const FVector Yan = FVector::CrossProduct(FVector::UpVector, Ileri);
	const float Isaret = FMath::RandBool() ? 1.f : -1.f;
	const FVector Son = Goz + Yan * HedefSapmaCm * Isaret;

	FVector Hiz = FVector::ZeroVector;
	const bool bOk = UGameplayStatics::SuggestProjectileVelocity(
		this, Hiz, Basla, Son, FirlatmaHiziCm, false, 0.f, GetWorld()->GetGravityZ(),
		ESuggestProjVelocityTraceOption::DoNotTrace);
	if (!bOk)
	{
		// Bu hızla erişilemiyor: düz doğrultuda biraz yukarı eğimli at.
		Hiz = (Son - Basla).GetSafeNormal() * FirlatmaHiziCm + FVector(0, 0, 200.f);
	}
	M->SetPhysicsLinearVelocity(Hiz);
	M->SetPhysicsAngularVelocityInDegrees(FVector(FMath::FRandRange(-360.f, 360.f), FMath::FRandRange(360.f, 900.f), FMath::FRandRange(-360.f, 360.f)));
	bFirlatildi = true;
	bTutuyor = false;
	bOncekiVar = false;
	UcusBas = GetWorld()->GetTimeSeconds();
	UE_LOG(LogTemp, Log, TEXT("KizAnahtar: firlatildi, hiz %.0f cm/sn, hedef mesafe %.0f cm"), Hiz.Size(), FVector::Dist(Basla, Son));
}

AActor* UKizAnahtarFirlatma::UygunAnahtarBul(float MinCm, float MaxCm) const
{
	UClass* Sinif = AnahtarSinifi();
	UWorld* W = GetWorld();
	if (!Sinif || !W)
	{
		return nullptr;
	}
	const FVector Kiz = GetOwner()->GetActorLocation();
	AActor* En = nullptr;
	float EnMesafe = TNumericLimits<float>::Max();
	for (TActorIterator<AActor> It(W, Sinif); It; ++It)
	{
		AActor* A = *It;
		if (!YerdeMi(A))
		{
			continue;
		}
		const FVector Fark = A->GetActorLocation() - Kiz;
		const float Yatay = Fark.Size2D();
		if (Yatay < MinCm || Yatay > MaxCm || FMath::Abs(Fark.Z) > 130.f)
		{
			continue;
		}
		if (Yatay < EnMesafe)
		{
			EnMesafe = Yatay;
			En = A;
		}
	}
	return En;
}

void UKizAnahtarFirlatma::Otomatik(double Simdi)
{
	UWorld* W = GetWorld();
	if (!bOtomatik || Simdi < SonrakiIzin || UOyunSonu::Aktif() || UOyunDurumu::BeklemedeMi() || ADisMekanYonetici::Bekliyor(GetWorld()))
	{
		return;
	}

	AActor* Key = UygunAnahtarBul(AnahtarMinCm, AnahtarMaxCm);
	if (!Key)
	{
		return;
	}
	const FVector Kiz = GetOwner()->GetActorLocation();
	APawn* EnIyi = nullptr;
	float EnMesafe = TNumericLimits<float>::Max();
	for (APawn* P : UEtkilesimSunucu::YasayanOyuncular(W))
	{
		if (!P || P->IsHidden())
		{
			continue;
		}
		const float D = FVector::Dist2D(P->GetActorLocation(), Kiz);
		if (D < OyuncuMinCm || D > OyuncuMaxCm || D >= EnMesafe)
		{
			continue;
		}
		FHitResult H;
		FCollisionQueryParams Param(SCENE_QUERY_STAT(KizAnahtarGorus), false, GetOwner());
		Param.AddIgnoredActor(P);
		if (W->LineTraceSingleByChannel(H, Kiz + FVector(0, 0, 80.f), P->GetPawnViewLocation(), ECC_Visibility, Param))
		{
			continue;
		}
		EnMesafe = D;
		EnIyi = P;
	}
	if (!EnIyi)
	{
		return;
	}
	// Uygun fırsat bulundu: olasılıkla başlat; olmazsa bir süre sorma.
	if (FMath::FRand() > OtomatikSans)
	{
		SonrakiIzin = Simdi + 10.0;
		return;
	}
	Baslat(Key, EnIyi);
}

void UKizAnahtarFirlatma::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UWorld* W = GetWorld();
	AActor* Sahip = GetOwner();
	if (!W || !Sahip)
	{
		return;
	}

	// Her makinede: olay animasyonunu KizAnimInstance'a zamana göre bildir (çapraz geçişi o yönetir; kızın Blueprint'i ezemez).
	if (Asama != EKizFirlatmaAsamasi::Yok)
	{
		if (USkeletalMeshComponent* Mesh = KizMesh())
		{
			if (UKizAnimInstance* Inst = Cast<UKizAnimInstance>(Mesh->GetAnimInstance()))
			{
				const float Gecen = static_cast<float>(W->GetTimeSeconds() - YerelAsamaBas);
				UAnimSequence* Egil = Cast<UAnimSequence>(YerdenAlAnim.Get());
				UAnimSequence* Firlat = Cast<UAnimSequence>(FirlatAnim.Get());
				if (Asama == EKizFirlatmaAsamasi::YerdenAlma)
				{
					Inst->OlayAyarla(Egil, FMath::Min(Gecen * AlmaHizi, Egil ? Egil->GetPlayLength() : 1.5f));
				}
				else if (Asama == EKizFirlatmaAsamasi::Hedefe)
				{
					Inst->OlayAyarla(Egil, Egil ? Egil->GetPlayLength() : 1.5f);   // taşıma pozunu tut
				}
				else if (Asama == EKizFirlatmaAsamasi::Firlatma)
				{
					Inst->OlayAyarla(Firlat, FMath::Min(Gecen * FirlatmaHizi, Firlat ? Firlat->GetPlayLength() : 1.4f));
				}
				else if (Asama == EKizFirlatmaAsamasi::KapiVur)
				{
					// Vuruş döngüsü: zamana göre kendini tekrarlar (dikişsiz kapanan animasyon).
					if (UAnimSequence* Vur = Cast<UAnimSequence>(KapiVurAnim.Get()))
					{
						float AnimZ = 0.f, Faz = 0.f;
						int32 Dongu = 0;
						bool bVuruyor = false;
						KapiKalibi(Gecen, AnimZ, Faz, Dongu, bVuruyor);
						Inst->OlayAyarla(Vur, AnimZ);
					}
				}
			}
			else
			{
				static bool bUyarildi = false;
				if (!bUyarildi)
				{
					bUyarildi = true;
					UE_LOG(LogTemp, Warning, TEXT("KizAnahtar: kizin mesh'inde KizAnimInstance yok, olay animasyonlari oynamayacak"));
				}
			}
			// Teşhis: eğilme gerçekten oluyor mu (kızın merkezine göre baş ve sağ el yüksekliği).
			static double SonAnimLog = 0.0;
			const double Gercek = FPlatformTime::Seconds();
			if (Sahip->HasAuthority() && Gercek - SonAnimLog > 0.35)
			{
				SonAnimLog = Gercek;
				const float Z0 = Sahip->GetActorLocation().Z;
				UE_LOG(LogTemp, Log, TEXT("KizAnahtar anim: asama %d t=%.2f bas %.0f el %.0f"), static_cast<int32>(Asama),
					W->GetTimeSeconds() - YerelAsamaBas, Mesh->GetSocketLocation(TEXT("head")).Z - Z0,
					Mesh->GetSocketLocation(TEXT("hand_r")).Z - Z0);
			}
		}
	}

	if (!Sahip->HasAuthority())
	{
		return;
	}

	const double Simdi = W->GetTimeSeconds();

	// Oyun başında kızın ilk modunun kalan süresini kısalt (BP BeginPlay'i kalansure'u kurduktan hemen sonra).
	if (!bIlkModAyarlandi && IlkModSuresiSn > 0.f && Simdi - BeginZamani > 0.4)
	{
		bIlkModAyarlandi = true;
		if (FIntProperty* P = CastField<FIntProperty>(Sahip->GetClass()->FindPropertyByName(TEXT("kalansure"))))
		{
			const int32 Eski = P->GetPropertyValue_InContainer(Sahip);
			const int32 Yeni = FMath::Max(1, FMath::RoundToInt(IlkModSuresiSn));
			if (Eski > Yeni)
			{
				P->SetPropertyValue_InContainer(Sahip, Yeni);
				if (FIntProperty* B = CastField<FIntProperty>(Sahip->GetClass()->FindPropertyByName(TEXT("SayacBaslangicDegeri"))))
				{
					B->SetPropertyValue_InContainer(Sahip, Yeni);
				}
				UE_LOG(LogTemp, Log, TEXT("KizAnahtar: ilk mod suresi %d sn -> %d sn"), Eski, Yeni);
			}
		}
	}

	if (Asama == EKizFirlatmaAsamasi::Yok)
	{
		if (bTestModu)
		{
			TestSahnesiGuncelle(Simdi, DeltaTime);
		}
		else if (Simdi - SonKontrol >= 0.5)
		{
			SonKontrol = Simdi;
			Otomatik(Simdi);
			if (Asama == EKizFirlatmaAsamasi::Yok)
			{
				KapiOtomatik(Simdi);
			}
		}
	}

	// Uçuş sırasında (olay bitmiş olsa da) yaklaşınca kamerayı salla.
	if (bFirlatildi && !bSarsildi && Anahtar && Hedef)
	{
		// İki kare arasında yol alan anahtarın gözden en yakın geçtiği nokta (düşük kare hızında eşik atlanmasın).
		const FVector AnahtarKonum = Anahtar->GetActorLocation();
		const FVector Gozum = Hedef->GetPawnViewLocation();
		const float D = FMath::PointDistToSegment(Gozum, bOncekiVar ? OncekiAnahtarKonum : AnahtarKonum, AnahtarKonum);
		OncekiAnahtarKonum = AnahtarKonum;
		bOncekiVar = true;
		if (D < SarsintiMesafeCm)
		{
			bSarsildi = true;
			// İsabet: anahtarın hızını kes, yüzün önünde düşsün.
			if (UStaticMeshComponent* Vurulan = AnahtarMesh())
			{
				Vurulan->SetPhysicsLinearVelocity(Vurulan->GetPhysicsLinearVelocity() * 0.12f + FVector(0.f, 0.f, 60.f));
				Vurulan->SetPhysicsAngularVelocityInDegrees(FVector(FMath::FRandRange(-120.f, 120.f), FMath::FRandRange(-120.f, 120.f), FMath::FRandRange(-120.f, 120.f)));
			}
			if (APlayerController* PC = Cast<APlayerController>(Hedef->GetController()))
			{
				if (const AMyCharacter* Kiz = Cast<AMyCharacter>(Sahip))
				{
					if (Kiz->SarsintiSinifi)
					{
						PC->ClientStartCameraShake(Kiz->SarsintiSinifi, SarsintiSiddeti);
					}
				}
			}
			UE_LOG(LogTemp, Log, TEXT("KizAnahtar: anahtar oyuncuya %.0f cm yaklasti, kamera sallandi"), D);
		}
		if (Simdi - UcusBas > 1.5)
		{
			if (UStaticMeshComponent* M = AnahtarMesh())
			{
				M->SetLinearDamping(OncekiLinDamping);
				M->SetAngularDamping(OncekiAngDamping);
			}
			bFirlatildi = false;
			Anahtar = nullptr;
			Hedef = nullptr;
		}
	}

	if (Asama == EKizFirlatmaAsamasi::Yok)
	{
		return;
	}

	Dondur();

	// Teşhis: kız Donus dışında bir aşamada beklenmedik şekilde yer değiştirirse (ışınlanma) logla.
	{
		static FVector OncekiKiz = FVector::ZeroVector;
		static bool bOncekiKizVar = false;
		const FVector Simdiki = Sahip->GetActorLocation();
		if (bOncekiKizVar && Asama != EKizFirlatmaAsamasi::Donus && Asama != EKizFirlatmaAsamasi::KapiYaklas && FVector::Dist(Simdiki, OncekiKiz) > 30.f)
		{
			UE_LOG(LogTemp, Warning, TEXT("KizAnahtar: UYARI kiz asama %d'de %.0f cm yer degistirdi"), static_cast<int32>(Asama), FVector::Dist(Simdiki, OncekiKiz));
		}
		OncekiKiz = Simdiki;
		bOncekiKizVar = true;
	}

	const double T = Simdi - AsamaBas;
	const bool bKapiFaz = Asama == EKizFirlatmaAsamasi::KapiYaklas || Asama == EKizFirlatmaAsamasi::KapiVur;
	const bool bGecersiz = bKapiFaz ? (!Kapi.IsValid() || !Hedef || Hedef->IsActorBeingDestroyed())
									: (!Anahtar || !Hedef || Hedef->IsActorBeingDestroyed());
	if (bGecersiz)
	{
		AsamaDegistir(EKizFirlatmaAsamasi::Yok);
		if (ACharacter* C = Cast<ACharacter>(Sahip))
		{
			C->GetCharacterMovement()->SetMovementMode(OncekiMod);
		}
		return;
	}

	switch (Asama)
	{
	case EKizFirlatmaAsamasi::Donus:
	{
		// Eli tam anahtarın üstüne gelecek noktaya yürü, sonra anahtara dön.
		const FVector Kendi = Sahip->GetActorLocation();
		FVector AnahtaraYon = Anahtar->GetActorLocation() - Kendi;
		AnahtaraYon.Z = 0.f;
		if (!bDuraYawVar)
		{
			// Duruş yönü başta BİR kez sabitlenir (her karede yeniden hesaplanırsa durak kayar, kız bir türlü varamaz).
			DuraYaw = AnahtaraYon.Rotation().Yaw;
			bDuraYawVar = true;
		}
		const float AnahtarYaw = DuraYaw;
		FVector Durak = Anahtar->GetActorLocation() - FRotator(0.f, AnahtarYaw, 0.f).RotateVector(FVector(AlmaIleriCm, AlmaYanCm, 0.f));
		Durak.Z = Kendi.Z;
		FVector DuraGit = Durak - Kendi;
		DuraGit.Z = 0.f;
		const float Mesafe = DuraGit.Size();

		FRotator R = Sahip->GetActorRotation();
		const float BakisYaw = Mesafe > 25.f ? DuraGit.Rotation().Yaw : AnahtarYaw;
		R.Yaw = FMath::FixedTurn(R.Yaw, BakisYaw, DonusHizi * DeltaTime);
		Sahip->SetActorRotation(R);
		if (Mesafe > 12.f && FMath::Abs(FRotator::NormalizeAxis(R.Yaw - BakisYaw)) < 50.f)
		{
			const float Adim = FMath::Min(Mesafe, YaklasmaHizi * DeltaTime);
			Sahip->SetActorLocation(Kendi + DuraGit.GetSafeNormal() * Adim, true);
		}
		const bool bVardi = Mesafe <= 12.f && FMath::Abs(FRotator::NormalizeAxis(R.Yaw - AnahtarYaw)) < 10.f;
		if (bVardi || T > 2.5)
		{
			AsamaDegistir(EKizFirlatmaAsamasi::YerdenAlma);
		}
		break;
	}

	case EKizFirlatmaAsamasi::YerdenAlma:
	{
		const float Kavrama = KavramaSn / FMath::Max(0.2f, AlmaHizi);
		if (!bTutuyor && T >= Kavrama)
		{
			UStaticMeshComponent* M = AnahtarMesh();
			USkeletalMeshComponent* Mesh = KizMesh();
			if (M && Mesh)
			{
				M->SetSimulatePhysics(false);
				M->SetCollisionEnabled(ECollisionEnabled::NoCollision);   // elde dururken kimseye çarpmasın
				Anahtar->AttachToComponent(Mesh,
					FAttachmentTransformRules(EAttachmentRule::SnapToTarget, EAttachmentRule::SnapToTarget, EAttachmentRule::KeepWorld, false),
					TEXT("hand_r"));
				Anahtar->SetActorRelativeLocation(ElKonum);
				Anahtar->SetActorRelativeRotation(ElDonus);
				bTutuyor = true;
			}
		}
		float Sure = 2.3f;
		if (const UAnimationAsset* A = YerdenAlAnim.Get())
		{
			Sure = A->GetPlayLength();
		}
		if (T >= Sure / FMath::Max(0.2f, AlmaHizi))
		{
			AsamaDegistir(EKizFirlatmaAsamasi::Hedefe);
		}
		break;
	}

	case EKizFirlatmaAsamasi::Hedefe:
		if ((YonDon(Hedef->GetActorLocation(), DeltaTime) && T > 0.35) || T > 1.5)
		{
			AsamaDegistir(EKizFirlatmaAsamasi::Firlatma);
		}
		break;

	case EKizFirlatmaAsamasi::Firlatma:
		YonDon(Hedef->GetActorLocation(), DeltaTime);
		if (!bFirlatildi && T >= BirakmaSn / FMath::Max(0.5f, FirlatmaHizi))
		{
			Birak();
		}
		if (T >= FirlatmaSuresiSn / FMath::Max(0.5f, FirlatmaHizi))
		{
			AsamaDegistir(EKizFirlatmaAsamasi::Yok);
			if (ACharacter* C = Cast<ACharacter>(Sahip))
			{
				C->GetCharacterMovement()->SetMovementMode(OncekiMod);
			}
			SonrakiIzin = Simdi + (bTestModu ? TestTekrarSn : BeklemeSn);
		}
		break;

	case EKizFirlatmaAsamasi::KapiYaklas:
	{
		// Kapının önündeki durağa yürü, sonra kapıya dön.
		const FVector Kendi = Sahip->GetActorLocation();
		FVector DuraGit = KapiDurak - Kendi;
		DuraGit.Z = 0.f;
		const float Mesafe = DuraGit.Size();
		FRotator R = Sahip->GetActorRotation();
		const float BakisYaw = Mesafe > 25.f ? DuraGit.Rotation().Yaw : KapiBakisYaw;
		R.Yaw = FMath::FixedTurn(R.Yaw, BakisYaw, DonusHizi * DeltaTime);
		Sahip->SetActorRotation(R);
		if (Mesafe > 12.f && FMath::Abs(FRotator::NormalizeAxis(R.Yaw - BakisYaw)) < 50.f)
		{
			// Durak kapıya çok yakın (kapsül kapıya hafif gömülür): son metrelerde çarpışma taramasını kapat.
			const float Adim = FMath::Min(Mesafe, YaklasmaHizi * DeltaTime);
			Sahip->SetActorLocation(Kendi + DuraGit.GetSafeNormal() * Adim, Mesafe > 90.f);
		}
		const bool bVardi = Mesafe <= 14.f && FMath::Abs(FRotator::NormalizeAxis(R.Yaw - KapiBakisYaw)) < 8.f;
		if (bVardi || T > 5.0)
		{
			KapiVurusSayisi = 0;
			SonVurusDongusu = -1;
			KapiVurusHedef = FMath::RandRange(FMath::Min(KapiVurusMin, KapiVurusMax), FMath::Max(KapiVurusMin, KapiVurusMax));
			AsamaDegistir(EKizFirlatmaAsamasi::KapiVur);
		}
		break;
	}

	case EKizFirlatmaAsamasi::KapiVur:
	{
		// Kapıya dönük kal; her döngüde (1.2 s / KapiHizi) vuruş anında ses + sayaç.
		FRotator R = Sahip->GetActorRotation();
		R.Yaw = FMath::FixedTurn(R.Yaw, KapiBakisYaw, DonusHizi * DeltaTime);
		Sahip->SetActorRotation(R);
		float AnimZ = 0.f, Faz = 0.f;
		int32 Dongu = -1;
		bool bVuruyor = false;
		KapiKalibi(static_cast<float>(T), AnimZ, Faz, Dongu, bVuruyor);
		const float VurusAni = 0.09f;   // Kiz_Vur: kapıya temas anı
		if (bVuruyor && Faz >= VurusAni && Dongu != SonVurusDongusu)
		{
			SonVurusDongusu = Dongu;
			++KapiVurusSayisi;
			KapiSesiCal();
		}
		if (KapiVurusSayisi >= KapiVurusHedef && (!bVuruyor || Faz >= 0.2f))
		{
			AsamaDegistir(EKizFirlatmaAsamasi::Yok);
			if (ACharacter* C = Cast<ACharacter>(Sahip))
			{
				C->GetCharacterMovement()->SetMovementMode(OncekiMod);
			}
			KapiSonrakiIzin = Simdi + KapiBeklemeSn;
			if (bTestModu)
			{
				SonrakiIzin = Simdi + 2.5;   // test sahnesinde kısa aradan sonra yeniden vursun
			}
		}
		break;
	}

	default:
		break;
	}
}

void UKizAnahtarFirlatma::TestAnahtarlariUret()
{
	UWorld* W = GetWorld();
	AActor* Sahip = GetOwner();
	UClass* Sinif = AnahtarSinifi();
	if (!W || !Sahip || !Sinif)
	{
		return;
	}
	// Eski test anahtarlarını temizle (elde tutulanlara dokunma).
	for (TWeakObjectPtr<AActor>& Eski : TestAnahtarlari)
	{
		if (AActor* A = Eski.Get())
		{
			if (!A->GetAttachParentActor())
			{
				A->Destroy();
			}
		}
	}
	TestAnahtarlari.Reset();
	for (TWeakObjectPtr<AActor>& Atilan : TestAtilanlar)
	{
		if (AActor* A = Atilan.Get())
		{
			if (!A->GetAttachParentActor())
			{
				A->Destroy();
			}
		}
	}
	TestAtilanlar.Reset();

	// Oyuncuya doğru bak: anahtarlar kızın önünde (oyuncu tarafında) yay şeklinde dizilir.
	APawn* Oyuncu = TestOyuncusu(W);
	const FVector Kiz = Sahip->GetActorLocation();
	FVector Ileri = Oyuncu ? (Oyuncu->GetActorLocation() - Kiz) : Sahip->GetActorForwardVector();
	Ileri.Z = 0.f;
	Ileri = Ileri.GetSafeNormal();

	const int32 Adet = FMath::Clamp(TestAnahtarSayisi, 1, 30);
	FCollisionQueryParams Param(SCENE_QUERY_STAT(KizAnahtarTestZemin), false, Sahip);
	for (int32 i = 0; i < Adet; ++i)
	{
		const float Oran = Adet > 1 ? static_cast<float>(i) / (Adet - 1) : 0.5f;
		const float Aci = FMath::Lerp(-60.f, 60.f, Oran);
		const float Mesafe = 85.f + (i % 2) * 28.f;
		FVector Konum = Kiz + FRotator(0.f, Aci, 0.f).RotateVector(Ileri) * Mesafe;
		FHitResult H;
		if (W->LineTraceSingleByChannel(H, Konum + FVector(0, 0, 100.f), Konum - FVector(0, 0, 300.f), ECC_Visibility, Param))
		{
			Konum = H.ImpactPoint + FVector(0, 0, 3.f);
		}
		FActorSpawnParameters SP;
		SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AActor* Key = W->SpawnActor<AActor>(Sinif, Konum, FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f), SP);
		if (!Key)
		{
			continue;
		}
		Key->SetActorHiddenInGame(false);
		if (UStaticMeshComponent* M = Key->FindComponentByClass<UStaticMeshComponent>())
		{
			M->SetVisibility(true);
			M->SetSimulatePhysics(false);
			M->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			// Kız komşu anahtarlara takılmasın (yanlarından geçerek asıl anahtara yaklaşır).
			M->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		}
		TestAnahtarlari.Add(Key);
	}
	UE_LOG(LogTemp, Log, TEXT("KizAnahtar: test anahtarlari dizildi (%d adet)"), TestAnahtarlari.Num());
}

bool UKizAnahtarFirlatma::TestSahnesiKur()
{
	UWorld* W = GetWorld();
	ACharacter* Kiz = Cast<ACharacter>(GetOwner());
	if (!W || !Kiz)
	{
		return false;
	}
	ACharacter* Oyuncu = Cast<ACharacter>(TestOyuncusu(W));
	if (!Oyuncu)
	{
		return false;
	}

	const float KizYari = Kiz->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const float OyuncuAyakZ = Oyuncu->GetActorLocation().Z - Oyuncu->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FVector Goz = Oyuncu->GetPawnViewLocation();
	const float BakisYaw = Oyuncu->GetControlRotation().Yaw;
	FCollisionQueryParams Param(SCENE_QUERY_STAT(KizAnahtarTestKur), false, Kiz);
	Param.AddIgnoredActor(Oyuncu);

	// Önce oyuncunun baktığı yöne, olmazsa çevresine bak: zemin aynı kat, görüş açık, kız sığıyor.
	static const float YawFarklari[] = {0.f, 30.f, -30.f, 60.f, -60.f, 90.f, -90.f, 120.f, -120.f, 150.f, -150.f, 180.f};
	for (const float Fark : YawFarklari)
	{
		const FVector Yon = FRotator(0.f, BakisYaw + Fark, 0.f).Vector();
		for (float Mesafe = TestMesafeCm; Mesafe >= 380.f; Mesafe -= 40.f)
		{
			const FVector Aday = Oyuncu->GetActorLocation() + Yon * Mesafe;
			FHitResult H;
			if (!W->LineTraceSingleByChannel(H, Aday + FVector(0, 0, 120.f), Aday - FVector(0, 0, 400.f), ECC_Visibility, Param))
			{
				continue;
			}
			if (FMath::Abs(H.ImpactPoint.Z - OyuncuAyakZ) > 40.f)
			{
				continue;
			}
			const FVector Zemin = H.ImpactPoint;
			FHitResult H2;
			if (W->LineTraceSingleByChannel(H2, Goz, Zemin + FVector(0, 0, 100.f), ECC_Visibility, Param))
			{
				continue;
			}
			const FCollisionShape Kapsul = FCollisionShape::MakeCapsule(40.f, KizYari);
			if (W->OverlapBlockingTestByChannel(Zemin + FVector(0, 0, KizYari + 4.f), FQuat::Identity, ECC_Visibility, Kapsul, Param))
			{
				continue;
			}
			Kiz->SetActorLocation(Zemin + FVector(0, 0, KizYari + 2.f), false, nullptr, ETeleportType::TeleportPhysics);
			FVector Bak = Oyuncu->GetActorLocation() - Kiz->GetActorLocation();
			Bak.Z = 0.f;
			Kiz->SetActorRotation(FRotator(0.f, Bak.Rotation().Yaw, 0.f));
			TestKizKonumu = Kiz->GetActorLocation();
			TestKizDonusu = Kiz->GetActorRotation();
			TestAnahtarlariUret();
			UE_LOG(LogTemp, Log, TEXT("KizAnahtar: TEST SAHNESI kuruldu, kiz oyuncunun %.0f cm uzaginda"), Mesafe);
			return true;
		}
	}
	UE_LOG(LogTemp, Warning, TEXT("KizAnahtar: TEST SAHNESI icin uygun yer bulunamadi"));
	return false;
}

void UKizAnahtarFirlatma::TestSahnesiGuncelle(double Simdi, float DeltaTime)
{
	UWorld* W = GetWorld();
	AActor* Sahip = GetOwner();
	if (!W || !Sahip)
	{
		return;
	}

	// Zararsız kız: öldürme mesafesi 0 (kızın Blueprint'i her yeniden yazsa da biz her karede sıfırlıyoruz) ve yerinde durur.
	if (FProperty* P = Sahip->GetClass()->FindPropertyByName(TEXT("OlumMesafesiBP")))
	{
		if (FFloatProperty* F = CastField<FFloatProperty>(P))
		{
			F->SetPropertyValue_InContainer(Sahip, 0.f);
		}
		else if (FDoubleProperty* D = CastField<FDoubleProperty>(P))
		{
			D->SetPropertyValue_InContainer(Sahip, 0.0);
		}
	}
	Dondur();

	APawn* Oyuncu = TestOyuncusu(W);
	if (!Oyuncu)
	{
		return;
	}

	if (!bSahneKuruldu)
	{
		if (UOyunSonu::Aktif() || UOyunDurumu::BeklemedeMi())
		{
			static double SonBekleLog = 0.0;
			if (FPlatformTime::Seconds() - SonBekleLog > 3.0)
			{
				SonBekleLog = FPlatformTime::Seconds();
				UE_LOG(LogTemp, Log, TEXT("KizAnahtar: test sahnesi bekliyor (oyun sonu=%d, beklemede=%d)"), UOyunSonu::Aktif() ? 1 : 0, UOyunDurumu::BeklemedeMi() ? 1 : 0);
			}
			return;
		}
		if (bTestKapi ? TestKapiSahnesiKur() : TestSahnesiKur())
		{
			bSahneKuruldu = true;
			SonrakiIzin = Simdi + 1.5;
		}
		return;
	}

	if (bTestKapi)
	{
		// Kapı sahnesi: kız kapının önünde; süre dolunca (tekrar tekrar) vurur.
		if (Simdi >= SonrakiIzin)
		{
			AActor* K = TestKapi.Get();
			if (!K)
			{
				bSahneKuruldu = false;   // kapı kayboldu: sahneyi yeniden kur
				return;
			}
			SonrakiIzin = Simdi + 1.0;
			Sahip->SetActorHiddenInGame(false);   // kız görünür kalsın (BP başlangıçta gizliyor)
			KapiBaslat(K, Oyuncu);
		}
		return;
	}

	YonDon(Oyuncu->GetActorLocation(), DeltaTime);
	if (Simdi < SonrakiIzin)
	{
		return;
	}

	// Sıradaki test anahtarı: kızın yakınındaki en yakın.
	const FVector Kiz = Sahip->GetActorLocation();
	AActor* Key = nullptr;
	float En = TNumericLimits<float>::Max();
	for (const TWeakObjectPtr<AActor>& Aday : TestAnahtarlari)
	{
		AActor* A = Aday.Get();
		if (!YerdeMi(A))
		{
			continue;
		}
		const float D = FVector::Dist2D(A->GetActorLocation(), Kiz);
		if (D < 450.f && D < En)
		{
			En = D;
			Key = A;
		}
	}
	if (Key)
	{
		SahneYenilemeZamani = 0.0;
		// Fırlatılacak anahtar listeden çıkar (yere düşünce tekrar seçilmesin, kız oyuncuya doğru yürümesin).
		TestAnahtarlari.RemoveAll([Key](const TWeakObjectPtr<AActor>& A) { return A.Get() == Key; });
		TestAtilanlar.Add(Key);
		Baslat(Key, Oyuncu);
		return;
	}
	// Anahtarlar bitti: kısa bir aradan sonra yenisini diz.
	if (SahneYenilemeZamani <= 0.0)
	{
		SahneYenilemeZamani = Simdi + 4.0;
	}
	if (Simdi >= SahneYenilemeZamani)
	{
		SahneYenilemeZamani = 0.0;
		TestAnahtarlariUret();
		SonrakiIzin = Simdi + 1.0;
	}
}

void UKizAnahtarFirlatma::TestCalistir(UWorld* Dunya)
{
	if (!Dunya || Dunya->GetNetMode() == NM_Client)
	{
		return;
	}
	AMyCharacter* Kiz = nullptr;
	for (TActorIterator<AMyCharacter> It(Dunya); It; ++It)
	{
		Kiz = *It;
		break;
	}
	UKizAnahtarFirlatma* B = Kiz ? Kiz->FindComponentByClass<UKizAnahtarFirlatma>() : nullptr;
	if (!B)
	{
		UE_LOG(LogTemp, Warning, TEXT("KizAnahtar test: kizda UKizAnahtarFirlatma bileseni yok"));
		return;
	}
	APawn* Oyuncu = nullptr;
	float EnMesafe = TNumericLimits<float>::Max();
	for (APawn* P : UEtkilesimSunucu::YasayanOyuncular(Dunya))
	{
		const float D = FVector::Dist2D(P->GetActorLocation(), Kiz->GetActorLocation());
		if (P && D < EnMesafe)
		{
			EnMesafe = D;
			Oyuncu = P;
		}
	}
	AActor* Key = B->UygunAnahtarBul(0.f, 260.f);
	if (!Key)
	{
		// Yakında anahtar yok: en yakın anahtarı kızın önüne getir.
		UClass* Sinif = AnahtarSinifi();
		float EnYakin = TNumericLimits<float>::Max();
		if (Sinif)
		{
			for (TActorIterator<AActor> It(Dunya, Sinif); It; ++It)
			{
				const float D = FVector::Dist(It->GetActorLocation(), Kiz->GetActorLocation());
				if (YerdeMi(*It) && D < EnYakin)
				{
					EnYakin = D;
					Key = *It;
				}
			}
		}
		if (!Key && Sinif)
		{
			// Sahnede kullanılabilir (görünür) anahtar yok: test için yeni bir tane üret.
			FActorSpawnParameters SP;
			SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Key = Dunya->SpawnActor<AActor>(Sinif, Kiz->GetActorLocation() + FVector(0, 0, 50.f), FRotator::ZeroRotator, SP);
			if (Key)
			{
				Key->SetActorHiddenInGame(false);
				if (UStaticMeshComponent* M = Key->FindComponentByClass<UStaticMeshComponent>())
				{
					M->SetVisibility(true);
					M->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
					M->SetSimulatePhysics(false);
				}
			}
		}
		if (Key)
		{
			Key->SetActorHiddenInGame(false);
			if (UStaticMeshComponent* M = Key->FindComponentByClass<UStaticMeshComponent>())
			{
				M->SetVisibility(true);
				M->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			}
			FVector Nokta = Kiz->GetActorLocation() + Kiz->GetActorForwardVector() * 110.f;
			FHitResult H;
			FCollisionQueryParams Param(SCENE_QUERY_STAT(KizAnahtarTest), false, Kiz);
			if (Dunya->LineTraceSingleByChannel(H, Nokta + FVector(0, 0, 100.f), Nokta - FVector(0, 0, 300.f), ECC_Visibility, Param))
			{
				Nokta = H.ImpactPoint + FVector(0, 0, 4.f);
			}
			Key->SetActorLocation(Nokta, false, nullptr, ETeleportType::ResetPhysics);
			if (UStaticMeshComponent* M = Key->FindComponentByClass<UStaticMeshComponent>())
			{
				M->SetPhysicsLinearVelocity(FVector::ZeroVector);
			}
		}
	}
	if (!Key || !Oyuncu)
	{
		UE_LOG(LogTemp, Warning, TEXT("KizAnahtar test: anahtar (%s) ya da oyuncu (%s) bulunamadi"), *GetNameSafe(Key), *GetNameSafe(Oyuncu));
		return;
	}
	B->Baslat(Key, Oyuncu);
}

static FAutoConsoleCommandWithWorld GKizAnahtarTest(
	TEXT("mahzen.test.firlat"),
	TEXT("Kiz yerdeki bir anahtari alip en yakin oyuncuya firlatir (sartlari atlar)."),
	FConsoleCommandWithWorldDelegate::CreateStatic(&UKizAnahtarFirlatma::TestCalistir));

// ---------------------------------------------------------------------------------------------------------------
// MÜHÜRLÜ KAPIYA VURMA
// ---------------------------------------------------------------------------------------------------------------
namespace
{
	/** Sahnedeki tüm kapılar (bp_kapı); 10 sn'de bir yenilenir. */
	const TArray<TWeakObjectPtr<AActor>>& KapilariAl(UWorld* W)
	{
		static TArray<TWeakObjectPtr<AActor>> Liste;
		static TWeakObjectPtr<UWorld> Dunya;
		static double SonYenileme = -100.0;
		const double Simdi = FPlatformTime::Seconds();
		if (Dunya.Get() != W || Simdi - SonYenileme > 10.0)
		{
			Dunya = W;
			SonYenileme = Simdi;
			Liste.Reset();
			if (W)
			{
				for (TActorIterator<AActor> It(W); It; ++It)
				{
					// Sınıf adı "bp_kapı_C": Türkçe harf aramamak için önekle bak (KapiAcici ile aynı).
					if (It->GetClass()->GetName().StartsWith(TEXT("bp_kap")))
					{
						Liste.Add(*It);
					}
				}
			}
		}
		return Liste;
	}

	bool KapiBool(const AActor* A, const TCHAR* Ad)
	{
		if (A)
		{
			if (const FBoolProperty* P = FindFProperty<FBoolProperty>(A->GetClass(), Ad))
			{
				return P->GetPropertyValue_InContainer(A);
			}
		}
		return false;
	}
}

bool UKizAnahtarFirlatma::KapiGeometri(const AActor* KapiAktor, FVector& Merkez, FVector& Normal)
{
	const UStaticMeshComponent* M = KapiAktor ? KapiAktor->FindComponentByClass<UStaticMeshComponent>() : nullptr;
	if (!M || !M->GetStaticMesh())
	{
		return false;
	}
	Merkez = M->Bounds.Origin;
	// Kapı levhasının normali: yerel kutunun en ince ekseni.
	const FVector E = M->GetStaticMesh()->GetBounds().BoxExtent * M->GetComponentScale();
	const FTransform T = M->GetComponentTransform();
	int32 Eksen = 0;
	float Min = E.X;
	if (E.Y < Min) { Min = E.Y; Eksen = 1; }
	if (E.Z < Min) { Min = E.Z; Eksen = 2; }
	Normal = T.GetUnitAxis(Eksen == 0 ? EAxis::X : (Eksen == 1 ? EAxis::Y : EAxis::Z));
	Normal.Z = 0.f;
	if (!Normal.Normalize())
	{
		return false;
	}
	return true;
}

bool UKizAnahtarFirlatma::KapiBaslat(AActor* KapiAktor, APawn* HedefOyuncu)
{
	UWorld* W = GetWorld();
	AActor* Sahip = GetOwner();
	FVector Merkez, Normal;
	if (!W || !Sahip || !Sahip->HasAuthority() || Mesgul() || !KapiAktor || !HedefOyuncu || !KapiGeometri(KapiAktor, Merkez, Normal))
	{
		return false;
	}
	const FVector Kiz = Sahip->GetActorLocation();
	const float Taraf = FVector::DotProduct(Kiz - Merkez, Normal) >= 0.f ? 1.f : -1.f;
	FVector Durak = Merkez + Normal * Taraf * KapiDurakCm;
	Durak.Z = Kiz.Z;
	KapiDurak = Durak;
	FVector Bak = Merkez - Durak;
	Bak.Z = 0.f;
	KapiBakisYaw = Bak.Rotation().Yaw;
	Kapi = KapiAktor;
	Hedef = HedefOyuncu;
	Anahtar = nullptr;
	bFirlatildi = false;
	UE_LOG(LogTemp, Log, TEXT("KizAnahtar: kapiya vurma basladi, kapi %s, hedef %s"), *GetNameSafe(KapiAktor), *GetNameSafe(HedefOyuncu));
	AsamaDegistir(EKizFirlatmaAsamasi::KapiYaklas);
	return true;
}

void UKizAnahtarFirlatma::KapiSesiCal()
{
	if (!Hedef)
	{
		return;
	}
	const int32 Varyant = FMath::RandRange(1, 3);
	if (UHalusinasyonBileseni* B = Hedef->FindComponentByClass<UHalusinasyonBileseni>())
	{
		// Client RPC: ses YALNIZ bu oyuncunun makinesinde çalar (diğer oyuncular duymaz).
		B->ClientKapiVurmaSesi(Varyant, KapiSesSiddeti);
	}
	// Diğer yaşayan oyuncular da vuruşu duyar: aynı (mevcut) Client RPC, yalnız daha fazla alıcıya. Ses her istemcide kızın o oyuncuya göre yönünden çalar.
	if (UWorld* Dunya = GetWorld())
	{
		for (APawn* Diger : UEtkilesimSunucu::YasayanOyuncular(Dunya))
		{
			if (!Diger || Diger == Hedef)
			{
				continue;
			}
			if (UHalusinasyonBileseni* DB = Diger->FindComponentByClass<UHalusinasyonBileseni>())
			{
				DB->ClientKapiVurmaSesi(Varyant, KapiSesSiddetiDiger);
			}
		}
	}
	UE_LOG(LogTemp, Log, TEXT("KizAnahtar: kapi vurusu %d/%d (ses -> %s ve diger oyuncular)"), KapiVurusSayisi, KapiVurusHedef, *GetNameSafe(Hedef));
}

void UKizAnahtarFirlatma::KapiOtomatik(double Simdi)
{
	UWorld* W = GetWorld();
	if (!bKapiOtomatik || bTestModu || !W || Simdi < KapiSonrakiIzin || UOyunSonu::Aktif() || UOyunDurumu::BeklemedeMi() || ADisMekanYonetici::Bekliyor(W))
	{
		return;
	}
	const FVector Kiz = GetOwner()->GetActorLocation();
	for (const TWeakObjectPtr<AActor>& Z : KapilariAl(W))
	{
		AActor* K = Z.Get();
		if (!K || !KapiBool(K, TEXT("bMuhurlenmis")))
		{
			continue;
		}
		FVector Merkez, Normal;
		if (!KapiGeometri(K, Merkez, Normal) || FVector::Dist2D(Kiz, Merkez) > KapiAramaMesafesi || FMath::Abs(Merkez.Z - Kiz.Z) > 200.f)
		{
			continue;
		}
		const float KizYan = FVector::DotProduct(Kiz - Merkez, Normal);
		APawn* EnYakin = nullptr;
		float EnMesafe = TNumericLimits<float>::Max();
		for (APawn* P : UEtkilesimSunucu::YasayanOyuncular(W))
		{
			if (!P || P->IsHidden())
			{
				continue;
			}
			const FVector PK = P->GetActorLocation();
			const float D = FVector::Dist2D(PK, Merkez);
			if (D > KapiOyuncuMesafesi || FMath::Abs(PK.Z - Merkez.Z) > 250.f)
			{
				continue;
			}
			// Kapının KARŞI tarafında olmalı (kızla aynı tarafta değil).
			if (KizYan * FVector::DotProduct(PK - Merkez, Normal) >= 0.f)
			{
				continue;
			}
			if (D < EnMesafe)
			{
				EnMesafe = D;
				EnYakin = P;
			}
		}
		if (EnYakin && KapiBaslat(K, EnYakin))
		{
			return;
		}
	}
}

void UKizAnahtarFirlatma::TestKapiCalistir(UWorld* Dunya)
{
	if (!Dunya || Dunya->GetNetMode() == NM_Client)
	{
		return;
	}
	AMyCharacter* Kiz = nullptr;
	for (TActorIterator<AMyCharacter> It(Dunya); It; ++It)
	{
		Kiz = *It;
		break;
	}
	UKizAnahtarFirlatma* B = Kiz ? Kiz->FindComponentByClass<UKizAnahtarFirlatma>() : nullptr;
	APawn* Oyuncu = TestOyuncusu(Dunya);
	if (!B || !Oyuncu)
	{
		UE_LOG(LogTemp, Warning, TEXT("KizAnahtar kapi testi: kiz bileseni (%d) ya da oyuncu (%d) yok"), B ? 1 : 0, Oyuncu ? 1 : 0);
		return;
	}
	// Oyuncuya en yakın kapı.
	AActor* En = nullptr;
	float EnMesafe = TNumericLimits<float>::Max();
	for (const TWeakObjectPtr<AActor>& Z : KapilariAl(Dunya))
	{
		AActor* K = Z.Get();
		if (!K)
		{
			continue;
		}
		const float D = FVector::Dist(K->GetActorLocation(), Oyuncu->GetActorLocation());
		if (D < EnMesafe)
		{
			EnMesafe = D;
			En = K;
		}
	}
	FVector Merkez, Normal;
	if (!En || !KapiGeometri(En, Merkez, Normal))
	{
		UE_LOG(LogTemp, Warning, TEXT("KizAnahtar kapi testi: kapi bulunamadi"));
		return;
	}
	// Kızı kapının, oyuncunun OLMADIĞI yüzüne 260 cm uzağa koy.
	const float OyuncuYan = FVector::DotProduct(Oyuncu->GetActorLocation() - Merkez, Normal) >= 0.f ? 1.f : -1.f;
	FVector Nokta = Merkez - Normal * OyuncuYan * 260.f;
	FHitResult H;
	FCollisionQueryParams Param(SCENE_QUERY_STAT(KizAnahtarKapiTest), false, Kiz);
	Param.AddIgnoredActor(Oyuncu);
	const float Yari = Kiz->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	if (Dunya->LineTraceSingleByChannel(H, Nokta + FVector(0, 0, 120.f), Nokta - FVector(0, 0, 400.f), ECC_Visibility, Param))
	{
		Nokta = H.ImpactPoint;
	}
	Kiz->SetActorLocation(Nokta + FVector(0, 0, Yari + 2.f), false, nullptr, ETeleportType::TeleportPhysics);
	FVector Bak = Merkez - Kiz->GetActorLocation();
	Bak.Z = 0.f;
	Kiz->SetActorRotation(FRotator(0.f, Bak.Rotation().Yaw, 0.f));
	B->KapiBaslat(En, Oyuncu);
}

static FAutoConsoleCommandWithWorld GKapiVurTest(
	TEXT("mahzen.test.kapivur"),
	TEXT("Kizi oyuncuya en yakin kapinin karsi yuzune koyup kapiya vurdurur (kapi muhurlu olmasa da)."),
	FConsoleCommandWithWorldDelegate::CreateStatic(&UKizAnahtarFirlatma::TestKapiCalistir));

bool UKizAnahtarFirlatma::TestKapiSahnesiKur()
{
	UWorld* W = GetWorld();
	ACharacter* Kiz = Cast<ACharacter>(GetOwner());
	ACharacter* Oyuncu = Cast<ACharacter>(TestOyuncusu(W));
	if (!W || !Kiz || !Oyuncu)
	{
		return false;
	}
	const FVector PKonum = Oyuncu->GetActorLocation();
	const FVector Goz = Oyuncu->GetPawnViewLocation();
	const FVector BakisYonu = FRotator(0.f, Oyuncu->GetControlRotation().Yaw, 0.f).Vector();
	FCollisionQueryParams Param(SCENE_QUERY_STAT(KizAnahtarKapiSahne), false, Kiz);
	Param.AddIgnoredActor(Oyuncu);

	// Kapı seç: önümüzde (bakış koni içinde), görünür, 4.5-15 m; yoksa en yakın herhangi biri.
	AActor* Secilen = nullptr;
	float EnIyi = TNumericLimits<float>::Max();
	for (int32 Gecis = 0; Gecis < 2 && !Secilen; ++Gecis)
	{
		for (const TWeakObjectPtr<AActor>& Z : KapilariAl(W))
		{
			AActor* K = Z.Get();
			FVector Merkez, Normal;
			if (!K || !KapiGeometri(K, Merkez, Normal) || FMath::Abs(Merkez.Z - PKonum.Z) > 200.f)
			{
				continue;
			}
			const float D = FVector::Dist2D(PKonum, Merkez);
			if (Gecis == 0)
			{
				const FVector Yon = (Merkez - PKonum).GetSafeNormal2D();
				const float Aci = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Yon, BakisYonu), -1.f, 1.f)));
				if (D < 450.f || D > 1500.f || Aci > 50.f)
				{
					continue;
				}
				FHitResult H;
				if (W->LineTraceSingleByChannel(H, Goz, Merkez, ECC_Visibility, Param) && H.GetActor() != K)
				{
					continue;   // arada duvar var
				}
			}
			else if (D > 2500.f)
			{
				continue;
			}
			if (D < EnIyi)
			{
				EnIyi = D;
				Secilen = K;
			}
		}
	}
	if (!Secilen)
	{
		UE_LOG(LogTemp, Warning, TEXT("KizAnahtar: kapi sahnesi icin kapi bulunamadi"));
		return false;
	}
	FVector Merkez, Normal;
	KapiGeometri(Secilen, Merkez, Normal);
	// Kız kapının OYUNCUYA bakan yüzünde dursun (vuruşları görelim); sığmazsa öbür yüz.
	const float OyuncuYan = FVector::DotProduct(PKonum - Merkez, Normal) >= 0.f ? 1.f : -1.f;
	const float KizYari = Kiz->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	for (const float Yan : {OyuncuYan, -OyuncuYan})
	{
		FVector Nokta = Merkez + Normal * Yan * (KapiDurakCm + 140.f);
		FHitResult H;
		if (!W->LineTraceSingleByChannel(H, Nokta + FVector(0, 0, 120.f), Nokta - FVector(0, 0, 400.f), ECC_Visibility, Param))
		{
			continue;
		}
		Nokta = H.ImpactPoint;
		const FCollisionShape Kapsul = FCollisionShape::MakeCapsule(38.f, KizYari);
		if (W->OverlapBlockingTestByChannel(Nokta + FVector(0, 0, KizYari + 4.f), FQuat::Identity, ECC_Visibility, Kapsul, Param))
		{
			continue;
		}
		Kiz->SetActorLocation(Nokta + FVector(0, 0, KizYari + 2.f), false, nullptr, ETeleportType::TeleportPhysics);
		FVector Bak = Merkez - Kiz->GetActorLocation();
		Bak.Z = 0.f;
		Kiz->SetActorRotation(FRotator(0.f, Bak.Rotation().Yaw, 0.f));
		Kiz->SetActorHiddenInGame(false);
		TestKapi = Secilen;
		UE_LOG(LogTemp, Log, TEXT("KizAnahtar: TEST KAPI SAHNESI kuruldu: kapi %s, oyuncuya %.0f cm, kiz kapinin %s yuzunde"),
			*GetNameSafe(Secilen), EnIyi, Yan == OyuncuYan ? TEXT("oyuncu") : TEXT("karsi"));
		return true;
	}
	UE_LOG(LogTemp, Warning, TEXT("KizAnahtar: kapi sahnesinde kiz icin yer bulunamadi (%s)"), *GetNameSafe(Secilen));
	return false;
}

void UKizAnahtarFirlatma::KapiKalibi(float Gecen, float& AnimZamani, float& Faz, int32& DonguNo, bool& bVuruyor) const
{
	const UAnimSequence* VurAnim = Cast<UAnimSequence>(KapiVurAnim.Get());
	const float L = FMath::Max(0.1f, VurAnim ? VurAnim->GetPlayLength() : 0.6f);   // tek vuruşluk döngü
	const float Zaman = FMath::Max(0.f, Gecen) * KapiHizi;
	const float Grup = 3.f * L + KapiDuraklamaSn;
	const int32 GrupNo = FMath::FloorToInt(Zaman / Grup);
	const float Ic = Zaman - GrupNo * Grup;
	bVuruyor = Ic < 3.f * L;
	if (bVuruyor)
	{
		const int32 Sira = FMath::Min(2, FMath::FloorToInt(Ic / L));
		Faz = Ic - Sira * L;
		DonguNo = GrupNo * 3 + Sira;
	}
	else
	{
		Faz = 0.f;   // dinlenme pozu: kol hazır, bir sonraki üçlüyü bekler
		DonguNo = -1;
	}
	AnimZamani = Faz;
}
