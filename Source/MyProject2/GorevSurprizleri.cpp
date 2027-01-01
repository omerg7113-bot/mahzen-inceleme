#include "GorevSurprizleri.h"
#include "AktorEtiket.h"
#include "MahzenDemo.h"

#include "Components/LightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "GameFramework/Pawn.h"
#include "PhysicsEngine/BodySetup.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "AudioDevice.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Scene.h"
#include "Engine/PointLight.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "FenerPili.h"
#include "GorevSistemi.h"
#include "GuvenlikKameraAgi.h"
#include "MahzenAyar.h"
#include "MobilyaYoneticisi.h"
#include "OrumcekAktor.h"
#include "OyunDurumu.h"

// GEÇİCİ (25.11): 1 iken 11 odanın hepsinin sürprizi seçili (kullanıcı tek tek deneyecek). Yayında 0: oyun başına 3-4 rastgele oda.
static TAutoConsoleVariable<int32> CVarLavaboTest(TEXT("mahzen.LavaboTest"), 0, TEXT("Test: 1 = oyuncuyu lavaboya koyar, 3 sn sonra lavabo.ayna bayragini verir (sahne baslar)."));
static TAutoConsoleVariable<int32> CVarSurprizHepsi(TEXT("mahzen.SurprizHepsi"), 1,
	TEXT("1: tum odalarin surprizi acik (test), 0: oyun basina 3-4 rastgele oda."));

namespace
{
	struct FOdaTanimi { const TCHAR* Ad; const TCHAR* Bayrak; const TCHAR* Ek; };
	// Yatak odası bayrakla değil olayla (çekmece açılışı → `olay.orumcek`) tetiklenir; yine de seçime girer.
	const FOdaTanimi GOdalar[] = {
		{ TEXT("depo"), TEXT("depo.tamam"), TEXT("") },
		{ TEXT("cocuk"), TEXT("cocuk.muzik"), TEXT("") },
		{ TEXT("salon"), TEXT("salon.tamam"), TEXT("") },
		{ TEXT("kutuphane"), TEXT("kutuphane.silindir"), TEXT("") },   // 26.11: raf, kasa değil silindir kilidi çözülünce devrilir (oyuncu hâlâ odada)
		{ TEXT("ofis"), TEXT("ofis.tamam"), TEXT("") },
		{ TEXT("guvenlik"), TEXT("guvenlik.tamam"), TEXT("depo.tamam") },   // kameralar elektrik de gelince açılır
		{ TEXT("lavabo"), TEXT("lavabo.ayna"), TEXT("") },   // 26.11: sahne aynayi silince baslar (anahtarlari ceset uzatir)
		{ TEXT("mutfak"), TEXT("mutfak.tamam"), TEXT("") },
		{ TEXT("merdiven"), TEXT("merdiven.tamam"), TEXT("") },
		{ TEXT("tapinak"), TEXT("tapinak.tamam"), TEXT("") },
	};
	const TCHAR* GTumOdalar[] = { TEXT("depo"), TEXT("cocuk"), TEXT("salon"), TEXT("yatak"), TEXT("kutuphane"), TEXT("ofis"),
		TEXT("guvenlik"), TEXT("lavabo"), TEXT("mutfak"), TEXT("merdiven"), TEXT("tapinak") };

	double Simdi() { return FPlatformTime::Seconds(); }
}

bool UGorevSurprizleri::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* W = Cast<UWorld>(Outer);
	return W && W->IsGameWorld() && !MahzenDemoAktif();   // demo: görev sürprizleri yok
}

TStatId UGorevSurprizleri::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UGorevSurprizleri, STATGROUP_Tickables);
}

void UGorevSurprizleri::Sonra(float Sn, TFunction<void()> Is)
{
	Bekleyenler.Add({ Simdi() + Sn, MoveTemp(Is) });
}

// --------------------------------------------------------------------------------------------- ortak etkiler

void UGorevSurprizleri::Ses(const TCHAR* Yol, float Seviye, float Perde, bool bSiddetli, const FVector* Konum)
{
	static TAutoConsoleVariable<int32> CVarSesKapali(TEXT("mahzen.SurprizSesKapali"), 0, TEXT("Test: 1 = surpriz sesleri calmaz."));
	if (CVarSesKapali.GetValueOnGameThread() != 0) { return; }
	UWorld* W = GetWorld();
	USoundBase* B = W ? LoadObject<USoundBase>(nullptr, Yol) : nullptr;
	if (!B) { return; }
	float V = Seviye;
	if (bSiddetli)
	{
		if (const UMahzenKayit* K = UMahzenAyar::Kayit()) { V *= K->JumpscareSes; }   // ayarlardaki "jumpscare ses" kaydırıcısına uyar
	}
	if (Konum) { UGameplayStatics::PlaySoundAtLocation(W, B, *Konum, V, Perde); }
	else { UGameplayStatics::PlaySound2D(W, B, V, Perde); }
}

void UGorevSurprizleri::Sarsinti(float Siddet, float Sure)
{
	float Olcek = 1.f;
	if (const UMahzenKayit* K = UMahzenAyar::Kayit()) { Olcek = K->EkranSarsintisi; }   // ayarlardaki ekran sarsıntısı kaydırıcısı
	SarsintiSiddet = Siddet * Olcek;
	SarsintiSure = FMath::Max(0.1f, Sure);
	SarsintiKalan = Sure;
}

AActor* UGorevSurprizleri::EtiketAktoru(const FString& Onek) const
{
	UWorld* W = GetWorld();
	if (!W) { return nullptr; }
	for (TActorIterator<AActor> It(W); It; ++It)
	{
		if (MzEtiket(*It).StartsWith(Onek)) { return *It; }
	}
	return nullptr;
}

void UGorevSurprizleri::Karartma(float Sure)
{
	UWorld* W = GetWorld();
	AGorevYoneticisi* Y = W ? AGorevYoneticisi::Bul(W) : nullptr;
	if (!W || !Y || !Y->ElektrikTamam() || Karartilanlar.Num() > 0) { return; }   // elektrik yoksa zaten karanlık
	Y->ElektrikKesintisi(Sure);   // kesinti sürerken diğer ışık sistemleri ışıkları geri açmasın
	for (TActorIterator<AActor> It(W); It; ++It)
	{
		if (!GorevElektrikIsigiMi(*It)) { continue; }
		TArray<UPointLightComponent*> Isiklar;
		It->GetComponents<UPointLightComponent>(Isiklar);
		for (UPointLightComponent* C : Isiklar)
		{
			if (C && C->Intensity > 0.f)
			{
				FIsik I; I.Isik = C; I.Hedef = C->Intensity;
				Karartilanlar.Add(I);
				C->SetIntensity(0.f);
			}
		}
	}
	KarartmaBitis = Simdi() + Sure;
}

// --------------------------------------------------------------------------------------------- odaya özel etkiler

static void OynatAnim(USkeletalMeshComponent* SK, const TCHAR* Yol, bool bDongu)
{
	if (!SK) { return; }
	if (UAnimSequence* A = LoadObject<UAnimSequence>(nullptr, Yol))
	{
		SK->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		SK->PlayAnimation(A, bDongu);
	}
}

// Ilk karesinde (nefessiz, kimildamayan) durur: ceset oyun boyunca TAMAMEN hareketsiz yatar.
static void DurAnim(USkeletalMeshComponent* SK, const TCHAR* Yol)
{
	if (!SK) { return; }
	if (UAnimSequence* A = LoadObject<UAnimSequence>(nullptr, Yol))
	{
		SK->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		SK->SetAnimation(A);
		SK->SetPosition(0.f, false);
		SK->Stop();
		SK->TickAnimation(0.f, false);
		SK->RefreshBoneTransforms();
	}
}

// Oyun baslar baslamaz iskeletli ceset hareketsiz yatis karesine alinir ve kuvete oturtulur; yoksa (eski statik ceset) hicbir sey yapmaz.
void UGorevSurprizleri::CesetIskeletHazirla()
{
	UWorld* W = GetWorld();
	if (!W || bCesetIskeletHazir) { return; }
	for (TActorIterator<AActor> It(W); It; ++It)
	{
		if (MzEtiket(*It) != TEXT("CesetIskelet")) { continue; }
		USkeletalMeshComponent* SK = It->FindComponentByClass<USkeletalMeshComponent>();
		if (!SK) { break; }
		DurAnim(SK, TEXT("/Game/CesetRig/CS_Idle.CS_Idle"));
		SK->SetCollisionEnabled(ECollisionEnabled::NoCollision);

		// Kuvete oturt: en yakin kuvet (old_bath*) bulunur; govde kemiklerinin en alt noktasi kuvet tabanina, govde kuvet icine alinir.
		AActor* Kuvet = nullptr; double EnYakin = 250.0;
		for (TActorIterator<AActor> Kt(W); Kt; ++Kt)
		{
			if (!MzEtiket(*Kt).StartsWith(TEXT("old_bath"))) { continue; }
			const double D = FVector::Dist2D(Kt->GetActorLocation(), It->GetActorLocation());
			if (D < EnYakin && FMath::Abs(Kt->GetActorLocation().Z - It->GetActorLocation().Z) < 120.0) { EnYakin = D; Kuvet = *Kt; }
		}
		{
			FRotator Rt = It->GetActorRotation(); Rt.Pitch = 0.f; Rt.Roll = 0.f;   // eski -90 pitch: klip (root -90) zaten yatirdigi icin cift donuyordu
			It->SetActorRotation(Rt);
			DurAnim(SK, TEXT("/Game/CesetRig/CS_Idle.CS_Idle"));
		}
		if (Kuvet)
		{
			FVector KM, KY; Kuvet->GetActorBounds(false, KM, KY);
			if (SK->GetBoneIndex(TEXT("head")) != INDEX_NONE && SK->GetBoneIndex(TEXT("pelvis")) != INDEX_NONE)
			{
				// Govdenin uzun ekseni kuvetin uzun eksenine gelsin (bas hangi yone yakinsa o uca)
				const FVector D = SK->GetBoneLocation(TEXT("head"), EBoneSpaces::WorldSpace) - SK->GetBoneLocation(TEXT("pelvis"), EBoneSpaces::WorldSpace);
				const float Ac = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
				const bool bY = KY.Y >= KY.X;
				const float A1 = bY ? 90.f : 0.f, A2 = bY ? -90.f : 180.f;
				const float Hedef = FMath::Abs(FMath::FindDeltaAngleDegrees(Ac, A1)) <= FMath::Abs(FMath::FindDeltaAngleDegrees(Ac, A2)) ? A1 : A2;
				It->AddActorWorldRotation(FRotator(0.f, FMath::FindDeltaAngleDegrees(Ac, Hedef), 0.f));
				SK->RefreshBoneTransforms();
			}
			const TCHAR* Kemikler[] = { TEXT("head"), TEXT("pelvis"), TEXT("spine2"), TEXT("hand.L"), TEXT("hand.R"), TEXT("skirt2"), TEXT("forearm.L"), TEXT("forearm.R") };
			double MinZ = TNumericLimits<double>::Max(); FVector Pelvis = FVector::ZeroVector; bool bVar = false;
			for (const TCHAR* Ad : Kemikler)
			{
				if (SK->GetBoneIndex(Ad) == INDEX_NONE) { continue; }
				const FVector Bk = SK->GetBoneLocation(Ad, EBoneSpaces::WorldSpace);
				MinZ = FMath::Min(MinZ, Bk.Z); bVar = true;
				if (FString(Ad) == TEXT("pelvis")) { Pelvis = Bk; }
			}
			if (bVar)
			{
				const double Kalinlik = 11.0 * FMath::Abs(It->GetActorScale3D().Z);   // bez ortulu govdenin yaricap kalinligi (yaklasik)
				FVector Yeni = It->GetActorLocation();
				Yeni.Z += (KM.Z - KY.Z + 7.0 + Kalinlik) - MinZ;   // kuvet tabanindan 7 cm yukari: gomulmez, havada kalmaz
				if (!Pelvis.IsZero() && (FMath::Abs(Pelvis.X - KM.X) > KY.X - 12.0 || FMath::Abs(Pelvis.Y - KM.Y) > KY.Y - 12.0))
				{
					Yeni.X += KM.X - Pelvis.X; Yeni.Y += KM.Y - Pelvis.Y;   // kuvet disina tasiyorsa ortaya al
				}
				UE_LOG(LogTemp, Log, TEXT("CESET: kuvete oturtuldu %s -> %s (kuvet=%s)"), *It->GetActorLocation().ToString(), *Yeni.ToString(), *MzEtiket(Kuvet));
				It->SetActorLocation(Yeni);
			}
		}
		else { UE_LOG(LogTemp, Warning, TEXT("CESET: yakinda kuvet (old_bath*) bulunamadi, konum oldugu gibi birakildi")); }
		break;
	}
	bCesetIskeletHazir = true;
}

static TAutoConsoleVariable<float> CVarCesetKararma(TEXT("mahzen.CesetKararma"), 0.96f,
	TEXT("Ceset jumpscare: ortamin karartma orani 0-1 (yalniz DUNYA kararir, silüet kararmaz; 1 = dunya tam siyah)."));
static TAutoConsoleVariable<float> CVarCesetYuzMesafe(TEXT("mahzen.CesetYuzMesafe"), 28.f,
	TEXT("Ceset jumpscare: yuz merkezi ile kamera arasindaki mesafe (cm). Kucuk = yuz daha buyuk/yakin."));
static TAutoConsoleVariable<float> CVarCesetSiluetDuz(TEXT("mahzen.CesetSiluetDuz"), 0.9f,
	TEXT("Ceset jumpscare: 1 = yuz duz silüet tonu, 0 = cesedin kendi golgelemesi (0-1)."));
static TAutoConsoleVariable<float> CVarCesetSiluetParlak(TEXT("mahzen.CesetSiluetParlak"), 0.16f,
	TEXT("Ceset jumpscare: silüetin duz parlakligi (0-1). Yuksek = silüet daha belirgin."));
static TAutoConsoleVariable<float> CVarCesetSiluetIsik(TEXT("mahzen.CesetSiluetIsik"), 0.f,
	TEXT("Ceset jumpscare: silüetin arkasindaki zayif kenar isiginin siddeti (cd). 0 = isik yok."));

void UGorevSurprizleri::LavaboSesAc()
{
	if (!bLavaboSessiz) { return; }
	bLavaboSessiz = false;
	if (UWorld* W = GetWorld())
	{
		FAudioDeviceHandle AD = W->GetAudioDevice();
		if (AD.IsValid()) { AD->SetTransientPrimaryVolume(1.f); }
	}
}

// Sahneden gelen HER seyi (ses, kamera, kontrol kilidi, fener, isik) eski haline dondurur. Sahne bitince ya da yarida kesilince cagrilir.
void UGorevSurprizleri::LavaboTemizle()
{
	LavaboSesAc();
	APawn* P = LavaboHedef.Get();
	APlayerController* PC = P ? Cast<APlayerController>(P->GetController()) : nullptr;
	if (bLavaboFadeAktif && PC && PC->PlayerCameraManager) { PC->PlayerCameraManager->StopCameraFade(); }
	bLavaboFadeAktif = false;
	if (PC && bLavaboHareketKilit) { PC->SetIgnoreMoveInput(false); }
	bLavaboHareketKilit = false;
	if (UCameraComponent* K = LavaboKamera.Get()) { K->SetRelativeLocation(KameraOrj); }
	LavaboKamera.Reset();
	if (PC && (UygulananDusme != 0.f || UygulananRoll != 0.f))
	{
		FRotator R = PC->GetControlRotation();
		R.Pitch -= UygulananDusme; R.Roll -= UygulananRoll;
		PC->SetControlRotation(R);
	}
	UygulananDusme = 0.f; UygulananRoll = 0.f; bDusuyor = false;
	if (P) { if (UFenerPili* FP = P->FindComponentByClass<UFenerPili>()) { FP->ZorlaFenerCarpanBitis = 0.0; FP->ZorlaTitremeBitis = 0.0; } }
	if (AActor* R = LavaboRimIsik.Get()) { R->Destroy(); }
	LavaboRimIsik.Reset();
	if (AActor* Cs = Ceset.Get()) { if (USkeletalMeshComponent* S2 = Cs->FindComponentByClass<USkeletalMeshComponent>()) { S2->SetRenderCustomDepth(false); } }
	if (UAudioComponent* A = LavaboNabiz.Get()) { A->Stop(); }
	LavaboNabiz.Reset();
}

void UGorevSurprizleri::LavaboTestBaslat()
{
	LavaboTemizle();
	bLavaboBitti = false;
	bLavaboZorla = true;
	LavaboBaslat();
}

void UGorevSurprizleri::LavaboBaslat()
{
	LavaboTemizle();
	AActor* C = nullptr;
	if (UWorld* W0 = GetWorld())
	{
		for (TActorIterator<AActor> It(W0); It; ++It) { if (MzEtiket(*It) == TEXT("CesetIskelet")) { C = *It; break; } }
	}
	bIskeletli = (C != nullptr);
	if (C) { Ceset = C; CesetTaban = C->GetActorTransform(); CesetBaslangic = -100.0; }
	else { CesetAtilimi(); C = Ceset.Get(); }   // iskeletli ceset yoksa eski statik ceset
	if (!C) { return; }
	if (!bCesetOrijinalVar) { CesetOrijinal = C->GetActorTransform(); bCesetOrijinalVar = true; }
	if (USceneComponent* KR = C->GetRootComponent()) { KR->SetMobility(EComponentMobility::Movable); }
	C->SetActorHiddenInGame(false);
	C->SetActorTransform(CesetOrijinal);   // tekrar denemede ilk halinden basla
	CesetTaban = CesetOrijinal;
	CesetBaslangic = -100.0;               // eski kisa atilim kapali; sahneyi LavaboTick yonetir
	if (bIskeletli) { DurAnim(C->FindComponentByClass<USkeletalMeshComponent>(), TEXT("/Game/CesetRig/CS_Idle.CS_Idle")); }
	LavaboAnimAsama = 0;
	// Kuvet perdesi (retro_patterned_curtain): cesedi gizliyor, silüet belirirken cekilir.
	if (!bPerdeVar)
	{
		if (UWorld* W0 = GetWorld())
		{
			for (TActorIterator<AStaticMeshActor> It(W0); It; ++It)
			{
				if (MzEtiket(*It) == TEXT("retro_patterned_curtain") && It->GetActorLocation().Z < 500.0)
				{
					KuvetPerdesi = *It; PerdeOrijinal = It->GetActorTransform();
					It->GetActorBounds(false, PerdeMerkez, PerdeYari);
					bPerdeVar = true;
					break;
				}
			}
		}
	}
	if (AActor* PR = KuvetPerdesi.Get()) { PR->SetActorTransform(PerdeOrijinal); }
	bLavabo = true; LavaboT0 = Simdi();
	LavaboFaz = 0; LavaboHedef.Reset();
	bLavaboDusme = false; bLavaboAnahtar = false; bLavaboSolma = false;
	bLavaboVurus = false; bLavaboKarardi = false; bLavaboAcildi = false; bLavaboYerlesti = false;
	// Gorev adimi geldi: kapi SAK diye muhurlenir. Ceset hic kipirdamaz; oyuncu kafasini kuvete cevirince LavaboTick sahneyi baslatir.
	const FVector KapiSesK = CesetTaban.GetLocation();
	Ses(TEXT("/Game/Audio/Uretilen/Kapi_Vurma_1.Kapi_Vurma_1"), 1.0f, 0.8f, false, &KapiSesK);
	Ses(TEXT("/Game/Audio/Jumpscare/JS_Hit.JS_Hit"), 0.5f, 0.8f, true, &KapiSesK);
}

void UGorevSurprizleri::LavaboTick(double T, float /*Dt*/)
{
	UWorld* W = GetWorld();
	AActor* C = Ceset.Get();
	if (!W || !C) { LavaboTemizle(); bLavabo = false; return; }
	AGorevYoneticisi* Y = AGorevYoneticisi::Bul(W);
	const FVector Taban = CesetTaban.GetLocation();
	const bool bFoto = UMahzenAyar::FotosensitiviteMi();

	// Faz 2 (jumpscare bitti): yalniz oduluyle ilgili mevcut mantik: biri alinca diger anahtar kaybolur (bayrak geri alinir).
	if (LavaboFaz == 2)
	{
		if (Y && Y->BayrakVar(TEXT("lavabo.tamam")))
		{
			if (Y->HasAuthority()) { Y->BayrakAl(TEXT("lavabo.anahtarlar")); }
			bLavabo = false;
		}
		return;
	}

	// Faz 0: hedef oyuncu = Lavabo odasinda, kafasini kuvete cevirmis en yakin oyuncu. Kimse yoksa ceset hicbir sey yapmaz, bekler.
	if (LavaboFaz == 0)
	{
		const FBox Oda(FVector(2040.0, 580.0, 345.0), FVector(2560.0, 1000.0, 620.0));
		APawn* En = nullptr; double EnYakin = TNumericLimits<double>::Max();
		for (FConstPlayerControllerIterator It = W->GetPlayerControllerIterator(); It; ++It)
		{
			APawn* Pw = It->IsValid() ? It->Get()->GetPawn() : nullptr;
			if (!Pw) { continue; }
			if (!bLavaboZorla)
			{
				if (!Oda.IsInside(Pw->GetActorLocation())) { continue; }
				FVector GK = Pw->GetPawnViewLocation(); FRotator GR = Pw->GetBaseAimRotation();
				if (APlayerController* Pc = Cast<APlayerController>(Pw->GetController())) { if (Pc->IsLocalController()) { Pc->GetPlayerViewPoint(GK, GR); } }
				const FVector Hdf = Taban + FVector(0.0, 0.0, 30.0);
				const FVector Fk = Hdf - GK;
				if (FVector::DotProduct(GR.Vector(), Fk.GetSafeNormal()) < FMath::Cos(FMath::DegreesToRadians(28.0))) { continue; }
				FCollisionQueryParams Q(SCENE_QUERY_STAT(LavaboGorus), false);
				Q.AddIgnoredActor(Pw); Q.AddIgnoredActor(C);
				if (AActor* PR = KuvetPerdesi.Get()) { Q.AddIgnoredActor(PR); }
				FHitResult H;
				if (W->LineTraceSingleByChannel(H, GK, Hdf, ECC_Visibility, Q) && H.Distance < Fk.Size() - 130.0) { continue; }
			}
			const double D = FVector::DistSquared(Pw->GetActorLocation(), Taban);
			if (D < EnYakin) { EnYakin = D; En = Pw; }
		}
		if (!En) { return; }
		LavaboHedef = En;
		LavaboFaz = 1; LavaboT0 = T;
		bLavaboZorla = false;
		bLavaboBitti = true;   // tek seferlik
	}

	APawn* P = LavaboHedef.Get();
	APlayerController* PC = P ? Cast<APlayerController>(P->GetController()) : nullptr;
	const bool bYerel = PC && PC->IsLocalController() && PC->PlayerCameraManager;
	const double t = T - LavaboT0;
	USkeletalMeshComponent* SK = bIskeletli ? C->FindComponentByClass<USkeletalMeshComponent>() : nullptr;
	UFenerPili* Fener = (bYerel && P) ? P->FindComponentByClass<UFenerPili>() : nullptr;
	const float Kararma = FMath::Clamp(CVarCesetKararma.GetValueOnGameThread(), 0.f, 1.f);

	FVector GozK = P ? P->GetPawnViewLocation() : Taban; FRotator GozR = P ? P->GetBaseAimRotation() : FRotator::ZeroRotator;
	if (bYerel) { PC->GetPlayerViewPoint(GozK, GozR); }
	const FVector KamIleri = GozR.Vector();

	// ---- Cizelge (cok kisa): 0-0.45 sn kuvetten ucarak gelir, 0.45 sn VURUS (yuz kameraya oturur, dunya kapkara), 1.25 sn KES.
	const double TVurus = 0.45, TKes = 1.25, TBitis = 1.75;

	// 0.00: ani sessizlik (yalniz hedef makinede), fener titrer; ceset kuvetten firlar.
	if (bYerel && !bLavaboSessiz && !bLavaboKarardi)
	{
		bLavaboKarardi = true;
		FAudioDeviceHandle AD = W->GetAudioDevice();
		if (AD.IsValid()) { AD->SetTransientPrimaryVolume(0.f); bLavaboSessiz = true; }
		if (SK) { SK->SetRenderCustomDepth(true); SK->SetCustomDepthStencilValue(1); }   // silüet/yuz maskesi: dunya kararinca yalniz ceset kalir
		if (Fener && !bFoto) { Fener->ZorlaTitremeBitis = FPlatformTime::Seconds() + 0.4; }
	}
	if (Fener && t >= (bFoto ? 0.0 : 0.3))
	{
		Fener->ZorlaFenerCarpan = 0.f;   // fener soner (sahne bitince Temizle / sure dolunca kendiliginden geri gelir)
		Fener->ZorlaFenerCarpanBitis = FPlatformTime::Seconds() + 0.3;
	}

	// Perde ceset firlarken hizla cekilir.
	if (AActor* PR = KuvetPerdesi.Get())
	{
		const float U = FMath::SmoothStep(0.f, 1.f, static_cast<float>(t / 0.2));
		const FVector AxX = PerdeOrijinal.GetRotation().GetAxisX(), AxY = PerdeOrijinal.GetRotation().GetAxisY();
		const bool bXDunyaY = FMath::Abs(AxX.Y) > FMath::Abs(AxY.Y);
		const float S = FMath::Lerp(1.f, 0.1f, U);
		FVector Olc = PerdeOrijinal.GetScale3D();
		if (bXDunyaY) { Olc.X *= S; } else { Olc.Y *= S; }
		const FVector R0 = PerdeMerkez - PerdeOrijinal.GetLocation();
		const double YMax = PerdeMerkez.Y + PerdeYari.Y;
		const double YeniYari = PerdeYari.Y * S;
		FVector YeniK = PerdeOrijinal.GetLocation();
		YeniK.Y = (YMax - YeniYari) - R0.Y * S;
		PR->SetActorScale3D(Olc);
		PR->SetActorLocation(YeniK);
	}

	// 0.45 sn VURUS: ses geri gelir, sert vurus + cigilik + bas, siddetli sarsinti.
	if (t >= TVurus && !bLavaboVurus)
	{
		bLavaboVurus = true;
		LavaboSesAc();
		const FVector Kn = C->GetActorLocation();
		if (bYerel)
		{
			Ses(TEXT("/Game/Audio/Jumpscare/JS_VurusG.JS_VurusG"), 1.0f, 1.0f, true);
			Sonra(0.04f, [this]() { Ses(TEXT("/Game/Audio/Jumpscare/JS_CigG_1.JS_CigG_1"), 1.0f, 1.0f, true); });
			Sonra(0.1f, [this]() { Ses(TEXT("/Game/Audio/Jumpscare/JS_Sub.JS_Sub"), 1.0f, 1.0f, true); });
			Sarsinti(bFoto ? 0.8f : 2.8f, 0.55f);
		}
		else { Ses(TEXT("/Game/Audio/Jumpscare/JS_VurusG.JS_VurusG"), 0.8f, 1.0f, true, &Kn); }
	}

	// Dunya kararmasi (yalniz VURUS ile KES arasinda): stencil maskeli ceset kalir, geri kalan her sey kapkara.
	if (bYerel && t >= TVurus && t < TBitis && !bLavaboDusme)
	{
		if (!LavaboPPMat)
		{
			if (UMaterialInterface* PM = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Mahzen/Materials/M_PP_CesetSiluet.M_PP_CesetSiluet"))) { LavaboPPMat = UMaterialInstanceDynamic::Create(PM, this); }
		}
		if (LavaboPPMat)
		{
			LavaboPPMat->SetScalarParameterValue(TEXT("Karart"), FMath::Clamp(1.f - Kararma, 0.f, 1.f));
			LavaboPPMat->SetScalarParameterValue(TEXT("Ton"), CVarCesetSiluetParlak.GetValueOnGameThread());
			LavaboPPMat->SetScalarParameterValue(TEXT("Duz"), CVarCesetSiluetDuz.GetValueOnGameThread());
			FPostProcessSettings V;
			V.WeightedBlendables.Array.Add(FWeightedBlendable(1.f, LavaboPPMat));
			PC->PlayerCameraManager->AddCachedPPBlend(V, 1.f);
		}
	}

	// 1.25 sn KES: ani karartma + kulak cinlamasi. 1.75 sn: ceset kaybolur, ekran acilir, anahtarlar (mevcut bayrak) belirir.
	if (t >= TKes && !bLavaboDusme)
	{
		bLavaboDusme = true;   // "kesildi"
		if (bYerel)
		{
			PC->PlayerCameraManager->StartCameraFade(0.f, 1.f, 0.04f, FLinearColor::Black, false, true);
			bLavaboFadeAktif = true;
			Ses(TEXT("/Game/Audio/Jumpscare/JS_Cinlama.JS_Cinlama"), 0.7f, 1.0f, true);
		}
	}
	if (t >= TBitis && !bLavaboAcildi)
	{
		bLavaboAcildi = true;
		C->SetActorHiddenInGame(true);
		C->SetActorTransform(CesetOrijinal);
		if (AActor* R = LavaboRimIsik.Get()) { R->Destroy(); }
		LavaboRimIsik.Reset();
		if (bYerel) { PC->PlayerCameraManager->StartCameraFade(1.f, 0.f, 0.9f, FLinearColor::Black, false, false); bLavaboFadeAktif = false; }
		LavaboTemizle();   // ses/stencil/fener/kamera eski hale; hareket hic kilitlenmemisti
		LavaboFaz = 2;
		bLavaboAnahtar = true;
		if (Y && Y->HasAuthority()) { Y->BayrakVer(TEXT("lavabo.anahtarlar")); }
		return;
	}
	if (bLavaboAcildi) { return; }

	// ---- Ceset: kuvetten ucarak yuzu TAM ortada kameraya oturur.
	if (SK)
	{
		const FVector Olc3 = CesetOrijinal.GetScale3D();
		C->SetActorScale3D(Olc3);
		if (LavaboAnimAsama < 2) { OynatAnim(SK, TEXT("/Game/CesetRig/CS_Saldir.CS_Saldir"), true); LavaboAnimAsama = 2; }   // ani doğrulma: kollar one
		const float Ham = FMath::Pow(FMath::Clamp(static_cast<float>(t / TVurus), 0.f, 1.f), 2.2f);   // son anda hizlanir (ucus)
		const float Olcek100 = 100.f * static_cast<float>(FMath::Abs(Olc3.Z));

		// Yuz merkezi: bas kemigi + yukari 10 cm (bas kuresinin merkezi) + one 14 cm (yuz yuzeyi). Yon, kollarin uzandigi tarafi 'on' sayar.
		auto YuzBul = [&](FVector& Yuz, FVector& Ileri, FVector& Yukari) -> bool
		{
			if (SK->GetBoneIndex(TEXT("head")) == INDEX_NONE || SK->GetBoneIndex(TEXT("neck")) == INDEX_NONE) { return false; }
			const FVector H = SK->GetBoneLocation(TEXT("head"), EBoneSpaces::WorldSpace);
			const FVector N = SK->GetBoneLocation(TEXT("neck"), EBoneSpaces::WorldSpace);
			Yukari = (H - N).GetSafeNormal();
			FVector Onu = FVector::ZeroVector;
			if (SK->GetBoneIndex(TEXT("hand.L")) != INDEX_NONE && SK->GetBoneIndex(TEXT("hand.R")) != INDEX_NONE && SK->GetBoneIndex(TEXT("clavicle.L")) != INDEX_NONE)
			{
				const FVector El = (SK->GetBoneLocation(TEXT("hand.L"), EBoneSpaces::WorldSpace) + SK->GetBoneLocation(TEXT("hand.R"), EBoneSpaces::WorldSpace)) * 0.5f;
				const FVector Omuz = (SK->GetBoneLocation(TEXT("clavicle.L"), EBoneSpaces::WorldSpace) + SK->GetBoneLocation(TEXT("clavicle.R"), EBoneSpaces::WorldSpace)) * 0.5f;
				Onu = El - Omuz;
				Onu -= Yukari * FVector::DotProduct(Onu, Yukari);
			}
			Ileri = Onu.GetSafeNormal();
			if (Ileri.IsNearlyZero()) { return false; }
			Yuz = H + Yukari * (0.10f * Olcek100) + Ileri * (0.14f * Olcek100);
			return true;
		};

		FVector Yuz, Ileri, Yukari;
		FVector Hedef = GozK + KamIleri * CVarCesetYuzMesafe.GetValueOnGameThread();
		if (t >= TVurus && t < TKes)
		{
			// Yuz kameraya oturdu: cok kucuk titreme (referans videodaki gibi), yuz merkezi tam bakis ekseninde.
			const float G = (bFoto ? 0.4f : 1.f);
			Hedef += (FVector::CrossProduct(KamIleri, FVector::UpVector).GetSafeNormal() * FMath::Sin(static_cast<float>(t) * 70.f) * 0.9f + FVector(0, 0, FMath::Cos(static_cast<float>(t) * 61.f) * 0.7f)) * G;
		}
		if (YuzBul(Yuz, Ileri, Yukari))
		{
			// yuzun baktigi yonu kameraya cevir (yalniz yaw), sonra konumu yuz merkezi hedefe denk gelecek sekilde kaydir
			const float DeltaYaw = FMath::FindDeltaAngleDegrees(FMath::RadiansToDegrees(FMath::Atan2(Ileri.Y, Ileri.X)), FMath::RadiansToDegrees(FMath::Atan2(-KamIleri.Y, -KamIleri.X)));
			C->AddActorWorldRotation(FRotator(0.f, DeltaYaw * FMath::Clamp(Ham * 2.f, 0.f, 1.f), 0.f));
			YuzBul(Yuz, Ileri, Yukari);
			const FVector Aligned = C->GetActorLocation() + (Hedef - Yuz);
			C->SetActorLocation(FMath::Lerp(Taban, Aligned, FMath::Clamp(Ham, 0.f, 1.f)));
		}
		else
		{
			// kemik/yon bulunamazsa eski yontem: bas kemigi kameranin onune
			FVector Bas = SK->GetBoneLocation(TEXT("head"), EBoneSpaces::WorldSpace);
			if (Bas.IsNearlyZero()) { Bas = C->GetActorLocation() + FVector(0.0, 0.0, 165.0 * Olc3.Z); }
			C->SetActorLocation(FMath::Lerp(Taban, C->GetActorLocation() + (Hedef - Bas), FMath::Clamp(Ham, 0.f, 1.f)));
			C->SetActorRotation(FRotator(0.f, GozR.Yaw + 180.f, 0.f));
		}
	}
	else
	{
		// Eski statik ceset (yedek): kameraya dogru ucar.
		C->SetActorLocation(FMath::Lerp(Taban, GozK + KamIleri * 40.f - FVector(0.f, 0.f, 40.f), FMath::Clamp(static_cast<float>(t / TVurus), 0.f, 1.f)));
	}
}

void UGorevSurprizleri::CesetAtilimi()
{
	AActor* A = nullptr;
	if (UWorld* W = GetWorld())
	{
		for (TActorIterator<AStaticMeshActor> It(W); It; ++It)
		{
			if (MzEtiket(*It).StartsWith(TEXT("low_poly_dead_body")) && It->GetActorLocation().Z < 500.0) { A = *It; break; }
		}
	}
	if (!A) { return; }
	Ceset = A;
	CesetTaban = A->GetActorTransform();
	CesetBaslangic = Simdi();
}

void UGorevSurprizleri::RafSifirla()
{
	bRafEgil = false;
	if (AActor* R = Raf.Get())
	{
		if (UStaticMeshComponent* SM = R->FindComponentByClass<UStaticMeshComponent>())
		{
			SM->SetSimulatePhysics(false);
			SM->OnComponentHit.RemoveDynamic(this, &UGorevSurprizleri::RafCarpti);
		}
		R->SetActorLocationAndRotation(RafBaslangic, RafTaban, false, nullptr, ETeleportType::ResetPhysics);
	}
}

void UGorevSurprizleri::RafDevir()
{
	// Kutuphanenin oyuncunun GORDUGU kitapligi (wooden_bookcases_with_books, bati duvari + kapi yani) GERCEK FIZIKLE devrilir:
	// tepesinden kapi yonune (+Y) itilir, kendi agirligiyla yere carpar, kapi onune yatar.
	UWorld* W = GetWorld();
	AActor* Kitaplik = nullptr;
	if (W)
	{
		for (TActorIterator<AStaticMeshActor> It(W); It; ++It)
		{
			if (MzEtiket(*It).StartsWith(TEXT("wooden_bookcases_with_books")) && It->GetActorLocation().Z < 500.0) { Kitaplik = *It; break; }
		}
	}
	UStaticMeshComponent* SM = Kitaplik ? Kitaplik->FindComponentByClass<UStaticMeshComponent>() : nullptr;
	if (!SM) { return; }
	if (Raf.Get() == Kitaplik) { RafSifirla(); }   // tekrar deneme: ozgun konumdan baslat
	else
	{
		Raf = Kitaplik;
		RafBaslangic = Kitaplik->GetActorLocation();
		RafTaban = Kitaplik->GetActorQuat();
	}
	SM->SetMobility(EComponentMobility::Movable);
	FVector O, E; Kitaplik->GetActorBounds(false, O, E);
	RafSon = FVector(O.X + E.X, O.Y, O.Z - E.Z);   // devrilme ekseni: on-alt kenar (+X, duvardan uzak taraf)
	bRafEgil = true;
	bRafCarpti = false;
	RafZamani = Simdi();
	Karartma(0.35f);
}

void UGorevSurprizleri::RafSerbest()
{
	// Raf yere yatti: fizige birak (ziplar, yerlesir), cogu esya da normal fizige gecer ve savrulur.
	bRafEgil = false;
	AActor* R = Raf.Get();
	UStaticMeshComponent* SM = R ? R->FindComponentByClass<UStaticMeshComponent>() : nullptr;
	if (!SM) { return; }
	SM->SetCollisionProfileName(TEXT("PhysicsActor"));
	SM->SetNotifyRigidBodyCollision(true);
	SM->OnComponentHit.AddUniqueDynamic(this, &UGorevSurprizleri::RafCarpti);
	SM->SetMassOverrideInKg(NAME_None, 220.f, true);
	SM->SetAngularDamping(0.6f);
	SM->SetLinearDamping(0.2f);
	SM->SetSimulatePhysics(true);
	SM->WakeAllRigidBodies();
	RafZamani = Simdi();
	if (!bRafCarpti) { RafCarpma(); }   // yere carpti: gurultu, sarsinti, kitap savrulmasi

	// Raftan 3 m icindeki KUCUK esyalar (en yakin 10 tanesi) normal fizige gecer ve savrulur; kasmamasi icin kisa sure sonra dondurulur.
	if (UWorld* W = GetWorld())
	{
		FVector RO, RE; R->GetActorBounds(false, RO, RE);
		const FBox Oda(FVector(790.0, 2620.0, 345.0), FVector(1570.0, 3190.0, 640.0));
		TArray<TPair<float, AStaticMeshActor*>> Adaylar;
		for (TActorIterator<AStaticMeshActor> It(W); It; ++It)
		{
			AStaticMeshActor* A = *It;
			if (A == R) { continue; }
			const FString Ad = MzEtiket(A);
			if (Ad.StartsWith(TEXT("Gorev")) || Ad.StartsWith(TEXT("Zemin")) || Ad.StartsWith(TEXT("Dk_Mahzen")) || Ad.StartsWith(TEXT("Surpriz"))
				|| Ad.StartsWith(TEXT("Kroki")) || Ad.StartsWith(TEXT("YolAc")) || Ad.Contains(TEXT("Duvar")) || Ad.Contains(TEXT("Cobweb"))) { continue; }
			UStaticMeshComponent* C = A->GetStaticMeshComponent();
			if (!C || !C->GetStaticMesh()) { continue; }
			FVector O, E; A->GetActorBounds(false, O, E);
			if (!Oda.IsInside(O) || E.GetMax() > 70.0 || E.GetMax() < 2.0) { continue; }
			const float D = static_cast<float>(FVector::Dist2D(O, RO));
			if (D > 300.f) { continue; }
			const UBodySetup* BS = C->GetStaticMesh()->GetBodySetup();
			if (!BS || BS->AggGeom.GetElementCount() == 0) { continue; }   // basit carpismasi yoksa fizige geciremeyiz
			Adaylar.Add(TPair<float, AStaticMeshActor*>(D, A));
		}
		Adaylar.Sort([](const TPair<float, AStaticMeshActor*>& X, const TPair<float, AStaticMeshActor*>& Y) { return X.Key < Y.Key; });
		TArray<TWeakObjectPtr<UStaticMeshComponent>> Donacak;
		for (int32 i = 0; i < FMath::Min(10, Adaylar.Num()); ++i)
		{
			AStaticMeshActor* A = Adaylar[i].Value;
			UStaticMeshComponent* C = A->GetStaticMeshComponent();
			FVector O, E; A->GetActorBounds(false, O, E);
			C->SetMobility(EComponentMobility::Movable);
			C->SetCollisionProfileName(TEXT("PhysicsActor"));
			C->SetSimulatePhysics(true);
			C->WakeAllRigidBodies();
			FVector Yon = O - RO; Yon.Z = 0.0;
			if (Yon.SizeSquared() > 1.0)
			{
				Yon.Normalize();
				C->AddImpulse(Yon * FMath::FRandRange(80.0, 220.0) + FVector(0.0, 0.0, FMath::FRandRange(40.0, 140.0)), NAME_None, true);
			}
			Donacak.Add(C);
		}
		Sonra(4.0f, [Donacak]() { for (const TWeakObjectPtr<UStaticMeshComponent>& C : Donacak) { if (UStaticMeshComponent* P = C.Get()) { P->SetSimulatePhysics(false); } } });
		UE_LOG(LogTemp, Log, TEXT("SURPRIZ kutuphane: %d esya fizige gecti"), Donacak.Num());
	}

	const TWeakObjectPtr<UStaticMeshComponent> Zayif = SM;
	Sonra(4.0f, [Zayif]() { if (UStaticMeshComponent* C = Zayif.Get()) { C->SetSimulatePhysics(false); } });   // yerlesince dondur
}

void UGorevSurprizleri::RafCarpti(UPrimitiveComponent* /*HitComp*/, AActor* Other, UPrimitiveComponent* /*OtherComp*/, FVector NormalImpulse, const FHitResult& /*Hit*/)
{
	if (Simdi() - RafZamani < 0.35) { return; }   // ilk anlardaki temas gurultusunu yoksay
	if (Other && Other->IsA<APawn>()) { return; }
	const float Siddet = NormalImpulse.Size();
	if (!bRafCarpti)
	{
		if (Siddet > 20000.f) { RafCarpma(); }
	}
	else if (Siddet > 12000.f && Simdi() - RafSonTok > 0.6)
	{
		RafSonTok = Simdi();
		const FVector K = Raf.IsValid() ? Raf->GetActorLocation() : FVector::ZeroVector;
		Ses(TEXT("/Game/Audio/SFX/impactMetal_medium_000.impactMetal_medium_000"), 0.9f, 0.6f, true, &K);
	}
}

void UGorevSurprizleri::RafCarpma()
{
	bRafCarpti = true;
	RafSonTok = Simdi();
	const FVector Carpma = Raf.IsValid() ? Raf->GetActorLocation() : FVector::ZeroVector;
	Ses(TEXT("/Game/ResidentHorrorV1/Audio/WavFiles/WAV_Impact_pitch.WAV_Impact_pitch"), 2.0f, 0.55f, true, &Carpma);
	Ses(TEXT("/Game/Audio/SFX/impactMetal_medium_000.impactMetal_medium_000"), 2.0f, 0.5f, true, &Carpma);
	Ses(TEXT("/Game/Audio/Jumpscare/JS_Hit.JS_Hit"), 1.2f, 0.7f, true);
	Ses(TEXT("/Game/ResidentHorrorV1/Audio/WavFiles/WAV_Machine_rumbling.WAV_Machine_rumbling"), 1.0f, 1.0f, true, &Carpma);
	Sarsinti(2.2f, 1.4f);
	RafDagit();
}

void UGorevSurprizleri::RafDagit()
{
	// Cakilma anindan kitaplar savrulur (fizikli kopyalar).
	UWorld* W = GetWorld();
	if (!W) { return; }
	TArray<UStaticMesh*> Kitaplar;
	for (TActorIterator<AStaticMeshActor> It(W); It; ++It)
	{
		if (MzEtiket(*It).Contains(TEXT("Kitaplar_et_01_book")) && It->GetActorLocation().Z < 500.0)
		{
			if (UStaticMesh* M = It->GetStaticMeshComponent()->GetStaticMesh()) { Kitaplar.AddUnique(M); }
		}
	}
	if (Kitaplar.Num() == 0) { return; }
	FVector Orta = RafBaslangic, Boy = FVector(60.0, 60.0, 60.0);
	if (AActor* R = Raf.Get()) { R->GetActorBounds(false, Orta, Boy); }
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	for (int32 i = 0; i < 8; ++i)
	{
		const FVector Konum = Orta + FVector(FMath::FRandRange(-Boy.X, Boy.X) * 0.6, FMath::FRandRange(-Boy.Y, Boy.Y) * 0.6, Boy.Z + FMath::FRandRange(20.0, 80.0));
		AStaticMeshActor* K = W->SpawnActor<AStaticMeshActor>(Konum, FRotator(FMath::FRandRange(0.0, 360.0), FMath::FRandRange(0.0, 360.0), FMath::FRandRange(0.0, 360.0)), P);
		if (!K) { continue; }
		UStaticMeshComponent* C = K->GetStaticMeshComponent();
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(Kitaplar[FMath::RandRange(0, Kitaplar.Num() - 1)]);
		C->SetCollisionProfileName(TEXT("PhysicsActor"));
		C->SetSimulatePhysics(true);
		C->SetMassOverrideInKg(NAME_None, 1.5f);
		C->AddImpulse(FVector(FMath::FRandRange(-260.0, 260.0), FMath::FRandRange(-260.0, 260.0), FMath::FRandRange(100.0, 320.0)), NAME_None, true);
		C->AddAngularImpulseInDegrees(FVector(FMath::FRandRange(-500.0, 500.0), FMath::FRandRange(-500.0, 500.0), FMath::FRandRange(-500.0, 500.0)), NAME_None, true);
#if WITH_EDITOR
		K->SetActorLabel(TEXT("Surpriz_UcanKitap"));
#endif
		K->SetLifeSpan(20.f);
	}
}

void UGorevSurprizleri::OrumcekFirlat()
{
	UWorld* W = GetWorld();
	AActor* Cekmece = EtiketAktoru(TEXT("fbx_drawer_01"));
	if (!W || !Cekmece) { return; }
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AOrumcekAktor* O = W->SpawnActor<AOrumcekAktor>(Cekmece->GetActorLocation() + FVector(0, 0, 12), FRotator(0.0, FMath::FRandRange(0.0, 360.0), 0.0), P))
	{
		O->HizCm = 85.f;   // çekmeceden fırlayıp hızla kaçar
		O->SetLifeSpan(14.f);
		O->SetActorScale3D(FVector(1.8f));   // biraz büyük: fark edilsin
	}
	const FVector K = Cekmece->GetActorLocation();
	Ses(TEXT("/Game/ResidentHorrorV1/Audio/WavFiles/WAV_Rifle_Whip01.WAV_Rifle_Whip01"), 0.9f, 1.4f, false, &K);
	Ses(TEXT("/Game/Audio/Jumpscare/JS_Tiz.JS_Tiz"), 0.45f, 1.0f, true);
	Sarsinti(0.6f, 0.4f);
}

void UGorevSurprizleri::MumlariSondur()
{
	UWorld* W = GetWorld();
	if (!W) { return; }
	TArray<TWeakObjectPtr<ULightComponent>> Mumlar;
	for (TActorIterator<AActor> It(W); It; ++It)
	{
		const FString Ad = MzEtiket(*It);
		if (!(Ad.Contains(TEXT("Kandelabr")) || Ad.Contains(TEXT("Mum")) || Ad.Contains(TEXT("Candle")))) { continue; }
		TArray<UPointLightComponent*> Isiklar;
		It->GetComponents<UPointLightComponent>(Isiklar);
		for (UPointLightComponent* C : Isiklar) { if (C && C->Intensity > 0.f) { Mumlar.Add(C); } }
	}
	for (int32 i = 0; i + 1 < Mumlar.Num(); ++i)   // sonuncu yanık kalır
	{
		const TWeakObjectPtr<ULightComponent> M = Mumlar[i];
		Sonra(0.5f + i * 0.45f, [M]() { if (ULightComponent* L = M.Get()) { L->SetIntensity(0.f); } });
	}
}

// --------------------------------------------------------------------------------------------- oda sahneleri

void UGorevSurprizleri::Calistir(const FString& Oda)
{
	UWorld* W = GetWorld();
	if (!W) { return; }
	UE_LOG(LogTemp, Log, TEXT("SURPRIZ: %s"), *Oda);
	const AGorevYoneticisi* Y = AGorevYoneticisi::Bul(W);

	if (Oda == TEXT("lavabo"))
	{
		if (!bLavaboBitti && !bLavabo) { LavaboBaslat(); }   // ceset jumpscare tek seferlik
	}
	else if (Oda == TEXT("cocuk"))
	{
		// Müzik kutusu tatlı melodiden bozuk, çarpık bir çığlığa kayar.
		Ses(TEXT("/Game/Audio/Uretilen/Ciglik_Kiz.Ciglik_Kiz"), 1.0f, 0.8f, true);
		Ses(TEXT("/Game/Audio/Jumpscare/JS_Cinlama.JS_Cinlama"), 0.8f, 1.0f, true);
		Sarsinti(1.0f, 0.7f);
		Karartma(0.5f);
	}
	else if (Oda == TEXT("kutuphane"))
	{
		// Önce gıcırtı, sonra raf devrilir: gümbürtü, toz sesi, çıkışlardan biri kapanır.
		Ses(TEXT("/Game/Audio/Uretilen/AnaMenu_Gicirti3.AnaMenu_Gicirti3"), 0.9f, 0.8f, false);
		Sonra(1.6f, [this]()
		{
			RafDevir();
			const FVector Dusus = RafBaslangic + FVector(0.0, 0.0, 100.0);
			Ses(TEXT("/Game/Audio/Uretilen/AnaMenu_Gicirti3.AnaMenu_Gicirti3"), 1.2f, 0.6f, true, &Dusus);   // devrilirken tahta catirdisi
		});
	}
	else if (Oda == TEXT("mutfak"))
	{
		// Yemek hazır, rahatladın: birkaç sn sonra dolap kapakları bir anda açılır, tabaklar yere düşer.
		Sonra(4.0f, [this]()
		{
			if (AGorevYoneticisi* G = AGorevYoneticisi::Bul(GetWorld()))
			{
				if (G->HasAuthority())
				{
					if (AMobilyaYoneticisi* M = AMobilyaYoneticisi::Bul(GetWorld())) { M->BolgedekiKapaklariAc(FBox(FVector(-130, 3370, 330), FVector(720, 4220, 640))); }
				}
			}
			Ses(TEXT("/Game/Audio/SFX/impactMetal_medium_000.impactMetal_medium_000"), 1.0f, 0.8f, true);
			Ses(TEXT("/Game/ResidentHorrorV1/Audio/WavFiles/WAV_BootleDrop.WAV_BootleDrop"), 0.9f, 1.0f, true);
			Ses(TEXT("/Game/ResidentHorrorV1/Audio/WavFiles/WAV_Box.WAV_Box"), 0.8f, 1.0f, true);
			Sarsinti(0.9f, 0.6f);
		});
	}
	else if (Oda == TEXT("guvenlik"))
	{
		// Ekranlar yanar; bir kamera parazitlenip yanıp söner, ardından kararır.
		Sonra(3.0f, [this]()
		{
			for (TActorIterator<AGuvenlikKameraAgi> It(GetWorld()); It; ++It) { It->SurprizBaslat(3.5f); }
			Ses(TEXT("/Game/Audio/Uretilen/AnaMenu_Gicirti1.AnaMenu_Gicirti1"), 0.8f, 1.2f, false);
			Ses(TEXT("/Game/ResidentHorrorV1/Audio/WavFiles/WAV_LightFlicker02.WAV_LightFlicker02"), 0.9f, 1.0f, false);
		});
	}
	else if (Oda == TEXT("depo"))
	{
		// Elektrik geliş sekansı bitince (≈7 sn) ışıklar bir an hepsi söner, uzaktan kapı sesi.
		Sonra(7.5f, [this]()
		{
			Karartma(1.3f);
				// Anomali: ayni anda elindeki fenerin isigi da bir an gider, sonra geri gelir.
				TArray<TWeakObjectPtr<UFenerPili>> Alinan;
				if (AGorevYoneticisi* G = AGorevYoneticisi::Bul(GetWorld()))
				{
					if (G->HasAuthority())
					{
						for (TActorIterator<APawn> Ps(GetWorld()); Ps; ++Ps)
						{
							if (UFenerPili* F = Ps->FindComponentByClass<UFenerPili>())
							{
								if (!F->bFenerCalindi) { F->FenerCal(); Alinan.Add(F); }
							}
						}
					}
				}
				Sonra(1.4f, [Alinan]() { for (const TWeakObjectPtr<UFenerPili>& F : Alinan) { if (UFenerPili* P = F.Get()) { P->FenerGeriVer(); } } });
			Ses(TEXT("/Game/ResidentHorrorV1/Audio/WavFiles/WAV_Machine_rumbling.WAV_Machine_rumbling"), 0.6f, 0.8f, false);
			Sonra(0.7f, [this]() { Ses(TEXT("/Game/ResidentHorrorV1/Audio/WavFiles/WAV_Closed_Door.WAV_Closed_Door"), 0.8f, 0.8f, false); });
			Sarsinti(0.35f, 0.5f);
		});
	}
	else if (Oda == TEXT("salon"))
	{
		// Plak çalarken tik tak ve melodi susar, ışıklar kısa söner, uzaktan çocuk kahkahası.
		Karartma(0.7f);
		Sonra(0.9f, [this]() { Ses(TEXT("/Game/Audio/Kiz/Kahkaha_2.Kahkaha_2"), 0.4f, 0.9f, true); });
	}
	else if (Oda == TEXT("ofis"))
	{
		// Telsizler belirirken parazit, nefes ve tek bir cızırtı.
		FVector K = FVector::ZeroVector;
		const AActor* T = EtiketAktoru(TEXT("Gorev_ofis.telsiz1"));
		const bool bK = T != nullptr;
		if (bK) { K = T->GetActorLocation(); }
		Ses(TEXT("/Game/ResidentHorrorV1/Audio/WavFiles/WAV_Breathy_winds.WAV_Breathy_winds"), 0.9f, 1.3f, false, bK ? &K : nullptr);
		Ses(TEXT("/Game/ResidentHorrorV1/Audio/WavFiles/WAV_LightFlicker02.WAV_LightFlicker02"), 0.8f, 0.7f, false, bK ? &K : nullptr);
		Sonra(2.2f, [this, K, bK]() { Ses(TEXT("/Game/Audio/Jumpscare/JS_Cinlama.JS_Cinlama"), 0.3f, 0.7f, true, bK ? &K : nullptr); });
		for (int32 i = 0; i < 3; ++i) { Sonra(0.4f + i * 0.5f, [this]() { Karartma(0.14f); }); }   // 26.11: yalniz ses vardi, simdi isiklar da titrer
	}
	else if (Oda == TEXT("merdiven"))
	{
		// Kapak açılırken alttan su damlası ve yaklaşan ayak sesleri; sonra kapak sertçe çarpar.
		for (int32 i = 0; i < 3; ++i) { Sonra(0.3f + i * 0.9f, [this]() { Ses(TEXT("/Game/Audio/Uretilen/AnaMenu_Damla.AnaMenu_Damla"), 0.8f, 0.9f, false); }); }
		for (int32 i = 0; i < 5; ++i) { Sonra(1.0f + i * 0.6f, [this, i]() { Ses(TEXT("/Game/Audio/SFX/footstep_wood_001.footstep_wood_001"), 0.25f + 0.15f * i, 0.8f, false); }); }
		Sonra(4.6f, [this]()
		{
			Ses(TEXT("/Game/Audio/Uretilen/Kapi_Vurma_2.Kapi_Vurma_2"), 1.0f, 0.8f, true);
				Karartma(0.35f);   // 26.11: kapak carpinca isiklar bir an soner
			Sarsinti(1.1f, 0.7f);
		});
	}
	else if (Oda == TEXT("tapinak"))
	{
		// Kasa açılırken mumlar tek tek söner, soluk gibi rüzgâr; yalnız biri yanık kalır.
		Ses(TEXT("/Game/ResidentHorrorV1/Audio/WavFiles/WAV_Breathy_winds.WAV_Breathy_winds"), 0.9f, 0.8f, false);
		MumlariSondur();
	}
	else if (Oda == TEXT("yatak"))
	{
		OrumcekFirlat();
	}
	(void)Y;
}

// --------------------------------------------------------------------------------------------- tarama / döngü

void UGorevSurprizleri::Secim(AGorevYoneticisi* Y)
{
	if (bSecildi || !Y->HasAuthority() || Y->TohumOku() == 0) { return; }
	bSecildi = true;
	TArray<FString> Liste;
	for (const TCHAR* O : GTumOdalar) { Liste.Add(O); }
	FRandomStream R(Y->TohumOku() ^ 0x51ab);
	for (int32 i = Liste.Num() - 1; i > 0; --i) { Liste.Swap(i, R.RandRange(0, i)); }
	const int32 N = CVarSurprizHepsi.GetValueOnGameThread() > 0 ? Liste.Num() : 3 + R.RandRange(0, 1);
	FString Secilen;
	for (int32 i = 0; i < N; ++i)
	{
		Y->BayrakVer(FName(*(FString(TEXT("surpriz.")) + Liste[i])));
		Secilen += Liste[i] + TEXT(" ");
	}
	UE_LOG(LogTemp, Log, TEXT("SURPRIZ secimi (%d): %s"), N, *Secilen);
}

void UGorevSurprizleri::Tarama(AGorevYoneticisi* Y)
{
	auto Calistirsin = [&](const FString& Oda)
	{
		if (Y->BayrakVar(FName(*(FString(TEXT("surpriz.")) + Oda)))) { Calistir(Oda); }
	};
	for (const FOdaTanimi& O : GOdalar)
	{
		const bool bVar = Y->BayrakVar(O.Bayrak) && (FCString::Strlen(O.Ek) == 0 || Y->BayrakVar(O.Ek));
		const FString Ad(O.Ad);
		if (!bIlkTarama) { if (bVar) { Tetiklendi.Add(Ad); } continue; }   // ilk bakışta çoktan verilmiş olanlar (geç katılan) tetiklemez
		if (bVar && !Tetiklendi.Contains(Ad)) { Tetiklendi.Add(Ad); Calistirsin(Ad); }
	}
	const bool bOrumcek = Y->BayrakVar(TEXT("olay.orumcek"));
	if (!bIlkTarama) { if (bOrumcek) { Tetiklendi.Add(TEXT("yatak")); } }
	else if (bOrumcek && !Tetiklendi.Contains(TEXT("yatak"))) { Tetiklendi.Add(TEXT("yatak")); Calistir(TEXT("yatak")); }
	bIlkTarama = true;
}

void UGorevSurprizleri::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld* W = GetWorld();
	if (!W || UOyunDurumu::Mod() != EOyunModu::Oynanis) { return; }
	AGorevYoneticisi* Y = AGorevYoneticisi::Bul(W);
	if (!Y) { return; }

	Secim(Y);
	Tarama(Y);

	// TEST: mahzen.LavaboTest 1 = oyuncuyu lavaboya koy (gorevi kendin yaparsin); 2 = ayrica 8 sn sonra gorev bayragini da ver (sahneyi dener).
	{
		const int32 LT = CVarLavaboTest.GetValueOnGameThread();
		if (LT == 0) { LavaboTestBas = -1.0; bLavaboKon1 = false; bLavaboKon2 = false; }
		else if (Y->HasAuthority())
		{
			APlayerController* PC0 = UGameplayStatics::GetPlayerController(W, 0);
			APawn* P0 = PC0 ? PC0->GetPawn() : nullptr;
			if (LavaboTestBas < 0.0) { if (P0) { LavaboTestBas = Simdi(); } }   // oyuncu olusunca saat baslar
			else if (LavaboTestBas > 0.0 && P0)
			{
				const double dt = Simdi() - LavaboTestBas;
				// Acilis/giris sekansi oyuncuyu yeniden konumlayabilir: 1 sn ve 5 sn'de iki kez yerlestir.
				if ((!bLavaboKon1 && dt > 1.0) || (!bLavaboKon2 && dt > 5.0))
				{
					if (!bLavaboKon1) { bLavaboKon1 = true; } else { bLavaboKon2 = true; }
					P0->SetActorLocation(FVector(2300.0, 700.0, 440.0));
					PC0->SetControlRotation(FRotator(-10.0, 42.0, 0.0));
				}
				if (LT >= 2 && dt > 8.0) { LavaboTestBas = 0.0; Y->BayrakVer(TEXT("lavabo.ayna")); }
			}
		}
	}

	const double T = Simdi();
	// TEST: mahzen.SurprizDongu <oda|hepsi> -> oyun basladiktan 4 sn sonra surprizi 20 sn'de bir oynatir; "hepsi" 11 odayi sirayla gezer,
	// her seferinde oyuncuyu o odaya isinlar ve ekrana oda adini yazar.
	{
		static TAutoConsoleVariable<FString> CVarDongu(TEXT("mahzen.SurprizDongu"), TEXT(""), TEXT("Test: surprizi surekli oynat (oda adi veya hepsi). Bos = kapali."));
		static double SonDongu = -1.0;
		static int32 DonguSira = 0;
		const FString Oda = CVarDongu.GetValueOnGameThread();
		if (Oda.IsEmpty()) { SonDongu = -1.0; DonguSira = 0; }
		else
		{
			if (SonDongu < 0.0) { SonDongu = T + 4.0; }
			else if (T >= SonDongu)
			{
				SonDongu = T + 20.0;
					FString Hedef = Oda;
					RafSifirla();
					if (Oda == TEXT("hepsi"))
					{
						// Isinlama yok: oyuncuya en yakin odanin surprizini oynat.
						Hedef = FString(GTumOdalar[0]);
						APlayerController* PC0 = UGameplayStatics::GetPlayerController(W, 0);
						APawn* P0 = PC0 ? PC0->GetPawn() : nullptr;
						double EnYakin = DBL_MAX;
						if (P0)
						{
							for (TActorIterator<AActor> It(W); It; ++It)
							{
								const FString Et = MzEtiket(*It);
								int32 Nokta = INDEX_NONE;
								if (!Et.StartsWith(TEXT("Gorev_")) || !Et.FindChar(TEXT('.'), Nokta)) { continue; }
								const double D = FVector::DistSquared(It->GetActorLocation(), P0->GetActorLocation());
								if (D < EnYakin) { EnYakin = D; Hedef = Et.Mid(6, Nokta - 6); }
							}
						}
					}
				if (GEngine) { GEngine->AddOnScreenDebugMessage(-1, 8.f, FColor::Yellow, FString::Printf(TEXT("SURPRIZ TESTI: %s"), *Hedef)); }
				Calistir(Hedef);
			}
		}
	}
	// Gecikmeli işler
	for (int32 i = Bekleyenler.Num() - 1; i >= 0; --i)
	{
		if (T >= Bekleyenler[i].Zaman)
		{
			TFunction<void()> Is = MoveTemp(Bekleyenler[i].Is);
			Bekleyenler.RemoveAt(i);
			if (Is) { Is(); }
		}
	}

	// Kamera sarsıntısı
	// Sarsinti kalici kaymasin diye girdiyi biriktirmek yerine "ofset" uygulanir: her karede yalniz ofsetin
	// degisimi eklenir, bitince kalan ofset geri alinir (eski AddPitchInput toplami kamerayi yukari suruklüyordu).
	static FVector2D UygulananSarsinti = FVector2D::ZeroVector;
	if (SarsintiKalan > 0.f || !UygulananSarsinti.IsNearlyZero(0.0001f))
	{
		SarsintiKalan = FMath::Max(0.f, SarsintiKalan - DeltaTime);
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(W, 0))
		{
			const float G = SarsintiSiddet * FMath::Clamp(SarsintiKalan / SarsintiSure, 0.f, 1.f) * 0.5f;   // derece
			const float t = static_cast<float>(T);
			const FVector2D Yeni = SarsintiKalan > 0.f ? FVector2D(FMath::Sin(t * 53.f) * G, FMath::Cos(t * 41.f) * G) : FVector2D::ZeroVector;
			FRotator R = PC->GetControlRotation();
			R.Pitch += Yeni.X - UygulananSarsinti.X;
			R.Yaw += Yeni.Y - UygulananSarsinti.Y;
			PC->SetControlRotation(R);
			UygulananSarsinti = Yeni;
		}
		else { UygulananSarsinti = FVector2D::ZeroVector; }
	}

	// Karartılan ışıkların geri gelişi (titreyerek)
	if (Karartilanlar.Num() > 0 && T >= KarartmaBitis)
	{
		const double t = T - KarartmaBitis;
		const float K = t < 0.6 ? (FMath::Frac(static_cast<float>(t) * 16.f) > 0.5f ? 1.f : 0.15f) : 1.f;
		for (const FIsik& I : Karartilanlar)
		{
			if (ULightComponent* L = I.Isik.Get()) { L->SetIntensity(I.Hedef * K); }
		}
		if (t >= 0.6) { Karartilanlar.Reset(); }
	}

	CesetIskeletHazirla();
	if (bLavabo) { LavaboTick(T, DeltaTime); }
	// Ceset: kısa süre doğrulup geri yatar
	if (AActor* C = Ceset.Get())
	{
		const double t = T - CesetBaslangic;
		if (t >= 0.0 && t < 2.0)
		{
			const float ph = static_cast<float>(t / 2.0);
			const float a = ph < 0.08f ? ph / 0.08f : (ph < 0.6f ? 1.f : 1.f - (ph - 0.6f) / 0.4f);   // ani doğrulur, tutar, yavaşça yatar
			const float Titrek = (ph > 0.08f && ph < 0.6f) ? FMath::Sin(static_cast<float>(t) * 40.f) * 2.5f : 0.f;
			const FQuat Q = CesetTaban.GetRotation() * FRotator(80.f * a, Titrek, 0.f).Quaternion();
			C->SetActorLocationAndRotation(CesetTaban.GetLocation() + FVector(0, 0, 45.f * a), Q);
		}
		else if (t >= 2.0 && t < 2.3)
		{
			C->SetActorTransform(CesetTaban);
			CesetBaslangic = -100.0;
		}
	}


	// Raf once hafifce titrer (gerginlik), sonra one (+X, duvardan uzaga) gercekci bicimde yere yatar; dusarken kapi (+Y) yonune hafifce doner.
	// Egilme-dusme betikli (fizik esigi takildigi icin), yere varinca fizige birakilir.
	if (bRafEgil)
	{
		if (AActor* R = Raf.Get())
		{
			const double t = T - RafZamani;
			const double Gerilim = 0.9, Dusus = 0.5;
			float Aci = 0.f, Yaw = 0.f;
			if (t < Gerilim)
			{
				const float O1 = static_cast<float>(t / Gerilim);
				Aci = 6.f * O1 * O1 + FMath::Sin(static_cast<float>(t) * 22.f) * 0.5f * (1.f - O1);
			}
			else
			{
				const float U = FMath::Clamp(static_cast<float>((t - Gerilim) / Dusus), 0.f, 1.f);
				Aci = 6.f + 82.f * U * U;   // yercekimi gibi hizlanir
				Yaw = 15.f * U;
			}
			const FQuat QE = FQuat(FVector::YAxisVector, FMath::DegreesToRadians(Aci));    // ust kisim +X'e
			const FQuat QY = FQuat(FVector::ZAxisVector, FMath::DegreesToRadians(Yaw));    // +X'ten +Y'ye (kapi tarafi)
			const FVector K1 = RafSon + QE.RotateVector(RafBaslangic - RafSon);
			const FVector K2 = RafSon + QY.RotateVector(K1 - RafSon);
			R->SetActorLocationAndRotation(K2, QY * QE * RafTaban);
			if (t >= Gerilim + Dusus) { RafSerbest(); }
		}
		else { bRafEgil = false; }
	}
}

// --------------------------------------------------------------------------------------------- konsol

static FAutoConsoleCommandWithWorldAndArgs GKomutSurpriz(TEXT("mahzen.surpriz"),
	TEXT("mahzen.surpriz <oda|liste>: odanin surprizini hemen oynatir (depo cocuk salon yatak kutuphane ofis guvenlik lavabo mutfak merdiven tapinak)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Arg, UWorld* W)
	{
		UGorevSurprizleri* S = W ? W->GetSubsystem<UGorevSurprizleri>() : nullptr;
		if (!S || Arg.Num() == 0) { return; }
		if (Arg[0] == TEXT("liste"))
		{
			if (const AGorevYoneticisi* Y = AGorevYoneticisi::Bul(W))
			{
				FString Ls;
				for (const TCHAR* O : GTumOdalar) { if (Y->BayrakVar(FName(*(FString(TEXT("surpriz.")) + O)))) { Ls += FString(O) + TEXT(" "); } }
				UE_LOG(LogTemp, Display, TEXT("Secili surprizler: %s"), *Ls);
			}
			return;
		}
		S->Calistir(Arg[0].ToLower());
	}));

#if !UE_BUILD_SHIPPING
// Ceset jumpscare testi: gorevi yapmadan, odada olma sarti aramadan en yakin oyuncuya saldirtir.
static FAutoConsoleCommandWithWorld GKomutCesetJumpscare(TEXT("mahzen.CesetJumpscare"),
	TEXT("Lavabo cesedinin jumpscare saldirisini hemen oynatir (yalniz gelistirme surumu)."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* W)
	{
		if (UGorevSurprizleri* S = W ? W->GetSubsystem<UGorevSurprizleri>() : nullptr) { S->LavaboTestBaslat(); }
	}));
#endif
