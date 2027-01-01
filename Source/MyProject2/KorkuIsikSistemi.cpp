#include "KorkuIsikSistemi.h"
#include "Components/LightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "MyCharacter.h"
#include "OyunDurumu.h"
#include "GorevSistemi.h"
#include "MahzenHarita.h"
#include "AudioFunctionLibrary.h"
#include "Sound/SoundBase.h"

/*
 * 25.12: KORIDOR KARARMASI. Kiz bir koridordan gecerken yanindaki isiklar yumusakca kirpisir, dibindekiler kararir;
 * uzaklasinca her isik biraz farkli gecikmeyle geri gelir. Butun koridorlar + merdivenler (iki kat) ve kizin bulundugu odanin dolgu isigi.
 * Goz sagligi sinirlari: parlaklik hicbir zaman taban degeri asmaz; carpanin degisim hizi sinirli (KIRP_HIZ), gurultu saniyede en cok ~2 kisilma yapar.
 * "Flaslari azalt" acikken hic kirpisma yok, yalniz yavas kararma.
 * Mesale ve kirmizi lambayi her karede ModAtmosferi yazar: onlar KorkuIsikCarpani() ile carpani kendileri uygular (GDisYazilan).
 */
namespace
{
	TAutoConsoleVariable<int32> CVarTitreme(TEXT("mahzen.isik.titreme"), 1, TEXT("1: kiz gecerken koridor isiklari kirpisir/kararir, 0: kapali."));
	TAutoConsoleVariable<float> CVarMenzil(TEXT("mahzen.isik.titreme.menzil"), 1200.f, TEXT("Kirpismanin basladigi kiz mesafesi (cm)."));
	TAutoConsoleVariable<float> CVarYakin(TEXT("mahzen.isik.titreme.yakin"), 550.f, TEXT("Isigin karardigi kiz mesafesi (cm)."));
	TAutoConsoleVariable<float> CVarSiddet(TEXT("mahzen.isik.titreme.siddet"), 1.f, TEXT("Etki carpani (0..1)."));

	TAutoConsoleVariable<int32> CVarMod(TEXT("mahzen.isik.titreme.mod"), 0, TEXT("Test: 0 oyunun modu, 1 Hayalet, 2 Takipci, 3 Agresif derinligi."));

	constexpr float KIRP_HIZ = 2.2f;      // carpan saniyede en cok bu kadar degisir (tam kisilma ~0,45 sn)
	constexpr float DONUS_HIZ = 0.45f;    // kiz uzaklasinca geri gelme hizi (~2 sn)
	constexpr float YAVAS_HIZ = 0.5f;     // "flaslari azalt" acikken

	struct FKorkuEk
	{
		float Kararma = 0.f;       // 0: normal, 1: tamamen sonuk
		float SonYakin = -100.f;   // kizin en son dibinden gectigi an
		int32 Bolge = INDEX_NONE;
		bool bKoridor = false;
		bool bDis = false;         // siddeti baska sistem yaziyor (mesale, kirmizi lamba)
		TWeakObjectPtr<AActor> Alev;
		FVector AlevOlcek = FVector::OneVector;
	};
	TMap<TWeakObjectPtr<const ULightComponent>, FKorkuEk> GKorkuEk;

	bool KoridorAdiMi(const FString& Ad)
	{
		return (Ad.Contains(TEXT("koridoru")) && !Ad.Contains(TEXT("dış koridoru"))) || Ad.Contains(TEXT("Merdiven"));
	}

	void AlevUygula(FKorkuEk& E)
	{
		if (AActor* A = E.Alev.Get()) { A->SetActorScale3D(E.AlevOlcek * FMath::Lerp(1.f, 0.3f, E.Kararma)); }
	}
}

// ===================== 31.12: ANOMALİ (yalnız yeni haritalar, yalnız yerel) =====================
// Kızdan bağımsız: lambalar uzaktan oyuncuya doğru birer birer söner, karanlıkta biri kırmızı yanar; ya da arkadan ses gelir.
namespace
{
	TAutoConsoleVariable<int32> CVarAnomali(TEXT("mahzen.Anomali"), 1, TEXT("1: yeni haritalarda arada anormal olay olur, 0: kapali."));
	TAutoConsoleVariable<float> CVarAnomaliEn(TEXT("mahzen.Anomali.EnAz"), 45.f, TEXT("Iki olay arasi en az saniye."));
	TAutoConsoleVariable<float> CVarAnomaliEk(TEXT("mahzen.Anomali.EnCok"), 95.f, TEXT("Iki olay arasi en cok saniye."));
	TAutoConsoleVariable<float> CVarKaranlik(TEXT("mahzen.KorkuKaranlik"), 0.7f, TEXT("Karakol: lambalarin bir kismi bu oranda kisik durur (0 kapali)."));

	struct FAnomali
	{
		TWeakObjectPtr<UWorld> Dunya;
		double Sonraki = 0.0;
		double Bitis = -1.0;       // karanlığın sonu
		double KirmiziBas = -1.0;
		bool bKirmizi = false;
		int32 SonTur = 0;
		TMap<TWeakObjectPtr<ULightComponent>, double> Sonme;   // lamba -> söneceği an
		TArray<TPair<double, FVector>> Tiklar;
		TWeakObjectPtr<ULightComponent> KirmiziLamba;
		FLinearColor EskiRenk = FLinearColor::White;
	};
	FAnomali GAnomali;
	int32 GAnomaliTest = 0;

	bool HaritaLambasiMi(const ULightComponent* C)
	{
		const AActor* A = C ? C->GetOwner() : nullptr;
		return A && A->ActorHasTag(TEXT("LanetEsik")) && A->ActorHasTag(TEXT("ElektrikDisi"));
	}

	/** Ay ve gök ışığı dışındaki harita lambaları. */
	bool YeniLambaMi(const ULightComponent* C)
	{
		if (!HaritaLambasiMi(C)) { return false; }
		const FLinearColor R = C->GetLightColor();
		return !(R.B > 0.95f && R.R < 0.45f);   // ay ve gök ışığına dokunma (floresan 0.66/0.90/0.86, dolgu 0.30/0.52/0.72)
	}

	void AnomaliSes(UWorld* W, const TCHAR* Yol, const FVector& Yer, float Seviye, float Perde = 1.f)
	{
		if (USoundBase* S = LoadObject<USoundBase>(nullptr, Yol, nullptr, LOAD_NoWarn | LOAD_Quiet)) { UGameplayStatics::PlaySoundAtLocation(W, S, Yer, Seviye, Perde); }
	}

	void KirmiziBirak()
	{
		if (ULightComponent* L = GAnomali.KirmiziLamba.Get()) { if (GAnomali.bKirmizi) { L->SetLightColor(GAnomali.EskiRenk); } }
		GAnomali.bKirmizi = false;
	}

	/** Lambanın anomali yüzünden kararma hedefi (0..1); karanlıkta kırmızı yanan lamba 0 döner. */
	float AnomaliHedef(ULightComponent* C, double T)
	{
		if (T >= GAnomali.Bitis) { return 0.f; }
		if (GAnomali.bKirmizi && GAnomali.KirmiziLamba.Get() == C) { return 0.f; }
		const double* S = GAnomali.Sonme.Find(C);
		return S && T >= *S ? 1.f : 0.f;
	}

	/** Hep loş duran lambalar: 5 m'lik kareye göre seçilir ki aynı lambanın parçaları birlikte kısılsın. */
	float LosPay(const FVector& P)
	{
		const uint32 H = HashCombine(GetTypeHash(FMath::FloorToInt(P.X / 500.0)), HashCombine(GetTypeHash(FMath::FloorToInt(P.Y / 500.0) * 7919), GetTypeHash(FMath::FloorToInt(P.Z / 300.0) * 104729)));
		return (H % 100u) < 45u ? 1.f : 0.f;
	}

	void AnomaliIsle(UWorld* W, const APlayerController* PC, const APawn* Oyuncu, const TArray<ULightComponent*>& Lambalar, bool bUygun)
	{
		const double T = W->GetTimeSeconds();
		auto Aralik = []() { const float A = FMath::Max(5.f, CVarAnomaliEn.GetValueOnGameThread()); return FMath::FRandRange(A, FMath::Max(A, CVarAnomaliEk.GetValueOnGameThread())); };
		if (GAnomali.Dunya.Get() != W) { GAnomali = FAnomali(); GAnomali.Dunya = W; GAnomali.Sonraki = T + FMath::FRandRange(25.f, 40.f); }

		FVector Goz; FRotator Bak;
		PC->GetPlayerViewPoint(Goz, Bak);
		if (T < GAnomali.Bitis)
		{
			for (int32 i = GAnomali.Tiklar.Num() - 1; i >= 0; --i)
			{
				if (T < GAnomali.Tiklar[i].Key) { continue; }
				AnomaliSes(W, TEXT("/Game/Audio/Harita/Mez_Salter.Mez_Salter"), GAnomali.Tiklar[i].Value, 0.9f, FMath::FRandRange(0.8f, 0.95f));
				GAnomali.Tiklar.RemoveAt(i);
			}
			if (!GAnomali.bKirmizi && GAnomali.KirmiziBas > 0.0 && T >= GAnomali.KirmiziBas)
			{
				GAnomali.KirmiziBas = -1.0;
				if (ULightComponent* L = GAnomali.KirmiziLamba.Get())
				{
					GAnomali.EskiRenk = L->GetLightColor();
					GAnomali.bKirmizi = true;
					L->SetLightColor(FLinearColor(1.f, 0.03f, 0.015f));
					UGameplayStatics::PlaySound2D(W, LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Uretilen/Halusinasyon_Ugultu.Halusinasyon_Ugultu"), nullptr, LOAD_NoWarn | LOAD_Quiet), 0.5f);
				}
			}
			return;
		}
		if (GAnomali.Bitis > 0.0)
		{
			KirmiziBirak();
			GAnomali.Bitis = -1.0;
			GAnomali.Sonme.Reset();
			GAnomali.Sonraki = T + Aralik();
		}

		int32 Tur = GAnomaliTest;
		GAnomaliTest = 0;
		if (Tur == 0)
		{
			if (CVarAnomali.GetValueOnGameThread() == 0 || T < GAnomali.Sonraki) { return; }
			if (!bUygun) { GAnomali.Sonraki = T + 5.0; return; }   // kız yakında: sahne onun
			Tur = GAnomali.SonTur == 1 ? FMath::RandRange(2, 3) : 1;
		}
		const FVector Ileri = FRotator(0.f, Bak.Yaw, 0.f).Vector();
		const FVector Arka = Oyuncu->GetActorLocation() - Ileri * 450.f;
		if (Tur == 1)
		{
			// Yakındaki bütün lambalar: önde uzaktan yakına, en son arkadakiler.
			TMap<int32, FVector> Adimlar;
			TArray<TPair<ULightComponent*, int32>> Secilen;
			int32 EnUzak = 0;
			for (ULightComponent* L : Lambalar)
			{
				const FVector F = L->GetComponentLocation() - Goz;
				const double D = F.Size2D();
				if (FMath::Abs(F.Z) > 260.0 || D > 2400.0) { continue; }
				const int32 Adim = (FVector::DotProduct(F.GetSafeNormal2D(), Ileri) > 0.2) ? FMath::FloorToInt(D / 300.0) + 1 : 0;
				Secilen.Emplace(L, Adim);
				if (L->IsVisible()) { Adimlar.FindOrAdd(Adim, L->GetComponentLocation()); EnUzak = FMath::Max(EnUzak, Adim); }
			}
			if (Adimlar.Num() >= 2)
			{
				Adimlar.KeySort([](int32 A, int32 B) { return A > B; });
				TMap<int32, double> An;
				double Z = T + 0.1;
				for (const TPair<int32, FVector>& A : Adimlar) { An.Add(A.Key, Z); GAnomali.Tiklar.Emplace(Z, A.Value); Z += 0.55; }
				GAnomali.Sonme.Reset();
				GAnomali.KirmiziLamba = nullptr;
				double EnIyi = 1.0e9;
				for (const TPair<ULightComponent*, int32>& S : Secilen)
				{
					const double* Zam = An.Find(S.Value);
					GAnomali.Sonme.Add(S.Key, Zam ? *Zam : T + 0.1);
					const double Fark = FMath::Abs(FVector::Dist2D(S.Key->GetComponentLocation(), Goz) - 800.0);
					if (S.Value > 0 && S.Key->IsA<USpotLightComponent>() && YeniLambaMi(S.Key) && S.Key->IsVisible() && Fark < EnIyi && !W->LineTraceTestByChannel(Goz, S.Key->GetComponentLocation() - FVector(0.0, 0.0, 60.0), ECC_Visibility, FCollisionQueryParams(NAME_None, false, Oyuncu))) { EnIyi = Fark; GAnomali.KirmiziLamba = S.Key; }
				}
				GAnomali.KirmiziBas = Z + 1.8;   // tam karanlık ve sessizlik
				GAnomali.Bitis = Z + 4.6;
				GAnomali.SonTur = 1;
				UE_LOG(LogTemp, Log, TEXT("Anomali: karanlik yuruyor, %d lamba %d adim, kirmizi %s"), Secilen.Num(), Adimlar.Num(), GAnomali.KirmiziLamba.IsValid() ? *GAnomali.KirmiziLamba->GetComponentLocation().ToCompactString() : TEXT("yok"));
				return;
			}
			Tur = 2;
		}
		if (Tur == 2)
		{
			AnomaliSes(W, TEXT("/Game/Audio/Harita/Oku_KosanAdim.Oku_KosanAdim"), Arka, 0.9f, 0.9f);
		}
		else
		{
			// Oyuncunun görmediği en yakın kapıya sert vuruş; yoksa ensede fısıltı.
			const AActor* Kapi = nullptr;
			double En = 1200.0;
			for (TActorIterator<AActor> It(W); It; ++It)
			{
				if (!It->GetClass()->GetName().StartsWith(TEXT("bp_kap"))) { continue; }
				const FVector F = It->GetActorLocation() - Goz;
				if (FMath::Abs(F.Z) < 260.0 && F.Size2D() < En && FVector::DotProduct(F.GetSafeNormal2D(), Ileri) < 0.4) { En = F.Size2D(); Kapi = *It; }
			}
			if (Kapi) { AnomaliSes(W, TEXT("/Game/Audio/Uretilen/Kapi_Vurma_2.Kapi_Vurma_2"), Kapi->GetActorLocation(), 1.f, 0.9f); }
			else { AnomaliSes(W, TEXT("/Game/Audio/Harita/Oku_Fisilti.Oku_Fisilti"), Oyuncu->GetActorLocation() - Ileri * 120.f, 0.9f); }
		}
		GAnomali.SonTur = Tur;
		GAnomali.Sonraki = T + Aralik();
		UE_LOG(LogTemp, Log, TEXT("Anomali: ses turu %d"), Tur);
	}
}

/** Karanlık sürerken fon sesi susar (OyunDestek). */
bool MahzenAnomaliSurer(const UWorld* W) { return GAnomali.Dunya.Get() == W && W && W->GetTimeSeconds() < GAnomali.Bitis; }

#if !UE_BUILD_SHIPPING
static FAutoConsoleCommand GAnomaliTestKomutu(TEXT("mahzen.AnomaliTest"), TEXT("1 karanlik yurur, 2 arkada adim, 3 kapiya vurus."),
	FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { GAnomaliTest = A.Num() ? FMath::Clamp(FCString::Atoi(*A[0]), 1, 3) : 1; }));
#endif

int32 GKorkuIsikMod = 2;   // 1 Hayalet, 2 Takipci, 3 Agresif (ModAtmosferi yazar)

/** Isigin su anki korku carpani (0..1). bDisYazar: cagiran sistem siddeti kendisi yaziyor, bu sistem yazmasin. */
float KorkuIsikCarpani(const ULightComponent* L, bool bDisYazar)
{
	FKorkuEk* E = L ? GKorkuEk.Find(TWeakObjectPtr<const ULightComponent>(L)) : nullptr;
	if (!E) { return 1.f; }
	if (bDisYazar) { E->bDis = true; }
	return 1.f - E->Kararma;
}

bool UKorkuIsikSistemi::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* W = Cast<UWorld>(Outer);
	return W && W->IsGameWorld() && W->GetNetMode() != NM_DedicatedServer;
}

TStatId UKorkuIsikSistemi::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UKorkuIsikSistemi, STATGROUP_Tickables);
}

void UKorkuIsikSistemi::Topla()
{
	UWorld* W = GetWorld();
	UMahzenHaritaAltSistemi* H = W ? W->GetSubsystem<UMahzenHaritaAltSistemi>() : nullptr;
	if (!H || !H->Hazir()) { return; }
	for (auto It = GKorkuEk.CreateIterator(); It; ++It) { if (!It.Key().IsValid()) { It.RemoveCurrent(); } }
	Isiklar.RemoveAll([](const FIsik& I) { return !I.Bilesen.IsValid(); });

	TArray<AActor*> Alevler;
	TArray<ULightComponent*> Yeniler;
	for (TActorIterator<AActor> It(W); It; ++It)
	{
		AActor* A = *It;
		if (A->GetClass()->GetName().StartsWith(TEXT("BP_Flame"))) { Alevler.Add(A); continue; }
		if (A->IsA<APawn>() || A->GetAttachParentActor() || A->ActorHasTag(TEXT("FenerObjesi"))) { continue; }
		TArray<ULightComponent*> L;
		A->GetComponents<ULightComponent>(L);
		for (ULightComponent* C : L)
		{
			if (!C || C->Mobility == EComponentMobility::Static || C->IsA<UDirectionalLightComponent>()) { continue; }
			if (Isiklar.ContainsByPredicate([C](const FIsik& I) { return I.Bilesen.Get() == C; })) { continue; }
			const FVector P = C->GetComponentLocation();
			int32 B = H->BolgeNo(P - FVector(0.f, 0.f, 150.f));
			if (B == INDEX_NONE) { B = H->BolgeNo(P); }
			if (B == INDEX_NONE && !HaritaLambasiMi(C)) { continue; }
			const bool bKor = KoridorAdiMi(H->BolgeAdi(B));
			if (!bKor && !A->ActorHasTag(TEXT("DolguIsigi")) && !HaritaLambasiMi(C)) { continue; }   // 31.12: yeni haritalarda oda lambalari da
			FIsik I;
			I.Bilesen = C;
			I.Taban = C->Intensity;
			I.Faz = FMath::FRand() * 100.f;
			Isiklar.Add(I);
			FKorkuEk E;
			E.Bolge = B;
			E.bKoridor = bKor;
			GKorkuEk.Add(TWeakObjectPtr<const ULightComponent>(C), E);
			Yeniler.Add(C);
		}
	}
	// Mesale alevi isikla birlikte kuculsun (isik sonup alev dimdik kalmasin).
	for (ULightComponent* C : Yeniler)
	{
		double En = FMath::Square(150.0);
		for (AActor* F : Alevler)
		{
			const double D = FVector::DistSquared(F->GetActorLocation(), C->GetComponentLocation());
			if (D < En)
			{
				En = D;
				FKorkuEk& E = GKorkuEk[TWeakObjectPtr<const ULightComponent>(C)];
				E.Alev = F;
				E.AlevOlcek = F->GetActorScale3D();
			}
		}
	}
	if (Yeniler.Num() > 0)
	{
		TMap<FString, int32> Say;
		for (const FIsik& I : Isiklar) { Say.FindOrAdd(H->BolgeAdi(GKorkuEk[TWeakObjectPtr<const ULightComponent>(I.Bilesen.Get())].Bolge))++; }
		FString T;
		for (const TPair<FString, int32>& C : Say) { T += FString::Printf(TEXT(" %s %d;"), *C.Key, C.Value); }
		UE_LOG(LogTemp, Log, TEXT("KorkuIsik: %d isik kayitli:%s"), Isiklar.Num(), *T);
	}
}

void UKorkuIsikSistemi::Geri()
{
	if (!bDegisti) { return; }
	const bool bElektrikVar = GorevElektrikVarMi(GetWorld());
	for (FIsik& I : Isiklar)
	{
		ULightComponent* C = I.Bilesen.Get();
		FKorkuEk* E = C ? GKorkuEk.Find(TWeakObjectPtr<const ULightComponent>(C)) : nullptr;
		if (!E || E->Kararma <= 0.f) { continue; }
		E->Kararma = 0.f;
		AlevUygula(*E);
		if (E->bDis) { continue; }
		float EH = 0.f;
		if (GorevElektrikHedefOku(C, EH)) { I.Taban = EH; if (!bElektrikVar) { continue; } }   // elektrik yokken isiga dokunma
		C->SetIntensity(I.Taban);
	}
	bDegisti = false;
}

void UKorkuIsikSistemi::Tick(float Dt)
{
	Super::Tick(Dt);
	UWorld* W = GetWorld();
	if (!W) { return; }
	Zaman += Dt;
	const APlayerController* PC = UGameplayStatics::GetPlayerController(W, 0);
	const APawn* Oyuncu = PC ? PC->GetPawn() : nullptr;
	if (!CVarTitreme.GetValueOnGameThread() || !Oyuncu || UOyunDurumu::Mod() != EOyunModu::Oynanis)
	{
		Geri();
		return;
	}
	if (Zaman - ToplaZamani > 5.f)
	{
		Topla();
		ToplaZamani = Zaman;
	}
	const UMahzenHaritaAltSistemi* H = W->GetSubsystem<UMahzenHaritaAltSistemi>();
	if (!H || Isiklar.Num() == 0) { return; }

	struct FKizYeri { FVector P; int32 B; bool bKoridor; };
	TArray<FKizYeri, TInlineAllocator<4>> Kizlar;
	for (TActorIterator<AMyCharacter> It(W); It; ++It)
	{
		if (*It == Oyuncu || (It->IsHidden() && GKorkuIsikMod != 1) || It->IsPlayerControlled()) { continue; }   // Hayalet gorunmezken de isik titrer
		const FVector P = It->GetActorLocation();
		const int32 B = H->BolgeNo(P);
		if (B != INDEX_NONE) { Kizlar.Add({ P, B, KoridorAdiMi(H->BolgeAdi(B)) }); }
	}

	const float Menzil = FMath::Max(200.f, CVarMenzil.GetValueOnGameThread());
	const float Yakin = FMath::Clamp(CVarYakin.GetValueOnGameThread(), 100.f, Menzil - 50.f);
	const float Siddet = FMath::Clamp(CVarSiddet.GetValueOnGameThread(), 0.f, 1.f);
	const bool bYumusak = AMyCharacter::FlasAzaltMi();
	const int32 ModS = CVarMod.GetValueOnGameThread() > 0 ? CVarMod.GetValueOnGameThread() : GKorkuIsikMod;
	const float KirpDerin = ModS == 1 ? 0.35f : (ModS == 3 ? 0.70f : 0.60f);
	const float YakinDerin = ModS == 1 ? 0.40f : (ModS == 3 ? 0.95f : 0.80f);
	const bool bElektrik = GorevElektrikVarMi(W);
	const float KareDt = FMath::Min(Dt, 0.05f);   // takilan karede sicrama olmasin

	const int32 HaritaNo = UAudioFunctionLibrary::HaritaNo(W);
	const double DunyaT = W->GetTimeSeconds();
	if (HaritaNo > 0)
	{
		TArray<ULightComponent*> Lambalar;
		for (const FIsik& I : Isiklar) { if (ULightComponent* C = I.Bilesen.Get()) { if (HaritaLambasiMi(C)) { Lambalar.Add(C); } } }   // olay surerken ay isigi da kisilir
		bool bUygun = true;
		for (const FKizYeri& K : Kizlar) { bUygun &= FVector::Dist(K.P, Oyuncu->GetActorLocation()) > 1000.0; }
		AnomaliIsle(W, PC, Oyuncu, Lambalar, bUygun);
	}
	const float Los = HaritaNo == 1 ? FMath::Clamp(CVarKaranlik.GetValueOnGameThread(), 0.f, 0.9f) : 0.f;

	for (FIsik& I : Isiklar)
	{
		ULightComponent* C = I.Bilesen.Get();
		FKorkuEk* E = C ? GKorkuEk.Find(TWeakObjectPtr<const ULightComponent>(C)) : nullptr;
		if (!E) { continue; }
		const bool bYeni = HaritaNo > 0 && C->GetOwner() && C->GetOwner()->ActorHasTag(TEXT("LanetEsik"));
		const float AnomH = bYeni ? AnomaliHedef(C, DunyaT) : 0.f;

		float D = TNumericLimits<float>::Max();
		const FVector IP = C->GetComponentLocation();
		for (const FKizYeri& K : Kizlar)
		{
			const double Dz = IP.Z - K.P.Z;
			if (Dz < -130.0 || Dz > 230.0) { continue; }   // yalniz kizin kati (alt kat tavan isigi ~-150, ust kat mesalesi ~+340)
			if (K.B == E->Bolge || (K.bKoridor && E->bKoridor)) { D = FMath::Min(D, (float)FVector::Dist2D(IP, K.P)); }
		}
		const float KirpGuc = 1.f - FMath::SmoothStep(Menzil * 0.7f, Menzil, D);
		const float YakinGuc = 1.f - FMath::SmoothStep(Yakin * 0.65f, Yakin, D);
		if (YakinGuc > 0.5f) { E->SonYakin = Zaman; }

		float Hedef = 0.f;
		if (KirpGuc > 0.f)
		{
			// Duzensiz ama yavas gurultu: saniyede en cok ~2 kisilma.
			const float N = FMath::PerlinNoise1D(Zaman * 2.0f + I.Faz) * 1.3f;
			Hedef = bYumusak ? KirpDerin * 0.4f * KirpGuc : KirpDerin * KirpGuc * FMath::SmoothStep(-0.15f, 0.45f, N);
		}
		Hedef = FMath::Max(Hedef, YakinDerin * YakinGuc);
		const bool bGectiYeni = Zaman - E->SonYakin < 1.0f + FMath::Fmod(I.Faz, 2.0f);   // her isik 1-3 sn sonra donmeye baslar
		if (bGectiYeni) { Hedef = FMath::Max(Hedef, YakinDerin); }
		Hedef *= Siddet;
		if (bYeni)
		{
			const bool bKirmiziBu = GAnomali.bKirmizi && GAnomali.KirmiziLamba.Get() == C;
			if (Los > 0.f && !bKirmiziBu && YeniLambaMi(C)) { Hedef = FMath::Max(Hedef, Los * LosPay(C->GetComponentLocation())); }
			Hedef = FMath::Max(Hedef, AnomH);
			if (bKirmiziBu) { if (!bYumusak && E->Kararma > 0.01f) { E->Kararma = 0.01f; } Hedef = 0.f; }   // kirmizi bir anda yanar
		}

		const float Artis = bYumusak ? YAVAS_HIZ : (AnomH > 0.f ? 9.f : KIRP_HIZ);
		const float Azalis = bYumusak ? YAVAS_HIZ : (Zaman - E->SonYakin < 6.f || KirpGuc <= 0.f ? DONUS_HIZ : KIRP_HIZ);
		const float Onceki = E->Kararma;
		E->Kararma = FMath::Clamp(Hedef, Onceki - Azalis * KareDt, Onceki + Artis * KareDt);
		if (E->Kararma < 0.002f && Hedef <= 0.f) { E->Kararma = 0.f; }
		if (Onceki <= 0.f && E->Kararma <= 0.f) { continue; }

		bDegisti = true;
		AlevUygula(*E);
		if (E->bDis) { continue; }
		float EH = 0.f;
		if (GorevElektrikHedefOku(C, EH))
		{
			I.Taban = EH;
			if (!bElektrik) { continue; }   // elektrik yok/kesik: isigi geri acma
		}
		else if (Onceki <= 0.f && !bYeni)   // yeni haritada taban sabit: gorunurluk solmasinin ara degeri alinmasin
		{
			I.Taban = C->Intensity;
		}
		C->SetIntensity(I.Taban * (1.f - E->Kararma));
	}
}

static FAutoConsoleCommandWithWorld GKomutIsikDurum(TEXT("mahzen.isik.durum"), TEXT("Koridor kararmasi tanisi: kizin bolgesi ve kararan isiklar."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* W)
	{
		const UMahzenHaritaAltSistemi* H = W ? W->GetSubsystem<UMahzenHaritaAltSistemi>() : nullptr;
		if (!H) { return; }
		for (TActorIterator<AMyCharacter> It(W); It; ++It)
		{
			const FVector P = It->GetActorLocation();
			const int32 B = H->BolgeNo(P);
			UE_LOG(LogTemp, Log, TEXT("IsikDurum: %s %s bolge '%s' gizli %d oyuncu %d mod %d"), *It->GetName(), *P.ToCompactString(), B == INDEX_NONE ? TEXT("YOK") : *H->BolgeAdi(B), It->IsHidden() ? 1 : 0, It->IsPlayerControlled() ? 1 : 0, GKorkuIsikMod);
		}
		for (const auto& C : GKorkuEk)
		{
			const ULightComponent* L = C.Key.Get();
			if (L && C.Value.Kararma > 0.01f) { UE_LOG(LogTemp, Log, TEXT("IsikDurum: %s kararma %.2f dis %d gorunur %d alev %d"), *L->GetComponentLocation().ToCompactString(), C.Value.Kararma, C.Value.bDis ? 1 : 0, L->IsVisible() ? 1 : 0, C.Value.Alev.IsValid() ? 1 : 0); }
		}
	}));
