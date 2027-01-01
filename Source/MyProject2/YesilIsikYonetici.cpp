#include "YesilIsikYonetici.h"
#include "Components/LightComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GorevSistemi.h"

AYesilIsikYonetici::AYesilIsikYonetici()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Kok"));
}

void AYesilIsikYonetici::BeginPlay()
{
	Super::BeginPlay();
	UWorld* W = GetWorld();
	if (!W || !W->IsGameWorld()) return;
	TMap<FName, int32> Harita;
	for (TActorIterator<AActor> It(W); It; ++It)
	{
		AActor* A = *It;
		if (!A->ActorHasTag(TEXT("YesilTitrek"))) continue;
		FName GrpEtiket = NAME_None; int32 Desen = 0;
		for (const FName& T : A->Tags)
		{
			const FString S = T.ToString();
			if (S.StartsWith(TEXT("Grp_"))) GrpEtiket = T;
			else if (S.StartsWith(TEXT("Desen_"))) Desen = FCString::Atoi(*S.RightChop(6));
		}
		if (GrpEtiket.IsNone()) continue;
		int32* Idx = Harita.Find(GrpEtiket);
		if (!Idx)
		{
			FGrup Yeni;
			Yeni.Desen = FMath::Clamp(Desen, 0, 3);
			Yeni.Rastgele.Initialize(GetTypeHash(GrpEtiket.ToString()));
			Yeni.Faz = Yeni.Rastgele.FRandRange(0.0f, 6.2831853f);
			Yeni.Periyot = Yeni.Rastgele.FRandRange(3.0f, 6.0f);
			Yeni.DurumKalan = Yeni.Rastgele.FRandRange(0.5f, 6.0f);
			Yeni.Merkez = A->GetActorLocation();
			Idx = &Harita.Add(GrpEtiket, Gruplar.Add(Yeni));
		}
		FGrup& G = Gruplar[*Idx];
		TArray<ULightComponent*> Isiklar; A->GetComponents<ULightComponent>(Isiklar);
		for (ULightComponent* L : Isiklar) { G.Isiklar.Add(L); G.BazSiddet.Add(L->Intensity); }
		TArray<UPrimitiveComponent*> Meshler; A->GetComponents<UPrimitiveComponent>(Meshler);
		for (UPrimitiveComponent* P : Meshler)
		{
			if (P->GetNumMaterials() <= 0) continue;
			if (UMaterialInstanceDynamic* M = P->CreateAndSetMaterialInstanceDynamic(0)) G.Malzemeler.Add(M);
		}
	}
}

float AYesilIsikYonetici::Hesapla(FGrup& G, float DT, float Zaman) const
{
	const float Hiz = FMath::Max(0.05f, HizCarpani);
	switch (G.Desen)
	{
	case 1: // nefes
	{
		const float V = 0.5f + 0.5f * FMath::Sin(Zaman * Hiz * UE_TWO_PI / G.Periyot + G.Faz);
		return FMath::Max(0.03f, FMath::Pow(V, 1.7f));
	}
	case 3: // kalp atisi
	{
		const float T = FMath::Fmod(Zaman * Hiz + G.Faz, 2.4f);
		auto Darbe = [](float x) { return x < 0.0f ? 0.0f : FMath::Exp(-x * 9.0f); };
		return FMath::Clamp(0.07f + 0.93f * FMath::Max(Darbe(T), 0.8f * Darbe(T - 0.32f)), 0.0f, 1.0f);
	}
	case 2: // bozuk tup: 0 uzun sonuk, 1 kekeleme, 2 acik
	{
		G.DurumKalan -= DT * Hiz;
		if (G.DurumKalan <= 0.0f)
		{
			if (G.Durum == 0) { G.Durum = 1; G.KalanKekeleme = G.Rastgele.RandRange(3, 7); G.DurumKalan = G.Rastgele.FRandRange(0.12f, 0.3f); G.Deger = 1.0f; }
			else if (G.Durum == 1)
			{
				G.Deger = (G.Deger > 0.5f) ? 0.04f : 1.0f;
				if (--G.KalanKekeleme <= 0) { G.Durum = 2; G.Deger = 1.0f; G.DurumKalan = G.Rastgele.FRandRange(2.0f, 5.0f); }
				else G.DurumKalan = G.Rastgele.FRandRange(0.12f, 0.35f);
			}
			else { G.Durum = 0; G.Deger = 0.04f; G.DurumKalan = G.Rastgele.FRandRange(1.5f, 4.5f); }
		}
		return G.Deger;
	}
	default: // 0: dusme
	{
		G.DurumKalan -= DT * Hiz;
		if (G.DurumKalan <= 0.0f)
		{
			if (G.Durum == 0) { G.Durum = 1; G.KalanKekeleme = G.Rastgele.RandRange(1, 3); G.Deger = 0.06f; G.DurumKalan = G.Rastgele.FRandRange(0.12f, 0.5f); }
			else
			{
				if (G.Deger < 0.5f) { G.Deger = 1.0f; G.DurumKalan = G.Rastgele.FRandRange(0.12f, 0.3f); if (--G.KalanKekeleme <= 0) { G.Durum = 0; G.DurumKalan = G.Rastgele.FRandRange(3.0f, 9.0f); } }
				else { G.Deger = 0.06f; G.DurumKalan = G.Rastgele.FRandRange(0.12f, 0.4f); }
			}
		}
		return G.Deger;
	}
	}
}

void AYesilIsikYonetici::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld* W = GetWorld();
	if (!W || !W->IsGameWorld() || Gruplar.Num() == 0) return;
	FVector Kam = FVector::ZeroVector; FRotator KamDon;
	if (APlayerController* PC = W->GetFirstPlayerController()) PC->GetPlayerViewPoint(Kam, KamDon);
	const float Zaman = W->GetTimeSeconds();
	const float MenzilKare = GuncellemeMenzili * GuncellemeMenzili;
	const bool bElektrik = GorevElektrikVarMi(W);
	for (FGrup& G : Gruplar)
	{
		if (!bElektrik) continue;   // elektrik yok/kesik: yeşil acil ışıklar ve parlak mesh'leri de kapalı
		if (FVector::DistSquared(Kam, G.Merkez) > MenzilKare) continue;
		const float D = Hesapla(G, DeltaTime, Zaman);
		for (int32 i = 0; i < G.Isiklar.Num(); ++i)
			if (ULightComponent* L = G.Isiklar[i].Get()) L->SetIntensity(G.BazSiddet[i] * D);
		for (const TWeakObjectPtr<UMaterialInstanceDynamic>& M : G.Malzemeler)
			if (UMaterialInstanceDynamic* MI = M.Get()) MI->SetScalarParameterValue(TEXT("Parlak"), D);
	}
}
