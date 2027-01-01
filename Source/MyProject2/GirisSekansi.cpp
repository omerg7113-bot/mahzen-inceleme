#include "GirisSekansi.h"

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Brushes/SlateColorBrush.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "MahzenAyar.h"
#include "MahzenHarita.h"
#include "OyunDurumu.h"
#include "Rendering/DrawElements.h"
#include "Sound/SoundBase.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"

// GEÇİCİ (25.11, zaman tasarrufu): varsayılan 1 = açılış sekansı atlanır. Geri getirmek için 0 yap.
static TAutoConsoleVariable<int32> CVarGirisAtla(TEXT("mahzen.GirisAtla"), 1,
	TEXT("1: yeni oyun açılış sekansı hiç gösterilmez."), ECVF_Default);
static TAutoConsoleVariable<float> CVarGirisPozlama(TEXT("mahzen.GirisPozlama"), 0.3f, TEXT("Giriş çekimlerinin pozlama kayması (EV)."), ECVF_Default);
static TAutoConsoleVariable<float> CVarGirisIsik(TEXT("mahzen.GirisIsik"), 160.f, TEXT("Giriş kamerasına bağlı ışığın şiddeti (cd)."), ECVF_Default);

static FAutoConsoleCommand CmdGirisGoster(TEXT("mahzen.GirisGoster"),
	TEXT("Açılış sekansını bir sonraki oyun dünyasında (PIE'yi yeniden başlatınca) gösterir (test)."),
	FConsoleCommandDelegate::CreateLambda([]() { UGirisSekansi::SonrakiOyundaGoster(); }));

#include "GirisSekansi_Ekran.inl"

// ====================================================================== alt sistem
bool UGirisSekansi::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* W = Cast<UWorld>(Outer);
	return W && W->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

void UGirisSekansi::SonrakiOyundaGoster()
{
	GBekliyor = CVarGirisAtla.GetValueOnGameThread() == 0;
}

void UGirisSekansi::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (!GBekliyor || InWorld.GetNetMode() == NM_DedicatedServer || InWorld.GetNetMode() == NM_Client)
	{
		return;
	}
	if (InWorld.GetMapName().Contains(TEXT("AnaMenu")) || UOyunDurumu::Mod() != EOyunModu::Oynanis)
	{
		return;
	}
	GBekliyor = false;
	BaslamaZamani = FPlatformTime::Seconds();
	TickerTutamaci = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UGirisSekansi::Guncelle), 0.f);
}

void UGirisSekansi::Deinitialize()
{
	if (!bBitti)
	{
		Bitir();
	}
	if (TickerTutamaci.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(TickerTutamaci);
	}
	Super::Deinitialize();
}

void UGirisSekansi::SesCal(const TCHAR* Yol, float Ses)
{
	if (USoundBase* S = LoadObject<USoundBase>(nullptr, Yol))
	{
		if (UAudioComponent* AC = UGameplayStatics::SpawnSound2D(GetWorld(), S, Ses, 1.f, 0.f, nullptr, false, true))
		{
			AC->SetUISound(true);
		}
	}
}

void UGirisSekansi::HudGizle(bool bYeniTara)
{
	UWorld* W = GetWorld();
	if (!W)
	{
		return;
	}
	const double Simdi = FPlatformTime::Seconds();
	if (!bYeniTara && Simdi - SonHudTarama < 0.35)
	{
		return;
	}
	SonHudTarama = Simdi;
	TArray<UUserWidget*> Hepsi;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(W, Hepsi, UUserWidget::StaticClass(), false);
	for (UUserWidget* Wd : Hepsi)
	{
		if (!Wd || !Wd->IsInViewport() || Wd->GetVisibility() == ESlateVisibility::Collapsed || Wd->GetVisibility() == ESlateVisibility::Hidden)
		{
			continue;
		}
		Gizlenen.Add(Wd, Wd->GetVisibility());
		Wd->SetVisibility(ESlateVisibility::Hidden);
	}
}

void UGirisSekansi::HudGeri()
{
	for (const TPair<TWeakObjectPtr<UUserWidget>, ESlateVisibility>& P : Gizlenen)
	{
		if (UUserWidget* Wd = P.Key.Get())
		{
			if (Wd->GetVisibility() == ESlateVisibility::Hidden)
			{
				Wd->SetVisibility(P.Value);
			}
		}
	}
	Gizlenen.Reset();
}

void UGirisSekansi::Baslat(APlayerController* PC)
{
	UWorld* W = GetWorld();
	bBasladi = true;
	Denetleyici = PC;
	Sure = 0.f;
	BaslamaZamani = FPlatformTime::Seconds();

	PC->SetIgnoreMoveInput(true);
	PC->SetIgnoreLookInput(true);
	bGirdiKapali = true;

	// Sayılar: oyunun gerçek içeriğinden
	SayiOda = UMahzenHarita::ToplamMuhurSayisi(W);
	for (TActorIterator<AActor> It(W); It; ++It)
	{
		const FString Sinif = It->GetClass()->GetName();
		if (Sinif.StartsWith(TEXT("Bp_Kasa"))) { ++SayiKasa; }
		else if (Sinif.StartsWith(TEXT("bm_key"))) { ++SayiAnahtar; }
	}
	UE_LOG(LogTemp, Log, TEXT("GirisSekansi: oda %d, kasa %d, anahtar %d"), SayiOda, SayiKasa, SayiAnahtar);

	// Oyun içi varlıklar: gerçek not sayfaları, kanla yazılmış başlık, daktilo ve el yazısı fontları
	TexMahzen = LoadObject<UTexture2D>(nullptr, TEXT("/Game/assetler/Kan/Yazilar/KanYazi_Mahzen.KanYazi_Mahzen"));
	TexRitual = LoadObject<UTexture2D>(nullptr, TEXT("/Game/assetler/Kan/Yazilar/KanYazi_Ritual.KanYazi_Ritual"));
	TexNotRitual = LoadObject<UTexture2D>(nullptr, TEXT("/Game/assetler/Notlar/Resimler/Not_04_AyinSayfasi.Not_04_AyinSayfasi"));
	TexNotEv = LoadObject<UTexture2D>(nullptr, TEXT("/Game/assetler/Notlar/Resimler/Not_03_BabaArastirma.Not_03_BabaArastirma"));
	TexKagit = LoadObject<UTexture2D>(nullptr, TEXT("/Game/assetler/Notlar/T_Not_Kagit.T_Not_Kagit"));
	// Not: SpecialElite / F_Caveat Slate'te çizilmiyordu (tofu, kare dökümüyle görüldü); projenin çalışan daktilo fontu F_Mahzen.
	FontDaktilo = LoadObject<UObject>(nullptr, TEXT("/Game/Mahzen/UI/F_Mahzen.F_Mahzen"));
	FontEl = FontDaktilo;
	for (UTexture2D* Tx : { TexMahzen.Get(), TexRitual.Get(), TexNotRitual.Get(), TexNotEv.Get(), TexKagit.Get() })
	{
		if (Tx) { Tx->SetForceMipLevelsToBeResident(60.f); Tx->WaitForStreaming(); }
	}

	// Kamera
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACameraActor* K = W->SpawnActor<ACameraActor>(Cekimler[0].A, Cekimler[0].RA, P);
	if (K)
	{
		UCameraComponent* KC = K->GetCameraComponent();
		KC->bConstrainAspectRatio = false;
		FPostProcessSettings& PP = KC->PostProcessSettings;
		KC->PostProcessBlendWeight = 1.f;
		// Dünya zorluk ekranı yüzünden donuk: otomatik pozlama uyum sağlayamıyor.
		PP.bOverride_AutoExposureBias = true;           PP.AutoExposureBias = CVarGirisPozlama.GetValueOnGameThread();
		PP.bOverride_AutoExposureMinBrightness = true;  PP.AutoExposureMinBrightness = 1.0f;
		PP.bOverride_AutoExposureMaxBrightness = true;  PP.AutoExposureMaxBrightness = 1.0f;
		// Film / güvenlik kamerası görünümü
		PP.bOverride_FilmGrainIntensity = true;         PP.FilmGrainIntensity = 0.55f;
		PP.bOverride_VignetteIntensity = true;          PP.VignetteIntensity = 0.75f;
		PP.bOverride_SceneFringeIntensity = true;       PP.SceneFringeIntensity = 1.6f;
		PP.bOverride_ColorSaturation = true;            PP.ColorSaturation = FVector4(0.55, 0.62, 0.58, 1.0);
		PP.bOverride_ColorContrast = true;              PP.ColorContrast = FVector4(1.12, 1.12, 1.12, 1.0);
		PP.bOverride_BloomIntensity = true;             PP.BloomIntensity = 0.6f;
		// Kameraya bağlı loş sıcak ışık (gölgesiz); montajda yanıp söner.
		if (UPointLightComponent* I = NewObject<UPointLightComponent>(K, TEXT("GirisIsigi")))
		{
			I->SetupAttachment(K->GetRootComponent());
			I->SetRelativeLocation(FVector(40.f, 0.f, -10.f));
			I->SetIntensityUnits(ELightUnits::Candelas);
			I->SetIntensity(CVarGirisIsik.GetValueOnGameThread());
			I->SetAttenuationRadius(700.f);
			I->SetLightColor(FLinearColor(1.f, 0.78f, 0.55f));
			I->SetCastShadows(false);
			I->RegisterComponent();
			Isik = I;
		}
		Kamera = K;
	}

	// Ekran
	if (GEngine && GEngine->GameViewport)
	{
		GPerde = SNew(SGirisPerde);
		Ekran = SNew(SGirisEkrani);
		Ekran->DaktiloFont = FontDaktilo.Get();
		Ekran->ElFont = FontEl.Get();
		Ekran->FircaKur(Ekran->FircaMahzen, TexMahzen.Get());
		Ekran->FircaKur(Ekran->FircaRitual, TexRitual.Get());
		Ekran->FircaKur(Ekran->FircaNotRitual, TexNotRitual.Get());
		Ekran->FircaKur(Ekran->FircaNotEv, TexNotEv.Get());
		Ekran->FircaKur(Ekran->FircaKagit, TexKagit.Get());
		Ekran->HedefMetni = TEXT("Çakmak ve lanetleri bul  ·  Kapıya as ve yak  ·  Bütün odaları lanetle");
		Ekran->SayiOda = SayiOda;
		Ekran->SayiKasa = SayiKasa;
		Ekran->SayiAnahtar = SayiAnahtar;
		Ekran->FenerTusu = UMahzenAyar::TusHarfi(TEXT("Fener"));
		Ekran->EnvanterTusu = UMahzenAyar::TusHarfi(TEXT("Envanter"));
		Ekran->NotTusu = UMahzenAyar::TusHarfi(TEXT("NotKapi"));
		Ekran->EtkTusu = UMahzenAyar::TusHarfi(TEXT("Etkilesim"));
		Ekran->KasaTusu = UMahzenAyar::TusHarfi(TEXT("KasaAc"));
		Ekran->MuhurTusu = UMahzenAyar::TusHarfi(TEXT("Muhurle"));
		GEngine->GameViewport->AddViewportWidgetContent(GPerde.ToSharedRef(), 900);
		GEngine->GameViewport->AddViewportWidgetContent(Ekran.ToSharedRef(), 901);
	}

	// Herhangi bir tuş / tık atlar (girdi modu ne olursa olsun)
	Girdi = MakeShared<FGirisGirdiIsleyici>();
	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().RegisterInputPreProcessor(Girdi);
	}

	HudGizle(true);
	if (K)
	{
		PC->SetViewTarget(K);
	}

	// Ortam sesi
	if (USoundBase* S = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Uretilen/Halusinasyon_Ugultu.Halusinasyon_Ugultu")))
	{
		if (UAudioComponent* AC = UGameplayStatics::SpawnSound2D(W, S, 0.f, 1.f, 0.f, nullptr, false, false))
		{
			AC->SetUISound(true);
			AC->FadeIn(3.0f, 0.55f);
			Uguldu = AC;
		}
	}
}

void UGirisSekansi::KamerayiSur(float T)
{
	ACameraActor* K = Kamera.Get();
	if (!K)
	{
		return;
	}
	FVector Konum;
	FRotator R;
	float Fov = 74.f;
	bool bBulundu = false;

	// Oda montajı: her oda kısa, yavaş ilerleyen bir kare
	if (T >= T_M0 - 0.3f && T <= T_M1 + 0.3f)
	{
		const float Yerel = FMath::Clamp(T - T_M0, 0.f, ODA_SAYISI * ODA_SURE - 0.001f);
		const int32 Idx = FMath::Clamp(FMath::FloorToInt(Yerel / ODA_SURE), 0, ODA_SAYISI - 1);
		const float U = FMath::Clamp((Yerel - Idx * ODA_SURE) / ODA_SURE, 0.f, 1.f);
		const FOda& O = Odalar[Idx];
		const FVector Yon(FMath::Cos(FMath::DegreesToRadians(O.Yaw)), FMath::Sin(FMath::DegreesToRadians(O.Yaw)), 0.f);
		Konum = O.Konum + Yon * (70.f * U);
		R = FRotator(-6.f, O.Yaw + (U - 0.5f) * 4.f, 0.f);
		Fov = 80.f;
		bBulundu = true;
	}
	else
	{
		for (const FCekim& C : Cekimler)
		{
			if (T >= C.Bas - 0.6f && T <= C.Bit + 0.6f)
			{
				const float A = FMath::Clamp((T - C.Bas) / (C.Bit - C.Bas), 0.f, 1.f);
				const float E = FMath::InterpEaseInOut(0.f, 1.f, A, 1.6f);
				Konum = FMath::Lerp(C.A, C.B, E);
				R = FMath::Lerp(C.RA, C.RB, E);
				R.Yaw += FMath::Sin(T * 0.7f) * 0.6f;       // hafif el titremesi
				R.Pitch += FMath::Sin(T * 0.9f + 1.f) * 0.35f;
				Konum.Z += FMath::Sin(T * 1.3f) * 0.8f;
				Fov = C.Fov;
				bBulundu = true;
				break;
			}
		}
	}
	if (bBulundu)
	{
		K->SetActorLocationAndRotation(Konum, R);
		K->GetCameraComponent()->SetFieldOfView(Fov);
	}
}

void UGirisSekansi::Bitir()
{
	bBitti = true;
	APlayerController* PC = Denetleyici.Get();
	if (bGirdiKapali && PC)
	{
		PC->SetIgnoreMoveInput(false);
		PC->SetIgnoreLookInput(false);
	}
	bGirdiKapali = false;
	if (PC && PC->GetPawn())
	{
		PC->SetViewTarget(PC->GetPawn());
	}
	if (ACameraActor* K = Kamera.Get())
	{
		K->Destroy();
	}
	if (UAudioComponent* A = Uguldu.Get())
	{
		A->FadeOut(0.5f, 0.f);
	}
	if (UAudioComponent* A = Nabiz.Get())
	{
		A->FadeOut(0.5f, 0.f);
	}
	if (Girdi.IsValid() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(Girdi);
	}
	Girdi.Reset();
	if (GEngine && GEngine->GameViewport)
	{
		if (Ekran.IsValid())
		{
			GEngine->GameViewport->RemoveViewportWidgetContent(Ekran.ToSharedRef());
		}
		if (GPerde.IsValid())
		{
			GEngine->GameViewport->RemoveViewportWidgetContent(GPerde.ToSharedRef());
		}
	}
	Ekran.Reset();
	GPerde.Reset();
	HudGeri();
}

// 17.12: LanetSistemi.cpp'de tanımlı; harita ve eşyalar tamamen yerleşti mi (sunucu tarafı dağıtımı).
extern bool LanetEsyalarHazirMi(const UWorld* W);

bool UGirisSekansi::Guncelle(float DeltaTime)
{
	if (bBitti)
	{
		return false;
	}
	UWorld* W = GetWorld();
	if (!W)
	{
		return false;
	}
	APlayerController* PC = Denetleyici.IsValid() ? Denetleyici.Get() : UGameplayStatics::GetPlayerController(W, 0);
	if (!bBasladi)
	{
		// Oyuncu bedeni oluşana kadar bekle (en fazla 10 sn); yoksa sekans iptal.
		if (PC && PC->GetPawn())
		{
			// 17.12: harita ve eşyalar tamamen yerleşene kadar (en fazla 40 sn) oyuncu siyah ekranda bekler; eşyalar sonradan belirmesin.
			if (!LanetEsyalarHazirMi(W) && FPlatformTime::Seconds() - BaslamaZamani < 40.0)
			{
				PC->SetIgnoreMoveInput(true);
				PC->SetIgnoreLookInput(true);
				bGirdiKapali = true;
				if (PC->PlayerCameraManager) { PC->PlayerCameraManager->SetManualCameraFade(1.f, FLinearColor::Black, false); }
				return true;
			}
			if (PC->PlayerCameraManager) { PC->PlayerCameraManager->SetManualCameraFade(0.f, FLinearColor::Black, false); }
			Baslat(PC);
		}
		else if (FPlatformTime::Seconds() - BaslamaZamani > 10.0)
		{
			bBitti = true;
			return false;
		}
		return true;
	}

	const float Dt = FMath::Min(DeltaTime, 1.0f);   // gerçek zaman: düşük FPS'te de sekans süresi sabit kalır
	Sure += Dt;

	// Atlama: 1.5 sn sonra herhangi bir tuş; kararır, sonra doğrudan oyuna döner.
	if (Girdi.IsValid() && Girdi->bBasildi)
	{
		Girdi->bBasildi = false;
		if (Sure > 1.5f && AtlaZamani == -1.f && Sure < T_OYUNA)
		{
			AtlaZamani = Sure;
		}
	}
	const bool bAtlaniyor = AtlaZamani >= 0.f;
	const bool bNormal = AtlaZamani == -1.f;
	float Siyah = 1.f;
	if (bAtlaniyor)
	{
		const float Gec = Sure - AtlaZamani;
		Siyah = Yumusat(Gec / 0.45f);
		if (Gec >= 0.5f)
		{
			Sure = T_OYUNA;
			AtlaZamani = -2.f;
		}
	}

	KamerayiSur(Sure);

	// Siyah perde: çekim sınırlarında yumuşak, montajda yanıp sönen ışık
	bool bCekimde = false;
	bool bMontajda = false;
	bool bIsikKapali = false;
	float Flas = 0.f;
	int32 OdaIdx = -1;
	float OdaU = 0.f;
	FString KameraAdi;
	if (bNormal)
	{
		for (const FCekim& C : Cekimler)
		{
			if (Sure >= C.Bas - 0.5f && Sure <= C.Bit + 0.5f)
			{
				bCekimde = true;
				KameraAdi = C.Ad;
				Siyah = 1.f - Pencere(Sure, C.Bas - 0.5f, C.Bit + 0.5f, 0.7f);
			}
		}
		if (Sure >= T_M0 - 0.4f && Sure <= T_M1 + 0.4f)
		{
			bCekimde = true;
			bMontajda = true;
			Siyah = 1.f - Pencere(Sure, T_M0 - 0.4f, T_M1 + 0.4f, 0.4f);
			const float Yerel = Sure - T_M0;
			if (Yerel >= 0.f && Yerel < ODA_SAYISI * ODA_SURE)
			{
				OdaIdx = FMath::Clamp(FMath::FloorToInt(Yerel / ODA_SURE), 0, ODA_SAYISI - 1);
				OdaU = (Yerel - OdaIdx * ODA_SURE) / ODA_SURE;
				KameraAdi = Odalar[OdaIdx].Ad;
				// Her odanın başında korku filmi gibi ışık titremesi: hızlı kare-dalga, sonra kararlı
				if (OdaU < 0.42f)
				{
					const int32 N = FMath::FloorToInt(Yerel * 17.f);
					const bool bKapali = ((N * 7919 + OdaIdx * 104729) % 5) < 3;
					if (bKapali)
					{
						bIsikKapali = true;
						Siyah = FMath::Max(Siyah, 0.9f);
					}
				}
				// Kesme anında kısa beyaz parlama
				Flas = FMath::Clamp(1.f - OdaU * ODA_SURE / 0.09f, 0.f, 1.f) * 0.55f;
			}
		}
	}
	if (UPointLightComponent* I = Isik.Get())
	{
		const float Taban = CVarGirisIsik.GetValueOnGameThread();
		I->SetIntensity(bIsikKapali ? Taban * 0.1f : (bMontajda ? Taban * 1.15f : Taban));
	}

	if (Sure >= T_OYUNA)
	{
		if (SonOlayIndeksi < 1)
		{
			SonOlayIndeksi = 1;
			if (PC && PC->GetPawn())
			{
				PC->SetViewTarget(PC->GetPawn());
			}
			if (ACameraActor* K = Kamera.Get())
			{
				K->Destroy();
			}
			HudGeri();                       // zorluk ekranı vb. geri gelir
			if (UAudioComponent* A = Uguldu.Get()) { A->FadeOut(1.5f, 0.f); }
			if (UAudioComponent* A = Nabiz.Get()) { A->FadeOut(1.5f, 0.f); }
			if (bGirdiKapali && PC)
			{
				PC->SetIgnoreMoveInput(false);
				PC->SetIgnoreLookInput(false);
				bGirdiKapali = false;
			}
		}
		Siyah = 1.f - Yumusat((Sure - T_OYUNA) / (T_PERDE_ACIK - T_OYUNA));
	}
	else
	{
		HudGizle(false);   // sonradan yaratılan widget'lar da gizlenir
	}

	// Sesler
	if (SonOlayIndeksi < 0 && Sure >= T_B0)
	{
		SonOlayIndeksi = 0;
		if (USoundBase* S = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Uretilen/AnaMenu_Nabiz.AnaMenu_Nabiz")))
		{
			if (UAudioComponent* AC = UGameplayStatics::SpawnSound2D(W, S, 0.f, 1.f, 0.f, nullptr, false, false))
			{
				AC->SetUISound(true);
				AC->FadeIn(2.5f, 0.6f);
				Nabiz = AC;
			}
		}
	}
	static bool bBaslikSesi = false, bFlasSesi = false, bSayfa1 = false, bSayfa2 = false, bSayfa3 = false;
	static int32 SonOdaSesi = -1, SonTusSesi = -1;
	if (Sure < 1.f) { bBaslikSesi = bFlasSesi = bSayfa1 = bSayfa2 = bSayfa3 = false; SonOdaSesi = SonTusSesi = -1; }
	if (bNormal)
	{
		if (bMontajda && OdaIdx >= 0 && OdaIdx != SonOdaSesi)
		{
			SonOdaSesi = OdaIdx;
			SesCal(TEXT("/Game/Audio/Jumpscare/JS_Hit.JS_Hit"), 0.35f);   // her kesmede kısa vuruş
		}
		if (!bFlasSesi && Sure >= T_FLAS0)
		{
			bFlasSesi = true;
			SesCal(TEXT("/Game/Audio/Jumpscare/JS_Hit.JS_Hit"), 1.0f);
			SesCal(TEXT("/Game/Audio/Jumpscare/JS_Sub.JS_Sub"), 0.8f);
		}
		if (!bBaslikSesi && Sure >= T_BASLIK0 - 0.3f)
		{
			bBaslikSesi = true;
			SesCal(TEXT("/Game/Audio/Uretilen/Kapi_Vurma_1.Kapi_Vurma_1"), 1.0f);
			if (UAudioComponent* A = Nabiz.Get()) { A->FadeOut(1.0f, 0.f); }
		}
		if (!bSayfa1 && Sure >= T_DOC0) { bSayfa1 = true; SesCal(TEXT("/Game/assetler/Notlar/Sesler/bookFlip1.bookFlip1"), 0.8f); }
		if (!bSayfa2 && Sure >= T_BILGI0) { bSayfa2 = true; SesCal(TEXT("/Game/assetler/Notlar/Sesler/bookFlip2.bookFlip2"), 0.8f); }
		if (!bSayfa3 && Sure >= T_NASIL0) { bSayfa3 = true; SesCal(TEXT("/Game/assetler/Notlar/Sesler/bookFlip3.bookFlip3"), 0.8f); }
		// daktilo tıkırtısı: yazı yazılırken iki harfte bir
		for (int32 i = 0; i < UE_ARRAY_COUNT(Yazilar); ++i)
		{
			if (Sure >= Yazilar[i].Bas && Sure <= Yazilar[i].Bas + 2.6f)
			{
				const int32 N = FMath::FloorToInt((Sure - Yazilar[i].Bas) / 0.1f);
				const int32 Anahtar = i * 1000 + N;
				if (Anahtar != SonTusSesi && N < FCString::Strlen(Yazilar[i].Metin) / 2)
				{
					SonTusSesi = Anahtar;
					SesCal(TEXT("/Game/Audio/SFX/metalClick.metalClick"), 0.10f);
				}
			}
		}
	}

	// Ekranı doldur
	if (Ekran.IsValid() && GPerde.IsValid())
	{
		GPerde->Siyah = FMath::Clamp(Siyah, 0.f, 1.f);
		GPerde->Flas = Flas;
		Ekran->T = Sure;
		Ekran->bNormal = bNormal;
		Ekran->Cubuk = (bCekimde && Sure < T_OYUNA) ? 1.f : 0.f;
		Ekran->bKameraGorunumu = bCekimde && Sure < T_OYUNA;
		Ekran->KameraAdi = KameraAdi;
		Ekran->bGlitch = FMath::Frac(Sure * 1.7f) > 0.86f;
		Ekran->HedefA = Pencere(Sure, T_HEDEF0, T_HEDEF1, 1.0f);
		Ekran->AtlaA = (Sure > 1.5f && Sure < T_OYUNA && bNormal) ? 0.5f * Yumusat((Sure - 1.5f) / 1.0f) : 0.f;
	}

	if (Sure >= T_BITIS)
	{
		Bitir();
		return false;
	}
	return true;
}

// ====================================================================== geliştirici aracı: tek kare dökümü
// `mahzen.GirisKare <saniye>`: sekansın o andaki Slate katmanını siyah zemin üstüne Saved/GirisKare.png'ye çizer
// (PIE'den Slate yakalanamadığı için yerleşimi görmeye yarar; 3D görüntü içermez).
#include "Slate/WidgetRenderer.h"
#include "Engine/TextureRenderTarget2D.h"
#include "ImageUtils.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SNullWidget.h"
#include "HAL/FileManager.h"
#include "UObject/StrongObjectPtr.h"
#include "Misc/Paths.h"

static void GirisKareYaz(float T, const FString& FontYolu = FString())
{
	static TStrongObjectPtr<UObject> Tut[7];
	Tut[0].Reset(LoadObject<UTexture2D>(nullptr, TEXT("/Game/assetler/Kan/Yazilar/KanYazi_Mahzen.KanYazi_Mahzen")));
	Tut[1].Reset(LoadObject<UTexture2D>(nullptr, TEXT("/Game/assetler/Kan/Yazilar/KanYazi_Ritual.KanYazi_Ritual")));
	Tut[2].Reset(LoadObject<UTexture2D>(nullptr, TEXT("/Game/assetler/Notlar/Resimler/Not_04_AyinSayfasi.Not_04_AyinSayfasi")));
	Tut[3].Reset(LoadObject<UTexture2D>(nullptr, TEXT("/Game/assetler/Notlar/Resimler/Not_03_BabaArastirma.Not_03_BabaArastirma")));
	Tut[4].Reset(LoadObject<UTexture2D>(nullptr, TEXT("/Game/assetler/Notlar/T_Not_Kagit.T_Not_Kagit")));
	Tut[5].Reset(LoadObject<UObject>(nullptr, FontYolu.IsEmpty() ? TEXT("/Game/Mahzen/UI/F_Mahzen.F_Mahzen") : *FontYolu));
	Tut[6].Reset(LoadObject<UObject>(nullptr, FontYolu.IsEmpty() ? TEXT("/Game/Mahzen/UI/F_Mahzen.F_Mahzen") : *FontYolu));

	TSharedRef<SGirisEkrani> E = SNew(SGirisEkrani);
	E->DaktiloFont = Tut[5].Get();
	E->ElFont = Tut[6].Get();
	for (int32 i = 0; i < 5; ++i) { if (UTexture2D* Tx = Cast<UTexture2D>(Tut[i].Get())) { Tx->SetForceMipLevelsToBeResident(60.f); Tx->WaitForStreaming(); } }
	E->FircaKur(E->FircaMahzen, Cast<UTexture2D>(Tut[0].Get()));
	E->FircaKur(E->FircaRitual, Cast<UTexture2D>(Tut[1].Get()));
	E->FircaKur(E->FircaNotRitual, Cast<UTexture2D>(Tut[2].Get()));
	E->FircaKur(E->FircaNotEv, Cast<UTexture2D>(Tut[3].Get()));
	E->FircaKur(E->FircaKagit, Cast<UTexture2D>(Tut[4].Get()));
	E->T = T;
	E->bNormal = true;
	E->SayiOda = 22; E->SayiKasa = 22; E->SayiAnahtar = 48;
	E->HedefMetni = TEXT("Çakmak ve lanetleri bul  ·  Kapıya as ve yak  ·  Bütün odaları lanetle");
	E->FenerTusu = TEXT("K"); E->EnvanterTusu = TEXT("I"); E->NotTusu = TEXT("F"); E->EtkTusu = TEXT("Q"); E->KasaTusu = TEXT("T"); E->MuhurTusu = TEXT("E");
	E->bGlitch = FMath::Frac(T * 1.7f) > 0.86f;
	E->HedefA = Pencere(T, T_HEDEF0, T_HEDEF1, 1.0f);
	E->AtlaA = 0.4f;
	const bool bKamera = (T >= T_A0 && T <= T_A1) || (T >= T_B0 && T <= T_B1) || (T >= T_M0 && T <= T_M1);
	E->bKameraGorunumu = bKamera;
	E->Cubuk = bKamera ? 1.f : 0.f;
	E->KameraAdi = (T >= T_M0 && T <= T_M1) ? Odalar[FMath::Clamp(FMath::FloorToInt((T - T_M0) / ODA_SURE), 0, ODA_SAYISI - 1)].Ad : (T >= T_B0 ? TEXT("CAM 02  ·  TAPINAK") : TEXT("CAM 01  ·  HOL"));

	TSharedRef<SGirisPerde> Perde = SNew(SGirisPerde);
	Perde->Siyah = bKamera ? 0.f : 1.f;
	if (bKamera) { Perde->Siyah = 0.f; }
	TSharedRef<SOverlay> Kok = SNew(SOverlay)
		+ SOverlay::Slot()[ SNew(SBox)[ SNullWidget::NullWidget ] ]
		+ SOverlay::Slot()[ Perde ]
		+ SOverlay::Slot()[ E ];

	FWidgetRenderer* WR = new FWidgetRenderer(true);
	UTextureRenderTarget2D* RT = WR->DrawWidget(Kok, FVector2D(1920, 1080));
	if (RT)
	{
		const FString Yol = FPaths::ProjectSavedDir() / TEXT("GirisKare.png");
		if (FArchive* Ar = IFileManager::Get().CreateFileWriter(*Yol))
		{
			FImageUtils::ExportRenderTarget2DAsPNG(RT, *Ar);
			delete Ar;
			UE_LOG(LogTemp, Log, TEXT("GirisKare: %.1f sn -> %s"), T, *Yol);
		}
	}
	delete WR;
}

static FAutoConsoleCommand CmdGirisKare(TEXT("mahzen.GirisKare"), TEXT("mahzen.GirisKare <saniye>: sekansın Slate katmanını Saved/GirisKare.png'ye çizer."),
	FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args) { GirisKareYaz(Args.Num() > 0 ? FCString::Atof(*Args[0]) : 50.f, Args.Num() > 1 ? Args[1] : FString()); }));
