#include "LanetBuhurdan.h"

#include "EtkilesimSunucu.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/LocalFogVolumeComponent.h"
#include "Materials/MaterialInterface.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/LocalFogVolume.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Math/RotationMatrix.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	TAutoConsoleVariable<float> CVarSisYaricap(TEXT("mahzen.Sis.Yaricap"), 650.f,
		TEXT("Buhurdan sisinin en buyuk yaricapi (cm). Oda boyutuna gore."));
	TAutoConsoleVariable<float> CVarSisSure(TEXT("mahzen.Sis.Sure"), 25.f,
		TEXT("Sisin en buyuk yaricapa ulasma suresi (sn)."));
	TAutoConsoleVariable<float> CVarSisYogunluk(TEXT("mahzen.Sis.Yogunluk"), 0.9f,
		TEXT("Yerden yukselen sis yogunlugu."));
	TAutoConsoleVariable<float> CVarSisHava(TEXT("mahzen.Sis.Hava"), 0.14f,
		TEXT("Hacmin tamamina yayilan ince sis yogunlugu."));
	TAutoConsoleVariable<float> CVarSisParilti(TEXT("mahzen.Sis.Parilti"), 0.04f,
		TEXT("Sisin kendi isigi (karanlikta gorunsun). 0-1."));
	TAutoConsoleVariable<float> CVarSisIsik(TEXT("mahzen.Sis.Isik"), 3.0f,
		TEXT("Sisin ortasindaki golgesiz yesil isik (kandela). 0: yok."));

	const FLinearColor GSisAlbedo(0.42f, 0.62f, 0.30f);
	const FLinearColor GSisParilti(0.38f, 1.00f, 0.30f);
	const FLinearColor GSisIsik(0.55f, 1.00f, 0.45f);
	const FLinearColor GKorRengi(1.0f, 0.38f, 0.10f);

	float Yumusat(float T)
	{
		T = FMath::Clamp(T, 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}

	// ---- Duman bombası dumanı (13.12): kaynaktan püsküren, kabaran, yoğun yeşil bulutlar ----
	// Her bulut bir yarı saydam küre örneği (InstancedStaticMesh); materyal gürültü + kenar yumuşatma + örnek başına opaklık.
	struct FDumanPuf
	{
		FVector Konum = FVector::ZeroVector;
		FVector Hiz = FVector::ZeroVector;
		float Yas = 0.f;
		float Omur = 0.f;     // 0 = ölü
		float Boy = 1.f;
		FRotator Don = FRotator::ZeroRotator;
		FVector Ezi = FVector(1.f);   // basık/uzamış elips: küre silueti kırılır
	};
	struct FDumanDurum
	{
		TWeakObjectPtr<UInstancedStaticMeshComponent> ISM;
		TArray<FDumanPuf> Puflar;
		float Birikim = 0.f;
		bool bPatlama = false;
	};
	TMap<const ALanetBuhurdan*, FDumanDurum> GDuman;

	void DumaniKaldir(const ALanetBuhurdan* B)
	{
		if (FDumanDurum* D = GDuman.Find(B))
		{
			if (D->ISM.IsValid()) { D->ISM->DestroyComponent(); }
			GDuman.Remove(B);
		}
	}

	void DumaniGuncelle(ALanetBuhurdan* A, float Dt, bool bUret, float EnBuyuk)
	{
		constexpr int32 Havuz = 300;
		FDumanDurum& D = GDuman.FindOrAdd(A);
		if (!D.ISM.IsValid())
		{
			UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(A, NAME_None, RF_Transient);
			C->SetMobility(EComponentMobility::Movable);
			C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")));   // küre YOK: kameraya dönük yumuşak sprite
			if (UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Lanet/M_LanetDuman2.M_LanetDuman2")))
			{
				C->SetMaterial(0, Mat);
			}
			C->NumCustomDataFloats = 0;   // örnek başına veri YOK: GPU'ya ulaşmıyordu (saydamlık 0 kalıyordu)
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCastShadow(false);
			C->bAffectDynamicIndirectLighting = false;
			C->SetAbsolute(true, true, true);
			C->SetupAttachment(A->GetRootComponent());
			C->RegisterComponent();
			C->SetWorldTransform(FTransform::Identity);
			// Ölü örnekler kaynağın yanında (çok küçük ölçekte) bekler: sınır kutusu kaynağın çevresinde kalsın,
			// yoksa bileşen "ekran dışı" sanılıp hiç çizilmez. Son iki örnek odanın köşelerinde sınırı geniş tutan çapa.
			const FVector Kok = A->GetActorLocation();
			for (int32 i = 0; i < Havuz; ++i)
			{
				C->AddInstance(FTransform(FRotator::ZeroRotator, Kok, FVector(0.001f)), true);
			}
			C->AddInstance(FTransform(FRotator::ZeroRotator, Kok + FVector(EnBuyuk, EnBuyuk, 150.f), FVector(0.001f)), true);
			C->AddInstance(FTransform(FRotator::ZeroRotator, Kok - FVector(EnBuyuk, EnBuyuk, 200.f), FVector(0.001f)), true);
			UE_LOG(LogTemp, Log, TEXT("LanetBuhurdan: duman bileseni kuruldu (%d ornek, mesh=%d, materyal=%d)."),
				C->GetInstanceCount(), C->GetStaticMesh() ? 1 : 0, C->GetMaterial(0) ? 1 : 0);
			D.ISM = C;
			D.Puflar.SetNum(Havuz);
			D.bPatlama = false;
		}
		UInstancedStaticMeshComponent* C = D.ISM.Get();
		if (!C) { return; }

		const FVector Kaynak = A->GetActorLocation() - FVector(0.f, 0.f, 50.f);   // gövdenin deliklerinden
		const float ZAlt = A->GetActorLocation().Z - 185.f;
		const float ZUst = A->GetActorLocation().Z + 85.f;
		const float Menzil = FMath::Max(250.f, EnBuyuk * 0.95f);
		FVector KameraKonum = A->GetActorLocation() + FVector(0.f, 0.f, 200.f);
		if (const UWorld* Dunya = A->GetWorld())
		{
			if (const APlayerController* PCk = Dunya->GetFirstPlayerController())
			{
				if (PCk->PlayerCameraManager) { KameraKonum = PCk->PlayerCameraManager->GetCameraLocation(); }
			}
		}

		auto Dogur = [&](FDumanPuf& P)
		{
			// PÜSKÜRTME: delikli gövdeden basınçla fışkıran jet. Meme yönü yavaşça döner (A->GetGameTimeSinceCreation), koni dardır, hız yüksek.
			const float Don0 = A->GetGameTimeSinceCreation() * 1.3f + FMath::FRandRange(-0.5f, 0.5f);
			const float Egim = FMath::DegreesToRadians(FMath::FRandRange(-10.f, 38.f));   // yataydan aşağı doğru
			const float Hz = FMath::FRandRange(430.f, 800.f);
			const float Aci = Don0;
			P.Konum = Kaynak + FVector(FMath::FRandRange(-12.f, 12.f), FMath::FRandRange(-12.f, 12.f), FMath::FRandRange(-8.f, 8.f));
			P.Hiz = FVector(FMath::Cos(Aci) * FMath::Cos(Egim) * Hz, FMath::Sin(Aci) * FMath::Cos(Egim) * Hz, -FMath::Sin(Egim) * Hz);
			P.Yas = 0.f;
			P.Omur = FMath::FRandRange(14.f, 22.f);
			P.Boy = FMath::FRandRange(0.85f, 1.5f);
			P.Don = FRotator(FMath::FRandRange(0.f, 360.f), FMath::FRandRange(0.f, 360.f), FMath::FRandRange(0.f, 360.f));
			P.Ezi = FVector(FMath::FRandRange(0.7f, 1.5f), FMath::FRandRange(0.7f, 1.5f), FMath::FRandRange(0.45f, 1.0f));
		};

		if (bUret)
		{
			int32 Dogacak = 0;
			if (!D.bPatlama) { D.bPatlama = true; Dogacak = 18; }   // ilk püskürme: gür bir patlama
			D.Birikim += Dt * (11.f + 9.f * FMath::Sin(A->GetGameTimeSinceCreation() * 3.f));   // nabız gibi darbeli püskürme
			while (D.Birikim >= 1.f) { D.Birikim -= 1.f; ++Dogacak; }
			for (FDumanPuf& P : D.Puflar)
			{
				if (Dogacak <= 0) { break; }
				if (P.Omur <= 0.f) { Dogur(P); --Dogacak; }
			}
		}

		for (int32 i = 0; i < D.Puflar.Num(); ++i)
		{
			FDumanPuf& P = D.Puflar[i];
			const bool bSon = (i == D.Puflar.Num() - 1);   // render durumunu yalnız son örnekte işaretle (her karede yeniden oluşturma = titreme)
			if (P.Omur <= 0.f)
			{
				C->UpdateInstanceTransform(i, FTransform(FRotator::ZeroRotator, Kaynak, FVector(0.001f)), true, bSon, true);
				continue;
			}
			P.Yas += Dt;
			if (P.Yas >= P.Omur) { P.Omur = 0.f; continue; }
			P.Hiz *= FMath::Exp(-1.15f * Dt);   // jet hızla yavaşlar, bulut olup yayılır
			P.Hiz.Z -= 3.f * Dt;
			P.Konum += P.Hiz * Dt;
			if (P.Konum.Z > ZUst) { P.Konum.Z = ZUst; P.Hiz.Z = 0.f; }
			if (P.Konum.Z < ZAlt) { P.Konum.Z = ZAlt; P.Hiz.Z = FMath::Abs(P.Hiz.Z) * 0.3f; }
			const FVector2D Yatay(P.Konum.X - Kaynak.X, P.Konum.Y - Kaynak.Y);
			if (Yatay.Size() > Menzil) { P.Hiz.X *= -0.2f; P.Hiz.Y *= -0.2f; }

			const float U = P.Yas / P.Omur;
			const float Buyu = Yumusat(FMath::Min(1.f, P.Yas / 4.5f));   // fışkırırken küçük, yayılırken kabarır
			const float R = FMath::Lerp(30.f, 95.f, Buyu) * P.Boy;
			const float Alfa = FMath::Min(1.f, P.Yas / (0.10f * P.Omur)) * FMath::Min(1.f, (P.Omur - P.Yas) / (0.30f * P.Omur));
			// Solma/belirme boyla verilir (saydamlık verisi yok): doğarken büyür, ölürken küçülür.
			// Sprite: düzlem her karede kameraya döner (yüzey normali +Z); rastgele roll ile her bulut farklı durur.
			const FVector KameraYon = (KameraKonum - P.Konum).GetSafeNormal();
			const FQuat Don = FRotationMatrix::MakeFromZ(KameraYon).ToQuat() * FQuat(FVector(0.f, 0.f, 1.f), FMath::DegreesToRadians(P.Don.Roll));
			const float Olcek = R * 2.8f * FMath::Pow(Alfa, 0.6f) / 100.f;
			C->UpdateInstanceTransform(i, FTransform(Don, P.Konum, FVector(Olcek, Olcek, 1.f)), true, bSon, true);
		}
		// Sınır kutusunu güncel tut (çizim kırpması buna bakar).
		C->UpdateBounds();
		C->MarkRenderTransformDirty();
		static float GLogSayac = 0.f;
		GLogSayac += Dt;
		if (GLogSayac > 3.f)
		{
			GLogSayac = 0.f;
			int32 Canli = 0; for (const FDumanPuf& P : D.Puflar) { if (P.Omur > 0.f) { ++Canli; } }
			UE_LOG(LogTemp, Log, TEXT("LanetBuhurdan: duman canli bulut=%d, sinir=%s"), Canli, *C->Bounds.GetBox().ToString());
		}
	}

	// Buhurdan başına duman "bulutları": birkaç yoğun yeşil LocalFogVolume, kaynaktan kıvrılarak yayılır.
	TMap<const ALanetBuhurdan*, TArray<TWeakObjectPtr<ALocalFogVolume>>> GPuflar;

	void PuflariKaldir(const ALanetBuhurdan* B)
	{
		if (TArray<TWeakObjectPtr<ALocalFogVolume>>* A = GPuflar.Find(B))
		{
			for (const TWeakObjectPtr<ALocalFogVolume>& P : *A)
			{
				if (P.IsValid()) { P->Destroy(); }
			}
			GPuflar.Remove(B);
		}
	}
}

ALanetBuhurdan::ALanetBuhurdan()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	USceneComponent* Kok = CreateDefaultSubobject<USceneComponent>(TEXT("Kok"));
	SetRootComponent(Kok);

	Govde = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Govde"));
	Govde->SetupAttachment(Kok);
	Govde->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	// Orijin zincirin üstü (askı halkası); gövde ~51 cm aşağıda sarkar.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> BuhurdanMesh(TEXT("/Game/Lanet/SM_Buhurdan.SM_Buhurdan"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> KureMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (BuhurdanMesh.Succeeded())
	{
		Govde->SetStaticMesh(BuhurdanMesh.Object);
	}
	else if (KureMesh.Succeeded())
	{
		Govde->SetStaticMesh(KureMesh.Object);
		Govde->SetRelativeScale3D(FVector(0.22f));   // yedek: model bulunamazsa küre
	}

	Kor = CreateDefaultSubobject<UPointLightComponent>(TEXT("Kor"));
	Kor->SetupAttachment(Kok);
	Kor->SetRelativeLocation(FVector(0.f, 0.f, -19.f));   // yeni gotik model: mum alevi, kubbe pencerelerinin altında
	Kor->SetMobility(EComponentMobility::Movable);
	Kor->SetCastShadows(false);
	Kor->SetIntensityUnits(ELightUnits::Candelas);
	Kor->SetLightColor(GKorRengi);
	Kor->SetAttenuationRadius(220.f);
	Kor->SetSourceRadius(6.f);
	Kor->SetIntensity(0.f);

	Duman = CreateDefaultSubobject<UNiagaraComponent>(TEXT("Duman"));
	Duman->SetupAttachment(Kok);
	Duman->SetRelativeLocation(FVector(0.f, 0.f, -17.f));   // kubbenin pencereleri hizasında
	Duman->bAutoActivate = false;
	static ConstructorHelpers::FObjectFinder<UNiagaraSystem> DumanSistemi(TEXT("/Game/Fishermans_Cabin/VFX/NS_Smoke.NS_Smoke"));
	if (DumanSistemi.Succeeded())
	{
		Duman->SetAsset(DumanSistemi.Object);
	}
}

void ALanetBuhurdan::Lanetle()
{
	if (bYaniyor && !bCekiliyor) { return; }
	bYaniyor = true;
	bCekiliyor = false;
	Cekilme = 0.f;
	Zaman = 0.f;
	Kor->SetIntensity(6.f);
	// (eski gri Niagara duman kapatıldı: bulutlar DumaniGuncelle ile çizilir)
	SetActorTickEnabled(true);
	UE_LOG(LogTemp, Log, TEXT("LanetBuhurdan: %s yandi."), *GetName());
}

void ALanetBuhurdan::Sondur()
{
	if (!bYaniyor || bCekiliyor) { return; }
	bCekiliyor = true;
	Cekilme = 0.f;
	Kor->SetIntensity(0.f);
	Duman->Deactivate();
}

void ALanetBuhurdan::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bYaniyor) { return; }

	if (bCekiliyor)
	{
		Cekilme += DeltaSeconds / 12.f;
		const float Kalan = 1.f - Cekilme;
		if (Kalan <= 0.f)
		{
			if (Sis) { Sis->Destroy(); Sis = nullptr; }
			if (SisIsigi) { SisIsigi->Destroy(); SisIsigi = nullptr; }
			PuflariKaldir(this);
			DumaniKaldir(this);
			bYaniyor = false;
			bCekiliyor = false;
			SetActorTickEnabled(false);
			return;
		}
		SisiGuncelle(Kalan);
		// (eski sprite duman kapalı)
		return;
	}

	Zaman += DeltaSeconds;
	// kor titremesi
	Kor->SetIntensity(5.f + 2.f * FMath::PerlinNoise1D(Zaman * 7.f) + 1.0f * FMath::PerlinNoise1D(Zaman * 19.f + 3.f));
	SisiGuncelle(FMath::Clamp(Zaman / FMath::Max(1.f, CVarSisSure.GetValueOnGameThread()), 0.f, 1.f));
	float Menzil = CVarSisYaricap.GetValueOnGameThread();
	for (const FName& Etiket : Tags)
	{
		const FString S = Etiket.ToString();
		if (S.StartsWith(TEXT("SisYaricap:"))) { Menzil = FCString::Atof(*S.Mid(11)); }
	}
	// Eski sprite duman kapatıldı (14.12): yeni AYesilDuman efekti kullanılıyor.
	(void)Menzil;
}

void ALanetBuhurdan::SisiGuncelle(float Oran)
{
	UWorld* W = GetWorld();
	if (!W) { return; }
	if (W) { return; }   // Eski sis hacmi ve ışığı kapalı (14.12): yerini AYesilDuman aldı.

	const float Buyume = Yumusat(FMath::Pow(FMath::Clamp(Oran, 0.f, 1.f), 0.7f));   // başta hızlı belirir, sonra yavaşça dolar
	const float Taban = ULocalFogVolumeComponent::GetBaseVolumeSize();
	float EnBuyuk = CVarSisYaricap.GetValueOnGameThread();
	for (const FName& Etiket : Tags)
	{
		const FString S = Etiket.ToString();
		if (S.StartsWith(TEXT("SisYaricap:"))) { EnBuyuk = FCString::Atof(*S.Mid(11)); }   // oda boyuna göre (LanetSistemi yazar)
	}
	const float Yaricap = FMath::Lerp(160.f, EnBuyuk, Buyume);
	// Sis hacmi buhurdanın biraz altında; oda yüksekliğine göre basık (tavanı aşmasın).
	const FVector Merkez = GetActorLocation() - FVector(0.f, 0.f, 80.f);

	if (!Sis)
	{
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Sis = W->SpawnActor<ALocalFogVolume>(ALocalFogVolume::StaticClass(), FTransform(Merkez), P);
	}
	if (!SisIsigi && CVarSisIsik.GetValueOnGameThread() > 0.f)
	{
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (APointLight* L = W->SpawnActor<APointLight>(APointLight::StaticClass(), FTransform(GetActorLocation()), P))
		{
			UPointLightComponent* C = L->PointLightComponent;
			C->SetMobility(EComponentMobility::Movable);
			C->SetCastShadows(false);
			C->SetIntensityUnits(ELightUnits::Candelas);
			C->SetLightColor(GSisIsik);
			C->SetSourceRadius(60.f);
			C->SetIntensity(0.f);
			SisIsigi = L;
		}
	}

	if (Sis)
	{
		Sis->SetActorLocation(Merkez);
		// yatayda tam yarıçap, düşeyde yarısı (oda yüksekliği ~3 m)
		Sis->SetActorScale3D(FVector(Yaricap / Taban, Yaricap / Taban, FMath::Min(Yaricap, 300.f) / Taban));
		if (ULocalFogVolumeComponent* C = Sis->GetComponent())
		{
			const float E = FMath::Max(Buyume, 0.4f);
			C->SetHeightFogExtinction(CVarSisYogunluk.GetValueOnGameThread() * E);
			C->SetRadialFogExtinction(CVarSisHava.GetValueOnGameThread() * E);
			C->SetHeightFogOffset(FMath::Lerp(-1.0f, -0.35f, E));
			C->SetHeightFogFalloff(600.f);
			// Dolu dolu, doygun zehir yeşili (değerler satır içi: Live Coding statikleri yeniden başlatmaz).
			C->SetFogAlbedo(FLinearColor(0.18f, 0.80f, 0.14f));
			C->SetFogEmissive(FLinearColor(0.12f, 1.00f, 0.10f) * (CVarSisParilti.GetValueOnGameThread() * E));
		}
	}
	// ---- Duman bulutları: kaynağın çevresinde dönen, büyüyen yoğun yeşil kümeler ----
	{
		TArray<TWeakObjectPtr<ALocalFogVolume>>& Puf = GPuflar.FindOrAdd(this);
		const int32 N = 0;   // eski LocalFogVolume bulutları kapalı (yerini ISM duman aldı)
		if (Puf.Num() == 0)
		{
			FActorSpawnParameters P;
			P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			for (int32 i = 0; i < N; ++i)
			{
				Puf.Add(W->SpawnActor<ALocalFogVolume>(ALocalFogVolume::StaticClass(), FTransform(Merkez), P));
			}
		}
		const float T = Zaman;
		for (int32 i = 0; i < Puf.Num(); ++i)
		{
			ALocalFogVolume* PV = Puf[i].Get();
			if (!PV) { continue; }
			const float Halka = float((i % 3) + 1) / 3.f;                       // iç/orta/dış halka
			const float Aci = i * 2.399f + T * 0.12f * ((i & 1) ? 1.f : -1.f);   // yavaş dönüş
			const float Uzak = EnBuyuk * 0.60f * Buyume * Halka;
			const float Yuk = (float((i % 3) - 1) * 55.f) + 35.f * FMath::Sin(T * 0.45f + i);
			PV->SetActorLocation(Merkez + FVector(FMath::Cos(Aci) * Uzak, FMath::Sin(Aci) * Uzak, Yuk));
			const float R = FMath::Max(80.f, FMath::Lerp(80.f, EnBuyuk * 0.55f, Buyume)) * (0.85f + 0.15f * FMath::Sin(T * 0.7f + i * 1.7f));
			PV->SetActorScale3D(FVector(R / Taban, R / Taban, FMath::Min(R, 180.f) / Taban));
			if (ULocalFogVolumeComponent* C = PV->GetComponent())
			{
				C->SetHeightFogExtinction(0.f);
				C->SetRadialFogExtinction(FMath::Max(Buyume, 0.5f) * 7.f);
				C->SetFogAlbedo(FLinearColor(0.15f, 0.85f, 0.12f));
				C->SetFogEmissive(FLinearColor(0.10f, 1.00f, 0.08f) * (0.35f * FMath::Max(Buyume, 0.4f)));
			}
		}
	}
	if (SisIsigi)
	{
		if (APointLight* L = Cast<APointLight>(SisIsigi))
		{
			L->PointLightComponent->SetAttenuationRadius(FMath::Max(250.f, Yaricap * 1.2f));
			L->PointLightComponent->SetIntensity(CVarSisIsik.GetValueOnGameThread() * Buyume);
		}
	}
}

void ALanetBuhurdan::EndPlay(const EEndPlayReason::Type Neden)
{
	PuflariKaldir(this);
	DumaniKaldir(this);
	if (Neden == EEndPlayReason::Destroyed)
	{
		if (Sis) { Sis->Destroy(); Sis = nullptr; }
		if (SisIsigi) { SisIsigi->Destroy(); SisIsigi = nullptr; }
	}
	Super::EndPlay(Neden);
}

// mahzen.MuhurVer [ad] : test için çantaya mühür koyar (varsayılan: 1. Kat Çocuk Odası mührü).
static FAutoConsoleCommandWithWorldAndArgs GMahzenMuhurVerKomutu(
	TEXT("mahzen.MuhurVer"),
	TEXT("mahzen.MuhurVer [mühür adı] — oyuncunun çantasına mühür ekler (test). Varsayılan: 1. Kat Çocuk Odası mührü."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda(
		[](const TArray<FString>& Argumanlar, UWorld* W)
{
	APawn* Pawn = W ? UGameplayStatics::GetPlayerPawn(W, 0) : nullptr;
	FArrayProperty* AP = UEtkilesimSunucu::CantaOzelligi(Pawn);
	if (!AP) { UE_LOG(LogTemp, Warning, TEXT("mahzen.MuhurVer: canta bulunamadi.")); return; }
	const FString Ad = Argumanlar.Num() > 0 ? FString::Join(Argumanlar, TEXT(" ")) : FString(TEXT("1. Kat Çocuk Odası mührü"));
	FScriptArrayHelper Dizi(AP, AP->ContainerPtrToValuePtr<void>(Pawn));
	const int32 I = Dizi.AddValue();
	CastField<FStrProperty>(AP->Inner)->SetPropertyValue(Dizi.GetRawPtr(I), Ad);
	UE_LOG(LogTemp, Log, TEXT("mahzen.MuhurVer: '%s' cantaya eklendi (%d esya)."), *Ad, Dizi.Num());
}));

// mahzen.KapiAc [oda parçası] : adı (GerekliMuhurAdi) parçayı içeren, kilidi açık ve kapalı kapıları açar (varsayılan: 1. Kat Çocuk).
static FAutoConsoleCommandWithWorldAndArgs GMahzenKapiAcKomutu(
	TEXT("mahzen.KapiAc"),
	TEXT("mahzen.KapiAc [oda adi parcasi] — o odanin kapilarini acar (test). Varsayilan: '1. Kat Çocuk'."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda(
		[](const TArray<FString>& Argumanlar, UWorld* W)
{
	if (!W) { return; }
	const FString Parca = Argumanlar.Num() > 0 ? FString::Join(Argumanlar, TEXT(" ")) : FString(TEXT("1. Kat Çocuk"));
	int32 Adet = 0;
	for (TActorIterator<AActor> It(W); It; ++It)
	{
		if (!It->GetClass()->GetName().StartsWith(TEXT("bp_kap"))) { continue; }
		const FStrProperty* S = FindFProperty<FStrProperty>(It->GetClass(), TEXT("GerekliMuhurAdi"));
		const FBoolProperty* Acik = FindFProperty<FBoolProperty>(It->GetClass(), TEXT("bAcik"));
		if (!S || !Acik || !S->GetPropertyValue_InContainer(*It).Contains(Parca)) { continue; }
		if (Acik->GetPropertyValue_InContainer(*It)) { continue; }
		if (UFunction* F = It->FindFunction(TEXT("KapiyiKullan")))
		{
			It->ProcessEvent(F, nullptr);
			++Adet;
		}
	}
	UE_LOG(LogTemp, Log, TEXT("mahzen.KapiAc: '%s' icin %d kapi acildi."), *Parca, Adet);
}));

// mahzen.Lanetle            : haritadaki tüm buhurdanları yakar (yoksa bakılan yere bir tane koyar)
// mahzen.Lanetle temizle    : hepsini söndürür
static FAutoConsoleCommandWithWorldAndArgs GMahzenLanetleKomutu(
	TEXT("mahzen.Lanetle"),
	TEXT("mahzen.Lanetle [temizle] — Lanet Buhurdanlarini yakar; haritada yoksa bakilan yere bir tane koyup yakar."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda(
		[](const TArray<FString>& Argumanlar, UWorld* W)
{
	if (!W) { return; }
	const bool bTemizle = Argumanlar.Num() > 0 && Argumanlar[0].Equals(TEXT("temizle"), ESearchCase::IgnoreCase);

	int32 Adet = 0;
	for (TActorIterator<ALanetBuhurdan> It(W); It; ++It)
	{
		bTemizle ? It->Sondur() : It->Lanetle();
		++Adet;
	}
	if (bTemizle || Adet > 0)
	{
		UE_LOG(LogTemp, Log, TEXT("mahzen.Lanetle: %d buhurdan %s."), Adet, bTemizle ? TEXT("sonduruldu") : TEXT("yakildi"));
		return;
	}

	// Haritada yok: oyuncunun baktığı noktaya bir tane koy.
	APlayerController* PC = UGameplayStatics::GetPlayerController(W, 0);
	if (!PC) { return; }
	FVector Konum; FRotator Donus;
	PC->GetPlayerViewPoint(Konum, Donus);
	FHitResult Vur;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(Lanetle), false, PC->GetPawn());
	const FVector Son = Konum + Donus.Vector() * 450.f;
	const FVector Hedef = W->LineTraceSingleByChannel(Vur, Konum, Son, ECC_Visibility, Q) ? Vur.ImpactPoint : Son;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ALanetBuhurdan* B = W->SpawnActor<ALanetBuhurdan>(ALanetBuhurdan::StaticClass(), FTransform(Hedef + FVector(0.f, 0.f, 110.f)), P))
	{
		B->Lanetle();
	}
}));
