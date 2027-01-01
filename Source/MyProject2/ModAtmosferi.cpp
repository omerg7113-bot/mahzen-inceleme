#include "ModAtmosferi.h"
#include "EtkilesimIpucuHUD.h"
#include "DisMekanYonetici.h"
#include "FenerPili.h"
#include "OyunDurumu.h"
#include "GorevSistemi.h"
#include "MahzenFragman.h"
#include "MahzenHarita.h"
#include "HAL/IConsoleManager.h"

#include "Camera/CameraComponent.h"
#include "Components/LightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Light.h"
#include "Engine/PostProcessVolume.h"
#include "Components/WidgetComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/UnrealType.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

extern int32 GKorkuIsikMod;                                           // KorkuIsikSistemi.cpp
float KorkuIsikCarpani(const ULightComponent* L, bool bDisYazar);   // KorkuIsikSistemi.cpp

namespace
{
	struct FAlevIsikKaydi
	{
		TWeakObjectPtr<UPointLightComponent> Isik;
		float Taban = 0.f;
		FColor TabanRenk = FColor::White;
		FVector TabanKonum = FVector::ZeroVector;
		float Faz = 0.f;
		float Hiz = 1.f;
		bool bDegisti = false;
	};

	// Güneşin (DirectionalLight) mod başına MUTLAK yoğunluğu — çarpan değil, lux.
	// Haritadaki güneşin kendi değeri 10; artık modlar o değeri ölçeklemek yerine
	// doğrudan aşağıdaki hedefe gidiyor. Hayalet'in hedefi `HayaletGunesYogunlugu`
	// alanından okunur (varsayılan 2).
	// 23.10.2026: Hayalet 3, Takipçi 2, Agresif 0. Hayalet de buradan geliyor (sahnedeki
	// aktörde serileştirilmiş eski `HayaletGunesYogunlugu` = 2 değeri CDO varsayılanını ezerdi).
	constexpr float GunesYogunlukAgresif = 0.25f;    // 16.11: kullanici istegi, normale donus: Hayalet 2, Takipci 1, Agresif 0
	constexpr float GunesYogunlukTakipci = 1.1f;   // 05.12: "zifiri karanlik" istegi, 3 -> 0.3 (pozlama degil, gunes kisildi)   // 03.12: kullanici istegi: Hayalet 3, Takipci 3, Agresif 0
	constexpr float GunesYogunlukHayalet = 1.8f;

	// Güneşin modlar arası geçiş hızı (FInterpTo, saniyede yaklaşma oranı): 1.0 ≈ 3 sn'de oturur.
	// Kırmızı çakma / fener / titreme geçişi ayrıca `GecisHizi` ile sürer.
	constexpr float GunesGecisHizi = 1.0f;
}

AModAtmosferi::AModAtmosferi()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;   // kamera güncellendikten sonra
}

void AModAtmosferi::BeginPlay()
{
	Super::BeginPlay();

	UWorld* Dunya = GetWorld();
	if (!Dunya)
	{
		return;
	}

	// --- 1) Güneşi ve kırmızı ışıkları topla --------------------------------
	for (TActorIterator<ALight> It(Dunya); It; ++It)
	{
		ALight* IsikAktoru = *It;
		if (!IsikAktoru)
		{
			continue;
		}

		ULightComponent* Bilesen = IsikAktoru->GetLightComponent();
		if (!Bilesen)
		{
			continue;
		}

		if (IsikAktoru->IsA<ADirectionalLight>())
		{
			Gunes = Bilesen;
			GunesTabanYogunluk = Bilesen->Intensity;
			continue;
		}

		const FColor Renk = Bilesen->LightColor;
		const bool bEtiketli = IsikAktoru->ActorHasTag(TEXT("KirmiziLamba"));
		const bool bRenkKirmizi =
			Renk.R >= KirmiziEnAzR && Renk.G <= KirmiziEnCokGB && Renk.B <= KirmiziEnCokGB;

		if (bEtiketli || bRenkKirmizi)
		{
			FIsikKaydi Kayit;
			Kayit.Isik = Bilesen;
			Kayit.TabanYogunluk = Bilesen->Intensity;
			KirmiziIsiklar.Add(Kayit);
		}
	}

	// Oyun Takipçi yoğunluğundan başlasın; yoksa ilk saniyede güneş taban
	// değerinden (10) hedefe doğru gözle görülür şekilde kısılıyor.
	if (GunesTabanYogunluk > KINDA_SMALL_NUMBER)
	{
		GunesCarpaniSuanki = GunesYogunlukTakipci / GunesTabanYogunluk;
		if (ULightComponent* G = Gunes.Get())
		{
			G->SetIntensity(GunesYogunlukTakipci);
		}
	}

	// --- 2) Kızı ve oyuncunun kamerasını bul --------------------------------
	for (TActorIterator<AActor> It(Dunya); It; ++It)
	{
		AActor* A = *It;
		if (A && A->GetClass()->GetName().StartsWith(TEXT("kızyurume")))
		{
			Kiz = A;
			break;
		}
	}

	if (APawn* Oyuncu = UGameplayStatics::GetPlayerPawn(Dunya, 0))
	{
		if (UCameraComponent* Kamera = Oyuncu->FindComponentByClass<UCameraComponent>())
		{
			OyuncuKamera = Kamera;
			KameraTabanKonum = Kamera->GetRelativeLocation();
		}

		// El feneri: oyuncunun üzerindeki spot ışık (QuantumSpotLight).
		if (USpotLightComponent* Spot = Oyuncu->FindComponentByClass<USpotLightComponent>())
		{
			Fener = Spot;
			FenerTabanYogunluk = Spot->Intensity;
			FenerTabanIcKoni = Spot->InnerConeAngle;
			FenerTabanDisKoni = Spot->OuterConeAngle;
		}
	}

	UE_LOG(LogTemp, Log, TEXT("ModAtmosferi: %d kirmizi isik, gunes %s, kiz %s"),
		KirmiziIsiklar.Num(),
		Gunes.IsValid() ? TEXT("bulundu") : TEXT("YOK"),
		Kiz.IsValid() ? TEXT("bulundu") : TEXT("YOK"));
}

// 23.12: kiz kapaliyken (mahzen.DusmanKapali 1) modlar kendiliginden doner; isik, baslik ve fener pili dusmansiz denenebilsin.
// Oyundaki kurallar: her mod 45 sn; hic oda lanetlenmemisken Agresif yok, lanet arttikca siklasir; ust uste iki Agresif gelmez.
namespace
{
	TAutoConsoleVariable<int32> CVarModTest(TEXT("mahzen.ModTest"), 0,
		TEXT("Kiz kapaliyken mod dongusu: 0 kendiliginden, 1 Hayalet, 2 Takipci, 3 Agresif sabit."));
	struct FKizsizMod
	{
		TWeakObjectPtr<const UWorld> Dunya;
		FString Guncel, Gelecek;
		double Bitis = 0.0;
	};
	FKizsizMod GKizsizMod;

	bool KizsizModAktif(const UWorld* W)
	{
		const IConsoleVariable* Kapali = IConsoleManager::Get().FindConsoleVariable(TEXT("mahzen.DusmanKapali"));
		return W && Kapali && Kapali->GetInt() != 0 && UOyunDurumu::Mod() == EOyunModu::Oynanis;
	}

	FString KizsizModSec(const UWorld* W, const FString& Onceki)
	{
		const int32 Toplam = UMahzenHarita::ToplamMuhurSayisi(W);
		const float Oran = Toplam > 0 ? FMath::Clamp(static_cast<float>(UMahzenHarita::MuhurlenenSayisi(W)) / Toplam, 0.f, 1.f) : 0.f;
		if (Onceki != TEXT("Agresif") && FMath::FRand() < Oran / 3.f) { return TEXT("Agresif"); }
		return FMath::RandBool() ? FString(TEXT("Hayalet")) : FString(TEXT("Takipçi"));
	}
}

FString AModAtmosferi::ModuOku() const
{
	const UWorld* W = GetWorld();
	if (ADisMekanYonetici::Bekliyor(GetWorld()))
	{
		return FString();
	}
	AActor* KizAktoru = Kiz.Get();
	if (!KizAktoru)
	{
		if (!KizsizModAktif(W)) { return FString(); }
		const int32 Sabit = CVarModTest.GetValueOnGameThread();
		if (Sabit == 1) { return FString(AdHayalet); }
		if (Sabit == 2) { return FString(TEXT("Takipçi")); }
		if (Sabit == 3) { return FString(AdAgresif); }
		const double Simdi = W->GetTimeSeconds();
		if (GKizsizMod.Dunya.Get() != W)
		{
			GKizsizMod = FKizsizMod{ W, TEXT("Takipçi"), KizsizModSec(W, TEXT("Takipçi")), Simdi + 45.0 };
		}
		else if (Simdi >= GKizsizMod.Bitis)
		{
			GKizsizMod.Guncel = GKizsizMod.Gelecek;
			GKizsizMod.Gelecek = KizsizModSec(W, GKizsizMod.Guncel);
			GKizsizMod.Bitis = Simdi + 45.0;
			UE_LOG(LogTemp, Log, TEXT("ModAtmosferi: kizsiz mod %s (sonraki %s)"), *GKizsizMod.Guncel, *GKizsizMod.Gelecek);
		}
		return GKizsizMod.Guncel;
	}

	FStrProperty* P = FindFProperty<FStrProperty>(KizAktoru->GetClass(), TEXT("GuncelModAdi"));
	return P ? P->GetPropertyValue_InContainer(KizAktoru) : FString();
}

void AModAtmosferi::KameraOfsetiUygula(const FVector& Ofset)
{
	USceneComponent* Kamera = OyuncuKamera.Get();
	if (!Kamera)
	{
		return;
	}

	if (Ofset.IsNearlyZero())
	{
		if (bKameraOynandi)
		{
			Kamera->SetRelativeLocation(KameraTabanKonum);
			bKameraOynandi = false;
		}
		return;
	}

	Kamera->SetRelativeLocation(KameraTabanKonum + Ofset);
	bKameraOynandi = true;
}

void AModAtmosferi::EndPlay(const EEndPlayReason::Type Neden)
{
	ModBasliginiKaldir();
	Super::EndPlay(Neden);
}

void AModAtmosferi::ModBasliginiKaldir()
{
	if (BaslikWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(BaslikWidget.ToSharedRef());
	}
	BaslikWidget.Reset();
	BaslikKalan = 0.f;
}

void AModAtmosferi::ModBasligiGoster(const FString& Mod)
{
	UWorld* Dunya = GetWorld();
	if (!Dunya || !Dunya->IsGameWorld() || !GEngine || !GEngine->GameViewport || Dunya->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	ModBasliginiKaldir();

	if (MahzenFragmanAktif())
	{
		return;   // fragman modu: mod başlığı gösterilmez
	}

	FString Yazi;
	if (Mod.Equals(AdHayalet, ESearchCase::IgnoreCase))      { Yazi = TEXT("HAYALET MODU"); }
	else if (Mod.Equals(AdAgresif, ESearchCase::IgnoreCase)) { Yazi = TEXT("AGRESİF MODU"); }
	else                                                     { Yazi = TEXT("TAKİPÇİ MODU"); }

	FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Bold", 34);
	BaslikWidget = SNew(SBox)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Top)
		.Padding(FMargin(0.f, 48.f, 0.f, 0.f))
		.Visibility_Lambda([]() { return EtkilesimIpucuYardim::MenuAcik(GWorld) ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.55f))
			.Padding(FMargin(36.f, 10.f))
			[
				SNew(STextBlock)
				.Text(FText::FromString(Yazi))
				.Font(Font)
				.ColorAndOpacity(FSlateColor(FLinearColor(0.9f, 0.9f, 0.9f, 1.f)))
			]
		];

	GEngine->GameViewport->AddViewportWidgetContent(BaslikWidget.ToSharedRef(), 80);
	BaslikKalan = BaslikSuresi;
}

void AModAtmosferi::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Zaman += DeltaSeconds;

	if (!OyuncuKamera.IsValid() || !Fener.IsValid() || !Kiz.IsValid())
	{
		YenidenAraZamani -= DeltaSeconds;
		UWorld* Dunya = GetWorld();
		if (YenidenAraZamani <= 0.f && Dunya)
		{
			YenidenAraZamani = 0.5f;

			if (!Kiz.IsValid())
			{
				for (TActorIterator<AActor> It(Dunya); It; ++It)
				{
					if (It->GetClass()->GetName().StartsWith(TEXT("kızyurume")))
					{
						Kiz = *It;
						break;
					}
				}
			}

			// Yerel oyuncu: istemcide de GetPlayerPawn(0) o makinenin kendi oyuncusudur.
			if (APawn* Oyuncu = UGameplayStatics::GetPlayerPawn(Dunya, 0))
			{
				if (!OyuncuKamera.IsValid())
				{
					if (UCameraComponent* Kamera = Oyuncu->FindComponentByClass<UCameraComponent>())
					{
						OyuncuKamera = Kamera;
						KameraTabanKonum = Kamera->GetRelativeLocation();
					}
				}
				if (!Fener.IsValid())
				{
					if (USpotLightComponent* Spot = Oyuncu->FindComponentByClass<USpotLightComponent>())
					{
						Fener = Spot;
						FenerTabanYogunluk = Spot->Intensity;
						FenerTabanIcKoni = Spot->InnerConeAngle;
						FenerTabanDisKoni = Spot->OuterConeAngle;
					}
				}
			}
		}
	}

	const FString Mod = ModuOku();

	if (!Mod.IsEmpty() && Mod != SonModAdi)
	{
		SonModAdi = Mod;
		ModBasligiGoster(Mod);
	}
	if (BaslikKalan > 0.f)
	{
		BaslikKalan -= DeltaSeconds;
		if (BaslikKalan <= 0.f)
		{
			ModBasliginiKaldir();
		}
	}

	const bool bHayalet = (!Mod.IsEmpty() && Mod.Equals(AdHayalet, ESearchCase::IgnoreCase));
	const bool bAgresif = (!Mod.IsEmpty() && Mod.Equals(AdAgresif, ESearchCase::IgnoreCase));
	GKorkuIsikMod = bHayalet ? 1 : (bAgresif ? 3 : 2);

	// --- Agresif ön uyarısı (08.12): sayı yok, ortam giderek bozulur --------------------------------------------
	// Kızın BP'sindeki GelecekModAdi (ModDengesi'nin onayından geçmiş hâli) Agresif ise ve kalansure son N sn'ye girdiyse
	// güneş kararır, pozlama düşer, kırmızı lambalar seyrekten sıklaşarak çakar, çok hafif titreme başlar.
	// Ayar: mahzen.AgresifOnUyariSn (varsayılan 6, 0 = kapalı).
	static float UyariSiddet = 0.f;
	{
		static TAutoConsoleVariable<float> CVarOnUyariSn(TEXT("mahzen.AgresifOnUyariSn"), 6.f, TEXT("Agresif moda gecmeden kac sn once ortam bozulmaya baslar. 0 = kapali."));
		float UyariHedef = 0.f;
		const float Pencere = CVarOnUyariSn.GetValueOnGameThread();
		if (!bAgresif && Pencere > 0.f && !Kiz.IsValid() && KizsizModAktif(GetWorld()) && CVarModTest.GetValueOnGameThread() == 0 && GKizsizMod.Gelecek == AdAgresif)
		{
			const float Kalan = static_cast<float>(GKizsizMod.Bitis - GetWorld()->GetTimeSeconds());
			if (Kalan > 0.f && Kalan <= Pencere) { UyariHedef = FMath::Clamp(1.f - (Kalan - 1.f) / Pencere, 0.f, 1.f); }
		}
		else if (!bAgresif && Pencere > 0.f && Kiz.IsValid())
		{
			const AActor* K = Kiz.Get();
			FString Gelecek;
			if (const FStrProperty* PN = FindFProperty<FStrProperty>(K->GetClass(), TEXT("GelecekModAdi")))
			{
				Gelecek = PN->GetPropertyValue_InContainer(K);
			}
			float Kalan = -1.f;
			if (const FNumericProperty* PK = CastField<FNumericProperty>(K->GetClass()->FindPropertyByName(TEXT("kalansure"))))
			{
				const void* Veri = PK->ContainerPtrToValuePtr<void>(K);
				Kalan = PK->IsFloatingPoint() ? static_cast<float>(PK->GetFloatingPointPropertyValue(Veri)) : static_cast<float>(PK->GetSignedIntPropertyValue(Veri));
			}
			if (Gelecek.Equals(AdAgresif, ESearchCase::IgnoreCase) && Kalan > 0.f && Kalan <= Pencere)
			{
				UyariHedef = FMath::Clamp(1.f - (Kalan - 1.f) / Pencere, 0.f, 1.f);
			}
		}
		UyariSiddet = FMath::FInterpTo(UyariSiddet, UyariHedef, DeltaSeconds, 3.0f);
	}

	// --- Güneş: mutlak yoğunluk hedefi (Agresif 0, Hayalet 3, Takipçi 2) ----
	// Çarpan üzerinden ilerliyoruz ki geçişin yumuşaklığı aynı kalsın; hedef
	// çarpanı mutlak hedefi güneşin taban değerine bölerek buluyoruz.
	const float ModGunesi = bAgresif ? GunesYogunlukAgresif
		: (bHayalet ? GunesYogunlukHayalet : GunesYogunlukTakipci);
	const float HedefYogunluk = FMath::Lerp(ModGunesi, GunesYogunlukAgresif, UyariSiddet * 0.85f);
	const float HedefCarpan = (GunesTabanYogunluk > KINDA_SMALL_NUMBER)
		? (HedefYogunluk / GunesTabanYogunluk)
		: 0.0f;
	GunesCarpaniSuanki = FMath::FInterpTo(GunesCarpaniSuanki, HedefCarpan, DeltaSeconds, GunesGecisHizi);

	if (ULightComponent* G = Gunes.Get())
	{
		G->SetIntensity(GunesTabanYogunluk * GunesCarpaniSuanki);
	}

	// --- Mod pozlaması (08.12): Agresif en karanlık (değişmez), Takipçi orta, Hayalet çok aydınlık ---
	// Güneş yalnız pencerelerden giren ışığı değiştiriyor; odanın içini görünür kılmak için haritadaki PostProcessVolume'un
	// AutoExposureBias değerine moda göre EV eklenir (taban değer ilk bulunduğunda saklanır). Ayar: mahzen.ModPozTakipci / mahzen.ModPozHayalet (EV),
	// kapatmak için mahzen.ModPoz 0.
	{
		static TAutoConsoleVariable<int32> CVarModPoz(TEXT("mahzen.ModPoz"), 1, TEXT("1: moda gore pozlama (Takipci orta, Hayalet cok aydinlik), 0: kapali."));
		static TAutoConsoleVariable<float> CVarModPozTakipci(TEXT("mahzen.ModPozTakipci"), 0.7f, TEXT("Takipci modunda pozlamaya eklenen EV."));
		static TAutoConsoleVariable<float> CVarModPozHayalet(TEXT("mahzen.ModPozHayalet"), 1.7f, TEXT("Hayalet modunda pozlamaya eklenen EV (odanin her yeri secilsin)."));
		static TWeakObjectPtr<APostProcessVolume> PPV;
		static float PPVTabanBias = 0.f;
		static bool PPVTabanOverride = false;
		static float PPVSuanki = 0.f;
		static double PPVAramaZamani = 0.0;

		UWorld* PDunya = GetWorld();
		if (PDunya && PDunya->IsGameWorld() && UOyunDurumu::Mod() == EOyunModu::Oynanis)
		{
			if (PPVAramaZamani > PDunya->GetTimeSeconds() + 1.5) { PPVAramaZamani = 0.0; }   // 17.12: yeni PIE'de saat sıfırlandı, eski static değer aramayı geciktirmesin
			if (!PPV.IsValid() && PDunya->GetTimeSeconds() >= PPVAramaZamani)
			{
				PPVAramaZamani = PDunya->GetTimeSeconds() + 1.0;
				for (TActorIterator<APostProcessVolume> It(PDunya); It; ++It)
				{
					if (It->bUnbound && It->bEnabled)
					{
						PPV = *It;
						PPVTabanOverride = It->Settings.bOverride_AutoExposureBias;
						PPVTabanBias = It->Settings.AutoExposureBias;
						PPVSuanki = 0.f;
						break;
					}
				}
			}
			if (APostProcessVolume* V = PPV.Get())
			{
				const bool bAcik = CVarModPoz.GetValueOnGameThread() > 0 && !Mod.IsEmpty();
				const float Hedef = !bAcik ? 0.f
					: (bAgresif ? 0.f : FMath::Lerp(bHayalet ? CVarModPozHayalet.GetValueOnGameThread() : CVarModPozTakipci.GetValueOnGameThread(), 0.f, UyariSiddet));
				PPVSuanki = FMath::FInterpTo(PPVSuanki, Hedef, DeltaSeconds, 1.2f);
				if (FMath::Abs(PPVSuanki) > 0.001f || V->Settings.bOverride_AutoExposureBias != PPVTabanOverride)
				{
					V->Settings.bOverride_AutoExposureBias = true;
					V->Settings.AutoExposureBias = PPVTabanBias + PPVSuanki;
				}
				else
				{
					V->Settings.AutoExposureBias = PPVTabanBias;
				}
			}
		}
	}

	// --- Meşale ışığı titremesi (08.12): ateşin ışığı sabit duruyordu; gerçek alev gibi şiddet, renk ve konum oynar ---
	// Her BP_Flame_00 alevine en yakın nokta ışığı bulunur (150 cm). Üç katmanlı gürültü: yavaş dalgalanma + hızlı kıpırtı + ara sıra rüzgâr çökmesi.
	// Alev küçülünce biraz daha kırmızı, büyüyünce daha sarı olur. Ayar: mahzen.MesaleTitresim (0 kapalı, 1 normal, 2 şiddetli).
	{
		static TAutoConsoleVariable<float> CVarMesaleTitresim(TEXT("mahzen.MesaleTitresim"), 1.0f, TEXT("Mesale isigi titremesi: 0 kapali, 1 normal, 2 siddetli."));
		static TArray<FAlevIsikKaydi> Alevler;
		static double SonAlevTarama = -100.0;
		static TWeakObjectPtr<UWorld> AlevDunyasi;

		UWorld* AD = GetWorld();
		const float S = CVarMesaleTitresim.GetValueOnGameThread();
		if (AD && AD->IsGameWorld() && UOyunDurumu::Mod() == EOyunModu::Oynanis)
		{
			if (AlevDunyasi.Get() != AD)
			{
				AlevDunyasi = AD;
				Alevler.Reset();
				SonAlevTarama = -100.0;
			}
			const double Su = AD->GetTimeSeconds();
			if (Su - SonAlevTarama >= 3.0)
			{
				SonAlevTarama = Su;
				TSet<const UPointLightComponent*> Bilinen;
				for (const FAlevIsikKaydi& K : Alevler) { Bilinen.Add(K.Isik.Get()); }
				TArray<FVector> Alev;
				TArray<UPointLightComponent*> Isiklar;
				for (TActorIterator<AActor> It(AD); It; ++It)
				{
					if (It->GetClass()->GetName().StartsWith(TEXT("BP_Flame")) || (It->ActorHasTag(TEXT("Alev")) && !It->IsA<ALight>()))
					{
						Alev.Add(It->GetActorLocation());
					}
					else if (!It->IsA<APawn>() && !It->GetAttachParentActor())
					{
						TArray<UPointLightComponent*> L;
						It->GetComponents<UPointLightComponent>(L);
						for (UPointLightComponent* P : L)
						{
							if (P && P->Mobility != EComponentMobility::Static && !Bilinen.Contains(P)) { Isiklar.Add(P); }
						}
					}
				}
				for (const FVector& F : Alev)
				{
					UPointLightComponent* En = nullptr;
					float EnYakin = 150.f;
					for (UPointLightComponent* P : Isiklar)
					{
						const float D = FVector::Dist(F, P->GetComponentLocation());
						if (D < EnYakin) { EnYakin = D; En = P; }
					}
					if (En)
					{
						FAlevIsikKaydi K;
						// 17.12: meşale gücü ve menzili 2 kat (kayıt ilk açıldığında bir kez uygulanır; mahzen.Mesale.Guc / mahzen.Mesale.Menzil)
						{
							static TAutoConsoleVariable<float> CVarMesaleGuc(TEXT("mahzen.Mesale.Guc"), 2.0f, TEXT("Mesale isigi siddet carpani (ilk kayitta uygulanir)."));
							static TAutoConsoleVariable<float> CVarMesaleMenzil(TEXT("mahzen.Mesale.Menzil"), 2.0f, TEXT("Mesale isigi menzil (attenuation) carpani (ilk kayitta uygulanir)."));
							En->SetIntensity(En->Intensity * CVarMesaleGuc.GetValueOnGameThread());
							En->SetAttenuationRadius(En->AttenuationRadius * CVarMesaleMenzil.GetValueOnGameThread());
						}
						K.Isik = En;
						K.Taban = En->Intensity;
						K.TabanRenk = En->LightColor;
						K.TabanKonum = En->GetComponentLocation();
						K.Faz = FMath::FRand() * 100.f;
						K.Hiz = FMath::FRandRange(0.8f, 1.25f);
						Alevler.Add(K);
						Isiklar.Remove(En);
					}
				}
			}

			const float T0 = Zaman;
			for (FAlevIsikKaydi& K : Alevler)
			{
				UPointLightComponent* L = K.Isik.Get();
				if (!L) { continue; }
				if (S <= 0.f || !L->IsVisible())
				{
					if (K.bDegisti)
					{
						L->SetIntensity(K.Taban);
						L->SetLightColor(FLinearColor::FromSRGBColor(K.TabanRenk));
						L->SetWorldLocation(K.TabanKonum);
						K.bDegisti = false;
					}
					continue;
				}
				const float t = T0 * K.Hiz + K.Faz;
				const float N = 0.55f * FMath::PerlinNoise1D(t * 1.7f) + 0.30f * FMath::PerlinNoise1D(t * 4.3f + 11.3f) + 0.15f * FMath::PerlinNoise1D(t * 9.1f + 3.7f);
				const float Ruzgar = FMath::Pow(FMath::Max(0.f, FMath::Sin(t * 0.37f + K.Faz)), 10.f);   // ara sıra kısa çökme
				const float Faktor = FMath::Clamp(1.f + S * (0.30f * N - 0.22f * Ruzgar), 0.5f, 1.35f);
				const float Korku = KorkuIsikCarpani(L, true);   // 25.12: kiz gecerken mesale kisilir; kisilirken kendi titremesi de sakinlesir (iki titreme ust uste binmesin)
				L->SetIntensity(K.Taban * FMath::Lerp(1.f, Faktor, FMath::Square(Korku)) * Korku);
				const float Sicak = 1.f + 0.5f * (Faktor - 1.f);   // sönükken kırmızıya, parlakken sarıya
				FColor Renk = K.TabanRenk;
				Renk.G = static_cast<uint8>(FMath::Clamp(Renk.G * Sicak, 0.f, 255.f));
				L->SetLightColor(FLinearColor::FromSRGBColor(Renk));
				const FVector Oynama(FMath::PerlinNoise1D(t * 2.3f + 5.f), FMath::PerlinNoise1D(t * 2.9f + 17.f), FMath::PerlinNoise1D(t * 3.7f + 29.f) * 0.6f);
				L->SetWorldLocation(K.TabanKonum + Oynama * 2.0f * S);
				K.bDegisti = true;
			}
		}
	}

	// --- Anahtar/mühür 3B ad yazısı (08.12): kullanıcı istemedi -> bm_key'lerin Widget bileşenleri oyunda gizlenir ---
	// BP'nin Tick'i yalnız Visibility'yi yönetiyor; bHiddenInGame ayrı bayrak olduğu için BP onu ezmez.
	{
		static double SonYaziTarama = -100.0;
		const double Su = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
		if (Su < SonYaziTarama) { SonYaziTarama = -100.0; }   // 17.12: yeni PIE'de dünya saati sıfırlanır, static eski değerde kalıp taramayı sonsuza dek durduruyordu
		if (Su - SonYaziTarama >= 2.0 && UOyunDurumu::Mod() == EOyunModu::Oynanis)
		{
			SonYaziTarama = Su;
			for (TActorIterator<AActor> It(GetWorld()); It; ++It)
			{
				if (!It->GetClass()->GetName().StartsWith(TEXT("bm_key")))
				{
					continue;
				}
				TArray<UWidgetComponent*> Yazilar;
				It->GetComponents<UWidgetComponent>(Yazilar);
				for (UWidgetComponent* W : Yazilar)
				{
					if (!W->bHiddenInGame)
					{
						W->SetHiddenInGame(true, false);
					}
				}
			}
		}
	}

	// --- Agresif şiddeti: moda girerken/çıkarken yumuşak ---------------------
	// Aşağıdaki üç etki de bununla ölçeklenir, böylece mod geçişi ani olmaz.
	AgresifSiddet = FMath::FInterpTo(AgresifSiddet, bAgresif ? 1.0f : 0.0f, DeltaSeconds, GecisHizi);

	// --- Kırmızı ışıklar: Agresif'te yavaş "nefes alan" alarm ---------------
	// 25.12: eskiden saniyede 9 sert çakma ve 3 kat parlaklık vardı (kırmızı + hızlı = epilepsi açısından en riskli tür).
	// Artık kosinüs: iki saniyede bir kısılıp geri gelir, taban parlaklığı hiç aşmaz. Kullanıcı onayladı.
	float KirmiziCarpan = 1.0f;
	const float EtkinCakma = FMath::Max(AgresifSiddet, UyariSiddet * 0.6f);
	if (EtkinCakma > KINDA_SMALL_NUMBER)
	{
		const float Nefes = 0.5f + 0.5f * FMath::Cos(Zaman * UE_TWO_PI * 0.45f);
		KirmiziCarpan = FMath::Lerp(1.0f, FMath::Lerp(0.2f, 1.0f, Nefes), EtkinCakma);
	}

	// Menü kipinde kırmızı ışıklara DOKUNMA: ana ekrandaki kırpışmayı AMenuAcici
	// yönetiyor, burada her karede taban değere yazmak onu eziyordu.
	if (UOyunDurumu::Mod() == EOyunModu::Oynanis)
	{
		for (const FIsikKaydi& Kayit : KirmiziIsiklar)
		{
			if (ULightComponent* I = Kayit.Isik.Get())
			{
				if (!GorevElektrikVarMi(this)) { continue; }   // elektrik yok/kesik: kırmızı alarm lambaları da kapalı (görev sistemi yönetir)
				I->SetIntensity(Kayit.TabanYogunluk * KirmiziCarpan * KorkuIsikCarpani(I, true));
			}
		}
	}

	// --- El feneri: Agresif'te biraz kısılsın ve koni biraz daralsın --------
	if (USpotLightComponent* F = Fener.Get())
	{
		// Sabit fener modu (varsayılan): fener hiçbir modda kısılmaz/daralmaz (mahzen.FenerSabit 0 = eski Agresif kısması).
		static IConsoleVariable* CVFenerSabit = IConsoleManager::Get().FindConsoleVariable(TEXT("mahzen.FenerSabit"));
		const float FenerSabitMi = (!CVFenerSabit || CVFenerSabit->GetInt() > 0) ? 0.0f : 1.0f;   // 0: mod etkisi yok
		const float ParlaklikCarpan = FMath::Lerp(1.0f, AgresifFenerParlaklik, AgresifSiddet * FenerSabitMi);
		const float KoniCarpan = FMath::Lerp(1.0f, AgresifFenerKoni, AgresifSiddet * FenerSabitMi);

		// Şiddeti tek yerden yazmak için: FenerPili varsa çarpanı ona bırak (yakın yüzey kısmasıyla çekişmesin).
		UFenerPili* Pil = F->GetOwner() ? F->GetOwner()->FindComponentByClass<UFenerPili>() : nullptr;
		if (Pil)
		{
			Pil->ModParlaklikCarpani = ParlaklikCarpan;
			Pil->ModKoniCarpani = KoniCarpan;   // mekân profilleri açıkken koniyi FenerPili yazar (profil x pil x bu çarpan)
		}
		else
		{
			F->SetIntensity(FenerTabanYogunluk * ParlaklikCarpan);
		}
		// Koniyi YALNIZ eski değişken modda yaz: aksi halde her karede kaydedilmiş 30/60 değerine geri çevirip panel ayarını eziyordu.
		// Mekân profilleri açıksa koniyi FenerPili yazar (ModKoniCarpani üzerinden), burada ezme.
		if (FenerSabitMi > 0.f && !(Pil && Pil->ProfilAktif()))
		{
			F->SetInnerConeAngle(FenerTabanIcKoni * KoniCarpan);
			F->SetOuterConeAngle(FenerTabanDisKoni * KoniCarpan);
		}
	}

	// --- Ekran titremesi: yalnızca Agresif ---------------------------------
	// El feneri titremeye katılmaz. Fener zinciri kameranın altında
	// (FlashlightLag -> QuantumFlashlight -> QuantumSpotLight), yani kamerayı
	// oynatınca fener de oynuyordu. Çözüm: kameranın hemen altındaki halkanın
	// dünya konumunu titremeden ÖNCE al, kamerayı oynattıktan sonra geri koy.
	// Böylece spring arm'ın gecikme hesabı da sarsılmamış konumdan yürür ve
	// bir sonraki karede zincir yine sarsılmamış halde başlar.
	const float TitremeSiddeti = FMath::Max(AgresifSiddet, UyariSiddet * UyariSiddet * 0.3f);   // ön uyarıda yalnız son saniyelerde, hafif
	const bool bTitremeVar = (TitremeSiddeti > KINDA_SMALL_NUMBER && TitremeGenligi > 0.f && !MahzenFragmanAktif());

	USceneComponent* FenerKok = nullptr;
	if (USceneComponent* Kam = OyuncuKamera.Get())
	{
		if (bTitremeVar || bKameraOynandi)
		{
			for (USceneComponent* B = Fener.Get(); B; B = B->GetAttachParent())
			{
				if (B->GetAttachParent() == Kam)
				{
					FenerKok = B;
					break;
				}
			}
		}
	}
	const FVector FenerDunyaOnce = FenerKok ? FenerKok->GetComponentLocation() : FVector::ZeroVector;

	if (bTitremeVar)
	{
		// İki farklı frekans, tekrar eden bir ritim duyulmasın diye.
		const float X = FMath::Sin(Zaman * TitremeHizi) * FMath::Sin(Zaman * TitremeHizi * 0.37f);
		const float Y = FMath::Sin(Zaman * TitremeHizi * 1.31f + 1.7f);
		const float Z = FMath::Sin(Zaman * TitremeHizi * 0.83f + 3.1f);
		KameraOfsetiUygula(FVector(X, Y, Z) * TitremeGenligi * TitremeSiddeti);
	}
	else
	{
		KameraOfsetiUygula(FVector::ZeroVector);
	}

	if (FenerKok)
	{
		FenerKok->SetWorldLocation(FenerDunyaOnce);
	}
}
