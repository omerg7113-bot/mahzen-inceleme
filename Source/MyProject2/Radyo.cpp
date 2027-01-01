#include "Radyo.h"

#include "CanSistemi.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/GameStateBase.h"
#include "Net/UnrealNetwork.h"
#include "Net/VoiceConfig.h"
#include "Sound/SoundAttenuation.h"
#include "UObject/ConstructorHelpers.h"

TAutoConsoleVariable<int32> GCVarTekKisilik(TEXT("mahzen.TekKisilik"), 1,
	TEXT("1 = tek kisilik surum: co-op dugmeleri gizli, telsiz yok. 0 = co-op ve telsiz acik."));

namespace
{
	TAutoConsoleVariable<float> CVarRadyoMesafe(TEXT("mahzen.Radyo.Mesafe"), 350.f,
		TEXT("Yakin konusmada sesin tam duyuldugu ic mesafe (cm)."));
	TAutoConsoleVariable<float> CVarRadyoDusus(TEXT("mahzen.Radyo.Dusus"), 1800.f,
		TEXT("Yakin konusmada sesin sifira indigi sonum uzunlugu (cm)."));
	TAutoConsoleVariable<float> CVarRadyoAlmaMesafe(TEXT("mahzen.Radyo.AlmaMesafe"), 190.f,
		TEXT("Telsizi almak icin azami mesafe (cm)."));

	constexpr float TelsizBoyu = 22.f; // cm, en uzun kenar
	const FName TelsizEtiket(TEXT("TelsizNoktasi"));
	TWeakObjectPtr<UWorld> GKurulanDunya;

	ARadyo* EnYakinRadyo(const APawn* Pawn, bool bBakisSart)
	{
		if (!Pawn || !Pawn->GetWorld()) { return nullptr; }
		FVector Goz; FRotator Bakis;
		Pawn->GetActorEyesViewPoint(Goz, Bakis);
		const FVector Ileri = Bakis.Vector();
		const float Sinir = CVarRadyoAlmaMesafe.GetValueOnGameThread();
		ARadyo* En = nullptr;
		float EnMesafe = Sinir;
		for (TActorIterator<ARadyo> It(Pawn->GetWorld()); It; ++It)
		{
			const FVector Fark = It->GetActorLocation() - Goz;
			const float M = Fark.Size();
			if (M > EnMesafe) { continue; }
			if (bBakisSart && M > 40.f && FVector::DotProduct(Fark / M, Ileri) < 0.55f) { continue; }
			EnMesafe = M;
			En = *It;
		}
		return En;
	}
}

// ---------------------------------------------------------------------------------------------
// ARadyo
// ---------------------------------------------------------------------------------------------

ARadyo::ARadyo()
{
	bReplicates = true;
	SetReplicatingMovement(false);
	PrimaryActorTick.bCanEverTick = false;

	Govde = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Govde"));
	SetRootComponent(Govde);
	Govde->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Govde->SetMobility(EComponentMobility::Movable);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(
		TEXT("/Game/Fab/Walkie_Talkie_-_Raw_Scan/walkie_talkie_raw_scan/StaticMeshes/walkie_talkie_raw_scan.walkie_talkie_raw_scan"));
	if (Mesh.Succeeded())
	{
		Govde->SetStaticMesh(Mesh.Object);
		const float Boy = Mesh.Object->GetBounds().BoxExtent.GetMax() * 2.f;
		if (Boy > KINDA_SMALL_NUMBER)
		{
			Govde->SetRelativeScale3D(FVector(TelsizBoyu / Boy));
		}
	}
}

// ---------------------------------------------------------------------------------------------
// URadyoBileseni
// ---------------------------------------------------------------------------------------------

URadyoBileseni::URadyoBileseni()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.f;
	SetIsReplicatedByDefault(true);
}

URadyoBileseni* URadyoBileseni::Sagla(APawn* Pawn)
{
	if (!Pawn || !Pawn->HasAuthority()) { return nullptr; }
	if (URadyoBileseni* Var = Pawn->FindComponentByClass<URadyoBileseni>()) { return Var; }
	URadyoBileseni* Yeni = NewObject<URadyoBileseni>(Pawn, TEXT("RadyoBileseni"));
	Yeni->SetIsReplicated(true);
	Yeni->RegisterComponent();
	return Yeni;
}

void URadyoBileseni::DunyaKur(UWorld* Dunya)
{
	// Tek kisilik surumde telsiz yok (mahzen.TekKisilik 0 ile co-op ve telsiz acilir).
	if (GCVarTekKisilik.GetValueOnGameThread() != 0) { return; }
	if (!Dunya || Dunya->GetNetMode() == NM_Client || GKurulanDunya.Get() == Dunya) { return; }
	GKurulanDunya = Dunya;

	for (TActorIterator<ARadyo> It(Dunya); It; ++It) { return; } // zaten var

	int32 Adet = 0;
	for (TActorIterator<ATargetPoint> It(Dunya); It; ++It)
	{
		if (!It->ActorHasTag(TelsizEtiket)) { continue; }

		FVector Yer = It->GetActorLocation();
		FHitResult Vurus;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(TelsizYerlestir), false);
		if (Dunya->LineTraceSingleByChannel(Vurus, Yer + FVector(0, 0, 60.f), Yer - FVector(0, 0, 220.f), ECC_Visibility, Q))
		{
			Yer.Z = Vurus.ImpactPoint.Z;
		}

		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ARadyo* R = Dunya->SpawnActor<ARadyo>(ARadyo::StaticClass(), Yer, FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f), P);
		if (R && R->Govde)
		{
			R->Govde->UpdateBounds();
			const float Alt = R->Govde->Bounds.GetBox().Min.Z;
			R->SetActorLocation(R->GetActorLocation() + FVector(0, 0, Yer.Z - Alt));
			++Adet;
		}
	}
	UE_LOG(LogTemp, Log, TEXT("Radyo: %d telsiz yerlestirildi"), Adet);
}

void URadyoBileseni::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(URadyoBileseni, bRadyoVar);
	DOREPLIFETIME(URadyoBileseni, bTelsizBasili);
}

void URadyoBileseni::ServerRadyoAl_Implementation(ARadyo* Radyo)
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn || !Radyo || bRadyoVar) { return; }
	if (FVector::Dist(Radyo->GetActorLocation(), Pawn->GetActorLocation()) > 450.f) { return; }
	bRadyoVar = true;
	Radyo->Destroy();
}

void URadyoBileseni::ServerTelsizBasili_Implementation(bool bBasili)
{
	bTelsizBasili = bBasili && bRadyoVar;
}

void URadyoBileseni::YerelGirdi()
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (!PC) { return; }

	// Telsiz tuşu (T, basılı tut).
	const bool bBasili = bRadyoVar && PC->IsInputKeyDown(EKeys::T);
	if (bBasili != bGonderilen)
	{
		bGonderilen = bBasili;
		if (GetOwnerRole() == ROLE_Authority) { bTelsizBasili = bBasili; }
		else { ServerTelsizBasili(bBasili); }
	}

	// Telsizi al (Q).
	if (!bRadyoVar)
	{
		ARadyo* Yakin = EnYakinRadyo(Pawn, true);
		if (Yakin)
		{
			SesSayac -= GetWorld()->GetDeltaSeconds();
			const bool bQ = PC->IsInputKeyDown(EKeys::Q);
			if (bQ && !bQBasiliOnce)
			{
				if (GetOwnerRole() == ROLE_Authority)
				{
					bRadyoVar = true;
					Yakin->Destroy();
				}
				else { ServerRadyoAl(Yakin); }
				UCanBileseni::Bildirim(TEXT("Telsiz alındı. Konuşmak için T tuşunu basılı tut."), FLinearColor(0.75f, 0.9f, 0.75f), 4.f);
			}
			bQBasiliOnce = bQ;
			YakinRadyoIpucu();
		}
		else { bQBasiliOnce = PC->IsInputKeyDown(EKeys::Q); }
	}
}

void URadyoBileseni::YakinRadyoIpucu()
{
	if (SesSayac <= 0.f)
	{
		SesSayac = 1.6f;
		UCanBileseni::Bildirim(TEXT("Q: Telsizi al"), FLinearColor(0.85f, 0.85f, 0.85f), 1.7f);
	}
}

void URadyoBileseni::SesGuncelle()
{
	UWorld* W = GetWorld();
	APawn* Ben = Cast<APawn>(GetOwner());
	AGameStateBase* GS = W ? W->GetGameState() : nullptr;
	if (!GS || !Ben) { return; }

	if (!Sonum)
	{
		Sonum = NewObject<USoundAttenuation>(this, TEXT("RadyoSonum"));
		FSoundAttenuationSettings& A = Sonum->Attenuation;
		A.bAttenuate = true;
		A.bSpatialize = true;
		A.DistanceAlgorithm = EAttenuationDistanceModel::Logarithmic;
		A.AttenuationShape = EAttenuationShape::Sphere;
		A.bAttenuateWithLPF = true;
		A.LPFFrequencyAtMin = 20000.f;
		A.LPFFrequencyAtMax = 1800.f;
	}
	const float Ic = CVarRadyoMesafe.GetValueOnGameThread();
	const float Dus = CVarRadyoDusus.GetValueOnGameThread();
	Sonum->Attenuation.AttenuationShapeExtents = FVector(Ic, 0.f, 0.f);
	Sonum->Attenuation.FalloffDistance = Dus;
	Sonum->Attenuation.LPFRadiusMin = Ic;
	Sonum->Attenuation.LPFRadiusMax = Ic + Dus;

	for (APlayerState* PS : GS->PlayerArray)
	{
		if (!PS || PS == Ben->GetPlayerState()) { continue; }

		TObjectPtr<UVOIPTalker>* Bulunan = Konusmacilar.Find(PS);
		UVOIPTalker* T = Bulunan ? Bulunan->Get() : nullptr;
		if (!T)
		{
			T = PS->FindComponentByClass<UVOIPTalker>();
			if (!T) { T = UVOIPTalker::CreateTalkerForPlayer(PS); }
			if (!T) { continue; }
			Konusmacilar.Add(PS, T);
		}

		APawn* Uzak = PS->GetPawn();
		const URadyoBileseni* UR = Uzak ? Uzak->FindComponentByClass<URadyoBileseni>() : nullptr;
		const bool bTelsizle = bRadyoVar && UR && UR->bRadyoVar && UR->bTelsizBasili;

		if (bTelsizle || !Uzak)
		{
			// Telsiz: haritanın her yerinden, uzamsal olmayan (2B) ses.
			T->Settings.ComponentToAttachTo = nullptr;
			T->Settings.AttenuationSettings = nullptr;
		}
		else
		{
			T->Settings.ComponentToAttachTo = Uzak->GetRootComponent();
			T->Settings.AttenuationSettings = Sonum;
		}
	}
}

void URadyoBileseni::TickComponent(float Dt, ELevelTick Tur, FActorComponentTickFunction* Fonk)
{
	Super::TickComponent(Dt, Tur, Fonk);

	APawn* Pawn = Cast<APawn>(GetOwner());
	UWorld* W = GetWorld();
	if (!Pawn || !W || W->GetNetMode() == NM_DedicatedServer) { return; }

	if (Pawn->IsLocallyControlled())
	{
		YerelGirdi();
		SesGuncelle();
	}
}
