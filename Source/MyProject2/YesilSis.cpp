#include "YesilSis.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Scalability.h"

namespace
{
	TAutoConsoleVariable<float> CVarSisYakin(TEXT("mahzen.Sis.YakinMesafe"), 200.f,
		TEXT("Kameraya bu mesafeden (cm) yakin sis puflari yumusakca kaybolur; onu bos kalir. 0 = kapali."));
	TAutoConsoleVariable<float> CVarSisGorus(TEXT("mahzen.Sis.GorusMesafe"), 3200.f,
		TEXT("Kamera sis merkezinden bu mesafeden (cm) uzaktaysa sis cizilmez ve benzetimi durur (zaman cizelgesi akmaya devam eder). 0 = kapali."));
	TAutoConsoleVariable<float> CVarSisSimMesafe(TEXT("mahzen.Sis.SimMesafe"), 1600.f,
		TEXT("Bu mesafeden uzakta VE ekranda gorunmuyorsa benzetim durur; yaklasinca/gorununce kaldigi yerden devam eder."));

	// Renkler (sRGB): parlak cekirdek #8CFF1A, orta ton #3FBF0F, golge #0E4A08 — sari-yesil limon (nane degil).
	const FColor KolorKoyu(0x0E, 0x4A, 0x08);
	const FColor KolorOrta(0x3F, 0xBF, 0x0F);
	const FColor KolorAcik(0x8C, 0xFF, 0x1A);

	float SisYumusakAdim(float A, float B, float X)
	{
		const float T = FMath::Clamp((X - A) / FMath::Max(1e-4f, B - A), 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}

	/** Anahtar noktalar arasında yumuşak geçişli parçalı eğri. Tn = 16 sn'lik normalize zaman. */
	float YogunlukEgrisi(float Tn)
	{
		static const float Zm[] = { 0.f, 2.f, 4.f, 6.f, 8.f, 12.f, 16.f };
		static const float Yg[] = { 0.02f, 0.02f, 0.85f, 1.00f, 0.95f, 0.55f, 0.15f };
		if (Tn <= Zm[0]) { return Yg[0]; }
		for (int32 i = 1; i < UE_ARRAY_COUNT(Zm); ++i)
		{
			if (Tn < Zm[i]) { return FMath::Lerp(Yg[i - 1], Yg[i], SisYumusakAdim(Zm[i - 1], Zm[i], Tn)); }
		}
		return Yg[UE_ARRAY_COUNT(Yg) - 1];
	}

	/** Sis kütlesinin üst sınırı (cm, boyut 1): tavandan sarkar, sonra bel hizasına çöker. */
	float UstSinir(float Tn)
	{
		if (Tn <= 6.f) { return 270.f; }
		if (Tn <= 12.f) { return FMath::Lerp(270.f, 130.f, SisYumusakAdim(6.f, 12.f, Tn)); }
		if (Tn <= 16.f) { return FMath::Lerp(130.f, 105.f, SisYumusakAdim(12.f, 16.f, Tn)); }
		return 105.f;
	}

	/** Hedef dikey hız (cm/sn): sarkma, çökme, durulma. */
	float DikeyHiz(float Tn)
	{
		if (Tn < 2.f) { return 0.f; }
		if (Tn < 8.f) { return -20.f * SisYumusakAdim(2.f, 4.f, Tn); }
		if (Tn < 12.f) { return FMath::Lerp(-20.f, -45.f, SisYumusakAdim(8.f, 12.f, Tn)); }
		if (Tn < 16.f) { return FMath::Lerp(-45.f, 0.f, SisYumusakAdim(12.f, 16.f, Tn)); }
		return 0.f;
	}

	// ---- Konsol komutları ----
	void SisBaslatKomutu(const TArray<FString>& Args, UWorld* Dunya)
	{
		if (!Dunya) { return; }
		APawn* Oyuncu = UGameplayStatics::GetPlayerPawn(Dunya, 0);
		APlayerController* PC = UGameplayStatics::GetPlayerController(Dunya, 0);
		if (!Oyuncu || !PC)
		{
			UE_LOG(LogTemp, Warning, TEXT("mahzen.SisBaslat: oyuncu yok (oyun baslamis olmali)"));
			return;
		}
		FRotator Bakis = PC->GetControlRotation();
		Bakis.Pitch = 0.f; Bakis.Roll = 0.f;
		FVector Yer = Oyuncu->GetActorLocation() + Bakis.Vector() * 200.f;
		FHitResult Vur;
		FCollisionQueryParams Prm(SCENE_QUERY_STAT(YesilSisZemin), false, Oyuncu);
		if (Dunya->LineTraceSingleByChannel(Vur, Yer, Yer - FVector(0.f, 0.f, 400.f), ECC_Visibility, Prm)) { Yer = Vur.ImpactPoint; }
		else { Yer.Z -= 90.f; }

		AYesilSis* Sis = nullptr;
		for (TActorIterator<AYesilSis> It(Dunya); It; ++It) { Sis = *It; break; }
		if (!Sis)
		{
			FActorSpawnParameters SP;
			SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Sis = Dunya->SpawnActorDeferred<AYesilSis>(AYesilSis::StaticClass(), FTransform(Yer), nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			if (!Sis) { return; }
			Sis->bBaslangictaAcik = false;   // komutla başlatılan giriş animasyonuyla açılır
			Sis->bKomutlaUretildi = true;
			Sis->FinishSpawning(FTransform(Yer));
		}
		else
		{
			Sis->SetActorLocation(Yer);
		}
		Sis->SisiBaslat(true);
		UE_LOG(LogTemp, Log, TEXT("mahzen.SisBaslat: yesil sis (%s) %s konumunda giris animasyonuyla basladi"), *Sis->GetName(), *Yer.ToString());
	}

	void SisTemizleKomutu(const TArray<FString>& Args, UWorld* Dunya)
	{
		if (!Dunya) { return; }
		float Sure = 4.f;
		if (Args.Num() > 0) { Sure = FMath::Clamp(FCString::Atof(*Args[0]), 0.5f, 30.f); }
		int32 N = 0;
		for (TActorIterator<AYesilSis> It(Dunya); It; ++It) { It->SisiTemizle(Sure); ++N; }
		UE_LOG(LogTemp, Log, TEXT("mahzen.SisTemizle: %d yesil sis %.1f sn'de kapaniyor"), N, Sure);
	}

	void SisDurumKomutu(const TArray<FString>& Args, UWorld* Dunya)
	{
		if (!Dunya) { return; }
		int32 N = 0;
		for (TActorIterator<AYesilSis> It(Dunya); It; ++It)
		{
			++N;
			const FString Satir = FString::Printf(TEXT("YesilSis %s: acik=%d kalici=%d t=%.1f sn yog=%.2f aktif=%d/%d"),
				*It->GetName(), It->SisAcikMi() ? 1 : 0, It->KalicidaMi() ? 1 : 0, It->GecenSaniye(), It->SuAnkiYogunluk(), It->AktifSayisi(), It->HavuzBoyutu());
			UE_LOG(LogTemp, Log, TEXT("%s"), *Satir);
			if (GEngine) { GEngine->AddOnScreenDebugMessage(-1, 6.f, FColor::Green, Satir); }
		}
		if (N == 0) { UE_LOG(LogTemp, Log, TEXT("mahzen.SisDurum: sahnede yesil sis yok")); }
	}

	FAutoConsoleCommandWithWorldAndArgs CmdSisBaslat(TEXT("mahzen.SisBaslat"),
		TEXT("Oyuncunun 2 metre onunde yesil sisi giris animasyonuyla baslatir."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SisBaslatKomutu));
	FAutoConsoleCommandWithWorldAndArgs CmdSisTemizle(TEXT("mahzen.SisTemizle"),
		TEXT("Yesil sisi yavasca (varsayilan 4 sn) seffaflastirip kapatir. Kalici hali kaldirmanin TEK yolu."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SisTemizleKomutu));
	FAutoConsoleCommandWithWorldAndArgs CmdSisDurum(TEXT("mahzen.SisDurum"),
		TEXT("Yesil sis durumunu (zaman, yogunluk, parcacik sayisi) yazar."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SisDurumKomutu));
}

AYesilSis::AYesilSis()
{
	PrimaryActorTick.bCanEverTick = true;
	SetReplicates(false);   // yalnız görüntü: ağa dokunmaz
	SetCanBeDamaged(false);

	Sprite = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Sprite"));
	SetRootComponent(Sprite);
	Sprite->SetMobility(EComponentMobility::Movable);
	Sprite->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sprite->SetGenerateOverlapEvents(false);
	Sprite->SetCastShadow(false);
	Sprite->bAffectDynamicIndirectLighting = false;
	Sprite->bAffectDistanceFieldLighting = false;
	Sprite->SetCanEverAffectNavigation(false);
	Sprite->NumCustomDataFloats = 0;
}

void AYesilSis::BeginPlay()
{
	Super::BeginPlay();

	if (GetNetMode() == NM_DedicatedServer)
	{
		SetActorTickEnabled(false);
		return;
	}

	const bool bDusukKalite = Scalability::GetQualityLevels().EffectsQuality <= 1;
	NZirve = bDusukKalite ? 225 : 450;
	NKalici = bDusukKalite ? 65 : 130;

	if (UStaticMesh* Duzlem = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")))
	{
		Sprite->SetStaticMesh(Duzlem);
	}
	if (UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Lanet/M_YesilDuman.M_YesilDuman")))
	{
		Sprite->SetMaterial(0, Mat);
		if (UMaterialInstanceDynamic* MID = Sprite->CreateDynamicMaterialInstance(0, Mat))
		{
			MID->SetVectorParameterValue(TEXT("RenkKoyu"), FLinearColor::FromSRGBColor(KolorKoyu));
			MID->SetVectorParameterValue(TEXT("RenkOrta"), FLinearColor::FromSRGBColor(KolorOrta));
			MID->SetVectorParameterValue(TEXT("RenkAcik"), FLinearColor::FromSRGBColor(KolorAcik));
			MID->SetScalarParameterValue(TEXT("Parlama"), Parlama);
			MID->SetScalarParameterValue(TEXT("Yogunluk"), 0.f);
		}
	}

	// Sabit havuz: hiçbir zaman büyümez (bellek şişmez); ölü örnekler görünmez küçük boyutta durur.
	Puflar.SetNum(NZirve);
	const FVector Gizli = GetActorLocation();
	for (int32 i = 0; i < NZirve; ++i)
	{
		Sprite->AddInstance(FTransform(FRotator::ZeroRotator, Gizli, FVector(0.001f)), true);
	}

	if (bBaslangictaAcik) { SisiBaslat(false); }
	else { bAktif = false; SetActorTickEnabled(false); }
}

int32 AYesilSis::AktifSayisi() const
{
	int32 N = 0;
	for (const FPuf& P : Puflar) { if (P.Omur > 0.f) { ++N; } }
	return N;
}

void AYesilSis::SisiBaslat(bool bGiris)
{
	bAktif = true;
	bSonlaniyor = false;
	SonlanmaT = 0.f;
	SetActorTickEnabled(true);
	SetActorHiddenInGame(false);
	if (Puflar.Num() == 0) { return; }
	DogumBirikimi = 0.f;
	if (bGiris)
	{
		GecenSure = 0.f;
		for (FPuf& P : Puflar) { P.Omur = 0.f; }
		Yog = YogunlukEgrisi(0.f);
	}
	else
	{
		GecenSure = FMath::Max(GelisSuresi, 1.f);   // doğrudan kalıcı hâl: giriş animasyonu oynamaz
		Yog = YogunlukEgrisi(16.f);
		PuflariTohumla();
	}
}

void AYesilSis::SisiTemizle(float Sure)
{
	if (!bAktif) { return; }
	bSonlaniyor = true;
	SonlanmaT = 0.f;
	SonlanmaSure = FMath::Clamp(Sure, 0.5f, 30.f);
}

void AYesilSis::PuflariTohumla()
{
	for (int32 i = 0; i < Puflar.Num(); ++i)
	{
		if (i < NKalici) { YeniPuf(Puflar[i], 16.f, true); }
		else { Puflar[i].Omur = 0.f; }
	}
}

void AYesilSis::HepsiniGizle()
{
	const FVector Gizli = GetActorLocation();
	const int32 Son = Puflar.Num() - 1;
	for (int32 i = 0; i < Puflar.Num(); ++i)
	{
		Puflar[i].Omur = 0.f;
		Sprite->UpdateInstanceTransform(i, FTransform(FRotator::ZeroRotator, Gizli, FVector(0.001f)), true, i == Son, true);
	}
}

void AYesilSis::Kapat()
{
	HepsiniGizle();
	bAktif = false;
	bSonlaniyor = false;
	SetActorHiddenInGame(true);
	SetActorTickEnabled(false);
	if (bKomutlaUretildi) { Destroy(); }
}

void AYesilSis::YeniPuf(FPuf& P, float Tn, bool bRastgeleYas)
{
	const float Yaricap = 320.f * Boyut;
	const float Aci = FMath::FRand() * 6.2832f;
	const float Mesafe = Yaricap * FMath::Sqrt(FMath::FRand());
	const FVector Merkez = GetActorLocation();
	const float Ust = UstSinir(Tn) * Boyut;
	// Erken evrede kütle tavanda toplanır (sarkar), sonra aşağı doğru dağılır.
	const float Z = (Tn < 8.f) ? Ust * FMath::FRandRange(0.55f, 1.f) : Ust * FMath::Pow(FMath::FRand(), 1.4f);
	P.Konum = Merkez + FVector(FMath::Cos(Aci) * Mesafe, FMath::Sin(Aci) * Mesafe, FMath::Max(Z, 4.f));
	P.Hiz = FVector(FMath::FRandRange(-10.f, 10.f), FMath::FRandRange(-10.f, 10.f), DikeyHiz(Tn));
	P.Omur = (Tn < 12.f) ? FMath::FRandRange(5.f, 8.f) : FMath::FRandRange(8.f, 13.f);
	P.Yas = bRastgeleYas ? FMath::FRand() * P.Omur : 0.f;
	P.R0 = FMath::FRandRange(70.f, 110.f) * Boyut;
	P.Roll = FMath::FRandRange(0.f, 360.f);
	P.Donme = FMath::FRandRange(-6.f, 6.f);
	P.Tohum = FMath::FRand() * 100.f;
}

void AYesilSis::Tick(float Dt)
{
	Super::Tick(Dt);
	UWorld* Dunya = GetWorld();
	if (!Dunya || Puflar.Num() == 0 || !bAktif) { return; }
	Dt = FMath::Min(Dt, 0.1f);
	Zaman += Dt;
	GecenSure += Dt;   // kalıcı hâlde de akar ama eğri 16. saniyeden sonra sabit; sınırsız büyüyen hiçbir şey yok (float 24 bit: günlerce güvenli)
	if (GecenSure > 1.0e6f) { GecenSure = FMath::Max(GelisSuresi, 16.f) + 1.f; }

	const float Tn = FMath::Min(GecenSure * 16.f / FMath::Max(GelisSuresi, 1.f), 16.f);

	float Sonl = 1.f;
	if (bSonlaniyor)
	{
		SonlanmaT += Dt;
		Sonl = 1.f - SisYumusakAdim(0.f, SonlanmaSure, SonlanmaT);
		if (SonlanmaT >= SonlanmaSure) { Kapat(); return; }
	}
	Yog = YogunlukEgrisi(Tn) * Sonl;

	FVector KameraKonum = GetActorLocation() + FVector(0.f, 0.f, 160.f);
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(Dunya, 0))
	{
		if (PC->PlayerCameraManager) { KameraKonum = PC->PlayerCameraManager->GetCameraLocation(); }
	}

	// Performans: uzaktaysa çizme + benzetimi durdur; zaman çizelgesi akar, yaklaşınca kaldığı yerden devam eder.
	{
		const float Gorus = CVarSisGorus.GetValueOnGameThread();
		const float SimM = CVarSisSimMesafe.GetValueOnGameThread();
		const float Uzak = FVector::Dist(KameraKonum, GetActorLocation()) - 320.f * Boyut;
		if (Gorus > 0.f)
		{
			const bool bCokUzak = Uzak > Gorus;
			if (Sprite->IsVisible() == bCokUzak) { Sprite->SetVisibility(!bCokUzak); }
			if (bCokUzak) { return; }
		}
		else if (!Sprite->IsVisible()) { Sprite->SetVisibility(true); }
		if (SimM > 0.f && Uzak > SimM && !Sprite->WasRecentlyRendered(0.5f)) { return; }
	}

	if (UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Sprite->GetMaterial(0)))
	{
		const float Doluluk = FMath::Clamp(Yog * 1.4f, 0.f, 1.f);   // kalıcıda (0.15) ~0.21: ince ve sönük
		MID->SetScalarParameterValue(TEXT("Yogunluk"), Yogunluk * Doluluk);
		MID->SetScalarParameterValue(TEXT("Parlama"), Parlama * (0.5f + 0.5f * FMath::Clamp(Yog, 0.f, 1.f)));
		MID->SetScalarParameterValue(TEXT("Nefes"), 0.5f + 0.5f * FMath::Sin(Zaman * 0.9f));
	}

	// Hedef parçacık sayısı: kalıcıda NKalici, zirvede NZirve; çok seyrekken orantılı az.
	const float YogRel = FMath::Clamp((Yog - 0.15f) / 0.85f, 0.f, 1.f);
	const float Hedef = (Yog < 0.15f) ? NKalici * (Yog / 0.15f) : FMath::Lerp((float)NKalici, (float)NZirve, YogRel);
	const int32 Aktif0 = AktifSayisi();
	int32 Hak = FMath::Clamp(FMath::CeilToInt(Hedef) - Aktif0, 0, 14);
	for (int32 i = 0; i < Puflar.Num() && Hak > 0; ++i)
	{
		if (Puflar[i].Omur > 0.f) { continue; }
		YeniPuf(Puflar[i], Tn, false);
		--Hak;
	}
	// Hedefin üstündeyse (seyrelme evresi) parçacıklar daha hızlı yaşlanıp söner: sayı havuzu aşmaz, görüntü bozulmaz.
	const float Fazla = Hedef > 1.f ? FMath::Clamp((Aktif0 - Hedef) / Hedef, 0.f, 1.5f) : 1.5f;
	const float YasHizi = 1.f + Fazla * 1.5f;

	const float Yaricap = 320.f * Boyut;
	const float Ust = UstSinir(Tn) * Boyut;
	const float SabitKat = SisYumusakAdim(8.f, 16.f, Tn);
	const float Yakin = CVarSisYakin.GetValueOnGameThread();
	const FVector Merkez = GetActorLocation();
	const int32 Son = Puflar.Num() - 1;

	for (int32 i = 0; i < Puflar.Num(); ++i)
	{
		FPuf& P = Puflar[i];
		const bool bSon = (i == Son);
		if (P.Omur <= 0.f)
		{
			Sprite->UpdateInstanceTransform(i, FTransform(FRotator::ZeroRotator, Merkez, FVector(0.001f)), true, bSon, true);
			continue;
		}
		P.Yas += Dt * YasHizi;
		if (P.Yas >= P.Omur)
		{
			P.Omur = 0.f;
			Sprite->UpdateInstanceTransform(i, FTransform(FRotator::ZeroRotator, Merkez, FVector(0.001f)), true, bSon, true);
			continue;
		}

		// Yatay: yavaş, tutarlı kıvrılan akıntı (kalıcıda daha sakin) + hafif türbülans
		const FVector Q = P.Konum * 0.012f + FVector(P.Tohum, Zaman * 0.2f, Zaman * 0.15f);
		FVector Ivme(FMath::PerlinNoise3D(Q) * 14.f, FMath::PerlinNoise3D(Q + FVector(31.7f, 12.3f, 7.1f)) * 14.f, 0.f);
		const float Aci2 = FMath::PerlinNoise3D(P.Konum * 0.004f + FVector(0.f, 0.f, Zaman * 0.06f)) * 6.2832f * 1.6f;
		const float Kv = FMath::Lerp(50.f, 16.f, SabitKat);
		Ivme.X += FMath::Cos(Aci2) * Kv;
		Ivme.Y += FMath::Sin(Aci2) * Kv;
		FVector2D Yat(P.Konum.X - Merkez.X, P.Konum.Y - Merkez.Y);
		const float Dis = Yat.Size();
		if (Dis > Yaricap) { const FVector2D Yon = Yat / Dis; Ivme.X -= Yon.X * (Dis - Yaricap) * 0.8f; Ivme.Y -= Yon.Y * (Dis - Yaricap) * 0.8f; }
		P.Hiz.X += Ivme.X * Dt;
		P.Hiz.Y += Ivme.Y * Dt;
		P.Hiz.X *= FMath::Exp(-0.8f * Dt);
		P.Hiz.Y *= FMath::Exp(-0.8f * Dt);

		// Dikey: sarkma/çökme hedef hızına yaklaşır; kalıcıda hafif yükselip alçalır ve [zemin, bel hizası] aralığında kalır.
		float Vh = DikeyHiz(Tn) + SabitKat * 5.f * FMath::Sin(Zaman * 0.25f + P.Tohum);
		const float Zr = P.Konum.Z - Merkez.Z;
		if (Zr > Ust) { Vh -= (Zr - Ust) * 0.6f; }
		if (Zr < 6.f) { Vh += (6.f - Zr) * 0.8f + 4.f; }
		P.Hiz.Z += (Vh - P.Hiz.Z) * FMath::Min(1.f, 1.5f * Dt);
		P.Konum += P.Hiz * Dt;
		P.Roll += P.Donme * Dt;

		const float U = P.Yas / P.Omur;
		const float R = P.R0 * FMath::Lerp(1.f, 1.6f, SisYumusakAdim(0.f, 1.f, U));
		const float Gir = FMath::Clamp(P.Yas / 1.2f, 0.f, 1.f);
		const float Cik = FMath::Clamp((P.Omur - P.Yas) / (0.4f * P.Omur), 0.f, 1.f);
		const float Alfa = Gir * SisYumusakAdim(0.f, 1.f, Cik) * Sonl;

		const FVector KameraYon = (KameraKonum - P.Konum).GetSafeNormal();
		const FQuat Don = FRotationMatrix::MakeFromZ(KameraYon).ToQuat() * FQuat(FVector(0.f, 0.f, 1.f), FMath::DegreesToRadians(P.Roll));
		// Kameranın hemen önündeki puflar kaybolur: oyuncunun önü ve HUD'u kapanmaz (0.4*Yakın'da sıfır, Yakın'da tam)
		const float YakinKat = Yakin > 1.f ? SisYumusakAdim(Yakin * 0.4f, Yakin, FVector::Dist(KameraKonum, P.Konum)) : 1.f;
		const float Olcek = R * 2.8f * FMath::Pow(Alfa * YakinKat, 0.5f) / 100.f;
		Sprite->UpdateInstanceTransform(i, FTransform(Don, P.Konum, FVector(Olcek, Olcek, 1.f)), true, bSon, true);
	}
	Sprite->UpdateBounds();
	Sprite->MarkRenderTransformDirty();
}
