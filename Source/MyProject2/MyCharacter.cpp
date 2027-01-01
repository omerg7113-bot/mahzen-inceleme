
// Fill out your copyright notice in the Description page of Project Settings.

#include "MyCharacter.h"
#include "TimerManager.h"
#include "KarakolDava.h"
#include "Components/CapsuleComponent.h"
#include "OyunDestek.h"
#include "Navigation/PathFollowingComponent.h"
#include "Net/UnrealNetwork.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystem.h"
#include "Particles/ParticleSystemComponent.h"
#include "AIController.h"
#include "BrainComponent.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "Engine/TargetPoint.h"
#include "EngineUtils.h"
#include "Math/UnrealMathUtility.h"
#include "Engine/GameViewportClient.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraShakeBase.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/ArrowComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Sound/SoundBase.h"
#include "Components/WidgetComponent.h"
#include "Components/AudioComponent.h"
#include "UObject/UObjectIterator.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Animation/AnimSequenceBase.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Kismet/KismetMathLibrary.h"
#include "MahzenAyar.h"
#include "OyunDurumu.h"
#include "OyunSonu.h"
#include "Sound/SoundBase.h"
#include "HAL/IConsoleManager.h"
#include "EtkilesimSunucu.h"
#include "KizHedefSecici.h"
#include "HalusinasyonBileseni.h"
#include "UObject/UnrealType.h"
#include "GameFramework/PlayerController.h"
#include "MahzenJumpscareAyar.h"
#include "KizAnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Misc/App.h"
#include "Components/DirectionalLightComponent.h"
#include "Curves/CurveVector.h"
#include "Curves/CurveFloat.h"
#include "AudioDevice.h"
#include "AudioDeviceHandle.h"

// TEST: 1 = jumpscare sürekli döngüde oynar (ölüm ekranı yok). Varsayılan 0; Shipping'de her zaman kapalı.
static TAutoConsoleVariable<int32> CVarJumpscareDongu(
	TEXT("mahzen.JumpscareDongu"), 0,
	TEXT("1: jumpscare oyun acilinca baslar ve surekli tekrar eder (test), 0: normal oyun (varsayilan). Shipping'de hep 0."));

// Test döngüsü açık mı? Shipping derlemede CVar ne olursa olsun HER ZAMAN false (yanlışlıkla açık kalamaz).
static bool JumpscareDonguAcikMi()
{
#if UE_BUILD_SHIPPING
	return false;
#else
	return CVarJumpscareDongu.GetValueOnGameThread() > 0;
#endif
}

// TEST döngüsünde jumpscare bittikten (yere düşme dahil) sonra bir sonrakine kadar bekleme; bu sürede oyun normal akar.
static TAutoConsoleVariable<float> CVarJumpscareDonguAra(
	TEXT("mahzen.JumpscareDonguAra"), 5.0f,
	TEXT("Test dongusunde jumpscare bitince yenisine kadar bekleme (sn). Bu sirada oyun normal akar."));

// Jumpscare görünüm katmanı (siluet, alttan ışık, hit-stop, dolly zoom, gözler, saç dalgası, seçici renk, DOF): 0 = hepsi kapalı.
static TAutoConsoleVariable<int32> CVarJsGorunum(
	TEXT("mahzen.JsGorunum"), 1,
	TEXT("1: jumpscare gorunum katmani acik (siluet, hit-stop, dolly zoom, gozler, secici renk...), 0: kapali."));

// Erişilebilirlik: kamera sarsıntısı çarpanı ve ışık titremesini azaltma (ayarlar menüsüne bağlanabilir).
static TAutoConsoleVariable<float> CVarJsSarsinti(
	TEXT("mahzen.JsSarsintiCarpani"), 1.0f,
	TEXT("Jumpscare kamera sarsintisi carpani (0 = sarsinti yok, 1 = normal)."));
// Erişilebilirlik: jumpscare seslerinin seviye çarpanı (ayarlar menüsü: "Jumpscare ses seviyesi"). 1 = değişmez.
static TAutoConsoleVariable<float> CVarJsSesSeviyesi(
	TEXT("mahzen.JsSesSeviyesi"), 1.0f,
	TEXT("Jumpscare seslerinin seviye carpani (0-1). Ayarlar menusundeki 'Jumpscare ses seviyesi' bunu yazar."));

static float JsSesCarpani()
{
	return FMath::Clamp(CVarJsSesSeviyesi.GetValueOnGameThread(), 0.0f, 1.0f);
}

// Sesi ani kesmek yerine kısa bir fade-out ile kapatır (Sure <= 0: eski davranış, ani Stop).
static void SesiSondur(UAudioComponent* Ses, float Sure)
{
	if (!Ses)
	{
		return;
	}
	if (Sure > 0.01f && Ses->IsPlaying())
	{
		Ses->FadeOut(Sure, 0.0f);
	}
	else
	{
		Ses->Stop();
	}
}

static TAutoConsoleVariable<int32> CVarJsTitremeAzalt(
	TEXT("mahzen.JsTitremeAzalt"), 0,
	TEXT("1: jumpscare oncesi fener/isik titremesi yok (fotosensitivite)."));

static TAutoConsoleVariable<int32> CVarFlasAzalt(
	TEXT("mahzen.FlasAzalt"), 0,
	TEXT("1: jumpscare tek flasa iner, isik gecisleri yumusar (fotosensitivite). Ayarlar menusu de bunu kalici yazar."));

void AMyCharacter::FlasAzaltAyarla(bool bAzalt)
{
	if (GConfig)
	{
		GConfig->SetBool(TEXT("Mahzen"), TEXT("FlasAzalt"), bAzalt, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
	CVarFlasAzalt->Set(bAzalt ? 1 : 0, ECVF_SetByConsole);
}

bool AMyCharacter::FlasAzaltMi()
{
	bool bAyar = false;
	if (GConfig)
	{
		GConfig->GetBool(TEXT("Mahzen"), TEXT("FlasAzalt"), bAyar, GGameUserSettingsIni);
	}
	return bAyar || CVarFlasAzalt.GetValueOnGameThread() > 0;
}

AMyCharacter::AMyCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AMyCharacter::DonguZamanla(float Gecikme)
{
	GetWorldTimerManager().SetTimer(DonguTimerHandle, [this]()
	{
		if (!IsValid(this) || !JumpscareDonguAcikMi())
		{
			return;
		}
		// Ana menüdeyken oynatma; oyun başlayınca (Oynanış kipi) başla.
		if (!UOyunDurumu::OynanisKipindeMi())
		{
			DonguZamanla(1.0f);
			return;
		}
		JumpscareBaslat();
	}, FMath::Max(0.1f, Gecikme), false);
}

void AMyCharacter::BeginPlay()
{
	Super::BeginPlay();

	// TEST: jumpscare'i sürekli oynat (izlemek için). Kapatmak için konsola `mahzen.JumpscareDongu 0`.
	if (JumpscareDonguAcikMi() && HasAuthority())
	{
		DonguZamanla(4.0f);
	}
}

static FString KizModAdiOku(const AActor* Kiz);

// --- Takipçi modu: görünce kovala + uzak kalma (08.12) ---
// Kızın Blueprint'indeki görüş, "Takipçi yalnız kendi katını duyar" kuralına takılıyor (AdayMenzilde): merdiven boşluğunda oyuncuyu açıkça
// görüp kovalamıyor, eski hedefle gidip gelerek salınıyordu (kayıt 337-343 sn). Burada kat kuralı olmadan, koni + engelsiz bakış ile
// görüş yeniden hesaplanır ve BP'nin kendi bayrakları yazılır; yürümeyi BP'nin MoveToLocation akışı sürdürür.
namespace
{
	void KizBoolYaz(AActor* A, const TCHAR* Ad, bool V)
	{
		if (const FBoolProperty* P = CastField<FBoolProperty>(A->GetClass()->FindPropertyByName(Ad))) { P->SetPropertyValue_InContainer(A, V); }
	}

	void KizSayiYaz(AActor* A, const TCHAR* Ad, double V)
	{
		const FProperty* P = A->GetClass()->FindPropertyByName(Ad);
		if (const FDoubleProperty* D = CastField<FDoubleProperty>(P)) { D->SetPropertyValue_InContainer(A, V); }
		else if (const FFloatProperty* F = CastField<FFloatProperty>(P)) { F->SetPropertyValue_InContainer(A, static_cast<float>(V)); }
	}

	double KizSayiOku(const AActor* A, const TCHAR* Ad)
	{
		const FProperty* P = A->GetClass()->FindPropertyByName(Ad);
		if (const FDoubleProperty* D = CastField<FDoubleProperty>(P)) { return D->GetPropertyValue_InContainer(A); }
		if (const FFloatProperty* F = CastField<FFloatProperty>(P)) { return F->GetPropertyValue_InContainer(A); }
		return 0.0;
	}

	bool KizBoolOku(const AActor* A, const TCHAR* Ad)
	{
		const FBoolProperty* P = CastField<FBoolProperty>(A->GetClass()->FindPropertyByName(Ad));
		return P && P->GetPropertyValue_InContainer(A);
	}

	void KizTamYaz(AActor* A, const TCHAR* Ad, int32 V)
	{
		if (const FIntProperty* P = CastField<FIntProperty>(A->GetClass()->FindPropertyByName(Ad))) { P->SetPropertyValue_InContainer(A, V); }
	}

	int32 KizTamOku(const AActor* A, const TCHAR* Ad)
	{
		const FIntProperty* P = CastField<FIntProperty>(A->GetClass()->FindPropertyByName(Ad));
		return P ? P->GetPropertyValue_InContainer(A) : 0;
	}

	// 26.12: "kız az görünüyor, kaçmak çok kolay" dönütleri. Hepsi Zor'daki değerler; zorluk çarpanı hızlara uygulanır. Oyuncu yürüyüşü 300 cm/sn.
	TAutoConsoleVariable<int32> CVarKizSaldirgan(TEXT("mahzen.KizSaldirgan"), 1, TEXT("1: saldirgan kiz (hiz, yaklasma, siluet), 0: eski davranis."));
	TAutoConsoleVariable<float> CVarKizHizTakipci(TEXT("mahzen.KizHizTakipci"), 245.f, TEXT("Takipci modunda oyuncuyu gorurken hiz (cm/sn)."));
	TAutoConsoleVariable<float> CVarKizHizAgresif(TEXT("mahzen.KizHizAgresif"), 275.f, TEXT("Agresif modda oyuncuyu gorurken hiz (cm/sn). Oyuncu 300."));
	// 31.12: "kizdan kacmak cok zor" donutu. Eski degerler: Takipci 280, Agresif 335, Devriye 200, AgresifArama 260, AgresifYakin 700, iz 3 sn, pay yok, tavan yok.
	TAutoConsoleVariable<float> CVarKizHizTavan(TEXT("mahzen.KizHizTavan"), 290.f, TEXT("Zorluk ve dava carpanlarindan sonra kizin en yuksek hizi (cm/sn). Oyuncu 300. 0 = tavan yok."));
	TAutoConsoleVariable<float> CVarKizIzSn(TEXT("mahzen.KizIzSn"), 1.5f, TEXT("Gorusten cikinca kovalama hizinda kaldigi sure (sn)."));
	TAutoConsoleVariable<float> CVarKizKacisPayi(TEXT("mahzen.KizKacisPayi"), 18.f, TEXT("Oyuncuyu kaybettikten sonra bu kadar sn oyuncunun yanina kendiliginden yonlendirilmez."));
	TAutoConsoleVariable<float> CVarKizHizDevriye(TEXT("mahzen.KizHizDevriye"), 180.f, TEXT("Takipci modunda ararken hiz (cm/sn)."));
	TAutoConsoleVariable<float> CVarKizHizAgresifArama(TEXT("mahzen.KizHizAgresifArama"), 215.f, TEXT("Agresif modda ararken hiz (cm/sn)."));
	TAutoConsoleVariable<float> CVarKizAgresifYakin(TEXT("mahzen.KizAgresifYakin"), 1000.f, TEXT("Agresif modda hedefsizken oyuncudan en cok bu kadar (cm) uzak durur. 0 = kapali."));
	TAutoConsoleVariable<float> CVarKizHayaletYakin(TEXT("mahzen.KizHayaletYakin"), 1300.f, TEXT("Hayalet modunda gezinti merkezi oyuncuya bu mesafeye (cm) cekilir. 0 = kapali."));
	TAutoConsoleVariable<float> CVarKizSiluetAra(TEXT("mahzen.KizSiluetAra"), 13.f, TEXT("Hayalet modunda oyuncunun onunde silik siluet belirmesi arasi en az sure (sn). 0 = kapali."));

	// Yakalamadan sonra bu ana (dünya saati) kadar kız oyuncuya bilerek yaklaşmaz: canlanan oyuncuya nefes payı.
	double GKizSakinBitis = -1.0;
	bool KizSakinMi(double Simdi) { return Simdi < GKizSakinBitis && GKizSakinBitis - Simdi < 60.0; }

	TAutoConsoleVariable<float> CVarKizIsinmaDk(TEXT("mahzen.KizIsinmaDk"), 4.f, TEXT("Kiz oyunun basinda yumusaktir, bu kadar dakikada tam sertlige cikar. 0 = bastan sert."));
	float KizSertlik(const UWorld* W)
	{
		const float Dk = CVarKizIsinmaDk.GetValueOnGameThread();
		return (Dk <= 0.f || !W) ? 1.f : FMath::Clamp(static_cast<float>(W->GetTimeSeconds() / (60.0 * Dk)), 0.f, 1.f);
	}

	FAutoConsoleCommandWithWorld GKizSakinKomut(TEXT("mahzen.test.kizsakin"), TEXT("Test: yakalama sonrasi nefes payini baslatir."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* W) { if (W) { GKizSakinBitis = W->GetTimeSeconds() + 35.0; } }));

	TAutoConsoleVariable<float> CVarKizBakisSn(TEXT("mahzen.KizBakisSn"), 1.1f, TEXT("Oyuncuyu yakindan (<750 cm) yeni fark edince saldirmadan once durup baktigi sure (sn). 0 = kapali."));

	float KizZorlukHizCarpani(const AActor* K)
	{
		const int32 Z = KizTamOku(K, TEXT("zorlukdereceleri"));
		return Z == 1 ? 0.88f : (Z == 2 ? 0.95f : (Z >= 4 ? 1.06f : 1.f));
	}

	FVector KizVecOku(const AActor* A, const TCHAR* Ad)
	{
		const FStructProperty* P = CastField<FStructProperty>(A->GetClass()->FindPropertyByName(Ad));
		return (P && P->Struct == TBaseStructure<FVector>::Get()) ? *P->ContainerPtrToValuePtr<FVector>(A) : FVector::ZeroVector;
	}

	/**
	 * Hedef başka kattaysa ve yol yarıda kesiliyorsa kız "en yakın nokta" diye hedefin TAM ÜSTÜNDEKİ/ALTINDAKİ odada dikiliyordu.
	 * Dönüş: 0 = yol tam (ya da aynı kat), 1 = kendi katındaki merdiven kapısına gitmeli (Gecit), 2 = merdiven kapısı kilitli, hedef ulaşılamaz.
	 */
	int32 KizKatYolu(ACharacter* K, const FVector& Hedef, FVector& Gecit)
	{
		const FVector Ben = K->GetActorLocation();
		UWorld* W = K->GetWorld();
		if (!W || FMath::Abs(Hedef.Z - (Ben.Z - 85.0)) < 190.0) { return 0; }
		FVector YolSonu = Ben;
		if (const UNavigationPath* Yol = UNavigationSystemV1::FindPathToLocationSynchronously(W, Ben - FVector(0.0, 0.0, 85.0), Hedef, K))
		{
			if (Yol->IsValid() && !Yol->IsPartial()) { return 0; }
			if (Yol->IsValid() && Yol->PathPoints.Num() > 0) { YolSonu = Yol->PathPoints.Last(); }
		}
		// Merdivenin iki ucu ve oradaki kapılar (harita sabit). Kapalı olan ilk kapının KENDİ tarafına gider; KapiAcici orada açar.
		bool bAltKapali = false, bUstKapali = false, bEv = false;
		for (TActorIterator<AActor> It(W); It; ++It)
		{
			if (!It->GetClass()->GetName().StartsWith(TEXT("bp_kap"))) { continue; }
			const FVector L = It->GetActorLocation();
			const bool bAlt = FVector::Dist2D(L, FVector(1705.0, 824.0, 0.0)) < 30.0 && L.Z < 500.0;
			const bool bUst = FVector::Dist2D(L, FVector(606.0, 825.0, 0.0)) < 30.0 && L.Z > 500.0;
			bEv |= bAlt || bUst;
			if ((!bAlt && !bUst) || KizBoolOku(*It, TEXT("bAcik"))) { continue; }
			if (!KizBoolOku(*It, TEXT("bKilidiAcildi"))) { return 2; }
			(bAlt ? bAltKapali : bUstKapali) = true;
		}
		// 31.12: asagidaki noktalar yalniz EVIN merdiveni. Diger haritalarda yolun kesildigi yere gider, zaten oradaysa birakir.
		if (!bEv) { Gecit = YolSonu; return FVector::Dist2D(YolSonu, Ben) > 130.0 ? 1 : 2; }
		const FVector AltDis(1655.0, 905.0, 356.0), AltMerdiven(1650.0, 779.0, 359.0), UstDis(665.0, 905.0, 649.0), UstMerdiven(690.0, 779.0, 649.0);
		if (Ben.Z > 600.0) { Gecit = (bUstKapali || !bAltKapali) ? UstDis : AltMerdiven; }
		else { Gecit = (bAltKapali || !bUstKapali) ? AltDis : UstMerdiven; }
		return 1;
	}

	/** Oyuncunun çevresinde (R içinde) kızın yürüyebileceği rastgele bir nokta: tam üstüne yürümesin, "yerini biliyor" hissi vermesin. */
	FVector KizYakinNokta(UWorld* W, const FVector& Merkez, float R)
	{
		FNavLocation N;
		if (UNavigationSystemV1* Nav = UNavigationSystemV1::GetCurrent(W))
		{
			for (int32 i = 0; i < 6; ++i)
			{
				if (Nav->GetRandomReachablePointInRadius(Merkez, R, N) && FMath::Abs(N.Location.Z - Merkez.Z) < 160.f) { return N.Location; }
			}
		}
		return Merkez;
	}

	void KizVecYaz(AActor* A, const TCHAR* Ad, const FVector& V)
	{
		if (const FStructProperty* P = CastField<FStructProperty>(A->GetClass()->FindPropertyByName(Ad)))
		{
			if (P->Struct == TBaseStructure<FVector>::Get()) { *P->ContainerPtrToValuePtr<FVector>(A) = V; }
		}
	}
}

void AMyCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	HayaletGorunurlukGuncelle(DeltaTime);
	KizParlaklikGuncelle();
	AgresifHizKoru();

	// 08.12: "geri geri / yan yan yürüyor" düzeltmesi. Yürüme animasyonu yalnız ileri yürüyüş; gövde hareket yönünden geç dönünce
	// (eski ayar: kontrolcü yönelimi, 250 derece/sn) kız yan veya geri kayıyordu. Yönelim ivme yönüne bağlanır, dönüş hızlanır,
	// gövde yönü ile hız yönü ayrışınca hız kısılır (dönerken kaymaz, önce döner sonra yürür).
	// Takipçi: görünce kovala (kat kuralı yok) + oyuncudan çok uzak kalma.
	if (HasAuthority() && !JumpscareAktifMi() && (KizModAdiOku(this).ToLower().Contains(TEXT("takip"))
		|| (CVarKizSaldirgan.GetValueOnGameThread() > 0 && KizModAdiOku(this).Equals(TEXT("Agresif"), ESearchCase::IgnoreCase))))
	{
		const bool bAgresifMod = KizModAdiOku(this).Equals(TEXT("Agresif"), ESearchCase::IgnoreCase);
		static TAutoConsoleVariable<int32> CVarTakipciGorus(TEXT("mahzen.KizTakipciGorus"), 1, TEXT("1: Takipci kiz oyuncuyu gorunce (kat farki olsa da) kovalar."));
		static TAutoConsoleVariable<float> CVarTakipciYakin(TEXT("mahzen.KizTakipciYakin"), 1100.f, TEXT("Takipci kiz oyuncudan bu mesafeden (cm) uzaksa hedefsizken ona dogru yuruyerek yaklasir. 0 = kapali."));
		static double SonGorusKontrol = 0.0;
		static double SonYaklasma = 0.0;
		static double SKacisBas = -1000.0;   // oyuncuyu en son gordugu an
		UWorld* Dunya = GetWorld();
		UKizHedefSecici* Secici = FindComponentByClass<UKizHedefSecici>();
		const double Simdi = Dunya ? Dunya->GetTimeSeconds() : 0.0;
		// 26.12: static zamanlar oyunlar arasında kalıyordu; yeni oyunda dünya saati 0'dan başladığı için kız, ÖNCEKİ oyunun süresi dolana kadar kimseyi görmüyordu.
		static TWeakObjectPtr<AMyCharacter> SSaatKizi;
		if (SSaatKizi.Get() != this || Simdi < SonGorusKontrol) { SSaatKizi = this; SonGorusKontrol = 0.0; SonYaklasma = 0.0; SKacisBas = -1000.0; }
		if (Dunya && Secici && !KizBoolOku(this, TEXT("OyunBittiMi")) && Simdi - SonGorusKontrol >= 0.25)
		{
			SonGorusKontrol = Simdi;
			APawn* EnYakinGorunen = nullptr;
			APawn* EnYakin = nullptr;
			float GorunenMesafe = TNumericLimits<float>::Max();
			float EnYakinMesafe = TNumericLimits<float>::Max();
			const FVector Goz = GetActorLocation() + FVector(0.f, 0.f, 60.f);
			FVector Ileri = GetActorForwardVector();
			Ileri.Z = 0.f;
			Ileri.Normalize();
			const float KosEsik = FMath::Cos(FMath::DegreesToRadians(Secici->GorusYariAciDerece));
			for (FConstPlayerControllerIterator It = Dunya->GetPlayerControllerIterator(); It; ++It)
			{
				APawn* P = It->IsValid() ? It->Get()->GetPawn() : nullptr;
				if (!P || P->IsHidden() || Secici->OyuncuOlduMu(P))
				{
					continue;
				}
				const FVector Hedef = P->GetPawnViewLocation();
				const float Mesafe = FVector::Dist(Goz, Hedef);
				if (Mesafe < EnYakinMesafe) { EnYakinMesafe = Mesafe; EnYakin = P; }
				if (Mesafe > FMath::Min(Secici->GorusMesafeCm, 3000.f) || Mesafe >= GorunenMesafe) { continue; }
				FVector Yon2D = (Hedef - Goz);
				Yon2D.Z = 0.f;
				if (!Yon2D.IsNearlyZero() && FVector::DotProduct(Ileri, Yon2D.GetSafeNormal()) < KosEsik) { continue; }
				FCollisionQueryParams QP(SCENE_QUERY_STAT(KizTakipciGorus), false, this);
				QP.AddIgnoredActor(P);
				FHitResult V;
				if (!Dunya->LineTraceSingleByChannel(V, Goz, Hedef, ECC_Visibility, QP))
				{
					GorunenMesafe = Mesafe;
					EnYakinGorunen = P;
				}
			}

			{
				// Teşhis: kovalamanın başlayıp bittiği anlar (kat farkı ve mesafe ile) -> Saved/Logs, "KizTakipci" ara.
				static bool bOncekiGordu = false;
				const bool bSimdiGordu = EnYakinGorunen != nullptr;
				if (bSimdiGordu != bOncekiGordu)
				{
					bOncekiGordu = bSimdiGordu;
					UE_LOG(LogTemp, Log, TEXT("KizTakipci: %s mesafe=%.0f kat farki z=%.0f BP-GoruyorMu=%d"), bSimdiGordu ? TEXT("GORDU") : TEXT("kaybetti"),
						bSimdiGordu ? GorunenMesafe : EnYakinMesafe, EnYakinGorunen ? EnYakinGorunen->GetActorLocation().Z - GetActorLocation().Z : 0.0,
						KizBoolOku(this, TEXT("GoruyorMu")) ? 1 : 0);
				}
			}
			const bool bMesgul = KizBoolOku(this, TEXT("TetikVar")) && !KizBoolOku(this, TEXT("KoseTahmini"));
			// 11.12: kayıtta kız oyuncuyu görürken 14 sn yerinde dikildi (mesafe 556 cm sabit). Sebep: aşağıdaki dal
			// HER KAREDE IlerlemeEnIyi'yi sıfırlıyordu -> BP'nin ilerleme (sıkışma) zaman aşımı görürken hiç dolmuyordu.
			// Artık yalnız görmenin BAŞLADIĞI anda sıfırlanır; ayrıca C++ ilerleme bekçisi var (aşağıda).
			static bool bOncekiKovalama = false;
			static FVector KovalamaSonKonum = FVector::ZeroVector;
			static double KovalamaSonIlerleme = 0.0;
			if (Simdi < KovalamaSonIlerleme) { KovalamaSonIlerleme = 0.0; bOncekiKovalama = false; }
			const bool bKovalamaBasladi = EnYakinGorunen != nullptr && !bOncekiKovalama;
			bOncekiKovalama = EnYakinGorunen != nullptr;
			if (EnYakinGorunen && CVarTakipciGorus.GetValueOnGameThread() > 0)
			{
				// Gördüğü an kovala: BP'nin kendi görüş dalıyla aynı bayraklar (yürüme/yol doğrulaması BP'de).
				KizVecYaz(this, TEXT("TetikKonum"), EnYakinGorunen->GetActorLocation());
				KizBoolYaz(this, TEXT("TetikVar"), true);
				KizBoolYaz(this, TEXT("GoruyorMu"), true);
				KizBoolYaz(this, TEXT("KoseTahmini"), false);
				KizBoolYaz(this, TEXT("Duraklatildi"), false);
				KizBoolYaz(this, TEXT("KapiyaOdaklandi"), false);
				KizSayiYaz(this, TEXT("TetikZamani"), Simdi);
				if (bKovalamaBasladi)
				{
					KizSayiYaz(this, TEXT("IlerlemeEnIyi"), 999999.0);
					KovalamaSonKonum = GetActorLocation();
					KovalamaSonIlerleme = Simdi;
				}

				// İlerleme bekçisi: görüyor, uzakta ve 2 sn'de 25 cm ilerlemediyse doğrudan oyuncuya yol bulup yürü.
				if (FVector::Dist2D(GetActorLocation(), KovalamaSonKonum) > 25.f)
				{
					KovalamaSonKonum = GetActorLocation();
					KovalamaSonIlerleme = Simdi;
				}
				else if (Simdi - KovalamaSonIlerleme > 2.0 && GorunenMesafe > 150.f)
				{
					KovalamaSonIlerleme = Simdi;
					if (AAIController* AI = Cast<AAIController>(GetController()))
					{
						const EPathFollowingRequestResult::Type Sonuc = AI->MoveToLocation(
							EnYakinGorunen->GetActorLocation(), 60.f, /*bStopOnOverlap*/ true, /*bUsePathfinding*/ true,
							/*bProjectDestinationToNavigation*/ true, /*bCanStrafe*/ false);
						UE_LOG(LogTemp, Log, TEXT("KizTakipci: gorurken takildi (mesafe %.0f), C++ MoveTo -> %s"), GorunenMesafe,
							Sonuc == EPathFollowingRequestResult::RequestSuccessful ? TEXT("yol var") :
							Sonuc == EPathFollowingRequestResult::AlreadyAtGoal ? TEXT("zaten hedefte") : TEXT("YOL YOK"));
					}
				}
				if (UCharacterMovementComponent* H = GetCharacterMovement())
				{
					const float Takip = static_cast<float>(KizSayiOku(this, TEXT("TakipHizi")));
					if (Takip > 1.f && H->MaxWalkSpeed < Takip) { H->MaxWalkSpeed = Takip; }
				}
				SonYaklasma = Simdi;
				SKacisBas = Simdi;
			}
			else if (const float YakinSinir = bAgresifMod ? CVarKizAgresifYakin.GetValueOnGameThread()
				: (CVarKizSaldirgan.GetValueOnGameThread() > 0 ? FMath::Lerp(2000.f, CVarTakipciYakin.GetValueOnGameThread(), KizSertlik(Dunya)) : CVarTakipciYakin.GetValueOnGameThread());
				YakinSinir > 0.f && Simdi - SKacisBas >= CVarKizKacisPayi.GetValueOnGameThread() && EnYakin && !bMesgul && !KizSakinMi(Simdi) && !KizBoolOku(this, TEXT("Duraklatildi"))
				&& (EnYakinMesafe > YakinSinir || (CVarKizSaldirgan.GetValueOnGameThread() > 0 && FMath::Abs(EnYakin->GetActorLocation().Z - GetActorLocation().Z) > 190.0)) && Simdi - SonYaklasma >= (bAgresifMod ? 4.0 : (CVarKizSaldirgan.GetValueOnGameThread() > 0 ? FMath::Lerp(14.0, 6.0, static_cast<double>(KizSertlik(Dunya))) : 8.0)))
			{
				// Çok uzak kaldı ve hedefi yok: oyuncunun olduğu yere doğru yürü (görürse yukarıdaki dal kovalamayı alır).
				SonYaklasma = Simdi;
				FVector Gecit;
				const int32 KatYolu = CVarKizSaldirgan.GetValueOnGameThread() > 0 ? KizKatYolu(this, EnYakin->GetActorLocation() - FVector(0.0, 0.0, 90.0), Gecit) : 0;
				if (KatYolu != 2)
				{
				KizVecYaz(this, TEXT("TetikKonum"), KatYolu == 1 ? Gecit : CVarKizSaldirgan.GetValueOnGameThread() > 0
					? KizYakinNokta(Dunya, EnYakin->GetActorLocation(), bAgresifMod ? 250.f : 500.f) : EnYakin->GetActorLocation());
				KizBoolYaz(this, TEXT("TetikVar"), true);
				KizBoolYaz(this, TEXT("KoseTahmini"), false);
				KizSayiYaz(this, TEXT("TetikZamani"), Simdi);
				KizSayiYaz(this, TEXT("IlerlemeEnIyi"), 999999.0);
				}
			}
		}
	}

	// 26.12: hız ve Hayalet yaklaşması. BP mod geçişinde TakipHizi'ni Takipçi 200 / Agresif 240 yapıyor: ikisi de oyuncudan (300) yavaştı.
	if (HasAuthority() && !JumpscareAktifMi() && CVarKizSaldirgan.GetValueOnGameThread() > 0 && !KizBoolOku(this, TEXT("OyunBittiMi")) && GetWorld())
	{
		static TWeakObjectPtr<AMyCharacter> SHizKizi;
		static double SGorusBas = -1.0, SSonGorus = -100.0, SHayaletYakin = 0.0;
		const double Simdi = GetWorld()->GetTimeSeconds();
		static double SBostaBas = -1.0, SBakisBitis = -1.0;
		static FVector SBostaYer = FVector::ZeroVector;   // bekçinin son emir verdiği yer: aynı yerde ikinci kez durmuşsa hedef bırakılır
		if (SHizKizi.Get() != this) { SHizKizi = this; SGorusBas = -1.0; SSonGorus = -100.0; SHayaletYakin = 0.0; SBostaBas = -1.0; SBakisBitis = -1.0; }
		const FString Mod = KizModAdiOku(this);
		const bool bAgr = Mod.Equals(TEXT("Agresif"), ESearchCase::IgnoreCase);
		UCharacterMovementComponent* H = GetCharacterMovement();

		// Hareketsizlik bekçisi: BP bazen hedefi varken de yürüme emri vermiyor (yol takibi Idle); ölçümde zamanın %37'sinde kız duruyordu.
		AAIController* KizAI = Cast<AAIController>(GetController());
		if (KizAI && H && H->MovementMode == MOVE_Walking && GetVelocity().Size2D() < 15.f
			&& !KizBoolOku(this, TEXT("Duraklatildi")))
		{
			if (SBostaBas < 0.0) { SBostaBas = Simdi; }
			// 31.12: hedefi varken emir bekliyorsa 1,4 sn dikilmesin; ayni yerde ikinci kez olursa eski sure gecerli.
			else if (Simdi - SBostaBas > ((KizBoolOku(this, TEXT("TetikVar")) && !Mod.Equals(TEXT("Hayalet"), ESearchCase::IgnoreCase) && KizAI->GetMoveStatus() == EPathFollowingStatus::Idle
				&& FVector::Dist2D(SBostaYer, GetActorLocation()) >= 60.0 && FVector::Dist2D(KizVecOku(this, TEXT("TetikKonum")), GetActorLocation()) > 130.0) ? 0.3 : 1.4))
			{
				SBostaBas = Simdi;
				bool bGitti = false;
				const FVector Tetik = KizVecOku(this, TEXT("TetikKonum"));
				const bool bAyniYer = FVector::Dist2D(SBostaYer, GetActorLocation()) < 60.f;
				SBostaYer = GetActorLocation();
				if (KizBoolOku(this, TEXT("TetikVar")))
				{
					FVector Gecit;
					const int32 KatYolu = KizKatYolu(this, Tetik, Gecit);
					if (KatYolu == 1 && FVector::Dist2D(Gecit, GetActorLocation()) > 130.f)
					{
						KizVecYaz(this, TEXT("TetikKonum"), Gecit);
						KizSayiYaz(this, TEXT("IlerlemeEnIyi"), 999999.0);
						bGitti = KizAI->MoveToLocation(Gecit, 60.f, true, true, true, false) == EPathFollowingRequestResult::RequestSuccessful;
					}
					else if (KatYolu == 0 && !bAyniYer && FVector::Dist2D(Tetik, GetActorLocation()) > 130.f)
					{
						bGitti = KizAI->MoveToLocation(Tetik, 60.f, true, true, true, false) == EPathFollowingRequestResult::RequestSuccessful;
					}
					if (!bGitti) { KizBoolYaz(this, TEXT("TetikVar"), false); }
				}
				if (!bGitti)
				{
					const FVector N = KizYakinNokta(GetWorld(), GetActorLocation(), 1400.f);
					KizAI->MoveToLocation(N, 60.f, true, true, true, false);
				}
			}
		}
		else { SBostaBas = -1.0; }

		// 31.12: kovalamada tam ivme, ararken yumusak kalkis ve donus (yon degisince 0,15 sn'de ters yuz olmasin).
		if (H) { H->MaxAcceleration = KizBoolOku(this, TEXT("GoruyorMu")) ? 2048.f : 900.f; }

		// Açık kapı kanadına sürtünme: yol var, emir var ama kız ilerleyemiyor (merdiven uçları, depo, kütüphane batı kapısı).
		// Yalnız AÇIK kanat 3 sn yok sayılır; kapalı/kilitli kapıdan geçemez.
		{
			static TArray<TPair<TWeakObjectPtr<AActor>, double>> SGecilen;
			static double SSurtunBas = -1.0;
			UCapsuleComponent* Kap = GetCapsuleComponent();
			for (int32 i = SGecilen.Num() - 1; i >= 0; --i)
			{
				if (Simdi >= SGecilen[i].Value || Simdi < SGecilen[i].Value - 10.0)
				{
					if (AActor* D = SGecilen[i].Key.Get()) { if (Kap) { Kap->IgnoreActorWhenMoving(D, false); } }
					SGecilen.RemoveAt(i);
				}
			}
			if (KizAI && Kap && H && H->MovementMode == MOVE_Walking && GetVelocity().Size2D() < 20.f
				&& !KizBoolOku(this, TEXT("Duraklatildi")) && KizAI->GetMoveStatus() == EPathFollowingStatus::Moving)
			{
				if (SSurtunBas < 0.0 || Simdi < SSurtunBas) { SSurtunBas = Simdi; }
				else if (Simdi - SSurtunBas > 0.8)
				{
					SSurtunBas = Simdi;
					for (TActorIterator<AActor> It(GetWorld()); It; ++It)
					{
						const FString Ad = It->GetClass()->GetName();
						if (!Ad.StartsWith(TEXT("bp_kap")) || !KizBoolOku(*It, TEXT("bAcik"))) { continue; }
						if (FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) > 230.f || FMath::Abs(It->GetActorLocation().Z - GetActorLocation().Z) > 180.f) { continue; }
						Kap->IgnoreActorWhenMoving(*It, true);
						SGecilen.Emplace(*It, Simdi + 3.0);
						UE_LOG(LogTemp, Log, TEXT("Kiz: acik kapi kanadindan geciyor (%s)"), *It->GetName());
					}
				}
			}
			else { SSurtunBas = -1.0; }
		}

		if ((bAgr || Mod.ToLower().Contains(TEXT("takip"))) && H)
		{
			if (KizBoolOku(this, TEXT("GoruyorMu")))
			{
				if (Simdi - SSonGorus > 3.0)
				{
					SGorusBas = Simdi;
					SBakisBitis = -1.0;
					for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
					{
						const APawn* P = It->IsValid() ? It->Get()->GetPawn() : nullptr;
						if (P && FVector::Dist(P->GetActorLocation(), GetActorLocation()) < 750.0) { SBakisBitis = Simdi + CVarKizBakisSn.GetValueOnGameThread(); }
					}
				}
				SSonGorus = Simdi;
			}
			// Görüşten çıkınca kısa süre (KizIzSn) daha kovalama hızında kalır (köşe dönünce hemen kurtulunmasın).
			const bool bKovala = Simdi - SSonGorus <= CVarKizIzSn.GetValueOnGameThread();
			const float Z = KizZorlukHizCarpani(this) * FMath::Lerp(0.84f, 1.f, KizSertlik(GetWorld()));
			const float Arama = (bAgr ? CVarKizHizAgresifArama : CVarKizHizDevriye).GetValueOnGameThread() * Z;
			const float Tam = (bAgr ? CVarKizHizAgresif : CVarKizHizTakipci).GetValueOnGameThread() * Z;
			// İlk 1,2 sn'de hızlanır: oyuncuya fark edip tepki verme payı.
			// Köşede burun buruna gelince anında ölüm olmasın: önce durup bakar, sonra saldırır.
			float Hedef = Simdi < SBakisBitis ? 45.f : bKovala ? FMath::Lerp(Arama, Tam, FMath::Clamp(static_cast<float>((Simdi - FMath::Max(SGorusBas, SBakisBitis)) / 1.2), 0.f, 1.f)) : Arama;
			if (KizSakinMi(Simdi) && GKizSakinBitis - Simdi > 20.0) { Hedef = FMath::Min(Hedef, 110.f); }   // yeniden doğan oyuncuya ilk 15 sn
			if (Simdi >= SBakisBitis) { Hedef *= GKizDavaCarpani; }   // 30.12: karakol davasında öfke
			if (CVarKizHizTavan.GetValueOnGameThread() > 0.f) { Hedef = FMath::Min(Hedef, CVarKizHizTavan.GetValueOnGameThread()); }
			KizSayiYaz(this, TEXT("TakipHizi"), Hedef);
			if (H->MovementMode == MOVE_Walking && H->MaxWalkSpeed > 1.f && !KizBoolOku(this, TEXT("Duraklatildi"))) { H->MaxWalkSpeed = Hedef; }
		}
		else if (Mod.Equals(TEXT("Hayalet"), ESearchCase::IgnoreCase) && CVarKizHayaletYakin.GetValueOnGameThread() > 0.f && !KizSakinMi(Simdi) && Simdi - SHayaletYakin >= 6.0)
		{
			// Görünmezken oyuncunun çevresinde dolaşır; mod bitince uzakta değil yakında belirir.
			SHayaletYakin = Simdi;
			const UKizHedefSecici* Secici = FindComponentByClass<UKizHedefSecici>();
			APawn* Yakin = nullptr;
			float En = TNumericLimits<float>::Max();
			for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
			{
				APawn* P = It->IsValid() ? It->Get()->GetPawn() : nullptr;
				if (!P || (Secici && Secici->OyuncuOlduMu(P))) { continue; }
				const float D = FVector::Dist(P->GetActorLocation(), GetActorLocation());
				if (D < En) { En = D; Yakin = P; }
			}
			if (Yakin && (En > CVarKizHayaletYakin.GetValueOnGameThread() || FMath::Abs(Yakin->GetActorLocation().Z - GetActorLocation().Z) > 190.0))
			{
				FVector Gecit;
				const int32 KatYolu = KizKatYolu(this, Yakin->GetActorLocation() - FVector(0.0, 0.0, 90.0), Gecit);
				if (KatYolu != 2)
				{
					KizVecYaz(this, TEXT("GezintiMerkezi"), KatYolu == 1 ? Gecit : KizYakinNokta(GetWorld(), Yakin->GetActorLocation(), 900.f));
					KizTamYaz(this, TEXT("GezintiSayaci"), 0);
					// Katlar arasında gezinti hedefi seçilmesi beklenmez: doğrudan yürüme emri.
					if (KizAI && FMath::Abs(Yakin->GetActorLocation().Z - GetActorLocation().Z) > 190.0)
					{
						KizAI->MoveToLocation(KatYolu == 1 ? Gecit : Yakin->GetActorLocation(), 300.f, true, true, true, false);
					}
				}
			}
		}
	}

	// Blueprint kusurları (graf analizi 08.12): (1) sıkışma çözücü, hedefe varıp bekleyen kızı da "sıkışmış" sayıp ±35 cm rastgele
	// kaydırıyordu (ani yan/geri sıçrama) -> sayaç eşiğin (8) altında tutulur; gerçek sıkışmayı yol-ilerleme zaman aşımı zaten çözer.
	// (2) "Duraklatildi" iken BP yalnız CMC hızını sıfırlıyor, yol takibi girdi vermeye devam ediyor (dur-kalk titremesi) -> yol iptal edilir.
	// (3) Duraklamadayken mod Hayalet'e dönerse bayrak sonsuza dek true kalıyordu (hız 150, sıkışma ve adım sesi kapalı) -> bayrak süre sonunda çözülür.
	if (HasAuthority() && !JumpscareAktifMi())
	{
		static float DuraklamaYamaSure = 0.f;   // tek kız örneği var
		static TAutoConsoleVariable<int32> CVarKizBpYama(TEXT("mahzen.KizBpYama"), 1, TEXT("1: kizin Blueprint'indeki sikisma sicramasi ve duraklama titremesi yamalari."));
		if (CVarKizBpYama.GetValueOnGameThread() > 0)
		{
			if (const FIntProperty* SP = CastField<FIntProperty>(GetClass()->FindPropertyByName(TEXT("SikismaSayaci"))))
			{
				if (SP->GetPropertyValue_InContainer(this) >= 6)
				{
					SP->SetPropertyValue_InContainer(this, 5);
				}
			}
			if (const FBoolProperty* DP = CastField<FBoolProperty>(GetClass()->FindPropertyByName(TEXT("Duraklatildi"))))
			{
				if (DP->GetPropertyValue_InContainer(this))
				{
					DuraklamaYamaSure += DeltaTime;
					if (const APawn* Peyk = this)
					{
						if (AAIController* AI = Cast<AAIController>(Peyk->GetController()))
						{
							AI->StopMovement();   // yol takibi girdi vermesin
						}
					}
					const bool bHayalet = KizModAdiOku(this).Equals(TEXT("Hayalet"), ESearchCase::IgnoreCase);
					if (bHayalet && DuraklamaYamaSure > 3.f)
					{
						DP->SetPropertyValue_InContainer(this, false);
						DuraklamaYamaSure = 0.f;
					}
				}
				else
				{
					DuraklamaYamaSure = 0.f;
				}
			}
		}
		if (UCharacterMovementComponent* Hareket = GetCharacterMovement())
		{
			if (Hareket->MovementMode == MOVE_Walking)
			{
				static TAutoConsoleVariable<int32> CVarKizDonus(TEXT("mahzen.KizDonusDuzelt"), 1, TEXT("1: kiz gövdesi hareket yönüne hızlı döner, dönerken kaymaz."));
				if (CVarKizDonus.GetValueOnGameThread() > 0)
				{
					Hareket->bOrientRotationToMovement = true;
					Hareket->bUseControllerDesiredRotation = false;
					Hareket->RotationRate = FRotator(0.f, 600.f, 0.f);

					// 31.12: yeni yolun ilk noktasi birkac cm arkada kalinca kiz bir adim geri donup yine ileri donuyordu (segirme).
					// Ters yone gitme istegi 0,2 sn surmedikce donmez ve geri adim atmaz. Oyuncuyu gorurken gecikme yok.
					{
						static TAutoConsoleVariable<int32> CVarKizSegirme(TEXT("mahzen.KizSegirmeOnle"), 1, TEXT("1: kiz anlik ters yon isteklerinde yerinde bekler, segirmez."));
						static TWeakObjectPtr<AMyCharacter> STersKiz;
						static float STersSure = 0.f;
						if (STersKiz.Get() != this) { STersKiz = this; STersSure = 0.f; }
						const FVector Istek = Hareket->GetCurrentAcceleration().GetSafeNormal2D();
						if (CVarKizSegirme.GetValueOnGameThread() > 0 && !KizBoolOku(this, TEXT("GoruyorMu")) && !Istek.IsNearlyZero()
							&& FVector::DotProduct(Istek, GetActorForwardVector().GetSafeNormal2D()) < -0.34)
						{
							STersSure += DeltaTime;
							if (STersSure < 0.2f)
							{
								Hareket->RotationRate = FRotator::ZeroRotator;
								Hareket->Velocity.X = 0.0;
								Hareket->Velocity.Y = 0.0;
							}
						}
						else { STersSure = 0.f; }
					}

					FVector V = Hareket->Velocity;
					V.Z = 0.f;
					const float Hiz = V.Size();
					if (Hiz > 40.f)
					{
						FVector Ileri = GetActorForwardVector();
						Ileri.Z = 0.f;
						Ileri.Normalize();
						const float Aci = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Ileri, V / Hiz), -1.f, 1.f)));
						if (Aci > 35.f)
						{
							const float Fark = FMath::Clamp((Aci - 35.f) / 75.f, 0.f, 1.f);
							const float Kisma = FMath::Exp(-DeltaTime * 14.f * Fark);
							Hareket->Velocity.X *= Kisma;
							Hareket->Velocity.Y *= Kisma;
						}
					}
				}
			}
		}
	}

	// Yere düştükten sonra kan lekeleri ekranla birlikte yavaşça sönsün.
	if (bKarartiyor)
	{
		KarartmaGecen += DeltaTime;
		const float KararmaSure = FMath::Max(0.05f, KararmaSuresiToplam);
		const float KararmaAlfa = FMath::Clamp(KarartmaGecen / KararmaSure, 0.0f, 1.0f);

		if (KanWidgetOrnegi)
		{
			KanWidgetOrnegi->SetRenderOpacity(1.0f - KararmaAlfa);
		}

		if (KararmaAlfa >= 1.0f)
		{
			bKarartiyor = false;
		}
	}

	if (bFlasAktif)
	{
		FlasGuncelle(DeltaTime);
	}

	// Jumpscare sürüşü: yüz kameraya saldırır, sonra kamera sallanır.
	if (bJumpscareAktif)
	{
		JumpscareGecen += DeltaTime;

		// 1) Beliriş → kolların kavraması → ani çekme.
		// Boğma evresi: son BogmaSuresi saniyede yüz yaklaşır, kamera yukarı kalkar, çırpınma artar.
		const float BogmaBas = FMath::Max(EfGozAni + 0.3f, EfSure - BogmaSuresi);
		const float BogmaAlfa = FMath::InterpEaseInOut(0.0f, 1.0f, FMath::Clamp((JumpscareGecen - BogmaBas) / 0.35f, 0.0f, 1.0f), 2.0f);
		if (BogmaAlfa > 0.0f && !bBogmaSesiCaldi)
		{
			bBogmaSesiCaldi = true;
			JsSesCal(JsBogmaSesi, 0.9f);
			// Kollar ve parmaklar oyuncunun boynunu kavrar.
			if (!BogmaAnimasyonu)
			{
				BogmaAnimasyonu = LoadObject<UAnimSequenceBase>(nullptr, TEXT("/Game/Jumpscare/AS_Kiz_Bogma.AS_Kiz_Bogma"));
			}
			if (USkeletalMeshComponent* BogKorku = KorkuMesh.Get())
			{
				if (BogmaAnimasyonu)
				{
					BogKorku->SetAnimationMode(EAnimationMode::AnimationSingleNode);
					BogKorku->SetAnimation(BogmaAnimasyonu);
					BogKorku->SetPosition(0.0f);
					BogKorku->Play(false);
				}
			}
		}
		const float Mesafe = FMath::Lerp(MesafeHesapla(JumpscareGecen), FMath::Min(BogmaMesafe, MesafeHesapla(JumpscareGecen)), BogmaAlfa);

		// Titreme ve ağız bu kare hızında örneklenir: bilerek takılan, stop-motion gibi hareket.
		const float GecenQ = KorkuFps > 1.0f ? FMath::FloorToFloat(JumpscareGecen * KorkuFps) / KorkuFps : JumpscareGecen;
		const float SarsintiK = FMath::Clamp(CVarJsSarsinti.GetValueOnGameThread(), 0.0f, 2.0f) * (JumpscareGecen >= EfGozAni ? 1.0f : 0.0f);   // normal evrede sarsıntı yok

		// 2) Sallama: kamera BİLEŞENİNİ sars. Mesh bu bileşenin altında olduğu için
		// yüz ekranda sabit kalır, sarsılan dünya olur — bizi o sallıyormuş gibi.
		UCameraComponent* KorkuKam = KorkuKamera.Get();
		if (KorkuKam && bSallama)
		{
			const float Oran = FMath::Clamp(JumpscareGecen / FMath::Max(0.05f, JumpscareSuresi), 0.0f, 1.0f);
			const float Sonme = FMath::Lerp(1.0f, FMath::Clamp(1.0f - SallamaSonmeOrani, 0.0f, 1.0f), Oran);
			const float W = 2.0f * PI * SallamaFrekans * JumpscareGecen;

			// Üç eksende farklı frekans: düzenli salınım yerine çırpınma hissi.
			const FRotator SallamaRot(
				SallamaAci * 0.8f * FMath::Sin(W * 1.31f + 0.7f) * Sonme,
				SallamaAci * 0.6f * FMath::Sin(W * 0.87f + 2.1f) * Sonme,
				SallamaAci * FMath::Sin(W) * Sonme + DutchRollEf);

			const FVector SallamaKay(
				SallamaKayma * 0.4f * FMath::Sin(W * 1.70f) * Sonme,
				SallamaKayma * FMath::Sin(W * 1.13f + 1.3f) * Sonme,
				SallamaKayma * 0.7f * FMath::Sin(W * 1.47f) * Sonme);

			const float BogW = 2.0f * PI * 3.1f * JumpscareGecen;
			const FRotator BogmaRot(
				BogmaPitch * BogmaAlfa + BogmaCirpinma * 0.5f * BogmaAlfa * FMath::Sin(BogW * 1.7f),
				BogmaCirpinma * BogmaAlfa * FMath::Sin(BogW * 1.2f + 0.8f),
				BogmaCirpinma * 1.4f * BogmaAlfa * FMath::Sin(BogW));
			KorkuKam->SetRelativeRotation(KameraTabanRot + SallamaRot * SarsintiK * (1.0f + BogmaAlfa) + BogmaRot);
			KorkuKam->SetRelativeLocation(KameraTabanKonum + SallamaKay * SarsintiK * (1.0f + BogmaAlfa) + FVector(0.0f, 0.0f, 6.0f * BogmaAlfa));
		}

		// 3) Bağırma hissi: yüzün kendi yüksek frekanslı titremesi (çene yok, titreme var).
		const float WT = TitremeFrekans * GecenQ;   // Perlin için (düz sinüs değil)
		const FRotator Titreme(
			SarsintiK * TitremeAci * 0.6f * 1.8f * FMath::PerlinNoise1D(WT * 0.9f + 11.3f),
			SarsintiK * TitremeAci * 1.8f * FMath::PerlinNoise1D(WT * 0.8f + 3.7f),
			SarsintiK * TitremeAci * 0.8f * 1.8f * FMath::PerlinNoise1D(WT * 1.1f + 27.1f));

		// 3a) Çekme anında ağzı açık mesh'e geç (tek kare, sarsıntı içinde görünmez).
		if (!bMeshDegisti && !bAgizHepKapali && JumpscareGecen >= FMath::Min(MeshDegisimAni, EfAgizGecikmesi))
		{
			bMeshDegisti = true;
			if (USkeletalMeshComponent* Korku = KorkuMesh.Get())
			{
				if (KorkuMeshVarligi)
				{
					Korku->SetSkeletalMeshAsset(KorkuMeshVarligi);
					Korku->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
				}
			}
		}

		// 3b) Ağzı aç ve bağırırken nabız gibi titret (Blender'da açılan morph target).
		if (USkeletalMeshComponent* Korku = bMeshDegisti ? KorkuMesh.Get() : nullptr)
		{
			const float AgizGecen = GecenQ - EfAgizGecikmesi;
			// Kademeli açılma: kapalı → %35 (0.05 sn) → duraklama (0.06 sn) → tam (0.04 sn). Takılan "çıkık çene".
			float Acilma = 0.0f;
			if (AgizGecen > 0.0f)
			{
				Acilma = AgizGecen < 0.05f ? 0.35f * AgizGecen / 0.05f
					: (AgizGecen < 0.11f ? 0.35f : 0.35f + 0.65f * FMath::Clamp((AgizGecen - 0.11f) / 0.04f, 0.0f, 1.0f));
			}
			const float Nabiz = 1.0f - AgizTitresimMiktari * 0.5f *
				(1.0f - FMath::Cos(2.0f * PI * AgizTitresimFrekans * JumpscareGecen));
			Korku->SetMorphTarget(AgizMorphAdi, FMath::Clamp(AgizAcikligi * Acilma * Nabiz, 0.0f, 1.4f));
			Korku->SetMorphTarget(CeneKaymaMorphAdi, FMath::Clamp(CeneKaymaMiktari * Acilma, 0.0f, 1.0f));

			// Yüz bozulması: vuruştan sonra yanaklar çöker, kaşlar çatılır, burun kırışır, ağız köşeleri gerilir,
			// saç perdesi dışa açılır (Blender'daki yeni morph'lar).
			const float BozOran = FMath::Clamp((GecenQ - EfGozAni) / FMath::Max(0.05f, BozulmaSuresi), 0.0f, 1.0f);
			Korku->SetMorphTarget(TEXT("YanakCokme"), 0.8f * BozOran);
			Korku->SetMorphTarget(TEXT("KasCat"), BozOran);
			Korku->SetMorphTarget(TEXT("BurunKirisma"), BozOran);
			Korku->SetMorphTarget(TEXT("AgizYanGerilme"), 0.8f * Acilma);
			Korku->SetMorphTarget(TEXT("SacAyrilma"), FMath::Clamp((GecenQ - EfGozAni) / 0.12f, 0.0f, 1.0f));
		}

		// Gözler: vuruş karesinde kapak yarıdan TEK karede açılır, hafif aşırı büyüyüp oturur, gözbebeği küçülür,
		// bakış kayık (sol göz yukarı-dışa, sağ göz aşağı-içe). Kırpma yok.
		USkeletalMeshComponent* GozKorku = KorkuMesh.Get();
		for (int32 I = 0; I < GozBilesenleri.Num(); ++I)
		{
			UStaticMeshComponent* G = GozBilesenleri[I];
			if (!G)
			{
				continue;
			}
			const float T = JumpscareGecen - EfGozAni;
			float Katsayi = 1.0f;
			if (T >= 0.0f)
			{
				Katsayi = T < 0.04f ? 1.45f : FMath::Lerp(1.45f, 1.0f, FMath::Clamp((T - 0.04f) / 0.12f, 0.0f, 1.0f));
			}
			G->SetRelativeScale3D(FVector(FMath::Max(0.001f, GozYaricap / 50.0f * Katsayi)));

			if (GozMIDler.IsValidIndex(I) && GozMIDler[I] && GozKorku)
			{
				UMaterialInstanceDynamic* M = GozMIDler[I];
				M->SetScalarParameterValue(TEXT("Kapak"), T >= 0.0f ? 0.0f : GozKapakOnce);
				const float PupilK = T >= 0.0f ? FMath::Lerp(1.0f, GozbebegiSonOran, FMath::Clamp(T / 0.15f, 0.0f, 1.0f)) : 1.0f;
				M->SetScalarParameterValue(TEXT("PupilR"), GozbebegiOrani * PupilK);
				const FVector Yuz = GozKorku->GetRightVector();   // mesh +Y = yüzün baktığı yön
				const float YawD = (I == 0) ? 2.8f : -1.2f;
				const float PitchD = (I == 0) ? 1.8f : -2.2f;
				const FVector Bakis = Yuz.RotateAngleAxis(YawD, GozKorku->GetUpVector()).RotateAngleAxis(PitchD, GozKorku->GetForwardVector());
				M->SetVectorParameterValue(TEXT("Forward"), FLinearColor(Bakis.X, Bakis.Y, Bakis.Z, 0.0f));
			}
		}

		// Yüz materyalinin Bozulma parametresi: vuruştan sonra 0 → 1 (soluk-gri, koyu deri).
		if (USkeletalMeshComponent* YuzKorku = KorkuMesh.Get())
		{
			if (!YuzMID || YuzKorku->GetMaterial(0) != YuzMID)
			{
				YuzMID = YuzKorku->CreateDynamicMaterialInstance(0);   // mesh değişince materyaller sıfırlanır
			}
			if (YuzMID)
			{
				YuzMID->SetScalarParameterValue(TEXT("Bozulma"),
					FMath::Clamp((JumpscareGecen - EfGozAni) / FMath::Max(0.05f, BozulmaSuresi), 0.0f, 1.0f));
				YuzMID->SetScalarParameterValue(TEXT("Parlaklik"), YuzParlaklik);
			}
		}

		// Vuruş anında FOV çarpar ve söner.
		if (KorkuKam)
		{
			const float Tp = JumpscareGecen - EfGozAni;
			const float Vurus = Tp >= 0.0f ? FovVurus * FMath::Clamp(1.0f - Tp / 0.25f, 0.0f, 1.0f) : 0.0f;
			KorkuKam->SetFieldOfView((JumpscareFov > 1.0f ? JumpscareFov : KameraTabanFov) + Vurus);

			// Post-process geçişi 0.1 sn'de içeri (çıkışta ölüm ekranı siyaha keser).
			const float PA = FMath::Clamp(JumpscareGecen / 0.1f, 0.0f, 1.0f);
			FPostProcessSettings& RP = KorkuKam->PostProcessSettings;
			RP.SceneFringeIntensity = FMath::Lerp(0.5f, JumpscareFringe, PA);
			RP.VignetteIntensity = FMath::Lerp(0.4f, JumpscareVinyet, PA);
			RP.FilmGrainIntensity = FMath::Lerp(0.15f, 0.25f, PA);
			RP.BloomIntensity = 0.5f;
			const float Dz = FMath::Lerp(1.0f, 0.85f, PA);
			RP.ColorSaturation = FVector4(Dz, Dz, Dz, 1.0);
			const float Kn = 1.0f;
			RP.ColorContrast = FVector4(Kn, Kn, Kn, 1.0);

			// Kenarlardan sıçrayan kan: ekrana yapışık sabit daireler yerine, 0.4 sn'de bir yeri değişen düzensiz maske.
			if (KanSicramaMID)
			{
				KanSicramaMID->SetScalarParameterValue(TEXT("Miktar"), FMath::Clamp((JumpscareGecen - EfGozAni) / 0.1f, 0.0f, 1.0f) * 0.9f);
				KanSicramaMID->SetScalarParameterValue(TEXT("Tohum"), FMath::FloorToFloat(JumpscareGecen / 0.4f) * 1.7f + OyunVaryant * 5.0f);
			}
		}

		// Boyun uzaması: vuruşta kafa öne atılır, ~0.12 sn'de yerine döner (yakın kırpma için 40 uu altına inmez).
		const float Tb = JumpscareGecen - EfGozAni;
		const float BoyunKatki = Tb >= 0.0f ? BoyunUzama * FMath::Clamp(1.0f - Tb / 0.12f, 0.0f, 1.0f) : 0.0f;
		KorkuMeshiYerlestir(FMath::Max(Mesafe - BoyunKatki, FMath::Min(Mesafe, 40.0f)), Titreme);

		// Odak yüzle birlikte gelsin, yoksa yaklaşırken yüz bulanıklaşır.
		if (bBlurAktif && KorkuKam)
		{
			KorkuKam->PostProcessSettings.DepthOfFieldFocalDistance = FMath::Max(Mesafe - GozOdakOfseti, 8.0f);   // gözler net, saç/kenar bulanık
		}

		// 4) Işıklar kamerayla birlikte gelsin (bileşen kameraya bağlı ama
		// sallanma sırasında dünya konumunu her kare tazelemek daha güvenli).
		if (KorkuKam)
		{
			const FRotator KRot = KorkuKam->GetComponentRotation();
			const FVector Ileri = KRot.Vector();
			const FVector Yukari = FRotationMatrix(KRot).GetUnitAxis(EAxis::Z);
			const FVector Yan = FRotationMatrix(KRot).GetUnitAxis(EAxis::Y);
			if (KanIsigi)
			{
				KanIsigi->SetWorldLocation(KorkuKam->GetComponentLocation() + Ileri * KanIsikOn + Yukari * KanIsikDikey + Yan * KanIsikYan);
			}
			if (MorgIsigi)
			{
				MorgIsigi->SetWorldLocation(KorkuKam->GetComponentLocation() + Ileri * MorgIsikOn + Yukari * MorgIsikDikey);
				}
				if (GozIsigi)
				{
					GozIsigi->SetWorldLocation(KorkuKam->GetComponentLocation() + Ileri * GozIsikOn + Yukari * GozIsikDikey);
			}
		}

		// 4b) Etkileşim ipucu ("[F] Aç: ...") ve diğer HUD widget'ları jumpscare'de
		// ekranda kalmasın. Her kare süpürülüyor çünkü ipucu widget'ı BPC_EtkilesimVurgu
		// tarafından tekrar tekrar yaratılabiliyor; tek seferlik kaldırma yetmez.
		{
			TArray<UUserWidget*> Widgetlar;
			UWidgetBlueprintLibrary::GetAllWidgetsOfClass(this, Widgetlar, UUserWidget::StaticClass(), false);
			for (UUserWidget* W : Widgetlar)
			{
				// Silmek yerine gizliyoruz: ilk can gidince aynı yerden devam edilecek ve HUD geri gelmeli.
				if (W && W != KanWidgetOrnegi && W->IsInViewport() && W->GetVisibility() != ESlateVisibility::Collapsed)
				{
					GizlenenHud.Emplace(W, W->GetVisibility());
					W->SetVisibility(ESlateVisibility::Collapsed);
				}
			}
		}

		WidgetBilesenleriniGizle();   // her kare: yeni çıkan 3B etkileşim yazıları da gizlensin

		// 5) Çığlık, çekme anında patlasın.
		if (!bCeneCaldi && JumpscareGecen >= EfAgizGecikmesi)
		{
			bCeneCaldi = true;
			JsSesCal(JsCeneSesi, 0.8f);
		}
		if (!bCiglikCaldi && JumpscareGecen >= EfCiglikGecikmesi)
		{
			bCiglikCaldi = true;
			// 3 çığlıktan rastgele biri (aynı ses tekrar edince etkisi gider); yoksa eski tekil çığlık.
			if (JsCiglikSesleri.Num() > 0)
			{
				JsSesCal(JsCiglikSesleri[FMath::RandRange(0, JsCiglikSesleri.Num() - 1)], CiglikSesSiddeti);
			}
			else
			{
				JsSesCal(CiglikSesi, CiglikSesSiddeti);
			}
		}
	}

	if (!bDusuyor)
	{
		return;
	}

	UCameraComponent* Kamera = DusenKamera.Get();
	if (!Kamera)
	{
		bDusuyor = false;
		OlumEkraniGoster();
		return;
	}

	DusmeGecen += DeltaTime;

	// Kız ayakta üstümüzde durur ve bize bakar: yüzü düşen kameraya döner, öne (bize doğru) eğilir.
	if (bFlasGercekKiz && bFlasDusmeyeGecti && CVarJsGorunum.GetValueOnGameThread() > 0)
	{
		if (USkeletalMeshComponent* KizM = GetMesh())
		{
			const FVector Bas = KizM->GetSocketLocation(FName(TEXT("head")));
			FRotator Bak = FRotationMatrix::MakeFromX(Kamera->GetComponentLocation() - Bas).Rotator();
			Bak.Pitch = FMath::Clamp(Bak.Pitch, -40.0f, 0.0f);
			Bak.Roll = 0.0f;
			SetActorRotation(Bak, ETeleportType::TeleportPhysics);
		}
	}

	const float Sure = FMath::Max(0.05f, DusmeSuresi);
	const float Alfa = FMath::Clamp(DusmeGecen / Sure, 0.0f, 1.0f);

	// Hızlanarak devrilsin, yere yakın yumuşasın.
	const float Egri = FMath::InterpEaseInOut(0.0f, 1.0f, Alfa, 2.0f);

	FRotator YeniRot = DusmeBaslangicRot;
	YeniRot.Roll = DusmeBaslangicRot.Roll + DusmeRoll * Egri;
	YeniRot.Pitch = DusmeBaslangicRot.Pitch + DusmePitch * Egri;
	Kamera->SetRelativeRotation(YeniRot);

	FVector YeniKonum = DusmeBaslangicKonum;
	YeniKonum.Z = DusmeBaslangicKonum.Z - DusmeYuksekligi * Egri;
	YeniKonum.Y = DusmeBaslangicKonum.Y - DusmeYanKayma * Egri;
	Kamera->SetRelativeLocation(YeniKonum);

	if (Alfa >= 1.0f)
	{
		bDusuyor = false;
		// TEST döngüsü: ölüm ekranına gitmeden sıfırla ve 2 sn sonra yeniden oynat (tüm akış: boğma → düşme).
		if (JumpscareDonguAcikMi())
		{
			YerelYenidenDog();
			DonguZamanla(CVarJumpscareDonguAra.GetValueOnGameThread());
			return;
		}
		OlumEkraniGoster();
	}
}

void AMyCharacter::SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}

// ================= Bu davranışlar artık Blueprint'te (kızyurume) =================
// Sayacim / ModHesapla / agresif / takipci / hayalet / *HareketEt / MesafeKontrolEt
// fonksiyonlarının içi bilerek boşaltıldı; mantık Blueprint Event Graph'ına taşındı.
// Widget gösterme ve ölüm ekranı native tarafta kalmaya devam ediyor.

void AMyCharacter::Sayacim()
{
}

void AMyCharacter::ModHesapla(Ekaraktermodlari& secilenmod)
{
}

void AMyCharacter::agresif()
{
}

void AMyCharacter::AgresifHareketEt()
{
}

void AMyCharacter::takipci()
{
}

void AMyCharacter::TakipciHareketEt()
{
}

void AMyCharacter::hayalet()
{
}

void AMyCharacter::HayaletHareketEt()
{
}

// ================= WIDGET (Mod Yazısı) =================

void AMyCharacter::WidgetKaldir()
{
	if (AktifWidget)
	{
		AktifWidget->RemoveFromParent();
		AktifWidget = nullptr;
	}
}

void AMyCharacter::WidgetGoster(const FString& Metin)
{
	if (!KizYurume) return;

	if (!AktifWidget)
	{
		AktifWidget = CreateWidget<UUserWidget>(GetWorld(), KizYurume);
		if (AktifWidget)
		{
			AktifWidget->AddToViewport();
		}
	}

	if (AktifWidget)
	{
		if (UTextBlock* TextBlock = Cast<UTextBlock>(AktifWidget->GetWidgetFromName(TEXT("TextBlock_0"))))
		{
			TextBlock->SetText(FText::FromString(Metin));
		}
	}
}

// ================= JUMPSCARE =================
// Kızın aktörünü kameraya taşımak yerine oyuncunun kamerasında hazır duran
// korkunoktası rig'ini kullanır: mesh zaten kameranın çocuğu olduğu için
// sarsıntıyla birlikte hareket eder ve hareket bileşeni / AI ile çakışmaz.

USkeletalMeshComponent* AMyCharacter::KorkuMeshiBul(APawn* OyuncuPawn) const
{
	if (!OyuncuPawn) return nullptr;

	TArray<USkeletalMeshComponent*> Meshler;
	OyuncuPawn->GetComponents<USkeletalMeshComponent>(Meshler);

	// 1. tercih: bir ArrowComponent'e bağlı olan (korkunoktası rig'i).
	for (USkeletalMeshComponent* Bilesen : Meshler)
	{
		if (Bilesen && Bilesen->GetSkeletalMeshAsset() && Cast<UArrowComponent>(Bilesen->GetAttachParent()))
		{
			return Bilesen;
		}
	}

	// 2. tercih: ada göre.
	const FString Aranan = KorkuMeshAdi.ToString();
	for (USkeletalMeshComponent* Bilesen : Meshler)
	{
		if (Bilesen && Bilesen->GetSkeletalMeshAsset() && Bilesen->GetName().Contains(Aranan))
		{
			return Bilesen;
		}
	}

	return nullptr;
}

FVector AMyCharacter::KafaKemigiYerelKonum(USkeletalMeshComponent* Bilesen) const
{
	if (!Bilesen) return FVector::ZeroVector;

	USkeletalMesh* Varlik = Bilesen->GetSkeletalMeshAsset();
	if (!Varlik) return FVector::ZeroVector;

	const FReferenceSkeleton& RefIskelet = Varlik->GetRefSkeleton();
	int32 Index = RefIskelet.FindBoneIndex(KafaKemigiAdi);

	// Kafa kemiği yoksa mesh'in üst sınırına yaklaş.
	if (Index == INDEX_NONE)
	{
		return FVector(0.0f, 0.0f, Varlik->GetBounds().BoxExtent.Z * 1.6f);
	}

	// Kemikten köke yürüyerek bileşen-uzayı dönüşümünü biriktir.
	const TArray<FTransform>& Pozlar = RefIskelet.GetRefBonePose();
	FTransform Birikim = FTransform::Identity;
	while (Pozlar.IsValidIndex(Index))
	{
		Birikim = Birikim * Pozlar[Index];
		Index = RefIskelet.GetParentIndex(Index);
		if (Index == INDEX_NONE) break;
	}

	return Birikim.GetLocation();
}

float AMyCharacter::MesafeHesapla(float Gecen) const
{
	// Faz 1: kız burnumuzun dibinde belirir ve kolların kavradığı mesafeye oturur.
	const float Baslangic = FMath::Max(YuzBaslangicMesafesi, YuzKavramaMesafesi);
	const float YapismaAlfa = FMath::Clamp(Gecen / FMath::Max(0.01f, YapismaSuresi), 0.0f, 1.0f);
	const float Mesafe1 = FMath::Lerp(Baslangic, YuzKavramaMesafesi,
		FMath::InterpEaseOut(0.0f, 1.0f, YapismaAlfa, 2.0f));

	// Faz 2: kollar kenetlendikten sonra bizi kendine çeker — ivmelenerek.
	const float CekmeGecen = Gecen - CekmeGecikmesi;
	if (CekmeGecen <= 0.0f)
	{
		return Mesafe1;
	}

	const float CekmeAlfa = FMath::Clamp(CekmeGecen / FMath::Max(0.01f, CekmeSuresi), 0.0f, 1.0f);
	const float Egri = FMath::InterpEaseIn(0.0f, 1.0f, CekmeAlfa, FMath::Max(1.0f, CekmeIvmesi));
	const float Mesafe2 = FMath::Lerp(Mesafe1, YuzMesafesi - CekmeTasmasi, Egri);

	// Çarpma sonrası taşmayı geri yayla (sertçe çarpıp yerine oturma hissi).
	if (CekmeAlfa >= 1.0f)
	{
		const float Yay = FMath::Clamp((CekmeGecen - CekmeSuresi) / FMath::Max(0.01f, CekmeSuresi), 0.0f, 1.0f);
		return FMath::Lerp(YuzMesafesi - CekmeTasmasi, YuzMesafesi, FMath::InterpEaseOut(0.0f, 1.0f, Yay, 2.0f));
	}

	return Mesafe2;
}

UPointLightComponent* AMyCharacter::IsikYarat(USceneComponent* Ebeveyn, const FLinearColor& Renk,
	float Siddet, float Yaricap)
{
	UPointLightComponent* Isik = NewObject<UPointLightComponent>(Ebeveyn->GetOwner());
	if (!Isik) return nullptr;

	Isik->SetupAttachment(Ebeveyn);
	Isik->RegisterComponent();
	Isik->AttachToComponent(Ebeveyn, FAttachmentTransformRules::KeepRelativeTransform);
	Isik->SetLightColor(Renk);
	Isik->SetIntensity(Siddet);
	Isik->SetAttenuationRadius(Yaricap);
	Isik->SetCastShadows(true);
	Isik->LightingChannels.bChannel0 = false;   // yalnız jumpscare mesh'i (kanal 1) aydınlanır
	Isik->LightingChannels.bChannel1 = true;
	Isik->SetMobility(EComponentMobility::Movable);
	Isik->SetVisibility(true);
	return Isik;
}

void AMyCharacter::GozleriKaldir()
{
	for (UStaticMeshComponent* G : GozBilesenleri)
	{
		if (G)
		{
			G->DestroyComponent();
		}
	}
	GozBilesenleri.Reset();
	GozMIDler.Reset();
}

void AMyCharacter::GozleriKur(USkeletalMeshComponent* Korku)
{
	GozleriKaldir();
	if (!bGozlerEkle || !Korku)
	{
		return;
	}

	UStaticMesh* Kure = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	// M_Goz2: lit göz (sklera + iris + gözbebeği + damar + limbal + kapak). Yoksa eski/düz materyale düşülür.
	UMaterialInterface* Taban = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Jumpscare/M_Goz2.M_Goz2"));
	if (!Taban)
	{
		Taban = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	}
	if (!Kure)
	{
		UE_LOG(LogTemp, Warning, TEXT("MyCharacter: göz küresi bulunamadı"));
		return;
	}

	for (const float Isaret : { -1.0f, 1.0f })
	{
		// Sahip KIZ DEĞİL, mesh'in sahibi (oyuncu pawn'ı): kız jumpscare'de SetActorHiddenInGame(true)
		// ile gizlendiği için onun bileşenleri de görünmez olurdu.
		UStaticMeshComponent* K = NewObject<UStaticMeshComponent>(Korku->GetOwner() ? Korku->GetOwner() : this);
		if (!K)
		{
			continue;
		}
		K->SetStaticMesh(Kure);
		K->SetupAttachment(Korku);
		K->RegisterComponent();
		K->AttachToComponent(Korku, FAttachmentTransformRules::KeepRelativeTransform);
		K->SetRelativeLocation(FVector(GozYanOfset * Isaret, GozOnOfset, GozYukseklik));
		K->SetRelativeScale3D(FVector(0.001f));   // Tick'te yerine oturur
		K->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		K->SetCastShadow(false);
		K->SetCanEverAffectNavigation(false);
		K->SetLightingChannels(false, true, false);   // yalnız jumpscare ışıkları
		UMaterialInstanceDynamic* M = Taban ? UMaterialInstanceDynamic::Create(Taban, this) : nullptr;
		if (M)
		{
			M->SetVectorParameterValue(TEXT("Sclera"), GozSklera);
			M->SetVectorParameterValue(TEXT("IrisColor"), GozIrisRengi);
			M->SetVectorParameterValue(TEXT("SkinColor"), GozKapakRengi);
			M->SetScalarParameterValue(TEXT("IrisR"), GozIrisOrani);
			M->SetScalarParameterValue(TEXT("PupilR"), GozbebegiOrani);
			M->SetScalarParameterValue(TEXT("VeinAmt"), GozDamarMiktari);
			M->SetScalarParameterValue(TEXT("Kapak"), GozKapakOnce);
			K->SetMaterial(0, M);
		}
		K->SetHiddenInGame(false);
		K->SetVisibility(true);
		GozBilesenleri.Add(K);
		GozMIDler.Add(M);
	}
}

void AMyCharacter::JumpscareIsiklariniKaldir()
{
	if (KanIsigi)
	{
		KanIsigi->DestroyComponent();
		KanIsigi = nullptr;
	}
	if (MorgIsigi)
	{
		MorgIsigi->DestroyComponent();
		MorgIsigi = nullptr;
	}
	if (GozIsigi)
	{
		GozIsigi->DestroyComponent();
		GozIsigi = nullptr;
	}
}

void AMyCharacter::KorkuMeshiYerlestir(float Mesafe, const FRotator& EkRot)
{
	USkeletalMeshComponent* Korku = KorkuMesh.Get();
	UCameraComponent* Kamera = KorkuKamera.Get();
	if (!Korku || !Kamera) return;

	const FVector KamKonum = Kamera->GetComponentLocation();
	const FRotator KamRot = Kamera->GetComponentRotation();

	// Kameraya göre istenen duruş + titreme.
	const FRotator HedefRot = UKismetMathLibrary::ComposeRotators(
		FRotator(YuzPitch + EkRot.Pitch, YuzYaw + EkRot.Yaw, EkRot.Roll), KamRot);

	// Kafanın gitmesi gereken dünya noktası.
	const FVector HedefKafa = KamKonum
		+ KamRot.Vector() * Mesafe
		+ FRotationMatrix(KamRot).GetUnitAxis(EAxis::Z) * YuzYukseklikOfseti;

	// Kafanın bileşen-uzayı konumu: animasyon oynarken referans poz yanıltır
	// (uzanma animasyonu kökü de kaydırıyor), bu yüzden önce canlı poza bakılır.
	const FVector Olcek(OlcekCarpani);
	FVector KafaYerel = KafaKemigiYerelKonum(Korku);
	if (Korku->DoesSocketExist(KafaKemigiAdi))
	{
		KafaYerel = Korku->GetSocketTransform(KafaKemigiAdi, RTS_Component).GetLocation();
	}

	Korku->SetWorldScale3D(Olcek);
	Korku->SetWorldRotation(HedefRot);
	Korku->SetWorldLocation(HedefKafa - HedefRot.RotateVector(KafaYerel * Olcek));
}

void AMyCharacter::KizBeyniniDurdur()
{
	// Gerçek kızı sahneden çek ve beynini durdur; iki kız görünmesin.
	SetActorHiddenInGame(true);
	if (UCharacterMovementComponent* Hareket = GetCharacterMovement())
	{
		Hareket->StopMovementImmediately();
		Hareket->DisableMovement();
	}
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->StopMovement();
		if (AI->BrainComponent)
		{
			AI->BrainComponent->StopLogic(TEXT("Jumpscare"));
		}
	}
}

void AMyCharacter::KizDevamEt()
{
	if (!HasAuthority())
	{
		return;
	}
	SetActorHiddenInGame(false);
	if (GetWorld()) { GKizSakinBitis = GetWorld()->GetTimeSeconds() + 35.0; }
	// 25.12: Blueprint yakalama anında kızın kapsül çarpışmasını kapatıyor. Çarpışması kapalı karakter yürüyemez:
	// oyuncu ikinci canla dönünce kız yakaladığı yerde oyun sonuna kadar donup kalıyordu.
	SetActorEnableCollision(true);
	if (UCapsuleComponent* Kapsul = GetCapsuleComponent())
	{
		if (Kapsul->GetCollisionEnabled() == ECollisionEnabled::NoCollision)
		{
			Kapsul->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			UE_LOG(LogTemp, Log, TEXT("MyCharacter: kizin kapali kalan carpismasi acildi (KizDevamEt)"));
		}
	}
	if (UCharacterMovementComponent* Hareket = GetCharacterMovement())
	{
		Hareket->SetMovementMode(MOVE_Walking);
	}

	// Kızın Blueprint'i yakalamadan sonra kendini "oyun bitti" sayıp avı bırakıyor; sıradaki
	// oyuncuyu yakalayabilsin diye bayrağı indiriyoruz.
	if (const FBoolProperty* P = CastField<FBoolProperty>(GetClass()->FindPropertyByName(TEXT("OyunBittiMi"))))
	{
		P->SetPropertyValue_InContainer(this, false);
	}
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		if (AI->BrainComponent)
		{
			AI->BrainComponent->RestartLogic();
		}
	}
}

void AMyCharacter::KizUzaklastir(const FVector& Konum, float MinMesafe)
{
	if (!HasAuthority())
	{
		return;
	}
	// 1) Erişilebilir rastgele nokta (navmesh bu anda kurulu olmayabilir; PIE/oyunda çalışma anında kuruluyor).
	if (UNavigationSystemV1* Nav = UNavigationSystemV1::GetCurrent(GetWorld()))
	{
		for (int32 Deneme = 0; Deneme < 60; ++Deneme)
		{
			FNavLocation Nokta;
			if (Nav->GetRandomReachablePointInRadius(Konum, 6000.0f, Nokta)
				&& FVector::Dist(Nokta.Location, Konum) >= MinMesafe)
			{
				TeleportTo(Nokta.Location + FVector(0.0f, 0.0f, GetSimpleCollisionHalfHeight()), GetActorRotation());
				UE_LOG(LogTemp, Log, TEXT("MyCharacter: kiz yeniden dogan oyuncudan %.0f cm uzaga tasindi (navmesh)"),
					FVector::Dist(Nokta.Location, Konum));
				return;
			}
		}
	}

	// 2) Yedek: haritadaki anahtar hedef noktalarından (zemine oturan, erişilebilir yerler) uzak olanlardan biri.
	TArray<FVector> Uzaklar;
	FVector EnUzak = FVector::ZeroVector;
	float EnUzakMesafe = -1.0f;
	for (TActorIterator<ATargetPoint> It(GetWorld()); It; ++It)
	{
		const FVector L = It->GetActorLocation();
		if (FMath::Abs(L.Z) > 10000.0f)
		{
			continue;   // tüketilip uzağa taşınmış nokta
		}
		// Altında gerçek zemin yoksa (boşluğa düşer) bu nokta elenir; kız zemin yüzeyine oturtulur.
		FHitResult Zemin;
		FCollisionQueryParams Sorgu(SCENE_QUERY_STAT(KizZemin), false, this);
		if (!GetWorld()->LineTraceSingleByChannel(Zemin, L + FVector(0.0f, 0.0f, 150.0f),
			L - FVector(0.0f, 0.0f, 400.0f), ECC_Visibility, Sorgu) || !Zemin.bBlockingHit
			|| Zemin.ImpactNormal.Z < 0.7f)
		{
			continue;
		}
		const FVector ZeminNokta = Zemin.ImpactPoint;
		const float D = FVector::Dist(ZeminNokta, Konum);
		if (D >= MinMesafe)
		{
			Uzaklar.Add(ZeminNokta);
		}
		if (D > EnUzakMesafe)
		{
			EnUzakMesafe = D;
			EnUzak = ZeminNokta;
		}
	}
	if (Uzaklar.Num() > 0 || EnUzakMesafe > 0.0f)
	{
		const FVector Hedef = Uzaklar.Num() > 0 ? Uzaklar[FMath::RandRange(0, Uzaklar.Num() - 1)] : EnUzak;
		TeleportTo(Hedef + FVector(0.0f, 0.0f, GetSimpleCollisionHalfHeight()), GetActorRotation());
		UE_LOG(LogTemp, Log, TEXT("MyCharacter: kiz yeniden dogan oyuncudan %.0f cm uzaga tasindi (hedef noktasi)"),
			FVector::Dist(Hedef, Konum));
		return;
	}
	UE_LOG(LogTemp, Warning, TEXT("MyCharacter: kiz icin uzak nokta bulunamadi, yerinde birakildi"));
}

void AMyCharacter::YerelYenidenDog()
{
	APlayerController* PC = YerelPC.Get();
	APawn* Kurban = YerelKurban.Get();
	if (!PC || !Kurban)
	{
		return;   // bu ekranda jumpscare oynamadı
	}

	// Zamanlayıcılar, ışıklar, kan, kapanan korku mesh'i, bayraklar.
	SesKis(false);
	++OlumSayaci;
	JumpscareYerelTemizle();

	// Kamera: kontrolcü dönüşüne geri dön, jumpscare'in bozduğu her şeyi sıfırla.
	if (UCameraComponent* Kamera = Kurban->FindComponentByClass<UCameraComponent>())
	{
		Kamera->bUsePawnControlRotation = true;
		Kamera->SetRelativeLocation(KameraTabanKonum);

		FPostProcessSettings& PP = Kamera->PostProcessSettings;
		PP.bOverride_DepthOfFieldFocalDistance = false;
		PP.bOverride_DepthOfFieldFstop = false;
		PP.bOverride_DepthOfFieldSensorWidth = false;
		PP.bOverride_AutoExposureBias = false;
		PP.bOverride_SceneFringeIntensity = false;
		PP.bOverride_VignetteIntensity = false;
		PP.bOverride_FilmGrainIntensity = false;
		PP.bOverride_ColorSaturation = false;
		PP.bOverride_ColorContrast = false;
		PP.bOverride_BloomIntensity = false;
		PP.bOverride_MotionBlurAmount = false;
		PP.WeightedBlendables.Array.Reset();   // kan sıçraması
		Kamera->SetFieldOfView(KameraTabanFov);
	}

	// Düşerken kameradan koparılan korku mesh'i yeniden rig'e takılır, bir sonraki jumpscare
	// de kamerayla birlikte sallansın.
	if (USkeletalMeshComponent* Korku = KorkuMesh.Get())
	{
		if (USceneComponent* Ebeveyn = KorkuEbeveyn.Get())
		{
			if (Korku->GetAttachParent() != Ebeveyn)
			{
				Korku->AttachToComponent(Ebeveyn, FAttachmentTransformRules::KeepRelativeTransform);
				Korku->SetRelativeTransform(KorkuGoreliDonusum);
			}
		}
	}

	// HUD geri gelsin.
	for (const TPair<TWeakObjectPtr<UUserWidget>, ESlateVisibility>& Kayit : GizlenenHud)
	{
		if (UUserWidget* W = Kayit.Key.Get())
		{
			W->SetVisibility(Kayit.Value);
		}
	}
	GizlenenHud.Reset();
	for (const TWeakObjectPtr<UWidgetComponent>& WC : GizlenenWidgetBil)
	{
		if (UWidgetComponent* W = WC.Get())
		{
			W->SetVisibility(true);
		}
	}
	GizlenenWidgetBil.Reset();
	EtkilesimBilesenleriniDurdur(Kurban, false);

	// Girdi: bakış/hareket kilidini aç, pawn'a girdiyi geri ver, yürüme moduna dön.
	PC->ResetIgnoreLookInput();
	PC->ResetIgnoreMoveInput();
	Kurban->EnableInput(PC);
	if (const ACharacter* Karakter = Cast<ACharacter>(Kurban))
	{
		if (UCharacterMovementComponent* Hareket = Karakter->GetCharacterMovement())
		{
			Hareket->SetMovementMode(MOVE_Walking);
		}
	}

	// Siyahtan yavaşça aç.
	if (PC->PlayerCameraManager)
	{
		PC->PlayerCameraManager->StartCameraFade(1.0f, 0.0f, 1.2f, FLinearColor::Black, false, false);
	}
}

void AMyCharacter::JumpscareBaslat()
{
	if (!HasAuthority())
	{
		return;
	}

	// Blueprint'in ölüm kontrolü bu fonksiyonu yakalanma süresince her karede çağırabilir: yalnız ilk çağrı sayar.
	if (bJumpscareBekliyor)
	{
		return;
	}
	if (JumpscareGecikmeSn <= 0.0f)
	{
		JumpscareBaslatAsil();
		return;
	}

	// Yakalandı ama oyuncu hâlâ serbest: kız normal davranır, süre dolunca jumpscare patlar.
	bJumpscareBekliyor = true;
	UE_LOG(LogTemp, Log, TEXT("MyCharacter: yakalandi, jumpscare %.1f sn sonra"), JumpscareGecikmeSn);
	GetWorldTimerManager().SetTimer(JumpscareGecikmeTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		bJumpscareBekliyor = false;
		JumpscareBaslatAsil();
	}), FMath::Max(0.05f, JumpscareGecikmeSn + (JumpscareGecikmeSapma > 0.0f ? FMath::FRandRange(-JumpscareGecikmeSapma, JumpscareGecikmeSapma) : 0.0f)), false);
}

void AMyCharacter::JumpscareBaslatAsil()
{
	if (!HasAuthority())
	{
		return;
	}

	// Kurban: kızın şu an hedeflediği oyuncu (tek oyunculuda oyuncu 0).
	UKizHedefSecici* Secici = FindComponentByClass<UKizHedefSecici>();
	APawn* Kurban = Secici ? Cast<APawn>(Secici->HedefOyuncu()) : UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Kurban) return;
	UE_LOG(LogTemp, Log, TEXT("MyCharacter: JumpscareBaslat kurban=%s"), *Kurban->GetName());

	// Kurban "ölü" işareti jumpscare BİTİNCE (UEtkilesimSunucu::ServerOlumTamamlandi) konur;
	// aksi hâlde son oyuncunun sunumu daha oynarken oyun sonu ekranı gelirdi.
	KizBeyniniDurdur();
	MulticastJumpscare(Kurban);
}

void AMyCharacter::MulticastJumpscare_Implementation(APawn* Kurban)
{
	SetActorHiddenInGame(true);
	if (Kurban && Kurban->IsLocallyControlled())
	{
		JumpscareOnIsaret(Kurban);
	}
}

void AMyCharacter::JsSesleriYukle()
{
	auto Y = [](TObjectPtr<USoundBase>& P, const TCHAR* Yol)
	{
		if (!P)
		{
			P = LoadObject<USoundBase>(nullptr, Yol);
		}
	};
	Y(JsHitSesi, TEXT("/Game/Audio/Jumpscare/JS_Hit.JS_Hit"));
	Y(JsBeklentiSesi, TEXT("/Game/Audio/Jumpscare/JS_Beklenti.JS_Beklenti"));
	Y(JsSubSesi, TEXT("/Game/Audio/Jumpscare/JS_Sub.JS_Sub"));
	Y(JsTizSesi, TEXT("/Game/Audio/Jumpscare/JS_Tiz.JS_Tiz"));
	Y(JsCeneSesi, TEXT("/Game/Audio/Jumpscare/JS_Cene.JS_Cene"));
	Y(JsCinlamaSesi, TEXT("/Game/Audio/Jumpscare/JS_Cinlama.JS_Cinlama"));
	Y(JsOnUgultuSesi, TEXT("/Game/Audio/Jumpscare/JS_OnUgultu.JS_OnUgultu"));
	Y(JsBogmaSesi, TEXT("/Game/Audio/Jumpscare/JS_Bogma.JS_Bogma"));
	Y(JsDusmeSesi, TEXT("/Game/Audio/Jumpscare/JS_Dusme.JS_Dusme"));
	if (JsBamSesleri.Num() == 0)
	{
		for (int32 I = 1; I <= 3; ++I)
		{
			if (USoundBase* Ses = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Audio/Harita/JS_Bam_%d.JS_Bam_%d"), I, I))) { JsBamSesleri.Add(Ses); }
		}
	}
	if (JsCiglikSesleri.Num() == 0)
	{
		// Gerçek (CC0) kayıtlardan türetilmiş çığlıklar öncelikli; yoksa eski JS_Ciglik_* kullanılır.
		for (int32 I = 1; I <= 4; ++I)
		{
			if (USoundBase* Ses = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Audio/Jumpscare/JS_CigG_%d.JS_CigG_%d"), I, I)))
			{
				JsCiglikSesleri.Add(Ses);
			}
		}
	}
	if (JsCiglikSesleri.Num() == 0)
	{
		for (int32 I = 1; I <= 3; ++I)
		{
			if (USoundBase* Ses = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Audio/Jumpscare/JS_Ciglik_%d.JS_Ciglik_%d"), I, I)))
			{
				JsCiglikSesleri.Add(Ses);
			}
		}
	}
}

void AMyCharacter::JsSesCal(USoundBase* Ses, float Seviye)
{
	if (Ses)
	{
		UGameplayStatics::PlaySound2D(this, Ses, Seviye * JsSesCarpani());
	}
}

// Beklenti ve jumpscare boyunca diğer seslerin (ambiyans, müzik) seviyesini düşürür / geri getirir.
void AMyCharacter::SesKis(bool bKis)
{
	if (bKis)
	{
		KisKayit.Reset();
		for (TObjectIterator<UAudioComponent> It; It; ++It)
		{
			UAudioComponent* A = *It;
			if (A && A->GetWorld() == GetWorld() && A->IsPlaying())
			{
				KisKayit.Add(A, A->VolumeMultiplier);
				A->SetVolumeMultiplier(A->VolumeMultiplier * JsDuckOrani);
			}
		}
	}
	else
	{
		for (const TPair<TWeakObjectPtr<UAudioComponent>, float>& K : KisKayit)
		{
			if (UAudioComponent* A = K.Key.Get())
			{
				A->SetVolumeMultiplier(K.Value);
			}
		}
		KisKayit.Reset();
	}
}

void AMyCharacter::WidgetBilesenleriniGizle()
{
	// "Q Aç: Koridor" gibi yazılar viewport'ta değil, kapıya bağlı WidgetComponent olabilir.
	for (TObjectIterator<UWidgetComponent> It; It; ++It)
	{
		UWidgetComponent* WC = *It;
		if (WC && WC->GetWorld() == GetWorld() && WC->IsVisible())
		{
			GizlenenWidgetBil.Add(WC);
			WC->SetVisibility(false);
		}
	}
}

void AMyCharacter::EtkilesimBilesenleriniDurdur(APawn* Kurban, bool bDurdur)
{
	if (!bDurdur)
	{
		for (const TWeakObjectPtr<UActorComponent>& C : DurdurulanBilesenler)
		{
			if (UActorComponent* B = C.Get())
			{
				B->SetComponentTickEnabled(true);
			}
		}
		DurdurulanBilesenler.Reset();
		return;
	}

	TArray<UActorComponent*> Liste;
	if (Kurban)
	{
		Kurban->GetComponents(Liste);
		if (AController* K = Kurban->GetController())
		{
			TArray<UActorComponent*> KL;
			K->GetComponents(KL);
			Liste.Append(KL);
		}
	}
	DurdurulanBilesenler.Reset();
	for (UActorComponent* C : Liste)
	{
		if (!C)
		{
			continue;
		}
		const FString Ad = C->GetClass()->GetName();
		if (Ad.Contains(TEXT("Etkilesim")) || Ad.Contains(TEXT("Vurgu")))
		{
			UE_LOG(LogTemp, Log, TEXT("MyCharacter: etkilesim bileseni bulundu: %s (tick=%d)"), *Ad, C->IsComponentTickEnabled() ? 1 : 0);
		}
		// Yalnız görsel ipucu bileşeni; sunucu RPC'lerini taşıyan UEtkilesimSunucu'ya dokunma.
		if (Ad.Contains(TEXT("Vurgu")) && C->IsComponentTickEnabled())
		{
			C->SetComponentTickEnabled(false);
			DurdurulanBilesenler.Add(C);
		}
	}
}

void AMyCharacter::HudGizle()
{
	WidgetBilesenleriniGizle();
	TArray<UUserWidget*> Widgetlar;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(this, Widgetlar, UUserWidget::StaticClass(), false);
	for (UUserWidget* W : Widgetlar)
	{
		if (W && W != KanWidgetOrnegi && W->IsInViewport() && W->GetVisibility() != ESlateVisibility::Collapsed)
		{
			GizlenenHud.Emplace(W, W->GetVisibility());
			W->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

// A: tam sekans (beklenti + sakin başlangıç). B: hızlı, yüz zaten bozulmuş. Arka arkaya aynı varyant çıkmaz.
void AMyCharacter::VaryantSec()
{
	OyunVaryant = (SonVaryant < 0) ? FMath::RandRange(0, 1) : 1 - SonVaryant;
	SonVaryant = OyunVaryant;
	const bool bB = (OyunVaryant == 1);
	const float DonusumAni = bB ? NormalSure * 0.3f : NormalSure;
	EfGozAni = DonusumAni;
	EfAgizGecikmesi = DonusumAni + 0.06f;
	EfCiglikGecikmesi = bFlasStili ? 0.0f : DonusumAni + 0.02f;   // flaş 3'te çığlık aynı karede
	// İlk ölümde tam etki; sonrakilerde %15 kısa (tekrar oynayanı yormamak için).
	EfSure = JumpscareSuresi * (OlumSayaci > 0 ? 0.85f : 1.0f) * (bB ? 0.8f : 1.0f);
	DutchRollEf = (FMath::RandBool() ? 1.0f : -1.0f) * FMath::RandRange(JumpscareRoll * 0.6f, JumpscareRoll);
	bCeneCaldi = false;
	// Scare tipi (ses + zamanlama): mevcut A/B varyantının ÜSTÜNE, art arda aynı tip seçilmeden. Liste boşsa hiçbir şey değişmez.
	VaryantIndeksi = -1;
	if (JsVaryantlar.Num() > 0)
	{
		int32 Sec = FMath::RandRange(0, JsVaryantlar.Num() - 1);
		if (JsVaryantlar.Num() > 1 && Sec == SonVaryantIndeksi)
		{
			Sec = (Sec + 1) % JsVaryantlar.Num();
		}
		VaryantIndeksi = Sec;
		SonVaryantIndeksi = Sec;
		EfSure *= FMath::Max(0.2f, JsVaryantlar[Sec].EfSureCarpani);
	}
	UE_LOG(LogTemp, Log, TEXT("MyCharacter: jumpscare varyant=%d tip=%d sure=%.2f roll=%.1f"), OyunVaryant, VaryantIndeksi, EfSure, DutchRollEf);
}

void AMyCharacter::JumpscareOnIsaret(APawn* Kurban)
{
	if (!Kurban)
	{
		return;
	}
	VaryantSec();
	JsSesleriYukle();
	EtkilesimBilesenleriniDurdur(Kurban, true);

	// SIRA: önce halüsinasyon (sahte kız kısaca belirir; ses kısılmadan, HUD açıkken), sonra şimşekli gösterim, sonra jumpscare.
	if (bFlasStili && bHalusinasyonOnce && HalusinasyonOnSure > 0.05f)
	{
		if (UHalusinasyonBileseni* Halu = Kurban->FindComponentByClass<UHalusinasyonBileseni>())
		{
			if (Halu->ZorlaTetikle(false))
			{
				UE_LOG(LogTemp, Log, TEXT("MyCharacter: jumpscare oncesi halusinasyon (%.1f sn)"), HalusinasyonOnSure);
				TWeakObjectPtr<APawn> KurbanH = Kurban;
				GetWorldTimerManager().SetTimer(HalusinasyonOnTimer, FTimerDelegate::CreateWeakLambda(this, [this, KurbanH]()
				{
					if (KurbanH.IsValid())
					{
						JumpscareOnIsaretDevam(KurbanH.Get());
					}
				}), HalusinasyonOnSure, false);
				return;
			}
		}
	}
	JumpscareOnIsaretDevam(Kurban);
}

void AMyCharacter::JumpscareOnIsaretDevam(APawn* Kurban)
{
	if (!Kurban)
	{
		return;
	}
	HudGizle();
	SesKis(true);
	float OnSure = bFlasStili ? FlasOnSure : ((OyunVaryant == 1) ? FMath::Min(JumpscareOnSure, 0.25f) : JumpscareOnSure);
	if (JsVaryantlar.IsValidIndex(VaryantIndeksi))
	{
		OnSure *= FMath::Max(0.1f, JsVaryantlar[VaryantIndeksi].OnSureCarpani);   // scare tipine göre beklenti süresi
	}
	// Fener strobe'u (0.07 sn aç/kapa) artık yalnız bFlasOnFenerTitre açıksa; titreme oyunda kız yakınken (UFenerPili).
	const bool bTitremeYok = FlasAzaltMi() || CVarJsTitremeAzalt.GetValueOnGameThread() > 0 || (bFlasStili && !bFlasOnFenerTitre);
	if (OnSure <= 0.01f)
	{
		JumpscareYerelSec(Kurban);
		return;
	}
	// Şimşekten önce çalan gerilim sesleri: flaş stilinde kullanıcı istemedi (bFlasOnSes kapalı); eski stilde aynen çalar.
	if (!bFlasStili || bFlasOnSes)
	{
		JsSesCal(JsOnUgultuSesi, 0.7f);
		if (bFlasStili && AktifBeklentiSesi())
		{
			JsSesCal(AktifBeklentiSesi(), 0.95f);   // yükselen gerilim: flaş geldiği anda ses kesilir (ortam sesi kısıldığı için)
		}
	}

	// Beklenti: fener titrer (kısa söner-yanar), sonra yüz birden belirir.
	TWeakObjectPtr<USpotLightComponent> Spot = Kurban->FindComponentByClass<USpotLightComponent>();
	TWeakObjectPtr<APawn> KurbanZ = Kurban;
	const bool bAcikti = Spot.IsValid() && Spot->IsVisible();
	TSharedRef<int32> Sayac = MakeShared<int32>(0);

	GetWorldTimerManager().SetTimer(OnIsaretTimer, FTimerDelegate::CreateWeakLambda(this, [Spot, bAcikti, Sayac, bTitremeYok]()
	{
		++(*Sayac);
		if (Spot.IsValid())
		{
			Spot->SetVisibility((bTitremeYok || (*Sayac % 2 == 0)) ? bAcikti : false);
		}
	}), 0.07f, true);

	FTimerHandle Bitis;
	GetWorldTimerManager().SetTimer(Bitis, FTimerDelegate::CreateWeakLambda(this, [this, Spot, bAcikti, KurbanZ]()
	{
		GetWorldTimerManager().ClearTimer(OnIsaretTimer);
		if (Spot.IsValid())
		{
			Spot->SetVisibility(bAcikti);
		}
		if (KurbanZ.IsValid())
		{
			JumpscareYerelSec(KurbanZ.Get());
		}
	}), OnSure, false);
}

void AMyCharacter::JumpscareYerelTemizle()
{
	bJumpscareAktif = false;
	bDusuyor = false;
	bKarartiyor = false;
	GetWorldTimerManager().ClearTimer(JumpscareTimerHandle);
	GetWorldTimerManager().ClearTimer(OlumEkraniTimerHandle);
	FlasTemizle();
	GetWorldTimerManager().ClearTimer(FlasCinlamaTimer);
	if (UAudioComponent* Cinlama = FlasCinlama.Get())
	{
		SesiSondur(Cinlama, JsTemizleSonumSn);
	}
	JumpscareIsiklariniKaldir();
	if (KanWidgetOrnegi)
	{
		KanWidgetOrnegi->RemoveFromParent();
		KanWidgetOrnegi = nullptr;
	}
	if (USkeletalMeshComponent* Korku = KorkuMesh.Get())
	{
		GozleriKaldir();
		Korku->SetHiddenInGame(true, true);
	}
}

void AMyCharacter::JumpscareYerel(APawn* OyuncuPawn)
{
	APlayerController* PC = OyuncuPawn ? Cast<APlayerController>(OyuncuPawn->GetController()) : nullptr;
	if (!PC) return;

	UCameraComponent* Kamera = OyuncuPawn->FindComponentByClass<UCameraComponent>();
	if (!Kamera) return;

	YerelPC = PC;
	YerelKurban = OyuncuPawn;

	// 2) Korku mesh'inin kafasını kadraja oturt.
	// NOT: Bileşeni kameraya yeniden bağlamak (AttachToComponent) kalıcı olmuyor —
	// bir kare sonra SCS'teki ebeveynine (korkunoktası) geri dönüyor. Bu yüzden
	// ebeveyne hiç dokunmuyoruz; hedefi doğrudan DÜNYA uzayında kuruyoruz.
	// korkunoktası zaten kameranın çocuğu olduğu için mesh kamerayı takip etmeye devam eder.
	if (USkeletalMeshComponent* Korku = KorkuMeshiBul(OyuncuPawn))
	{
		// Önce AĞZI KAPALI mesh (varsa): kız ağzı kapalı belirsin, ağız ancak
		// çekme anında açılsın. Yüzde kalıcı delik olduğu için kapalı ağız
		// morph'la değil, ayrı mesh'le sağlanıyor.
		if (KorkuMeshKapali)
		{
			Korku->SetSkeletalMeshAsset(KorkuMeshKapali);
		}
		else if (KorkuMeshVarligi)
		{
			Korku->SetSkeletalMeshAsset(KorkuMeshVarligi);
		}
		bMeshDegisti = (KorkuMeshKapali == nullptr) && !bAgizHepKapali;

		// Gizliyken/kadraj dışındayken de poz işlensin: kafa kemiğinin canlı konumunu
		// her kare okuyacağız, bayat poz yüzü yanlış yere oturtur.
		Korku->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

		// Kolların kameraya uzanma animasyonu.
		UAnimSequenceBase* Anim = KorkuAnimasyonu
			? KorkuAnimasyonu.Get()
			: Cast<UAnimSequenceBase>(Korku->AnimationData.AnimToPlay.Get());
		if (Anim)
		{
			Korku->SetAnimationMode(EAnimationMode::AnimationSingleNode);
			Korku->SetAnimation(Anim);
			Korku->SetPlayRate(KorkuAnimHizi);
			Korku->SetPosition(FMath::Clamp(KorkuAnimBaslangici, 0.0f, Anim->GetPlayLength()));
			if (bKorkuAnimDondur)
			{
				Korku->Stop();
			}
			else
			{
				Korku->Play(false);
			}
		}

		KorkuMesh = Korku;
		KorkuKamera = Kamera;

		// Kamerayı bu andan sonra biz süreceğiz (sallama bileşen üzerinden olacak).
		// Kontrolcü dönüşü kapanırken görüntü zıplamasın diye dünya dönüşünü koruyoruz.
		const FRotator KamDunyaRot = Kamera->GetComponentRotation();
		Kamera->bUsePawnControlRotation = false;
		Kamera->SetWorldRotation(KamDunyaRot);
		KameraTabanRot = Kamera->GetRelativeRotation();
		KameraTabanKonum = Kamera->GetRelativeLocation();
		KameraTabanFov = Kamera->FieldOfView;
		{
			// Kenarlarda koyu vinyet + kromatik sapma (jumpscare boyunca).
			FPostProcessSettings& JPP = Kamera->PostProcessSettings;
			JPP.bOverride_SceneFringeIntensity = true;
			JPP.SceneFringeIntensity = JumpscareFringe;
			JPP.bOverride_VignetteIntensity = true;
			JPP.VignetteIntensity = JumpscareVinyet;
			JPP.bOverride_FilmGrainIntensity = true;
			JPP.FilmGrainIntensity = 0.15f;
			JPP.bOverride_ColorSaturation = true;
			JPP.ColorSaturation = FVector4(1.0, 1.0, 1.0, 1.0);
			JPP.bOverride_ColorContrast = true;
			JPP.ColorContrast = FVector4(1.0, 1.0, 1.0, 1.0);
			JPP.bOverride_BloomIntensity = true;
			JPP.BloomIntensity = 0.5f;
			JPP.bOverride_MotionBlurAmount = true;
			JPP.MotionBlurAmount = 0.0f;
			if (UMaterialInterface* KM = bKanSicrama ? LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Jumpscare/M_PP_KanSicrama.M_PP_KanSicrama")) : nullptr)
			{
				KanSicramaMID = UMaterialInstanceDynamic::Create(KM, this);
				JPP.WeightedBlendables.Array.Reset();
				JPP.WeightedBlendables.Array.Add(FWeightedBlendable(1.0f, KanSicramaMID));
			}
		}

		// İlk kare: kız doğrudan burnumuzun dibinde belirir.
		KorkuMeshiYerlestir(MesafeHesapla(0.0f), FRotator::ZeroRotator);

		Korku->SetHiddenInGame(false, true);
		Korku->SetVisibility(true, true);
		Korku->SetLightingChannels(false, true, false);   // yalnız jumpscare ışıkları aydınlatır

		JumpscareGecen = 0.0f;
		bCiglikCaldi = false;
		bCeneCaldi = false;
		bBogmaSesiCaldi = false;
		// Vuruş: görüntünün aynı karesinde sert darbe + sub + tiz tını.
		JsSesleriYukle();
		JsSesCal(AktifVurusSesi(), 1.0f);
		JsSesCal(JsSubSesi, 0.9f);
		JsSesCal(JsTizSesi, 0.55f);
		bJumpscareAktif = true;
		bMeshDegisti = (KorkuMeshKapali == nullptr) && !bAgizHepKapali;

		// Çift ışık: çene altından kan kırmızısı anahtar + kamera hizasından
		// soğuk morg mavisi kontur (dişlerin sivriliğini parlatır).
		if (bJumpscareIsiklari)
		{
			JumpscareIsiklariniKaldir();
			KanIsigi = IsikYarat(Kamera, KanIsikRengi, KanIsikSiddeti, KanIsikYaricapi);
			MorgIsigi = IsikYarat(Kamera, MorgIsikRengi, MorgIsikSiddeti, MorgIsikYaricapi);
			GozIsigi = IsikYarat(Kamera, GozIsikRengi, GozIsikSiddeti, GozIsikYaricap);   // yalnız göz bölgesi için zayıf dolgu
		}
	}

	// Gözler: saç perdesinin altında kaybolan gözlerin yerine iri, süt gibi bakışlı gözler.
	GozleriKur(KorkuMesh.Get());

	// Kafamızı tutuyor: bakışı ve hareketi kilitle, kurtulamayalım.
	if (bBakisiKilitle)
	{
		PC->SetIgnoreLookInput(true);
		PC->SetIgnoreMoveInput(true);
	}

	// 2b) Yüzü aydınlat — koridor karanlık olduğunda jumpscare siyah bir lekeye dönüşüyor.
	if (bIsikTakviyesi)
	{
		TArray<UPointLightComponent*> Isiklar;
		OyuncuPawn->GetComponents<UPointLightComponent>(Isiklar);
		for (UPointLightComponent* Isik : Isiklar)
		{
			// Spot ışık (fener) hariç; sadece noktasal dolgu ışığını kullan.
			if (Isik && !Isik->IsA<USpotLightComponent>())
			{
				const FRotator KamRot2 = Kamera->GetComponentRotation();
				Isik->SetWorldLocation(Kamera->GetComponentLocation()
					+ KamRot2.Vector() * IsikOnMesafe
					+ FRotationMatrix(KamRot2).GetUnitAxis(EAxis::Z) * IsikDikeyOfset);
				Isik->SetIntensity(IsikYogunlugu);
				Isik->SetAttenuationRadius(IsikYaricapi);
				Isik->SetVisibility(true);
			}
		}
	}

	// 3) Kamera sarsıntısı.
	if (SarsintiSinifi)
	{
		PC->ClientStartCameraShake(SarsintiSinifi, SarsintiSiddeti);
	}

	// 4) Çığlık burada DEĞİL: Tick içinde CiglikGecikmesi dolunca, yani kollar
	// bizi kendine çektiği anda patlıyor.

	// 5) Arka planı bulanıklaştır; odak yüzün mesafesinde olduğu için yüz net kalır.
	if (bBlurAktif)
	{
		// MinFstop'a dokunulmuyor: 0'a sabitlemek diyafram simülasyonunu bozup
		// odak düzlemindeki yüzü de bulanıklaştırıyordu.
		FPostProcessSettings& PP = Kamera->PostProcessSettings;
		PP.bOverride_DepthOfFieldFocalDistance = true;
		PP.DepthOfFieldFocalDistance = YuzMesafesi;
		PP.bOverride_DepthOfFieldFstop = true;
		PP.DepthOfFieldFstop = BlurFStop;
		PP.bOverride_DepthOfFieldSensorWidth = true;
		PP.DepthOfFieldSensorWidth = BlurSensorGenisligi;
	}

	// 5b) Ambiyansı karart.
	if (!FMath::IsNearlyZero(PozlamaDusurme))
	{
		FPostProcessSettings& PP = Kamera->PostProcessSettings;
		PP.bOverride_AutoExposureBias = true;
		PP.AutoExposureBias = PozlamaDusurme;
	}

	// 5c) Kan lekelerini ekrana bas.
	if (KanWidget && !KanWidgetOrnegi)
	{
		KanWidgetOrnegi = CreateWidget<UUserWidget>(PC, KanWidget);
		if (KanWidgetOrnegi)
		{
			KanWidgetOrnegi->AddToViewport(5);
		}
	}

	// 6) Yüz ekranda kaldıktan sonra karartma + ölüm ekranı.
	GetWorldTimerManager().SetTimer(
		JumpscareTimerHandle, this, &AMyCharacter::JumpscareBitir,
		FMath::Max(0.05f, EfSure), false);
}

void AMyCharacter::JumpscareBitir()
{
	// Ses aniden kesilir, kulak çınlaması kalır (ölüm ekranında da sürer).
	JsSesCal(JsCinlamaSesi, 0.55f);
	// Yüz ekranda kaldıktan sonra karakter yere yığılır, sonra ölüm ekranı gelir.
	DusmeyeBasla();
}

void AMyCharacter::DusmeyeBasla()
{
	// Sallamayı bırak ve kamerayı sarsıntısız tabanına döndür; devrilme oradan başlasın.
	bJumpscareAktif = false;
	if (UCameraComponent* KorkuKam = KorkuKamera.Get())
	{
		KorkuKam->SetRelativeRotation(KameraTabanRot);
		KorkuKam->SetRelativeLocation(KameraTabanKonum);
	}

	if (!bDusmeAktif)
	{
		OlumEkraniGoster();
		return;
	}

	APawn* OyuncuPawn = YerelKurban.Get();
	UCameraComponent* Kamera = OyuncuPawn ? OyuncuPawn->FindComponentByClass<UCameraComponent>() : nullptr;

	if (!Kamera)
	{
		OlumEkraniGoster();
		return;
	}

	// Kız bizimle birlikte devrilmesin: kamera zincirinden ayır, dünyada dik kalsın.
	if (USkeletalMeshComponent* Korku = KorkuMeshiBul(OyuncuPawn))
	{
		KorkuEbeveyn = Korku->GetAttachParent();
		KorkuGoreliDonusum = Korku->GetRelativeTransform();
		Korku->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
	}

	// Kontrolcü dönüşü her kare kamerayı ezmesin, yoksa devrilme görünmez.
	Kamera->bUsePawnControlRotation = false;

	DusenKamera = Kamera;
	DusmeBaslangicRot = Kamera->GetRelativeRotation();
	DusmeBaslangicKonum = Kamera->GetRelativeLocation();
	DusmeGecen = 0.0f;
	bDusuyor = true;
	JsSesCal(JsDusmeSesi, 0.9f);
}

// ================= OYUN SONU (THE END) =================

void AMyCharacter::MesafeKontrolEt()
{
}

void AMyCharacter::OlumEkraniGoster()
{
	APlayerController* PC = YerelPC.Get();
	if (!PC) return;

	JumpscareIsiklariniKaldir();

	// Flaş jumpscare'de ekran zaten siyah: fade'e yeniden başlamak bir kare aydınlık verirdi.
	const bool bZatenSiyah = bFlasSiyah;
	bFlasSiyah = false;
	if (!bZatenSiyah)
	{
		PC->PlayerCameraManager->StartCameraFade(0.0f, 1.0f, KararmaSuresiToplam, FLinearColor::Black, false, true);
	}

	// Kan lekeleri de ekranla birlikte sönsün (kamera fade'i UI'ı etkilemez).
	KarartmaGecen = 0.0f;
	bKarartiyor = !bZatenSiyah;

	GetWorldTimerManager().SetTimer(OlumEkraniTimerHandle, [this]()
	{
		bKarartiyor = false;
		if (bFlasDusmeyeGecti)
		{
			// Uzun bitişte flaş artıkları (şimşek ışığı, kapatılan sahne ışıkları, sesler) ekran siyahken toplanır.
			bFlasDusmeyeGecti = false;
			FlasTemizle();
		}
		if (KanWidgetOrnegi)
		{
			KanWidgetOrnegi->RemoveFromParent();
			KanWidgetOrnegi = nullptr;
		}

		// Sunucu karar verir: başka yaşayan oyuncu varsa bu oyuncu izleyici olur, yoksa herkese
		// GAME OVER -> YOU DIED ekranı gider (dört bitiş senaryosunun ortak ekranı).
		if (APawn* Kurban = YerelKurban.Get())
		{
			if (UEtkilesimSunucu* Bilesen = Kurban->FindComponentByClass<UEtkilesimSunucu>())
			{
				Bilesen->OlumTamamlandi();
				return;
			}
		}
		UOyunSonu::Goster(this, EOyunSonuTuru::Jumpscare, FString());
	}, bZatenSiyah ? 0.01f : KararmaSuresiToplam, false);
}

// ================= FENER FLAŞI TARZI JUMPSCARE =================

void AMyCharacter::JumpscareYerelSec(APawn* OyuncuPawn)
{
	if (bFlasStili)
	{
		FlasYerelBaslat(OyuncuPawn);
	}
	else
	{
		JumpscareYerel(OyuncuPawn);
	}
}

void AMyCharacter::FlasSesCal(USoundBase* Ses, float Seviye, float Perde)
{
	if (!Ses)
	{
		return;
	}
	if (UAudioComponent* A = UGameplayStatics::SpawnSound2D(this, Ses, Seviye * JsSesCarpani(), Perde))
	{
		FlasSesleri.Add(A);
	}
}

// Yalnız yakalanan oyuncunun kendi pawn/controller'ı kullanılır (GetPlayerController(0) yok): efektler başka
// oyuncunun ekranında çalışmaz çünkü bu fonksiyona yalnız IsLocallyControlled() olan kurban girer.
void AMyCharacter::FlasYerelBaslat(APawn* OyuncuPawn)
{
	APlayerController* PC = OyuncuPawn ? Cast<APlayerController>(OyuncuPawn->GetController()) : nullptr;
	UCameraComponent* Kamera = OyuncuPawn ? OyuncuPawn->FindComponentByClass<UCameraComponent>() : nullptr;
	USkeletalMeshComponent* Korku = KorkuMeshiBul(OyuncuPawn);
	if (!PC || !Kamera || (!bFlasGercekKiz && !Korku))
	{
		JumpscareYerel(OyuncuPawn);   // rig bulunamadı: eski sürüşe düş
		return;
	}

	YerelPC = PC;
	YerelKurban = OyuncuPawn;
	bFlasAzaltOturum = FlasAzaltMi();
	bFlasDusmeyeGecti = false;

	if (Korku && !bFlasGercekKiz)   // rig mesh'i yalnız gerçek-kız kapalıyken kullanılır
	{
	if (KorkuMeshKapali)
	{
		Korku->SetSkeletalMeshAsset(KorkuMeshKapali);
	}
	else if (KorkuMeshVarligi)
	{
		Korku->SetSkeletalMeshAsset(KorkuMeshVarligi);
	}
	bMeshDegisti = true;
	Korku->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

	// Normal duruş: kollar yanda aşağıda (rig'in varsayılan pozu kolları öne uzatır).
	if (!NormalAnimasyonu)
	{
		NormalAnimasyonu = LoadObject<UAnimSequenceBase>(nullptr, TEXT("/Game/Jumpscare/AS_Kiz_Normal.AS_Kiz_Normal"));
	}
	if (NormalAnimasyonu)
	{
		Korku->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		Korku->SetAnimation(NormalAnimasyonu);
		Korku->SetPosition(0.0f);
		Korku->Play(false);
	}
	}

	// Haritaya uyum: bakış yönünde duvar varsa kızı onun önünde tut (300 cm koridorda duvarın içine girmesin).
	{
		float Sinir = FlasIzUzunlugu;
		FHitResult Vurus;
		FCollisionQueryParams Param(SCENE_QUERY_STAT(FlasIz), false, OyuncuPawn);
		Param.AddIgnoredActor(this);
		const FVector Bas = Kamera->GetComponentLocation();
		if (GetWorld() && GetWorld()->LineTraceSingleByChannel(Vurus, Bas, Bas + Kamera->GetForwardVector() * FlasIzUzunlugu, ECC_Visibility, Param))
		{
			Sinir = FMath::Max(Vurus.Distance - FlasDuvarPayi, FlasEnYakin);
		}
		FlasM1 = FMath::Min(FlasMesafe1, Sinir);
		FlasM2 = FMath::Min(FlasMesafe2, FMath::Max(Sinir * 0.55f, FlasEnYakin));
		FlasM3 = FMath::Min(FlasMesafe3, FMath::Max(Sinir * 0.3f, FlasEnYakin));
		UE_LOG(LogTemp, Log, TEXT("MyCharacter: flas mesafeleri %.0f / %.0f / %.0f (engel siniri %.0f)"), FlasM1, FlasM2, FlasM3, Sinir);
	}

	if (Korku && !bFlasGercekKiz)
	{
		Korku->SetLightingChannels(false, true, false);   // yalnız jumpscare ışıkları + fener (kanal 1 açılır) aydınlatır
		Korku->SetVisibility(true, true);
		Korku->SetHiddenInGame(true, true);               // flaşlar arası görünmez
	}
	else if (Korku)
	{
		Korku->SetHiddenInGame(true, true);               // gerçek kız kullanılıyor: rig mesh'i kapalı kalır
	}
	KorkuMesh = Korku;
	KorkuKamera = Kamera;

	// Yüz dokusu: bozulmuş.
	YuzMID = (Korku && !bFlasGercekKiz) ? Korku->CreateDynamicMaterialInstance(0) : nullptr;
	if (YuzMID)
	{
		YuzMID->SetScalarParameterValue(TEXT("Bozulma"), 1.0f);
		YuzMID->SetScalarParameterValue(TEXT("Parlaklik"), YuzParlaklik);
	}

	// Kamera: kontrolcü dönüşü kapanırken görüntü zıplamasın.
	const FRotator KamDunyaRot = Kamera->GetComponentRotation();
	Kamera->bUsePawnControlRotation = false;
	Kamera->SetWorldRotation(KamDunyaRot);
	KameraTabanRot = Kamera->GetRelativeRotation();
	KameraTabanKonum = Kamera->GetRelativeLocation();
	KameraTabanFov = Kamera->FieldOfView;
	{
		FPostProcessSettings& PP = Kamera->PostProcessSettings;
		PP.bOverride_VignetteIntensity = true;
		PP.VignetteIntensity = FlasVinyetBas;
		PP.bOverride_SceneFringeIntensity = true;
		PP.SceneFringeIntensity = 0.0f;
		PP.bOverride_MotionBlurAmount = true;
		PP.MotionBlurAmount = 0.0f;
		PP.WeightedBlendables.Array.Reset();   // eski sabit kan sıçraması yok
	}

	// Işıklar: dolgu ışıkları kapalı, fener loş; yüz yalnız fener + yandan kırmızı ışıkla görünür.
	JumpscareIsiklariniKaldir();
	FlasKapatilanIsiklar.Reset();
	TArray<UPointLightComponent*> Noktalar;
	OyuncuPawn->GetComponents<UPointLightComponent>(Noktalar);
	for (UPointLightComponent* Isik : Noktalar)
	{
		if (Isik && !Isik->IsA<USpotLightComponent>() && Isik->IsVisible())
		{
			FlasKapatilanIsiklar.Add(Isik);
			Isik->SetVisibility(false);
		}
	}
	FlasSpot = OyuncuPawn->FindComponentByClass<USpotLightComponent>();
	if (USpotLightComponent* Spot = FlasSpot.Get())
	{
		FlasSpotSiddet = Spot->Intensity;
		bFlasSpotGorunur = Spot->IsVisible();
		bFlasSpotKanal1 = Spot->LightingChannels.bChannel1;
		Spot->LightingChannels.bChannel1 = true;   // fener yüzü de aydınlatsın
		Spot->MarkRenderStateDirty();
		Spot->SetVisibility(false);
	}
	if (bFlasGercekKiz)
	{
		// Gerçek kız: oyuncunun bakış yönünde (yatay), kızın şu anki zemin yüksekliğinde belirir.
		FRotator Bakis = Kamera->GetComponentRotation();
		Bakis.Pitch = 0.0f;
		Bakis.Roll = 0.0f;
		FlasYon = Bakis.Vector();
		FlasOyuncuXY = OyuncuPawn->GetActorLocation();
		FlasZ = GetActorLocation().Z;

		// Şimşek: kanal 0 (gerçek kız ve harita aydınlanır), gölgeli, soğuk beyaz.
		FlasSimsek = NewObject<UPointLightComponent>(OyuncuPawn);
		if (FlasSimsek)
		{
			FlasSimsek->SetupAttachment(Kamera);
			FlasSimsek->RegisterComponent();
			FlasSimsek->AttachToComponent(Kamera, FAttachmentTransformRules::KeepRelativeTransform);
			FlasSimsek->SetMobility(EComponentMobility::Movable);
			FlasSimsek->SetLightColor(FlasSimsekRengi);
			FlasSimsek->SetAttenuationRadius(FlasSimsekYaricap);
			FlasSimsek->SetIntensity(0.0f);
			FlasSimsek->SetCastShadows(true);
			FlasSimsek->LightingChannels.bChannel0 = true;
			FlasSimsek->SetVisibility(false);
		}

		// Yüz ışığı: kameranın hemen önünde, yumuşak, GÖLGESİZ (saç perdesi yüze gölge düşürmesin); yalnız son flaş + boğmada yanar.
		FlasYuzIsigi = NewObject<UPointLightComponent>(OyuncuPawn);
		if (FlasYuzIsigi)
		{
			FlasYuzIsigi->SetupAttachment(Kamera);
			FlasYuzIsigi->RegisterComponent();
			FlasYuzIsigi->AttachToComponent(Kamera, FAttachmentTransformRules::KeepRelativeTransform);
			FlasYuzIsigi->SetMobility(EComponentMobility::Movable);
			FlasYuzIsigi->SetLightColor(FLinearColor(1.0f, 0.92f, 0.84f, 1.0f));
			FlasYuzIsigi->SetAttenuationRadius(FlasYuzIsikYaricap);
			FlasYuzIsigi->SetIntensity(FlasYuzIsikSiddeti);
			FlasYuzIsigi->SetCastShadows(false);
			// YALNIZ kanal 1: çevreyi (duvar, tavan, zemin) aydınlatmaz, yalnız ışık kanalı 1'e alınan kızı. (Yoksa çevreyi turuncu boyar.)
			FlasYuzIsigi->LightingChannels.bChannel0 = false;
			FlasYuzIsigi->LightingChannels.bChannel1 = true;
			FlasYuzIsigi->SetRelativeLocation(FVector(6.0f, 0.0f, 6.0f));
			FlasYuzIsigi->SetVisibility(false);
		}

		// Kız ışık kanalı 1'e de girer (yüz ışığı yalnız ona vurur); bitince eski kanallara döner.
		if (GetMesh())
		{
			GetMesh()->SetLightingChannels(true, true, false);
			bKizKanalDegisti = true;
		}
		// Yüz kameraya tam yapışınca kırpılmasın: yakın kırpma düzlemi düşürülür (bitince 10 cm).
		const float YakinKirpmaDeger = UMahzenJumpscareAyar::Al()->bYeniSahne ? UMahzenJumpscareAyar::Al()->YakinKirpmaCm : FlasYakinKirpma;
		if (YakinKirpmaDeger > 0.0f && PC)
		{
			PC->ConsoleCommand(FString::Printf(TEXT("r.SetNearClipPlane %.1f"), YakinKirpmaDeger), false);
			bYakinKirpmaDegisti = true;
		}

		// Yüz derisi: jumpscare süresince kızın materyalindeki Parlaklik yükselir (bitince eskiye döner).
		KizMID = GetMesh() ? GetMesh()->CreateDynamicMaterialInstance(0) : nullptr;
		if (KizMID)
		{
			KizParlaklikOnceki = KizMID->K2_GetScalarParameterValue(TEXT("Parlaklik"));
			KizMID->SetScalarParameterValue(TEXT("Parlaklik"), FlasYuzParlaklik);
			if (CVarJsGorunum.GetValueOnGameThread() > 0)
			{
				KizMID->SetScalarParameterValue(TEXT("DalgaGuc"), FlasSacDalga);   // saç/elbise dalgası (materyalde yoksa etkisiz)
			}
		}
		if (CVarJsGorunum.GetValueOnGameThread() > 0)
		{
			FlasGozleriKur();
		}
		FlasSimsekSesleri.Reset();
		for (int32 I = 1; I <= 3; ++I)
		{
			// Gerçek gök gürültüsü kaydı (CC0); yoksa sentez sese düşer.
			USoundBase* G = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Audio/Jumpscare/JS_SimsekG_%d.JS_SimsekG_%d"), I, I));
			if (!G)
			{
				G = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Audio/Jumpscare/JS_Simsek_%d.JS_Simsek_%d"), I, I));
			}
			FlasSimsekSesleri.Add(G);
		}
		FlasVurusG = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Jumpscare/JS_VurusG.JS_VurusG"));
	}
	else
	{
		KanIsigi = IsikYarat(Kamera, KanIsikRengi, FlasKanSiddeti, FlasKanYaricap);
		if (KanIsigi)
		{
			KanIsigi->SetVisibility(false);
		}
	}

	if (bBakisiKilitle)
	{
		PC->SetIgnoreLookInput(true);
		PC->SetIgnoreMoveInput(true);
	}

	FlasGecen = 0.0f;
	FlasIsik = 0.0f;
	bYsSahneBasladi = false;
	bYsVurusCaldi = false;
	bYsSesKisik = false;
	YsSonPoz = -1;
	YsSonrakiPozSn = 0.0f;
	YsBulanikKalan = 0.0f;
	YsCiglikBitis = 0.0f;
	FlasSonPencere = -2;
	bFlasKesildi = false;
	bFlasSiyah = false;
	FlasRollIsaret = FMath::RandBool() ? 1.0f : -1.0f;
	bFlasAktif = true;
}

void AMyCharacter::FlasGuncelle(float DeltaTime)
{
	UCameraComponent* Kamera = KorkuKamera.Get();
	USkeletalMeshComponent* Korku = KorkuMesh.Get();
	APlayerController* PC = YerelPC.Get();
	if (!Kamera || (!Korku && !bFlasGercekKiz) || !PC)
	{
		bFlasAktif = false;
		return;
	}

	FlasGecen += DeltaTime;
	const float T = FlasGecen;
	const bool bAz = bFlasAzaltOturum;
	const float SarsC = FMath::Clamp(CVarJsSarsinti.GetValueOnGameThread(), 0.0f, 2.0f);   // erişilebilirlik: ekran sarsıntısı çarpanı
	const bool bGor = CVarJsGorunum.GetValueOnGameThread() > 0;   // görünüm katmanı (siluet, hit-stop, dolly zoom, gözler...)

	// 29.11: yeni jumpscare sahnesi (MahzenJumpscareAyar::bYeniSahne). Kapalıysa eski flaş zinciri aşağıda aynen çalışır.
	if (bFlasGercekKiz && UMahzenJumpscareAyar::Al()->bYeniSahne)
	{
		// Gerçek zaman: sessizlikte oyun zamanı durdurulabilir (ekran donuk), sayaç dilation'dan bağımsız işlesin.
		const float GercekDt = FMath::Max(0.0f, static_cast<float>(FApp::GetDeltaTime()));
		FlasGecen += GercekDt - DeltaTime;
		YeniSahneGuncelle(GercekDt);
		return;
	}

	// Pencere zaman çizelgesi: [flaş1: büyük şimşek][ara][flaş2: yüz kameraya yapışır] -> kes. "Azalt": yalnız son flaş.
	// (Pencere indeksleri korunur: 0 = ilk flaş, 2 = son flaş; eski ortadaki flaş (1) kaldırıldı.)
	const float S1 = 0.0f, E1 = S1 + FlasSure1;
	const float S3 = bAz ? 0.0f : E1 + FlasAra;
	const float E3 = S3 + FlasSure3;
	const float Kesme = bAz ? E3 + 0.2f : E3;
	// Uzun bitiş: son flaştan sonra BOĞMA evresi (pencere 3: yüz yapışık, loş titremesiz ışık), sonra devrilme.
	const float BogmaSure = bFlasUzunBitis ? FMath::Max(0.0f, FlasBogmaSure) : 0.0f;
	const float EB = E3 + BogmaSure;

	int32 Pencere = -1;
	if (!bFlasKesildi && !bFlasDusmeyeGecti)
	{
		if (!bAz && T >= S1 && T < E1) Pencere = 0;
		else if (T >= S3 && T < E3) Pencere = 2;
		else if (BogmaSure > 0.0f && T >= E3 && T < EB) Pencere = 3;
	}

	// Pencere değişimi: görünürlük ve ses AYNI karede.
	if (Pencere != FlasSonPencere)
	{
		FlasSonPencere = Pencere;
		if (bFlasGercekKiz)
		{
			SetActorHiddenInGame(Pencere < 0);   // gerçek kız yalnız flaş anlarında (ve boğma evresinde) görünür
			if (Pencere >= 0 && Pencere != 3)
			{
				// İlk flaş: kayıtların en gürlüsü (indeks 2) tam seviyede; son flaş: indeks 1.
				const int32 GurIdx = Pencere == 0 ? 2 : 1;
				const float GurSeviye = Pencere == 0 ? FlasGurSeviye1 : FlasGurSeviye3;
				if (FlasSimsekSesleri.IsValidIndex(GurIdx))
				{
					FlasSesCal(FlasSimsekSesleri[GurIdx], GurSeviye, 1.0f);   // gök gürültüsü aynı karede
				}
			}
		}
		else
		{
			Korku->SetHiddenInGame(Pencere < 0, true);
		}
		if (Pencere == 0)
		{
			FlasSesCal(AktifVurusSesi(), FlasVurusSeviye1, 1.0f);   // gerilimli darbe (derin boom + uyumsuz tını), eski "tak" değil
		}
		else if (Pencere == 2)
		{
			// Çığlık + sub + tiz tını aynı karede; art arda aynı çığlık çıkmaz.
			if (JsCiglikSesleri.Num() > 0)
			{
				int32 Sec = FMath::RandRange(0, JsCiglikSesleri.Num() - 1);
				if (JsCiglikSesleri.Num() > 1 && Sec == FlasSonCiglik)
				{
					Sec = (Sec + 1) % JsCiglikSesleri.Num();
				}
				FlasSonCiglik = Sec;
				FlasSesCal(JsCiglikSesleri[Sec], CiglikSesSiddeti, 1.0f);
			}
			else
			{
				FlasSesCal(CiglikSesi, CiglikSesSiddeti, 1.0f);
			}
			FlasSesCal(JsSubSesi, 0.9f, 1.0f);
			if (FlasVurusG)
			{
				FlasSesCal(FlasVurusG, FlasVurusGSeviye, 1.0f);   // gerçek korku vuruşu (CC0), çığlıkla aynı karede
			}
			FlasSesCal(JsTizSesi, 0.55f, 1.0f);
		}
		else if (Pencere == 3)
		{
			FlasSesCal(JsBogmaSesi, 0.9f, 1.0f);   // boğma evresi: boğulma/çırpınma sesi
		}
	}

	// Işık zarfı: sert açılıp kapanır; "azalt" modunda ~0.08 sn'de yumuşak geçer. Boğma evresinde loş ve sabit.
	const float Hedef = Pencere == 3 ? FlasBogmaIsik : (Pencere >= 0 ? 1.0f : 0.0f);
	FlasIsik = bAz ? FMath::FInterpConstantTo(FlasIsik, Hedef, DeltaTime, 1.0f / 0.08f) : Hedef;
	const bool bIsikVar = FlasIsik > 0.01f;
	if (USpotLightComponent* Spot = FlasSpot.Get())
	{
		Spot->SetVisibility(bIsikVar && bFlasSpotGorunur);
		// Siluet flaşında (1) fener kısık: kız şimşeğin önünde yalnız siluet olsun.
		Spot->SetIntensity(FlasSpotSiddet * FlasFenerCarpan * FlasIsik * ((bGor && bFlasSiluet && Pencere == 0) ? FlasSiluetFener : 1.0f));
	}
	if (FlasYuzIsigi)
	{
		// Son flaş (2) ve boğma (3): yüz kameranın önünde, biraz ALTINDA yumuşak ışıkla görünür (alttan ışık), karanlık kalmaz.
		FlasYuzIsigi->SetVisibility(Pencere == 2 || Pencere == 3);
		FlasYuzIsigi->SetIntensity(FlasYuzIsikSiddeti);
		FlasYuzIsigi->SetRelativeLocation(FVector(6.0f, 0.0f, bGor ? -FlasYuzIsikAsagi : 6.0f));
	}
	if (bGor && FlasGozler.Num() > 0)
	{
		FlasGozleriGoster(Pencere == 2 || Pencere == 3);   // gözler yalnız yüz göründüğü anlarda
	}

	FPostProcessSettings& PP = Kamera->PostProcessSettings;
	FRotator Ek = FRotator::ZeroRotator;

	// Vuruş anlarında kısa kontrast darbesi (düz beyaz flaş yerine yüksek kontrast): ilk flaş ve son flaşın vuruş penceresi.
	// Fotosensitivite açıkken (bAz) ya da görünüm katmanı kapalıyken uygulanmaz; diğer karelerde 1'e döner.
	{
		const float KnHs = FMath::Max(0.0f, FlasHitStop);
		const float KnTp = T - S3;
		const bool bKontrast = bGor && !bAz && FlasKontrastVurus > 1.0f
			&& (Pencere == 0 || (Pencere == 2 && KnTp >= KnHs && KnTp < KnHs + 0.14f));
		const float Kn = bKontrast ? FlasKontrastVurus : 1.0f;
		PP.bOverride_ColorContrast = true;
		PP.ColorContrast = FVector4(Kn, Kn, Kn, 1.0f);
	}
	if (Pencere == 2)
	{
		const float Tp = T - S3;
		const float Oran = FMath::Clamp(Tp / FMath::Max(0.02f, FlasSure3), 0.0f, 1.0f);
		const float W = 2.0f * PI * Tp;
		// Hit-stop: son flaşın ilk FlasHitStop sn'sinde kare "donar" (sarsıntı yok), sonra sarsıntı hızla açılır.
		const float HitStop = bGor ? FMath::Max(0.0f, FlasHitStop) : 0.0f;
		const float SarsK = HitStop > 0.0f ? FMath::SmoothStep(HitStop, HitStop + 0.04f, Tp) : 1.0f;
		Kamera->SetRelativeRotation(KameraTabanRot + FRotator(
			FlasSarsintiAci * SarsC * FMath::Sin(W * 7.0f),
			FlasSarsintiAci * SarsC * 0.8f * FMath::Sin(W * 9.0f + 1.3f),
			FlasRollIsaret * FlasRollAci * (0.8f + 0.2f * FMath::Sin(W * 11.0f))) * SarsK);
		PP.VignetteIntensity = FMath::Lerp(FlasVinyetBas, FlasVinyetSon, Oran);
		// Vuruşta renk ayrışması patlar (sarsıntı başlarken), sonra normal değere iner.
		PP.SceneFringeIntensity = (bGor && Tp >= HitStop && Tp < HitStop + 0.14f) ? FlasFringeVurus : FlasFringe;
		Ek.Yaw = FlasYuzYaw * FMath::Sin(2.0f * PI * FlasYuzHz * Tp);
		if (bGor)
		{
			Kamera->SetFieldOfView(KameraTabanFov + FlasFovArtis * Oran);   // dolly zoom: görüş açısı genişler
			FlasSeciciRenkAyarla(Kamera, FlasSeciciRenk);
		}
	}
	else if (Pencere == 3)
	{
		// Boğma: yüz kameraya yapışık, sarsıntı yavaş ve ağır (çırpınma, strobe DEĞİL), kamera sona doğru yukarı kalkar.
		const float Tb = T - E3;
		const float Ob = FMath::Clamp(Tb / FMath::Max(0.05f, BogmaSure), 0.0f, 1.0f);
		const float W = 2.0f * PI * Tb;
		const float A = FlasBogmaSarsinti * SarsC * (0.6f + 0.8f * Ob);
		Kamera->SetRelativeRotation(KameraTabanRot + FRotator(
			FlasBogmaPitch * FMath::InterpEaseIn(0.0f, 1.0f, Ob, 2.0f) + A * 0.5f * FMath::Sin(W * 3.3f),
			A * 0.6f * FMath::Sin(W * 2.1f + 0.8f),
			FlasRollIsaret * A * 0.9f * FMath::Sin(W * 2.9f + 1.7f)));
		PP.VignetteIntensity = FMath::Lerp(FlasVinyetSon, 0.9f, Ob);
		PP.SceneFringeIntensity = FlasFringe;
		Ek.Yaw = FlasYuzYaw * FMath::Sin(2.0f * PI * FlasYuzHz * Tb);
		if (bGor)
		{
			Kamera->SetFieldOfView(KameraTabanFov + FlasFovArtis * (1.0f - 0.6f * Ob));   // zoom yavaşça geri gelir
			FlasSeciciRenkAyarla(Kamera, FlasSeciciRenk);
		}
	}
	else
	{
		Kamera->SetRelativeRotation(KameraTabanRot);
		PP.VignetteIntensity = FlasVinyetBas;
		PP.SceneFringeIntensity = 0.0f;
	}

	if (Pencere >= 0)
	{
		const float Mesafe = Pencere == 0 ? FlasM1 : (Pencere == 1 ? FlasM2 : FlasM3);
		if (bFlasGercekKiz)
		{
			const float Yapisma = Pencere == 3 ? 1.0f : Pencere == 2 ? FMath::InterpEaseIn(0.0f, 1.0f, FMath::Clamp((FMath::Clamp((T - S3) / FMath::Max(0.02f, FlasSure3), 0.0f, 1.0f) - FlasYapismaBaslangic) / FMath::Max(0.05f, 1.0f - FlasYapismaBaslangic), 0.0f, 1.0f), 2.0f) : 0.0f;
			FlasKizYerlestir(Mesafe, 0.0f, Yapisma);   // yüz tam kameraya dönük: yaw titremesi yok
		}
		else
		{
			KorkuMeshiYerlestir(Mesafe, Ek);
		}
	}

	// Şimşek: pencere boyunca çakar (kısa titreşimle), pencere dışında zifiri karanlık.
	if (FlasSimsek)
	{
		const float Titrek = Pencere == 3 ? 1.0f : 1.0f - FlasSimsekTitrek * FMath::Clamp(0.5f + 0.5f * FMath::PerlinNoise1D(T * 90.0f + 7.0f), 0.0f, 1.0f);   // boğmada titreme yok (strobe olmasın)
		const FRotator KRot = Kamera->GetComponentRotation();
		// İlk flaş = BÜYÜK şimşek: çarpanla çok parlak + gerçek şimşek gibi çift çakma (parlar, kısa söner, tekrar patlar, söner).
		float SimsekCarpan = 1.0f;
		float SimsekZarf = 1.0f;
		if (Pencere == 0)
		{
			SimsekCarpan = FlasSimsekCarpan1;
			const float K = T - S1;
			if (K >= 0.08f && K < 0.13f)
			{
				SimsekZarf = 0.15f;
			}
			else if (K >= 0.20f)
			{
				SimsekZarf = FMath::Lerp(1.0f, 0.35f, FMath::Clamp((K - 0.20f) / 0.08f, 0.0f, 1.0f));
			}
		}
		FlasSimsek->SetVisibility(bIsikVar);
		FlasSimsek->SetIntensity(FlasSimsekSiddeti * FlasIsik * Titrek * SimsekCarpan * SimsekZarf);
		FVector SimsekKonum = Kamera->GetComponentLocation()
			+ FRotationMatrix(KRot).GetUnitAxis(EAxis::Z) * FlasSimsekYukari
			+ FRotationMatrix(KRot).GetUnitAxis(EAxis::Y) * FlasSimsekYan * FlasRollIsaret
			- KRot.Vector() * FlasSimsekGeri;
		if (bGor && bFlasSiluet && Pencere == 0)
		{
			// Siluet: şimşek KIZIN ARKASINDA (kameradan bakınca kızın ardında), biraz yukarıda; kız simsiyah silüet olur.
			SimsekKonum = Kamera->GetComponentLocation() + KRot.Vector() * (FlasM1 + FlasSiluetArka)
				+ FRotationMatrix(KRot).GetUnitAxis(EAxis::Z) * 60.0f;
		}
		FlasSimsek->SetWorldLocation(SimsekKonum);
		PP.bOverride_BloomIntensity = true;
		PP.BloomIntensity = FMath::Lerp(0.25f, (Pencere == 0 ? FlasSimsekBloom1 : FlasSimsekBloom), FlasIsik);
	}

	// Kırmızı ışık yüzün önünden değil YANDAN vurur (ağıza değil).
	if (KanIsigi)
	{
		const FRotator KRot = Kamera->GetComponentRotation();
		KanIsigi->SetVisibility(bIsikVar);
		KanIsigi->SetIntensity(FlasKanSiddeti * (Pencere == 3 ? FlasBogmaKan : FlasIsik));
		KanIsigi->SetWorldLocation(Kamera->GetComponentLocation()
			+ KRot.Vector() * FlasKanOn
			+ FRotationMatrix(KRot).GetUnitAxis(EAxis::Y) * FlasKanYan * FlasRollIsaret
			+ FRotationMatrix(KRot).GetUnitAxis(EAxis::Z) * FlasKanDikey);
	}

	WidgetBilesenleriniGizle();   // yeni çıkan 3B etkileşim yazıları da gizli kalsın

	// Uzun bitiş: boğma bitti → siyaha KESME yok; kamera yere devrilir (DusmeyeBasla), ölüm ekranı devrilme bitince gelir.
	// Işıklar/sesler ölüm ekranında (ekran kararırken) FlasTemizle ile toplanır.
	if (BogmaSure > 0.0f && T >= EB && !bFlasDusmeyeGecti)
	{
		bFlasDusmeyeGecti = true;
		bFlasAktif = false;
		JsSesCal(JsCinlamaSesi, 0.45f);
		if (bGor)
		{
			// Yere düşerken: kız net, kenarlar bulanık (alan derinliği); dolly zoom biter, gözler sönük.
			FPostProcessSettings& DPP = Kamera->PostProcessSettings;
			DPP.bOverride_DepthOfFieldFstop = true;
			DPP.DepthOfFieldFstop = FlasDusmeDofFstop;
			DPP.bOverride_DepthOfFieldSensorWidth = true;
			DPP.DepthOfFieldSensorWidth = 70.0f;
			DPP.bOverride_DepthOfFieldFocalDistance = true;
			DPP.DepthOfFieldFocalDistance = 140.0f;
			bFlasDofAcik = true;
		}
		if (KameraTabanFov > 1.0f)
		{
			Kamera->SetFieldOfView(KameraTabanFov);
		}
		DusmeyeBasla();
		return;
	}

	// 1.0 sn'de siyaha kes: tüm ses kesilir, kulak çınlaması başlar. (Yalnız kısa bitişte; uzun bitiş yukarıda devrilir.)
	if (BogmaSure <= 0.0f && T >= Kesme && !bFlasKesildi)
	{
		bFlasKesildi = true;
		bFlasSiyah = true;
		if (Korku)
		{
			Korku->SetHiddenInGame(true, true);
		}
		SetActorHiddenInGame(true);
		if (FlasSimsek)
		{
			FlasSimsek->SetVisibility(false);
		}
		if (KanIsigi)
		{
			KanIsigi->SetVisibility(false);
		}
		if (USpotLightComponent* Spot = FlasSpot.Get())
		{
			Spot->SetVisibility(false);
		}
		for (const TWeakObjectPtr<UAudioComponent>& S : FlasSesleri)
		{
			if (UAudioComponent* A = S.Get())
			{
				SesiSondur(A, JsKesmeSonumSn);
			}
		}
		FlasSesleri.Reset();
		if (PC->PlayerCameraManager)
		{
			PC->PlayerCameraManager->StartCameraFade(1.0f, 1.0f, 0.01f, FLinearColor::Black, false, true);
		}
		FlasCinlama = JsCinlamaSesi ? UGameplayStatics::SpawnSound2D(this, JsCinlamaSesi, JsCinlamaSeviyesi * JsSesCarpani()) : nullptr;
		GetWorldTimerManager().SetTimer(FlasCinlamaTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (UAudioComponent* A = FlasCinlama.Get())
			{
				A->FadeOut(0.2f, 0.0f);
			}
		}), FMath::Max(0.1f, FlasCinlamaSure), false);
	}

	// Siyah ekranda kısa bekleme, sonra YOU DIED.
	if (bFlasKesildi && T >= Kesme + FlasOluSure)
	{
		bFlasAktif = false;
		if (JumpscareDonguAcikMi())
		{
			YerelYenidenDog();
			DonguZamanla(CVarJumpscareDonguAra.GetValueOnGameThread());
			return;
		}
		FlasTemizle();
		OlumEkraniGoster();
	}
}

// ----- Jumpscare görünüm katmanı: gözler, gece görüşü, seçici renk -----

void AMyCharacter::FlasGozleriKur()
{
	if (FlasGozler.Num() > 0 || !bFlasGozler)
	{
		return;
	}
	USkeletalMeshComponent* KizMesh = GetMesh();
	UStaticMesh* Kure = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UMaterialInterface* GozMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Jumpscare/M_FlasGoz.M_FlasGoz"));
	if (!KizMesh || !Kure || !GozMat)
	{
		UE_LOG(LogTemp, Warning, TEXT("MyCharacter: gozler kurulamadi (mesh/kure/M_FlasGoz yok)"));
		return;
	}
	FlasGozMID = UMaterialInstanceDynamic::Create(GozMat, this);
	if (FlasGozMID)
	{
		FlasGozMID->SetVectorParameterValue(TEXT("Renk"), FlasGozRengi);
		FlasGozMID->SetScalarParameterValue(TEXT("Siddet"), FlasGozSiddet);
	}
	for (int32 Taraf = -1; Taraf <= 1; Taraf += 2)
	{
		UStaticMeshComponent* G = NewObject<UStaticMeshComponent>(this);
		if (!G)
		{
			continue;
		}
		G->SetStaticMesh(Kure);
		if (FlasGozMID)
		{
			G->SetMaterial(0, FlasGozMID);
		}
		G->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		G->SetCastShadow(false);
		G->SetMobility(EComponentMobility::Movable);
		G->RegisterComponent();
		// Konum KIZ MESH UZAYINDA (dinlenme pozu) verilir; sonra baş kemiğine eklenir ki kafayla birlikte gitsin.
		const FVector Dunya = KizMesh->GetComponentTransform().TransformPosition(FVector(Taraf * FlasGozYan, FlasGozOn, FlasGozYuk));
		G->SetWorldLocation(Dunya);
		G->SetWorldScale3D(FVector(FMath::Max(0.05f, FlasGozYaricap) * 2.0f / 100.0f));
		G->AttachToComponent(KizMesh, FAttachmentTransformRules::KeepWorldTransform, FName(TEXT("head")));
		G->SetVisibility(false);
		FlasGozler.Add(G);
	}
}

void AMyCharacter::FlasGozleriGoster(bool bGoster)
{
	for (UStaticMeshComponent* G : FlasGozler)
	{
		if (G)
		{
			G->SetVisibility(bGoster);
		}
	}
}

void AMyCharacter::GozParlat(float Sure)
{
	if (!bFlasGozler || CVarJsGorunum.GetValueOnGameThread() <= 0)
	{
		return;
	}
	FlasGozleriKur();
	FlasGozleriGoster(true);
	GetWorldTimerManager().SetTimer(GozParlatTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		if (!bFlasAktif)   // jumpscare sürerken göz görünürlüğünü flaş penceresi yönetir
		{
			FlasGozleriGoster(false);
		}
	}), FMath::Max(0.05f, Sure), false);
}

void AMyCharacter::FlasSeciciRenkAyarla(UCameraComponent* Kamera, float Agirlik)
{
	if (!Kamera)
	{
		return;
	}
	UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Jumpscare/M_PP_SeciciKirmizi.M_PP_SeciciKirmizi"));
	if (!Mat)
	{
		return;
	}
	FPostProcessSettings& PP = Kamera->PostProcessSettings;
	for (FWeightedBlendable& B : PP.WeightedBlendables.Array)
	{
		if (B.Object == Mat)
		{
			B.Weight = Agirlik;
			return;
		}
	}
	if (Agirlik > 0.0f)
	{
		PP.AddBlendable(Mat, Agirlik);
	}
}

void AMyCharacter::FlasTemizle()
{
	// Yeni sahne artıkları: kısılmış ses geri açılır, çene morph'u sıfırlanır.
	if (UKizAnimInstance* BasInst2 = GetMesh() ? Cast<UKizAnimInstance>(GetMesh()->GetAnimInstance()) : nullptr) { BasInst2->JsBasAyarla(false, 0.0f, 0.0f, 0.0f); BasInst2->JsAnimAyarla(nullptr, 0.0f); }
	YsAnimSeq = nullptr;
	if (bYsSesKisik) { YsSesDuzeyi(1.0f); bYsSesKisik = false; }
	if (bYsZamanDonuk) { UGameplayStatics::SetGlobalTimeDilation(this, 1.0f); bYsZamanDonuk = false; }
	if (bYsDebugKapali && GEngine) { GEngine->bEnableOnScreenDebugMessages = bYsEskiDebug; bYsDebugKapali = false; }
	YsKureKaldir();
	if (bYuzMorphAcik && GetMesh()) { GetMesh()->SetMorphTarget(TEXT("JawOpen"), 0.0f); bYuzMorphAcik = false; }
	// Görünüm katmanı artıkları: gözler gizlenir, seçici renk/DOF/saç dalgası/ışık kanalı/yakın kırpma sıfırlanır.
	FlasGozleriGoster(false);
	if (bKizKanalDegisti && GetMesh())
	{
		GetMesh()->SetLightingChannels(true, false, false);
		bKizKanalDegisti = false;
	}
	if (bYakinKirpmaDegisti)
	{
		bYakinKirpmaDegisti = false;
		if (APlayerController* KPC = YerelPC.Get())
		{
			KPC->ConsoleCommand(TEXT("r.SetNearClipPlane 10"), false);
		}
	}
	if (UCameraComponent* GKam = KorkuKamera.Get())
	{
		FlasSeciciRenkAyarla(GKam, 0.0f);
		if (bFlasDofAcik)
		{
			bFlasDofAcik = false;
			FPostProcessSettings& GPP = GKam->PostProcessSettings;
			GPP.bOverride_DepthOfFieldFocalDistance = false;
			GPP.bOverride_DepthOfFieldFstop = false;
			GPP.bOverride_DepthOfFieldSensorWidth = false;
		}
		if (KameraTabanFov > 1.0f)
		{
			GKam->SetFieldOfView(KameraTabanFov);
		}
	}
	if (KizMID)
	{
		KizMID->SetScalarParameterValue(TEXT("DalgaGuc"), 0.0f);
	}
	if (FlasSimsek)
	{
		FlasSimsek->DestroyComponent();
		FlasSimsek = nullptr;
	}
	if (FlasYuzIsigi)
	{
		FlasYuzIsigi->DestroyComponent();
		FlasYuzIsigi = nullptr;
	}
	if (KizMID)
	{
		KizMID->SetScalarParameterValue(TEXT("Parlaklik"), KizParlaklikOnceki);
		KizMID = nullptr;
	}
	GetWorldTimerManager().ClearTimer(HalusinasyonOnTimer);
	bFlasAktif = false;
	bFlasKesildi = false;
	bFlasSiyah = false;
	bFlasDusmeyeGecti = false;
	if (USpotLightComponent* Spot = FlasSpot.Get())
	{
		Spot->LightingChannels.bChannel1 = bFlasSpotKanal1;
		Spot->MarkRenderStateDirty();
		Spot->SetIntensity(FlasSpotSiddet);
		Spot->SetVisibility(bFlasSpotGorunur);
	}
	FlasSpot = nullptr;
	for (const TWeakObjectPtr<UPointLightComponent>& I : FlasKapatilanIsiklar)
	{
		if (UPointLightComponent* Isik = I.Get())
		{
			Isik->SetVisibility(true);
		}
	}
	FlasKapatilanIsiklar.Reset();
	for (const TWeakObjectPtr<UAudioComponent>& S : FlasSesleri)
	{
		if (UAudioComponent* A = S.Get())
		{
			SesiSondur(A, JsTemizleSonumSn);
		}
	}
	FlasSesleri.Reset();
}
// Gerçek kızı, oyuncunun bakış yönünde (yatay) verilen mesafeye koyar ve oyuncuya döndürür.
void AMyCharacter::FlasKizYerlestir(float Mesafe, float EkYaw, float Yapisma)
{
	FVector Konum = FlasOyuncuXY + FlasYon * Mesafe;
	Konum.Z = FlasZ;
	UCameraComponent* Kamera = KorkuKamera.Get();
	const FVector KamKonum = Kamera ? Kamera->GetComponentLocation() : FlasOyuncuXY;
	const FVector Kama = (KamKonum - Konum).GetSafeNormal2D();
	const FRotator Yuz(0.0f, (Kama.IsNearlyZero() ? (-FlasYon) : Kama).Rotation().Yaw + FlasYuzYawOfset + EkYaw, 0.0f);
	SetActorLocationAndRotation(Konum, Yuz, false, nullptr, ETeleportType::TeleportPhysics);

	// Saldırı: yüz yapışırken kız bize TAM karşıdan bakar (yatay + dikey: kameranın tam karşısı), öne doğru eğilir.
	if (Yapisma > 0.0f && Kamera && CVarJsGorunum.GetValueOnGameThread() > 0)
	{
		FRotator Bak = FRotationMatrix::MakeFromX(-Kamera->GetForwardVector()).Rotator();
		Bak.Pitch = FMath::Clamp(Bak.Pitch - FlasSaldiriEgim * FMath::Clamp(Yapisma, 0.0f, 1.0f), -45.0f, 45.0f);
		Bak.Yaw += FlasYuzYawOfset;
		Bak.Roll = 0.0f;
		SetActorRotation(Bak, ETeleportType::TeleportPhysics);
	}

	// Son flaş: baş kemiği kameranın önüne çekilir, yüz kameraya yapışır.
	USkeletalMeshComponent* KizMesh = GetMesh();
	if (bYuzMorphAcik && !(Yapisma > 0.0f) && KizMesh)
	{
		// Yapışma bitti/başlamadı: yüz ifadesi (jumpscare morph'ları) sıfırlanır.
		for (const TCHAR* Ad : { TEXT("JawOpen"), TEXT("EyesWide"), TEXT("EyebrowsScared"), TEXT("MouthSneer"), TEXT("Phoneme_AH") })
		{
			KizMesh->SetMorphTarget(Ad, 0.0f);
		}
		bYuzMorphAcik = false;
	}
	if (Yapisma > 0.0f && KizMesh && Kamera)
	{
		if (FlasBasKemik.IsNone())
		{
			for (int32 I = 0; I < KizMesh->GetNumBones(); ++I)
			{
				const FString Ad = KizMesh->GetBoneName(I).ToString();
				if (Ad.Contains(TEXT("head"), ESearchCase::IgnoreCase) && !Ad.Contains(TEXT("top"), ESearchCase::IgnoreCase) && !Ad.Contains(TEXT("end"), ESearchCase::IgnoreCase))
				{
					FlasBasKemik = KizMesh->GetBoneName(I);
					break;
				}
			}
		}
		if (!FlasBasKemik.IsNone())
		{
			if (bFlasYuzMerkezKullan)
			{
				// YÜZ KAMERAYA KİLİTLİ (28.11): yüzün ortası ve yüzün baktığı yön baş kemiğinden (animasyonla birlikte) okunur; kız, yüzü TAM karşıdan
				// kameraya bakacak (ileri = -kamera ileri, yukarı = kamera yukarı) ve yüz ortası kamera eksenine FlasYuzMerkezMesafe cm önüne gelecek
				// şekilde döndürülüp kaydırılır. Animasyon/sarsıntı ne yaparsa yapsın kamera yüzün içini/yanını görmez, yüzle birlikte hareket eder.
				const float A = FMath::Clamp(Yapisma * FMath::Max(1.0f, FlasYuzYapismaHizi), 0.0f, 1.0f);
				const FTransform BT = KizMesh->GetSocketTransform(FlasBasKemik, RTS_World);
				const FQuat BQ = BT.GetRotation();
				const FVector YuzMerkez = BT.TransformPosition(FlasYuzYerelKonum);
				const FVector YuzIleri = BQ.RotateVector(FlasYuzYerelIleri.GetSafeNormal());
				const FVector YuzYukari = BQ.RotateVector(FlasYuzYerelYukari.GetSafeNormal());
				const FVector KamIleri = Kamera->GetForwardVector();
				const FQuat Su = FRotationMatrix::MakeFromXZ(YuzIleri, YuzYukari).ToQuat();
				const FQuat Taban = FRotationMatrix::MakeFromXZ(-KamIleri, Kamera->GetUpVector()).ToQuat();

				// Devour tarzı: kafa hızla sağa-sola savrulur, yana yatar, öne-arkaya sallanır (kamera ekseninde); ağız-çene sonuna kadar açılır, gözler iri.
				const double Tw = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
				const float Hz = FMath::Max(0.5f, FlasYuzSalHz);
				const float SalK = (FlasSonPencere == 3 ? 0.35f : 1.0f) * A;   // boğma evresinde daha yavaş/az
				const float W1 = 2.0f * PI * Hz * static_cast<float>(Tw);
				const float SYaw = FlasYuzSalYaw * SalK * (0.75f * FMath::Sin(W1) + 0.25f * FMath::Sin(2.3f * W1 + 1.1f));
				const float SRoll = FlasYuzSalRoll * SalK * FMath::Sin(0.8f * W1 + 0.6f);
				const float SPitch = FlasYuzSalPitch * SalK * FMath::Sin(1.3f * W1 + 2.0f);
				const FQuat KamQ = Kamera->GetComponentQuat();
				const FQuat Sal = FRotator(SPitch, SYaw, SRoll).Quaternion();
				const FQuat Hedefq = (KamQ * Sal * KamQ.Inverse() * Taban).GetNormalized();
				const FQuat Delta = FQuat::Slerp(FQuat::Identity, (Hedefq * Su.Inverse()).GetNormalized(), A);
				FVector YuzHedef = KamKonum + KamIleri * FlasYuzMerkezMesafe;
				YuzHedef += Kamera->GetRightVector() * (FlasYuzSalKonum * SalK * FMath::Sin(W1 + 0.4f))
					+ Kamera->GetUpVector() * (FlasYuzSalKonum * 0.5f * SalK * FMath::Sin(1.7f * W1 + 1.2f) - FlasYuzMerkezAsagi);

				// Yüz morph'ları (hemşire mesh'inde var): çene, göz, kaş, diş.
				{
					const float Cene = FMath::Clamp(A * 1.4f, 0.0f, 1.0f) * (0.9f + 0.1f * FMath::Sin(2.0f * PI * 9.0f * static_cast<float>(Tw)));
					KizMesh->SetMorphTarget(TEXT("JawOpen"), Cene);
					KizMesh->SetMorphTarget(TEXT("JawClosed"), 0.0f);
					KizMesh->SetMorphTarget(TEXT("EyesWide"), FMath::Clamp(A * 1.6f, 0.0f, 1.0f));
					KizMesh->SetMorphTarget(TEXT("EyebrowsScared"), 0.8f * A);
					KizMesh->SetMorphTarget(TEXT("MouthSneer"), 0.6f * Cene);
					KizMesh->SetMorphTarget(TEXT("Phoneme_AH"), 0.35f * Cene);
					bYuzMorphAcik = true;
				}
				const FVector YeniKonum = YuzMerkez + Delta.RotateVector(GetActorLocation() - YuzMerkez) + (YuzHedef - YuzMerkez) * A;
				SetActorLocationAndRotation(YeniKonum, (Delta * GetActorQuat()).GetNormalized(), false, nullptr, ETeleportType::TeleportPhysics);
			}
			else
			{
				FVector Hedef = KamKonum + Kamera->GetComponentRotation().Vector() * FlasYapismaMesafe;
				if (CVarJsGorunum.GetValueOnGameThread() > 0)
				{
					// Baş kemiği ağız hizasında: yüzün ortası kamera eksenine otursun diye kız biraz aşağı kayar.
					Hedef -= Kamera->GetUpVector() * FlasYuzAsagiOfset;
				}
				const FVector Bas = KizMesh->GetSocketLocation(FlasBasKemik);
				AddActorWorldOffset((Hedef - Bas) * FMath::Clamp(Yapisma, 0.0f, 1.0f), false, nullptr, ETeleportType::TeleportPhysics);
			}
		}
	}
}

// ===== Yeni jumpscare sahnesi (29.11, MahzenJumpscareAyar) =====
// Kız aniden yüz yüze belirir: yüz kameranın hemen önünde ekranı doldurur, baş her 0.1-0.2 sn'de ani/sert yeni bir poza geçer,
// ağız hep sonuna kadar açık; 2.5 sn sonra sert siyah kesme, 0.6 sn siyah, sonra mevcut akış (ölüm ekranı / test döngüsü).
// Model, doku ve ses varlıkları değişmez. Yeni RPC yok: yalnız yakalanan oyuncunun yerel ekranında çalışır.

// Devour videosundan (29.5 kare/sn, kare 2..20) KARE KARE ölçülen kafa izi. U: yüz merkezinin yatay konumu (kare genişliği oranı, 0.5 = orta),
// V: göz hattının dikey konumu (kare yüksekliği oranı), S: gözler arası (kare genişliği oranı), Roll: + = saat yönü (sağ göz aşağıda),
// Yaw: + = yüz izleyicinin soluna döner, Jaw: ağız açıklığı 0-1. Kaynak: docs/JUMPSCARE_YENI_SAHNE.md.
struct FYsKare { float U, V, S, Roll, Yaw, Pitch, Jaw; };   // Pitch: + = bas one egik (olcum ortalamasina gore)
// 11.12: Devour referansi kare 150-240 (29.5 fps, 3.08 sn), MediaPipe yuz agi + elle okuma; cene elle.
static const FYsKare GYsKareler[] = {
	{0.600f, 0.270f, 0.427f,    0.0f,    0.0f,  -1.8f, 1.00f},   // 150 elle
	{0.762f, 0.283f, 0.366f,   40.7f,   12.5f,  -1.8f, 1.00f},   // 151 olcum
	{0.775f, 0.283f, 0.391f,   39.4f,    6.6f,   1.5f, 1.00f},   // 152 olcum
	{0.756f, 0.269f, 0.436f,   37.6f,    1.4f,   3.2f, 1.00f},   // 153 olcum
	{0.450f, 0.370f, 0.383f,  -10.0f,    0.0f,   2.8f, 0.90f},   // 154 elle
	{0.463f, 0.428f, 0.357f,    7.6f,   -7.2f,   2.4f, 0.70f},   // 155 olcum
	{0.381f, 0.426f, 0.358f,   -6.1f,   -6.8f,   3.6f, 0.70f},   // 156 ara
	{0.299f, 0.423f, 0.360f,  -19.8f,   -6.4f,   4.8f, 0.55f},   // 157 olcum
	{0.299f, 0.362f, 0.367f,  -21.8f,   -4.3f,   5.8f, 0.55f},   // 158 olcum
	{0.310f, 0.238f, 0.378f,  -22.1f,    0.1f,   1.9f, 1.00f},   // 159 olcum
	{0.258f, 0.208f, 0.416f,  -23.7f,   -0.8f,   1.8f, 1.00f},   // 160 olcum
	{0.245f, 0.214f, 0.434f,  -26.9f,   -3.2f,  -5.9f, 0.80f},   // 161 olcum
	{0.211f, 0.200f, 0.456f,  -28.9f,   -4.1f, -10.0f, 0.80f},   // 162 olcum
	{0.220f, 0.370f, 0.427f,  -30.0f,  -20.0f,  -8.5f, 0.90f},   // 163 elle
	{0.200f, 0.370f, 0.427f,  -30.0f,  -20.0f,  -7.1f, 0.90f},   // 164 elle
	{0.250f, 0.370f, 0.427f,  -25.0f,  -15.0f,  -5.6f, 0.80f},   // 165 elle
	{0.565f, 0.184f, 0.370f,   15.2f,   -4.8f,  -4.2f, 0.80f},   // 166 olcum
	{0.620f, 0.320f, 0.360f,   20.0f,    0.0f,  -0.8f, 0.70f},   // 167 elle
	{0.701f, 0.279f, 0.358f,   22.2f,    5.6f,   2.5f, 0.70f},   // 168 olcum
	{0.596f, 0.258f, 0.351f,   14.5f,    1.2f,  -1.5f, 0.50f},   // 169 olcum
	{0.470f, 0.215f, 0.350f,    4.5f,   -4.3f,  -2.9f, 0.50f},   // 170 ara
	{0.343f, 0.172f, 0.349f,   -5.6f,   -9.8f,  -4.3f, 0.90f},   // 171 olcum
	{0.350f, 0.270f, 0.360f,   -5.0f,   -5.0f,  -3.4f, 0.90f},   // 172 elle
	{0.300f, 0.320f, 0.360f,  -15.0f,   -5.0f,  -2.6f, 0.70f},   // 173 elle
	{0.111f, 0.446f, 0.372f,  -26.5f,   -4.0f,  -1.8f, 0.60f},   // 174 olcum
	{0.062f, 0.481f, 0.387f,  -29.5f,   -1.0f,  -5.5f, 0.60f},   // 175 olcum
	{0.067f, 0.414f, 0.354f,  -26.0f,    5.3f,  -3.9f, 0.60f},   // 176 olcum
	{0.099f, 0.386f, 0.313f,  -21.9f,    8.7f,  -2.4f, 0.60f},   // 177 olcum
	{0.450f, 0.220f, 0.360f,    0.0f,    0.0f,   1.5f, 0.60f},   // 178 elle
	{0.577f, 0.344f, 0.363f,   16.2f,    7.9f,   5.3f, 0.60f},   // 179 olcum
	{0.551f, 0.325f, 0.354f,   16.2f,    7.6f,   3.9f, 0.60f},   // 180 ara
	{0.524f, 0.306f, 0.345f,   16.3f,    7.3f,   2.5f, 0.45f},   // 181 olcum
	{0.450f, 0.270f, 0.383f,    5.0f,    0.0f,  -0.1f, 1.00f},   // 182 elle
	{0.419f, 0.160f, 0.377f,   14.7f,   -1.9f,  -2.8f, 1.00f},   // 183 olcum
	{0.427f, 0.066f, 0.373f,    6.0f,   -5.1f,  -7.3f, 1.00f},   // 184 olcum
	{0.420f, 0.220f, 0.383f,   -5.0f,  -10.0f, -15.2f, 1.00f},   // 185 elle
	{0.371f, 0.146f, 0.269f,  -15.6f,  -22.0f, -23.2f, 1.00f},   // 186 olcum
	{0.378f, 0.100f, 0.309f,   -8.8f,  -20.7f, -14.4f, 1.00f},   // 187 olcum
	{0.354f, 0.128f, 0.321f,   -7.7f,  -15.6f, -12.9f, 1.00f},   // 188 ara
	{0.329f, 0.156f, 0.333f,   -6.5f,  -10.5f, -11.4f, 0.90f},   // 189 olcum
	{0.405f, 0.219f, 0.319f,    2.1f,   -4.4f,   0.3f, 0.60f},   // 190 olcum
	{0.492f, 0.313f, 0.323f,    7.8f,    1.0f,   8.4f, 0.80f},   // 191 olcum
	{0.501f, 0.312f, 0.317f,    6.5f,    0.3f,   8.5f, 0.80f},   // 192 olcum
	{0.400f, 0.220f, 0.338f,  -10.0f,   -5.0f,   9.9f, 1.00f},   // 193 elle
	{0.290f, 0.232f, 0.324f,  -12.6f,   -9.1f,  11.2f, 1.00f},   // 194 olcum
	{0.350f, 0.300f, 0.338f,  -15.0f,  -10.0f,   8.6f, 1.00f},   // 195 elle
	{0.330f, 0.340f, 0.383f,  -25.0f,  -25.0f,   6.0f, 1.00f},   // 196 elle
	{0.280f, 0.420f, 0.427f,  -35.0f,  -40.0f,   3.3f, 1.00f},   // 197 elle
	{0.250f, 0.440f, 0.450f,  -35.0f,  -40.0f,   0.7f, 1.00f},   // 198 elle
	{0.250f, 0.470f, 0.495f,  -30.0f,  -30.0f,  -1.9f, 1.00f},   // 199 elle
	{0.400f, 0.470f, 0.495f,  -15.0f,  -15.0f,  -4.6f, 1.00f},   // 200 elle
	{0.600f, 0.370f, 0.450f,   15.0f,   10.0f,  -7.2f, 1.00f},   // 201 elle
	{0.774f, 0.116f, 0.354f,   20.4f,    6.9f,  -9.9f, 1.00f},   // 202 olcum
	{0.720f, 0.220f, 0.360f,   30.0f,    5.0f,  -7.6f, 1.00f},   // 203 elle
	{0.720f, 0.200f, 0.360f,   38.0f,    5.0f,  -5.4f, 1.00f},   // 204 elle
	{0.720f, 0.200f, 0.351f,   42.0f,    5.0f,  -3.2f, 1.00f},   // 205 elle
	{0.700f, 0.190f, 0.342f,   46.0f,    5.0f,  -1.0f, 1.00f},   // 206 elle
	{0.676f, 0.217f, 0.339f,   48.6f,    6.5f,   1.2f, 1.00f},   // 207 olcum
	{0.623f, 0.223f, 0.354f,   36.5f,    4.8f,   2.3f, 0.80f},   // 208 ara
	{0.570f, 0.229f, 0.369f,   24.5f,    3.2f,   3.4f, 0.80f},   // 209 olcum
	{0.495f, 0.254f, 0.355f,   13.5f,    2.0f,   3.4f, 0.80f},   // 210 ara
	{0.421f, 0.279f, 0.341f,    2.5f,    0.8f,   3.3f, 0.90f},   // 211 olcum
	{0.422f, 0.323f, 0.340f,   -0.6f,    1.7f,   3.2f, 0.90f},   // 212 olcum
	{0.464f, 0.327f, 0.331f,    1.6f,    4.1f,   2.2f, 0.90f},   // 213 ara
	{0.506f, 0.332f, 0.322f,    3.9f,    6.5f,   1.2f, 0.90f},   // 214 olcum
	{0.500f, 0.390f, 0.324f,    2.0f,    5.0f,   2.1f, 0.90f},   // 215 elle
	{0.480f, 0.370f, 0.324f,    0.0f,    3.0f,   3.0f, 0.90f},   // 216 elle
	{0.550f, 0.320f, 0.360f,   10.0f,    0.0f,   3.9f, 0.80f},   // 217 elle
	{0.550f, 0.370f, 0.383f,   40.0f,   20.0f,   4.8f, 0.90f},   // 218 elle
	{0.500f, 0.470f, 0.383f,   75.0f,   30.0f,   5.7f, 0.90f},   // 219 elle
	{0.500f, 0.500f, 0.383f,   85.0f,   30.0f,   6.6f, 0.90f},   // 220 elle
	{0.500f, 0.420f, 0.383f,   45.0f,   15.0f,   7.5f, 0.90f},   // 221 elle
	{0.450f, 0.340f, 0.351f,   15.0f,    0.0f,   8.3f, 0.80f},   // 222 elle
	{0.434f, 0.281f, 0.330f,   10.4f,   -3.9f,   9.2f, 0.80f},   // 223 olcum
	{0.577f, 0.290f, 0.356f,   17.7f,   -1.9f,   8.6f, 0.90f},   // 224 ara
	{0.720f, 0.300f, 0.383f,   25.0f,    0.0f,   8.0f, 1.00f},   // 225 elle
	{0.750f, 0.280f, 0.396f,   28.0f,    0.0f,   7.4f, 1.00f},   // 226 elle
	{0.830f, 0.244f, 0.405f,   28.9f,    3.2f,   6.7f, 0.90f},   // 227 olcum
	{0.550f, 0.320f, 0.360f,    0.0f,   -5.0f,   8.5f, 0.90f},   // 228 elle
	{0.389f, 0.268f, 0.331f,   10.2f,   -7.6f,  10.3f, 0.80f},   // 229 olcum
	{0.350f, 0.340f, 0.351f,  -10.0f,   -5.0f,   7.8f, 0.80f},   // 230 elle
	{0.315f, 0.354f, 0.356f,  -18.8f,   -3.9f,   5.2f, 0.80f},   // 231 olcum
	{0.325f, 0.375f, 0.362f,  -20.2f,   -3.1f,   4.8f, 0.85f},   // 232 olcum
	{0.370f, 0.310f, 0.371f,  -21.7f,    0.1f,   1.5f, 1.00f},   // 233 olcum
	{0.200f, 0.420f, 0.405f,  -25.0f,  -20.0f,   1.1f, 1.00f},   // 234 elle
	{0.120f, 0.470f, 0.405f,  -30.0f,  -30.0f,   0.7f, 0.90f},   // 235 elle
	{0.120f, 0.470f, 0.405f,  -30.0f,  -30.0f,   0.3f, 0.90f},   // 236 elle
	{0.300f, 0.370f, 0.383f,  -15.0f,  -15.0f,  -0.1f, 0.90f},   // 237 elle
	{0.420f, 0.320f, 0.383f,    0.0f,    0.0f,  -0.5f, 0.70f},   // 238 elle
	{0.580f, 0.270f, 0.396f,   18.0f,    3.0f,  -0.9f, 0.90f},   // 239 elle
	{0.505f, 0.129f, 0.408f,   23.4f,    4.0f,  -1.4f, 0.90f},   // 240 olcum
};

void AMyCharacter::YsSesDuzeyi(float Duzey)
{
	if (UWorld* Dunya = GetWorld())
	{
		if (FAudioDeviceHandle AD = Dunya->GetAudioDevice())
		{
			AD->SetTransientPrimaryVolume(Duzey);
		}
	}
}

void AMyCharacter::YsPozSec()
{
	const UMahzenJumpscareAyar* C = UMahzenJumpscareAyar::Al();
	const float AciK = bFlasAzaltOturum ? C->FotoAciCarpani : 1.0f;   // fotosensitivite: dönme açıları küçülür
	const float Agirlik[4] = { C->DuzAgirlik, C->SolYatikAgirlik, C->SagYatikAgirlik, C->ProfilAgirlik };
	float Toplam = 0.0f;
	for (const float A : Agirlik) { Toplam += FMath::Max(0.0f, A); }

	// Her 4-5 pozdan biri "aşırı poz" (kafa neredeyse yan yatar, yüz bir an yarı görünür).
	int32 Sec = 0;
	++YsPozSayac;
	if (YsPozSayac >= YsAsiriAra)
	{
		Sec = 4;
		YsPozSayac = 0;
		YsAsiriAra = FMath::RandRange(4, 5);
	}
	else
	{
		for (int32 Deneme = 0; Deneme < 8; ++Deneme)
		{
			float R = FMath::FRand() * Toplam;
			Sec = 3;
			for (int32 i = 0; i < 4; ++i)
			{
				R -= FMath::Max(0.0f, Agirlik[i]);
				if (R <= 0.0f) { Sec = i; break; }
			}
			if (Sec != YsSonPoz || Toplam <= KINDA_SMALL_NUMBER) { break; }   // aynı poz art arda gelmez
		}
	}
	YsSonPoz = Sec;

	const float Isaret = FMath::RandBool() ? 1.0f : -1.0f;
	float Pitch = 0.0f, Yaw = 0.0f, Roll = 0.0f;
	float KaymaX = FMath::RandRange(-1.0f, 1.0f);
	switch (Sec)
	{
	case 0:   // düz, kameraya
		Pitch = FMath::RandRange(-C->DuzSapmaDerece, C->DuzSapmaDerece) * 0.8f;
		Yaw = FMath::RandRange(-C->DuzSapmaDerece, C->DuzSapmaDerece);
		Roll = FMath::RandRange(-C->DuzSapmaDerece, C->DuzSapmaDerece) * 0.6f;
		break;
	case 1:   // sola yatık
		Roll = -FMath::RandRange(C->YatikMinDerece, FMath::Max(C->YatikMinDerece, C->YatikMaxDerece));
		Yaw = FMath::RandRange(-8.0f, 8.0f);
		Pitch = FMath::RandRange(-6.0f, 6.0f);
		break;
	case 2:   // sağa yatık
		Roll = FMath::RandRange(C->YatikMinDerece, FMath::Max(C->YatikMinDerece, C->YatikMaxDerece));
		Yaw = FMath::RandRange(-8.0f, 8.0f);
		Pitch = FMath::RandRange(-6.0f, 6.0f);
		break;
	case 3:   // yana dönmüş, neredeyse profil
		Yaw = Isaret * FMath::RandRange(C->ProfilMinDerece, FMath::Max(C->ProfilMinDerece, C->ProfilMaxDerece));
		Roll = FMath::RandRange(-10.0f, 10.0f);
		Pitch = FMath::RandRange(-6.0f, 6.0f);
		break;
	default:  // aşırı: kafa neredeyse yan yatar (80-90), yüz kenara kayıp bir an yarı görünür
		Roll = Isaret * FMath::RandRange(C->AsiriMinDerece, FMath::Max(C->AsiriMinDerece, C->AsiriMaxDerece));
		Yaw = FMath::RandRange(-20.0f, 20.0f);
		Pitch = FMath::RandRange(-8.0f, 8.0f);
		KaymaX = Isaret * (0.30f / FMath::Max(0.02f, C->YuzYanKaymaOrani));   // ekran genişliğinin ~%30'u kadar kenara
		break;
	}
	YsPozRot = FRotator(Pitch * AciK, Yaw * AciK, Roll * AciK);
	YsPozKayma = FVector2D(KaymaX, FMath::RandRange(-1.0f, 1.0f));
	YsPozOnArka = FMath::RandRange(C->OneArkaMinOran, FMath::Max(C->OneArkaMinOran, C->OneArkaMaxOran)) * (FMath::RandBool() ? 1.0f : -1.0f);
}

// Yüzün ortasını (göz arası) ekranın istenen noktasına, yüzün baktığı yönü kameraya çevirir; poz dönüşü kamera ekseninde uygulanır.
void AMyCharacter::YsIrisleriKaldir()
{
	for (UStaticMeshComponent* S : YsIrisler)
	{
		if (S) { S->DestroyComponent(); }
	}
	YsIrisler.Empty();
}

void AMyCharacter::YsIrisleriGuncelle(const FTransform& BasT, const FVector& KamKonum)
{
	const UMahzenJumpscareAyar* C = UMahzenJumpscareAyar::Al();
	if (YsIrisler.Num() == 0)
	{
		UStaticMesh* Sfer = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
		UMaterialInterface* Mat = C->bBeyazGozler
			? LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Jumpscare/M_JumpscareGozBeyaz.M_JumpscareGozBeyaz"))   // 11.12: parlak beyaz göz (pozlama 50'ye göre güçlü)
			: LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Jumpscare/M_JumpscareIris.M_JumpscareIris"));
		if (!Sfer) { return; }
		for (int32 I = 0; I < 2; ++I)
		{
			UStaticMeshComponent* S = NewObject<UStaticMeshComponent>(this);
			S->SetStaticMesh(Sfer);
			if (Mat)
			{
				if (C->bBeyazGozler)
				{
					// 11.12: malzemedeki Siddet 300 dev parlama halesi yapıyordu; koddan kısılır (mahzen.JsGozSiddet).
					static TAutoConsoleVariable<float> CVarJsGozSiddet(TEXT("mahzen.JsGozSiddet"), 200.0f, TEXT("Jumpscare beyaz goz parlakligi (malzeme Siddet parametresi)."));
					UMaterialInstanceDynamic* GozMID = UMaterialInstanceDynamic::Create(Mat, S);
					GozMID->SetScalarParameterValue(TEXT("Siddet"), CVarJsGozSiddet.GetValueOnGameThread());
					S->SetMaterial(0, GozMID);
				}
				else
				{
					S->SetMaterial(0, Mat);
				}
			}
			S->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			S->SetCastShadow(false);
			S->RegisterComponent();
			YsIrisler.Add(S);
		}
	}
	// Göz merkezi: yüz merkezi ± yarım göz aralığı (baş kemiği yerel yan ekseni), göz yuvarlağı yarıçapı kadar içeride.
	const FVector Yan = FVector::CrossProduct(FlasYuzYerelYukari.GetSafeNormal(), FlasYuzYerelIleri.GetSafeNormal()).GetSafeNormal();
	for (int32 I = 0; I < YsIrisler.Num(); ++I)
	{
		UStaticMeshComponent* S = YsIrisler[I];
		if (!S) { continue; }
		const float Isaret = (I == 0) ? -1.0f : 1.0f;
		const FVector Yerel = FlasYuzYerelKonum + Yan * (Isaret * 0.5f * C->GozAraligiCm) - FlasYuzYerelIleri.GetSafeNormal() * C->GozYaricapCm;
		const FVector Goz = BasT.TransformPosition(Yerel);
		const FVector Yon = (KamKonum - Goz).GetSafeNormal();   // bakış: kameraya
		// 11.12 (06:51 kaydı): beyaz göz küresi göz kapaklarının önünde dev top gibi duruyordu -> göz çukurunun içine, kapaklar kenarını örtsün.
		S->SetWorldLocation(Goz + Yon * (C->bBeyazGozler ? C->GozYaricapCm * 0.45f : C->GozYaricapCm + C->IrisYaricapCm * 0.35f));
		const float CapCm = C->bBeyazGozler ? C->GozYaricapCm * 1.9f : C->IrisYaricapCm * 2.0f;   // beyaz göz: göz yuvarlağı boyunda, çoğu kapak arkasında
		S->SetWorldScale3D(FVector(FMath::Max(0.05f, CapCm) / 100.0f));
	}
}

// 11.12: Devour tarzı arka plan ateşi + turuncu kenar ışığı (yalnız jumpscare sahnesinde; sahne bitince silinir).
namespace
{
	TArray<TWeakObjectPtr<USceneComponent>> GYsAtesBilesenleri;

	// 11.12: Devour referansı ağız/göz — modelin kendi morph'ları (editörde sahne kamerasıyla denendi:
	// JawOpen 1.6 + Phoneme_AA + MouthLargeSmile + MouthSneer = kocaman ağız, üst dişler görünür; EyesWide 2 + EyebrowsUp = iri göz).
	static TAutoConsoleVariable<float> CVarJsYuzIfade(TEXT("mahzen.JsYuzIfade"), 1.0f, TEXT("Jumpscare agiz/dis/goz morph gucu (0 = kapali, 1 = denenmis deger)."));
	const TCHAR* const GYsIfadeMorphlari[] = { TEXT("Phoneme_AA"), TEXT("MouthLargeSmile"), TEXT("MouthSneer"), TEXT("EyesWide"), TEXT("EyebrowsUp") };

	void YsIfadeUygula(USkeletalMeshComponent* M, float AgizOran)
	{
		if (!M) { return; }
		const float K = FMath::Max(0.0f, CVarJsYuzIfade.GetValueOnGameThread());
		const float A = FMath::Clamp(AgizOran, 0.0f, 1.0f) * K;
		M->SetMorphTarget(TEXT("Phoneme_AA"), A);
		M->SetMorphTarget(TEXT("MouthLargeSmile"), A);
		M->SetMorphTarget(TEXT("MouthSneer"), A);
		M->SetMorphTarget(TEXT("EyesWide"), 2.0f * K);
		M->SetMorphTarget(TEXT("EyebrowsUp"), 1.0f * K);
	}

	void YsIfadeSifirla(USkeletalMeshComponent* M)
	{
		if (!M) { return; }
		for (const TCHAR* Ad : GYsIfadeMorphlari) { M->SetMorphTarget(Ad, 0.0f); }
	}

	// Beyaz göz: modelin göz küresi yuvalarına parlak beyaz malzeme (sahne bitince asılları geri).
	TWeakObjectPtr<USkeletalMeshComponent> GYsGozMesh;
	TArray<TPair<int32, TWeakObjectPtr<UMaterialInterface>>> GYsGozAsil;

	void YsGozMalzemesiTak(USkeletalMeshComponent* M, UObject* Sahip)
	{
		if (!M || GYsGozMesh.IsValid()) { return; }
		// 11.12: göz bebekli beyaz göz (T_JsGozBebek); yoksa eski düz beyaz.
		UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Jumpscare/M_JumpscareGozBebek.M_JumpscareGozBebek"));
		if (!Mat) { Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Jumpscare/M_JumpscareGozBeyaz.M_JumpscareGozBeyaz")); }
		if (!Mat) { return; }
		// 11.12: kirli dişler — baş malzemesinin kopyası (yalnız diş şeridi boyalı), yalnız sahne süresince.
		if (UMaterialInterface* BasJs = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Jumpscare/MI_KizBas_Js.MI_KizBas_Js")))
		{
			for (int32 I = 0; I < M->GetNumMaterials(); ++I)
			{
				const UMaterialInterface* Su = M->GetMaterial(I);
				if (Su && Su->GetName().Contains(TEXT("HeadZombie")))
				{
					GYsGozAsil.Add(TPair<int32, TWeakObjectPtr<UMaterialInterface>>(I, M->GetMaterial(I)));
					M->SetMaterial(I, BasJs);
				}
			}
		}
		static TAutoConsoleVariable<float> CVarJsGozKureSiddet(TEXT("mahzen.JsGozKureSiddet"), 60.0f, TEXT("Jumpscare goz kuresi beyaz parlakligi."));
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Mat, Sahip);
		MID->SetScalarParameterValue(TEXT("Siddet"), CVarJsGozKureSiddet.GetValueOnGameThread());
		for (const TCHAR* Slot : { TEXT("EyeballRight"), TEXT("EyeballLeft") })
		{
			const int32 I = M->GetMaterialIndex(FName(Slot));
			if (I == INDEX_NONE) { continue; }
			GYsGozAsil.Add(TPair<int32, TWeakObjectPtr<UMaterialInterface>>(I, M->GetMaterial(I)));
			M->SetMaterial(I, MID);
		}
		GYsGozMesh = M;
	}

	void YsGozMalzemesiGeriAl()
	{
		if (USkeletalMeshComponent* M = GYsGozMesh.Get())
		{
			for (const TPair<int32, TWeakObjectPtr<UMaterialInterface>>& P : GYsGozAsil)
			{
				M->SetMaterial(P.Key, P.Value.Get());
			}
		}
		GYsGozAsil.Reset();
		GYsGozMesh = nullptr;
	}
}

void AMyCharacter::YsKureKaldir()
{
	for (const TWeakObjectPtr<USceneComponent>& A : GYsAtesBilesenleri)
	{
		if (USceneComponent* B = A.Get()) { B->DestroyComponent(); }
	}
	GYsAtesBilesenleri.Reset();
	YsGozMalzemesiGeriAl();
	YsIfadeSifirla(GetMesh());
	if (YsYuzDirIsik)
	{
		YsYuzDirIsik->DestroyComponent();
		YsYuzDirIsik = nullptr;
	}
	if (YsKaranlikKure)
	{
		YsKaranlikKure->DestroyComponent();
		YsKaranlikKure = nullptr;
	}
}

void AMyCharacter::YsYuzKilitle(UCameraComponent* Kamera, APlayerController* PC, float Ilerleme, const FRotator& EkSallanma, const FVector2D& EkKayma, float EkOlcek)
{
	USkeletalMeshComponent* KizMesh = GetMesh();
	if (!KizMesh || !Kamera) { return; }
	const UMahzenJumpscareAyar* C = UMahzenJumpscareAyar::Al();

	if (FlasBasKemik.IsNone())
	{
		for (int32 I = 0; I < KizMesh->GetNumBones(); ++I)
		{
			const FString Ad = KizMesh->GetBoneName(I).ToString();
			if (Ad.Contains(TEXT("head"), ESearchCase::IgnoreCase) && !Ad.Contains(TEXT("top"), ESearchCase::IgnoreCase) && !Ad.Contains(TEXT("end"), ESearchCase::IgnoreCase))
			{
				FlasBasKemik = KizMesh->GetBoneName(I);
				break;
			}
		}
	}
	if (FlasBasKemik.IsNone()) { return; }

	int32 VX = 0, VY = 0;
	if (PC) { PC->GetViewportSize(VX, VY); }
	const float En = (VX > 0 && VY > 0) ? static_cast<float>(VY) / static_cast<float>(VX) : 9.0f / 16.0f;
	const float Th = FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(Kamera->FieldOfView, 20.0f, 150.0f) * 0.5f));
	// Yüz genişliği ekran genişliğinin YuzGenislikOrani'sini kaplasın: mesafe görüş açısından hesaplanır.
	// Geliş: kız GelisMesafeCm'den bu mesafeye hızlanarak (Ilerleme^GelisEgrisi) atılır; poz/kayma/sallanma varışa doğru açılır.
	const float Egri = FMath::Pow(FMath::Clamp(Ilerleme, 0.0f, 1.0f), FMath::Max(1.0f, C->GelisEgrisi));
	// Video ölçüsü: gözler arası ekran yüksekliğinin GozArasiYukseklikOrani'si (Devour videosundan); dikey yarı açının tanjantı = Th * En.
	const float SonMesafeTaban = (C->MesafeCm > 0.5f) ? C->MesafeCm : C->bVideoOlcusu
		? C->GozArasiCm / (FMath::Max(0.02f, C->GozArasiYukseklikOrani) * 2.0f * FMath::Max(0.01f, Th * En))
		: C->YuzGenislikCm / (2.0f * Th * FMath::Max(0.3f, C->YuzGenislikOrani));
	const float SonMesafe = FMath::Max(1.0f, SonMesafeTaban) * FMath::Max(0.3f, 1.0f + YsPozOnArka + EkOlcek);
	const float Mesafe = FMath::Lerp(FMath::Max(SonMesafe, C->GelisMesafeCm), SonMesafe, Egri);
	const float EkranG = 2.0f * Th * Mesafe;   // bu mesafede ekran genişliği (cm)
	const float EkranY = EkranG * En;

	const FVector KamKonum = Kamera->GetComponentLocation();
	const FQuat KamQ = Kamera->GetComponentQuat();
	const FVector KamIleri = KamQ.GetForwardVector();
	const FVector KamSag = KamQ.GetRightVector();
	const FVector KamYukari = KamQ.GetUpVector();

	// Hedef: göz arası ekranın yukarıdan GozYuksekligiOrani'nda, yatayda ortada (pozdan pozda en çok YuzYanKaymaOrani kayar).
	const FVector YuzHedef = KamKonum + KamIleri * Mesafe
		+ KamSag * (YsPozKayma.X * C->YuzYanKaymaOrani * EkranG * Egri + EkKayma.X * Egri)   // EkKayma: cm (video izi)
		+ KamYukari * ((0.5f - C->GozYuksekligiOrani) * EkranY + YsPozKayma.Y * C->YuzDikeyKaymaOrani * EkranY * Egri + EkKayma.Y * Egri);

	const FQuat Taban = FRotationMatrix::MakeFromXZ(-KamIleri, KamYukari).ToQuat();   // yüz kameraya bakıyor
	const bool bFiz = C->bFizikselBaslangic;
	if (!bYsBasYakalandi)
	{
		// Sahne başladığı an kızın gerçek yüz konumu ve duruşu: geliş buradan başlar (ışınlanma yok).
		bYsBasYakalandi = true;
		YsBasAktorQ = GetActorQuat();
		const FTransform B0 = KizMesh->GetSocketTransform(FlasBasKemik, RTS_World);
		YsBasYuz = B0.TransformPosition(FlasYuzYerelKonum);
		YsBasSu = FRotationMatrix::MakeFromXZ(B0.GetRotation().RotateVector(FlasYuzYerelIleri.GetSafeNormal()), B0.GetRotation().RotateVector(FlasYuzYerelYukari.GetSafeNormal())).ToQuat();
	}
	const FVector YuzHedefSon = bFiz ? FMath::Lerp(YsBasYuz, YuzHedef, Egri) : YuzHedef;
	const float MesafeSon = bFiz ? FMath::Max(5.0f, (YuzHedefSon - KamKonum).Size()) : Mesafe;
	const bool bKafaSadece = C->bKafaSadece;
	if (bKafaSadece)
	{
		// Gövde sabit: aktör kameraya bakar (poz uygulanmaz); poz yalnız boyun/baş kemiklerine verilir.
		SetActorRotation(bFiz ? FQuat::Slerp(YsBasAktorQ, Taban, Egri) : Taban, ETeleportType::TeleportPhysics);
	}
	const FTransform BT = KizMesh->GetSocketTransform(FlasBasKemik, RTS_World);
	const FQuat BQ = BT.GetRotation();
	const FVector YuzMerkez = BT.TransformPosition(FlasYuzYerelKonum);
	const FVector YuzIleri = BQ.RotateVector(FlasYuzYerelIleri.GetSafeNormal());
	const FVector YuzYukari = BQ.RotateVector(FlasYuzYerelYukari.GetSafeNormal());
	const FQuat Su = FRotationMatrix::MakeFromXZ(YuzIleri, YuzYukari).ToQuat();
	// Geliş: kafa yana yatık gelir (GelisRoll), varışa doğru dikleşir; salınım/poz dönüşleri varışa doğru açılır.
	const float GelisRoll = C->bVideoOlcusu ? C->GelisRoll * (1.0f - Egri) : 0.0f;
	const FQuat Sal = FRotator((YsPozRot.Pitch + EkSallanma.Pitch) * Egri, (YsPozRot.Yaw + EkSallanma.Yaw) * Egri, (YsPozRot.Roll + EkSallanma.Roll) * Egri + GelisRoll).Quaternion();
	if (bKafaSadece)
	{
		const FRotator SR = Sal.Rotator();   // kamera çerçevesindeki dönüş: pitch/yaw/roll derece
		if (UKizAnimInstance* Inst = Cast<UKizAnimInstance>(KizMesh->GetAnimInstance()))
		{
			if (YsAnimSeq)
			{
				Inst->JsBasAyarla(false, 0.0f, 0.0f, 0.0f);
				Inst->JsAnimAyarla(YsAnimSeq, YsAnimTc);
			}
			else
			{
				Inst->JsBasAyarla(true, SR.Yaw * C->KafaYawIsaret, SR.Pitch * C->KafaPitchIsaret, SR.Roll * C->KafaRollIsaret);
			}
		}
		SetActorLocation(GetActorLocation() + (YuzHedefSon - YuzMerkez), false, nullptr, ETeleportType::TeleportPhysics);
	}
	else
	{
		const FQuat HedefqTam = (KamQ * Sal * KamQ.Inverse() * Taban).GetNormalized();
		const FQuat Hedefq = bFiz ? FQuat::Slerp(YsBasSu, HedefqTam, Egri).GetNormalized() : HedefqTam;
		const FQuat Delta = (Hedefq * Su.Inverse()).GetNormalized();
		const FVector YeniKonum = YuzMerkez + Delta.RotateVector(GetActorLocation() - YuzMerkez) + (YuzHedefSon - YuzMerkez);
		SetActorLocationAndRotation(YeniKonum, (Delta * GetActorQuat()).GetNormalized(), false, nullptr, ETeleportType::TeleportPhysics);
	}
	YsSonMesafe = MesafeSon;
	if (C->bArkaPlanBulanik && Kamera)
	{
		// Uzak arka plan bulanık: odak yüzde (kameraya Mesafe cm), düşük f ve geniş sensör.
		FPostProcessSettings& DP = Kamera->PostProcessSettings;
		DP.bOverride_DepthOfFieldFocalDistance = true;
		DP.DepthOfFieldFocalDistance = FMath::Max(MesafeSon, 5.0f);
		DP.bOverride_DepthOfFieldFstop = true;
		DP.DepthOfFieldFstop = C->ArkaPlanFStop;
		DP.bOverride_DepthOfFieldSensorWidth = true;
		DP.DepthOfFieldSensorWidth = C->ArkaPlanSensorMm;
		bFlasDofAcik = true;   // bitişte mevcut temizlik bu bayrakla DOF'u kapatır
	}
	if (YsKaranlikKure)
	{
		// Küre kızın mesafesini izler: yüzün arkasındaki her şey (yakın duvar/lamba dahil) gizlenir, yüz küre içinde kalır.
		YsKaranlikKure->SetWorldScale3D(FVector(FMath::Max(40.0f, MesafeSon + C->KaranlikKureYaricapCm) / 50.0f));
		YsKaranlikKure->SetWorldLocation(KamKonum);
	}
	if (C->bIrisKirmizi)   // 11.12: beyaz göz artık modelin göz kürelerinde (YsGozMalzemesiTak), yapıştırma küre yok
	{
		YsIrisleriGuncelle(KizMesh->GetSocketTransform(FlasBasKemik, RTS_World), KamKonum);
	}
}

void AMyCharacter::YeniSahneGuncelle(float DeltaTime)
{
	const UMahzenJumpscareAyar* C = UMahzenJumpscareAyar::Al();
	UCameraComponent* Kamera = KorkuKamera.Get();
	APlayerController* PC = YerelPC.Get();
	USkeletalMeshComponent* KizMesh = GetMesh();
	if (!Kamera || !PC || !KizMesh)
	{
		bFlasAktif = false;
		YsSesDuzeyi(1.0f);
		return;
	}

	const float SahneBas = FMath::Max(0.0f, C->SessizlikSn);
	// Test: mahzen.JsSahneSabit <sn> sahneyi o ana kilitler (ekran görüntüsü kontrolü); -1 = normal akış.
	{
		static IConsoleVariable* CVarSabit = IConsoleManager::Get().RegisterConsoleVariable(TEXT("mahzen.JsSahneSabit"), -1.0f, TEXT("Yeni jumpscare sahnesini bu saniyede dondurur (test); -1 = normal."), ECVF_Default);
		const float Sabit = CVarSabit ? CVarSabit->GetFloat() : -1.0f;
		if (Sabit >= 0.0f) { FlasGecen = SahneBas + Sabit; }
	}
	const float T = FlasGecen;
	const float SahneBit = SahneBas + FMath::Max(0.3f, C->SahneSn);
	const float OluBit = SahneBit + FMath::Max(0.0f, C->SiyahSn);
	const bool bAz = bFlasAzaltOturum;   // fotosensitivite
	const float SarsC = FMath::Clamp(CVarJsSarsinti.GetValueOnGameThread(), 0.0f, 2.0f);
	FPostProcessSettings& PP = Kamera->PostProcessSettings;

	// 1) Sessizlik: sahne öncesi tüm ses kısık, kız henüz yok.
	if (T < SahneBas)
	{
		if (C->bSessizlikteSesiKis && !bYsSesKisik)
		{
			YsSesDuzeyi(0.0f);
			bYsSesKisik = true;
		}
		if (C->bEkranDonuk && !bYsZamanDonuk)
		{
			UGameplayStatics::SetGlobalTimeDilation(this, 0.001f);   // ekran donuk: oyun zamanı durur, sayaç gerçek zamanla işler
			bYsZamanDonuk = true;
		}
		SetActorHiddenInGame(true);
		WidgetBilesenleriniGizle();
		return;
	}

	// 2) Ana sahne.
	if (!bFlasKesildi && T < SahneBit)
	{
		const float Ts = T - SahneBas;
		if (!bYsSahneBasladi)
		{
			bYsSahneBasladi = true;
			if (bYsSesKisik) { YsSesDuzeyi(1.0f); bYsSesKisik = false; }
			if (bYsZamanDonuk) { UGameplayStatics::SetGlobalTimeDilation(this, 1.0f); bYsZamanDonuk = false; }
			// Ekrandaki hata ayıklama yazıları (sarı PrintString) sahne boyunca kapalı.
			if (C->bHataAyiklamaYazilariniKapat && GEngine && !bYsDebugKapali)
			{
				bYsEskiDebug = GEngine->bEnableOnScreenDebugMessages;
				GEngine->bEnableOnScreenDebugMessages = false;
				GEngine->ClearOnScreenDebugMessages();
				bYsDebugKapali = true;
			}
			// Geniş açı: yüz kameraya çok yakın ve hafif geniş açı görünsün (bitince FlasTemizle/YerelYenidenDog eski FOV'a döner).
			if (C->SahneFov > 1.0f) { Kamera->SetFieldOfView(C->SahneFov); }
			SetActorHiddenInGame(false);

			// Ses: tek sert çarpma + sürekli tiz çığlık + alçak bas (+ tiz tını). Mevcut jumpscare sesleri; seviyeler JsSesSeviyesi ile çarpılır.
			static TAutoConsoleVariable<int32> CVarTekSes(TEXT("mahzen.JsTekSes"), 1, TEXT("1: tek parca jumpscare sesi, 0: eski katmanli sesler."));
			JsSesleriYukle();
			if (CVarTekSes.GetValueOnGameThread() != 0 && JsBamSesleri.Num() > 0)
			{
				static int32 SonBam = INDEX_NONE;
				int32 Sec = FMath::RandRange(0, JsBamSesleri.Num() - 1);
				if (Sec == SonBam) { Sec = (Sec + 1) % JsBamSesleri.Num(); }
				SonBam = Sec;
				FlasSesCal(JsBamSesleri[Sec], 1.0f, 1.0f);
				bYsVurusCaldi = true;
				YsCiglikBitis = 1.0e6f;   // çığlık dosyanın içinde; ayrıca döndürülmez
			}
			else
			{
				if (!C->bVurusVarista)
				{
					FlasSesCal(AktifVurusSesi(), C->VurusSeviye, 1.0f);
					bYsVurusCaldi = true;
				}
				FlasSesCal(JsSubSesi, C->BasSeviye, 1.0f);
				FlasSesCal(JsTizSesi, C->TizSeviye, 1.0f);
				YsCiglikBitis = 0.0f;
			}

			if (FlasYuzIsigi)
			{
				FlasYuzIsigi->SetVisibility(false);   // eski nokta ışığı kullanılmaz: yüz çok yakın olunca yüzün arkasında kalıyordu
			}
			// Yüz ışığı: kameraya bağlı YÖNLÜ ışık, yalnız ışık kanalı 1 (kız). Mesafe/konum sorunu yok; hafif yukarıdan eğim + kendi gölgesi.
			if (!YsYuzDirIsik)
			{
				YsYuzDirIsik = NewObject<UDirectionalLightComponent>(this);
				YsYuzDirIsik->SetupAttachment(Kamera);
				YsYuzDirIsik->RegisterComponent();
				YsYuzDirIsik->AttachToComponent(Kamera, FAttachmentTransformRules::KeepRelativeTransform);
				YsYuzDirIsik->SetMobility(EComponentMobility::Movable);
				YsYuzDirIsik->SetRelativeLocation(FVector::ZeroVector);
				YsYuzDirIsik->SetRelativeRotation(FRotator(C->YuzIsikEgim, 0.0f, 0.0f));
				YsYuzDirIsik->SetLightColor(C->YuzIsikRengi);
				YsYuzDirIsik->SetCastShadows(C->bYuzIsikGolge);
				YsYuzDirIsik->SetAtmosphereSunLight(false);
				YsYuzDirIsik->LightingChannels.bChannel0 = false;
				YsYuzDirIsik->LightingChannels.bChannel1 = true;
				YsYuzDirIsik->LightingChannels.bChannel2 = false;
				YsYuzDirIsik->SetIntensity(C->YuzIsikSiddeti);
			}
			// Kız yalnız kanal 1'de aydınlanır: koridorun turuncu ışıkları (kanal 0) yüze vurmaz.
			KizMesh->SetLightingChannels(false, true, false);
			bKizKanalDegisti = true;
			if (FlasSimsek) { FlasSimsek->SetVisibility(false); }
			if (KanIsigi) { KanIsigi->SetVisibility(false); }
			// 11.12 (07:07 kaydı): kız Hayalet solmasındayken (gri dither materyali) ya da gizliyken jumpscare
			// tetiklenirse yalnız gözler + ateş görünüyordu -> sahne başında tam görünür + asıl materyaller.
			{
				if (KizSoluklasmaMID)
				{
					for (int32 i = 0; i < KizOrijinalMatlar.Num() && i < KizMesh->GetNumMaterials(); ++i)
					{
						if (KizOrijinalMatlar[i]) { KizMesh->SetMaterial(i, KizOrijinalMatlar[i]); }
					}
					KizOrijinalMatlar.Reset();
					KizSoluklasmaMID = nullptr;
				}
				HayaletGorunurluk = 1.0f;
				SetActorHiddenInGame(false);
				KizMesh->SetVisibility(true, true);
				KizMesh->SetHiddenInGame(false, true);
			}
			if (C->bBeyazGozler) { YsGozMalzemesiTak(KizMesh, this); }   // 11.12: modelin kendi göz küreleri parlak beyaz
			if (FlasGozler.Num() > 0) { FlasGozleriGoster(false); }   // 11.12: beyaz göz artık baş kemiğine bağlı göz küreleriyle (YsIrisleriGuncelle)

			// 11.12 Devour referansı: yüzün arkasında turuncu ateş + kenar ışığı, soluk ten (doygunluk düşük).
			{
				static TAutoConsoleVariable<int32> CVarJsAtes(TEXT("mahzen.JsAtes"), 1, TEXT("Jumpscare arka plan atesi + turuncu kenar isigi (0 = kapali)."));
				static TAutoConsoleVariable<float> CVarJsDoygunluk(TEXT("mahzen.JsDoygunluk"), 0.7f, TEXT("Jumpscare sahnesinde renk doygunlugu (1 = normal, kucuk = soluk ten)."));
				static TAutoConsoleVariable<float> CVarJsKenarIsik(TEXT("mahzen.JsKenarIsik"), 150.0f, TEXT("Jumpscare turuncu kenar isigi (kandela)."));
				const float Doy = FMath::Clamp(CVarJsDoygunluk.GetValueOnGameThread(), 0.0f, 2.0f);
				PP.bOverride_ColorSaturation = true;
				PP.ColorSaturation = FVector4(Doy, Doy, Doy, 1.0f);
				if (CVarJsAtes.GetValueOnGameThread() > 0)
				{
					const FVector KL = Kamera->GetComponentLocation();
					const FVector F = Kamera->GetForwardVector();
					const FVector R = Kamera->GetRightVector();
					const FVector U = Kamera->GetUpVector();
					if (UParticleSystem* Ates = LoadObject<UParticleSystem>(nullptr, TEXT("/Game/Dungeon/Fire/Particle_Systems/PS_Fire_00.PS_Fire_00")))
					{
						const FVector Noktalar[] = { KL + F * 95.0f - R * 45.0f - U * 55.0f, KL + F * 95.0f + R * 45.0f - U * 55.0f, KL + F * 120.0f - U * 75.0f };
						for (const FVector& N : Noktalar)
						{
							if (UParticleSystemComponent* P = UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), Ates, N, FRotator::ZeroRotator, FVector(1.0f), false))
							{
								GYsAtesBilesenleri.Add(P);
							}
						}
					}
					UPointLightComponent* Kenar = NewObject<UPointLightComponent>(this);
					Kenar->SetMobility(EComponentMobility::Movable);
					Kenar->RegisterComponent();
					Kenar->SetWorldLocation(KL + F * 45.0f + U * 8.0f);
					Kenar->SetIntensityUnits(ELightUnits::Candelas);
					Kenar->SetIntensity(CVarJsKenarIsik.GetValueOnGameThread());
					Kenar->SetLightColor(FLinearColor(1.0f, 0.42f, 0.1f));
					Kenar->SetAttenuationRadius(160.0f);
					Kenar->SetCastShadows(false);
					Kenar->LightingChannels.bChannel0 = false;
					Kenar->LightingChannels.bChannel1 = true;
					Kenar->LightingChannels.bChannel2 = false;
					Kenar->MarkRenderStateDirty();
					GYsAtesBilesenleri.Add(Kenar);
				}
			}
			YsGenlikCarpani = 1.0f;
			YsOncekiSin = 0.0f;
			// Elle ayarlanan eğriler (Önizleme aktörü): varsa hareket/çene bunlardan okunur.
			YsDonusEgri = C->bEgrilerKullan ? C->DonusEgrisi.LoadSynchronous() : nullptr;
			YsKonumEgri = C->bEgrilerKullan ? C->KonumEgrisi.LoadSynchronous() : nullptr;
			YsCeneEgri = C->bEgrilerKullan ? C->CeneEgrisi.LoadSynchronous() : nullptr;

			// Arka plan siyah: kamera çevresinde içten siyah küre (yüzün dışında ortam görünmesin). Işık kanalı/gölge yok.
			if (C->bKaranlikKure && !YsKaranlikKure)
			{
				UStaticMesh* KureMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
				UMaterialInterface* KureMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Jumpscare/M_JumpscareKaranlik.M_JumpscareKaranlik"));   // opak + unlit + iki yüzlü siyah
				const bool bOzelMat = KureMat != nullptr;
				if (!KureMat) { KureMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")); }   // yedek: siyah lit
				if (KureMesh)
				{
					YsKaranlikKure = NewObject<UStaticMeshComponent>(this);
					YsKaranlikKure->SetStaticMesh(KureMesh);
					if (KureMat)
					{
						if (bOzelMat)
						{
							YsKaranlikKure->SetMaterial(0, KureMat);
						}
						else
						{
							UMaterialInstanceDynamic* KM = UMaterialInstanceDynamic::Create(KureMat, this);
							if (KM) { KM->SetVectorParameterValue(TEXT("Color"), FLinearColor::Black); YsKaranlikKure->SetMaterial(0, KM); }
						}
					}
					YsKaranlikKure->SetCollisionEnabled(ECollisionEnabled::NoCollision);
					YsKaranlikKure->SetCastShadow(false);
					YsKaranlikKure->SetMobility(EComponentMobility::Movable);
					YsKaranlikKure->RegisterComponent();
					const float KR = FMath::Max(40.0f, C->GelisMesafeCm + C->KaranlikKureYaricapCm) / 50.0f;   // her karede YsYuzKilitle kızın mesafesine göre küçültür
					YsKaranlikKure->SetWorldScale3D(FVector(KR, KR, KR));   // malzeme iki yüzlü: içten de çizilir
					YsKaranlikKure->SetWorldLocation(Kamera->GetComponentLocation());
				}
			}

			// Ekran efektleri: koyu vinyet + hafif renk kayması; ortam görünmesin.
			PP.bOverride_VignetteIntensity = true;
			PP.VignetteIntensity = C->Vinyet;
			PP.bOverride_SceneFringeIntensity = true;
			PP.SceneFringeIntensity = C->RenkKaymasi;
			PP.bOverride_MotionBlurMax = true;
			PP.MotionBlurMax = C->BulanikMaks;
			PP.bOverride_MotionBlurTargetFPS = true;
			PP.MotionBlurTargetFPS = C->BulanikHedefFps;
			PP.bOverride_MotionBlurAmount = true;
			PP.MotionBlurAmount = 0.0f;
			YsSonrakiPozSn = 0.0f;
			bYsBasYakalandi = false;
			YsPozSayac = 0;
			YsAsiriAra = FMath::RandRange(4, 5);
			YsSonPoz = -1;
		}

		// Çığlık süresiz hissedilsin: biten çığlığın yerine bir sonraki (art arda aynı olmaz) girer.
		if (Ts >= YsCiglikBitis - 0.25f && Ts < FMath::Max(0.3f, C->SahneSn) - 0.3f)
		{
			USoundBase* Ses = nullptr;
			if (JsCiglikSesleri.Num() > 0)
			{
				int32 Sec = FMath::RandRange(0, JsCiglikSesleri.Num() - 1);
				if (JsCiglikSesleri.Num() > 1 && Sec == FlasSonCiglik) { Sec = (Sec + 1) % JsCiglikSesleri.Num(); }
				FlasSonCiglik = Sec;
				Ses = JsCiglikSesleri[Sec];
			}
			else
			{
				Ses = CiglikSesi;
			}
			if (Ses)
			{
				FlasSesCal(Ses, C->CiglikSeviye, 1.0f);
				const float Sure = Ses->GetDuration();
				YsCiglikBitis = Ts + ((Sure > 0.2f && Sure < INDEFINITELY_LOOPING_DURATION) ? Sure : 999.0f);
			}
			else
			{
				YsCiglikBitis = 999.0f;
			}
		}

		// Poz: her 0.1-0.2 sn'de ani, sert geçiş. Fotosensitivite açıkken daha seyrek.
		YsSonrakiPozSn -= DeltaTime;
		if (YsSonrakiPozSn <= 0.0f)
		{
			YsPozSec();
			if (C->bVideoHareketi || C->bTekSupurme || YsDonusEgri || YsKonumEgri || C->KafaAnahtarlari.Num() > 0 || YsAnimSeq)
			{
				YsPozRot = FRotator::ZeroRotator;   // video/süpürme/eğri modunda hareketi sürekli salınım modeli verir; rastgele poz sıfırlanır
				YsPozKayma = FVector2D::ZeroVector;
				YsPozOnArka = 0.0f;
			}
			const float AMin = FMath::Max(0.03f, C->PozAralikMinSn);
			const float AMax = FMath::Max(AMin, C->PozAralikMaxSn);
			YsSonrakiPozSn = FMath::RandRange(AMin, AMax) * (bAz ? C->FotoAralikCarpani : 1.0f);
			YsBulanikKalan = C->BulanikSuresiSn;   // geçişte kısa hareket bulanıklığı
		}
		YsBulanikKalan = FMath::Max(0.0f, YsBulanikKalan - DeltaTime);
		PP.MotionBlurAmount = (YsBulanikKalan > 0.0f) ? C->HareketBulanikligi * (bAz ? 0.5f : 1.0f) : 0.0f;

		// Kamera oyuncunun gözünde sabit; çok az titreme (JsSarsintiCarpani ve fotosensitivite çarpanları uygulanır).
		{
			const float Titreme = C->KameraTitremeDerece * SarsC * (bAz ? C->FotoAciCarpani : 1.0f);
			Kamera->SetRelativeRotation(KameraTabanRot + FRotator(
				Titreme * FMath::PerlinNoise1D(T * 31.0f + 3.0f),
				Titreme * FMath::PerlinNoise1D(T * 27.0f + 11.0f),
				Titreme * 0.5f * FMath::PerlinNoise1D(T * 23.0f + 19.0f)));
		}

		// Geliş ilerlemesi ve Devour tarzı sürekli kafa sallanması (pozların üstüne biner; fotosensitivitede küçülür).
		const float GelisSure = FMath::Max(0.05f, C->GelisSn);
		const float Ilerleme = FMath::Clamp(Ts / GelisSure, 0.0f, 1.0f);
		if (YsYuzDirIsik)
		{
			static TAutoConsoleVariable<float> CVarIsikSiddet(TEXT("mahzen.JsYuzIsikSiddeti"), -999.0f, TEXT("Jumpscare yuz isigi siddeti (lux); -999 = Config."));
			static TAutoConsoleVariable<float> CVarIsikEgim(TEXT("mahzen.JsYuzIsikEgim"), -999.0f, TEXT("Jumpscare yuz isigi egimi (derece, negatif = yukaridan); -999 = Config."));
			const float IsikS = CVarIsikSiddet.GetValueOnGameThread() > -900.0f ? CVarIsikSiddet.GetValueOnGameThread() : C->YuzIsikSiddeti;
			const float IsikE = CVarIsikEgim.GetValueOnGameThread() > -900.0f ? CVarIsikEgim.GetValueOnGameThread() : C->YuzIsikEgim;
			YsYuzDirIsik->SetRelativeRotation(FRotator(IsikE, 0.0f, 0.0f));
			YsYuzDirIsik->SetIntensity(IsikS * C->YuzIsikCarpani);
		}
		if (!bYsVurusCaldi && Ilerleme >= 1.0f)
		{
			bYsVurusCaldi = true;
			FlasSesCal(AktifVurusSesi(), C->VurusSeviye, 1.0f);   // sert çarpma: kız kameraya vardığı an
		}
		FRotator Sallanma = FRotator::ZeroRotator;
		FVector2D EkKayma = FVector2D::ZeroVector;
		float EkOlcek = 0.0f;
		float KlipJaw = -1.0f;
		YsAnimSeq = nullptr;
		if (C->bKafaAnimKullan && C->bKafaSadece && C->KafaAnimasyonu.IsValid())
		{
			YsAnimSeq = Cast<UAnimSequence>(C->KafaAnimasyonu.TryLoad());
		}
		if (YsAnimSeq)
		{
			// Kafa hareketi AS_Jumpscare_Kafa animasyonundan: kamera/yüz kilidi sallanmaz, kemikler animasyonla döner.
			YsAnimTc = FMath::Clamp(FMath::Max(0.0f, Ts - GelisSure), 0.0f, YsAnimSeq->GetPlayLength());
			KlipJaw = 1.0f;
		}
		else if (C->KafaAnahtarlari.Num() > 0)
		{
			// Saniye saniye anahtar tablosu (Project Settings > Mahzen Jumpscare > Anahtarlar): geliş bittikten sonraki saniyeye göre.
			const float Tc = FMath::Max(0.0f, Ts - GelisSure);
			const float AciK = (bAz ? C->FotoAciCarpani : 1.0f);
			const FJumpscareAnahtar K = UMahzenJumpscareAyar::TabloDegeri(C->KafaAnahtarlari, Tc);
			Sallanma = FRotator(K.Pitch * AciK, K.Yaw * AciK, K.Roll * AciK);
			EkKayma = FVector2D(K.Yan, K.Dikey) * (bAz ? 0.6f : 1.0f);
			EkOlcek = K.Mesafe;
			KlipJaw = K.Cene;
			static FVector2D OncekiTabloKayma = FVector2D::ZeroVector;
			static FRotator OncekiTabloDonus = FRotator::ZeroRotator;
			const float HizT = (DeltaTime > KINDA_SMALL_NUMBER) ? ((EkKayma - OncekiTabloKayma).Size() + (Sallanma - OncekiTabloDonus).GetNormalized().Euler().Size() * 0.15f) / DeltaTime : 0.0f;
			OncekiTabloKayma = EkKayma;
			OncekiTabloDonus = Sallanma;
			PP.MotionBlurAmount = FMath::Clamp(HizT / FMath::Max(10.0f, C->VideoBulanikHizi), 0.0f, 1.0f) * C->HareketBulanikligi * (bAz ? 0.5f : 1.0f);
		}
		else if (YsDonusEgri || YsKonumEgri || YsCeneEgri)
		{
			// Elle ayarlanan eğriler: zaman = geliş bittikten sonraki saniye (Önizleme aktörüyle aynı hesap).
			const float Tc = FMath::Max(0.0f, Ts - GelisSure);
			const float AciK = (bAz ? C->FotoAciCarpani : 1.0f);
			if (YsDonusEgri)
			{
				const FVector D = YsDonusEgri->GetVectorValue(Tc);
				Sallanma = FRotator(D.Z * AciK, D.X * AciK, D.Y * AciK);
			}
			if (YsKonumEgri)
			{
				const FVector K = YsKonumEgri->GetVectorValue(Tc);
				EkKayma = FVector2D(K.X, K.Y) * (bAz ? 0.6f : 1.0f);
				EkOlcek = K.Z;
			}
			if (YsCeneEgri) { KlipJaw = FMath::Clamp(YsCeneEgri->GetFloatValue(Tc), 0.0f, 1.0f); }
			static FVector2D OncekiEgriKayma = FVector2D::ZeroVector;
			static FRotator OncekiEgriDonus = FRotator::ZeroRotator;
			const float HizE = (DeltaTime > KINDA_SMALL_NUMBER) ? ((EkKayma - OncekiEgriKayma).Size() + (Sallanma - OncekiEgriDonus).GetNormalized().Euler().Size() * 0.15f) / DeltaTime : 0.0f;
			OncekiEgriKayma = EkKayma;
			OncekiEgriDonus = Sallanma;
			PP.MotionBlurAmount = FMath::Clamp(HizE / FMath::Max(10.0f, C->VideoBulanikHizi), 0.0f, 1.0f) * C->HareketBulanikligi * (bAz ? 0.5f : 1.0f);
		}
		else if (C->bTekSupurme)
		{
			// Tek yavaş süpürme: yüz ekranın sağ kenarından sol kenarına (kameraya göre) bir kez gider; yüz önce sola, sonra sağa döner.
			const float SupSure = FMath::Max(0.3f, C->SupurmeSn);
			const float P = FMath::Clamp((Ts - GelisSure) / SupSure, 0.0f, 1.0f);
			const float Yum = P * P * (3.0f - 2.0f * P);   // yumuşak başla/bitir
			const float AciK = (bAz ? C->FotoAciCarpani : 1.0f);
			const float Th2 = FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(Kamera->FieldOfView, 20.0f, 150.0f) * 0.5f));
			const float Mes2 = (C->MesafeCm > 0.5f) ? C->MesafeCm : FMath::Max(1.0f, C->YuzGenislikCm / (2.0f * Th2 * FMath::Max(0.3f, C->YuzGenislikOrani)));
			const float EkranGen = 2.0f * Th2 * Mes2;   // son mesafedeki ekran genişliği (cm)
			const float Genlik = C->SupurmeYanOrani * EkranGen;
			EkKayma = FVector2D(Genlik * (1.0f - 2.0f * Yum) * (bAz ? 0.6f : 1.0f), 0.0f);   // + sağ -> - sol
			Sallanma.Yaw = C->SupurmeAciDerece * 0.5f * (2.0f * Yum - 1.0f) * AciK;           // kafa sabit: -aci/2 (sağa bakış) -> +aci/2 (sola bakış)
			Sallanma.Roll = C->SupurmeRoll * FMath::Sin(Yum * PI) * AciK * -1.0f;
			const float Tw = 2.0f * PI * C->SupurmeTitremeHz * Ts;
			Sallanma.Yaw += C->SupurmeTitremeDerece * AciK * FMath::Sin(Tw);
			Sallanma.Roll += C->SupurmeTitremeDerece * AciK * FMath::Sin(1.7f * Tw + 0.9f);
			Sallanma.Pitch = C->SupurmeTitremeDerece * AciK * 0.7f * FMath::Sin(1.3f * Tw + 2.0f);
			KlipJaw = 0.95f;
			static float OncekiX = 0.0f;
			const float HizX = (DeltaTime > KINDA_SMALL_NUMBER) ? FMath::Abs(EkKayma.X - OncekiX) / DeltaTime : 0.0f;
			OncekiX = EkKayma.X;
			PP.MotionBlurAmount = FMath::Clamp(HizX / FMath::Max(10.0f, C->VideoBulanikHizi), 0.0f, 1.0f) * C->HareketBulanikligi * (bAz ? 0.5f : 1.0f);
		}
		else if (C->bVideoHareketi)
		{
			// Devour videosundan kare kare ölçülen iz: 91 kare (150-240, ~3.1 sn) bir kez oynatılır; uzarsa ayna çevrilip tekrarlar.
			constexpr int32 KN = UE_ARRAY_COUNT(GYsKareler);
			constexpr float KareSn = 1.0f / 29.5f;
			const float Hiz = FMath::Max(0.1f, C->VideoHizCarpani) * (bAz ? 0.6f : 1.0f);
			const float KT = FMath::Max(0.0f, Ts - GelisSure) * Hiz / KareSn;   // klip karesi (kesirli)
			const int32 Tur = FMath::FloorToInt(KT / KN);
			const float Yerel = KT - Tur * KN;
			const int32 I0 = FMath::Clamp(FMath::FloorToInt(Yerel), 0, KN - 1);
			const int32 I1 = (I0 + 1) % KN;
			const float A = Yerel - FMath::FloorToInt(Yerel);
			const FYsKare& K0 = GYsKareler[I0];
			const FYsKare& K1 = GYsKareler[I1];
			auto L = [A](float X, float Y) { return FMath::Lerp(X, Y, A); };
			const float Ayna = (Tur % 2 == 0) ? 1.0f : -1.0f;
			const float AciK = (bAz ? C->FotoAciCarpani : 1.0f) * C->VideoAciCarpani;
			// Konum: videoda yüz genişliği ~0.9 kare genişliği = YuzGenislikCm; bu oranla cm'ye çevrilir.
			const float CmKareGen = C->YuzGenislikCm / 0.9f;
			const float CmKareYuk = CmKareGen * (360.0f / 480.0f);   // kare kesiti 360x480
			const float YanK = C->VideoYanCarpani * (bAz ? C->FotoAciCarpani : 1.0f);
			EkKayma = FVector2D((L(K0.U, K1.U) - 0.5f) * CmKareGen * Ayna * YanK, -(L(K0.V, K1.V) - 0.33f) * CmKareYuk * 1.33f * YanK);
			Sallanma.Roll = L(K0.Roll, K1.Roll) * Ayna * AciK;
			Sallanma.Yaw = L(K0.Yaw, K1.Yaw) * Ayna * AciK;
			Sallanma.Pitch = L(K0.Pitch, K1.Pitch) * AciK;   // 11.12: videodan olculen bas egimi
			EkOlcek = FMath::Clamp(0.40f / FMath::Max(0.1f, L(K0.S, K1.S)) - 1.0f, -0.3f, 0.3f) * C->VideoOlcekCarpani;
			KlipJaw = L(K0.Jaw, K1.Jaw);
			// Hareket bulanıklığı: kare başına kayma hızından (hızlı süpürmede belirgin).
			static FVector2D OncekiKayma = FVector2D::ZeroVector;
			const float Hizi = (DeltaTime > KINDA_SMALL_NUMBER) ? (EkKayma - OncekiKayma).Size() / DeltaTime : 0.0f;
			OncekiKayma = EkKayma;
			PP.MotionBlurAmount = FMath::Clamp(Hizi / FMath::Max(10.0f, C->VideoBulanikHizi), 0.0f, 1.0f) * C->HareketBulanikligi * (bAz ? 0.5f : 1.0f);
		}
		else
		{
			const float W = 2.0f * PI * FMath::Max(0.5f, C->SallamaHz) * Ts;
			const float AciK = bAz ? C->FotoAciCarpani : 1.0f;
			Sallanma.Yaw = C->SallamaYaw * AciK * (0.7f * FMath::Sin(W) + 0.3f * FMath::Sin(2.3f * W + 1.1f));
			Sallanma.Roll = C->SallamaRoll * AciK * (0.7f * FMath::Sin(1.7f * W + 0.6f) + 0.3f * FMath::Sin(0.6f * W));
			Sallanma.Pitch = C->SallamaPitch * AciK * FMath::Sin(1.3f * W + 2.0f);
		}
		YsYuzKilitle(Kamera, PC, Ilerleme, Sallanma, EkKayma, EkOlcek);

		// Ağız: neredeyse hep sonuna kadar açık, hafif titrer; saniyede ~2-3 kez biraz kapanıp tekrar açılır ama asla tam kapanmaz.
		{
			const float Min = FMath::Clamp(C->CeneKapanmaMin, 0.2f, 1.0f);
			const float Faz = FMath::Frac(Ts * FMath::Max(0.0f, C->CeneKapanmaHz));
			const float Dip = (C->CeneKapanmaHz > 0.0f) ? FMath::Sin(FMath::Clamp(Faz / 0.28f, 0.0f, 1.0f) * PI) : 0.0f;   // kısa bir çukur, sonra açık
			const float Titre = C->CeneTitremeGenlik * FMath::Sin(2.0f * PI * C->CeneTitremeHz * Ts);
			const float Acik = (KlipJaw >= 0.0f)
				? FMath::Clamp(FMath::Lerp(Min, C->CeneAcik, KlipJaw) + Titre, Min, FMath::Max(1.0f, C->CeneAcik))   // video izinden çene
				: FMath::Clamp(FMath::Lerp(C->CeneAcik, Min, Dip) + Titre, Min, FMath::Max(1.0f, C->CeneAcik));
			KizMesh->SetMorphTarget(TEXT("JawOpen"), Acik);
			KizMesh->SetMorphTarget(TEXT("JawClosed"), 0.0f);
			YsIfadeUygula(KizMesh, Acik / FMath::Max(1.0f, C->CeneAcik));   // 11.12: dişler + iri gözler
			bYuzMorphAcik = true;
		}

		WidgetBilesenleriniGizle();
		return;
	}

	// 3) Sert siyah kesme: tüm ses bir anda kesilir, siyah süresince sessiz.
	if (!bFlasKesildi && T >= SahneBit)
	{
		bFlasKesildi = true;
		bFlasSiyah = true;
		SetActorHiddenInGame(true);
		YsKureKaldir();
		YsIrisleriKaldir();
		bYsBasYakalandi = false;
		if (UKizAnimInstance* BasInst = Cast<UKizAnimInstance>(KizMesh->GetAnimInstance())) { BasInst->JsBasAyarla(false, 0.0f, 0.0f, 0.0f); BasInst->JsAnimAyarla(nullptr, 0.0f); }
		YsAnimSeq = nullptr;
		if (bYuzMorphAcik)
		{
			KizMesh->SetMorphTarget(TEXT("JawOpen"), 0.0f);
			bYuzMorphAcik = false;
		}
		if (FlasYuzIsigi) { FlasYuzIsigi->SetVisibility(false); }
		if (FlasSimsek) { FlasSimsek->SetVisibility(false); }
		if (KanIsigi) { KanIsigi->SetVisibility(false); }
		FlasGozleriGoster(false);
		PP.MotionBlurAmount = 0.0f;
		PP.bOverride_MotionBlurMax = false;
		PP.bOverride_MotionBlurTargetFPS = false;
		if (bYsDebugKapali && GEngine) { GEngine->bEnableOnScreenDebugMessages = bYsEskiDebug; bYsDebugKapali = false; }
		for (const TWeakObjectPtr<UAudioComponent>& S : FlasSesleri)
		{
			if (UAudioComponent* A = S.Get())
			{
				A->Stop();   // yumuşak söndürme yok: bir anda kesilir
			}
		}
		FlasSesleri.Reset();
		if (C->bSessizlikteSesiKis)
		{
			YsSesDuzeyi(0.0f);
			bYsSesKisik = true;
		}
		PC->PlayerCameraManager->StartCameraFade(1.0f, 1.0f, 0.01f, FLinearColor::Black, false, true);
	}

	// 4) Siyah ekranda bekleme, sonra mevcut akış.
	if (bFlasKesildi && T >= OluBit)
	{
		bFlasAktif = false;
		if (bYsSesKisik) { YsSesDuzeyi(1.0f); bYsSesKisik = false; }
		if (JumpscareDonguAcikMi())
		{
			YerelYenidenDog();
			DonguZamanla(CVarJumpscareDonguAra.GetValueOnGameThread());
			return;
		}
		FlasTemizle();
		OlumEkraniGoster();
	}
}

// ===== Scare tipi ses seçimi ve süre raporu (Aşama 2) =====

USoundBase* AMyCharacter::AktifBeklentiSesi() const
{
	if (JsVaryantlar.IsValidIndex(VaryantIndeksi) && JsVaryantlar[VaryantIndeksi].BeklentiSesi)
	{
		return JsVaryantlar[VaryantIndeksi].BeklentiSesi;
	}
	return JsBeklentiSesi;
}

USoundBase* AMyCharacter::AktifVurusSesi() const
{
	if (JsVaryantlar.IsValidIndex(VaryantIndeksi) && JsVaryantlar[VaryantIndeksi].VurusSesi)
	{
		return JsVaryantlar[VaryantIndeksi].VurusSesi;
	}
	return JsHitSesi;
}

// Her ses için süre (sn) ve ana zamanlamalar. Ölçüm amaçlı: tahmin yerine gerçek süreleri görmek için.
void AMyCharacter::JsSureRaporuYaz()
{
	JsSesleriYukle();
	auto Yaz = [](const TCHAR* Ad, const USoundBase* S)
	{
		if (!S)
		{
			UE_LOG(LogTemp, Display, TEXT("JsSureRapor  %-22s : (bos)"), Ad);
			return;
		}
		const float Sure = S->GetDuration();
		if (S->IsLooping() || Sure >= INDEFINITELY_LOOPING_DURATION)
		{
			UE_LOG(LogTemp, Display, TEXT("JsSureRapor  %-22s : DONGU  (%s)"), Ad, *S->GetName());
		}
		else
		{
			UE_LOG(LogTemp, Display, TEXT("JsSureRapor  %-22s : %6.2f sn  (%s)"), Ad, Sure, *S->GetName());
		}
	};
	UE_LOG(LogTemp, Display, TEXT("=== JsSureRapor (%s) ==="), *GetName());
	Yaz(TEXT("JsHitSesi"), JsHitSesi);
	Yaz(TEXT("JsBeklentiSesi"), JsBeklentiSesi);
	Yaz(TEXT("JsSubSesi"), JsSubSesi);
	Yaz(TEXT("JsTizSesi"), JsTizSesi);
	Yaz(TEXT("JsCeneSesi"), JsCeneSesi);
	Yaz(TEXT("JsCinlamaSesi"), JsCinlamaSesi);
	Yaz(TEXT("JsOnUgultuSesi"), JsOnUgultuSesi);
	Yaz(TEXT("JsBogmaSesi"), JsBogmaSesi);
	Yaz(TEXT("JsDusmeSesi"), JsDusmeSesi);
	Yaz(TEXT("FlasVurusG"), FlasVurusG);
	for (int32 I = 0; I < JsCiglikSesleri.Num(); ++I)
	{
		Yaz(*FString::Printf(TEXT("JsCiglik[%d]"), I), JsCiglikSesleri[I]);
	}
	for (int32 I = 0; I < FlasSimsekSesleri.Num(); ++I)
	{
		Yaz(*FString::Printf(TEXT("FlasSimsek[%d]"), I), FlasSimsekSesleri[I]);
	}
	for (int32 I = 0; I < JsVaryantlar.Num(); ++I)
	{
		Yaz(*FString::Printf(TEXT("Varyant[%d].Beklenti"), I), JsVaryantlar[I].BeklentiSesi);
		Yaz(*FString::Printf(TEXT("Varyant[%d].Vurus"), I), JsVaryantlar[I].VurusSesi);
	}
	const float FlasToplam = FlasSure1 + FlasAra + FlasSure3;
	UE_LOG(LogTemp, Display, TEXT("JsSureRapor  Zaman: OnSure=%.2f  Flas1=%.2f  Ara=%.2f  Flas3=%.2f  (flaslar toplami %.2f)  Bogma=%.2f  UzunBitis=%d  Cinlama=%.2f"),
		FlasOnSure, FlasSure1, FlasAra, FlasSure3, FlasToplam, FlasBogmaSure, bFlasUzunBitis ? 1 : 0, FlasCinlamaSure);
	UE_LOG(LogTemp, Display, TEXT("JsSureRapor  Toplam (beklenti+flaslar+bogma) ~ %.2f sn; sesler bundan uzunsa kuyruk %0.2f/%0.2f sn fade ile soner."),
		FlasOnSure + FlasToplam + (bFlasUzunBitis ? FlasBogmaSure : 0.0f), JsKesmeSonumSn, JsTemizleSonumSn);
}

#if !UE_BUILD_SHIPPING
// TEST KOMUTU: dünyadaki AMyCharacter örnekleri için JsSureRaporuYaz çalıştırır (PIE'de). Yalnız non-shipping.
static FAutoConsoleCommandWithWorld GJsSureRaporKomutu(
	TEXT("mahzen.JsSureRapor"),
	TEXT("Jumpscare ses sureleri ve zamanlama raporunu Output Log'a yazar (PIE'de calistir)."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* W)
	{
		int32 Adet = 0;
		if (W)
		{
			TSet<const UClass*> Gorulen;   // her Blueprint sınıfı için bir kez (ayni sinifin ornekleri ayni degerleri tasir)
			for (TActorIterator<AMyCharacter> It(W); It; ++It)
			{
				bool bYeni = false;
				Gorulen.Add(It->GetClass(), &bYeni);
				if (bYeni)
				{
					It->JsSureRaporuYaz();
					++Adet;
				}
			}
		}
		if (Adet == 0)
		{
			UE_LOG(LogTemp, Display, TEXT("mahzen.JsSureRapor: dunyada AMyCharacter yok (PIE'de calistir)"));
		}
	}));
#endif

// ================= Hayalet geçişi: yavaş belirme/solma + ölüm için göz göze koşulu (08.11) =================

static TAutoConsoleVariable<float> CVarHayaletSoluklasmaSn(TEXT("mahzen.HayaletSoluklasmaSn"), 3.0f,
	TEXT("Kizin Hayalet moduna girerken solma / cikarken belirme suresi (sn)."));
static TAutoConsoleVariable<float> CVarOlumKadrajPayi(TEXT("mahzen.OlumKadrajPayi"), 0.95f,
	TEXT("Olum icin kizin basi+govdesi kadrajin bu orani icinde olmali (1 = kenarda da olur, kucuk = daha ortada)."));
static TAutoConsoleVariable<float> CVarOlumYuzEsigi(TEXT("mahzen.OlumYuzEsigi"), 0.2f,
	TEXT("Olum icin kizin yuzunun oyuncuya donuklugu (dot): 1 = tam goz goze, 0.5 = +-60 derece, 0 = yan."));

static FString KizModAdiOku(const AActor* Kiz)
{
	if (const FStrProperty* P = FindFProperty<FStrProperty>(Kiz->GetClass(), TEXT("GuncelModAdi")))
	{
		return P->GetPropertyValue_InContainer(Kiz);
	}
	return FString();
}

float AMyCharacter::SunucuZamani() const
{
	const UWorld* Dunya = GetWorld();
	if (!Dunya)
	{
		return 0.0f;
	}
	if (const AGameStateBase* GS = Dunya->GetGameState())
	{
		return GS->GetServerWorldTimeSeconds();
	}
	return Dunya->GetTimeSeconds();
}

float AMyCharacter::HayaletGecisGorunurluk() const
{
	const float Sure = FMath::Max(0.2f, HayaletGecis.Sure);   // süre sunucudan gelir: her makinede aynı eğri
	const float Alfa = FMath::Clamp((SunucuZamani() - HayaletGecis.BaslangicZamani) / Sure, 0.0f, 1.0f);
	return FMath::Lerp(HayaletGecis.BaslangicGorunurluk, HayaletGecis.bHayalet ? 0.0f : 1.0f, Alfa);
}

void AMyCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AMyCharacter, HayaletGecis);
	DOREPLIFETIME(AMyCharacter, bSunucudaGizli);
}

void AMyCharacter::OnRep_HayaletGecis()
{
	// Fade her karede HayaletGecis'ten yerel hesaplanır (HayaletGorunurlukGuncelle); burada yalnız izleme günlüğü.
	UE_LOG(LogTemp, Verbose, TEXT("Kiz: HayaletGecis geldi (hayalet=%d, bas=%.2f, bas gorunurluk=%.2f)"),
		HayaletGecis.bHayalet ? 1 : 0, HayaletGecis.BaslangicZamani, HayaletGecis.BaslangicGorunurluk);
}

void AMyCharacter::HayaletGorunurlukGuncelle(float DeltaTime)
{
	if (HasAuthority()) { bSunucudaGizli = IsHidden(); }
	if (JumpscareAktifMi())
	{
		return;
	}
	USkeletalMeshComponent* Gorunum = GetMesh();
	if (!Gorunum)
	{
		return;
	}

	// SUNUCU: mod değişince geçişi başlat (replike durum). Sunucuda RepNotify çağrılmaz; gerek de yok (Tick hesaplar).
	if (HasAuthority())
	{
		// Kullanıcı isteği (28.11): kız hep görünsün ve hep takip etsin -> Hayalet moduna geçmesin (Agresif'e çevrilir). `mahzen.KizHepGorunsun 0` ile eski davranış.
		static TAutoConsoleVariable<int32> CVarKizHepGorunsun(TEXT("mahzen.KizHepGorunsun"), 1, TEXT("1: kiz Hayalet moduna girmez (hep gorunur, hep takip eder), 0: normal mod dongusu."));
		if (CVarKizHepGorunsun.GetValueOnGameThread() != 0)
		{
			if (FStrProperty* ModP = CastField<FStrProperty>(GetClass()->FindPropertyByName(TEXT("GuncelModAdi"))))
			{
				if (ModP->GetPropertyValue_InContainer(this).Equals(TEXT("Hayalet"), ESearchCase::IgnoreCase))
				{
					ModP->SetPropertyValue_InContainer(this, FString(TEXT("Agresif")));
				}
			}
		}
		const FString Mod = KizModAdiOku(this);
		if (!Mod.IsEmpty())
		{
			const bool bHayaletMod = Mod.Equals(TEXT("Hayalet"), ESearchCase::IgnoreCase);
			// 26.12: Hayalet modunda arada bir oyuncunun gözü önünde silik siluet: yarıya kadar belirir, sonra solar (~1,1 sn). Bu modda öldüremez.
			static TWeakObjectPtr<AMyCharacter> SSiluetKizi;
			static double SSiluetBitis = -1.0, SSiluetSonraki = 0.0;
			const double Sn = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
			if (SSiluetKizi.Get() != this) { SSiluetKizi = this; SSiluetBitis = -1.0; SSiluetSonraki = 0.0; }
			const float SiluetAra = CVarKizSaldirgan.GetValueOnGameThread() > 0 ? CVarKizSiluetAra.GetValueOnGameThread() : 0.f;
			if (!bHayaletMod) { SSiluetBitis = -1.0; SSiluetSonraki = Sn + 6.0; }
			else if (SiluetAra > 0.f && bHayaletGizledi && Sn >= SSiluetSonraki && GetWorld() && UOyunDurumu::OynanisKipindeMi())
			{
				SSiluetSonraki = Sn + 0.25;   // uygun an değilse çeyrek saniye sonra yine bak
				for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
				{
					const APawn* P = It->IsValid() ? It->Get()->GetPawn() : nullptr;
					if (!P) { continue; }
					const FVector Goz = P->GetPawnViewLocation();
					const FVector Fark = GetActorLocation() + FVector(0.f, 0.f, 50.f) - Goz;
					if (Fark.Size() < 280.f || Fark.Size() > 1500.f) { continue; }
					if (FVector::DotProduct(P->GetViewRotation().Vector(), Fark.GetSafeNormal()) < 0.84f) { continue; }
					FCollisionQueryParams QS(SCENE_QUERY_STAT(KizSiluet), false, this);
					QS.AddIgnoredActor(P);
					FHitResult V;
					if (GetWorld()->LineTraceSingleByChannel(V, Goz, Goz + Fark, ECC_Visibility, QS)) { continue; }
					SSiluetBitis = Sn + 0.45;
					SSiluetSonraki = Sn + SiluetAra + FMath::FRandRange(0.f, 9.f);
					UE_LOG(LogTemp, Log, TEXT("Kiz: siluet, mesafe %.0f"), Fark.Size());
					break;
				}
			}
			const bool bSiluet = bHayaletMod && Sn < SSiluetBitis;
			const bool bHayalet = bHayaletMod && !bSiluet;
			if (bHayalet != HayaletGecis.bHayalet)
			{
				FHayaletGecis Yeni;
				Yeni.bHayalet = bHayalet;
				Yeni.BaslangicZamani = SunucuZamani();
				Yeni.BaslangicGorunurluk = HayaletGorunurluk;   // yarıda yön değişimi sıçramasın
				Yeni.Sure = (bSiluet || (bHayaletMod && SSiluetBitis > 0.0)) ? 0.75f : FMath::Max(0.2f, CVarHayaletSoluklasmaSn.GetValueOnGameThread());
				if (!bSiluet) { SSiluetBitis = -1.0; }
				HayaletGecis = Yeni;
			}
		}
	}

	if (!HasAuthority() && IsHidden() != bSunucudaGizli) { SetActorHiddenInGame(bSunucudaGizli); }

	// HER MAKİNE: görünürlük replike durumdan hesaplanır (kare başına ağ trafiği yok).
	HayaletGorunurluk = HayaletGecisGorunurluk();

	// Kullanıcı isteği (28.11): kız oyun sırasında HİÇ gizlenmesin (BP başlangıçta/menüden sonra gizli bırakıyordu: PIE'de mod Takipçi iken hidden=true ölçüldü).
	// Jumpscare/ölüm sekansı yukarıda zaten döndü; kapatmak için `mahzen.KizHepGorunsun 0`.
	{
		const IConsoleVariable* CVarHep = HasAuthority() ? IConsoleManager::Get().FindConsoleVariable(TEXT("mahzen.KizHepGorunsun")) : nullptr;
		// 25.12: ayar 0 iken (Hayalet modu acik) BP'nin baslangic gizlemesi ilk Hayalet bitene kadar kaliyordu: kiz Takipci/Agresif'te gorunmez dolasiyordu.
		const bool bHep = CVarHep && CVarHep->GetInt() != 0;
		const bool bModGorunur = HasAuthority() && !HayaletGecis.bHayalet && !bHayaletGizledi && !UOyunSonu::Aktif();
		if ((bHep || bModGorunur) && UOyunDurumu::OynanisKipindeMi() && IsHidden())
		{
			SetActorHiddenInGame(false);
			if (GetMesh()) { GetMesh()->SetVisibility(true); }
		}
	}

	// Gizleme (motorun bHidden'ı replike eder): yalnız sunucu. Çıkışta fade başında görünür yap, girişte fade bitince gizle.
	if (HasAuthority())
	{
		if (!HayaletGecis.bHayalet && bHayaletGizledi)
		{
			SetActorHiddenInGame(false);
			bHayaletGizledi = false;
		}
		else if (HayaletGecis.bHayalet && HayaletGorunurluk <= 0.0f)
		{
			if (!IsHidden())
			{
				SetActorHiddenInGame(true);
			}
			bHayaletGizledi = true;
		}
	}

	// Materyal (yerel): tam görünürken asıl materyal; solarken/belirirken dither (maskeli) materyal.
	if (HayaletGorunurluk >= 1.0f)
	{
		if (KizSoluklasmaMID)
		{
			// 11.12: bütün yuvaları asıllarına döndür (eskiden yalnız 0. yuva — kafa — değişiyordu,
			// gövde/kıyafet/saç hiç solmuyor, sonra kız bir anda kayboluyordu).
			for (int32 i = 0; i < KizOrijinalMatlar.Num() && i < Gorunum->GetNumMaterials(); ++i)
			{
				if (KizOrijinalMatlar[i])
				{
					Gorunum->SetMaterial(i, KizOrijinalMatlar[i]);
				}
			}
			KizOrijinalMatlar.Reset();
			KizSoluklasmaMID = nullptr;
		}
		return;
	}
	if (!KizSoluklasmaMID)
	{
		// Dokusuz (koyu silüet) solma materyali: her yuvaya aynı MID. Eski M_Kiz992_Fade eski Tripo
		// kızın dokusunu taşıyordu, şimdiki ZombieFemale mesh'inde yanlış görünüyordu.
		UMaterialInterface* Fade = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/KizMH/Ghost/M_Kiz_Fade_Genel.M_Kiz_Fade_Genel"));
		if (!Fade)
		{
			Fade = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/KizMH/Ghost/M_Kiz992_Fade.M_Kiz992_Fade"));
		}
		if (!Fade)
		{
			return;   // materyal yoksa eski (ani) davranış: gizleme sunucuda bHidden ile
		}
		KizOrijinalMat = Gorunum->GetMaterial(0);
		KizOrijinalMatlar.Reset();
		for (int32 i = 0; i < Gorunum->GetNumMaterials(); ++i)
		{
			KizOrijinalMatlar.Add(Gorunum->GetMaterial(i));
		}
		KizSoluklasmaMID = UMaterialInstanceDynamic::Create(Fade, this);
		for (int32 i = 0; i < Gorunum->GetNumMaterials(); ++i)
		{
			Gorunum->SetMaterial(i, KizSoluklasmaMID);
		}
	}
	KizSoluklasmaMID->SetScalarParameterValue(TEXT("Gorunurluk"), HayaletGorunurluk);
}

bool AMyCharacter::KizYuzuGorunuyorMu(AActor* HedefAktor) const
{
	const APawn* Hedef = Cast<APawn>(HedefAktor);
	// Soluyor ya da hayalet: kimseyi öldüremez.
	if (!Hedef || HayaletGorunurluk < 0.7f || !GetMesh())
	{
		return false;
	}
	// Dolapta saklanan oyuncu yakalanmaz (UMahzenDestek, 18.11).
	if (UMahzenDestek::SaklanmisMi(Hedef))
	{
		return false;
	}

	FVector KamKonum;
	float Fov = 90.0f;
	if (const UCameraComponent* Kam = Hedef->FindComponentByClass<UCameraComponent>())
	{
		KamKonum = Kam->GetComponentLocation();
		Fov = Kam->FieldOfView;
	}
	else
	{
		FRotator Bos;
		Hedef->GetActorEyesViewPoint(KamKonum, Bos);
	}
	const FRotator KamRot = Hedef->GetBaseAimRotation();

	const float Pay = FMath::Clamp(CVarOlumKadrajPayi.GetValueOnGameThread(), 0.1f, 1.0f);
	const float TanYatay = FMath::Tan(FMath::DegreesToRadians(Fov * 0.5f)) * Pay;
	const float TanDikey = TanYatay / (16.0f / 9.0f);

	// Baş + gövde (ayaklar aranmaz: ölüm mesafesinde boyu kadraja sığmaz).
	const FVector Kok = GetActorLocation();
	const float Yari = GetSimpleCollisionHalfHeight();
	FVector Bas = Kok + FVector(0, 0, Yari * 0.85f);
	if (GetMesh()->DoesSocketExist(TEXT("head")))
	{
		Bas = GetMesh()->GetSocketLocation(TEXT("head"));
	}
	const FVector Govde = Kok + FVector(0, 0, Yari * 0.45f);   // göğüs

	const FQuat Q = KamRot.Quaternion();
	// Dibimdeyse (≈2 m) kadraj/yüz koşulları gevşer: kız yana dönse ya da yalnız gövdesi görünse de yakalar.
	const bool bDibinde = FVector::Dist(Kok, Hedef->GetActorLocation()) < 200.0f;
	int32 Gorunen = 0;
	for (const FVector& Nokta : { Bas, Govde })
	{
		const FVector Y = Q.UnrotateVector(Nokta - KamKonum);   // X ileri, Y sağ, Z yukarı
		if (Y.X < 10.0f || FMath::Abs(Y.Y) > Y.X * TanYatay || FMath::Abs(Y.Z) > Y.X * TanDikey)
		{
			if (!bDibinde)
			{
				return false;
			}
		}
		else
		{
			++Gorunen;
		}
	}
	if (bDibinde)
	{
		return Gorunen > 0;
	}

	// Göz göze: kızın yüzü (mesh -90° döndürülmüş, aktör ileri yönü = yüz yönü) oyuncuya dönük olmalı.
	const FVector Bakis = (KamKonum - Bas).GetSafeNormal();
	return FVector::DotProduct(GetActorForwardVector(), Bakis) >= CVarOlumYuzEsigi.GetValueOnGameThread();
}

static TAutoConsoleVariable<float> CVarKizParlakYakin(TEXT("mahzen.KizParlakYakin"), 0.18f,
	TEXT("Kiz oyuncuya 100 cm yakinken elbise parlaklik carpani (patlayip bulut yapmasin)."));
static TAutoConsoleVariable<float> CVarKizParlakUzak(TEXT("mahzen.KizParlakUzak"), 0.7f,
	TEXT("Kiz 600 cm ve uzaktayken elbise parlaklik carpani."));

void AMyCharacter::KizParlaklikGuncelle()
{
	UWorld* Dunya = GetWorld();
	if (!Dunya || Dunya->GetNetMode() == NM_DedicatedServer || IsHidden() || JumpscareAktifMi())
	{
		return;
	}
	USkeletalMeshComponent* Gorunum = GetMesh();
	APawn* Oyuncu = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Gorunum || !Oyuncu)
	{
		return;
	}
	const float D = FVector::Dist(Oyuncu->GetActorLocation(), GetActorLocation());
	const float A = FMath::Clamp((D - 100.0f) / 500.0f, 0.0f, 1.0f);
	const float Carpan = FMath::Lerp(CVarKizParlakYakin.GetValueOnGameThread(), CVarKizParlakUzak.GetValueOnGameThread(), A);

	if (KizSoluklasmaMID)
	{
		KizSoluklasmaMID->SetScalarParameterValue(TEXT("KizParlaklikCarpani"), Carpan);
		return;
	}
	if (!KizParlakMID)
	{
		if (!Cast<UMaterialInstanceDynamic>(Gorunum->GetMaterial(0)))
		{
			KizParlakMID = Gorunum->CreateDynamicMaterialInstance(0);
		}
		else
		{
			KizParlakMID = Cast<UMaterialInstanceDynamic>(Gorunum->GetMaterial(0));
		}
	}
	if (KizParlakMID)
	{
		KizParlakMID->SetScalarParameterValue(TEXT("KizParlaklikCarpani"), Carpan);
	}
}

static TAutoConsoleVariable<int32> CVarAgresifHizKoru(TEXT("mahzen.AgresifHizKoru"), 1,
	TEXT("1: Agresif modda kiz hedefi gormese de yurume hizi en az TakipHizi kalir (devriye hizina dusmez)."));

void AMyCharacter::AgresifHizKoru()
{
	if (!HasAuthority() || CVarAgresifHizKoru.GetValueOnGameThread() <= 0 || JumpscareAktifMi())
	{
		return;
	}
	if (!KizModAdiOku(this).Equals(TEXT("Agresif"), ESearchCase::IgnoreCase))
	{
		return;
	}
	UCharacterMovementComponent* Hareket = GetCharacterMovement();
	if (!Hareket || Hareket->MovementMode != MOVE_Walking)
	{
		return;
	}
	float Takip = 0.0f;
	if (const FProperty* P = GetClass()->FindPropertyByName(TEXT("TakipHizi")))
	{
		if (const FDoubleProperty* D = CastField<FDoubleProperty>(P))
		{
			Takip = static_cast<float>(D->GetPropertyValue_InContainer(this));
		}
		else if (const FFloatProperty* F = CastField<FFloatProperty>(P))
		{
			Takip = F->GetPropertyValue_InContainer(this);
		}
	}
	if (Takip > 1.0f && Hareket->MaxWalkSpeed < Takip)
	{
		Hareket->MaxWalkSpeed = Takip;
	}
}
