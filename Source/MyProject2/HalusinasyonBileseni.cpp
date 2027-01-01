#include "HalusinasyonBileseni.h"
#include "AudioFunctionLibrary.h"

#include "Animation/AnimationAsset.h"
#include "Components/CapsuleComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HalusinasyonKiz.h"
#include "HalusinasyonYonetici.h"
#include "Kismet/GameplayStatics.h"
#include "MahzenHarita.h"
#include "Materials/MaterialInterface.h"
#include "MyCharacter.h"
#include "Sound/SoundBase.h"

namespace
{
	/**
	 * Konum, harita taramasında "koridor" bölgesi mi (oda değil)? Tarama "N. kat koridoru" adını yalnız etiketsiz
	 * (oda hedef noktası içermeyen) bölgelere verir; odalar "N. Kat Ofis" vb. adlanır.
	 * Harita henüz hazır değilse (ya da menü haritasında) false: emin değilsek göstermeyiz.
	 */
	bool KoridorMu(UWorld* Dunya, const FVector& Konum)
	{
		const UMahzenHaritaAltSistemi* Harita = Dunya ? Dunya->GetSubsystem<UMahzenHaritaAltSistemi>() : nullptr;
		if (!Harita || !Harita->Hazir())
		{
			return false;
		}
		const int32 Bolge = Harita->BolgeNo(Konum);
		return Bolge != INDEX_NONE && Harita->BolgeAdi(Bolge).Contains(TEXT("koridoru"));
	}
}

UHalusinasyonBileseni::UHalusinasyonBileseni()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.1f;
	// Client/Server RPC'ler için bileşen çoğaltılır (sahte kızın kendisi ASLA çoğaltılmaz).
	SetIsReplicatedByDefault(true);

	Ses = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Audio/Uretilen/Halusinasyon_Ugultu.Halusinasyon_Ugultu")));
	Materyal = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Halusinasyon/M_HalusinasyonKiz.M_HalusinasyonKiz")));
	KizMesh = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(TEXT("/Game/blueprint/walk-relaxed-loop-378936.walk-relaxed-loop-378936")));
	KizAnim = TSoftObjectPtr<UAnimationAsset>(FSoftObjectPath(TEXT("/Game/blueprint/walk-relaxed-loop-378936_Anim_walk-relaxed-loop-378936.walk-relaxed-loop-378936_Anim_walk-relaxed-loop-378936")));
}

bool UHalusinasyonBileseni::YerelMi() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	return Pawn && Pawn->IsLocallyControlled() && GetWorld() && !GetWorld()->IsNetMode(NM_DedicatedServer);
}

void UHalusinasyonBileseni::BeginPlay()
{
	Super::BeginPlay();
}

void UHalusinasyonBileseni::ClientIste_Implementation(int32 IstekNo)
{
	if (!bEtkin || !YerelMi() || !GetWorld())
	{
		// Bu makinede gösterilemez: sunucuya hemen "olmadı" de, başka oyuncu denensin.
		ServerSonuc(IstekNo, false);
		return;
	}
	BekleyenIstek = IstekNo;
	BekleSonu = GetWorld()->GetTimeSeconds() + ZamanAsimiSn;
}

void UHalusinasyonBileseni::ClientKapiVurmaSesi_Implementation(int32 Varyant, float Siddet)
{
	// Yalnız bu oyuncunun makinesinde çalışır (Client RPC): kızın vurduğu kapının içindeki oyuncuya yüksek, 2B ses.
	if (!YerelMi() || !GetWorld())
	{
		return;
	}
	const FString Yol = FString::Printf(TEXT("/Game/Audio/Uretilen/Kapi_Vurma_%d.Kapi_Vurma_%d"), FMath::Clamp(Varyant, 1, 3), FMath::Clamp(Varyant, 1, 3));
	if (USoundBase* KapiSesi = LoadObject<USoundBase>(nullptr, *Yol))
	{
		// Kızın bu oyuncuya göre YÖNÜNDEN çal (sağ/sol/arka/yukarı/aşağı); kız bulunamazsa eski 2B ses.
		const AActor* Yerel = GetOwner();
		const AMyCharacter* Kiz = nullptr;
		float EnYakin = TNumericLimits<float>::Max();
		for (TActorIterator<AMyCharacter> It(GetWorld()); It; ++It)
		{
			if (!*It || It->IsHidden())
			{
				continue;
			}
			const float D = Yerel ? FVector::DistSquared(It->GetActorLocation(), Yerel->GetActorLocation()) : 0.f;
			if (D < EnYakin)
			{
				EnYakin = D;
				Kiz = *It;
			}
		}
		if (Kiz)
		{
			UAudioFunctionLibrary::PlaySoundFromWorldDirection(GetWorld(), KapiSesi, Kiz->GetActorLocation() + FVector(0.f, 0.f, 90.f), FMath::Max(0.f, Siddet), 90.f, 260.f, 0.04f, 3000.f);
		}
		else
		{
			UGameplayStatics::PlaySound2D(GetWorld(), KapiSesi, FMath::Max(0.f, Siddet));
		}
	}
}

void UHalusinasyonBileseni::ServerSonuc_Implementation(int32 IstekNo, bool bBasarili)
{
	if (UWorld* Dunya = GetWorld())
	{
		if (UHalusinasyonYonetici* Yonetici = Dunya->GetSubsystem<UHalusinasyonYonetici>())
		{
			Yonetici->SonucAl(IstekNo, bBasarili);
		}
	}
}

void UHalusinasyonBileseni::SonucBildir(bool bBasarili)
{
	const int32 No = BekleyenIstek;
	BekleyenIstek = 0;
	if (No != 0)
	{
		ServerSonuc(No, bBasarili);
	}
}

void UHalusinasyonBileseni::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (BekleyenIstek == 0)
	{
		return;
	}
	if (!bEtkin || !YerelMi() || !GetWorld())
	{
		SonucBildir(false);
		return;
	}

	if (GetWorld()->GetTimeSeconds() > BekleSonu)
	{
		UE_LOG(LogTemp, Log, TEXT("Halusinasyon: istek %d zaman asimi, dogru an gelmedi"), BekleyenIstek);
		SonucBildir(false);
		return;
	}

	FVector Zemin, Goz;
	if (NoktaBul(false, Zemin, Goz))
	{
		Uret(Zemin, Goz);
		SonucBildir(true);
	}
}

bool UHalusinasyonBileseni::ZorlaTetikle(bool bUzun)
{
	if (!YerelMi() || Aktif.IsValid())
	{
		return false;
	}
	FVector Zemin, Goz;
	if (!NoktaBul(true, Zemin, Goz))
	{
		UE_LOG(LogTemp, Log, TEXT("Halusinasyon: zorla tetik — uygun yer bulunamadi"));
		return false;
	}
	Uret(Zemin, Goz, bUzun);
	return true;
}

bool UHalusinasyonBileseni::NoktaBul(bool bZorla, FVector& OutZemin, FVector& OutGoz) const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	UWorld* Dunya = GetWorld();
	const APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (!Dunya || !PC || Pawn->IsHidden())
	{
		return false;
	}

	FVector Goz;
	FRotator Bakis;
	PC->GetPlayerViewPoint(Goz, Bakis);

	// Doğru an gelmediğinde NEDEN gelmediğini 4 sn'de bir logla (ayar/teşhis için).
	static double SonRedLogu = -100.0;
	auto Red = [&](const TCHAR* Sebep)
	{
		const double Simdi = FPlatformTime::Seconds();   // gerçek zaman: dünya saatleri PIE'de/oturumlar arası tutarsız
		if (!bZorla && Simdi - SonRedLogu > 4.0)
		{
			SonRedLogu = Simdi;
			UE_LOG(LogTemp, Log, TEXT("Halusinasyon: dogru an degil — %s (konum %.0f,%.0f eğim %.0f)"), Sebep,
				Pawn->GetActorLocation().X, Pawn->GetActorLocation().Y, FRotator::NormalizeAxis(Bakis.Pitch));
		}
		return false;
	};

	// 1) KORİDORDA mı (oda değil)?
	if (!bZorla && !KoridorMu(Dunya, Pawn->GetActorLocation()))
	{
		return Red(TEXT("bolge koridor degil"));
	}

	// 2) KARŞIYA bakıyor mu? Eğim küçük olmalı (yere/tavana değil).
	if (!bZorla && FMath::Abs(FRotator::NormalizeAxis(Bakis.Pitch)) > MaxEgimDerece)
	{
		return Red(TEXT("yere/tavana bakiyor"));
	}

	FVector Ileri = Bakis.Vector();
	Ileri.Z = 0.f;
	if (Ileri.SizeSquared() < 0.04f)
	{
		// Neredeyse dik yukarı/aşağı bakıyor: yatay yön için gövdenin yönünü kullan (zorla modunda).
		Ileri = Pawn->GetActorForwardVector();
		Ileri.Z = 0.f;
	}
	if (!Ileri.Normalize())
	{
		return false;
	}
	const FVector Sag(-Ileri.Y, Ileri.X, 0.f);

	FCollisionQueryParams Param(SCENE_QUERY_STAT(HalusinasyonNokta), false, Pawn);
	Param.AddIgnoredActor(GetOwner());
	FHitResult H;

	if (!bZorla)
	{
		// 3) Dar yer: iki yanda da yakın duvar var (koridor).
		if (KoridorYanMesafeCm > 0.f)
		{
			const bool bSol = Dunya->LineTraceSingleByChannel(H, Goz, Goz - Sag * KoridorYanMesafeCm, ECC_Visibility, Param);
			const bool bSag = Dunya->LineTraceSingleByChannel(H, Goz, Goz + Sag * KoridorYanMesafeCm, ECC_Visibility, Param);
			if (!(bSol && bSag))
			{
				return Red(TEXT("yanlarda duvar yok (genis alan)"));
			}
		}
		// 4) Önü açık: duvara bakmıyor, koridorun boyunca bakıyor.
		if (Dunya->LineTraceSingleByChannel(H, Goz, Goz + Ileri * MinIleriAcikCm, ECC_Visibility, Param))
		{
			return Red(TEXT("onu kapali (duvara/kapiya bakiyor)"));
		}
	}

	// 4b) Koridorun EKSENİNE bakıyor (çapraz değil): yan duvarların uzaklığı bakış boyunca değişmemeli.
	// Çapraz bakışta bir yan duvar yaklaşır/uzaklaşır; böyle bir anda sahte kız "karşıdan düz" görünmez.
	if (!bZorla)
	{
		constexpr float YanMenzil = 700.f;
		constexpr float IleriOrnek = 400.f;
		constexpr float ParalelTolerans = 40.f;
		const FVector Goz2 = Goz + Ileri * IleriOrnek;
		for (const float Yon : { -1.f, 1.f })
		{
			const bool b0 = Dunya->LineTraceSingleByChannel(H, Goz, Goz + Sag * Yon * YanMenzil, ECC_Visibility, Param);
			const float D0 = b0 ? H.Distance : -1.f;
			const bool b1 = Dunya->LineTraceSingleByChannel(H, Goz2, Goz2 + Sag * Yon * YanMenzil, ECC_Visibility, Param);
			const float D1 = b1 ? H.Distance : -1.f;
			if (b0 != b1 || (b0 && FMath::Abs(D0 - D1) > ParalelTolerans))
			{
				return Red(TEXT("koridor eksenine bakmiyor (capraz)"));
			}
		}
	}

	// Ayak seviyesi: kapsülden (göz yüksekliği çömelme/ölüm kamerasında değişebilir).
	float AyakZ = Goz.Z - 160.f;
	if (const ACharacter* Karakter = Cast<ACharacter>(Pawn))
	{
		if (const UCapsuleComponent* Kapsul = Karakter->GetCapsuleComponent())
		{
			AyakZ = Karakter->GetActorLocation().Z - Kapsul->GetScaledCapsuleHalfHeight();
		}
	}

	// Sahte kızın yeri: oyuncunun tam önünde OnundeMesafeCm.
	const FVector Aday = Goz + Ileri * OnundeMesafeCm;

	// Zemin: oyuncuyla aynı kat.
	FHitResult ZeminVurus;
	const FVector Ust(Aday.X, Aday.Y, Goz.Z);
	if (!Dunya->LineTraceSingleByChannel(ZeminVurus, Ust, Ust - FVector(0, 0, 420.f), ECC_Visibility, Param))
	{
		return Red(TEXT("onunde zemin yok"));
	}
	const float ZeminZ = ZeminVurus.ImpactPoint.Z;
	if (FMath::Abs(ZeminZ - AyakZ) > (bZorla ? 70.f : 40.f))
	{
		return Red(TEXT("onundeki zemin baska yukseklikte"));
	}

	const FVector Nokta(Aday.X, Aday.Y, ZeminZ);

	// 5) 1 m ilerisi de koridor.
	if (!bZorla && !KoridorMu(Dunya, Nokta + FVector(0, 0, 40.f)))
	{
		return Red(TEXT("1 m ilerisi koridor degil"));
	}

	// Görüş: göz -> göğüs ve göz -> baş açık olmalı.
	if (Dunya->LineTraceSingleByChannel(H, Goz, FVector(Aday.X, Aday.Y, ZeminZ + 110.f), ECC_Visibility, Param)
		|| Dunya->LineTraceSingleByChannel(H, Goz, FVector(Aday.X, Aday.Y, ZeminZ + 165.f), ECC_Visibility, Param))
	{
		return Red(TEXT("gorus hatti kapali"));
	}

	// Duvara gömülmesin.
	const FCollisionShape Kapsul = FCollisionShape::MakeCapsule(38.f, 90.f);
	if (Dunya->OverlapBlockingTestByChannel(FVector(Aday.X, Aday.Y, ZeminZ + 92.f), FQuat::Identity, ECC_Visibility, Kapsul, Param))
	{
		return Red(TEXT("yer dolu (sigmiyor)"));
	}

	// Gerçek kızdan yeterince uzak (karışmasın).
	for (TActorIterator<AMyCharacter> It(Dunya); It; ++It)
	{
		if (FVector::Dist(It->GetActorLocation(), Nokta) < GercekKizUzaklikCm)
		{
			return Red(TEXT("gercek kiz cok yakin"));
		}
	}

	OutZemin = Nokta;
	OutGoz = Goz;
	return true;
}

void UHalusinasyonBileseni::Uret(const FVector& Zemin, const FVector& Goz, bool bUzun)
{
	UWorld* Dunya = GetWorld();
	if (!Dunya)
	{
		return;
	}

	USkeletalMesh* Mesh = KizMesh.LoadSynchronous();
	UAnimationAsset* Anim = KizAnim.LoadSynchronous();
	UMaterialInterface* Mat = Materyal.LoadSynchronous();
	USoundBase* Sesi = Ses.LoadSynchronous();
	if (!Mesh)
	{
		UE_LOG(LogTemp, Warning, TEXT("Halusinasyon: kiz mesh'i yuklenemedi, vazgecildi"));
		return;
	}

	// Gerçek kızın kapsül yarı yüksekliği 88: kök = zemin + 88.
	const FVector Konum = Zemin + FVector(0.f, 0.f, 88.f);
	FActorSpawnParameters Param;
	Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AHalusinasyonKiz* Kiz = Dunya->SpawnActor<AHalusinasyonKiz>(AHalusinasyonKiz::StaticClass(), Konum, FRotator::ZeroRotator, Param);
	if (!Kiz)
	{
		return;
	}

	const float Kalma = bUzun ? 8.f : FMath::FRandRange(FMath::Min(KalmaMinSn, KalmaMaxSn), FMath::Max(KalmaMinSn, KalmaMaxSn));
	Kiz->Baslat(Mesh, Anim, Mat, Goz, Kalma, GirisSn, CikisSn, bUzun ? 0.f : BakinceKaybolSn, 0.f);
	Aktif = Kiz;

	// Uğultu: tam belirdiği anda YÜKSEK girer; dosyanın kendi zarfı yavaşça sönmesini sağlar. Yerel 2B ses.
	if (Sesi)
	{
		UGameplayStatics::PlaySound2D(Dunya, Sesi, SesSeviyesi);
	}

	UE_LOG(LogTemp, Log, TEXT("Halusinasyon: sahte kiz belirdi (%.0f, %.0f, %.0f) mesafe %.0f cm, kalma %.2f sn"),
		Konum.X, Konum.Y, Konum.Z, FVector::Dist2D(Goz, Konum), Kalma);
}

// --- test komutu --------------------------------------------------------------------------------

static FAutoConsoleCommandWithWorldAndArgs GHalusinasyonTest(
	TEXT("mahzen.test.halusinasyon"),
	TEXT("[uzun|istek] Yerel oyuncunun onunde hemen bir halusinasyon dener (sartlar atlanir). 'uzun': 8 sn kalir. 'istek': sunucu yoneticisinden gercek istek akisi."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* W)
	{
		if (!W)
		{
			return;
		}
		const bool bUzun = Args.Num() > 0 && Args[0].Equals(TEXT("uzun"), ESearchCase::IgnoreCase);
		const bool bIstek = Args.Num() > 0 && Args[0].Equals(TEXT("istek"), ESearchCase::IgnoreCase);

		if (bIstek)
		{
			if (UHalusinasyonYonetici* Y = W->GetSubsystem<UHalusinasyonYonetici>())
			{
				Y->TestIstegi();
			}
			return;
		}

		for (FConstPlayerControllerIterator It = W->GetPlayerControllerIterator(); It; ++It)
		{
			const APlayerController* PC = It->Get();
			if (PC && PC->IsLocalController() && PC->GetPawn())
			{
				if (UHalusinasyonBileseni* B = PC->GetPawn()->FindComponentByClass<UHalusinasyonBileseni>())
				{
					const bool bOk = B->ZorlaTetikle(bUzun);
					UE_LOG(LogTemp, Display, TEXT("MZTEST halusinasyon: %s"), bOk ? TEXT("tetiklendi") : TEXT("tetiklenemedi"));
				}
				else
				{
					UE_LOG(LogTemp, Display, TEXT("MZTEST halusinasyon: oyuncuda bilesen yok"));
				}
			}
		}
	}));
