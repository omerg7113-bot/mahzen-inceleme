#include "KizSesSistemi.h"
#include "DisMekanYonetici.h"
#include "AudioFunctionLibrary.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Sound/AmbientSound.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Modules/ModuleManager.h"
#include "MyCharacter.h"
#include "OyunDurumu.h"
#include "OyunSonu.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "UObject/UnrealType.h"

namespace
{
	// ---- Kahkaha ----
	TAutoConsoleVariable<int32> CVarKahkaha(TEXT("mahzen.Kahkaha"), 1,
		TEXT("1: kiz yaricap icindeyken kahkaha (yer belirleyici), 0: kapali."));
	TAutoConsoleVariable<float> CVarKahkahaYaricap(TEXT("mahzen.KahkahaYaricap"), 300.f,
		TEXT("Kahkahanin duyuldugu yaricap (cm): kiz oyuncuya bu kadar yakinsa gulmeye baslar."));
	TAutoConsoleVariable<float> CVarKahkahaSeviye(TEXT("mahzen.KahkahaSeviye"), 0.9f,
		TEXT("Kahkaha seviyesi (0-1)."));

	TAutoConsoleVariable<float> CVarAmbiyansHayaletSeviye(TEXT("mahzen.AmbiyansHayaletSeviye"), 0.3f,
		TEXT("Hayalet modunda harita ambiyansinin seviyesi (0-1)."));
	TAutoConsoleVariable<float> CVarAmbiyansGecisSn(TEXT("mahzen.AmbiyansGecisSn"), 6.0f,
		TEXT("Moddan moda ambiyans seviyesinin degisme suresi (sn)."));
	TAutoConsoleVariable<int32> CVarAmbiyansModKapisi(TEXT("mahzen.AmbiyansModKapisi"), 1,
		TEXT("1: haritadaki AmbientSound aktorleri moda gore calar (Hayalet: hic, Takipci: yarisi, Agresif: hepsi), 0: dokunma."));

	// ---- Mikrofon / SHUT UP ----
	TAutoConsoleVariable<int32> CVarMikAlgila(TEXT("mahzen.MikAlgila"), 1,
		TEXT("1: Agresif modda mikrofon dinlenir (kayit/gonderim YOK, yalniz anlik ses siddeti), 0: hic acilmaz."));
	TAutoConsoleVariable<float> CVarMikHassasiyet(TEXT("mahzen.MikHassasiyet"), 0.5f,
		TEXT("Mikrofon hassasiyeti 0..1. 0 = yalniz yuksek ses sayilir, 1 = fisilti bile konusma sayilir. Ayarlar menusu bunu yazar."));
	TAutoConsoleVariable<float> CVarSusKonusmaSn(TEXT("mahzen.SusKonusmaSn"), 4.0f,
		TEXT("Kesintisiz bu kadar saniye konusulursa SHUT UP gelir."));
	TAutoConsoleVariable<float> CVarSusYuksekFark(TEXT("mahzen.SusYuksekFark"), 14.0f,
		TEXT("Konusma esiginin bu kadar dB USTU 'yuksek ses' sayilir."));
	TAutoConsoleVariable<float> CVarSusYuksekSn(TEXT("mahzen.SusYuksekSn"), 0.6f,
		TEXT("Yuksek ses bu kadar saniye surerse SHUT UP hemen gelir."));
	TAutoConsoleVariable<float> CVarSusBeklemeSn(TEXT("mahzen.SusBeklemeSn"), 15.0f,
		TEXT("Iki SHUT UP arasindaki en az bekleme (sn)."));
	TAutoConsoleVariable<float> CVarSusSeviye(TEXT("mahzen.SusSeviye"), 1.0f,
		TEXT("SHUT UP ve patlama ses seviyesi (0-1+). Ayarlar menusundeki jumpscare ses seviyesiyle (mahzen.JsSesSeviyesi) CARPILIR."));
	TAutoConsoleVariable<float> CVarSusPatlamaGecikme(TEXT("mahzen.SusPatlamaGecikme"), 0.55f,
		TEXT("Bagirmadan kac saniye sonra patlama (sn)."));
	TAutoConsoleVariable<int32> CVarSusHerMod(TEXT("mahzen.SusHerMod"), 0,
		TEXT("TEST: 1 = Agresif olmasa da (her modda) mikrofon dinlenir. Shipping'de yok sayilir."));

	float JsSesCarpaniOku()
	{
		const IConsoleVariable* CV = IConsoleManager::Get().FindConsoleVariable(TEXT("mahzen.JsSesSeviyesi"));
		return CV ? FMath::Clamp(CV->GetFloat(), 0.f, 1.f) : 1.f;
	}
}

bool UKizSesSistemi::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* W = Cast<UWorld>(Outer);
	return W && W->IsGameWorld() && W->GetNetMode() != NM_DedicatedServer;
}

TStatId UKizSesSistemi::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UKizSesSistemi, STATGROUP_Tickables);
}

void UKizSesSistemi::Deinitialize()
{
	MikKapat();
	Super::Deinitialize();
}

bool UKizSesSistemi::KahkahaCaliyorMu() const
{
	return AktifKahkaha.IsValid() && AktifKahkaha->IsPlaying();
}

float UKizSesSistemi::HassasiyettenEsikDb(float Hassasiyet)
{
	// 0 = -22 dBFS (yalnız yüksek ses), 0.5 = -37 dBFS (normal konuşma), 1 = -52 dBFS (fısıltı).
	return FMath::Lerp(-22.f, -52.f, FMath::Clamp(Hassasiyet, 0.f, 1.f));
}

USoundBase* UKizSesSistemi::SesYukle(const TCHAR* Ad) const
{
	return LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Audio/Kiz/%s.%s"), Ad, Ad));
}

void UKizSesSistemi::SesleriYukle()
{
	if (bSeslerYuklendi)
	{
		return;
	}
	bSeslerYuklendi = true;
	for (int32 I = 1; I <= 8; ++I)
	{
		if (USoundBase* S = SesYukle(*FString::Printf(TEXT("Kahkaha_%d"), I)))
		{
			KahkahaSesleri.Add(S);
		}
	}
	SusBagir = SesYukle(TEXT("Sus_Bagir"));
	SusPatlama = SesYukle(TEXT("Sus_Patlama"));
	UE_LOG(LogTemp, Log, TEXT("KizSes: sesler yuklendi: kahkaha=%d, sus=%d, patlama=%d (eksikse Content/Audio/Kiz kontrol et)"),
		KahkahaSesleri.Num(), SusBagir ? 1 : 0, SusPatlama ? 1 : 0);
}

AMyCharacter* UKizSesSistemi::KizBul(const APawn* Oyuncu) const
{
	UWorld* W = GetWorld();
	if (!W || !Oyuncu)
	{
		return nullptr;
	}
	AMyCharacter* En = nullptr;
	float EnMesafe = TNumericLimits<float>::Max();
	for (TActorIterator<AMyCharacter> It(W); It; ++It)
	{
		const float D = FVector::DistSquared(It->GetActorLocation(), Oyuncu->GetActorLocation());
		if (D < EnMesafe)
		{
			EnMesafe = D;
			En = *It;
		}
	}
	return En;
}

bool UKizSesSistemi::ModAgresifMi(const AMyCharacter* Kiz) const
{
#if !UE_BUILD_SHIPPING
	if (CVarSusHerMod.GetValueOnGameThread() > 0)
	{
		return true;
	}
#endif
	if (!Kiz)
	{
		return false;
	}
	// Mod, kızın Blueprint'indeki `GuncelModAdi` metninden okunur (AModAtmosferi ile aynı yol).
	const FStrProperty* P = FindFProperty<FStrProperty>(Kiz->GetClass(), TEXT("GuncelModAdi"));
	if (!P)
	{
		return false;
	}
	return P->GetPropertyValue_InContainer(Kiz).Equals(TEXT("Agresif"), ESearchCase::IgnoreCase);
}

void UKizSesSistemi::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld* W = GetWorld();
	APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
	APawn* Oyuncu = PC ? PC->GetPawn() : nullptr;
	const bool bAktif = Oyuncu && !Oyuncu->IsHidden() && !UOyunSonu::Aktif() && !UOyunDurumu::BeklemedeMi() && !ADisMekanYonetici::Bekliyor(GetWorld());
	AMyCharacter* Kiz = bAktif ? KizBul(Oyuncu) : nullptr;

	if (bAktif && Kiz)
	{
		KahkahaGuncelle(DeltaTime, Oyuncu, Kiz);
	}
	else if (bKizYaricapta)
	{
		bKizYaricapta = false;
		if (UAudioComponent* A = AktifKahkaha.Get())
		{
			A->FadeOut(0.8f, 0.f);
		}
	}

	HaritaAmbiyansiGuncelle(DeltaTime, bAktif ? Kiz : nullptr);

	const bool bAgresif = bAktif && ModAgresifMi(Kiz);
	const bool bAskida = !Kiz || Kiz->JumpscareAktifMi();   // jumpscare sırasında konuşma sayılmaz (oyun sesi mikrofona sızabilir)
	MikGuncelle(DeltaTime, bAgresif, bAskida);
}

// ---------------------------------------------------------------------------------------------------------------------
// HARİTA AMBİYANSI (AAmbientSound aktörleri): moda göre açılıp kapanır
// ---------------------------------------------------------------------------------------------------------------------

void UKizSesSistemi::HaritaAmbiyansiGuncelle(float Dt, const AMyCharacter* Kiz)
{
	if (CVarAmbiyansModKapisi.GetValueOnGameThread() <= 0)
	{
		return;
	}
	AmbiyansKontrolBekle -= Dt;
	if (AmbiyansKontrolBekle > 0.f)
	{
		return;
	}
	AmbiyansKontrolBekle = 0.5f;
	UWorld* W = GetWorld();
	if (!W)
	{
		return;
	}
	// Mod: Hayalet = hepsi kapalı, Takipçi = yaklaşık yarısı, Agresif = hepsi. Kız yoksa (menü/ölü) dokunma.
	FString Mod;
	if (Kiz)
	{
		if (const FStrProperty* P = FindFProperty<FStrProperty>(Kiz->GetClass(), TEXT("GuncelModAdi")))
		{
			Mod = P->GetPropertyValue_InContainer(Kiz);
		}
	}
	if (Mod.IsEmpty())
	{
		return;
	}
	const bool bHayalet = Mod.Equals(TEXT("Hayalet"), ESearchCase::IgnoreCase);
	const bool bAgresif = Mod.Equals(TEXT("Agresif"), ESearchCase::IgnoreCase);
	for (TActorIterator<AAmbientSound> It(W); It; ++It)
	{
		UAudioComponent* A = It->GetAudioComponent();
		if (!A || !A->Sound || It->GetActorNameOrLabel().Contains(TEXT("Nabiz")) || It->GetActorNameOrLabel().Contains(TEXT("FonSesi")))   // nabız ve sabit fon sesi kendi mantığıyla yönetilir
		{
			continue;
		}
		// Takipçi'de hangi aktörlerin kalacağı sabit (ada göre karma): her oyunda aynı yarısı.
		const bool bTakipciyeUygun = (GetTypeHash(It->GetFName()) % 2) == 0;
		// Hedef seviye: Agresif tam, Takipçi'de uygun yarı tam (diğerleri sessiz), Hayalet'te hepsi kısık.
		// Değişim yavaş (mahzen.AmbiyansGecisSn): moddan moda ses aniden kesilmez/patlamaz.
		const float HedefSeviye = bAgresif ? 1.0f
			: (bHayalet ? FMath::Clamp(CVarAmbiyansHayaletSeviye.GetValueOnGameThread(), 0.f, 1.f)
				: (bTakipciyeUygun ? 1.0f : 0.0f));
		const float GecisSn = FMath::Max(0.5f, CVarAmbiyansGecisSn.GetValueOnGameThread());
		const FObjectKey Anahtar(A);
		const float* Onceki = AmbiyansSeviyeleri.Find(Anahtar);
		const bool bDegisti = !Onceki || !FMath::IsNearlyEqual(*Onceki, HedefSeviye);
		const bool bOlmali = HedefSeviye > 0.f;
		const bool bCaliyor = A->IsPlaying();
		if (bOlmali && !bCaliyor)
		{
			A->FadeIn(GecisSn, HedefSeviye);
		}
		else if (!bOlmali && bCaliyor)
		{
			A->FadeOut(GecisSn, 0.f);
		}
		else if (bDegisti && bOlmali)
		{
			A->AdjustVolume(GecisSn, HedefSeviye);
		}
		AmbiyansSeviyeleri.Add(Anahtar, HedefSeviye);
	}
}

// ---------------------------------------------------------------------------------------------------------------------
// KAHKAHA
// ---------------------------------------------------------------------------------------------------------------------

void UKizSesSistemi::KahkahaGuncelle(float Dt, APawn* Oyuncu, AMyCharacter* Kiz)
{
	const float R = FMath::Max(100.f, CVarKahkahaYaricap.GetValueOnGameThread());
	const float D = FVector::Dist(Kiz->GetActorLocation(), Oyuncu->GetActorLocation());
	const bool bUygun = CVarKahkaha.GetValueOnGameThread() > 0 && !Kiz->IsHidden() && !Kiz->JumpscareAktifMi() && SusSogumaKalan <= 0.f;
	const bool bIcinde = bUygun && D <= (bKizYaricapta ? R * 1.25f : R);   // histerezis: sınırda titremesin

	if (bIcinde)
	{
		if (!bKizYaricapta)
		{
			bKizYaricapta = true;
			KahkahaBekle = 0.7f;   // girer girmez değil, kısa bir tedirginlikten sonra
			UE_LOG(LogTemp, Log, TEXT("KizSes: kiz yaricapa girdi (%.0f cm <= %.0f cm)"), D, R);
		}
		KahkahaBekle -= Dt;
		if (KahkahaBekle <= 0.f && !(AktifKahkaha.IsValid() && AktifKahkaha->IsPlaying()))
		{
			KahkahaCal(false);
			KahkahaBekle = FMath::FRandRange(2.5f, 5.0f);   // klip bittikten sonraki boşluk
		}
	}
	else if (bKizYaricapta)
	{
		bKizYaricapta = false;
		if (UAudioComponent* A = AktifKahkaha.Get())
		{
			A->FadeOut(1.2f, 0.f);   // yarıçaptan çıkınca kahkaha yumuşakça söner
		}
	}
}

void UKizSesSistemi::KahkahaCal(bool bZorla)
{
	SesleriYukle();
	UWorld* W = GetWorld();
	APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
	APawn* Oyuncu = PC ? PC->GetPawn() : nullptr;
	if (!Oyuncu || KahkahaSesleri.Num() == 0)
	{
		if (bZorla)
		{
			UE_LOG(LogTemp, Display, TEXT("KizSes: kahkaha calinamadi (oyuncu yok ya da Content/Audio/Kiz/Kahkaha_* yok)"));
		}
		return;
	}

	int32 Sec = FMath::RandRange(0, KahkahaSesleri.Num() - 1);
	if (KahkahaSesleri.Num() > 1 && Sec == SonKahkaha)
	{
		Sec = (Sec + 1) % KahkahaSesleri.Num();   // art arda aynı kahkaha yok
	}
	SonKahkaha = Sec;
	const float Seviye = CVarKahkahaSeviye.GetValueOnGameThread() * JsSesCarpaniOku();
	USoundBase* Ses = KahkahaSesleri[Sec];

	AMyCharacter* Kiz = KizBul(Oyuncu);
	UAudioComponent* Bilesen = nullptr;
	if (Kiz && !Kiz->IsHidden())
	{
		// Kızın GERÇEK konumundan (mesafe sıkıştırılmaz): oyuncu kulaklıkta kızı duyduğu yönde hisseder.
		Bilesen = UAudioFunctionLibrary::PlaySoundFromWorldDirection(W, Ses, Kiz->GetActorLocation() + FVector(0.f, 0.f, 70.f), Seviye,
			0.f, 10000.f, 1.f, 1500.f, FMath::FRandRange(0.95f, 1.05f), true, true);
	}
	else
	{
		Bilesen = UAudioFunctionLibrary::PlayDirectionalSound(W, Ses, -35.f, 150.f, Seviye);
	}
	AktifKahkaha = Bilesen;
	UE_LOG(LogTemp, Log, TEXT("KizSes: kahkaha %d/%d (%s, kiz mesafesi=%.0f cm, seviye=%.2f) -> %s"), Sec + 1, KahkahaSesleri.Num(), *Ses->GetName(),
		Kiz ? FVector::Dist(Kiz->GetActorLocation(), Oyuncu->GetActorLocation()) : -1.f, Seviye, Bilesen ? TEXT("calindi") : TEXT("calinmadi"));
}

// ---------------------------------------------------------------------------------------------------------------------
// SHUT UP
// ---------------------------------------------------------------------------------------------------------------------

void UKizSesSistemi::SusSesiCal()
{
	SesleriYukle();
	UWorld* W = GetWorld();
	if (!W || !SusBagir)
	{
		UE_LOG(LogTemp, Display, TEXT("KizSes: SHUT UP calinamadi (Content/Audio/Kiz/Sus_Bagir yok)"));
		return;
	}
	// Sağdan ya da soldan: art arda aynı tarafa gelmesin diye çoğunlukla dönüşümlü.
	bSusSagda = FMath::FRand() < 0.75f ? !bSusSagda : bSusSagda;
	const float Aci = (bSusSagda ? 1.f : -1.f) * FMath::FRandRange(72.f, 105.f);
	const float Seviye = CVarSusSeviye.GetValueOnGameThread() * JsSesCarpaniOku();

	UAudioFunctionLibrary::PlayDirectionalSound(W, SusBagir, Aci, 60.f, Seviye, 0.f, 1.f, true, false);
	if (AktifKahkaha.IsValid())
	{
		AktifKahkaha->FadeOut(0.15f, 0.f);   // bağırış kahkahanın üstüne binmesin
	}

	if (SusPatlama)
	{
		const float Gecikme = FMath::Max(0.f, CVarSusPatlamaGecikme.GetValueOnGameThread());
		TWeakObjectPtr<UKizSesSistemi> Zayif(this);
		FTimerHandle Tutamac;
		W->GetTimerManager().SetTimer(Tutamac, FTimerDelegate::CreateWeakLambda(this, [Zayif, Aci, Seviye]()
		{
			if (UKizSesSistemi* S = Zayif.Get())
			{
				UAudioFunctionLibrary::PlayDirectionalSound(S->GetWorld(), S->SusPatlama, Aci, 90.f, Seviye * 0.9f, 0.f, 1.f, true, false);
			}
		}), FMath::Max(0.01f, Gecikme), false);
	}
	UE_LOG(LogTemp, Log, TEXT("KizSes: SHUT UP (%s, aci=%.0f, seviye=%.2f)"), bSusSagda ? TEXT("sag") : TEXT("sol"), Aci, Seviye);
}

bool UKizSesSistemi::MikAc()
{
#if PLATFORM_WINDOWS
	FModuleManager::Get().LoadModule(TEXT("AudioCaptureWasapi"));   // Windows yakalama fabrikasını kaydeder
#endif
	TUniquePtr<Audio::FAudioCapture> Yeni = MakeUnique<Audio::FAudioCapture>();
	Audio::FAudioCaptureDeviceParams Param;   // varsayılan mikrofon
	TSharedRef<FMikOlcum, ESPMode::ThreadSafe> O = Olcum;
	Audio::FOnAudioCaptureFunction Geri = [O](const void* Ses, int32 Cerceve, int32 Kanal, int32 /*Hz*/, double /*Zaman*/, bool /*Tasma*/)
	{
		// Yakalama iş parçacığı: yalnız anlık RMS ölçülür (dBFS). Ses SAKLANMAZ ve hiçbir yere GÖNDERİLMEZ.
		const float* S = static_cast<const float*>(Ses);
		const int32 N = Cerceve * Kanal;
		if (!S || N <= 0)
		{
			return;
		}
		double Toplam = 0.0;
		for (int32 I = 0; I < N; ++I)
		{
			Toplam += static_cast<double>(S[I]) * static_cast<double>(S[I]);
		}
		const float Rms = FMath::Sqrt(static_cast<float>(Toplam / N));
		O->RmsDb.store(Rms > 1e-6f ? 20.f * FMath::LogX(10.f, Rms) : -100.f);
		O->CerceveSayisi.fetch_add(1);
	};

	if (!Yeni->OpenAudioCaptureStream(Param, MoveTemp(Geri), 1024))
	{
		UE_LOG(LogTemp, Warning, TEXT("KizSes: mikrofon acilamadi (cihaz yok ya da Windows gizlilik ayari engelliyor); 10 sn sonra tekrar denenecek"));
		return false;
	}
	if (!Yeni->StartStream())
	{
		Yeni->CloseStream();
		UE_LOG(LogTemp, Warning, TEXT("KizSes: mikrofon akisi baslatilamadi"));
		return false;
	}
	Olcum->RmsDb.store(-100.f);
	Mik = MoveTemp(Yeni);
	UE_LOG(LogTemp, Log, TEXT("KizSes: mikrofon ACILDI (yalniz anlik ses siddeti olculur; kayit ve gonderim YOK)"));
	return true;
}

void UKizSesSistemi::MikKapat()
{
	if (Mik.IsValid())
	{
		Mik->StopStream();
		Mik->CloseStream();
		Mik.Reset();
		UE_LOG(LogTemp, Log, TEXT("KizSes: mikrofon KAPATILDI"));
	}
	Olcum->RmsDb.store(-100.f);
	SonDb = -100.f;
}

void UKizSesSistemi::MikTestBaslat(float Saniye)
{
	MikTestKalan = FMath::Clamp(Saniye, 1.f, 30.f);
	MikTestLog = 0.f;
	UE_LOG(LogTemp, Display, TEXT("KizSes: mikrofon testi %.0f sn (konus, sonra sus: seviyeleri izle; esik=%.1f dB)"), MikTestKalan, HassasiyettenEsikDb(CVarMikHassasiyet.GetValueOnGameThread()));
}

void UKizSesSistemi::MikGuncelle(float Dt, bool bAgresif, bool bAskida)
{
	UWorld* W = GetWorld();
	if (!W)
	{
		return;
	}
	const bool bTest = MikTestKalan > 0.f;
	const bool bIzin = CVarMikAlgila.GetValueOnGameThread() > 0;
	const bool bIstek = (bAgresif && bIzin) || bTest;

	if (!bIstek)
	{
		if (Mik.IsValid())
		{
			MikKapat();
		}
		bModAktif = false;
		KonusmaSure = SessizSure = YuksekSure = 0.f;
		return;
	}

	if (!bModAktif)
	{
		bModAktif = true;
		ModGirisZamani = W->GetTimeSeconds();
		KonusmaSure = SessizSure = YuksekSure = 0.f;
	}
	if (!Mik.IsValid())
	{
		MikYenidenDeneme -= Dt;
		if (MikYenidenDeneme <= 0.f && !MikAc())
		{
			MikYenidenDeneme = 10.f;
		}
		return;
	}

	// Ölçüm yumuşatma: hızlı yükselir, yavaş düşer (kısa nefesler/duraklamalar tek karelik düşüş yapmasın).
	const float Ham = Olcum->RmsDb.load();
	SonDb = FMath::Max(Ham, SonDb - 40.f * Dt);

	const float Esik = HassasiyettenEsikDb(CVarMikHassasiyet.GetValueOnGameThread());
	if (bTest)
	{
		MikTestKalan -= Dt;
		MikTestLog -= Dt;
		if (MikTestLog <= 0.f)
		{
			MikTestLog = 0.25f;
			UE_LOG(LogTemp, Display, TEXT("KizSes mik: %6.1f dB  esik %6.1f dB  %s  (cerceve=%d)"), SonDb, Esik,
				SonDb > Esik + CVarSusYuksekFark.GetValueOnGameThread() ? TEXT("YUKSEK") : (SonDb > Esik ? TEXT("konusuyor") : TEXT("sessiz")),
				Olcum->CerceveSayisi.load());
		}
	}
	if (!bAgresif || !bIzin)
	{
		return;   // test dışında tetikleme yok
	}

	// SHUT UP tespiti (yalnız Agresif mod)
	if (W->GetTimeSeconds() - ModGirisZamani < 2.5f)
	{
		return;   // moda giriş payı
	}
	SusSogumaKalan -= Dt;
	if (bAskida || SusSogumaKalan > 0.f)
	{
		KonusmaSure = YuksekSure = SessizSure = 0.f;
		return;
	}
	const bool bKonusuyor = SonDb > Esik;
	const bool bYuksek = SonDb > Esik + CVarSusYuksekFark.GetValueOnGameThread();
	if (bKonusuyor)
	{
		KonusmaSure += Dt;
		SessizSure = 0.f;
	}
	else
	{
		SessizSure += Dt;
		if (SessizSure > 0.8f)
		{
			KonusmaSure = 0.f;   // 0.8 sn'den uzun sessizlik konuşmayı bitirir; daha kısa duraklamalar sayılmaz
		}
	}
	YuksekSure = bYuksek ? YuksekSure + Dt : 0.f;

	if (KonusmaSure >= CVarSusKonusmaSn.GetValueOnGameThread() || YuksekSure >= CVarSusYuksekSn.GetValueOnGameThread())
	{
		SusSesiCal();
		SusSogumaKalan = FMath::Max(1.f, CVarSusBeklemeSn.GetValueOnGameThread());
		KonusmaSure = YuksekSure = SessizSure = 0.f;
	}
}

void UKizSesSistemi::DurumYaz() const
{
	UWorld* W = GetWorld();
	APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
	APawn* Oyuncu = PC ? PC->GetPawn() : nullptr;
	AMyCharacter* Kiz = KizBul(Oyuncu);
	UE_LOG(LogTemp, Display, TEXT("=== KizSes durum ==="));
	UE_LOG(LogTemp, Display, TEXT("oyuncu=%s gizli=%d | OyunSonu.Aktif=%d | BeklemedeMi=%d"), *GetNameSafe(Oyuncu), Oyuncu ? Oyuncu->IsHidden() : -1,
		UOyunSonu::Aktif() ? 1 : 0, UOyunDurumu::BeklemedeMi() ? 1 : 0);
	UE_LOG(LogTemp, Display, TEXT("kiz=%s gizli=%d jumpscare=%d mesafe=%.0f mod-agresif=%d"), *GetNameSafe(Kiz), Kiz ? Kiz->IsHidden() : -1,
		Kiz && Kiz->JumpscareAktifMi() ? 1 : 0, (Kiz && Oyuncu) ? FVector::Dist(Kiz->GetActorLocation(), Oyuncu->GetActorLocation()) : -1.f, ModAgresifMi(Kiz) ? 1 : 0);
	UE_LOG(LogTemp, Display, TEXT("kahkaha: yaricapta=%d bekle=%.1f aktif-calıyor=%d | yaricap=%.0f"), bKizYaricapta ? 1 : 0, KahkahaBekle,
		AktifKahkaha.IsValid() && AktifKahkaha->IsPlaying() ? 1 : 0, CVarKahkahaYaricap.GetValueOnGameThread());
	UE_LOG(LogTemp, Display, TEXT("mik: acik=%d mod-aktif=%d db=%.1f esik=%.1f konusma=%.1f yuksek=%.1f soguma=%.1f | MikAlgila=%d"), Mik.IsValid() ? 1 : 0, bModAktif ? 1 : 0,
		SonDb, HassasiyettenEsikDb(CVarMikHassasiyet.GetValueOnGameThread()), KonusmaSure, YuksekSure, SusSogumaKalan, CVarMikAlgila.GetValueOnGameThread());
	UE_LOG(LogTemp, Display, TEXT("sesler: kahkaha=%d sus=%d patlama=%d"), KahkahaSesleri.Num(), SusBagir ? 1 : 0, SusPatlama ? 1 : 0);
}

#if !UE_BUILD_SHIPPING
// TEST KOMUTLARI (yalnız non-shipping)
static FAutoConsoleCommandWithWorld GKizSesDurumKomutu(TEXT("mahzen.KizSesDurum"),
	TEXT("Kahkaha ve SHUT UP sisteminin o anki durumunu log'a yazar (tani)."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* W)
	{
		if (const UKizSesSistemi* S = W ? W->GetSubsystem<UKizSesSistemi>() : nullptr)
		{
			S->DurumYaz();
		}
	}));

static FAutoConsoleCommandWithWorld GKahkahaTestKomutu(TEXT("mahzen.KahkahaTest"),
	TEXT("Bir kahkaha calar (kiz varsa onun konumundan, yoksa onunde-solunda 150 cm)."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* W)
	{
		if (UKizSesSistemi* S = W ? W->GetSubsystem<UKizSesSistemi>() : nullptr)
		{
			S->KahkahaCal(true);
		}
	}));

static FAutoConsoleCommandWithWorld GSusTestKomutu(TEXT("mahzen.SusTest"),
	TEXT("SHUT UP + patlamayi simdi calar (sag ya da sol)."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* W)
	{
		if (UKizSesSistemi* S = W ? W->GetSubsystem<UKizSesSistemi>() : nullptr)
		{
			S->SusSesiCal();
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GMikTestKomutu(TEXT("mahzen.MikTest"),
	TEXT("mahzen.MikTest [sn]: mikrofonu sn saniye acar, 4 Hz anlik dB ve esigi log'a yazar (kalibrasyon). Mod fark etmez, tetikleme yok."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* W)
	{
		if (UKizSesSistemi* S = W ? W->GetSubsystem<UKizSesSistemi>() : nullptr)
		{
			S->MikTestBaslat(Args.Num() > 0 ? FCString::Atof(*Args[0]) : 5.f);
		}
	}));
#endif
