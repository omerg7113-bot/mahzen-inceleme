#include "MahzenGoruntu.h"
#include "Camera/CameraComponent.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "MahzenFenerAyar.h"
#include "FenerPili.h"

namespace
{
	// ---- Görünüm (fener referans görüntüleri) ----
	TAutoConsoleVariable<int32> CVarGorunum(
		TEXT("mahzen.Gorunum"), 1,
		TEXT("1: kameraya fener referans gorunumu (bloom/vinyet/doygunluk/kontrast/grain/kromatik, degerler Mahzen Fener > Gorunum) yazilir, 0: yazilmaz."));

	// ---- Pozlama testi ----
	TAutoConsoleVariable<int32> CVarPozlama(
		TEXT("mahzen.Pozlama"), 0,
		TEXT("Pozlama testi. 0: mevcut (dokunma), 1: sabit (manual), 2: otomatik ama dar aralik + yavas adaptasyon."));
	TAutoConsoleVariable<float> CVarPozlamaSabit(
		TEXT("mahzen.Pozlama.Sabit"), 0.f,
		TEXT("Mod 1: AutoExposureBias (EV). Artir = parlak, azalt = karanlik. Dogrulanmali."));
	TAutoConsoleVariable<float> CVarPozlamaMin(
		TEXT("mahzen.Pozlama.Min"), 0.6f,
		TEXT("Mod 2: en dusuk parlaklik (AutoExposureMinBrightness). Dogrulanmali (birim projenin luminance araligina bagli)."));
	TAutoConsoleVariable<float> CVarPozlamaMax(
		TEXT("mahzen.Pozlama.Max"), 0.85f,
		TEXT("Mod 2: en yuksek parlaklik (AutoExposureMaxBrightness). Min'in en fazla 2^0.5 (=0.5 EV) kati olabilir: karanlik sahnede pozlama dalgalanmasin."));
	TAutoConsoleVariable<float> CVarPozlamaYukari(
		TEXT("mahzen.Pozlama.Yukari"), 0.8f,
		TEXT("Mod 2: karanliktan aydinliga adaptasyon hizi (AutoExposureSpeedUp). Dusuk = yavas."));
	TAutoConsoleVariable<float> CVarPozlamaAsagi(
		TEXT("mahzen.Pozlama.Asagi"), 0.5f,
		TEXT("Mod 2: aydinliktan karanliga adaptasyon hizi (AutoExposureSpeedDown). Dusuk = yavas."));

	// ---- Isik kalitesi ----
	TAutoConsoleVariable<int32> CVarIsikKalitesi(
		TEXT("mahzen.IsikKalitesi"), 0,
		TEXT("0: Standart (Lumen GI kapali), 1: Yuksek (Lumen GI + yansima, kamera post-process ile). Pahali: FPS olc."));
}

bool UMahzenGoruntu::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* W = Cast<UWorld>(Outer);
	return W && W->IsGameWorld() && W->GetNetMode() != NM_DedicatedServer;
}

TStatId UMahzenGoruntu::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UMahzenGoruntu, STATGROUP_Tickables);
}

void UMahzenGoruntu::Deinitialize()
{
	Temizle(SonKamera.Get());
	Super::Deinitialize();
}

void UMahzenGoruntu::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	GeceGorusuPPSur(DeltaTime);

	UWorld* W = GetWorld();
	APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	UCameraComponent* Kam = Pawn ? Pawn->FindComponentByClass<UCameraComponent>() : nullptr;

	if (Kam != SonKamera.Get())
	{
		Temizle(SonKamera.Get());   // eski kameradaki override'ları bırak
		SonKamera = Kam;
	}
	if (Kam)
	{
		Uygula(Kam);
	}
}

void UMahzenGoruntu::GeceGorusuPPSur(float DeltaTime)
{
	UWorld* W = GetWorld();
	if (!W)
	{
		return;
	}

	// Henuz bulunamadiysa (harita yuklenirken) 2 sn'de bir ara; bulununca bir daha taramaz.
	if (!GGMid)
	{
		GGAramaKalan -= DeltaTime;
		if (GGAramaKalan > 0.f)
		{
			return;
		}
		GGAramaKalan = 2.f;
		for (TActorIterator<APostProcessVolume> It(W); It; ++It)
		{
			APostProcessVolume* V = *It;
			TArray<FWeightedBlendable>& Dizi = V->Settings.WeightedBlendables.Array;
			for (int32 i = 0; i < Dizi.Num(); ++i)
			{
				UMaterialInterface* Mat = Cast<UMaterialInterface>(Dizi[i].Object);
				if (Mat && Mat->GetPathName().Contains(TEXT("MI_PP_GeceGorusu")))
				{
					GGMid = UMaterialInstanceDynamic::Create(Mat, this);
					if (GGMid)
					{
						GGMid->SetScalarParameterValue(TEXT("Blend"), 0.f);
						Dizi[i].Object = GGMid;
						Dizi[i].Weight = 0.f;
						GGVolume = V;
						GGIndeks = i;
						GGBlend = 0.f;
					}
					break;
				}
			}
			if (GGMid)
			{
				break;
			}
		}
		return;
	}

	APostProcessVolume* V = GGVolume.Get();
	if (!V || !V->Settings.WeightedBlendables.Array.IsValidIndex(GGIndeks))
	{
		GGMid = nullptr;   // volume gitti (harita degisti): yeniden ara
		return;
	}

	// Yukari 0.125 sn, asagi 0.25 sn: gece gorusu acilirken/kapanirken yumusak gecis.
	const float Hedef = UFenerPili::GeceGorusuAktif ? 1.f : 0.f;
	GGBlend = FMath::FInterpConstantTo(GGBlend, Hedef, DeltaTime, Hedef > GGBlend ? 8.f : 4.f);
	GGMid->SetScalarParameterValue(TEXT("Blend"), GGBlend);
	V->Settings.WeightedBlendables.Array[GGIndeks].Weight = GGBlend > 0.01f ? 1.f : 0.f;   // 0 iken gecis calismaz (maliyet yok)
}

void UMahzenGoruntu::Uygula(UCameraComponent* Kam)
{
	FPostProcessSettings& PP = Kam->PostProcessSettings;
	const int32 Mod = FMath::Clamp(CVarPozlama.GetValueOnGameThread(), 0, 2);

	// ---------------- Pozlama ----------------
	if (Mod == 0)
	{
		if (bPozlamaYazildi)
		{
			Temizle(Kam);   // GI de sıfırlanır; aşağıda gerekiyorsa yeniden yazılır
		}
	}
	else
	{
		bPozlamaYazildi = true;
		PP.bOverride_AutoExposureMethod = true;
		PP.bOverride_AutoExposureMinBrightness = true;
		PP.bOverride_AutoExposureMaxBrightness = true;
		PP.bOverride_AutoExposureSpeedUp = true;
		PP.bOverride_AutoExposureSpeedDown = true;

		if (Mod == 1)
		{
			PP.AutoExposureMethod = EAutoExposureMethod::AEM_Manual;
			// Bias'ı yalnız başkası sahiplenmemişse yaz (jumpscare PozlamaDusurme'yi ezme).
			const float Sabit = CVarPozlamaSabit.GetValueOnGameThread();
			const bool bBaskasiSahip = PP.bOverride_AutoExposureBias && !(bBiasBizde && FMath::IsNearlyEqual(PP.AutoExposureBias, SonBias));
			if (!bBaskasiSahip)
			{
				PP.bOverride_AutoExposureBias = true;
				PP.AutoExposureBias = Sabit;
				bBiasBizde = true;
				SonBias = Sabit;
			}
		}
		else
		{
			PP.AutoExposureMethod = EAutoExposureMethod::AEM_Histogram;
			const float Mn = CVarPozlamaMin.GetValueOnGameThread();
			PP.AutoExposureMinBrightness = Mn;
			// Min/Max farkı en çok 0.5 EV (x1.4142): histogram pozlaması karanlıkta oynamasın.
			PP.AutoExposureMaxBrightness = FMath::Clamp(CVarPozlamaMax.GetValueOnGameThread(), Mn, Mn * 1.4142f);
			PP.AutoExposureSpeedUp = CVarPozlamaYukari.GetValueOnGameThread();
			PP.AutoExposureSpeedDown = CVarPozlamaAsagi.GetValueOnGameThread();
			// Mod 2'de bias bize ait değil: bizim yazdığımız bir değer kaldıysa bırak.
			if (bBiasBizde && PP.bOverride_AutoExposureBias && FMath::IsNearlyEqual(PP.AutoExposureBias, SonBias))
			{
				PP.bOverride_AutoExposureBias = false;
			}
			bBiasBizde = false;
		}
	}

	// ---------------- Görünüm ----------------
	GorunumUygula(Kam);

	// ---------------- Işık kalitesi ----------------
	const bool bYuksek = CVarIsikKalitesi.GetValueOnGameThread() > 0;
	if (bYuksek)
	{
		bGIYazildi = true;
		PP.bOverride_DynamicGlobalIlluminationMethod = true;
		PP.DynamicGlobalIlluminationMethod = EDynamicGlobalIlluminationMethod::Lumen;
		PP.bOverride_ReflectionMethod = true;
		PP.ReflectionMethod = EReflectionMethod::Lumen;
	}
	else if (bGIYazildi)
	{
		bGIYazildi = false;
		PP.bOverride_DynamicGlobalIlluminationMethod = false;
		PP.bOverride_ReflectionMethod = false;
	}
}

// Fener referans görünümü: kameraya bloom/vinyet/doygunluk/kontrast/grain/kromatik yazar. Başka sistem (jumpscare,
// gece görüşü...) bir alanı sahiplenmişse (override açık ve değer bizim son yazdığımızdan farklı) o alana dokunmaz.
void UMahzenGoruntu::GorunumUygula(UCameraComponent* Kam)
{
	const UMahzenFenerAyar* A = GetDefault<UMahzenFenerAyar>();
	if (CVarGorunum.GetValueOnGameThread() <= 0 || !A->bGorunumPP)
	{
		GorunumTemizle(Kam);
		return;
	}
	bGorunumYazildi = true;
	FPostProcessSettings& PP = Kam->PostProcessSettings;

	// bOverride_* alanları bit alanı (bool& bağlanamaz): bu yüzden makro. Başkası sahipliyse (override açık ve değer
	// bizim son yazdığımızdan farklı) yazma.
	auto Sahipli = [this](int32 I, bool bOv, float Simdiki)
	{
		return bOv && !(GBizde[I] && FMath::IsNearlyEqual(Simdiki, GSon[I], 1e-4f));
	};
#define MAHZEN_GOR_YAZ(I, OV, DEGER, HEDEF) \
	if (!Sahipli(I, PP.OV, PP.DEGER)) { PP.OV = true; PP.DEGER = (HEDEF); GSon[I] = (HEDEF); GBizde[I] = true; }

	MAHZEN_GOR_YAZ(0, bOverride_BloomIntensity, BloomIntensity, A->GorBloom)
	MAHZEN_GOR_YAZ(1, bOverride_BloomThreshold, BloomThreshold, A->GorBloomEsik)
	MAHZEN_GOR_YAZ(2, bOverride_VignetteIntensity, VignetteIntensity, A->GorVinyet)
	MAHZEN_GOR_YAZ(6, bOverride_SceneFringeIntensity, SceneFringeIntensity, A->GorKromatik)
	MAHZEN_GOR_YAZ(7, bOverride_MotionBlurAmount, MotionBlurAmount, 0.0f)   // netlik: hareket bulaniklagi kapali
	// Grain: gece görüşü patlaması kendi grain'ini yazarken ezme.
	if (!UFenerPili::GeceGorusuAktif)
	{
		MAHZEN_GOR_YAZ(5, bOverride_FilmGrainIntensity, FilmGrainIntensity, A->GorGrain)
	}
#undef MAHZEN_GOR_YAZ

	// Doygunluk / kontrast: FVector4 (x,y,z = RGB, w = hepsi). Sahiplik x bileşeninden okunur.
	if (!Sahipli(3, PP.bOverride_ColorSaturation, static_cast<float>(PP.ColorSaturation.X)))
	{
		PP.bOverride_ColorSaturation = true;
		PP.ColorSaturation = FVector4(A->GorDoygunluk, A->GorDoygunluk, A->GorDoygunluk, 1.0);
		GSon[3] = A->GorDoygunluk;
		GBizde[3] = true;
	}
	if (!Sahipli(4, PP.bOverride_ColorContrast, static_cast<float>(PP.ColorContrast.X)))
	{
		PP.bOverride_ColorContrast = true;
		PP.ColorContrast = FVector4(A->GorKontrast, A->GorKontrast, A->GorKontrast, 1.0);
		GSon[4] = A->GorKontrast;
		GBizde[4] = true;
	}
}

void UMahzenGoruntu::GorunumTemizle(UCameraComponent* Kam)
{
	if (Kam && bGorunumYazildi)
	{
		FPostProcessSettings& PP = Kam->PostProcessSettings;
		auto Bizim = [this](int32 I, bool bOv, float Simdiki)
		{
			return GBizde[I] && bOv && FMath::IsNearlyEqual(Simdiki, GSon[I], 1e-4f);
		};
#define MAHZEN_GOR_BIRAK(I, OV, DEGER) if (Bizim(I, PP.OV, static_cast<float>(PP.DEGER))) { PP.OV = false; }
		MAHZEN_GOR_BIRAK(0, bOverride_BloomIntensity, BloomIntensity)
		MAHZEN_GOR_BIRAK(1, bOverride_BloomThreshold, BloomThreshold)
		MAHZEN_GOR_BIRAK(2, bOverride_VignetteIntensity, VignetteIntensity)
		MAHZEN_GOR_BIRAK(3, bOverride_ColorSaturation, ColorSaturation.X)
		MAHZEN_GOR_BIRAK(4, bOverride_ColorContrast, ColorContrast.X)
		MAHZEN_GOR_BIRAK(5, bOverride_FilmGrainIntensity, FilmGrainIntensity)
		MAHZEN_GOR_BIRAK(6, bOverride_SceneFringeIntensity, SceneFringeIntensity)
		MAHZEN_GOR_BIRAK(7, bOverride_MotionBlurAmount, MotionBlurAmount)
#undef MAHZEN_GOR_BIRAK
	}
	bGorunumYazildi = false;
	for (int32 I = 0; I < GorunumAlan; ++I)
	{
		GBizde[I] = false;
	}
}

void UMahzenGoruntu::Temizle(UCameraComponent* Kam)
{
	GorunumTemizle(Kam);
	if (Kam)
	{
		FPostProcessSettings& PP = Kam->PostProcessSettings;
		if (bPozlamaYazildi)
		{
			PP.bOverride_AutoExposureMethod = false;
			PP.bOverride_AutoExposureMinBrightness = false;
			PP.bOverride_AutoExposureMaxBrightness = false;
			PP.bOverride_AutoExposureSpeedUp = false;
			PP.bOverride_AutoExposureSpeedDown = false;
			if (bBiasBizde && PP.bOverride_AutoExposureBias && FMath::IsNearlyEqual(PP.AutoExposureBias, SonBias))
			{
				PP.bOverride_AutoExposureBias = false;
			}
		}
		if (bGIYazildi)
		{
			PP.bOverride_DynamicGlobalIlluminationMethod = false;
			PP.bOverride_ReflectionMethod = false;
		}
	}
	bPozlamaYazildi = false;
	bBiasBizde = false;
	bGIYazildi = false;
}
