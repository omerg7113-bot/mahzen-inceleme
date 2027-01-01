#include "MahzenKrokiAyar.h"

#include "Engine/World.h"
#include "KapiGrafi.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"

FString UMahzenKrokiAyar::HaritaAdi(const UWorld* Dunya)
{
	if (!Dunya)
	{
		return FString();
	}
	const FString Paket = UWorld::RemovePIEPrefix(Dunya->GetOutermost()->GetName());
	return FPaths::GetBaseFilename(Paket);
}

bool UMahzenKrokiAyar::KisitlariAl(const UWorld* Dunya, TMap<EMahzenOda, EMahzenOda>& Out)
{
	Out.Reset();
	const FString Harita = HaritaAdi(Dunya);
	const UMahzenKrokiAyar* Ayar = GetDefault<UMahzenKrokiAyar>();
	const FString* Satir = Ayar ? Ayar->HaritaKisitlari.Find(Harita) : nullptr;
	if (!Satir)
	{
		UE_LOG(LogTemp, Warning, TEXT("MahzenKrokiAyar: '%s' haritasi icin K8 kisit tablosu yok (DefaultGame.ini), kisitsiz calisiliyor"), *Harita);
		return false;
	}

	TArray<FString> Parcalar;
	Satir->ParseIntoArray(Parcalar, TEXT(";"), true);
	for (const FString& P : Parcalar)
	{
		FString Sol, Sag;
		EMahzenOda A, B;
		if (P.Split(TEXT(">"), &Sol, &Sag) && FMahzenKapiGrafi::OdaAdindanEnum(Sol, A) && FMahzenKapiGrafi::OdaAdindanEnum(Sag, B))
		{
			Out.Add(A, B);
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("MahzenKrokiAyar: kisit cozumlenemedi: '%s'"), *P);
		}
	}
	UE_LOG(LogTemp, Log, TEXT("MahzenKrokiAyar: %s -> %d kisit"), *Harita, Out.Num());
	return true;
}
