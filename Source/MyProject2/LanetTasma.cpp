#include "LanetTasma.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Scalability.h"
#include "Algo/BinarySearch.h"
#include "HAL/IConsoleManager.h"

// LanetSistemi.cpp: lanet sisi rengi (mahzen.Lanet.SisRenk) ve yavas "nefes" (16.12)
FLinearColor LanetSisRengi(int32 Yuva);
float LanetNefes();

namespace
{
	TAutoConsoleVariable<float> CVarTasmaYogunluk(TEXT("mahzen.Lanet.TasmaDumanYogunluk"), 0.2f,
		TEXT("Koridora tasan lanet dumaninin yogunlugu (puf/sn carpani). 0 = gorunmez (hasar surer)."));
	TAutoConsoleVariable<float> CVarTasmaBosluk(TEXT("mahzen.Lanet.TasmaBosluk"), 0.5f,
		TEXT("Tasan dumanda bosluk miktari 0..1 (0: bosluk yok, 1: cok bosluk). Gorus hatti tamamen kapanmasin."));
	TAutoConsoleVariable<float> CVarTasmaYakin(TEXT("mahzen.Lanet.TasmaYakinMesafe"), 250.f,
		TEXT("Kameraya bu mesafeden yakin dumanlar yumusakca saydamlasir (cm); oyuncunun onu bos kalir. 0 = kapali."));
	TAutoConsoleVariable<float> CVarTasmaYogunlukOpak(TEXT("mahzen.Lanet.TasmaDumanOpaklik"), 0.35f,
		TEXT("Tasan duman bulutlarinin opakligi (0..1). Kucuk = daha seffaf, ust uste binerek birikir."));
	TAutoConsoleVariable<float> CVarTasmaParlama(TEXT("mahzen.Lanet.TasmaDumanParlama"), 0.12f,
		TEXT("Tasan dumanin kendi kendine parlamasi (koridor karanliginda gorunsun)."));

	float YumusakAdim(float A, float B, float X)
	{
		const float T = FMath::Clamp((X - A) / FMath::Max(1e-4f, B - A), 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}
}

ALanetTasmaDumani::ALanetTasmaDumani()
{
	PrimaryActorTick.bCanEverTick = true;
	SetReplicates(false);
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

void ALanetTasmaDumani::BeginPlay()
{
	Super::BeginPlay();

	const bool bDusukKalite = Scalability::GetQualityLevels().EffectsQuality <= 1;
	const int32 Havuz = bDusukKalite ? 240 : 480;

	if (UStaticMesh* Duzlem = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")))
	{
		Sprite->SetStaticMesh(Duzlem);
	}
	if (UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Lanet/M_YesilDuman.M_YesilDuman")))
	{
		Sprite->SetMaterial(0, Mat);
		if (UMaterialInstanceDynamic* MID = Sprite->CreateDynamicMaterialInstance(0, Mat))
		{
			MID->SetScalarParameterValue(TEXT("Parlama"), CVarTasmaParlama.GetValueOnGameThread());
		}
	}

	Puflar.SetNum(Havuz);
	const FVector Gizli = GetActorLocation();
	for (int32 i = 0; i < Havuz; ++i)
	{
		Sprite->AddInstance(FTransform(FRotator::ZeroRotator, Gizli, FVector(0.001f)), true);
	}
}

void ALanetTasmaDumani::Ayarla(const TArray<FVector>& YeniNoktalar, const TArray<float>& YeniAgirliklar, float YeniGuc)
{
	Guc = FMath::Clamp(YeniGuc, 0.f, 1.f);
	if (YeniNoktalar.Num() == Noktalar.Num() && YeniAgirliklar.Num() == Agirliklar.Num() && Birikim.Num() == Noktalar.Num()
		&& (YeniNoktalar.Num() == 0 || (YeniNoktalar[0] == Noktalar[0] && YeniNoktalar.Last() == Noktalar.Last())))
	{
		return;   // aynı bölge: ağırlıklı seçim tablosunu yeniden kurma
	}
	Noktalar = YeniNoktalar;
	Agirliklar = YeniAgirliklar;
	Birikim.SetNum(Agirliklar.Num());
	float T = 0.f;
	for (int32 i = 0; i < Agirliklar.Num(); ++i) { T += Agirliklar[i]; Birikim[i] = T; }
}

void ALanetTasmaDumani::Tick(float Dt)
{
	Super::Tick(Dt);
	UWorld* Dunya = GetWorld();
	if (!Dunya || Puflar.Num() == 0) { return; }
	Dt = FMath::Min(Dt, 0.1f);
	Zaman += Dt;
	Isinma += Dt;

	// Lanet sisi rengi + nefes (16.12): mahzen.Lanet.SisRenk canlı değişir (LanetSistemi.cpp'de)
	if (UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Sprite->GetMaterial(0)))
	{
		MID->SetVectorParameterValue(TEXT("RenkKoyu"), LanetSisRengi(0));
		MID->SetVectorParameterValue(TEXT("RenkOrta"), LanetSisRengi(1));
		MID->SetVectorParameterValue(TEXT("RenkAcik"), LanetSisRengi(2));
		MID->SetScalarParameterValue(TEXT("Nefes"), LanetNefes());
		MID->SetScalarParameterValue(TEXT("Yogunluk"), CVarTasmaYogunlukOpak.GetValueOnGameThread());
		MID->SetScalarParameterValue(TEXT("Parlama"), CVarTasmaParlama.GetValueOnGameThread());   // canlı ayarlanır (mahzen.Lanet.TasmaDumanParlama)
	}

	FVector KameraKonum = GetActorLocation() + FVector(0.f, 0.f, 160.f);
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(Dunya, 0))
	{
		if (PC->PlayerCameraManager) { KameraKonum = PC->PlayerCameraManager->GetCameraLocation(); }
	}

	// Performans (15.12): oyuncudan uzaktaki odanın taşma dumanı çizilmez ve benzetimi durur (mahzen.Lanet.GorusMesafe, LanetSistemi'nde).
	{
		float Gorus = 2200.f;
		if (const IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("mahzen.Lanet.GorusMesafe"))) { Gorus = V->GetFloat(); }
		if (Gorus > 0.f)
		{
			float En = TNumericLimits<float>::Max();
			for (const FVector& N : Noktalar)
			{
				const FVector D = KameraKonum - N;
				En = FMath::Min(En, FVector(D.X, D.Y, D.Z * 3.f).SizeSquared());
			}
			const bool bUzak = En > Gorus * Gorus;
			if (Sprite->IsVisible() == bUzak) { Sprite->SetVisibility(!bUzak); }
			if (bUzak) { return; }
		}
		else if (!Sprite->IsVisible()) { Sprite->SetVisibility(true); }
	}

	// Doğurma: ağırlıklı rastgele hücre, hücre içinde rastgele nokta (50 cm kare), alçak başlangıç.
	const float Yogun = CVarTasmaYogunluk.GetValueOnGameThread();
	const float ToplamAgirlik = Birikim.Num() > 0 ? Birikim.Last() : 0.f;
	if (Yogun > 0.f && ToplamAgirlik > 0.f && Guc > 0.f)
	{
		// ~birim ağırlık başına saniyede 2.2 puf; havuzu aşmaz, kapalı odada sürekli tazelenir
		DogumBirikimi += Dt * Yogun * Guc * ToplamAgirlik * 3.4f;
		int32 Hak = FMath::Min(FMath::FloorToInt(DogumBirikimi), 18);
		DogumBirikimi -= FMath::FloorToInt(DogumBirikimi);
		for (int32 i = 0; i < Puflar.Num() && Hak > 0; ++i)
		{
			if (Puflar[i].Omur > 0.f) { continue; }
			const float Hedef = FMath::FRand() * ToplamAgirlik;
			int32 Secim = Algo::LowerBound(Birikim, Hedef);
			Secim = FMath::Clamp(Secim, 0, Noktalar.Num() - 1);
			FPuf& P = Puflar[i];
			P.Konum = Noktalar[Secim] + FVector(FMath::FRandRange(-26.f, 26.f), FMath::FRandRange(-26.f, 26.f), FMath::FRandRange(10.f, 150.f));
				// Boşluklar (15.12): yavaşça kayan düşük frekanslı gürültünün tepe bölgelerinde sis doğmaz; koridorda yer yer açıklık kalır
				// (görüş hattı tamamen kapanmasın). Ayar: mahzen.Lanet.TasmaBosluk (0 = boşluk yok, 1 = çok boşluk).
				{
					const float Bosluk = FMath::Clamp(CVarTasmaBosluk.GetValueOnGameThread(), 0.f, 1.f);
					const float Gur = FMath::PerlinNoise3D(P.Konum * 0.0065f + FVector(0.f, 0.f, Zaman * 0.06f));
					if (Bosluk > 0.f && Gur > 0.55f - 0.85f * Bosluk) { --Hak; continue; }
				}
			P.Hiz = FVector(FMath::FRandRange(-6.f, 6.f), FMath::FRandRange(-6.f, 6.f), FMath::FRandRange(6.f, 20.f));
			P.Yas = 0.f;
			P.Omur = FMath::FRandRange(6.f, 9.f);
			P.R0 = FMath::FRandRange(30.f, 50.f) * (0.7f + 0.3f * Agirliklar[Secim]);   // 16.12: buyuk, ust uste binen bulutlar (baloncuk degil, surekli sis)
			P.Roll = FMath::FRandRange(0.f, 360.f);
			P.Donme = FMath::FRandRange(-12.f, 12.f);
			P.Tohum = FMath::FRand() * 100.f;
			--Hak;
		}
	}

	const FVector Gizli = GetActorLocation();
	const int32 Son = Puflar.Num() - 1;
	for (int32 i = 0; i < Puflar.Num(); ++i)
	{
		FPuf& P = Puflar[i];
		const bool bSon = (i == Son);
		if (P.Omur <= 0.f)
		{
			Sprite->UpdateInstanceTransform(i, FTransform(FRotator::ZeroRotator, Gizli, FVector(0.001f)), true, bSon, true);
			continue;
		}
		P.Yas += Dt;
		if (P.Yas >= P.Omur)
		{
			P.Omur = 0.f;
			Sprite->UpdateInstanceTransform(i, FTransform(FRotator::ZeroRotator, Gizli, FVector(0.001f)), true, bSon, true);
			continue;
		}

		// Duvar boyunca yükselir: türbülanslı yatay sürüklenme, yavaş tırmanma (~2 m'ye kadar, tavan ~2.9 m; duvarlar neredeyse tamamen kaplanır)
		const FVector Q = P.Konum * 0.015f + FVector(P.Tohum, Zaman * 0.25f, Zaman * 0.18f);
		FVector Ivme(FMath::PerlinNoise3D(Q) * 22.f, FMath::PerlinNoise3D(Q + FVector(31.7f, 12.3f, 7.1f)) * 22.f, 0.f);
		// 16.12: kıvrılan akış — yavaş, tutarlı akıntı alanı (yakındaki parçacıklar aynı yöne sürüklenir)
		const float Aci2 = FMath::PerlinNoise3D(P.Konum * 0.0045f + FVector(0.f, 0.f, Zaman * 0.07f)) * 6.2832f * 1.6f;
		Ivme.X += FMath::Cos(Aci2) * 48.f;   // akiskan: surekli kivrilan akinti (telaslanmadan)
		Ivme.Y += FMath::Sin(Aci2) * 48.f;
		const float Yuk = P.Konum.Z - (Noktalar.Num() > 0 ? Noktalar[0].Z : Gizli.Z);
		Ivme.Z = (Yuk < 200.f) ? 14.f : -10.f;
		P.Hiz += Ivme * Dt;
		P.Hiz *= FMath::Exp(-0.7f * Dt);
		P.Konum += P.Hiz * Dt;
		P.Roll += P.Donme * Dt;

		const float U = P.Yas / P.Omur;
		const float R = P.R0 * FMath::Lerp(1.f, 1.7f, YumusakAdim(0.f, 1.f, U));
		const float Gir = FMath::Clamp(P.Yas / 0.6f, 0.f, 1.f);
		const float Cik = FMath::Clamp((P.Omur - P.Yas) / (0.45f * P.Omur), 0.f, 1.f);
		const float Alfa = Gir * YumusakAdim(0.f, 1.f, Cik) * FMath::Clamp(Guc * 1.2f, 0.f, 1.f);

		const FVector KameraYon = (KameraKonum - P.Konum).GetSafeNormal();
		const FQuat Don = FRotationMatrix::MakeFromZ(KameraYon).ToQuat() * FQuat(FVector(0.f, 0.f, 1.f), FMath::DegreesToRadians(P.Roll));
		// Kameranın hemen önündeki puflar yumuşakça küçülüp kaybolur (önü kapatmasın): 0,4*Yakın mesafede sıfır, Yakın mesafede tam.
		const float Yakin = CVarTasmaYakin.GetValueOnGameThread();
		const float YakinKat = Yakin > 1.f ? YumusakAdim(Yakin * 0.4f, Yakin, FVector::Dist(KameraKonum, P.Konum)) : 1.f;
		const float Olcek = R * 2.8f * FMath::Pow(Alfa * YakinKat, 0.5f) / 100.f;
		Sprite->UpdateInstanceTransform(i, FTransform(Don, P.Konum, FVector(Olcek, Olcek, 1.f)), true, bSon, true);
	}
	Sprite->UpdateBounds();
	Sprite->MarkRenderTransformDirty();
}
