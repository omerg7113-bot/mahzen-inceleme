// Ekrandaki debug yazılarını (Blueprint PrintString / AddOnScreenDebugMessage) tek yerden yönetir.
//
// `mahzen.DebugMetin` 0 (varsayılan) iken motorun ekran mesajları kapalıdır; 1 yapılınca açılır.
// Shipping derlemede CVar ne olursa olsun HER ZAMAN kapalıdır.
//
// Kapsam: yalnız GEngine->bEnableOnScreenDebugMessages bayrağı. `stat ...` ekranları ve
// ShowFlag tabanlı çizimler bundan etkilenmez.

#include "CoreMinimal.h"
#include "Camera/CameraComponent.h"
#include "Components/LightComponent.h"
#include "Engine/Engine.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"

namespace
{
	TAutoConsoleVariable<int32> CVarDebugMetin(
		TEXT("mahzen.DebugMetin"), 0,
		TEXT("1: ekrandaki debug yazilari (PrintString vb.) gorunur, 0: gizli (varsayilan). Shipping'de hep gizli."));

	void DebugMetinUygula()
	{
		if (!GEngine)
		{
			return;
		}
#if UE_BUILD_SHIPPING
		const bool bAcik = false;
#else
		const bool bAcik = CVarDebugMetin.GetValueOnGameThread() > 0;
#endif
		if ((GEngine->bEnableOnScreenDebugMessages != 0) != bAcik)
		{
			GEngine->bEnableOnScreenDebugMessages = bAcik ? 1 : 0;
		}
		if (!bAcik)
		{
			GEngine->ClearOnScreenDebugMessages();   // açık kalmış/biriken geliştirici yazıları (ör. SoundWave uyarıları) görünmesin
		}
	}

	// Motor her karede CVar sink'lerini çağırır: hem açılışta hem komutla değişince uygulanır.
	FAutoConsoleVariableSink GDebugMetinSink(FConsoleCommandDelegate::CreateStatic(&DebugMetinUygula));
}

#if !UE_BUILD_SHIPPING
// TEST KOMUTU: ekran görüntüsü alırken hangi ayarda olduğunu not etmek için GÜNCEL CVar değerlerini yazar
// (konsol + Output Log). Yalnız Development/Test derlemesi. CVar'lar adıyla okunur, bu yüzden dosyalar arası bağımlılık yok.
static FAutoConsoleCommandWithOutputDevice GTestDurumuKomutu(
	TEXT("mahzen.TestDurumu"),
	TEXT("Pozlama, isik kalitesi, jumpscare dongusu, debug metni ve pil titremesi CVar'larinin guncel degerlerini yazar."),
	FConsoleCommandWithOutputDeviceDelegate::CreateLambda([](FOutputDevice& Ar)
	{
		auto Oku = [](const TCHAR* Ad) -> FString
		{
			if (IConsoleVariable* CV = IConsoleManager::Get().FindConsoleVariable(Ad))
			{
				return CV->GetString();
			}
			return TEXT("(tanimli degil)");
		};

		const FString PozMod = Oku(TEXT("mahzen.Pozlama"));
		FString PozAyrinti;
		if (PozMod == TEXT("1"))
		{
			PozAyrinti = FString::Printf(TEXT("sabit=%s"), *Oku(TEXT("mahzen.Pozlama.Sabit")));
		}
		else if (PozMod == TEXT("2"))
		{
			PozAyrinti = FString::Printf(TEXT("min=%s max=%s yukari=%s asagi=%s"),
				*Oku(TEXT("mahzen.Pozlama.Min")), *Oku(TEXT("mahzen.Pozlama.Max")),
				*Oku(TEXT("mahzen.Pozlama.Yukari")), *Oku(TEXT("mahzen.Pozlama.Asagi")));
		}
		else
		{
			PozAyrinti = TEXT("(mevcut davranis, sistem dokunmuyor)");
		}

		Ar.Logf(TEXT("=== mahzen.TestDurumu ==="));
		Ar.Logf(TEXT("Pozlama modu      : %s  %s"), *PozMod, *PozAyrinti);
		Ar.Logf(TEXT("Pozlama (hepsi)   : Sabit=%s Min=%s Max=%s Yukari=%s Asagi=%s"),
			*Oku(TEXT("mahzen.Pozlama.Sabit")), *Oku(TEXT("mahzen.Pozlama.Min")), *Oku(TEXT("mahzen.Pozlama.Max")),
			*Oku(TEXT("mahzen.Pozlama.Yukari")), *Oku(TEXT("mahzen.Pozlama.Asagi")));
		Ar.Logf(TEXT("Isik kalitesi     : %s  (0 Standart, 1 Yuksek/Lumen)"), *Oku(TEXT("mahzen.IsikKalitesi")));
		Ar.Logf(TEXT("JumpscareDongu    : %s  (0 kapali)"), *Oku(TEXT("mahzen.JumpscareDongu")));
		Ar.Logf(TEXT("DebugMetin        : %s  (0 gizli)"), *Oku(TEXT("mahzen.DebugMetin")));
		Ar.Logf(TEXT("FenerPilTitreme   : %s  (1 acik)"), *Oku(TEXT("mahzen.FenerPilTitreme")));
		Ar.Logf(TEXT("JsSesSeviyesi     : %s  (1 = degismez)"), *Oku(TEXT("mahzen.JsSesSeviyesi")));
		Ar.Logf(TEXT("JsSarsintiCarpani : %s  (1 = degismez)"), *Oku(TEXT("mahzen.JsSarsintiCarpani")));
		Ar.Logf(TEXT("FlasAzalt (foto)  : %s  (CVar; ini ayari ayrica okunur)"), *Oku(TEXT("mahzen.FlasAzalt")));
	}));

// GORSEL DURUM: oyunda hangi GI/yansima/golge/AA yolunun gercekten etkin oldugunu tek yerde yazar (Development/Test).
// GI ve yansima icin oncelik: kamera post-process override > PostProcessVolume override > proje ayari (r.* CVar).
static FAutoConsoleCommandWithOutputDevice GGorselDurumKomutu(
	TEXT("mahzen.GorselDurum"),
	TEXT("Etkin GI/yansima yontemi, VSM, AA, ekran yuzdesi, mahzen.* gorsel CVar'lari, isik butcesi ve golge atan hareketli isik sayisini yazar."),
	FConsoleCommandWithOutputDeviceDelegate::CreateLambda([](FOutputDevice& Ar)
	{
		auto Oku = [](const TCHAR* Ad) -> FString
		{
			if (IConsoleVariable* CV = IConsoleManager::Get().FindConsoleVariable(Ad))
			{
				return CV->GetString();
			}
			return TEXT("(tanimli degil)");
		};

		UWorld* Dunya = nullptr;
		if (GEngine)
		{
			for (const FWorldContext& Ctx : GEngine->GetWorldContexts())
			{
				if (Ctx.World() && (Ctx.WorldType == EWorldType::Game || Ctx.WorldType == EWorldType::PIE))
				{
					Dunya = Ctx.World();
					break;
				}
			}
		}

		const int32 ProjeGI = FCString::Atoi(*Oku(TEXT("r.DynamicGlobalIlluminationMethod")));
		const int32 ProjeYansima = FCString::Atoi(*Oku(TEXT("r.ReflectionMethod")));
		auto GIAdi = [](int32 D) { return D == 0 ? TEXT("Yok") : (D == 1 ? TEXT("Lumen") : (D == 2 ? TEXT("SSGI") : (D == 3 ? TEXT("Eklenti") : TEXT("?")))); };
		auto YansimaAdi = [](int32 D) { return D == 0 ? TEXT("Yok") : (D == 1 ? TEXT("Lumen") : (D == 2 ? TEXT("SSR") : TEXT("?"))); };

		FString GIKaynak = TEXT("proje ayari (r.DynamicGlobalIlluminationMethod)");
		FString YansimaKaynak = TEXT("proje ayari (r.ReflectionMethod)");
		int32 EtkinGI = ProjeGI;
		int32 EtkinYansima = ProjeYansima;
		int32 GolgeliHareketli = 0;
		int32 HareketliToplam = 0;

		if (Dunya)
		{
			// PostProcessVolume'lar (oncelik sirasi basitce: unbound ve herhangi biri override ediyorsa o).
			for (TActorIterator<APostProcessVolume> It(Dunya); It; ++It)
			{
				const FPostProcessSettings& S = (*It)->Settings;
				if (S.bOverride_DynamicGlobalIlluminationMethod)
				{
					EtkinGI = static_cast<int32>(S.DynamicGlobalIlluminationMethod);
					GIKaynak = FString::Printf(TEXT("PostProcessVolume '%s' override"), *(*It)->GetName());
				}
				if (S.bOverride_ReflectionMethod)
				{
					EtkinYansima = static_cast<int32>(S.ReflectionMethod);
					YansimaKaynak = FString::Printf(TEXT("PostProcessVolume '%s' override"), *(*It)->GetName());
				}
			}
			// Yerel oyuncunun kamera post-process'i (en yuksek oncelik).
			APlayerController* PC = Dunya->GetFirstPlayerController();
			APawn* Pawn = PC ? PC->GetPawn() : nullptr;
			UCameraComponent* Kam = Pawn ? Pawn->FindComponentByClass<UCameraComponent>() : nullptr;
			if (Kam)
			{
				const FPostProcessSettings& S = Kam->PostProcessSettings;
				if (S.bOverride_DynamicGlobalIlluminationMethod)
				{
					EtkinGI = static_cast<int32>(S.DynamicGlobalIlluminationMethod);
					GIKaynak = TEXT("kamera post-process override (mahzen.IsikKalitesi)");
				}
				if (S.bOverride_ReflectionMethod)
				{
					EtkinYansima = static_cast<int32>(S.ReflectionMethod);
					YansimaKaynak = TEXT("kamera post-process override (mahzen.IsikKalitesi)");
				}
			}
			else
			{
				GIKaynak += TEXT(" [kamera bulunamadi]");
			}

			for (TObjectIterator<ULightComponent> It; It; ++It)
			{
				const ULightComponent* L = *It;
				if (!L || L->GetWorld() != Dunya || L->Mobility != EComponentMobility::Movable || !L->IsVisible())
				{
					continue;
				}
				++HareketliToplam;
				if (L->CastShadows)
				{
					++GolgeliHareketli;
				}
			}
		}

		Ar.Logf(TEXT("=== mahzen.GorselDurum ==="));
		Ar.Logf(TEXT("Dunya             : %s"), Dunya ? *Dunya->GetName() : TEXT("(oyun dunyasi yok: oyun/PIE icinde calistirin)"));
		Ar.Logf(TEXT("GI (etkin)        : %s   <- %s   | proje: %s"), GIAdi(EtkinGI), *GIKaynak, GIAdi(ProjeGI));
		Ar.Logf(TEXT("Yansima (etkin)   : %s   <- %s   | proje: %s"), YansimaAdi(EtkinYansima), *YansimaKaynak, YansimaAdi(ProjeYansima));
		Ar.Logf(TEXT("VSM               : r.Shadow.Virtual.Enable=%s"), *Oku(TEXT("r.Shadow.Virtual.Enable")));
		Ar.Logf(TEXT("AA                : r.AntiAliasingMethod=%s (0 Yok,1 FXAA,2 TAA,3 MSAA,4 TSR)"), *Oku(TEXT("r.AntiAliasingMethod")));
		Ar.Logf(TEXT("Ekran yuzdesi     : r.ScreenPercentage=%s"), *Oku(TEXT("r.ScreenPercentage")));
		Ar.Logf(TEXT("mahzen.IsikKalitesi=%s  mahzen.Pozlama=%s  mahzen.Gorunum=%s"),
			*Oku(TEXT("mahzen.IsikKalitesi")), *Oku(TEXT("mahzen.Pozlama")), *Oku(TEXT("mahzen.Gorunum")));
		Ar.Logf(TEXT("IsikButcesi       : acik=%s Maks=%s Menzil=%s | OdaEleme=%s Atlama=%s"),
			*Oku(TEXT("mahzen.IsikButcesi")), *Oku(TEXT("mahzen.IsikButcesi.Maks")), *Oku(TEXT("mahzen.IsikButcesi.Menzil")),
			*Oku(TEXT("mahzen.OdaEleme")), *Oku(TEXT("mahzen.OdaEleme.Atlama")));
		Ar.Logf(TEXT("Golge atan hareketli isik: %d  (gorunur hareketli isik toplami: %d)"), GolgeliHareketli, HareketliToplam);
	}));
#endif
