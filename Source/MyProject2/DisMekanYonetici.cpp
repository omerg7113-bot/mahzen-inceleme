#include "DisMekanYonetici.h"

#include "AIController.h"
#include "BrainComponent.h"
#include "Components/AudioComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/LocalLightComponent.h"
#include "Components/LocalFogVolumeComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "EtkilesimSunucu.h"
#include "GameFramework/GameStateBase.h"
#include "InputCoreTypes.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "HayvanSahnesi.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "MyCharacter.h"
#include "Net/UnrealNetwork.h"
#include "OyunDurumu.h"
#include "Sound/SoundBase.h"
#include "Styling/CoreStyle.h"
#include "UObject/ConstructorHelpers.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	TAutoConsoleVariable<int32> CVarDisBaslangic(TEXT("mahzen.DisBaslangic"), 1, TEXT("Oyun bahcede baslasin (0 = eski gibi holde)"));
	TArray<TWeakObjectPtr<ADisMekanYonetici>> GYoneticiler;

	const FVector KapiOnu(2720.f, 2050.f, 450.f);
	const FVector KapakOnu(3285.f, 1450.f, 450.f);      // bodrum kapağı
	const FVector HolCikisi(1450.f, 2050.f, 450.f);     // mahzen merdiveninin hole çıktığı yer
	const FVector BahceKapisi(5000.f, 2050.f, 450.f);

	bool EvDisinda(const FVector& P)
	{
		return P.X > 2675.f || P.X < -290.f || P.Y < 375.f || P.Y > 4440.f;
	}
}

ADisMekanYonetici::ADisMekanYonetici()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Kok"));
	RootComponent->SetMobility(EComponentMobility::Static);

	auto Hism = [this](const TCHAR* Ad, bool bCarpisma, bool bGolge)
	{
		UHierarchicalInstancedStaticMeshComponent* C = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(Ad);
		C->SetupAttachment(RootComponent);
		C->SetMobility(EComponentMobility::Static);
		C->SetCollisionEnabled(bCarpisma ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false);
		C->CastShadow = bGolge;
		C->LightingChannels.bChannel0 = true;
		C->LightingChannels.bChannel1 = true;
		return C;
	};
	Cam1 = Hism(TEXT("Cam1"), false, false);
	Cam2 = Hism(TEXT("Cam2"), false, false);
	Otlar = Hism(TEXT("Otlar"), false, false);
	Taslar = Hism(TEXT("Taslar"), false, false);
	Citler = Hism(TEXT("Citler"), true, true);
	Cakillar = Hism(TEXT("Cakillar"), false, true);

	static ConstructorHelpers::FObjectFinder<USoundBase> A(TEXT("/Game/Audio/SFX/AnahtarTopla.AnahtarTopla"));
	static ConstructorHelpers::FObjectFinder<USoundBase> G(TEXT("/Game/Audio/Uretilen/AnaMenu_Gicirti1.AnaMenu_Gicirti1"));
	static ConstructorHelpers::FObjectFinder<USoundBase> K(TEXT("/Game/ResidentHorrorV1/Audio/WavFiles/WAV_DoorClose.WAV_DoorClose"));
	static ConstructorHelpers::FObjectFinder<USoundBase> R(TEXT("/Game/StarterContent/Audio/Starter_Wind05.Starter_Wind05"));
	SesAnahtar = A.Object;
	SesGicirti = G.Object;
	SesCarpma = K.Object;
	SesRuzgar = R.Object;

	BaslangicNoktalari = { FVector(5290, 1965, 445), FVector(5290, 2130, 445), FVector(5430, 1965, 445), FVector(5430, 2130, 445) };
	AnahtarNoktalari = { FVector(3465, 3275, 436), FVector(4100, 1130, 437), FVector(3350, 1335, 354), FVector(4415, 2930, 416), FVector(2830, 2265, 436) };
}

void ADisMekanYonetici::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADisMekanYonetici, Asama);
	DOREPLIFETIME(ADisMekanYonetici, AnahtarSirasi);
	DOREPLIFETIME(ADisMekanYonetici, bUstte);
	DOREPLIFETIME(ADisMekanYonetici, Oturan);
	DOREPLIFETIME(ADisMekanYonetici, SalGenlikAg);
	DOREPLIFETIME(ADisMekanYonetici, SalBaslangic);
}

void ADisMekanYonetici::BeginPlay()
{
	Super::BeginPlay();
	GYoneticiler.RemoveAll([](const TWeakObjectPtr<ADisMekanYonetici>& Y) { return !Y.IsValid(); });
	GYoneticiler.Add(this);
	bKayittan = UOyunDurumu::BeklemedeMi();
	// Hayvanlar yalnız görsel/ses: her makine kendi sahnesini kurar.
	if (GetNetMode() != NM_DedicatedServer)
	{
		GetWorld()->SpawnActor<AHayvanSahnesi>();
	}
	Dogus = GetWorld()->GetRealTimeSeconds();

	float EnYogun = -1.f;
	for (TActorIterator<AExponentialHeightFog> It(GetWorld()); It; ++It)
	{
		UExponentialHeightFogComponent* C = It->GetComponent();
		if (C && C->IsVisible() && C->FogDensity > EnYogun)
		{
			EnYogun = C->FogDensity;
			Sis = C;
		}
	}
	if (Sis.IsValid())
	{
		SisAsilYogunluk = Sis->FogDensity;
		SisAsilRenk = Sis->FogInscatteringLuminance;
		SisAsilSonum = Sis->VolumetricFogExtinctionScale;
		SisAsilAlbedo = Sis->VolumetricFogAlbedo;
	}
}

void ADisMekanYonetici::EndPlay(const EEndPlayReason::Type Sebep)
{
	ArayuzSil();
	GYoneticiler.Remove(this);
	Super::EndPlay(Sebep);
}

bool ADisMekanYonetici::Bekliyor(const UWorld* W)
{
	for (const TWeakObjectPtr<ADisMekanYonetici>& Y : GYoneticiler)
	{
		if (Y.IsValid() && Y->GetWorld() == W)
		{
			return Y->Asama != EDisAsama::Karar && Y->Asama != EDisAsama::Bitti;
		}
	}
	return false;
}

void ADisMekanYonetici::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Gecen += DeltaSeconds;
	AsamaSuresi += DeltaSeconds;
	if (HasAuthority())
	{
		SunucuTick(DeltaSeconds);
	}
	if (GetNetMode() != NM_DedicatedServer)
	{
		YerelTick(DeltaSeconds);
	}
	SalincakKonumla(DeltaSeconds);
	KapaklarTick(DeltaSeconds);
}

void ADisMekanYonetici::Oyuncular(TArray<APawn*>& Out) const
{
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		if (It->GetPlayerState() && !It->GetPlayerState()->IsABot() && !It->IsA<AMyCharacter>())
		{
			Out.Add(*It);
		}
	}
}

void ADisMekanYonetici::AsamaAyarla(EDisAsama Yeni)
{
	if (Asama == Yeni)
	{
		return;
	}
	Asama = Yeni;
	UE_LOG(LogTemp, Log, TEXT("DisMekan: asama %d"), static_cast<int32>(Yeni));
	OnRep_Asama();
	ForceNetUpdate();
}

void ADisMekanYonetici::OnRep_Asama()
{
	AsamaSuresi = 0.f;
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	if (Asama == EDisAsama::AnahtarVar && SesAnahtar && AnahtarNoktalari.IsValidIndex(AnahtarSirasi))
	{
		UGameplayStatics::PlaySoundAtLocation(this, SesAnahtar, AnahtarNoktalari[AnahtarSirasi], 1.2f);
	}
	else if (Asama == EDisAsama::KapiAcik && SesGicirti)
	{
		UGameplayStatics::PlaySoundAtLocation(this, SesGicirti, KapakOnu, 1.8f, 0.72f);
	}
	else if (Asama == EDisAsama::Kapandi && SesCarpma)
	{
		UGameplayStatics::PlaySoundAtLocation(this, SesCarpma, FVector(2780, 1450, 300), 2.5f, 0.7f);
	}
}

void ADisMekanYonetici::SunucuTick(float Dt)
{
	if (Asama == EDisAsama::Bitti)
	{
		return;
	}
	TArray<APawn*> P;
	Oyuncular(P);

	if (Asama == EDisAsama::Karar)
	{
		if (CVarDisBaslangic.GetValueOnGameThread() == 0 || UOyunDurumu::Mod() != EOyunModu::Oynanis || AnahtarNoktalari.Num() == 0)
		{
			return;
		}
		// Anahtar dağıtımı ve çözülebilirlik denetimi (BeginPlay + 1 sn) oyuncu içerideyken bitsin.
		if (GetWorld()->GetRealTimeSeconds() - Dogus < 2.5 || P.Num() == 0 || UOyunDurumu::BeklemedeMi())
		{
			return;
		}
		// Kayıttan devam: yalnız kayıt bahçedeyken alınmışsa giriş akışı yeniden kurulur.
		if (bKayittan && !EvDisinda(P[0]->GetActorLocation()) && P[0]->GetActorLocation().Z > 300.f)
		{
			AsamaAyarla(EDisAsama::Bitti);
			return;
		}
		AnahtarSirasi = FMath::RandRange(0, AnahtarNoktalari.Num() - 1);
		AsamaAyarla(EDisAsama::AnahtarAra);
	}

	KiziDondur(true);

	// Sonradan katılanlar dahil, kapı kapanana kadar her oyuncu bir kez bahçeye alınır.
	if (Asama != EDisAsama::Kapandi)
	{
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* PC = It->Get();
			APawn* Piyon = PC ? PC->GetPawn() : nullptr;
			if (!Piyon || Isinlananlar.Contains(PC) || !BaslangicNoktalari.Num())
			{
				continue;
			}
			const FVector Yer = BaslangicNoktalari[Isinlananlar.Num() % BaslangicNoktalari.Num()];
			const FRotator Bakis(0.f, 180.f, 0.f);
			Piyon->TeleportTo(Yer, Bakis, false, true);
			PC->SetControlRotation(Bakis);
			PC->ClientSetRotation(Bakis, true);
			Isinlananlar.Add(PC);
		}
	}

	if (Asama == EDisAsama::AnahtarAra)
	{
		const FVector Anahtar = AnahtarNoktalari[AnahtarSirasi];
		for (APawn* Y : P)
		{
			const FVector F = Y->GetActorLocation() - Anahtar;
			if (F.Size2D() < 135.f && FMath::Abs(F.Z) < 200.f)
			{
				AsamaAyarla(EDisAsama::AnahtarVar);
				break;
			}
		}
	}
	else if (Asama == EDisAsama::AnahtarVar)
	{
		for (APawn* Y : P)
		{
			if (FVector::Dist2D(Y->GetActorLocation(), KapakOnu) < 200.f && Y->GetActorLocation().Z > 380.f)
			{
				AsamaAyarla(EDisAsama::KapiAcik);
				break;
			}
		}
	}
	else if (Asama == EDisAsama::KapiAcik)
	{
		// herkes mahzene inince bahçe kapağı tepelerinde kapanır
		auto Asagida = [](const APawn* Y) { const FVector L = Y->GetActorLocation(); return L.Z < 300.f && L.X < 2660.f; };
		int32 Iceride = 0;
		for (APawn* Y : P) { Iceride += Asagida(Y) ? 1 : 0; }
		if (Iceride > 0 && IlkGirisSure < 0.f) { IlkGirisSure = 0.f; }
		if (IlkGirisSure >= 0.f) { IlkGirisSure += Dt; }
		IcerideSure = (P.Num() > 0 && Iceride == P.Num()) ? IcerideSure + Dt : 0.f;
		if (IlkGirisSure > 40.f)   // bahçede oyalanan aşağı çekilir
		{
			int32 i = 0;
			for (APawn* Y : P)
			{
				if (!Asagida(Y))
				{
					if (Y == Oturan) { SalincakKomut(Y, 2); }
					Y->TeleportTo(FVector(2470.f, 1420.f + 70.f * (i++ % 3), 137.f), FRotator(0.f, 180.f, 0.f), false, true);
				}
			}
		}
		if (IcerideSure > 1.2f)
		{
			KapandiSure = 0.f;
			bUstte = false;
			IlkUstSure = -1.f;
			UstteSure = 0.f;
			AsamaAyarla(EDisAsama::Kapandi);
		}
	}
	else if (Asama == EDisAsama::Kapandi)
	{
		if (!bUstte)
		{
			// mahzende süre sınırı yok; kız ancak herkes hole çıktıktan sonra saymaya başlar
			auto Yukarida = [](const APawn* Y) { return Y->GetActorLocation().Z > 420.f && !EvDisinda(Y->GetActorLocation()); };
			int32 Ust = 0;
			for (APawn* Y : P) { Ust += Yukarida(Y) ? 1 : 0; }
			if (Ust > 0 && IlkUstSure < 0.f) { IlkUstSure = 0.f; }
			if (IlkUstSure >= 0.f) { IlkUstSure += Dt; }
			UstteSure = (P.Num() > 0 && Ust == P.Num()) ? UstteSure + Dt : 0.f;
			if (IlkUstSure > 120.f)
			{
				int32 i = 0;
				for (APawn* Y : P)
				{
					if (!Yukarida(Y)) { Y->TeleportTo(HolCikisi + FVector(-80.f * i++, 0.f, 0.f), FRotator(0.f, 180.f, 0.f), false, true); }
				}
			}
			if (UstteSure > 1.5f)
			{
				bUstte = true;
				KapandiSure = 0.f;
				OnRep_Ustte();
				ForceNetUpdate();
			}
		}
		else
		{
			KapandiSure += Dt;
			if (KapandiSure > KizBeklemeSn)
			{
				KiziDondur(false);
				AsamaAyarla(EDisAsama::Bitti);
			}
		}
	}
}

void ADisMekanYonetici::OnRep_Ustte()
{
	if (!bUstte) { return; }
	AsamaSuresi = 0.f;
	if (GetNetMode() != NM_DedicatedServer && SesCarpma)
	{
		UGameplayStatics::PlaySoundAtLocation(this, SesCarpma, FVector(1770.f, 2050.f, 360.f), 1.6f, 0.5f);   // evin derininden bir gümleme
	}
}

// ---------------------------------------------------------------- bodrum kapağı ve hol zemin kapağı (her makinede)
void ADisMekanYonetici::KapaklarTick(float Dt)
{
	const bool bBahceAcik = Asama == EDisAsama::KapiAcik;
	KapakAci = FMath::FInterpConstantTo(KapakAci, bBahceAcik ? 106.f : 0.f, Dt, bBahceAcik ? 62.f : 380.f);
	struct FParca { const TCHAR* Etiket; float Mentese; FVector Ofset; float Yon; };
	const FParca Parcalar[] = {
		{ TEXT("MZ_HatchSol"), 1360.f, FVector(0.f, 45.f, 0.f), 1.f }, { TEXT("MZ_HatchSag"), 1540.f, FVector(0.f, -45.f, 0.f), -1.f },
		{ TEXT("MZ_KolSol"), 1360.f, FVector(159.f, 68.f, 6.5f), 1.f }, { TEXT("MZ_KolSag"), 1540.f, FVector(159.f, -68.f, 6.5f), -1.f } };
	for (const FParca& F : Parcalar)
	{
		if (AActor* A = Etiketli(F.Etiket))
		{
			const FQuat Q(FVector::ForwardVector, FMath::DegreesToRadians(KapakAci * F.Yon));
			A->SetActorLocationAndRotation(FVector(2981.f, F.Mentese, 366.f) + Q.RotateVector(F.Ofset), Q);
		}
	}
	if (AActor* K = Etiketli(TEXT("MZ_Kapak")))
	{
		const bool bAcik = Asama == EDisAsama::Kapandi && !bUstte;
		K->SetActorHiddenInGame(bAcik);
		K->SetActorEnableCollision(!bAcik);
	}
}

// ---------------------------------------------------------------- mahzendeki inceleme noktaları (yerel)
void ADisMekanYonetici::MahzenTick(float Dt, APlayerController* PC)
{
	struct FNokta { FVector Yer; const TCHAR* Ad; TArray<const TCHAR*> Satirlar; };
	static const TArray<FNokta> Noktalar = {
		{ FVector(1880.f, 1265.f, 137.f), TEXT("Babanın panosu"), {
			TEXT("H.: \"Bu evde bir aile yaşamamış. Tapuda bir 'cemaat' yazıyor.\""),
			TEXT("H.: \"On oda, on kilit. Her kilidin bir mührü var.\""),
			TEXT("H.: \"Kitaplarının kenarına ona bir ad yazmışlar: Yürüyen.\""),
			TEXT("Altta çocuk yazısı: \"duvardaki kız üzgün.\"") } },
		{ FVector(1420.f, 1560.f, 137.f), TEXT("Deneme masası"), {
			TEXT("Pirinç bir lanet kabı, yanında eski bir çakmak. Altına bir kâğıt iliştirilmiş:"),
			TEXT("\"Önce odaları açacak anahtarları bul.\""),
			TEXT("\"Laneti kapının dışındaki kancaya as, çakmakla yak. Yanan lanet kapıyı tutar.\""),
			TEXT("\"Odaları mühürle. Hepsi mühürlenmeden bu iş bitmez.\"") } },
		{ FVector(1440.f, 1315.f, 137.f), TEXT("Teyp kaydı"), {
			TEXT("(cızırtı) \"Kayıt on iki. Elif yine duvarla konuşuyor.\""),
			TEXT("\"Saklambaç oynuyorlarmış. Ona 'ebe sensin' demiş.\""),
			TEXT("\"Mühürleri topladık. Bir gece sustu. Sonra kapılar kendiliğinden açılmaya başladı.\""),
			TEXT("\"Bunu dinleyen: odaları mühürle. Ben yetişemedim.\" (cızırtı)") } },
		{ FVector(2300.f, 2170.f, 137.f), TEXT("Çocuk çizimleri"), {
			TEXT("Üç çizim, onun üç hâli: soluk, gözcü, kızıl."),
			TEXT("\"Göz göze gelme. Görürsen bakışını kaçır ve uzaklaş.\""),
			TEXT("\"Her yer kızıla döndüğünde koşmak yetmez. Dolaba saklan  [V].\"") } },
		{ FVector(2470.f, 1770.f, 137.f), TEXT("Eşya rafı"), {
			TEXT("\"Fenerin pili sonsuz değil. Boşuna açık tutma.\""),
			TEXT("\"Evin planı  [H]     Dolap ve çekmece  [F]     Saklanmak  [V]\"") } },
		{ FVector(1090.f, 940.f, 137.f), TEXT("Kazan"), {
			TEXT("Kazan hâlâ ılık. Kapağında içeriden atılmış tırnak izleri."),
			TEXT("\"Isı kesildiği gece sesler duvarlara taşındı.\"") } },
		{ FVector(1010.f, 2900.f, 137.f), TEXT("Elif'in odası"), {
			TEXT("Küçük bir yatak. Sandalye kendiliğinden kıpırdamış gibi."),
			TEXT("Duvarda aynı yazı, tekrar tekrar: \"duvardaki kız üzgün.\""),
			TEXT("\"Anne, geceleri yatağımın altında o uyuyor.\"") } },
		{ FVector(1636.f, 2800.f, 137.f), TEXT("Ayin çemberi"), {
			TEXT("Mumlar yeni söndürülmüş. Burada en son kim vardı?"),
			TEXT("H.: \"Kızımı geri çağırdım. Gelen o değildi.\""),
			TEXT("\"On mühür onu duvarların içinde tutar. Her odaya bir tane.\"") } },
		{ FVector(2390.f, 1310.f, 137.f), TEXT("Köpek yatağı"), {
			TEXT("Eski bir yastık, boş bir mama kabı."),
			TEXT("Kabın üstünde çocuk yazısı: \"Elif'in en iyi arkadaşı.\"") } } };

	APawn* Y = PC->GetPawn();
	if (!Y || Y->GetActorLocation().Z > 290.f)
	{
		Istasyon = -1;
		return;
	}
	const FVector L = Y->GetActorLocation();
	if (Istasyon >= 0 && FVector::Dist2D(L, Noktalar[Istasyon].Yer) > 270.f)
	{
		Istasyon = -1;
	}
	int32 Yakin = -1;
	float En = 160.f;
	for (int32 i = 0; i < Noktalar.Num(); ++i)
	{
		const float M = FVector::Dist2D(L, Noktalar[i].Yer);
		if (M < En) { En = M; Yakin = i; }
	}
	if (PC->WasInputKeyJustPressed(EKeys::E) && (Yakin >= 0 || Istasyon >= 0))
	{
		if (Istasyon >= 0 && (Yakin == Istasyon || Yakin < 0)) { ++IstasyonSatiri; }
		else { Istasyon = Yakin; IstasyonSatiri = 0; }
		IstasyonSure = 0.f;
	}
	if (Istasyon >= 0)
	{
		IstasyonSure += Dt;
		if (IstasyonSure > 7.f) { ++IstasyonSatiri; IstasyonSure = 0.f; }
		if (!Noktalar[Istasyon].Satirlar.IsValidIndex(IstasyonSatiri)) { Istasyon = -1; }
	}
	if (Istasyon >= 0)
	{
		SalYazi = FString::Printf(TEXT("%s\n[E] devam  (%d/%d)"), Noktalar[Istasyon].Satirlar[IstasyonSatiri], IstasyonSatiri + 1, Noktalar[Istasyon].Satirlar.Num());
	}
	else if (Yakin >= 0)
	{
		SalYazi = FString::Printf(TEXT("[E] İncele: %s"), Noktalar[Yakin].Ad);
	}
}
void ADisMekanYonetici::KiziDondur(bool bDondur)
{
	if (bDondur && Kizlar.Num() == 0)
	{
		for (TActorIterator<AMyCharacter> It(GetWorld()); It; ++It)
		{
			Kizlar.Add({ *It, It->IsHidden() });
		}
	}
	for (const FKizKaydi& K : Kizlar)
	{
		ACharacter* C = Cast<ACharacter>(K.Kiz.Get());
		if (!C)
		{
			continue;
		}
		C->SetActorHiddenInGame(bDondur ? true : K.bGizliydi);
		C->SetActorEnableCollision(!bDondur);
		C->SetActorTickEnabled(!bDondur);
		C->CustomTimeDilation = bDondur ? 0.0001f : 1.f;
		if (UCharacterMovementComponent* H = C->GetCharacterMovement())
		{
			if (bDondur)
			{
				H->DisableMovement();
			}
			else
			{
				H->SetMovementMode(MOVE_Walking);
			}
		}
		if (AAIController* AI = Cast<AAIController>(C->GetController()))
		{
			if (bDondur)
			{
				AI->StopMovement();
			}
			if (UBrainComponent* B = AI->GetBrainComponent())
			{
				if (bDondur)
				{
					B->PauseLogic(TEXT("DisMekan"));
				}
				else
				{
					B->ResumeLogic(TEXT("DisMekan"));
				}
			}
			AI->SetActorTickEnabled(!bDondur);
		}
	}
	if (!bDondur)
	{
		Kizlar.Reset();
	}
}

AActor* ADisMekanYonetici::Etiketli(FName Etiket)
{
	if (const TWeakObjectPtr<AActor>* V = EtiketOnbellek.Find(Etiket))
	{
		if (V->IsValid())
		{
			return V->Get();
		}
	}
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(Etiket))
		{
			EtiketOnbellek.Add(Etiket, *It);
			return *It;
		}
	}
	return nullptr;
}

void ADisMekanYonetici::YerelTick(float Dt)
{
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC || !PC->IsLocalController())
	{
		return;
	}
	FVector Goz;
	FRotator Bakis;
	PC->GetPlayerViewPoint(Goz, Bakis);
	const bool bDisarida = EvDisinda(Goz);
	const bool bMahzende = !bDisarida && Goz.Z < 296.f;

	// --- sis: bahçede ince ve mavi, evde haritanın kendi sisi
	DisKarisim = FMath::FInterpConstantTo(DisKarisim, (bDisarida || bMahzende) ? 1.f : 0.f, FMath::Max(Dt, 0.f), 0.8f);
	if (Sis.IsValid())
	{
		Sis->SetFogDensity(FMath::Lerp(SisAsilYogunluk, DisSisYogunlugu, DisKarisim));
		Sis->SetFogInscatteringColor(FMath::Lerp(SisAsilRenk, DisSisRengi, DisKarisim));
		Sis->SetVolumetricFogExtinctionScale(FMath::Lerp(SisAsilSonum, 0.5f, DisKarisim));
		Sis->SetVolumetricFogAlbedo(FMath::Lerp(FLinearColor(SisAsilAlbedo), FLinearColor(FColor(105, 125, 170)), DisKarisim).ToFColor(true));
	}
	// Evin yerel sis hacimleri duvarlardan 20 m disari tasiyor: disaridayken yerel olarak kapatilir.
	const bool bYerelSisKapat = bDisarida || bMahzende;
	if (bYerelSisKapat != bYerelSisKapali)
	{
		bYerelSisKapali = bYerelSisKapat;
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
			TInlineComponentArray<ULocalFogVolumeComponent*> Hacimler(*It);
			for (ULocalFogVolumeComponent* H : Hacimler)
			{
				H->SetVisibility(!bYerelSisKapat);
			}
		}
	}

	// --- rüzgâr
	if (SesRuzgar && bDisarida && DisKarisim > 0.05f && (!Ruzgar || !Ruzgar->IsPlaying()))
	{
		Ruzgar = UGameplayStatics::SpawnSound2D(this, SesRuzgar, 0.01f);
	}
	if (Ruzgar)
	{
		Ruzgar->SetVolumeMultiplier(FMath::Max(0.001f, bMahzende ? 0.08f : DisKarisim * 0.55f));
	}

	// --- anahtar
	if (AActor* A = Etiketli(TEXT("DM_Anahtar")))
	{
		const bool bGorunur = Asama == EDisAsama::AnahtarAra && AnahtarNoktalari.IsValidIndex(AnahtarSirasi);
		A->SetActorHiddenInGame(!bGorunur);
		if (bGorunur)
		{
			A->SetActorLocation(AnahtarNoktalari[AnahtarSirasi] + FVector(0, 0, 1.5f * FMath::Sin(Gecen * 2.2f)));
			A->SetActorRotation(FRotator(0.f, Gecen * 35.f, 0.f));
		}
	}
	if (AActor* I = Etiketli(TEXT("DM_AnahtarIsik")))
	{
		const bool bGorunur = Asama == EDisAsama::AnahtarAra && AnahtarNoktalari.IsValidIndex(AnahtarSirasi);
		I->SetActorHiddenInGame(!bGorunur);
		if (bGorunur)
		{
			I->SetActorLocation(AnahtarNoktalari[AnahtarSirasi] + FVector(0, 0, 22));
		}
	}

	// --- ön kapı: içeri doğru açılır, çarparak kapanır
	const float KapiHedef = 0.f;   // ön kapı içeriden sürgülü: giriş mahzenden
	KapiAci = FMath::FInterpConstantTo(KapiAci, KapiHedef, Dt, Asama == EDisAsama::KapiAcik ? 55.f : 420.f);
	if (AActor* Sol = Etiketli(TEXT("DM_KapiSol")))
	{
		Sol->SetActorRotation(FRotator(0.f, KapiAci, 0.f));
	}
	if (AActor* Sag = Etiketli(TEXT("DM_KapiSag")))
	{
		Sag->SetActorRotation(FRotator(0.f, 180.f - KapiAci, 0.f));
	}

	// --- bahçe kapısı: yaklaşınca gıcırdayarak açılır
	TArray<APawn*> P;
	Oyuncular(P);
	bool bYakin = BahceAci > 40.f;
	for (APawn* Y : P)
	{
		bYakin |= FVector::Dist2D(Y->GetActorLocation(), BahceKapisi) < 230.f;
	}
	if (bYakin && BahceAci <= 0.f && SesGicirti)
	{
		UGameplayStatics::PlaySoundAtLocation(this, SesGicirti, BahceKapisi, 1.2f, 1.1f);
	}
	BahceAci = FMath::FInterpConstantTo(BahceAci, bYakin ? 95.f : 0.f, Dt, 38.f);
	if (AActor* Sol = Etiketli(TEXT("DM_BahceSol")))
	{
		Sol->SetActorRotation(FRotator(0.f, BahceAci, 0.f));
	}
	if (AActor* Sag = Etiketli(TEXT("DM_BahceSag")))
	{
		Sag->SetActorRotation(FRotator(0.f, 180.f - BahceAci, 0.f));
	}

	// --- salıncak: oturulabilir; boşken yanına yaklaşınca kendi kendine hızlanır
	SalincakTick(Dt, PC);
	MahzenTick(Dt, PC);
	if (SalYazi.IsEmpty() && Asama >= EDisAsama::AnahtarAra && Asama <= EDisAsama::KapiAcik && PC->GetPawn() && FVector::Dist2D(PC->GetPawn()->GetActorLocation(), KapiOnu) < 150.f)
	{
		SalYazi = TEXT("Ön kapı içeriden sürgülü. Başka bir giriş olmalı.");
	}

	// --- penceredeki siluet: yola girince bir kez görünüp kaybolur
	if (AActor* S = Etiketli(TEXT("DM_Siluet")))
	{
		const bool bAkista = Asama == EDisAsama::AnahtarAra || Asama == EDisAsama::AnahtarVar;
		if (bAkista && SiluetSure < 0.f && Goz.X < 4450.f && bDisarida && FVector::DotProduct(Bakis.Vector(), (S->GetActorLocation() - Goz).GetSafeNormal()) > 0.9f)
		{
			SiluetSure = 0.f;
		}
		if (SiluetSure >= 0.f)
		{
			SiluetSure += Dt;
		}
		S->SetActorHiddenInGame(!(SiluetSure > 0.35f && SiluetSure < 2.3f));
	}
	if (!PencereIsigi.IsValid())
	{
		if (AActor* L = Etiketli(TEXT("DM_PencereIsik")))
		{
			PencereIsigi = L->FindComponentByClass<ULocalLightComponent>();
			if (PencereIsigi.IsValid())
			{
				PencereTaban = PencereIsigi->Intensity;
			}
		}
	}
	if (PencereIsigi.IsValid() && PencereTaban > 0.f)
	{
		const bool bTitre = SiluetSure > 0.f && SiluetSure < 2.8f;
		const float T = bTitre ? (FMath::Frac(Gecen * 9.7f) > 0.45f ? 1.f : 0.15f) : 0.92f + 0.08f * FMath::Sin(Gecen * 7.1f) * FMath::Sin(Gecen * 2.3f);
		PencereIsigi->SetIntensity(PencereTaban * T);
	}

	ArayuzGuncelle(Dt);
}

// ---------------------------------------------------------------- salıncak
namespace
{
	const FVector SalPivot(3350.f, 1250.f, 573.f);
	const FVector SalKalkis(3205.f, 1250.f, 449.f);
	constexpr float SalFrekans = 2.35f;

	FVector SalOturmaYeri(float Aci)
	{
		return SalPivot + FRotator(Aci, 0.f, 0.f).RotateVector(FVector(0.f, 0.f, -176.f)) + FVector(0.f, 0.f, 9.f);
	}
}

ADisMekanYonetici* ADisMekanYonetici::Bul(const UWorld* W)
{
	for (const TWeakObjectPtr<ADisMekanYonetici>& Y : GYoneticiler)
	{
		if (Y.IsValid() && Y->GetWorld() == W)
		{
			return Y.Get();
		}
	}
	return nullptr;
}

bool ADisMekanYonetici::SalincaktaMi(const APawn* P)
{
	const ADisMekanYonetici* Y = P ? Bul(P->GetWorld()) : nullptr;
	return Y && Y->Oturan == P;
}

float ADisMekanYonetici::SunucuZamani() const
{
	const AGameStateBase* G = GetWorld()->GetGameState();
	return G ? static_cast<float>(G->GetServerWorldTimeSeconds()) : GetWorld()->GetTimeSeconds();
}

void ADisMekanYonetici::SalincakKomut(APawn* P, uint8 Komut)
{
	if (!HasAuthority() || !P)
	{
		return;
	}
	if (Komut == 1 && !Oturan && FVector::Dist2D(P->GetActorLocation(), SalPivot) < 230.f)
	{
		Oturan = P;
		SalGenlikAg = 8.f;
		SalBaslangic = SunucuZamani();
	}
	else if (Komut == 2 && Oturan == P)
	{
		Oturan = nullptr;
		P->TeleportTo(SalKalkis, FRotator(0.f, 180.f, 0.f), false, true);
	}
	else if (Komut == 3 && Oturan == P)
	{
		SalGenlikAg = FMath::Min(40.f, SalGenlikAg + 3.6f);
	}
	ForceNetUpdate();
}

void ADisMekanYonetici::SalincakTick(float Dt, APlayerController* PC)
{
	APawn* Piyon = PC->GetPawn();
	SalYazi.Reset();
	if (Piyon && Asama != EDisAsama::Karar)
	{
		UEtkilesimSunucu* Ag = Piyon->FindComponentByClass<UEtkilesimSunucu>();
		auto Gonder = [&](uint8 Komut)
		{
			if (HasAuthority()) { SalincakKomut(Piyon, Komut); }
			else if (Ag) { Ag->ServerSalincak(Komut); }
		};
		if (Oturan == Piyon)
		{
			SalYazi = TEXT("[W] hız ver    [E] kalk");
			ItmeBekleme -= Dt;
			if (PC->IsInputKeyDown(EKeys::W) && ItmeBekleme <= 0.f)
			{
				Gonder(3);
				ItmeBekleme = 0.45f;
			}
			if (PC->WasInputKeyJustPressed(EKeys::E) || PC->WasInputKeyJustPressed(EKeys::SpaceBar))
			{
				Gonder(2);
			}
		}
		else if (!Oturan && FVector::Dist2D(Piyon->GetActorLocation(), SalPivot) < 190.f && FMath::Abs(Piyon->GetActorLocation().Z - 449.f) < 90.f)
		{
			SalYazi = TEXT("[E] Salıncağa otur");
			if (PC->WasInputKeyJustPressed(EKeys::E))
			{
				Gonder(1);
				PC->SetControlRotation(FRotator(-6.f, 180.f, 0.f));
			}
		}
	}

	AActor* S = Etiketli(TEXT("DM_Salincak"));
	if (!S)
	{
		return;
	}
	FVector Goz;
	FRotator Bakis;
	PC->GetPlayerViewPoint(Goz, Bakis);
	float Aci;
	if (Oturan)
	{
		SalGenlikYerel = FMath::FInterpTo(SalGenlikYerel, SalGenlikAg, Dt, 1.6f);
		const float Faz = (SunucuZamani() - SalBaslangic) * SalFrekans;
		Aci = SalGenlikYerel * FMath::Sin(Faz);
		const float Cos = FMath::Cos(Faz);
		if ((Cos > 0.f) != (SalOnceCos > 0.f) && SalGenlikYerel > 13.f && SesGicirti)
		{
			UGameplayStatics::PlaySoundAtLocation(this, SesGicirti, SalPivot, 0.22f, 1.55f);
		}
		SalOnceCos = Cos;
	}
	else
	{
		const bool bYaninda = FVector::Dist2D(Goz, SalPivot) < 750.f;
		SalGenlikYerel = FMath::FInterpTo(SalGenlikYerel, bYaninda ? 15.f : 3.f, Dt, 0.5f);
		Aci = SalGenlikYerel * FMath::Sin(Gecen * SalFrekans);
	}
	S->SetActorRotation(FRotator(Aci, 0.f, 0.f));
}

void ADisMekanYonetici::SalincakKonumla(float Dt)
{
	// Oturan değiştiyse eskisinin hareketini geri ver, yenisininkini kapat (her makinede).
	if (YerelOturan.Get() != Oturan)
	{
		if (ACharacter* Eski = Cast<ACharacter>(YerelOturan.Get()))
		{
			Eski->SetActorEnableCollision(true);
			if (UCharacterMovementComponent* H = Eski->GetCharacterMovement()) { H->SetMovementMode(MOVE_Walking); }
			if (Eski->IsLocallyControlled()) { Eski->SetActorLocation(SalKalkis, false, nullptr, ETeleportType::TeleportPhysics); }
		}
		YerelOturan = Oturan;
		if (ACharacter* Yeni = Cast<ACharacter>(Oturan))
		{
			Yeni->SetActorEnableCollision(false);
			if (UCharacterMovementComponent* H = Yeni->GetCharacterMovement()) { H->StopMovementImmediately(); H->DisableMovement(); }
		}
	}
	if (Oturan)
	{
		const float Aci = SalGenlikYerel * FMath::Sin((SunucuZamani() - SalBaslangic) * SalFrekans);
		Oturan->SetActorLocation(SalOturmaYeri(Aci), false, nullptr, ETeleportType::TeleportPhysics);
		if (HasAuthority())
		{
			SalGenlikAg = FMath::Max(5.f, SalGenlikAg - 1.1f * Dt);
			// Kız yanına geldiyse salıncak oyuncuyu bırakır.
			for (TActorIterator<AMyCharacter> It(GetWorld()); It; ++It)
			{
				if (!It->IsHidden() && FVector::Dist2D(It->GetActorLocation(), SalPivot) < 320.f)
				{
					SalincakKomut(Oturan, 2);
					break;
				}
			}
		}
	}
}

void ADisMekanYonetici::ArayuzKur()
{
	UGameViewportClient* V = GetWorld()->GetGameViewport();
	if (!V || Arayuz.IsValid())
	{
		return;
	}
	SAssignNew(Arayuz, SOverlay)
		.Visibility(EVisibility::HitTestInvisible)
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 38.f, 0.f, 0.f)
		[
			SAssignNew(Hedef, STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 15))
			.ColorAndOpacity(FSlateColor(FLinearColor(0.72f, 0.68f, 0.58f, 0.9f)))
			.ShadowOffset(FVector2D(1.5f, 1.5f)).ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.9f))
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(120.f, 0.f, 120.f, 110.f)
		[
			SAssignNew(AltYazi, STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Italic", 19)).AutoWrapText(true).Justification(ETextJustify::Center)
			.ColorAndOpacity(FSlateColor(FLinearColor(0.92f, 0.9f, 0.84f, 1.f)))
			.ShadowOffset(FVector2D(2.f, 2.f)).ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.95f))
		];
	V->AddViewportWidgetContent(Arayuz.ToSharedRef(), 40);
}

void ADisMekanYonetici::ArayuzSil()
{
	if (Arayuz.IsValid())
	{
		if (UGameViewportClient* V = GetWorld() ? GetWorld()->GetGameViewport() : nullptr)
		{
			V->RemoveViewportWidgetContent(Arayuz.ToSharedRef());
		}
		Arayuz.Reset();
		Hedef.Reset();
		AltYazi.Reset();
	}
}

void ADisMekanYonetici::ArayuzGuncelle(float Dt)
{
	const bool bBitti = Asama == EDisAsama::Karar || (Asama == EDisAsama::Bitti && AsamaSuresi > 1.f);
	const bool bDuraklatildi = UGameplayStatics::GetGlobalTimeDilation(this) < 0.5f || UGameplayStatics::IsGamePaused(this);
	EkSure -= bDuraklatildi ? 0.f : Dt;
	if (EkSure <= 0.f) { EkYazi.Reset(); }
	if ((bBitti && SalYazi.IsEmpty() && EkYazi.IsEmpty()) || bDuraklatildi || Asama == EDisAsama::Karar)
	{
		ArayuzSil();
		return;
	}
	ArayuzKur();
	if (!Arayuz.IsValid())
	{
		return;
	}
	FString Alt, Gorev;
	const float S = AsamaSuresi;
	switch (Asama)
	{
	case EDisAsama::AnahtarAra:
		if (S > 1.5f && S < 8.f) { Alt = TEXT("\"Burası. Yıllardır boş demişlerdi... ama üst katta ışık yanıyor.\""); }
		else if (S > 9.f && S < 15.f) { Alt = TEXT("\"Ön kapı sürgülü. Bodrum kapağının anahtarı bahçede olmalı.\""); }
		if (S > 9.f) { Gorev = TEXT("Bodrum anahtarını bul"); }
		break;
	case EDisAsama::AnahtarVar:
		if (S < 4.f) { Alt = TEXT("Anahtar sende."); }
		Gorev = TEXT("Bodrum kapağına git");
		break;
	case EDisAsama::KapiAcik:
		if (S > 0.5f && S < 5.f) { Alt = TEXT("\"Kapak açıldı... Beraber inelim.\""); }
		Gorev = TEXT("Herkes mahzene insin");
		break;
	case EDisAsama::Kapandi:
		if (!bUstte)
		{
			if (S > 0.4f && S < 5.f) { Alt = TEXT("Kapak tepenizde çarparak kapandı."); }
			else if (S > 6.f && S < 12.f) { Alt = TEXT("\"Birinin çalışma odası burası. Bakmadan çıkmayalım.\""); }
			Gorev = TEXT("Mahzeni araştır, merdivenden yukarı çık");
		}
		else
		{
			if (S > 0.4f && S < 5.f) { Alt = TEXT("\"Yukarıdayız. Bir şey uyanmak üzere.\""); }
			else if (S > 6.f && S < 12.f) { Alt = TEXT("\"Mahzenin merdiveni artık hep açık. O gelmeden yolları öğrenin.\""); }
		}
		break;
	default:
		break;
	}
	if (Alt.IsEmpty())
	{
		Alt = EkYazi.IsEmpty() ? SalYazi : EkYazi;
	}
	AltYazi->SetText(FText::FromString(Alt));
	Hedef->SetText(FText::FromString(Gorev));
}

void ADisMekanYonetici::Uret()
{
	Modify();
	FRandomStream R(20261203);
	for (UHierarchicalInstancedStaticMeshComponent* C : { Cam1, Cam2, Otlar, Taslar, Citler, Cakillar })
	{
		C->Modify();
		C->ClearInstances();
	}
	auto Koy = [](UHierarchicalInstancedStaticMeshComponent* C, const FVector& P, float Yaw, float Olcek)
	{
		if (P.X > 2655.f && P.X < 3240.f && P.Y > 1300.f && P.Y < 1600.f) { return; }   // mahzen merdiveni
		C->AddInstance(FTransform(FRotator(0.f, Yaw, 0.f), P, FVector(Olcek)), true);
	};
	auto EvIci = [](float X, float Y, float Pay) { return X > -280.f - Pay && X < 2760.f + Pay && Y > 370.f - Pay && Y < 4430.f + Pay; };
	auto Bahce = [](float X, float Y) { return X > 2671.f && X < 5600.f && Y > 600.f && Y < 3600.f; };

	// Orman: çitin dışında, evin çevresinde, kapı önü yolun devamı açık.
	const float Adim = 330.f;
	for (float X = -3000.f; X < 8600.f; X += Adim)
	{
		for (float Y = -4200.f; Y < 8800.f; Y += Adim)
		{
			const float Px = X + R.FRandRange(-130.f, 130.f), Py = Y + R.FRandRange(-130.f, 130.f);
			if (EvIci(Px, Py, 420.f) || (Px > 2550.f && Px < 5850.f && Py > 350.f && Py < 3850.f)) { continue; }
			if (Px > 5550.f && FMath::Abs(Py - 2050.f) < 330.f) { continue; }   // gelinen yol
			if (R.FRand() < 0.16f) { continue; }
			Koy(R.FRand() < 0.55f ? Cam1 : Cam2, FVector(Px, Py, 346.f), R.FRandRange(0.f, 360.f), R.FRandRange(0.75f, 1.35f));
		}
	}

	// Ot: bahçede (yol ve veranda boş) ve çit dibinde sık.
	int32 N = 0;
	while (N < 1500)
	{
		const float Px = R.FRandRange(2500.f, 6100.f), Py = R.FRandRange(250.f, 3950.f);
		if (EvIci(Px, Py, 0.f) || (FMath::Abs(Py - 2050.f) < 165.f && Px > 2900.f)) { continue; }
		if (Px < 3050.f && Py > 1690.f && Py < 2410.f) { continue; }
		if (FMath::Abs(Px - 3500.f) < 190.f && FMath::Abs(Py - 3250.f) < 170.f) { continue; }   // kulübe içi
		Koy(Otlar, FVector(Px, Py, 350.f), R.FRandRange(0.f, 360.f), R.FRandRange(0.5f, Bahce(Px, Py) ? 1.1f : 1.6f));
		++N;
	}
	for (int32 i = 0; i < 700; ++i)
	{
		const bool bYan = i % 2 == 0;
		const float Px = bYan ? R.FRandRange(2700.f, 5620.f) : 5600.f + R.FRandRange(-45.f, 60.f);
		const float Py = bYan ? ((i % 4 == 0) ? 600.f : 3600.f) + R.FRandRange(-50.f, 50.f) : R.FRandRange(600.f, 3600.f);
		if (!bYan && FMath::Abs(Py - 2050.f) < 150.f) { continue; }
		Koy(Otlar, FVector(Px, Py, 350.f), R.FRandRange(0.f, 360.f), R.FRandRange(0.9f, 1.7f));
	}
	// Evin diğer yanları ve orman altı
	N = 0;
	while (N < 1200)
	{
		const float Px = R.FRandRange(-1900.f, 7600.f), Py = R.FRandRange(-2200.f, 6900.f);
		if (EvIci(Px, Py, 0.f) || (Px > 2600.f && Px < 5700.f && Py > 500.f && Py < 3700.f)) { continue; }
		Koy(Otlar, FVector(Px, Py, 350.f), R.FRandRange(0.f, 360.f), R.FRandRange(0.9f, 1.8f));
		++N;
	}
	for (int32 i = 0; i < 190; ++i)
	{
		const float Px = R.FRandRange(2750.f, 6500.f), Py = R.FRandRange(300.f, 3900.f);
		if (FMath::Abs(Py - 2050.f) < 110.f || EvIci(Px, Py, 0.f)) { continue; }
		Koy(Taslar, FVector(Px, Py, 349.f), R.FRandRange(0.f, 360.f), R.FRandRange(0.25f, 1.1f));
	}

	// Çakıl: yol kenarında sık, bahçeye ve ev dibine serpili (gerçek küçük taş modeli; fenerde gölge verir).
	auto CakilKoy = [&](float Px, float Py, float Olcek)
	{
		if (EvIci(Px, Py, 0.f) || (Px < 3040.f && Py > 1740.f && Py < 2360.f) || (Px < 3240.f && Py > 1300.f && Py < 1600.f)) { return; }
		Cakillar->AddInstance(FTransform(FRotator(R.FRandRange(-18.f, 18.f), R.FRandRange(0.f, 360.f), R.FRandRange(-18.f, 18.f)),
			FVector(Px, Py, 349.6f), FVector(Olcek, Olcek, Olcek * R.FRandRange(0.55f, 0.9f))), true);
	};
	for (int32 i = 0; i < 1500; ++i)
	{
		const float Px = R.FRandRange(3040.f, 6200.f);
		const float Orta = 2050.f + 55.f * FMath::Sin(Px / 330.f) * FMath::Clamp((Px - 3000.f) / 600.f, 0.f, 1.f);
		const float Yan = (i % 2 ? 1.f : -1.f) * (i % 3 == 0 ? R.FRandRange(0.f, 100.f) : R.FRandRange(95.f, 175.f));
		CakilKoy(Px, Orta + Yan, R.FRandRange(0.18f, i % 11 == 0 ? 0.85f : 0.45f));
	}
	for (int32 i = 0; i < 1400; ++i)
	{
		CakilKoy(R.FRandRange(2690.f, 5600.f), R.FRandRange(610.f, 3590.f), R.FRandRange(0.15f, i % 17 == 0 ? 1.1f : 0.5f));
	}
	// Çit: iki yan, arka (yol girişi dahil) ve bahçe kapısı hattı. Parça boyu 200.
	auto Hat = [&](const FVector& A, const FVector& B)
	{
		const FVector F = B - A;
		const float Boy = F.Size2D();
		const int32 Sayi = FMath::Max(1, FMath::RoundToInt(Boy / 200.f));
		const float Yaw = F.Rotation().Yaw;
		for (int32 i = 0; i < Sayi; ++i)
		{
			const FVector P = A + F * (static_cast<float>(i) / Sayi);
			Citler->AddInstance(FTransform(FRotator(R.FRandRange(-1.2f, 1.2f), Yaw, R.FRandRange(-2.f, 2.f)), P, FVector(Boy / Sayi / 200.f, 1.f, R.FRandRange(0.94f, 1.08f))), true);
		}
	};
	Hat(FVector(2690, 600, 350), FVector(5600, 600, 350));
	Hat(FVector(5600, 3600, 350), FVector(2690, 3600, 350));
	Hat(FVector(5600, 600, 350), FVector(5600, 3600, 350));
	Hat(FVector(5000, 600, 350), FVector(5000, 1888, 350));
	Hat(FVector(5000, 2212, 350), FVector(5000, 3600, 350));
}
