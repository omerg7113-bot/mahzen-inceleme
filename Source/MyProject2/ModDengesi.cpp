#include "ModDengesi.h"
#include "MyCharacter.h"
#include "KizHedefSecici.h"
#include "MahzenHarita.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

namespace
{
	TAutoConsoleVariable<int32> CVarModDengesi(
		TEXT("mahzen.ModDengesi"), 1,
		TEXT("1: Agresif mod muhur sayisina baglanir (0 muhurde hic; ardi ardina yok; muhurden sonra ilk zar sakin). 0: BP zarina dokunma."));
	TAutoConsoleVariable<float> CVarMuhurHedef(
		TEXT("mahzen.ModDengesi.MuhurHedef"), 6.0f,
		TEXT("Agresif'in BP tablosundaki tam oranina ulastigi kapanmis muhur sayisi."));
	TAutoConsoleVariable<int32> CVarEnAzOlay(
		TEXT("mahzen.ModDengesi.EnAzOlay"), 3,
		TEXT("Bir zar araliginda (20 sn) bu kadar oyuncu olayi (esya/kapi/muhur/fener) olmadiysa oyuncu sessiz sayilir."));
	TAutoConsoleVariable<float> CVarSessizCarpan(
		TEXT("mahzen.ModDengesi.SessizCarpan"), 0.35f,
		TEXT("Sessiz oynanan turda Agresif kabul olasiligi bu ile carpilir (1 = etkisiz)."));
	TAutoConsoleVariable<int32> CVarArdArda(
		TEXT("mahzen.ModDengesi.ArdArdaYasak"), 2,
		TEXT("Agresif bittikten sonra kac mod Agresif gelmesin (1 veya 2)."));

	// 26.12: dönütler "kız az görünüyor": Hayalet kısa ve art arda gelmez, Agresif lanetsiz de gelir ve oyun ilerledikçe artar.
	TAutoConsoleVariable<float> CVarHayaletSn(
		TEXT("mahzen.ModDengesi.HayaletSn"), 26.0f,
		TEXT("Hayalet modunun en uzun suresi (sn). 0 = BP suresine dokunma."));
	TAutoConsoleVariable<float> CVarAgresifIlkDk(
		TEXT("mahzen.ModDengesi.AgresifIlkDk"), 2.5f,
		TEXT("Lanet hic yapilmasa da Agresif bu dakikadan sonra gelebilir. 0 = yalniz lanetle (eski)."));
	TAutoConsoleVariable<float> CVarAgresifTaban(
		TEXT("mahzen.ModDengesi.AgresifTaban"), 0.45f,
		TEXT("O dakikadan sonra lanetsiz Agresif kabul olasiligi; her dakika 0.04 artar, en cok 0.85."));

	FString StrOku(const UObject* O, const TCHAR* Ad)
	{
		if (const FStrProperty* P = FindFProperty<FStrProperty>(O->GetClass(), Ad))
		{
			return P->GetPropertyValue_InContainer(O);
		}
		return FString();
	}

	bool KapiMi(const AActor* A)
	{
		return A && A->GetClass()->GetName().StartsWith(TEXT("bp_kap"));
	}

	bool Muhurlu(const AActor* A)
	{
		if (const FBoolProperty* P = FindFProperty<FBoolProperty>(A->GetClass(), TEXT("bMuhurlenmis")))
		{
			return P->GetPropertyValue_InContainer(A);
		}
		return false;
	}
}

bool UModDengesi::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* W = Cast<UWorld>(Outer);
	return W && W->IsGameWorld();
}

TStatId UModDengesi::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UModDengesi, STATGROUP_Tickables);
}

int32 UModDengesi::MuhurSayisi() const
{
	// 06.12: eskiden mühürlü KAPILAR sayılıyordu (bir odanın birkaç kapısı birden mühürlenir, ~3 odada hedef doluyordu).
	// Artık benzersiz mühürlenen ODA sayısı.
	return GetWorld() ? UMahzenHarita::MuhurlenenSayisi(GetWorld()) : 0;
}

AMyCharacter* UModDengesi::KizBul()
{
	if (Kiz.IsValid())
	{
		return Kiz.Get();
	}
	UWorld* W = GetWorld();
	if (!W)
	{
		return nullptr;
	}
	for (TActorIterator<AMyCharacter> It(W); It; ++It)
	{
		if (FindFProperty<FStrProperty>(It->GetClass(), TEXT("GelecekModAdi")))
		{
			Kiz = *It;
			AdlariTopla(*It);
			return *It;
		}
	}
	return nullptr;
}

bool UModDengesi::AgresifMi(const FString& Mod) const
{
	return Mod.Equals(TEXT("Agresif"), ESearchCase::IgnoreCase);
}

void UModDengesi::AdlariTopla(AMyCharacter* K)
{
	// kizyurume BP'sindeki Ad_* metinleri (Ad_Hayalet, Ad_Takipci, Ad_Agresif ...)
	DigerModlar.Reset();
	for (TFieldIterator<FStrProperty> It(K->GetClass()); It; ++It)
	{
		if (It->GetName().StartsWith(TEXT("Ad_")))
		{
			const FString V = It->GetPropertyValue_InContainer(K);
			if (!V.IsEmpty() && !AgresifMi(V))
			{
				DigerModlar.AddUnique(V);
			}
		}
	}
	if (DigerModlar.Num() == 0)
	{
		DigerModlar.Add(TEXT("Hayalet"));
	}
	UE_LOG(LogTemp, Display, TEXT("ModDengesi: kiz=%s, Agresif disi modlar=%d (%s)"), *GetNameSafe(K), DigerModlar.Num(), *FString::Join(DigerModlar, TEXT(",")));
}

void UModDengesi::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (CVarModDengesi.GetValueOnGameThread() <= 0)
	{
		return;
	}
	UWorld* W = GetWorld();
	if (!W)
	{
		return;
	}
	AMyCharacter* K = KizBul();
	if (!K)
	{
		return;
	}
	const FStrProperty* PG = FindFProperty<FStrProperty>(K->GetClass(), TEXT("GuncelModAdi"));
	const FStrProperty* PN = FindFProperty<FStrProperty>(K->GetClass(), TEXT("GelecekModAdi"));
	if (!PG || !PN)
	{
		return;
	}

	// muhur sayisi (yarim saniyede bir): artinca bir sonraki zar sakin
	MuhurSaati += DeltaTime;
	if (MuhurSaati > 0.5f)
	{
		MuhurSaati = 0.f;
		const int32 N = MuhurSayisi();
		if (N > SonMuhur)
		{
			bSakinlik = true;
		}
		SonMuhur = N;
	}

	FString Guncel = PG->GetPropertyValue_InContainer(K);
	// 07.12: kiz BP'sinin baslangic modu Agresif (kayitta oyun Agresif basladi). Hic muhur yokken onaysiz Agresif'i ilk karede degistir.
	static TWeakObjectPtr<AMyCharacter> SIlkKiz;
	if (SIlkKiz.Get() != K)
	{
		SIlkKiz = K;
		if (AgresifMi(Guncel) && SonMuhur < 1 && DigerModlar.Num() > 0 && !(PG->HasAnyPropertyFlags(CPF_Net) && W->GetNetMode() == NM_Client))
		{
			Guncel = DigerModlar[FMath::RandRange(0, DigerModlar.Num() - 1)];
			const_cast<FStrProperty*>(PG)->SetPropertyValue_InContainer(K, Guncel);
			UE_LOG(LogTemp, Display, TEXT("ModDengesi: baslangic Agresif modu %s olarak degistirildi"), *Guncel);
		}
	}
	// BP'de Ad_* degiskeni yok: Agresif disi mod adlari oyunda goruldukce ogrenilir (Takipci'nin yazimi BP'den gelir)
	for (const FString& M : { Guncel, PN->GetPropertyValue_InContainer(K) })
	{
		if (!M.IsEmpty() && !AgresifMi(M))
		{
			DigerModlar.AddUnique(M);
		}
	}
	if (Guncel != SonGuncel)
	{
		if (!SonGuncel.IsEmpty())
		{
			Onceki = SonGuncel;
		}
		SonGuncel = Guncel;
	}

	// 26.12: BP aynı modu üst üste seçince ne Guncel ne Gelecek metni değişiyordu; yeni dönem sayacın başlangıcından anlaşılır.
	static TWeakObjectPtr<AMyCharacter> SDonemKizi;
	static double SDonem = -1.0, SHayaletSon = -1000.0;
	const double SimdiW = W->GetTimeSeconds();
	if (SDonemKizi.Get() != K) { SDonemKizi = K; SDonem = -1.0; SHayaletSon = -1000.0; }
	const bool bHayaletSimdi = Guncel.Equals(TEXT("Hayalet"), ESearchCase::IgnoreCase);
	if (bHayaletSimdi) { SHayaletSon = SimdiW; }
	double Donem = SDonem;
	if (const FNumericProperty* PZ = FindFProperty<FNumericProperty>(K->GetClass(), TEXT("SayacBaslangicZamani")))
	{
		if (PZ->IsFloatingPoint()) { Donem = PZ->GetFloatingPointPropertyValue(PZ->ContainerPtrToValuePtr<void>(K)); }
	}
	if (Donem != SDonem)
	{
		SDonem = Donem;
		const float HSn = CVarHayaletSn.GetValueOnGameThread();
		if (HSn > 0.f && Guncel.Equals(TEXT("Hayalet"), ESearchCase::IgnoreCase) && W->GetNetMode() != NM_Client)
		{
			// kalansure = SayacBaslangicDegeri - geçen süre (BP): ikisi birlikte kısaltılır.
			const int32 Yeni = FMath::Max(8, FMath::RoundToInt(HSn + FMath::FRandRange(-4.f, 4.f)));
			for (const TCHAR* Ad : { TEXT("SayacBaslangicDegeri"), TEXT("kalansure") })
			{
				if (const FIntProperty* P = FindFProperty<FIntProperty>(K->GetClass(), Ad))
				{
					if (P->GetPropertyValue_InContainer(K) > Yeni) { P->SetPropertyValue_InContainer(K, Yeni); }
				}
			}
		}
	}

	// Hayalet arka arkaya ya da bittikten 75 sn geçmeden gelmez; Agresif de üst üste gelmez.
	if (CVarHayaletSn.GetValueOnGameThread() > 0.f && W->GetNetMode() != NM_Client)
	{
		const FString G = PN->GetPropertyValue_InContainer(K);
		const bool bYasakHayalet = G.Equals(TEXT("Hayalet"), ESearchCase::IgnoreCase) && SimdiW - SHayaletSon < 75.0;
		if (bYasakHayalet || (AgresifMi(G) && AgresifMi(Guncel)))
		{
			for (const FString& M : DigerModlar)
			{
				if (!M.Equals(TEXT("Hayalet"), ESearchCase::IgnoreCase))
				{
					PN->SetPropertyValue_InContainer(K, M);
					SonKarar = FString::Printf(TEXT("%s -> %s [art arda yok]"), *G, *M);
					UE_LOG(LogTemp, Display, TEXT("ModDengesi: %s"), *SonKarar);
					break;
				}
			}
		}
	}

	const FString Gelecek = PN->GetPropertyValue_InContainer(K);
	if (Gelecek == SonGelecek)
	{
		return;
	}
	SonGelecek = Gelecek;
	// bu zar araligindaki oyuncu eylemi (esya/kapi/muhur/fener) sayisi
	int32 OlayFarki = 0;
	if (const UKizHedefSecici* Sec = K->FindComponentByClass<UKizHedefSecici>())
	{
		OlayFarki = Sec->OlaySayisi - SonOlay;
		SonOlay = Sec->OlaySayisi;
	}
	if (Gelecek.IsEmpty())
	{
		return;
	}
	if (!AgresifMi(Gelecek))
	{
		SonKarar = FString::Printf(TEXT("%s: dokunulmadi"), *Gelecek);
		return;
	}
	if (PN->HasAnyPropertyFlags(CPF_Net) && W->GetNetMode() == NM_Client)
	{
		return;   // sunucu yazar, istemci izler
	}

	// --- Agresif cikti: izin var mi?
	const int32 Yasak = FMath::Clamp(CVarArdArda.GetValueOnGameThread(), 1, 2);
	const bool bArdArda = AgresifMi(Guncel) || (Yasak >= 2 && AgresifMi(Onceki));
	// 06.12: CVar varsayılan (6) ise hedef = toplam mühür/oda sayısı; elle başka değer verilmişse o kullanılır.
	const float CvHedef = CVarMuhurHedef.GetValueOnGameThread();
	const int32 ToplamOda = GetWorld() ? UMahzenHarita::ToplamMuhurSayisi(GetWorld()) : 0;
	const float Hedef = FMath::Max(1.f, (FMath::IsNearlyEqual(CvHedef, 6.f) && ToplamOda > 0) ? static_cast<float>(ToplamOda) : CvHedef);
	const bool bSessiz = OlayFarki < CVarEnAzOlay.GetValueOnGameThread();
	const float LanetOlasilik = FMath::Clamp(static_cast<float>(SonMuhur) / Hedef, 0.f, 1.f) * 0.6f * (bSessiz ? FMath::Clamp(CVarSessizCarpan.GetValueOnGameThread(), 0.f, 1.f) : 1.f);
	const float Dk = static_cast<float>(W->GetTimeSeconds() / 60.0);
	const float IlkDk = CVarAgresifIlkDk.GetValueOnGameThread();
	const float TabanOlasilik = (IlkDk > 0.f && Dk >= IlkDk) ? FMath::Min(0.85f, CVarAgresifTaban.GetValueOnGameThread() + 0.04f * (Dk - IlkDk)) : 0.f;
	const float Olasilik = FMath::Max(LanetOlasilik, TabanOlasilik);
	const bool bSans = FMath::FRand() < Olasilik;
	FString Sebep;
	if (bArdArda)
	{
		Sebep = TEXT("ard arda yasak");
	}
	else if (bSakinlik)
	{
		Sebep = TEXT("muhur sonrasi sakinlik");
	}
	else if (!bSans)
	{
		Sebep = FString::Printf(TEXT("sans yok (muhur %d/%.0f, olay %d%s)"), SonMuhur, Hedef, OlayFarki, bSessiz ? TEXT(" sessiz") : TEXT(""));
	}
	bSakinlik = false;   // her zar sakinligi tuketir

	if (Sebep.IsEmpty())
	{
		++Kabul;
		SonKarar = FString::Printf(TEXT("Agresif KABUL (muhur %d/%.0f, olay %d)"), SonMuhur, Hedef, OlayFarki);
	}
	else
	{
		FString Yeni = DigerModlar[FMath::RandRange(0, DigerModlar.Num() - 1)];
		if (CVarHayaletSn.GetValueOnGameThread() > 0.f && SimdiW - SHayaletSon < 75.0)
		{
			for (const FString& M : DigerModlar) { if (!M.Equals(TEXT("Hayalet"), ESearchCase::IgnoreCase)) { Yeni = M; } }
		}
		PN->SetPropertyValue_InContainer(K, Yeni);
		SonGelecek = Yeni;
		++Reddedilen;
		SonKarar = FString::Printf(TEXT("Agresif -> %s [%s]"), *Yeni, *Sebep);
	}
	UE_LOG(LogTemp, Display, TEXT("ModDengesi: guncel=%s onceki=%s -> %s"), *Guncel, *Onceki, *SonKarar);
}

FString UModDengesi::Ozet() const
{
	return FString::Printf(TEXT("muhur=%d guncel=%s onceki=%s gelecek=%s sakinlik=%d kabul=%d red=%d son=[%s]"),
		SonMuhur, *SonGuncel, *Onceki, *SonGelecek, bSakinlik ? 1 : 0, Kabul, Reddedilen, *SonKarar);
}

static FAutoConsoleCommandWithWorld CmdModDengesi(
	TEXT("mahzen.moddurum"), TEXT("Mod dengesi durumunu yazar."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* W)
	{
		if (const UModDengesi* S = W ? W->GetSubsystem<UModDengesi>() : nullptr)
		{
			UE_LOG(LogTemp, Display, TEXT("ModDengesi: %s"), *S->Ozet());
		}
	}));
