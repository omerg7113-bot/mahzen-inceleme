#include "AyIsigiSistemi.h"
#include "MyCharacter.h"
#include "EngineUtils.h"
#include "Components/LightComponent.h"
#include "Engine/Light.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

namespace
{
	TAutoConsoleVariable<float> CVarAySiddet(
		TEXT("mahzen.ay.siddet"), 1.0f,
		TEXT("Pencere ay isiklarinin siddet carpani (0 = kapali, 1 = haritadaki deger)."));
	TAutoConsoleVariable<float> CVarAyDalga(
		TEXT("mahzen.ay.dalga"), 0.10f,
		TEXT("Bulut gecisi dalgalanmasi (0..0.5): siddetin +- bu orani."));
}

bool UAyIsigiSistemi::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* W = Cast<UWorld>(Outer);
	return W && W->IsGameWorld();
}

TStatId UAyIsigiSistemi::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UAyIsigiSistemi, STATGROUP_Tickables);
}

void UAyIsigiSistemi::Tara()
{
	UWorld* W = GetWorld();
	if (!W)
	{
		return;
	}
	TSet<const ULightComponent*> Bilinen;
	for (const FAy& A : Isiklar)
	{
		if (A.Isik.IsValid())
		{
			Bilinen.Add(A.Isik.Get());
		}
	}
	for (TActorIterator<ALight> It(W); It; ++It)
	{
		if (!It->ActorHasTag(TEXT("AyIsigi")))
		{
			continue;
		}
		ULightComponent* L = It->GetLightComponent();
		if (L && !Bilinen.Contains(L))
		{
			FAy Y;
			Y.Isik = L;
			Y.Baz = L->Intensity;
				// Haritadaki renk Python'da (b,g,r) sirasi karisikligiyla turuncu-pembe kalmisti (255,178,150);
				// ay isigi soguk, hafif mavi olmali: kodda sabitle.
				L->SetLightColor(FLinearColor::FromSRGBColor(FColor(150, 178, 255)));
			Y.Faz = FMath::FRand() * 6.2831853f;
			Isiklar.Add(Y);
		}
	}
}

bool UAyIsigiSistemi::AgresifMi()
{
	if (!Kiz.IsValid())
	{
		for (TActorIterator<AMyCharacter> It(GetWorld()); It; ++It)
		{
			if (FindFProperty<FStrProperty>(It->GetClass(), TEXT("GuncelModAdi")))
			{
				Kiz = *It;
				break;
			}
		}
	}
	if (const AMyCharacter* K = Kiz.Get())
	{
		if (const FStrProperty* P = FindFProperty<FStrProperty>(K->GetClass(), TEXT("GuncelModAdi")))
		{
			return P->GetPropertyValue_InContainer(K).Equals(TEXT("Agresif"), ESearchCase::IgnoreCase);
		}
	}
	return false;
}

void UAyIsigiSistemi::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Zaman += DeltaTime;
	TaraSaati += DeltaTime;
	if (TaraSaati > 2.f)
	{
		TaraSaati = 0.f;
		Tara();
	}
	if (Isiklar.Num() == 0)
	{
		return;
	}
	Seviye = FMath::FInterpTo(Seviye, AgresifMi() ? 0.3f : 1.f, DeltaTime, 1.2f);
	const float Genel = FMath::Max(0.f, CVarAySiddet.GetValueOnGameThread());
	const float Dalga = FMath::Clamp(CVarAyDalga.GetValueOnGameThread(), 0.f, 0.5f);
	for (int32 i = Isiklar.Num() - 1; i >= 0; --i)
	{
		ULightComponent* L = Isiklar[i].Isik.Get();
		if (!L)
		{
			Isiklar.RemoveAtSwap(i);
			continue;
		}
		// iki yavas sinus (periyot ~23 sn ve ~9 sn): ayni anda herkes ayni anda degil, her isigin kendi fazi var
		const float Z = Zaman + Isiklar[i].Faz;
		const float Salinim = 1.f + Dalga * (0.65f * FMath::Sin(Z * 0.27f) + 0.35f * FMath::Sin(Z * 0.70f));
		L->SetIntensity(Isiklar[i].Baz * Genel * Seviye * Salinim);
	}
}
