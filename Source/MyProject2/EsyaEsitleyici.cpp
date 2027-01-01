#include "EsyaEsitleyici.h"
#include "OyunDurumu.h"
#include "Containers/Ticker.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"
#include "UObject/UnrealType.h"

namespace
{
	/** Gerçek zamanlı tik: dünya zamanı zorluk/ön salon ekranında donuyor. */
	constexpr float TikAraligi = 0.5f;
	constexpr float KonumToleransi = 8.0f;   // cm: bundan yakınsa dokunma (sarsıntı olmasın)

	bool EsyaSinifiMi(const AActor* A)
	{
		if (!A)
		{
			return false;
		}
		const FString Ad = A->GetClass()->GetName();
		return Ad.StartsWith(TEXT("bm_key")) || Ad.StartsWith(TEXT("neckale")) || Ad.StartsWith(TEXT("kasaanahtar"))
			|| Ad.StartsWith(TEXT("Bp_Kasa"));
	}
}

AEsyaEsitleyici::AEsyaEsitleyici()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(2.f);
	PrimaryActorTick.bCanEverTick = false;
}

void AEsyaEsitleyici::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AEsyaEsitleyici, Esyalar);
	DOREPLIFETIME(AEsyaEsitleyici, Isimler);
	DOREPLIFETIME(AEsyaEsitleyici, AsiliKapilar);
}

AEsyaEsitleyici* AEsyaEsitleyici::Bul(const UWorld* Dunya)
{
	if (!Dunya) { return nullptr; }
	for (TActorIterator<AEsyaEsitleyici> It(Dunya); It; ++It) { return *It; }
	return nullptr;
}

void AEsyaEsitleyici::AskiYaz(AActor* Kapi, bool bAsili)
{
	if (!HasAuthority() || !Kapi) { return; }
	if (bAsili) { AsiliKapilar.AddUnique(Kapi); }
	else if (AsiliKapilar.Remove(Kapi) == 0) { return; }
	ForceNetUpdate();
}

void AEsyaEsitleyici::SunucuIsimler()
{
	// Sınıf başına gezinme: bütün dünyayı taramaz.
	static TWeakObjectPtr<UClass> Siniflar[2];
	static const TCHAR* Yollar[2] = { TEXT("/Game/bm_key.bm_key_C"), TEXT("/Game/blueprint/neckale.neckale_C") };
	TSet<const AActor*> Bilinen;
	for (const TWeakObjectPtr<AActor>& Z : Izlenenler) { if (Z.IsValid()) { Bilinen.Add(Z.Get()); } }

	TArray<FEsyaIsim> Yeni;
	for (int32 i = 0; i < 2; ++i)
	{
		if (!Siniflar[i].IsValid()) { Siniflar[i] = LoadClass<AActor>(nullptr, Yollar[i]); }
		UClass* S = Siniflar[i].Get();
		const FStrProperty* P = S ? FindFProperty<FStrProperty>(S, TEXT("anahtarısmı")) : nullptr;
		if (!P) { continue; }
		for (TActorIterator<AActor> It(GetWorld(), S); It; ++It)
		{
			if (Bilinen.Contains(*It) || It->IsActorBeingDestroyed()) { continue; }
			FEsyaIsim E;
			E.Aktor = *It;
			E.Isim = P->GetPropertyValue_InContainer(*It);
			Yeni.Add(E);
		}
	}
	bool bDegisti = Yeni.Num() != Isimler.Num();
	for (int32 i = 0; !bDegisti && i < Yeni.Num(); ++i)
	{
		bDegisti = Yeni[i].Aktor != Isimler[i].Aktor || Yeni[i].Isim != Isimler[i].Isim;
	}
	if (bDegisti)
	{
		Isimler = MoveTemp(Yeni);
		ForceNetUpdate();
	}
}

void AEsyaEsitleyici::OnRep_Isimler()
{
	for (const FEsyaIsim& E : Isimler)
	{
		AActor* A = E.Aktor;
		const FStrProperty* P = A ? FindFProperty<FStrProperty>(A->GetClass(), TEXT("anahtarısmı")) : nullptr;
		if (P && P->GetPropertyValue_InContainer(A) != E.Isim) { P->SetPropertyValue_InContainer(A, E.Isim); }
	}
}

void AEsyaEsitleyici::Baslat(UWorld* Dunya)
{
	if (!Dunya || !Dunya->IsGameWorld() || Dunya->GetNetMode() != NM_ListenServer)
	{
		return;
	}
	if (UOyunDurumu::Mod() != EOyunModu::Oynanis)
	{
		return;
	}
	for (TActorIterator<AEsyaEsitleyici> It(Dunya); It; ++It)
	{
		return;   // zaten var
	}
	FActorSpawnParameters Par;
	Par.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Dunya->SpawnActor<AEsyaEsitleyici>(FVector::ZeroVector, FRotator::ZeroRotator, Par);
}

void AEsyaEsitleyici::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		// Başlangıçtaki eşyaları bir kez topla (sonradan doğanlar kendi replikasyonuyla gelir).
		if (UWorld* W = GetWorld())
		{
			for (TActorIterator<AActor> It(W); It; ++It)
			{
				if (EsyaSinifiMi(*It))
				{
					Izlenenler.Add(*It);
				}
			}
		}
		UE_LOG(LogTemp, Log, TEXT("EsyaEsitleyici: sunucuda %d esya izleniyor"), Izlenenler.Num());
		SunucuGuncelle();
	}

	TikTutamaci = FTSTicker::GetCoreTicker().AddTicker(
		FTickerDelegate::CreateUObject(this, &AEsyaEsitleyici::Tikla), TikAraligi);
}

void AEsyaEsitleyici::EndPlay(const EEndPlayReason::Type Neden)
{
	FTSTicker::GetCoreTicker().RemoveTicker(TikTutamaci);
	Super::EndPlay(Neden);
}

bool AEsyaEsitleyici::Tikla(float DeltaTime)
{
	if (!IsValid(this) || !GetWorld())
	{
		return false;
	}
	if (HasAuthority())
	{
		SunucuGuncelle();
		SunucuIsimler();
	}
	else
	{
		OnRep_Isimler();   // aktörü listeden sonra gelen eşya
		IstemciUygula();   // eşya sonradan oluştuysa / bulunamadıysa yeniden dene
	}
	return true;
}

void AEsyaEsitleyici::SunucuGuncelle()
{
	TArray<FEsyaDurumu> Yeni;
	Yeni.Reserve(Izlenenler.Num());
	for (int32 i = 0; i < Izlenenler.Num(); ++i)
	{
		// Yok olan aktörün adı/konumu eski listeden alınır (toplandı).
		FEsyaDurumu D;
		const AActor* A = Izlenenler[i].Get();
		if (A)
		{
			D.Ad = A->GetFName();
			D.Konum = A->GetActorLocation();
			D.bVar = true;
		}
		else if (Esyalar.IsValidIndex(i))
		{
			D = Esyalar[i];
			D.bVar = false;
		}
		else
		{
			continue;
		}
		Yeni.Add(D);
	}

	// Değişiklik yoksa ağa yazma.
	bool bDegisti = (Yeni.Num() != Esyalar.Num());
	for (int32 i = 0; !bDegisti && i < Yeni.Num(); ++i)
	{
		bDegisti = Yeni[i].Ad != Esyalar[i].Ad || Yeni[i].bVar != Esyalar[i].bVar
			|| FVector::Dist(FVector(Yeni[i].Konum), FVector(Esyalar[i].Konum)) > 1.0f;
	}
	if (bDegisti)
	{
		Esyalar = MoveTemp(Yeni);
		ForceNetUpdate();
	}
}

void AEsyaEsitleyici::OnRep_Esyalar()
{
	IstemciUygula();
}

void AEsyaEsitleyici::IstemciUygula()
{
	UWorld* W = GetWorld();
	if (!W || Esyalar.Num() == 0)
	{
		return;
	}

	// Yerel kopyaları ada göre bul (bulunamayan varsa en çok 3 sn'de bir tara).
	bool bEksikVar = false;
	for (const FEsyaDurumu& D : Esyalar)
	{
		const TWeakObjectPtr<AActor>* Var = YerelKopyalar.Find(D.Ad);
		if (!Var || !Var->IsValid())
		{
			if (D.bVar)
			{
				bEksikVar = true;
			}
		}
	}
	if (bEksikVar && (FPlatformTime::Seconds() - SonYerelAramaZamani) > 3.0)
	{
		SonYerelAramaZamani = FPlatformTime::Seconds();
		for (TActorIterator<AActor> It(W); It; ++It)
		{
			if (EsyaSinifiMi(*It))
			{
				YerelKopyalar.Add(It->GetFName(), *It);
			}
		}
	}

	for (const FEsyaDurumu& D : Esyalar)
	{
		AActor* A = nullptr;
		if (const TWeakObjectPtr<AActor>* Var = YerelKopyalar.Find(D.Ad))
		{
			A = Var->Get();
		}
		if (!A)
		{
			continue;
		}

		if (D.bVar)
		{
			if (A->GetClass()->GetName().StartsWith(TEXT("Bp_Kasa")) && A->IsHidden())
			{
				A->SetActorHiddenInGame(false);   // kasa bu makinede gizlenmişse geri göster
			}
			const FVector Hedef(D.Konum);
			if (FVector::Dist(A->GetActorLocation(), Hedef) > KonumToleransi)
			{
				A->SetActorLocation(Hedef, false, nullptr, ETeleportType::TeleportPhysics);
			}
		}
		else if (!A->IsActorBeingDestroyed())
		{
			// Sunucuda toplanmış; bu makinede hâlâ görünüyorsa kaldır.
			if (A->GetIsReplicated())
			{
				A->SetActorHiddenInGame(true);
				A->SetActorEnableCollision(false);
			}
			else
			{
				A->Destroy();
			}
		}
	}
}
