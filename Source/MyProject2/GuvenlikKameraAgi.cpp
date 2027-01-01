#include "GuvenlikKameraAgi.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Scene.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"
#include "GorevSistemi.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"

void GorunurIsikGozu(const FVector& Yer);   // IsikButcesi.cpp: kameranin gordugu lambalar kapanmasin

/** Karakol (30.12): 0 ve üstüyse görev kilidi aranmaz, yalnız ilk N kanal çalışır; her asılan kanıt birini söndürür. -1 = ev kuralı. */
int32 GKameraAcikSinir = -1;

AGuvenlikKameraAgi::AGuvenlikKameraAgi()
{
	PrimaryActorTick.bCanEverTick = true;
	USceneComponent* Kok = CreateDefaultSubobject<USceneComponent>(TEXT("Kok"));
	SetRootComponent(Kok);
}

void AGuvenlikKameraAgi::BeginPlay()
{
	Super::BeginPlay();
	KanallariKur();
}

void AGuvenlikKameraAgi::EndPlay(const EEndPlayReason::Type Sebep)
{
	Kanallar.Reset();
	Super::EndPlay(Sebep);
}

int32 AGuvenlikKameraAgi::AktifKanalSayisi() const
{
	int32 N = 0;
	for (const FGuvenlikKanal& K : Kanallar)
	{
		N += K.bAktif ? 1 : 0;
	}
	return N;
}

// --- kurulum -----------------------------------------------------------------

void AGuvenlikKameraAgi::KanallariKur()
{
	UWorld* Dunya = GetWorld();
	if (!Dunya)
	{
		return;
	}

	const FString KamOnek = KameraEtiketOneki.ToString();
	const FString EkrOnek = EkranEtiketOneki.ToString();

	TMap<FString, AActor*> Kameralar;
	TMap<FString, AActor*> Ekranlar;
	for (TActorIterator<AActor> It(Dunya); It; ++It)
	{
		AActor* A = *It;
		if (!A)
		{
			continue;
		}
		for (const FName& T : A->Tags)
		{
			const FString S = T.ToString();
			if (S.StartsWith(KamOnek) && Cast<ACameraActor>(A))
			{
				Kameralar.Add(S.RightChop(KamOnek.Len()), A);
			}
			else if (S.StartsWith(EkrOnek))
			{
				Ekranlar.Add(S.RightChop(EkrOnek.Len()), A);
			}
		}
	}

	TArray<FString> Anahtarlar;
	Kameralar.GetKeys(Anahtarlar);
	Anahtarlar.Sort();

	for (const FString& Anahtar : Anahtarlar)
	{
		AActor** Ekran = Ekranlar.Find(Anahtar);
		if (!Ekran || !*Ekran)
		{
			UE_LOG(LogTemp, Warning, TEXT("Guvenlik: kamera '%s' icin ekran bulunamadi, atlandi"), *Anahtar);
			continue;
		}

		FGuvenlikKanal K;
		K.Kamera = Kameralar[Anahtar];
		K.EkranAktoru = *Ekran;
		if (const ACameraActor* KA = Cast<ACameraActor>(K.Kamera))
		{
			if (const UCameraComponent* KB = KA->GetCameraComponent())
			{
				K.FOV = KB->FieldOfView;
			}
		}

		YakalayiciyiKur(K);

		if (UStaticMeshComponent* Mesh = K.EkranAktoru->FindComponentByClass<UStaticMeshComponent>())
		{
			if (UMaterialInterface* Mat = Mesh->GetMaterial(0))
			{
				K.Mid = UMaterialInstanceDynamic::Create(Mat, this);
				if (K.Mid)
				{
					K.Mid->SetTextureParameterValue(ParamGoruntu, K.Hedef);
					K.Mid->SetScalarParameterValue(ParamAcik, 1.0f);
					K.Mid->SetScalarParameterValue(ParamParazit, 1.0f);
					K.Mid->SetScalarParameterValue(ParamSenkron, 0.0f);
					K.Mid->SetScalarParameterValue(ParamKanal, static_cast<float>(Kanallar.Num() + 1));
					Mesh->SetMaterial(0, K.Mid);
				}
			}
		}
		Kanallar.Add(K);
	}

	UE_LOG(LogTemp, Log, TEXT("Guvenlik: %d kanal kuruldu (%d kamera, %d ekran)"),
		Kanallar.Num(), Kameralar.Num(), Ekranlar.Num());
}

void AGuvenlikKameraAgi::YakalayiciyiKur(FGuvenlikKanal& K)
{
	K.Hedef = UKismetRenderingLibrary::CreateRenderTarget2D(this,
		FMath::Max(64, CozunurlukX), FMath::Max(64, CozunurlukY), RTF_RGBA8);   // 28.11: LDR kaynak için 16f gereksiz (bellek/bant genişliği)
	if (K.Hedef)
	{
		UKismetRenderingLibrary::ClearRenderTarget2D(this, K.Hedef, FLinearColor::Black);
	}

	USceneCaptureComponent2D* Y = NewObject<USceneCaptureComponent2D>(this);
	Y->SetupAttachment(GetRootComponent());
	Y->RegisterComponent();
	K.Yakalayici = Y;

	Y->TextureTarget = K.Hedef;
	Y->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
	Y->bCaptureEveryFrame = false;
	Y->bCaptureOnMovement = false;
	Y->bAlwaysPersistRenderingState = false;
	Y->MaxViewDistanceOverride = UzakKirpma;
	Y->SetAbsolute(true, true, false);
	Y->FOVAngle = K.FOV;
	if (K.Kamera)
	{
		Y->SetWorldLocationAndRotation(K.Kamera->GetActorLocation(), K.Kamera->GetActorRotation());
	}

	// Mevcut CctvSistemi ile ayni, olculerek bulunmus yakalama ayarlari.
	Y->ShowFlags.SetAntiAliasing(true);
	Y->ShowFlags.SetTemporalAA(false);
	Y->ShowFlags.SetMotionBlur(false);
	Y->ShowFlags.SetBloom(false);
	Y->ShowFlags.SetScreenSpaceReflections(false);
	Y->ShowFlags.SetAmbientOcclusion(false);
	Y->ShowFlags.SetGlobalIllumination(false);
	Y->ShowFlags.SetLensFlares(false);
	Y->ShowFlags.SetEyeAdaptation(true);
	Y->ShowFlags.SetVolumetricFog(false);
	Y->ShowFlags.SetDepthOfField(false);

	FPostProcessSettings& PP = Y->PostProcessSettings;
	PP.bOverride_DynamicGlobalIlluminationMethod = true;
	PP.DynamicGlobalIlluminationMethod = EDynamicGlobalIlluminationMethod::None;
	PP.bOverride_ReflectionMethod = true;
	PP.ReflectionMethod = EReflectionMethod::None;
	PP.bOverride_BloomIntensity = true;
	PP.BloomIntensity = 0.0f;
	PP.bOverride_MotionBlurAmount = true;
	PP.MotionBlurAmount = 0.0f;
	PP.bOverride_SceneFringeIntensity = true;
	PP.SceneFringeIntensity = 0.0f;
	PP.bOverride_VignetteIntensity = true;
	PP.VignetteIntensity = 0.0f;
	PP.bOverride_AutoExposureMethod = true;
	PP.AutoExposureMethod = EAutoExposureMethod::AEM_Manual;
	PP.bOverride_ColorSaturation = true;
	PP.ColorSaturation = FVector4(1.0f, 1.0f, 1.0f, 1.0f);

	if (bIRIsigi)
	{
		USpotLightComponent* IR = NewObject<USpotLightComponent>(this);
		IR->SetupAttachment(Y);
		IR->RegisterComponent();
		IR->SetCastShadows(false);
		IR->bUseInverseSquaredFalloff = false;
		IR->LightFalloffExponent = 1.0f;
		IR->SetIntensity(IRSiddeti);
		IR->SetAttenuationRadius(IRMenzili);
		IR->SetOuterConeAngle(IRAcisi);
		IR->SetInnerConeAngle(10.0f);
		IR->SetLightColor(IRRengi);
		IR->SetVisibility(false);
		K.IRIsik = IR;
	}
}

// --- hedef ------------------------------------------------------------------

ACharacter* AGuvenlikKameraAgi::HedefiBul()
{
	UWorld* Dunya = GetWorld();
	if (!Dunya)
	{
		return nullptr;
	}

	auto OyuncuPawn = [&]() -> ACharacter*
	{
		return Cast<ACharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	};

	if (bHerZamanOyuncuyuHedefAl)
	{
		return OyuncuPawn();
	}

	for (TActorIterator<ACharacter> It(Dunya); It; ++It)
	{
		ACharacter* C = *It;
		if (C && !C->IsHidden() && C->GetClass()->GetName().Contains(HedefSinifParcasi))
		{
			return C;
		}
	}

	return bKizYoksaOyuncuyuHedefAl ? OyuncuPawn() : nullptr;
}

bool AGuvenlikKameraAgi::HedefTamGorunuyor(const FGuvenlikKanal& K, const ACharacter* H, float& OutMesafe) const
{
	OutMesafe = TNumericLimits<float>::Max();
	if (!K.Kamera || !H)
	{
		return false;
	}
	const UCapsuleComponent* Kapsul = H->GetCapsuleComponent();
	if (!Kapsul)
	{
		return false;
	}

	const FVector Kam = K.Kamera->GetActorLocation();
	const FRotationMatrix M(K.Kamera->GetActorRotation());
	const FVector Ileri = M.GetUnitAxis(EAxis::X);
	const FVector Sag = M.GetUnitAxis(EAxis::Y);
	const FVector Yukari = M.GetUnitAxis(EAxis::Z);

	const FVector Merkez = H->GetActorLocation();
	OutMesafe = FVector::Dist(Kam, Merkez);

	const float Yaricap = Kapsul->GetScaledCapsuleRadius() * 1.2f;
	// 17.11: 1.02 ayak noktasini zeminin 1.8 cm ALTINA koyuyordu; isin zemine carpip kanali hep kapatiyordu.
	const float YariBoy = Kapsul->GetScaledCapsuleHalfHeight() * 0.9f;

	const FVector Noktalar[] =
	{
		Merkez,
		Merkez + FVector(0, 0, YariBoy),
		Merkez - FVector(0, 0, YariBoy),
		Merkez + FVector(Yaricap, 0, 0),
		Merkez - FVector(Yaricap, 0, 0),
		Merkez + FVector(0, Yaricap, 0),
		Merkez - FVector(0, Yaricap, 0),
	};

	const float Yatay = FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(K.FOV, 10.0f, 170.0f) * 0.5f)) * KoniPayi;
	const float Oran = static_cast<float>(FMath::Max(1, CozunurlukX)) / static_cast<float>(FMath::Max(1, CozunurlukY));
	const float Dikey = Yatay / Oran;

	UWorld* Dunya = GetWorld();
	FCollisionQueryParams QP(SCENE_QUERY_STAT(GvnGorus), false);
	QP.AddIgnoredActor(H);
	QP.AddIgnoredActor(K.Kamera);

	for (const FVector& P : Noktalar)
	{
		const FVector V = P - Kam;
		const float X = FVector::DotProduct(V, Ileri);
		if (X < 20.0f)
		{
			return false;
		}
		if (FMath::Abs(FVector::DotProduct(V, Sag)) / X > Yatay ||
			FMath::Abs(FVector::DotProduct(V, Yukari)) / X > Dikey)
		{
			return false;
		}
		FHitResult Vurus;
		if (Dunya && Dunya->LineTraceSingleByChannel(Vurus, Kam, P, ECC_Visibility, QP))
		{
			return false;
		}
	}
	return true;
}

// --- algilama ---------------------------------------------------------------

void AGuvenlikKameraAgi::Algila(float Dt)
{
	const float Simdi = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	if (!Hedef.IsValid() || Simdi - HedefAramaZamani > 1.0f)
	{
		HedefAramaZamani = Simdi;
		Hedef = HedefiBul();
	}
	const ACharacter* H = Hedef.Get();

	struct FAday { int32 Indeks; float Mesafe; };
	TArray<FAday> Adaylar;

	const APawn* Oyuncu = UGameplayStatics::GetPlayerPawn(this, 0);
	for (int32 i = 0; i < Kanallar.Num(); ++i)
	{
		FGuvenlikKanal& K = Kanallar[i];
		float Mesafe = TNumericLimits<float>::Max();
		const bool bGorunuyor = H && !H->IsHidden() && HedefTamGorunuyor(K, H, Mesafe);
		const float Esik = K.bAktif ? KapanmaMesafesi : AcmaMesafesi;
		// Görev sonrası (sistem açık): oyuncu ekranların yakınındayken kanal kızı görmese de CANLI yayın verir (kullanıcı: "yukarıdaki TV'lerde açılsın").
		const float EkranMesafe = (Oyuncu && K.EkranAktoru) ? static_cast<float>(FVector::Dist(Oyuncu->GetActorLocation(), K.EkranAktoru->GetActorLocation())) : TNumericLimits<float>::Max();
		bool bEkranYakin = EkranMesafe <= (K.bAktif ? 2300.f : 2000.f);
		if (GKameraAcikSinir >= 0)
		{
			// Karakol: sönen kanal hiç, çalışan kanal yalnız oyuncu ekranların yanındayken çizilir (kare hızı).
			bEkranYakin = EkranMesafe <= (K.bAktif ? 750.f : 650.f);
			if (i >= GKameraAcikSinir || !bEkranYakin) { continue; }
		}

		if (bGorunuyor && Mesafe <= Esik)
		{
			K.GorusKaybiSn = 0.0f;
			Adaylar.Add({ i, Mesafe });
		}
		else if (bEkranYakin)
		{
			K.GorusKaybiSn = 0.0f;
			Adaylar.Add({ i, 5000.f + EkranMesafe });   // kızı gören kanallar önce, sonra oyuncuya yakın ekranlar
		}
		else if (K.bAktif)
		{
			K.GorusKaybiSn += Dt;
			if (K.GorusKaybiSn <= KapanmaGecikmesiSn)
			{
				Adaylar.Add({ i, 0.0f });   // titreme olmasin: kisa sure acik kalsin
			}
		}
	}

	Adaylar.Sort([](const FAday& A, const FAday& B) { return A.Mesafe < B.Mesafe; });

	TSet<int32> Acik;
	// 28.11: FPS düşüşü — her aktif kanal ek bir tam sahne çizimi; eşzamanlı kanal en çok 3 (eskiden 6).
	const int32 Maks = FMath::Clamp(FMath::Max(MaksAktif, 2), 2, 3);
	for (int32 n = 0; n < Adaylar.Num() && n < Maks; ++n)
	{
		Acik.Add(Adaylar[n].Indeks);
	}

	for (int32 i = 0; i < Kanallar.Num(); ++i)
	{
		const bool bOlmali = Acik.Contains(i);
		if (bOlmali != Kanallar[i].bAktif)
		{
			KanalAktifle(Kanallar[i], i, bOlmali);
		}
	}
}

void AGuvenlikKameraAgi::KanalAktifle(FGuvenlikKanal& K, int32 Indeks, bool bAc)
{
	K.bAktif = bAc;
	K.GorusKaybiSn = 0.0f;
	if (bAc)
	{
		K.SenkronKalan = FMath::Max(0.0f, SenkronSuresiSn);
		K.KapaliSn = 0.0f;
		// Acilir acilmaz ilk kareyi hemen al.
		Yakala(K, Indeks);
	}
	else
	{
		K.KapaliSn = 0.0f;
	}
	if (bLogla)
	{
		UE_LOG(LogTemp, Log, TEXT("Guvenlik: kanal %d %s (aktif=%d)"), Indeks + 1,
			bAc ? TEXT("ACILDI") : TEXT("KAPANDI"), AktifKanalSayisi());
	}
}

// --- yakalama ---------------------------------------------------------------

void AGuvenlikKameraAgi::Yakala(FGuvenlikKanal& K, int32 Indeks)
{
	if (!K.Yakalayici || !K.Hedef || !K.Kamera)
	{
		return;
	}

	// Kamera tavana monte; yine de tasinirsa izle.
	K.Yakalayici->SetWorldLocationAndRotation(K.Kamera->GetActorLocation(), K.Kamera->GetActorRotation());

	if (K.IRIsik)
	{
		K.IRIsik->SetVisibility(true);
	}
	GorunurIsikGozu(K.Yakalayici->GetComponentLocation());
	K.Yakalayici->CaptureScene();
	if (K.IRIsik)
	{
		K.IRIsik->SetVisibility(false);
	}
	K.bHicYakalanmadi = false;

	if (!bKanalYazisi || !GEngine)
	{
		return;
	}
	if (!OsdFontu)
	{
		OsdFontu = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/DroidSansMono"));
	}
	UFont* Yazi = OsdFontu ? OsdFontu.Get() : GEngine->GetLargeFont();
	if (!Yazi)
	{
		return;
	}

	UCanvas* Tuval = nullptr;
	FVector2D Boyut = FVector2D::ZeroVector;
	FDrawToRenderTargetContext Baglam;
	UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this, K.Hedef, Tuval, Boyut, Baglam);
	if (Tuval)
	{
		const FLinearColor Renk(0.75f, 1.0f, 0.85f, 1.0f);
		const FLinearColor Golge(0.0f, 0.0f, 0.0f, 0.7f);
		const FVector2D Olcek(KanalYazisiOlcegi, KanalYazisiOlcegi);
		Tuval->K2_DrawText(Yazi, KanalYazisiOneki + FString::Printf(TEXT("%02d"), Indeks + 1),
			FVector2D(18.0f, 12.0f), Olcek, Renk, 0.0f, Golge, FVector2D(2.0f, 2.0f), false, false, false, FLinearColor::Black);

		const float Zaman = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
		if (FMath::Fmod(Zaman, 1.0f) < 0.55f)
		{
			Tuval->K2_DrawText(Yazi, TEXT("* REC"), FVector2D(FMath::Max(10.0f, Boyut.X - 110.0f), 12.0f), Olcek,
				FLinearColor(1.0f, 0.15f, 0.1f, 1.0f), 0.0f, Golge, FVector2D(2.0f, 2.0f), false, false, false, FLinearColor::Black);
		}
	}
	UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this, Baglam);
}

void AGuvenlikKameraAgi::EkranParametreleri(FGuvenlikKanal& K, int32 Indeks, float Dt)
{
	if (!K.Mid)
	{
		return;
	}

	float Parazit = TabanParazit;
	if (K.bAktif)
	{
		K.SenkronKalan = FMath::Max(0.0f, K.SenkronKalan - Dt);
	}
	else if (K.bHicYakalanmadi)
	{
		Parazit = 1.0f;
	}
	else
	{
		K.KapaliSn += Dt;
		const float Oran = FMath::Clamp(K.KapaliSn / FMath::Max(0.1f, SonmeSuresiSn), 0.0f, 1.0f);
		Parazit = FMath::Lerp(TabanParazit, 1.0f, Oran);
	}

	const bool bSurpriz = SurprizKalan > 0.f && Indeks == SurprizKanal;
	if (bSurpriz) { Parazit = 1.0f; }
	K.Mid->SetScalarParameterValue(ParamParazit, Parazit);
	K.Mid->SetScalarParameterValue(ParamSenkron, (K.SenkronKalan > 0.0f || bSurpriz) ? 1.0f : 0.0f);
	K.Mid->SetScalarParameterValue(ParamKanal, static_cast<float>(Indeks + 1));
	K.Mid->SetScalarParameterValue(ParamAcik, bSurpriz ? (FMath::Frac(GetWorld()->GetTimeSeconds() * 7.f) > 0.4f ? 1.0f : 0.0f) : 1.0f);
}

void AGuvenlikKameraAgi::SurprizBaslat(float Sure)
{
	if (Kanallar.Num() == 0) { return; }
	SurprizKalan = Sure;
	SurprizKanal = FMath::RandRange(0, Kanallar.Num() - 1);
}

// Görev bağı (25.11): kamera sistemi güvenlik odası görevi (`guvenlik.tamam`) bitene kadar KAPALI (ekranlar kararık); bitince açılır.
// Test için `mahzen.GuvenlikKameraKilitsiz 1`.
static TAutoConsoleVariable<int32> CVarGuvenlikKameraKilitsiz(TEXT("mahzen.GuvenlikKameraKilitsiz"), 0,
	TEXT("1: guvenlik kamera sistemi gorev bitmeden de acik, 0: guvenlik.tamam bayragi gerekir."));

void AGuvenlikKameraAgi::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (Kanallar.Num() == 0)
	{
		return;
	}

	const AGorevYoneticisi* Gorev = AGorevYoneticisi::Bul(this);
	// Hem elektrik gelmiş (depo.tamam) hem güvenlik görevi bitmiş (guvenlik.tamam) olmalı.
	if (GKameraAcikSinir < 0 && CVarGuvenlikKameraKilitsiz.GetValueOnGameThread() == 0 && !(Gorev && Gorev->BayrakVar(TEXT("guvenlik.tamam")) && Gorev->BayrakVar(TEXT("depo.tamam"))))
	{
		for (int32 i = 0; i < Kanallar.Num(); ++i)
		{
			if (Kanallar[i].bAktif) { KanalAktifle(Kanallar[i], i, false); }
			if (Kanallar[i].Mid) { Kanallar[i].Mid->SetScalarParameterValue(ParamAcik, 0.0f); }
		}
		return;
	}

	SurprizKalan = FMath::Max(0.f, SurprizKalan - DeltaTime);
	AlgilamaBirikimi += DeltaTime;
	const float AlgAralik = 1.0f / FMath::Max(2.0f, AlgilamaHzi);
	if (AlgilamaBirikimi >= AlgAralik)
	{
		Algila(AlgilamaBirikimi);
		AlgilamaBirikimi = 0.0f;
	}

	// 28.11: kareye en çok BİR kanal yakalanır (sırayla); her kanal ~4 fps. Eskiden tüm aktif kanallar aynı karede yakalanıp takılma yapıyordu.
	YakalamaBirikimi += DeltaTime;
	const int32 AktifN = FMath::Max(1, AktifKanalSayisi());
	const float YakAralik = 1.0f / (FMath::Clamp(YakalamaFps, 1.0f, 4.0f) * AktifN);
	if (YakalamaBirikimi >= YakAralik)
	{
		YakalamaBirikimi = 0.0f;
		const int32 N = Kanallar.Num();
		for (int32 d = 1; d <= N; ++d)
		{
			const int32 i = (SiradakiKanal + d) % N;
			if (Kanallar[i].bAktif && Kanallar[i].SenkronKalan <= 0.0f)
			{
				SiradakiKanal = i;
				Yakala(Kanallar[i], i);
				break;
			}
		}
	}

	for (int32 i = 0; i < Kanallar.Num(); ++i)
	{
		EkranParametreleri(Kanallar[i], i, DeltaTime);
		if (GKameraAcikSinir >= 0 && i >= GKameraAcikSinir && Kanallar[i].Mid) { Kanallar[i].Mid->SetScalarParameterValue(ParamAcik, 0.0f); }
	}
}
