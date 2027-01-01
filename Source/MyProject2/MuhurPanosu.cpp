#include "MuhurPanosu.h"

#include "KapiGrafi.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "UObject/UnrealType.h"

namespace
{
	/** Listede görünme sırası: koridordan içeriye doğru. */
	const TCHAR* GOdaSirasi[] = {
		TEXT("Çocuk Odası"),
		TEXT("Yatak Odası"),
		TEXT("Ofis"),
		TEXT("Lavabo"),
		TEXT("Merdiven"),
		TEXT("Mutfak"),
		TEXT("Tapınak"),
		TEXT("Kütüphane"),
		TEXT("Salon"),
		TEXT("Depo"),
		TEXT("Güvenlik Odası")
	};

	FString MuhurAdi(int32 Kat, const FString& Oda)
	{
		// Haritadaki birebir kalıp: "1. Kat Yatak Odası mührü"
		return FString::Printf(TEXT("%d. Kat %s mührü"), Kat, *Oda);
	}
}

FString UMuhurPanosu::MuhurlenenOdalarMetni(const UObject* DunyaBaglami)
{
	UWorld* Dunya = GEngine
		? GEngine->GetWorldFromContextObject(DunyaBaglami, EGetWorldErrorMode::ReturnNull)
		: nullptr;
	if (!Dunya)
	{
		return FString();
	}

	// --- 1) Mühürlenmiş kapılardan mühür adlarını topla ----------------------
	TSet<FString> Muhurlu;

	for (TActorIterator<AActor> It(Dunya); It; ++It)
	{
		AActor* A = *It;
		if (!A || !A->GetClass()->GetName().StartsWith(TEXT("bp_kap")))
		{
			continue;
		}

		FStrProperty* MuhurP = FindFProperty<FStrProperty>(A->GetClass(), TEXT("GerekliMuhurAdi"));
		FBoolProperty* DurumP = FindFProperty<FBoolProperty>(A->GetClass(), TEXT("bMuhurlenmis"));
		if (!MuhurP || !DurumP)
		{
			continue;
		}

		if (!DurumP->GetPropertyValue_InContainer(A))
		{
			continue;
		}

		const FString Ad = MuhurP->GetPropertyValue_InContainer(A);
		if (!Ad.IsEmpty())
		{
			Muhurlu.Add(Ad);
		}
	}

	// Ek koşullar kapı grafından: bir odaya AÇILAN başka bir odanın kapısı varsa o mühür de beklenir.
	// Yeni krokilerde oda-oda kapı yok, harita boş kalır.
	const TMap<FString, FString> EkKosulHaritasi = FMahzenKapiGrafi::Kur(Dunya).EkKosulHaritasi();

	// --- 2) Kat kat yaz ------------------------------------------------------
	FString Metin;

	for (int32 Kat = 1; Kat <= 2; ++Kat)
	{
		TArray<FString> Yazilacak;

		for (const TCHAR* OdaRaw : GOdaSirasi)
		{
			const FString Oda(OdaRaw);

			if (!Muhurlu.Contains(MuhurAdi(Kat, Oda)))
			{
				continue;
			}

			if (const FString* Ek = EkKosulHaritasi.Find(Oda))
			{
				if (!Muhurlu.Contains(MuhurAdi(Kat, *Ek)))
				{
					continue;   // odaya açılan diğer kapı hâlâ açık
				}
			}

			Yazilacak.Add(Oda);
		}

		if (Yazilacak.Num() == 0)
		{
			continue;
		}

		if (!Metin.IsEmpty())
		{
			Metin += TEXT("\n");
		}
		Metin += FString::Printf(TEXT("%d. Kat"), Kat);
		for (const FString& Oda : Yazilacak)
		{
			Metin += TEXT("\n  ") + Oda;
		}
	}

	return Metin;
}
