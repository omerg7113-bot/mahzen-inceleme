#include "LanetSistemi.h"
#include "UyariTekil.h"

#include "EtkilesimSunucu.h"
#include "EsyaEsitleyici.h"
#include "AnahtarDagitici.h"
#include "LanetTasma.h"
#include "CanSistemi.h"
#include "EtkilesimIpucuHUD.h"
#include "Radyo.h"
#include "EnvanterEkrani.h"
#include "LobiDurumu.h"
#include "OyunDurumu.h"
#include "GameFramework/GameStateBase.h"
#include "Kismet/GameplayStatics.h"
#include "LanetBuhurdan.h"
#include "YesilDuman.h"
#include "MahzenHarita.h"
#include "Components/LocalFogVolumeComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/LocalFogVolume.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Math/RotationMatrix.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "CollisionQueryParams.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"
#include "HAL/PlatformTime.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "TimerManager.h"
#include "UObject/UnrealType.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"

// ---- Lanet sisi rengi (16.12): koyu bordo / kan kirmizi / eski yesil. Duman parcaciklari (YesilDuman, LanetTasma), oda sis hacmi ve ----
// ---- isiklar buradan okur; `mahzen.Lanet.SisRenk` oyunda canli degistirilir. Yeni dosya/baslik yok: digerleri `extern` ile alir. ----
static TAutoConsoleVariable<int32> CVarLanetSisRenk(TEXT("mahzen.Lanet.SisRenk"), 4,
	TEXT("Lanet sisi rengi. 0: koyu bordo, 1: kan kirmizi, 2: eski hastalikli yesil, 3: gri-beyaz gercek duman (varsayilan). Canli degisir."));
static TAutoConsoleVariable<float> CVarLanetNefes(TEXT("mahzen.Lanet.Nefes"), 0.35f,
	TEXT("Lanet sisinin yavas 'nefes alma' genligi (0 = kapali). Parlaklik ve isik bu kadar kabarip soner."));
static TAutoConsoleVariable<float> CVarLanetNefesHiz(TEXT("mahzen.Lanet.NefesHiz"), 1.5f,
	TEXT("Nefes hizi (rad/sn). 1.5 = yaklasik 4 sn'de bir kabarir."));

/** Yuva: 0 parcacik koyu, 1 parcacik orta, 2 parcacik acik, 3 sis hacmi albedosu, 4 sis hacmi parilti, 5 oda isigi, 6 esik isigi. */
FLinearColor LanetSisRengi(int32 Yuva)
{
	static const FLinearColor Tablo[5][7] =
	{
		// 0: koyu bordo — siyaha yakin, yalniz kaynakta kizaran; ucuz "yangin" kirmizisi degil
		{ FLinearColor(0.012f, 0.001f, 0.002f), FLinearColor(0.32f, 0.008f, 0.014f), FLinearColor(0.50f, 0.050f, 0.045f),
		  FLinearColor(0.34f, 0.045f, 0.050f), FLinearColor(1.80f, 0.050f, 0.070f), FLinearColor(1.00f, 0.10f, 0.08f), FLinearColor(1.00f, 0.14f, 0.10f) },
		// 1: kan kirmizi
		{ FLinearColor(0.020f, 0.001f, 0.001f), FLinearColor(0.55f, 0.012f, 0.012f), FLinearColor(0.80f, 0.080f, 0.060f),
		  FLinearColor(0.55f, 0.050f, 0.040f), FLinearColor(2.60f, 0.120f, 0.050f), FLinearColor(1.00f, 0.20f, 0.12f), FLinearColor(1.00f, 0.22f, 0.12f) },
		// 2: eski yesil (geri donus / karsilastirma)
		{ FLinearColor(0.008f, 0.022f, 0.010f), FLinearColor(0.080f, 0.220f, 0.060f), FLinearColor(0.180f, 0.270f, 0.160f),
		  FLinearColor(0.42f, 0.62f, 0.30f), FLinearColor(0.38f, 1.00f, 0.30f), FLinearColor(0.55f, 1.00f, 0.45f), FLinearColor(0.30f, 0.90f, 0.28f) },
		// 3: gri-beyaz gercek duman (referans: siyah zeminde stok duman). Notr, hafif soguk; kendi parlamasi dusuk — isik alinca gorunur.
		{ FLinearColor(0.004f, 0.004f, 0.005f), FLinearColor(0.045f, 0.047f, 0.052f), FLinearColor(0.130f, 0.135f, 0.145f),
		  FLinearColor(0.14f, 0.145f, 0.16f), FLinearColor(0.08f, 0.085f, 0.10f), FLinearColor(0.16f, 0.17f, 0.20f), FLinearColor(0.12f, 0.13f, 0.15f) },
		// (isik yuvalari 5/6 dusuk: beyaz isik ayni siddette kirmiziya gore cok daha parlak gorunur; nokta isigi patliyordu)
		// 4: LIMON YESILI (#8CFF1A cekirdek, #3FBF0F orta, #0E4A08 golge) — sari-yesil; eski nane yesili (2) ile karistirma.
		{ FLinearColor(0.0044f, 0.0685f, 0.0024f), FLinearColor(0.0497f, 0.521f, 0.0048f), FLinearColor(0.262f, 1.00f, 0.010f),
		  FLinearColor(0.12f, 0.55f, 0.030f), FLinearColor(0.35f, 1.00f, 0.030f), FLinearColor(0.25f, 0.60f, 0.050f), FLinearColor(0.28f, 0.65f, 0.060f) },
	};
	return Tablo[FMath::Clamp(CVarLanetSisRenk.GetValueOnGameThread(), 0, 4)][FMath::Clamp(Yuva, 0, 6)];
}

/** 0..1 arasi, tum lanetli odalarda ayni anda kabarip sonen yavas nefes (kapaliysa 0.5). */
float LanetNefes()
{
	if (CVarLanetNefes.GetValueOnGameThread() <= 0.f) { return 0.5f; }
	return 0.5f + 0.5f * FMath::Sin(static_cast<float>(FPlatformTime::Seconds()) * CVarLanetNefesHiz.GetValueOnGameThread());
}

/** Nefes carpani: 1 +/- (genlik); parilti ve isik bununla carpilir. */
float LanetNefesCarpan()
{
	const float G = CVarLanetNefes.GetValueOnGameThread();
	return G <= 0.f ? 1.f : 1.f + G * (LanetNefes() - 0.5f) * 2.f;
}

namespace
{
	TAutoConsoleVariable<int32> CVarLanetEtkin(TEXT("mahzen.Lanet.Etkin"), 1,
		TEXT("1: muhurlenen odalar yesil lanet sisiyle dolar. 0: kapali (var olan sis yavasca cekilir)."));
	TAutoConsoleVariable<float> CVarLanetSure(TEXT("mahzen.Lanet.Sure"), 4.5f,
		TEXT("Sisin odayi doldurma suresi (sn)."));
	// Taşma (15.12): lanet duvarlardan koridora sızar. Koridorlar ~130 cm: 75 cm = iki yanda lanetli oda koridoru baştan sona kaplar, tek yanda yarısını.
	TAutoConsoleVariable<int32> CVarKapiKontur(TEXT("mahzen.KapiKontur"), 0,
		TEXT("1: kapilarin eski beyaz etkilesim konturu (custom depth) acik kalir. 0: her kare kapatilir (varsayilan)."));
	FDelegateHandle GKapiKonturKanca;
	TWeakObjectPtr<UWorld> GKapiKonturDunya;
	TArray<TWeakObjectPtr<AActor>> GKapiKonturKapilar;
	int32 GKapiKonturSayac = 0;
	TAutoConsoleVariable<float> CVarLanetTasmaMesafe(TEXT("mahzen.Lanet.TasmaMesafe"), 45.f,
		TEXT("Lanetin duvardan koridora tasma derinligi (cm). Canli ayar: bolgeler kendiliginden yeniden hesaplanir."));
	TAutoConsoleVariable<float> CVarLanetTasmaPay(TEXT("mahzen.Lanet.TasmaDuvarPayi"), 0.f,
		TEXT("Oda hucrelerinin gercek duvar yuzune uzakligi (cm). Izgara 50 cm oldugu icin tasma mesafesinden once eklenir."));
	TAutoConsoleVariable<float> CVarLanetTasmaPlato(TEXT("mahzen.Lanet.TasmaPlato"), 0.5f,
		TEXT("Tasma derinliginin yuzde kacinda siddet tam kalir (0.65: ilk %65 tam, sonrasi sonuyor)."));
	TAutoConsoleVariable<float> CVarLanetTasmaSure(TEXT("mahzen.Lanet.TasmaSure"), 8.f,
		TEXT("Muhurlenen odanin lanetinin koridora tam tasma suresi (sn)."));
	TAutoConsoleVariable<float> CVarLanetYogunluk(TEXT("mahzen.Lanet.Yogunluk"), 1.4f,
		TEXT("Yerden yukselen (yukseklik) sis yogunlugu."));
	TAutoConsoleVariable<float> CVarLanetHava(TEXT("mahzen.Lanet.Hava"), 0.18f,
		TEXT("Odanin tamamina yayilan ince sis yogunlugu."));
	TAutoConsoleVariable<float> CVarLanetDusus(TEXT("mahzen.Lanet.Dusus"), 600.f,
		TEXT("Yukseklik sisinin yukari dogru incelmesi (buyuk = daha duz/yuksek)."));
	TAutoConsoleVariable<float> CVarLanetSeviye(TEXT("mahzen.Lanet.Seviye"), -0.45f,
		TEXT("Sisin yigildigi seviye (-1 zemin, 0 oda ortasi)."));
	TAutoConsoleVariable<float> CVarLanetParilti(TEXT("mahzen.Lanet.Parilti"), 0.035f,
		TEXT("Sisin kendi isigi (karanlik odada gorunsun diye). 0-1."));
	TMap<FString, FBox> GLanetOdaKutulari;   // mühür adı -> oda kutusu (Kur'da dolar)
	TAutoConsoleVariable<float> CVarLanetAsiliIsik(TEXT("mahzen.Lanet.AsiliIsik"), 40.f,
		TEXT("Kapiya asili buhurdanin mum alevi isigi (candela). 0: isik yok."));
	TAutoConsoleVariable<float> CVarLanetEsikIsik(TEXT("mahzen.Lanet.EsikIsik"), 140.f,
		TEXT("Mühürlü kapının dışındaki yeşil eşik ışığının şiddeti (candela)."), ECVF_Default);
	TAutoConsoleVariable<float> CVarLanetIsik(TEXT("mahzen.Lanet.Isik"), 2.5f,
		TEXT("Odaya konan golgesiz yesil dolgu isigi (kandela). 0: isik yok."));

	TAutoConsoleVariable<int32> CVarLanetAcilisTesti(TEXT("mahzen.Lanet.AcilisTesti"), 0,
		TEXT("1: oyun acilinca 1. Kat Cocuk Odasi kapilari acilir ve cantaya muhuru verilir (test). Yayindan once 0."));
	// Performans (15.12): 22 oda aynı anda lanetliyken FPS çöküyordu. Oyuncudan bu mesafeden (cm; dikey fark 3 kat sayılır) uzak odaların
	// sisi, ışığı, taşma ve duman parçacıkları hiç çizilmez ve benzetimi durur; yaklaşınca kaldığı yerden sürer. 0 = kapalı (hepsi çizilir).
	TAutoConsoleVariable<int32> CVarSarfCocukOdasi(TEXT("mahzen.Sarf.CocukOdasi"), 0,
		TEXT("1: tum sarf esyalari (cakmak, gaz, pil, panzehir) 1. Kat Cocuk Odasi zeminine dizilir (test). 0: normal dagilim. Oyun baslamadan ayarla."));
	TAutoConsoleVariable<float> CVarLanetGorus(TEXT("mahzen.Lanet.GorusMesafe"), 2200.f,
		TEXT("Uzak lanetli odalarin sis/isik/duman cizimi ve benzetimi bu mesafeden (cm) uzakta durur. 0 = kapali."));
	TAutoConsoleVariable<int32> CVarLanetKaynak(TEXT("mahzen.Lanet.Kaynak"), 1,
		TEXT("1: lanet, mühürlenen kapinin icinde bir buhurdandan BUYUYEN sis olur (13.12). 0: eski oda-geneli sis."));

	// Soluk, hastalikli yesil — doygun "zehirli gaz" yesili degil.
	const FLinearColor GLanetAlbedo(0.42f, 0.62f, 0.30f);
	const FLinearColor GLanetParilti(0.38f, 1.00f, 0.30f);
	const FLinearColor GLanetIsikRengi(0.55f, 1.00f, 0.45f);

	bool LanetKapiMi(const AActor* A)
	{
		return A && A->GetClass()->GetName().StartsWith(TEXT("bp_kap"));
	}

	bool BoolOku(const AActor* A, const TCHAR* Ad)
	{
		const FBoolProperty* P = A ? FindFProperty<FBoolProperty>(A->GetClass(), Ad) : nullptr;
		return P && P->GetPropertyValue_InContainer(A);
	}

	FString MetinOku(const AActor* A, const TCHAR* Ad)
	{
		const FStrProperty* P = A ? FindFProperty<FStrProperty>(A->GetClass(), Ad) : nullptr;
		return P ? P->GetPropertyValue_InContainer(A) : FString();
	}

	float Yumusat(float T)
	{
		T = FMath::Clamp(T, 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}

	/** Odaya ait (etiketli) sis kaynağı buhurdanı. */
	ALanetBuhurdan* KaynakBul(UWorld* W, const FString& OdaAd)
	{
		const FName Etiket(*(FString(TEXT("LanetOda:")) + OdaAd));
		for (TActorIterator<ALanetBuhurdan> It(W); It; ++It)
		{
			if (It->ActorHasTag(Etiket)) { return *It; }
		}
		return nullptr;
	}

	// ---- Kapı dış yüzü askılığı + asılı buhurdan (14.12) ----
	// Askılık modeli (SM_Askilik): orijin = arkalık plakası (kapı yüzeyi), kol yerel +Y'de dışarı uzar, buhurdan halkası kolun 11.5 cm noktasına asılır.
	constexpr float GAskiKolBoyu = 11.5f;
	constexpr float GAskiHalkaIndir = 1.6f;

	/** Kapının sallanan kanat bileşeni (kapımodeli); yoksa en büyük statik mesh bileşeni. */
	UStaticMeshComponent* KapiKanadi(const AActor* Kapi)
	{
		UStaticMeshComponent* En = nullptr;
		double EnHacim = 0.0;
		TInlineComponentArray<UStaticMeshComponent*> Hepsi;
		Kapi->GetComponents(Hepsi);
		for (UStaticMeshComponent* C : Hepsi)
		{
			if (C->GetName().Contains(TEXT("kapımodeli"))) { return C; }
			const FVector E = C->Bounds.BoxExtent;
			const double H = E.X * E.Y * E.Z;
			if (H > EnHacim) { EnHacim = H; En = C; }
		}
		return En;
	}

	AStaticMeshActor* MeshAktorKur(UWorld* W, UStaticMesh* M, const FTransform& Tr, USceneComponent* Ebeveyn, const TArray<FName>& Etiketler)
	{
		AStaticMeshActor* A = W->SpawnActorDeferred<AStaticMeshActor>(AStaticMeshActor::StaticClass(), Tr, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!A) { return nullptr; }
		UStaticMeshComponent* C = A->GetStaticMeshComponent();
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(M);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false);
		C->SetCastShadow(false);
		for (const FName& E : Etiketler) { A->Tags.Add(E); }
		A->FinishSpawning(Tr);
		if (Ebeveyn) { A->AttachToComponent(Ebeveyn, FAttachmentTransformRules::KeepWorldTransform); }
		return A;
	}

	/** Kapının oda dışına bakan yüzünde askılık yeri. Dönüş: false = kanat bulunamadı. */
	bool AskiYeri(const AActor* Kapi, const FVector& OdaMerkez, FVector& Konum, FVector& Dis, UStaticMeshComponent*& Kanat)
	{
		Kanat = KapiKanadi(Kapi);
		if (!Kanat) { return false; }
		const FVector C = Kanat->Bounds.Origin;
		const FVector E = Kanat->Bounds.BoxExtent;
		Dis = FVector::ZeroVector;
		if (E.X < E.Y) { Dis.X = (C.X >= OdaMerkez.X) ? 1.0 : -1.0; }
		else { Dis.Y = (C.Y >= OdaMerkez.Y) ? 1.0 : -1.0; }
		const double Ince = FMath::Min(E.X, E.Y);
		const double Alt = C.Z - E.Z;
		const double Yuk = FMath::Min(170.0, E.Z * 2.0 * 0.78);
		Konum = FVector(C.X + Dis.X * (Ince + 0.2), C.Y + Dis.Y * (Ince + 0.2), Alt + Yuk);
		return true;
	}

	FName AskiEtiketi(const FString& MuhurAdi) { return FName(*(FString(TEXT("LanetAski:")) + MuhurAdi)); }

	/** Oyun başında her mühürlenebilir kapının dışına boş askılık koyar (oyuncu nereye asılacağını görsün). */
	void AskiliklariKur(UWorld* W, const TArray<TWeakObjectPtr<AActor>>& Kapilar)
	{
		UStaticMesh* Aski = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Lanet/SM_Askilik.SM_Askilik"));
		if (!Aski) { UE_LOG(LogTemp, Warning, TEXT("LanetSistemi: SM_Askilik bulunamadi, askiliklar konmadi.")); return; }
		int32 Adet = 0;
		for (const TWeakObjectPtr<AActor>& KP : Kapilar)
		{
			const AActor* K = KP.Get();
			if (!K) { continue; }
			const FString MuhurAdi = MetinOku(K, TEXT("GerekliMuhurAdi"));
			const FBox* Kutu = GLanetOdaKutulari.Find(MuhurAdi);
			FVector Konum, Dis; UStaticMeshComponent* Kanat = nullptr;
			if (!Kutu || !AskiYeri(K, Kutu->GetCenter(), Konum, Dis, Kanat)) { continue; }
			const FRotator Don = FRotationMatrix::MakeFromYZ(Dis, FVector::UpVector).Rotator();
			if (MeshAktorKur(W, Aski, FTransform(Don, Konum), Kanat, { AskiEtiketi(MuhurAdi), FName(TEXT("LanetAskilik")) })) { ++Adet; }
		}
		UE_LOG(LogTemp, Log, TEXT("LanetSistemi: %d kapi askiligi kuruldu."), Adet);
	}

	/** Askılığa şu an asılı buhurdan (yanık ya da yanmamış); yoksa nullptr. */
	AStaticMeshActor* AsiliBuhurdanBul(const AActor* Aski)
	{
		TArray<AActor*> Cocuklar;
		Aski->GetAttachedActors(Cocuklar);
		for (AActor* C : Cocuklar)
		{
			if (C && C->ActorHasTag(TEXT("LanetAsiliBuhurdan"))) { return Cast<AStaticMeshActor>(C); }
		}
		return nullptr;
	}

	/** Asılı buhurdanların sarkaç salınımı (her buhurdan kendi fazıyla; asıldığı an büyük, sonra hafif salınımda kalır). */
	struct FSalinan { TWeakObjectPtr<AStaticMeshActor> Aktor; float Baslangic = 0.f; float Faz = 0.f; };
	TArray<FSalinan> GSalinanlar;
	FTimerHandle GSalinimZamanlayici;   // üye değil: sınıf boyutu değişmesin (Live Coding güvenli)
	TAutoConsoleVariable<float> CVarLanetSalinim(TEXT("mahzen.Lanet.Salinim"), 3.5f,
		TEXT("Askida duran buhurdanin surekli salinim acisi (derece). 0: sallanmaz."));
	TAutoConsoleVariable<float> CVarLanetSalinimItme(TEXT("mahzen.Lanet.SalinimItme"), 11.f,
		TEXT("Buhurdan asilirken verilen ilk salinim acisi (derece); ~2.5 sn'de sonumlenir."));

	/** Askılığa YANMAMIŞ buhurdan asar (ışık yok, duman yok). */
	AStaticMeshActor* AskiyaBuhurdanKoy(UWorld* W, AActor* Aski, const FString& OdaAd)
	{
		UStaticMesh* Buhur = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Lanet/SM_Buhurdan.SM_Buhurdan"));
		if (!Buhur) { return nullptr; }
		const FTransform Tr(Aski->GetActorRotation(),
			Aski->GetActorTransform().TransformPosition(FVector(0.f, GAskiKolBoyu, -GAskiHalkaIndir)));
		AStaticMeshActor* Bh = MeshAktorKur(W, Buhur, Tr, Aski->GetRootComponent(),
			{ FName(*(FString(TEXT("LanetOda:")) + OdaAd)), FName(TEXT("LanetEsik")), FName(TEXT("LanetAsiliBuhurdan")) });
		if (Bh)
		{
			FSalinan S;
			S.Aktor = Bh;
			S.Baslangic = W->GetTimeSeconds();
			S.Faz = FMath::FRand() * UE_TWO_PI;
			GSalinanlar.Add(S);
		}
		return Bh;
	}

	/** Asılı buhurdanı yakar: mum alevinin sıcak ışığı eklenir (bir kez). */
	void BuhurdanYak(UWorld* W, AStaticMeshActor* Bh, const FString& OdaAd)
	{
		if (!Bh || Bh->ActorHasTag(TEXT("LanetYanik"))) { return; }
		Bh->Tags.Add(FName(TEXT("LanetYanik")));
		const float AsiliIsik = CVarLanetAsiliIsik.GetValueOnGameThread();
		if (AsiliIsik <= 0.f) { return; }
		// Mum alevinin sıcak ışığı: buhurdanın gövdesini, zincirleri ve kapıyı hafifçe aydınlatır.
		const FTransform LTr(FRotator::ZeroRotator, Bh->GetActorTransform().TransformPosition(FVector(0.f, 0.f, -19.f)));
		if (APointLight* L = W->SpawnActorDeferred<APointLight>(APointLight::StaticClass(), LTr, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
		{
			UPointLightComponent* LC = L->PointLightComponent;
			LC->SetMobility(EComponentMobility::Movable);
			LC->SetVisibility(true);
			LC->SetHiddenInGame(false);
			L->SetActorHiddenInGame(false);
			LC->SetCastShadows(false);
			LC->SetIntensityUnits(ELightUnits::Candelas);
			LC->SetLightColor(FLinearColor(1.0f, 0.52f, 0.18f));
			LC->SetAttenuationRadius(190.f);
			LC->SetSourceRadius(2.f);
			LC->SetIntensity(AsiliIsik);
			L->Tags.Add(FName(*(FString(TEXT("LanetOda:")) + OdaAd)));
			L->Tags.Add(FName(TEXT("LanetEsik")));
			L->FinishSpawning(LTr);
			L->AttachToComponent(Bh->GetRootComponent(), FAttachmentTransformRules::KeepWorldTransform);
		}
	}

	/** Mühürlenen odanın askılıklarındaki buhurdanları yakar; oyuncunun astığı varsa onu yakar, boş askılıklara (diğer kapılar) yanık buhurdan koyar. */
	void BuhurdanAs(UWorld* W, const FString& OdaAd, const FString& MuhurAdi)
	{
		const FName AskiEt = AskiEtiketi(MuhurAdi);
		TArray<AStaticMeshActor*> Askilar;
		for (TActorIterator<AStaticMeshActor> It(W); It; ++It)
		{
			if (It->ActorHasTag(AskiEt) && It->ActorHasTag(TEXT("LanetAskilik"))) { Askilar.Add(*It); }
		}
		for (AStaticMeshActor* Aski : Askilar)
		{
			AStaticMeshActor* Bh = AsiliBuhurdanBul(Aski);
			if (!Bh) { Bh = AskiyaBuhurdanKoy(W, Aski, OdaAd); }
			BuhurdanYak(W, Bh, OdaAd);
		}
	}

	// ---- Oyuncunun askılık etkileşimi (E): as -> yak -> (gerekirse) söndür ----
	// Ekran ipucu: nişanın altında, oyunun kendi viewport'una eklenen yazı (debug mesajı değil: her derlemede ve duraklatmada doğru davranır).
	TWeakObjectPtr<UGameViewportClient> GIpucuVP;
	TSharedPtr<SWidget> GIpucuKap;
	FText GIpucuMetin;
	FLinearColor GIpucuRenk = FLinearColor::White;
	double GIpucuBitis = -1.0;    // bu zamana kadar görünür (gerçek saat; oyun duraklayınca da kendiliğinden kaybolur)
	double GMesajBitis = -1.0;    // önemli mesaj (ret/uyarı) bu zamana kadar ipucuyla ezilmez

	void IpucuYaz(const FString& Metin, const FLinearColor& Renk, float Sure, bool bMesaj)
	{
		UGameViewportClient* VP = GEngine ? GEngine->GameViewport : nullptr;
		if (!VP) { return; }
		const double Simdi = FPlatformTime::Seconds();
		if (!bMesaj && Simdi < GMesajBitis) { return; }
		if (GIpucuVP.Get() != VP || !GIpucuKap.IsValid())
		{
			GIpucuKap = SNew(SBox)
				.HAlign(HAlign_Center).VAlign(VAlign_Center)
				.Padding(FMargin(0.f, 110.f, 0.f, 0.f))
				.Visibility_Lambda([]() { return FPlatformTime::Seconds() < GIpucuBitis && !EtkilesimIpucuYardim::MenuAcik(GWorld) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
				[
					SNew(STextBlock)
					.Text_Lambda([]() { return GIpucuMetin; })
					.ColorAndOpacity_Lambda([]() { return FSlateColor(GIpucuRenk); })
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 20))
					.ShadowOffset(FVector2D(1.5, 1.5))
					.ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.9f))
				];
			VP->AddViewportWidgetContent(GIpucuKap.ToSharedRef(), 45);
			GIpucuVP = VP;
		}
		UyariTekil::Ac(TEXT("Lanet"), []() { GIpucuBitis = -1.0; GMesajBitis = -1.0; });
		GIpucuMetin = FText::FromString(Metin);
		GIpucuRenk = Renk;
		GIpucuBitis = Simdi + Sure;
		if (bMesaj) { GMesajBitis = Simdi + Sure; }
	}

	void EkranMesaji(int32 Anahtar, const TCHAR* Metin, const FColor& Renk = FColor(255, 215, 150))
	{
		IpucuYaz(FString(Metin), FLinearColor::FromSRGBColor(Renk), 3.0f, true);
	}

	bool CantaAdAra(const APawn* P, const FString& Ad, int32* Indis = nullptr)
	{
		FArrayProperty* AP = UEtkilesimSunucu::CantaOzelligi(P);
		if (!AP) { return false; }
		const FStrProperty* Ic = CastField<FStrProperty>(AP->Inner);
		FScriptArrayHelper Y(AP, AP->ContainerPtrToValuePtr<void>(P));
		for (int32 i = 0; i < Y.Num(); ++i)
		{
			if (Ic->GetPropertyValue(Y.GetRawPtr(i)).Equals(Ad, ESearchCase::IgnoreCase))
			{
				if (Indis) { *Indis = i; }
				return true;
			}
		}
		return false;
	}

	bool CantaSil(APawn* P, const FString& Ad)
	{
		int32 I = INDEX_NONE;
		FArrayProperty* AP = UEtkilesimSunucu::CantaOzelligi(P);
		if (!AP || !CantaAdAra(P, Ad, &I)) { return false; }
		FScriptArrayHelper Y(AP, AP->ContainerPtrToValuePtr<void>(P));
		Y.RemoveValues(I);
		return true;
	}

	void CantaEkle(APawn* P, const FString& Ad)
	{
		FArrayProperty* AP = UEtkilesimSunucu::CantaOzelligi(P);
		if (!AP || CantaAdAra(P, Ad)) { return; }
		FScriptArrayHelper Y(AP, AP->ContainerPtrToValuePtr<void>(P));
		const int32 I = Y.AddValue();
		CastField<FStrProperty>(AP->Inner)->SetPropertyValue(Y.GetRawPtr(I), Ad);
	}

	/** Oyuncunun buhurdanı astığı askılığın bağlı olduğu kapı (yoksa nullptr). */
	AActor* AskidaKapiBul(UWorld* W, const FString& OdaAd, AStaticMeshActor** BuhurdanOut = nullptr)
	{
		const FName OdaEt(*(FString(TEXT("LanetOda:")) + OdaAd));
		for (TActorIterator<AStaticMeshActor> It(W); It; ++It)
		{
			if (It->ActorHasTag(OdaEt) && It->ActorHasTag(TEXT("LanetAsiliBuhurdan")) && It->ActorHasTag(TEXT("LanetOyuncuAsti")))
			{
				if (BuhurdanOut) { *BuhurdanOut = *It; }
				if (const AActor* Aski = It->GetAttachParentActor()) { return Aski->GetAttachParentActor(); }
			}
		}
		return nullptr;
	}

	/** Mühürlü kapının oda tarafına bir buhurdan koyup yakar; sis oradan büyür. */
	void KaynakKur(UWorld* W, const FString& OdaAd, const FString& MuhurAdi, const FBox& Kutu,
		const TArray<TWeakObjectPtr<AActor>>& Kapilar)
	{
		const FVector Merkez = Kutu.GetCenter();
		FVector Kapi = FVector::ZeroVector;
		bool bKapi = false;
		float EnYakin = MAX_flt;
		for (int32 Gecis = 0; Gecis < 2 && !bKapi; ++Gecis)   // 0: mühürlü kapı, 1: yedek (zorla lanet): odanın en yakın kapısı
		{
			for (const TWeakObjectPtr<AActor>& K : Kapilar)
			{
				const AActor* A = K.Get();
				if (A && (Gecis == 1 || BoolOku(A, TEXT("bMuhurlenmis"))) && MetinOku(A, TEXT("GerekliMuhurAdi")) == MuhurAdi)
				{
					const float D = FVector::Dist2D(A->GetActorLocation(), Merkez);
					if (D < EnYakin) { EnYakin = D; Kapi = A->GetActorLocation(); bKapi = true; }
				}
			}
		}

		// Kapı mühürlenince önce sertçe kapansın (~1 sn), duman ondan sonra başlasın (kanat kapanırken konumu değişir).
		{
			static TMap<FString, double> GSizBekle;
			const double Simdi = W->GetTimeSeconds();
			double& T0 = GSizBekle.FindOrAdd(MuhurAdi, -1.0);
			if (T0 < 0.0 || T0 > Simdi) { T0 = Simdi; return; }
			if (Simdi - T0 < 1.0) { return; }
			T0 = -1.0;
		}

		const float Zemin = Kutu.Min.Z;
		FVector Konum;
		// Duman kapının ALTINDAKİ boşluktan odaya sızar: kaynak, oyuncunun buhurdanı astığı kapının oda tarafındaki eşiğinde, zeminde.
		bool bSiz = false;
		FVector SizYon = FVector::ZeroVector;   // odanın içine doğru (yatay birim)
		float SizDis = 0.f;                      // eşikten kapının dış yüzüne uzaklık
		FVector BuhurKonum = FVector::ZeroVector; bool bBuhurVar = false;   // yanan buhurdanın alevi (duman buradan çıkıp kapı yüzünden süzülür)
		{
			AStaticMeshActor* AsiliBh = nullptr;
			AActor* SizKapi = AskidaKapiBul(W, OdaAd, &AsiliBh);
			if (AsiliBh) { BuhurKonum = AsiliBh->GetActorTransform().TransformPosition(FVector(0.f, 0.f, -19.f)); bBuhurVar = true; }
			if (!SizKapi)
			{
				for (const TWeakObjectPtr<AActor>& K : Kapilar)
				{
					const AActor* A = K.Get();
					if (A && MetinOku(A, TEXT("GerekliMuhurAdi")) == MuhurAdi) { SizKapi = const_cast<AActor*>(A); break; }
				}
			}
			FVector AskiKonum, Dis; UStaticMeshComponent* Kanat = nullptr;
			if (SizKapi && AskiYeri(SizKapi, Merkez, AskiKonum, Dis, Kanat))
			{
				const FVector C = Kanat->Bounds.Origin;
				const double Ince = FMath::Min(Kanat->Bounds.BoxExtent.X, Kanat->Bounds.BoxExtent.Y);
				SizYon = -Dis;
				SizDis = float(2.0 * (Ince + 18.0) + 6.0);
				Konum = FVector(C.X + SizYon.X * (Ince + 18.0), C.Y + SizYon.Y * (Ince + 18.0), Zemin + 6.f);
				Kapi = SizKapi->GetActorLocation();
				bKapi = true;
				bSiz = true;
			}
		}
		if (!bSiz)
		{
			if (bKapi)
			{
				// kapıdan odanın içine doğru ~90 cm; kapı menteşede olduğundan yön oda merkezine bakar
				FVector Yon = FVector(Merkez.X - Kapi.X, Merkez.Y - Kapi.Y, 0.f).GetSafeNormal();
				Konum = FVector(Kapi.X + Yon.X * 90.f, Kapi.Y + Yon.Y * 90.f, Zemin + 190.f);
			}
			else
			{
				Konum = FVector(Merkez.X, Merkez.Y, Zemin + 190.f);
			}
		}

		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ALanetBuhurdan* B = W->SpawnActor<ALanetBuhurdan>(ALanetBuhurdan::StaticClass(), FTransform(Konum), P);
		if (!B) { return; }
		const FVector Yari = Kutu.GetExtent();
		const float Yaricap = FMath::Clamp(FMath::Max(Yari.X, Yari.Y) * 1.15f, 350.f, 1200.f);
		B->Tags.Add(FName(*(FString(TEXT("LanetOda:")) + OdaAd)));
		B->Tags.Add(FName(*FString::Printf(TEXT("SisYaricap:%d"), FMath::RoundToInt(Yaricap))));
		B->Lanetle();
		// Yeşil Duman (oda modu): mühür anında kaynaktan çıkar, odayı tamamen doldurur, kalıcıdır.
		if (AYesilDuman* D = W->SpawnActorDeferred<AYesilDuman>(AYesilDuman::StaticClass(),
			FTransform(FRotator::ZeroRotator, Konum - FVector(0.f, 0.f, bSiz ? 0.f : 40.f)), nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
		{
			D->Parlama = 1.1f;
			D->Tags.Add(FName(*FString::Printf(TEXT("OdaYaricap:%d"), FMath::RoundToInt(Yaricap))));
			D->Tags.Add(FName(*FString::Printf(TEXT("OdaZemin:%d"), FMath::RoundToInt(Zemin))));
			D->Tags.Add(FName(*FString::Printf(TEXT("OdaTavan:%d"), FMath::RoundToInt(Kutu.Max.Z))));
			D->Tags.Add(FName(*FString::Printf(TEXT("OdaKutu:%d,%d,%d,%d,%d,%d"), FMath::RoundToInt(Kutu.Min.X), FMath::RoundToInt(Kutu.Min.Y), FMath::RoundToInt(Kutu.Min.Z),
				FMath::RoundToInt(Kutu.Max.X), FMath::RoundToInt(Kutu.Max.Y), FMath::RoundToInt(Kutu.Max.Z))));
			if (bKapi) { D->Tags.Add(FName(*FString::Printf(TEXT("OdaKapi:%d,%d,%d"), FMath::RoundToInt(Kapi.X), FMath::RoundToInt(Kapi.Y), FMath::RoundToInt(Kapi.Z)))); }
			if (bSiz) { D->Tags.Add(FName(*FString::Printf(TEXT("OdaSizinti:%.3f,%.3f,%.1f"), SizYon.X, SizYon.Y, SizDis))); }
			if (bSiz && bBuhurVar) { D->Tags.Add(FName(*FString::Printf(TEXT("OdaBuhur:%.1f,%.1f,%.1f"), BuhurKonum.X, BuhurKonum.Y, BuhurKonum.Z))); }
			D->Tags.Add(FName(*(FString(TEXT("LanetOda:")) + OdaAd)));
			D->FinishSpawning(D->GetActorTransform());
		}
		// Eşik ipucu: kapı kapanınca içerisi görünmez; kapının dışında, zeminde soluk yeşil bir ışık lanetin işlediğini gösterir.
		for (const TWeakObjectPtr<AActor>& KapiPtr : Kapilar)   // odanın HER kapısının dışına
		{
			const AActor* EsikKapi = KapiPtr.Get();
			if (!EsikKapi || MetinOku(EsikKapi, TEXT("GerekliMuhurAdi")) != MuhurAdi) { continue; }
			const FVector EK = EsikKapi->GetActorLocation();
			const FVector Dis = -FVector(Merkez.X - EK.X, Merkez.Y - EK.Y, 0.f).GetSafeNormal();
			const FTransform EsikTr(FVector(EK.X + Dis.X * 70.f, EK.Y + Dis.Y * 70.f, Zemin + 30.f));
			if (APointLight* E = W->SpawnActorDeferred<APointLight>(APointLight::StaticClass(), EsikTr, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
			{
				// Mobilite kayıttan ÖNCE dinamik yapılır (APointLight varsayılanı statik: çalışma anında hiç ışık vermez)
				UPointLightComponent* C = E->PointLightComponent;
				C->SetMobility(EComponentMobility::Movable);
				C->SetVisibility(true);
				C->SetHiddenInGame(false);
				E->SetActorHiddenInGame(false);
				C->SetCastShadows(false);
				C->SetIntensityUnits(ELightUnits::Candelas);
				C->SetLightColor(LanetSisRengi(6));
				C->SetAttenuationRadius(300.f);
				C->SetSourceRadius(25.f);
				C->SetIntensity(CVarLanetEsikIsik.GetValueOnGameThread());
				E->Tags.Add(FName(*(FString(TEXT("LanetOda:")) + OdaAd)));
				E->Tags.Add(FName(TEXT("LanetEsik")));
				E->FinishSpawning(EsikTr);
			}
		}
		// Buhurdan kapının dış yüzündeki askılığa asılır; odanın içindeki kaynak görünmez bir duman çıkışıdır (iki buhurdan görünmesin).
		BuhurdanAs(W, OdaAd, MuhurAdi);
		{
			TInlineComponentArray<UStaticMeshComponent*> IcMesh;
			B->GetComponents(IcMesh);
			for (UStaticMeshComponent* M : IcMesh) { M->SetVisibility(false); }
		}
		UE_LOG(LogTemp, Log, TEXT("LanetSistemi: %s icin sis kaynagi kuruldu (%s, yaricap %.0f, kapi=%d)."),
			*OdaAd, *Konum.ToString(), Yaricap, bKapi ? 1 : 0);
	}

	/** Odanın eşik ışığını kaldırır (lanet bitince). */
	void EsikIsiginiSil(UWorld* W, const FString& OdaAd)
	{
		const FName Etiket(*(FString(TEXT("LanetOda:")) + OdaAd));
		for (TActorIterator<APointLight> It(W); It; ++It)
		{
			if (It->ActorHasTag(Etiket) && It->ActorHasTag(TEXT("LanetEsik"))) { It->Destroy(); }
		}
		for (TActorIterator<AStaticMeshActor> It(W); It; ++It)   // kapıya asılı buhurdan
		{
			// Yalnız yanan buhurdan kalkar: arkadaşın bu arada yeniden astığı yanmamış buhurdan yerinde kalır.
			if (It->ActorHasTag(Etiket) && It->ActorHasTag(TEXT("LanetAsiliBuhurdan")) && It->ActorHasTag(TEXT("LanetYanik"))) { It->Destroy(); }
		}
	}

	/** Lanet alınınca odanın duman aktörlerine "sol" işareti koyar: yeni duman doğmaz, mevcut duman ~6 sn'de solup silinir (YesilDuman::Tick). */
	void OdaDumaniniSoldur(UWorld* W, const FString& OdaAd)
	{
		const FName Et(*(FString(TEXT("LanetOda:")) + OdaAd));
		for (TActorIterator<AYesilDuman> It(W); It; ++It)
		{
			if (!It->ActorHasTag(Et) || It->ActorHasTag(TEXT("DumanSon"))) { continue; }
			It->Tags.Add(FName(TEXT("DumanSon")));
			It->Tags.Add(FName(*FString::Printf(TEXT("DumanSonT:%.3f"), W->GetTimeSeconds())));
		}
	}

	// 17.12: sarf/mühür dağıtımı bitti bayrağı (GirisSekansi, eşyalar yerine oturana kadar oyuncuyu siyah ekranda bekletir).
	TWeakObjectPtr<UWorld> GHazirDunya;
	double GHazirZaman = -1.0;

	/** Mühür/lanet eşyalarını (neckale) altındaki yüzeye oturtur: önceden dağıtımdan kalan boşlukla havada duruyorlardı. */
	void MuhurlariYereOturt(UWorld* W)
	{
		int32 Duzeltilen = 0, Toplam = 0;
		for (TActorIterator<AActor> It(W); It; ++It)
		{
			if (!It->GetClass()->GetName().StartsWith(TEXT("neckale"))) { continue; }
			++Toplam;
			FVector Orijin, Yari;
			It->GetActorBounds(false, Orijin, Yari);
			const float Alt = Orijin.Z - Yari.Z;
			FHitResult V;
			FCollisionQueryParams Q(SCENE_QUERY_STAT(MuhurYereOturt), false, *It);
			const FVector Bas(Orijin.X, Orijin.Y, Orijin.Z + 5.f);
			if (W->LineTraceSingleByChannel(V, Bas, Bas - FVector(0.f, 0.f, 140.f), ECC_Visibility, Q))
			{
				const float Fark = Alt - V.ImpactPoint.Z;
				if (Fark > 1.5f && Fark < 60.f)
				{
					It->AddActorWorldOffset(FVector(0.f, 0.f, -Fark + 0.3f), false, nullptr, ETeleportType::TeleportPhysics);
					++Duzeltilen;
				}
			}
		}
		UE_LOG(LogTemp, Log, TEXT("LanetSistemi: %d lanet eşyasından %d tanesi yere oturtuldu."), Toplam, Duzeltilen);
	}
}

/** Odanın (mühür adıyla) içinde herhangi bir oyuncu var mı? Mühürleme bunu denetler: oyuncu içerideyken kapı kilitlenmez. */
bool LanetOyuncuOdada(UWorld* W, const FString& MuhurAdi)
{
	const FBox* K = W ? GLanetOdaKutulari.Find(MuhurAdi) : nullptr;
	if (!K) { return false; }
	FBox B = K->ExpandBy(FVector(20.0, 20.0, 0.0));
	B.Min.Z -= 40.0; B.Max.Z += 60.0;
	for (FConstPlayerControllerIterator It = W->GetPlayerControllerIterator(); It; ++It)
	{
		const APawn* P = It->IsValid() ? (*It)->GetPawn() : nullptr;
		if (!P || P->IsHidden() || !B.IsInside(P->GetActorLocation())) { continue; }   // gizli = ölmüş oyuncunun bedeni: odayı engellemesin
		// Oda kutusu hücre ızgarasından geldiği için kapının dışına ~yarım hücre taşar: kapının DIŞ tarafında duran oyuncu odada sayılmasın.
		bool bKapiDisinda = false;
		const FName AskiEt = AskiEtiketi(MuhurAdi);
		for (TActorIterator<AStaticMeshActor> Ai(W); Ai; ++Ai)
		{
			if (!Ai->ActorHasTag(AskiEt) || !Ai->ActorHasTag(TEXT("LanetAskilik"))) { continue; }
			const FVector Fark = P->GetActorLocation() - Ai->GetActorLocation();
			if (FVector::DotProduct(Fark, Ai->GetActorRightVector()) > 15.0 && Fark.Size() < 400.0) { bKapiDisinda = true; break; }
		}
		if (!bKapiDisinda) { return true; }
	}
	return false;
}

bool LanetYakmaSartiVar(const APawn* Pawn);   // EtkilesimSunucu.cpp (çakmak şartı)

/**
 * E tuşu (Muhurle): oyuncunun baktığı kapı askılığıyla etkileşim. true = tuş burada tüketildi.
 *  - Boş askılık + çantada o odanın buhurdanı: buhurdanı ASAR (yanmaz, duman yok).
 *  - Asılı yanmamış buhurdan: YAKAR (çakmak şartı açıksa çakmak gerekir) -> kapılar kapanır, mühürlenir, duman başlar.
 *  - Yanan buhurdan: askıdan alır -> söner, kapı açılır (soft lock çıkışı), buhurdan çantaya döner.
 * Soft lock: oyuncu odadayken yakılmaz (sunucu da reddeder); askılık yalnız kapının dış yüzünden kullanılır.
 */
/** Oyuncunun baktığı askılık: En = hedef askılık (yoksa nullptr), bYanlisTaraf = kapıya içeriden bakıyor. */
static void AskiHedefiBul(APawn* Pawn, AStaticMeshActor*& En, bool& bYanlisTaraf)
{
	En = nullptr;
	bYanlisTaraf = false;
	UWorld* W = Pawn ? Pawn->GetWorld() : nullptr;
	APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (!W || !PC) { return; }

	FVector Goz; FRotator Bakis;
	PC->GetPlayerViewPoint(Goz, Bakis);
	const FVector Yon = Bakis.Vector();

	// Doğrudan bakılan kapı (kapıya bakıp E'ye basmak da kapının askılığını hedefler)
	AActor* BakilanKapi = nullptr;
	{
		FCollisionQueryParams Q(SCENE_QUERY_STAT(LanetAskiKapi), false, Pawn);
		FHitResult V;
		if (W->LineTraceSingleByChannel(V, Goz, Goz + Yon * 260.0, ECC_Visibility, Q) && LanetKapiMi(V.GetActor()))
		{
			BakilanKapi = V.GetActor();
		}
	}

	double EnKos = -2.0;
	const double KosEsik = FMath::Cos(FMath::DegreesToRadians(20.0));
	for (TActorIterator<AStaticMeshActor> It(W); It; ++It)
	{
		AStaticMeshActor* A = *It;
		if (!A->ActorHasTag(TEXT("LanetAskilik"))) { continue; }
		const FVector Kol = A->GetActorTransform().TransformPosition(FVector(0.f, GAskiKolBoyu, 0.f));
		const double Uzak = FVector::Dist(Goz, Kol);
		if (Uzak > 260.0) { continue; }
		const bool bKapiHedefi = BakilanKapi && A->GetAttachParentActor() == BakilanKapi;
		const bool bDisTaraf = FVector::DotProduct(Goz - A->GetActorLocation(), A->GetActorRightVector()) > -10.0;
		double Kos = FVector::DotProduct(Yon, (Kol - Goz).GetSafeNormal());
		if (bKapiHedefi)
		{
			if (!bDisTaraf) { bYanlisTaraf = true; continue; }
			Kos = 2.0;
		}
		else
		{
			if (!bDisTaraf || (Kos < KosEsik && Uzak > 60.0)) { continue; }
			FCollisionQueryParams Q(SCENE_QUERY_STAT(LanetAskiGorus), false, Pawn);
			Q.AddIgnoredActor(A);
			if (const AActor* Kp = A->GetAttachParentActor()) { Q.AddIgnoredActor(Kp); }
			FHitResult V;
			if (W->LineTraceSingleByChannel(V, Goz, Kol, ECC_Visibility, Q) && V.Distance < Uzak - 25.0) { continue; }   // arada engel var
		}
		if (Kos > EnKos) { EnKos = Kos; En = A; }
	}
}

/** Askılığa bakınca ekranda E'nin ne yapacağını gösterir (Adim'dan 0,25 sn'de bir çağrılır). */
static void AskiIpucuGoster(APawn* Pawn)
{
	AStaticMeshActor* En = nullptr; bool bYanlis = false;
	AskiHedefiBul(Pawn, En, bYanlis);
	if (!En) { return; }
	FString MuhurAdi;
	for (const FName& T : En->Tags)
	{
		const FString S = T.ToString();
		if (S.StartsWith(TEXT("LanetAski:"))) { MuhurAdi = S.RightChop(10); break; }
	}
	if (MuhurAdi.IsEmpty() || !GEngine) { return; }
	const AStaticMeshActor* Bh = AsiliBuhurdanBul(En);
	if (!Bh)
	{
		if (CantaAdAra(Pawn, MuhurAdi)) { IpucuYaz(TEXT("[E]  Laneti askıya as"), FLinearColor(1.f, 0.92f, 0.65f), 0.7f, false); }
		else
		{
			// 23.12: ayni askilikta yalniz ilk bakista 2 sn; 15 sn baska yere bakilmadan tekrar cikmaz.
			static TWeakObjectPtr<const AActor> SonAski;
			static double IlkBakis = 0.0, SonBakis = 0.0;
			const double Simdi = FPlatformTime::Seconds();
			if (SonAski.Get() != En || Simdi - SonBakis > 15.0) { SonAski = En; IlkBakis = Simdi; }
			SonBakis = Simdi;
			if (Simdi - IlkBakis < 2.0) { IpucuYaz(TEXT("Bu kapının laneti sende yok"), FLinearColor(0.75f, 0.75f, 0.75f), 0.3f, false); }
		}
	}
	else if (!Bh->ActorHasTag(TEXT("LanetYanik")))
	{
		IpucuYaz(TEXT("[E]  Laneti yak"), FLinearColor(1.f, 0.92f, 0.65f), 0.7f, false);
	}
	else
	{
		IpucuYaz(TEXT("[E]  Laneti askıdan al (kapı açılır)"), FLinearColor(0.78f, 1.f, 0.75f), 0.7f, false);
	}
}

bool LanetAskilikEtkilesim(APawn* Pawn)
{
	UWorld* W = Pawn ? Pawn->GetWorld() : nullptr;
	if (!W) { return false; }
	AStaticMeshActor* En = nullptr; bool bYanlisTaraf = false;
	AskiHedefiBul(Pawn, En, bYanlisTaraf);
	if (!En)
	{
		if (bYanlisTaraf) { EkranMesaji(7790, TEXT("Askılık kapının dış yüzünde. Odanın dışından as.")); return true; }
		UE_LOG(LogTemp, Log, TEXT("LanetSistemi: E basildi ama hedef askilik bulunamadi (eski BP yoluna birakildi)."));
		return false;
	}

	FString MuhurAdi;
	for (const FName& T : En->Tags)
	{
		const FString S = T.ToString();
		if (S.StartsWith(TEXT("LanetAski:"))) { MuhurAdi = S.RightChop(10); break; }
	}
	if (MuhurAdi.IsEmpty()) { return false; }
	const FString OdaAd = MuhurAdi.EndsWith(TEXT(" mührü")) ? MuhurAdi.LeftChop(6) : MuhurAdi;
	AActor* Kapi = En->GetAttachParentActor();
	UEtkilesimSunucu* Es = Pawn->FindComponentByClass<UEtkilesimSunucu>();

	AStaticMeshActor* Bh = AsiliBuhurdanBul(En);
	if (!Bh)
	{
		// AS
		if (!CantaAdAra(Pawn, MuhurAdi))
		{
			EkranMesaji(7790, TEXT("Bu kapının laneti sende yok."));
			return true;
		}
		if (Es && Kapi) { Es->AskilikAnimli(Kapi, 1, En->GetRootComponent(), FVector(0.f, GAskiKolBoyu, -GAskiHalkaIndir)); }
		return true;
	}
	if (!Es || !Kapi)
	{
		UE_LOG(LogTemp, Warning, TEXT("LanetSistemi: %s islemi BASARISIZ: EtkilesimSunucu=%d kapi=%d."), *OdaAd, Es ? 1 : 0, Kapi ? 1 : 0);
		EkranMesaji(7790, TEXT("Olmadı (kapı bulunamadı)."), FColor(255, 120, 90));
		return true;
	}
	const bool bYanik = Bh->ActorHasTag(TEXT("LanetYanik"));
	// Sunucunun reddedeceği iş için el uzatılmaz: mesaj hemen gelsin.
	if (!bYanik && (LanetOyuncuOdada(W, MuhurAdi) || !LanetYakmaSartiVar(Pawn))) { Es->AskilikKullan(Kapi, 2); return true; }
	Es->AskilikAnimli(Kapi, bYanik ? 3 : 2, Bh->GetRootComponent(), bYanik ? FVector::ZeroVector : FVector(0.f, 0.f, -17.f));
	return true;
}

/** Kapının askılığı (yoksa nullptr). */
static AStaticMeshActor* KapiAskisi(const AActor* Kapi)
{
	TArray<AActor*> Cocuklar;
	if (Kapi) { Kapi->GetAttachedActors(Cocuklar); }
	for (AActor* C : Cocuklar)
	{
		if (C && C->ActorHasTag(TEXT("LanetAskilik"))) { return Cast<AStaticMeshActor>(C); }
	}
	return nullptr;
}

void LanetMesajGoster(const FString& Mesaj, const FColor& Renk) { EkranMesaji(7790, *Mesaj, Renk); }

/** Laneti alınan odanın görsellerini bu makinede kaldırır (duman çekilir, yanan buhurdanlar ve eşik ışığı kalkar). */
void LanetGorselKaldir(UWorld* W, const FString& MuhurAdi)
{
	const FString OdaAd = MuhurAdi.EndsWith(TEXT(" mührü")) ? MuhurAdi.LeftChop(6) : MuhurAdi;
	OdaDumaniniSoldur(W, OdaAd);
	EsikIsiginiSil(W, OdaAd);
}

/**
 * Askılık işleminin sunucu tarafı: 1 as, 2 yak, 3 al. Kararı yalnız sunucu verir; çanta Blueprint'in çoğaltılan dizisi olduğundan
 * sahibine, asılı buhurdan listesi de AEsyaEsitleyici ile herkese gider (sonradan katılan da görür).
 */
void LanetAskilikSunucu(APawn* Pawn, AActor* Kapi, uint8 Islem)
{
	UWorld* W = Pawn ? Pawn->GetWorld() : nullptr;
	UEtkilesimSunucu* Es = Pawn ? Pawn->FindComponentByClass<UEtkilesimSunucu>() : nullptr;
	AStaticMeshActor* Aski = KapiAskisi(Kapi);
	if (!W || !Es || !Aski) { return; }
	const FString MuhurAdi = MetinOku(Kapi, TEXT("GerekliMuhurAdi"));
	if (MuhurAdi.IsEmpty()) { return; }
	const FString OdaAd = MuhurAdi.EndsWith(TEXT(" mührü")) ? MuhurAdi.LeftChop(6) : MuhurAdi;
	AStaticMeshActor* Bh = AsiliBuhurdanBul(Aski);

	if (Islem == 1)
	{
		if (Bh) { return; }   // arkadaşı aynı anda astı
		if (!CantaSil(Pawn, MuhurAdi))
		{
			Es->ClientLanetMesaji(TEXT("Bu kapının laneti sende yok."), FColor(255, 215, 150));
			return;
		}
		AStaticMeshActor* Yeni = AskiyaBuhurdanKoy(W, Aski, OdaAd);
		if (!Yeni) { CantaEkle(Pawn, MuhurAdi); return; }
		Yeni->Tags.Add(FName(TEXT("LanetOyuncuAsti")));   // dumanın hangi kapıdan sızacağını bu belirler
		if (AEsyaEsitleyici* E = AEsyaEsitleyici::Bul(W)) { E->AskiYaz(Kapi, true); }
		Es->ClientLanetMesaji(TEXT("Lanet askıya asıldı. Yakmak için tekrar E."), FColor(200, 255, 190));
		UE_LOG(LogTemp, Log, TEXT("LanetSistemi: %s buhurdani askiya asildi (%s)."), *OdaAd, *Pawn->GetName());
		return;
	}

	if (!Bh) { return; }
	const bool bYanik = Bh->ActorHasTag(TEXT("LanetYanik")) || BoolOku(Kapi, TEXT("bMuhurlenmis"));

	if (Islem == 2)
	{
		if (bYanik) { return; }
		if (LanetOyuncuOdada(W, MuhurAdi))
		{
			Es->ClientLanetMesaji(TEXT("Odada hâlâ biri var. Herkes çıkınca yak."), FColor(255, 120, 90));
			UE_LOG(LogTemp, Log, TEXT("LanetSistemi: %s yakma reddedildi: oyuncu odada."), *OdaAd);
			return;
		}
		if (!LanetYakmaSartiVar(Pawn))
		{
			Es->ClientLanetMesaji(TEXT("Laneti yakmak için gazlı bir çakmak lazım (gazı envanterden çakmağa doldur)."), FColor(255, 200, 120));
			UE_LOG(LogTemp, Log, TEXT("LanetSistemi: %s yakma reddedildi: cakmak yok."), *OdaAd);
			return;
		}
		CantaEkle(Pawn, MuhurAdi);   // kapının blueprint'i çantada mührü arar; olay bitince çıkarılır
		Es->OlayCagir(Kapi, FName(TEXT("OdayiMuhurle")), EKizOlay::Muhur);
		CantaSil(Pawn, MuhurAdi);
		UE_LOG(LogTemp, Log, TEXT("LanetSistemi: %s buhurdani yakiliyor (kapi=%s, muhurlu=%d)."), *OdaAd, *Kapi->GetName(), BoolOku(Kapi, TEXT("bMuhurlenmis")) ? 1 : 0);
		return;
	}

	if (Islem == 3 && bYanik)
	{
		Es->OlayCagir(Kapi, FName(TEXT("KapiyiKullan")), EKizOlay::Kapi);   // anahtar denetimi, mührün çözülmesi ve çanta: UEtkilesimSunucu::SunucudaYurut
		UE_LOG(LogTemp, Log, TEXT("LanetSistemi: %s buhurdani %s."), *OdaAd, BoolOku(Kapi, TEXT("bMuhurlenmis")) ? TEXT("ALINAMADI (anahtar yok)") : TEXT("askidan alindi"));
	}
}

/** İstemci: sunucudaki asılı (yanmamış) buhurdanları bu makinede gösterir / kaldırır. */
static void AskilariEsitle(UWorld* W, const TArray<TWeakObjectPtr<AActor>>& Kapilar)
{
	const AEsyaEsitleyici* E = W ? AEsyaEsitleyici::Bul(W) : nullptr;
	if (!E) { return; }
	for (const TWeakObjectPtr<AActor>& KP : Kapilar)
	{
		AActor* K = KP.Get();
		AStaticMeshActor* Aski = KapiAskisi(K);
		if (!Aski) { continue; }
		AStaticMeshActor* Bh = AsiliBuhurdanBul(Aski);
		const bool bAsili = E->AskiAsiliMi(K);
		if (bAsili && !Bh)
		{
			const FString M = MetinOku(K, TEXT("GerekliMuhurAdi"));
			const FString OdaAd = M.EndsWith(TEXT(" mührü")) ? M.LeftChop(6) : M;
			if (AStaticMeshActor* Yeni = AskiyaBuhurdanKoy(W, Aski, OdaAd)) { Yeni->Tags.Add(FName(TEXT("LanetOyuncuAsti"))); }
		}
		else if (!bAsili && Bh && !Bh->ActorHasTag(TEXT("LanetYanik")) && !BoolOku(K, TEXT("bMuhurlenmis")))
		{
			Bh->Destroy();
		}
	}
}

/** Askıda bekleyen (yanmamış) lanetlerin mühür adları: kayıt bunları çantaya yazar, yoksa DEVAM ET'te kaybolurdu. */
TArray<FString> LanetAskidaBekleyenler(UWorld* W)
{
	TArray<FString> S;
	for (TActorIterator<AStaticMeshActor> It(W); It; ++It)
	{
		if (!It->ActorHasTag(TEXT("LanetAsiliBuhurdan")) || It->ActorHasTag(TEXT("LanetYanik"))) { continue; }
		for (const FName& T : It->Tags)
		{
			const FString E = T.ToString();
			if (E.StartsWith(TEXT("LanetOda:"))) { S.AddUnique(E.RightChop(9) + TEXT(" mührü")); }
		}
	}
	return S;
}

bool ULanetSistemi::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void ULanetSistemi::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	// 16.12 TEST: kız ve bebek haritada durur ama oyun açılışında kaldırılır (mahzen.Test.KizBebekYok 0 = normal). Haritaya dokunulmaz.
	{
		static TAutoConsoleVariable<int32> CVarTestKizBebekYok(TEXT("mahzen.Test.KizBebekYok"), 0,
			TEXT("1: oyun acilisinda kiz ve bebek (haritadakiler) kaldirilir, mekanik testi icin. 0: normal. Oyun baslamadan ayarla."), ECVF_Default);
		if (CVarTestKizBebekYok.GetValueOnGameThread() != 0 && InWorld.GetNetMode() != NM_Client)
		{
			TWeakObjectPtr<UWorld> DunyaPtr(&InWorld);
			auto Kaldir = [DunyaPtr]()
			{
				UWorld* Dn = DunyaPtr.Get();
				if (!Dn) { return; }
				int32 Say = 0;
				for (TActorIterator<AActor> It(Dn); It; ++It)
				{
					const FString C = It->GetClass()->GetName();
					if (C.Contains(TEXT("yurume"), ESearchCase::IgnoreCase) || C.Contains(TEXT("RahatsizBebek")) || C.Contains(TEXT("KillerDoll")))
					{
						It->Destroy();
						++Say;
					}
				}
				if (Say > 0) { UE_LOG(LogTemp, Log, TEXT("LanetSistemi: test icin kiz/bebek kaldirildi (%d aktor)."), Say); }
			};
			FTimerHandle K1, K2;
			InWorld.GetTimerManager().SetTimer(K1, FTimerDelegate::CreateLambda(Kaldir), 1.0f, false);
			InWorld.GetTimerManager().SetTimer(K2, FTimerDelegate::CreateLambda(Kaldir), 6.0f, false);
		}
	}
	// Harita taraması BeginPlay + 1 sn'de yapılıyor; biraz sonra başla.
	InWorld.GetTimerManager().SetTimer(Zamanlayici, FTimerDelegate::CreateUObject(this, &ULanetSistemi::Adim), 0.05f, true, 2.0f);
	// Asılı buhurdanların sallanması akıcı olsun diye ayrı, sık zamanlayıcı (~30 Hz); çoğu zaman liste boş.
	InWorld.GetTimerManager().SetTimer(GSalinimZamanlayici, FTimerDelegate::CreateUObject(this, &ULanetSistemi::SalinimAdim), 0.033f, true, 2.0f);

	// Kapıların beyaz etkileşim konturu (15.12): eski BPC_EtkilesimVurgu bileşeni baktığın kapının mesh'ine "Render Custom Depth"
	// açıyor, bu da beyaz kontur çiziyor. Yeni köşe çerçeveli ipucu zaten var; kontur kapılarda gereksiz. Bileşen her karede
	// yeniden açtığı için tüm aktörler tik attıktan SONRA kapatılır (OnWorldPostActorTick), böylece çizime kontur hiç gitmez.
	// Geri açmak: mahzen.KapiKontur 1
	if (!GKapiKonturKanca.IsValid())
	{
		GKapiKonturKanca = FWorldDelegates::OnWorldPostActorTick.AddLambda([](UWorld* Dunya, ELevelTick, float)
		{
			if (!Dunya || Dunya->GetNetMode() == NM_DedicatedServer || CVarKapiKontur.GetValueOnGameThread() != 0) { return; }
			if (Dunya != GKapiKonturDunya.Get())
			{
				GKapiKonturDunya = Dunya;
				GKapiKonturKapilar.Reset();
				GKapiKonturSayac = 0;
			}
			// Kapı listesi: dünya açıldıktan sonra bir kez, sonra ~5 sn'de bir yenilenir (kapılar sabit; hesap ucuz kalsın)
			if ((GKapiKonturSayac++ % 300) == 0)
			{
				GKapiKonturKapilar.Reset();
				for (TActorIterator<AActor> It(Dunya); It; ++It)
				{
					if (It->GetClass()->GetName().StartsWith(TEXT("bp_kap"), ESearchCase::IgnoreCase)) { GKapiKonturKapilar.Add(*It); }
				}
				// 23.12: eski balmumu mühür diski kapıda siyah daire olarak görünüyordu; işaret artık askıdaki buhurdan.
				// SetHiddenInGame: kapı BP'sinin SetVisibility çağrıları bunu geri açamaz.
				for (const TWeakObjectPtr<AActor>& K : GKapiKonturKapilar)
				{
					if (const AActor* A = K.Get())
					{
						TInlineComponentArray<UStaticMeshComponent*> Diskler(A);
						for (UStaticMeshComponent* D : Diskler)
						{
							if (D && D->GetName().StartsWith(TEXT("Muhur"))) { D->SetHiddenInGame(true); }
						}
					}
				}
			}
			for (const TWeakObjectPtr<AActor>& K : GKapiKonturKapilar)
			{
				if (const AActor* A = K.Get())
				{
					TInlineComponentArray<UPrimitiveComponent*> Parcalar(A);
					for (UPrimitiveComponent* P : Parcalar)
					{
						if (P && P->bRenderCustomDepth) { P->SetRenderCustomDepth(false); }
					}
				}
			}
		});
	}
}

void ULanetSistemi::SalinimAdim()
{
	UWorld* W = GetWorld();
	if (!W) { return; }
	const float Taban = CVarLanetSalinim.GetValueOnGameThread();
	const float Itme = CVarLanetSalinimItme.GetValueOnGameThread();
	const float Simdi = W->GetTimeSeconds();
	for (int32 i = GSalinanlar.Num() - 1; i >= 0; --i)
	{
		AStaticMeshActor* A = GSalinanlar[i].Aktor.Get();
		if (!A) { GSalinanlar.RemoveAtSwap(i); continue; }
		USceneComponent* Kok = A->GetRootComponent();
		if (!Kok) { continue; }
		const float T = Simdi - GSalinanlar[i].Baslangic;
		const float Faz = GSalinanlar[i].Faz;
		const float Genlik = Taban + Itme * FMath::Exp(-T / 1.2f);   // asılırken itilmiş gibi: ~1.2 sn zaman sabiti, sonra hafif sallanma
		// Halka askılık kolunun üstünde (kolun ekseni yerel Y): kol çevresinde ana salınım = Pitch, yanlara küçük Roll. Pivot buhurdanın halkası.
		const float P = Genlik * FMath::Sin(T * 3.9f + Faz);
		const float R = Genlik * 0.45f * FMath::Sin(T * 3.1f + Faz * 1.7f + 1.1f);
		Kok->SetRelativeRotation(FRotator(P, 0.f, R));
	}
}

// ---------------------------------------------------------------------------------------------------------------------
// Taşma: lanet duvarlardan koridora sızar (15.12). Şiddet, lanetli odanın hücrelerine uzaklığa göre: ilk %65 tam, sonra söner.
// Koridor ~130 cm: tek yanda lanetli oda → koridorun yaklaşık yarısı, iki yanda → baştan sona.
// ---------------------------------------------------------------------------------------------------------------------
namespace
{
	float TasmaDeger(float Uzaklik)
	{
		const float D = FMath::Max(10.f, CVarLanetTasmaMesafe.GetValueOnGameThread());
		const float Pay = FMath::Max(0.f, CVarLanetTasmaPay.GetValueOnGameThread());
		const float Plato = FMath::Clamp(CVarLanetTasmaPlato.GetValueOnGameThread(), 0.f, 0.95f);
		const float E = FMath::Max(0.f, Uzaklik - Pay);
		const float A0 = D * Plato;
		if (E <= A0) { return 1.f; }
		if (E >= D) { return 0.f; }
		const float T = (E - A0) / FMath::Max(1.f, D - A0);
		return 1.f - T * T * (3.f - 2.f * T);   // yumuşak adım
	}

	// 16.12: taşma artık duvar boyunca değil KAPI ÖNÜNDE: lanetli odanın her kapısının dışında, kapıdan koridora yayılan bir bulut.
	// Kapı dış merkezleri oda adına göre önbellekte (TasmaNoktalariHesapla doldurur; TasmaSiddeti okur — header değişmez).
	TMap<FString, TArray<FVector>> GEsikMerkezleri;

	void EsikMerkezleriTopla(const TArray<TWeakObjectPtr<AActor>>& Kapilar, const FLanetOda& O, TArray<FVector>& Cikti)
	{
		Cikti.Reset();
		const FVector Merkez = O.Kutu.GetCenter();
		for (const TWeakObjectPtr<AActor>& KapiPtr : Kapilar)
		{
			const AActor* K = KapiPtr.Get();
			if (!K || MetinOku(K, TEXT("GerekliMuhurAdi")) != O.MuhurAdi) { continue; }
			const FVector EK = K->GetActorLocation();
			const FVector Dis = -FVector(Merkez.X - EK.X, Merkez.Y - EK.Y, 0.f).GetSafeNormal();
			Cikti.Add(FVector(EK.X + Dis.X * 60.f, EK.Y + Dis.Y * 60.f, EK.Z));   // eşik ışığıyla aynı yön, kapının ~60 cm dışı
		}
	}

	// Noktanın, odanın hücre karelerine en yakın uzaklığı (cm; karenin içindeyse 0).
	[[maybe_unused]] float OdaUzakligi(const FLanetOda& O, float Px, float Py, const FVector2D& Kose, float A)
	{
		float En = TNumericLimits<float>::Max();
		const float Y = A * 0.5f;
		for (const FIntVector& H : O.Hucreler)
		{
			const float Dx = FMath::Max(FMath::Abs(Px - (Kose.X + H.X * A)) - Y, 0.f);
			const float Dy = FMath::Max(FMath::Abs(Py - (Kose.Y + H.Y * A)) - Y, 0.f);
			const float D2 = Dx * Dx + Dy * Dy;
			if (D2 < En) { En = D2; }
		}
		return FMath::Sqrt(En);
	}
}

float ULanetSistemi::TasmaSiddeti(const FVector& Konum) const
{
	if (!bKuruldu || GridAdim <= 0.f || CVarLanetEtkin.GetValueOnGameThread() == 0) { return 0.f; }
	UWorld* W = GetWorld();
	UMahzenHaritaAltSistemi* H = W ? W->GetSubsystem<UMahzenHaritaAltSistemi>() : nullptr;
	if (!H || !H->Hazir()) { return 0.f; }
	const int32 Bolge = H->BolgeNo(Konum);
	if (Bolge == INDEX_NONE || !KoridorBolgeler.Contains(Bolge)) { return 0.f; }   // yalnız koridorlarda (odanın içine zaten girilmez)

	int32 Kat = 0;
	for (int32 i = 0; i < GridKatZ.Num(); ++i) { if (Konum.Z >= GridKatZ[i] - 20.f) { Kat = i; } }

	// 16.12: şiddet kapı önü bulutundan gelir (en yakın kapı dış merkezine uzaklık).
	const float Menzil = CVarLanetTasmaMesafe.GetValueOnGameThread() + CVarLanetTasmaPay.GetValueOnGameThread();
	float Toplam = 0.f;
	for (const FLanetOda& O : Odalar)
	{
		if (O.Kat != Kat || O.TasmaOran <= 0.01f) { continue; }
		const TArray<FVector>* Esikler = GEsikMerkezleri.Find(O.Ad);
		if (!Esikler) { continue; }
		float En = TNumericLimits<float>::Max();
		for (const FVector& E : *Esikler) { En = FMath::Min(En, FVector2D::Distance(FVector2D(Konum.X, Konum.Y), FVector2D(E.X, E.Y))); }
		if (En > Menzil) { continue; }
		Toplam += TasmaDeger(En) * O.TasmaOran;
	}
	return FMath::Min(Toplam, 1.5f);
}

FString ULanetSistemi::TasmaTani(const FVector& Konum) const
{
	UWorld* W = GetWorld();
	UMahzenHaritaAltSistemi* H = W ? W->GetSubsystem<UMahzenHaritaAltSistemi>() : nullptr;
	const int32 Bolge = (H && H->Hazir()) ? H->BolgeNo(Konum) : INDEX_NONE;
	int32 Yanan = 0;
	for (const FLanetOda& O : Odalar) { if (O.TasmaOran > 0.01f) { ++Yanan; } }
	return FString::Printf(TEXT("konum=(%.0f,%.0f,%.0f) bolge=%d '%s' koridor=%d tasmaOdasi=%d siddet=%.2f"),
		Konum.X, Konum.Y, Konum.Z, Bolge, H ? *H->BolgeAdi(Bolge) : TEXT("?"), KoridorBolgeler.Contains(Bolge) ? 1 : 0, Yanan, TasmaSiddeti(Konum));
}

void ULanetSistemi::TasmaNoktalariHesapla(FLanetOda& O)
{
	O.TasmaNokta.Reset();
	O.TasmaAgirlik.Reset();
	O.SonTasmaD = CVarLanetTasmaMesafe.GetValueOnGameThread();
	O.SonTasmaPay = CVarLanetTasmaPay.GetValueOnGameThread();
	O.SonTasmaPlato = CVarLanetTasmaPlato.GetValueOnGameThread();
	UWorld* W = GetWorld();
	UMahzenHaritaAltSistemi* H = W ? W->GetSubsystem<UMahzenHaritaAltSistemi>() : nullptr;
	if (!H || !H->Hazir() || O.Hucreler.Num() == 0 || GridAdim <= 0.f) { return; }

	// 16.12: kapı önü bulutu. Odanın her kapısının dış merkezi çevresindeki KORİDOR hücreleri, merkeze uzaklığa göre ağırlıklı.
	TArray<FVector>& Esikler = GEsikMerkezleri.FindOrAdd(O.Ad);
	EsikMerkezleriTopla(Kapilar, O, Esikler);
	if (Esikler.Num() == 0) { UE_LOG(LogTemp, Verbose, TEXT("LanetSistemi: %s icin kapi bulunamadi, tasma yok."), *O.Ad); return; }

	const TArray<int32>& Hc = H->GetHucreler();
	const float Menzil = O.SonTasmaD + O.SonTasmaPay;
	const int32 NK = GridKatZ.Num();
	if (O.Kat < 0 || O.Kat >= NK) { return; }
	TSet<int64> Gorulen;
	for (const FVector& E : Esikler)
	{
		const int32 Ic = FMath::RoundToInt((E.X - GridKose.X) / GridAdim), Jc = FMath::RoundToInt((E.Y - GridKose.Y) / GridAdim);
		const int32 Halka = FMath::CeilToInt(Menzil / GridAdim) + 1;
		for (int32 I = FMath::Max(0, Ic - Halka); I <= FMath::Min(GridNX - 1, Ic + Halka); ++I)
		{
			for (int32 J = FMath::Max(0, Jc - Halka); J <= FMath::Min(GridNY - 1, Jc + Halka); ++J)
			{
				const int64 Anahtar = (int64)I * 100000 + J;
				if (Gorulen.Contains(Anahtar)) { continue; }
				const int32 B = Hc[(O.Kat * GridNX + I) * GridNY + J];
				if (B == INDEX_NONE || !KoridorBolgeler.Contains(B)) { continue; }
				const float Px = GridKose.X + I * GridAdim, Py = GridKose.Y + J * GridAdim;
				float En = TNumericLimits<float>::Max();
				for (const FVector& E2 : Esikler) { En = FMath::Min(En, FVector2D::Distance(FVector2D(Px, Py), FVector2D(E2.X, E2.Y))); }
				const float Ag = TasmaDeger(En);
				if (Ag < 0.05f) { continue; }
				Gorulen.Add(Anahtar);
				O.TasmaNokta.Add(FVector(Px, Py, GridKatZ[O.Kat] + 4.f));
				O.TasmaAgirlik.Add(Ag);
			}
		}
	}
	UE_LOG(LogTemp, Log, TEXT("LanetSistemi: '%s' kapi onu tasmasi: %d kapi, %d koridor hucresi (yaricap %.0f)"), *O.Ad, Esikler.Num(), O.TasmaNokta.Num(), O.SonTasmaD);
}

void ULanetSistemi::TasmaGuncelle(FLanetOda& O, float Dt)
{
	UWorld* W = GetWorld();
	if (!W) { return; }
	const bool bLanetli = CVarLanetEtkin.GetValueOnGameThread() != 0 && (O.bLanetli || O.bZorla);
	const float Hedef = bLanetli ? 1.f : 0.f;
	const float Sure = FMath::Max(0.5f, CVarLanetTasmaSure.GetValueOnGameThread());
	O.TasmaOran = FMath::FInterpConstantTo(O.TasmaOran, Hedef, Dt, 1.f / Sure);

	if (O.TasmaOran > 0.f)
	{
		// CVar değişince noktaları yeniden hesapla (canlı ayar)
		if (O.TasmaNokta.Num() == 0 || O.SonTasmaD != CVarLanetTasmaMesafe.GetValueOnGameThread()
			|| O.SonTasmaPay != CVarLanetTasmaPay.GetValueOnGameThread() || O.SonTasmaPlato != CVarLanetTasmaPlato.GetValueOnGameThread())
		{
			TasmaNoktalariHesapla(O);
		}
		if (W->GetNetMode() != NM_DedicatedServer && O.TasmaNokta.Num() > 0)
		{
			if (!O.TasmaDuman.IsValid())
			{
				FActorSpawnParameters P;
				P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				O.TasmaDuman = W->SpawnActor<ALanetTasmaDumani>(ALanetTasmaDumani::StaticClass(), FTransform(O.TasmaNokta[0]), P);
			}
			if (ALanetTasmaDumani* D = O.TasmaDuman.Get()) { D->Ayarla(O.TasmaNokta, O.TasmaAgirlik, O.TasmaOran); }
		}
	}
	else if (O.TasmaDuman.IsValid())
	{
		O.TasmaDuman->Destroy();
		O.TasmaDuman.Reset();
	}
}

void ULanetSistemi::Deinitialize()
{
	GSalinanlar.Reset();
	if (GKapiKonturKanca.IsValid())
	{
		FWorldDelegates::OnWorldPostActorTick.Remove(GKapiKonturKanca);
		GKapiKonturKanca.Reset();
	}
	GKapiKonturKapilar.Reset();
	// Dünya kapanırken aktörleri yok etmeye çalışma: dünya zaten onları temizliyor
	// (PIE kapanışında Destroy çağırmak riskli). Yalnız zayıf referansları bırak.
	if (UWorld* W = GetWorld())
	{
		W->GetTimerManager().ClearTimer(Zamanlayici);
		W->GetTimerManager().ClearTimer(GSalinimZamanlayici);
	}
	Odalar.Reset();
	Kapilar.Reset();
	GLanetOdaKutulari.Reset();
	Super::Deinitialize();
}

void ULanetSistemi::Kur()
{
	UWorld* W = GetWorld();
	UMahzenHaritaAltSistemi* H = W ? W->GetSubsystem<UMahzenHaritaAltSistemi>() : nullptr;
	if (!H)
	{
		return;
	}
	H->Kur();
	if (!H->Hazir())
	{
		return;
	}

	const TArray<float>& KatZ = H->GetKatZ();
	const TArray<int32>& Hucreler = H->GetHucreler();
	const int32 NK = KatZ.Num();
	const int32 NX = H->GetNX();
	const int32 NY = H->GetNY();
	const float A = H->GetAdim();
	const FVector2D Kose = H->GetKose();

	// bölge -> (kat, hücre sınırları, adet)
	struct FSinir { int32 Kat = 0; int32 I0 = MAX_int32, J0 = MAX_int32, I1 = MIN_int32, J1 = MIN_int32; int32 Adet = 0; };
	TMap<int32, FSinir> Sinirlar;
	TMap<int32, TArray<FIntVector>> BolgeHucre;   // taşma bölgesi için: bölge -> hücreleri
	for (int32 K = 0; K < NK; ++K)
	{
		for (int32 I = 0; I < NX; ++I)
		{
			for (int32 J = 0; J < NY; ++J)
			{
				const int32 B = Hucreler[(K * NX + I) * NY + J];
				if (B == INDEX_NONE) { continue; }
				BolgeHucre.FindOrAdd(B).Add(FIntVector(I, J, K));
				FSinir& S = Sinirlar.FindOrAdd(B);
				S.Kat = K;
				S.I0 = FMath::Min(S.I0, I); S.I1 = FMath::Max(S.I1, I);
				S.J0 = FMath::Min(S.J0, J); S.J1 = FMath::Max(S.J1, J);
				++S.Adet;
			}
		}
	}

	// Taşma sorgusu için ızgara kopyası + koridor bölgeleri
	GridAdim = A; GridKose = Kose; GridNX = NX; GridNY = NY; GridKatZ = KatZ;
	KoridorBolgeler.Reset();

	Odalar.Reset();
	for (const TPair<int32, FSinir>& P : Sinirlar)
	{
		const FString Ad = H->BolgeAdi(P.Key);
		if (Ad.Contains(TEXT("koridor"), ESearchCase::IgnoreCase)) { KoridorBolgeler.Add(P.Key); }
		if (Ad.IsEmpty() || Ad.Contains(TEXT("koridor")) || P.Value.Adet < 12)
		{
			continue;
		}
		const FSinir& S = P.Value;
		const float Taban = KatZ[S.Kat];
		const float Yukseklik = (S.Kat + 1 < NK) ? FMath::Clamp(KatZ[S.Kat + 1] - Taban, 200.f, 450.f) : 290.f;
		FLanetOda O;
		O.Ad = Ad;
		O.MuhurAdi = Ad + TEXT(" mührü");
		O.Kat = S.Kat;
		if (const TArray<FIntVector>* Hc = BolgeHucre.Find(P.Key)) { O.Hucreler = *Hc; }
		// hücre merkezleri + yarım hücre kenar payı
		O.Kutu = FBox(
			FVector(Kose.X + S.I0 * A - A * 0.5f, Kose.Y + S.J0 * A - A * 0.5f, Taban),
			FVector(Kose.X + S.I1 * A + A * 0.5f, Kose.Y + S.J1 * A + A * 0.5f, Taban + Yukseklik));
		Odalar.Add(O);
		GLanetOdaKutulari.Add(O.MuhurAdi, O.Kutu);
	}

	Kapilar.Reset();
	for (TActorIterator<AActor> It(W); It; ++It)
	{
		if (LanetKapiMi(*It) && !MetinOku(*It, TEXT("GerekliMuhurAdi")).IsEmpty())
		{
			Kapilar.Add(*It);
		}
	}

	bKuruldu = true;
	UE_LOG(LogTemp, Log, TEXT("LanetSistemi: %d oda, %d muhurlu kapi."), Odalar.Num(), Kapilar.Num());
	AskiliklariKur(W, Kapilar);
}

void ULanetSistemi::KapilariOku()
{
	TSet<FString> Muhurlu;
	for (const TWeakObjectPtr<AActor>& K : Kapilar)
	{
		const AActor* A = K.Get();
		if (A && BoolOku(A, TEXT("bMuhurlenmis")))
		{
			Muhurlu.Add(MetinOku(A, TEXT("GerekliMuhurAdi")));
		}
	}
	for (FLanetOda& O : Odalar)
	{
		const bool bYeni = Muhurlu.Contains(O.MuhurAdi);
		if (bYeni && !O.bLanetli)
		{
			UE_LOG(LogTemp, Log, TEXT("LanetSistemi: %s laneti hapsetti."), *O.Ad);
		}
		O.bLanetli = bYeni;
	}
}

void ULanetSistemi::Adim()
{
	if (!bKuruldu)
	{
		Kur();
		if (!bKuruldu) { return; }
	}

	// Test kolaylığı (13.12): oyun açılınca ~4 sn sonra 1. Kat Çocuk Odası kapıları açılır, çantaya mührü gelir.
	{
		static TWeakObjectPtr<UWorld> GTestDunya;
		static float GTestZaman = 0.f;
		static bool GTestTamam = false;
		UWorld* W0 = GetWorld();
		if (GTestDunya.Get() != W0) { GTestDunya = W0; GTestZaman = 0.f; GTestTamam = false; }
		if (!GTestTamam && W0 && CVarLanetAcilisTesti.GetValueOnGameThread() != 0)
		{
			GTestZaman += 0.05f;
			APawn* Pawn = GTestZaman > 4.f ? UGameplayStatics::GetPlayerPawn(W0, 0) : nullptr;
			if (Pawn)
			{
				GTestTamam = true;
				// Yoğun, yavaş dolan yeşil sis ayarları (konsoldan hâlâ ezilebilir).
				struct FSisAyar { const TCHAR* Ad; float Deger; };
				for (const FSisAyar& S : { FSisAyar{TEXT("mahzen.Sis.Yogunluk"), 0.0f}, FSisAyar{TEXT("mahzen.Sis.Hava"), 0.0f},
					FSisAyar{TEXT("mahzen.Sis.Parilti"), 0.30f}, FSisAyar{TEXT("mahzen.Sis.Sure"), 50.0f},
					FSisAyar{TEXT("mahzen.Sis.Isik"), 10.0f} })
				{
					if (IConsoleVariable* CV = IConsoleManager::Get().FindConsoleVariable(S.Ad))
					{
						CV->Set(S.Deger, ECVF_SetByCode);
					}
				}
				int32 Acilan = 0;
				for (const TWeakObjectPtr<AActor>& K : Kapilar)
				{
					AActor* A = K.Get();
					if (A && MetinOku(A, TEXT("GerekliMuhurAdi")).Contains(TEXT("1. Kat Çocuk")) && !BoolOku(A, TEXT("bAcik")))
					{
						// Kilidi gerçekten aç (BeginPlay sıfırlamış olabilir), sonra kapıyı kullan.
						for (const TCHAR* Ad : { TEXT("bKilidiAcildi"), TEXT("TestModu_KilitsizAc") })
						{
							if (const FBoolProperty* P = FindFProperty<FBoolProperty>(A->GetClass(), Ad))
							{
								P->SetPropertyValue_InContainer(A, true);
							}
						}
						const bool bOnce = BoolOku(A, TEXT("bAcik"));
						if (UFunction* F = A->FindFunction(TEXT("KapiyiKullan"))) { A->ProcessEvent(F, nullptr); }
						const bool bSonra = BoolOku(A, TEXT("bAcik"));
						UE_LOG(LogTemp, Log, TEXT("LanetSistemi: acilis testi kapi %s bAcik %d -> %d"), *A->GetName(), bOnce ? 1 : 0, bSonra ? 1 : 0);
						if (bSonra) { ++Acilan; }
					}
				}
				// Oyuncuyu çocuk odasına al (kapının ~150 cm içi) ve laneti hemen başlat (kapı mühürlemeden görülsün).
				for (const FLanetOda& O : Odalar)
				{
					if (!O.Ad.Contains(TEXT("1. Kat Çocuk"))) { continue; }
					FVector Kapi = O.Kutu.GetCenter();
					for (const TWeakObjectPtr<AActor>& K : Kapilar)
					{
						const AActor* A = K.Get();
						if (A && MetinOku(A, TEXT("GerekliMuhurAdi")) == O.MuhurAdi) { Kapi = A->GetActorLocation(); break; }
					}
					const FVector Merkez = O.Kutu.GetCenter();
					const FVector Yon = FVector(Merkez.X - Kapi.X, Merkez.Y - Kapi.Y, 0.f).GetSafeNormal();
					Pawn->SetActorLocation(FVector(Kapi.X + Yon.X * 150.f, Kapi.Y + Yon.Y * 150.f, O.Kutu.Min.Z + 110.f), false, nullptr, ETeleportType::TeleportPhysics);
						// Yeşil Duman: odanın ortasında, zeminde, kendiliğinden başlar (test).
						if (false)   // oda dumanı artık mühür anında çıkıyor; açılış testi yalnız ışınlar
						if (AYesilDuman* D = W0->SpawnActorDeferred<AYesilDuman>(AYesilDuman::StaticClass(),
							FTransform(FRotator::ZeroRotator, FVector(Merkez.X, Merkez.Y, O.Kutu.Min.Z + 4.f)), nullptr, nullptr,
							ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
						{
							D->Parlama = 1.5f;
							D->FinishSpawning(D->GetActorTransform());
						}
					break;
				}
				// (Zorla kaldırıldı: duman yalnız mühür kullanılınca başlar.)
				if (FArrayProperty* AP = UEtkilesimSunucu::CantaOzelligi(Pawn))
				{
					FScriptArrayHelper Dizi(AP, AP->ContainerPtrToValuePtr<void>(Pawn));
					for (const TCHAR* Esya : { TEXT("1. Kat Çocuk Odası mührü"), TEXT("1. Kat çocuk odası anahtarı") })
					{
						const int32 I = Dizi.AddValue();
						CastField<FStrProperty>(AP->Inner)->SetPropertyValue(Dizi.GetRawPtr(I), Esya);
					}
				}
				UE_LOG(LogTemp, Log, TEXT("LanetSistemi: acilis testi — %d cocuk odasi kapisi acildi, canta'ya muhur eklendi."), Acilan);
			}
		}
	}

	// Başlangıç eşyası (14.12): oyun açılınca ~3 sn sonra çantaya 1. Kat Ofis buhurdanı gelir (dünya başına bir kez; istemcide verilmez).
	{
		static TWeakObjectPtr<UWorld> GBasDunya;
		static float GBasZaman = 0.f;
		static bool GBasTamam = false;
		UWorld* W1 = GetWorld();
		if (GBasDunya.Get() != W1) { GBasDunya = W1; GBasZaman = 0.f; GBasTamam = false; }
		if (!GBasTamam && W1 && W1->GetNetMode() != NM_Client)
		{
			GBasZaman += 0.05f;
			APawn* Pw = GBasZaman > 3.f ? UGameplayStatics::GetPlayerPawn(W1, 0) : nullptr;
			if (Pw && UEtkilesimSunucu::CantaOzelligi(Pw))
			{
				for (const FLanetOda& O : Odalar)
				{
					if (O.Ad.StartsWith(TEXT("1. Kat")) && O.Ad.Contains(TEXT("Ofis"), ESearchCase::IgnoreCase))
					{
						// 20.12: kullanıcı isteği: 1. Kat Ofis laneti otomatik çantaya verilmez; diğer lanetler gibi haritada dağıtılır.
						UE_LOG(LogTemp, Log, TEXT("LanetSistemi: baslangic buhurdani cantaya VERILMEDI (haritada dagitilir): %s"), *O.MuhurAdi);
						break;
					}
				}
				GBasTamam = true;
			}
		}
	}

	// Sarf eşyaları (15.12): çakmak 2N, gaz N+3, pil 5N, panzehir 3N (N = oyuncu sayısı). Sunucuda, oyun başına bir kez.
	// Co-op: lobi "Başladı" olunca (oyuncu sayısı kesinleşti); solo: ~3 sn sonra (lobi yok).
	{
		static TWeakObjectPtr<UWorld> GSarfDunya;
		static float GSarfZaman = 0.f;
		static bool GSarfTamam = false;
		UWorld* Ws = GetWorld();
		if (GSarfDunya.Get() != Ws) { GSarfDunya = Ws; GSarfZaman = 0.f; GSarfTamam = false; }
		if (!GSarfTamam && Ws && Ws->GetNetMode() != NM_Client)
		{
			GSarfZaman += 0.05f;
			if (GSarfZaman > 3.f)
			{
				bool bHazir = true;
				for (TActorIterator<ALobiDurumu> It(Ws); It; ++It)
				{
					bHazir = It->OyunBasladiMi();
					break;
				}
				if (bHazir)
				{
					const AGameStateBase* GS = Ws->GetGameState();
					const int32 N = FMath::Max(1, GS ? GS->PlayerArray.Num() : 1);
					bool bYapildi = false;
					for (TActorIterator<AAnahtarDagitici> It(Ws); It; ++It)
					{
						// Kayıttan devam: sarf eşyaları kayıttaki yerlerine kondu, yeniden dağıtılırsa ikiye katlanır.
						if (!UOyunDurumu::SarfKayittanMi(Ws)) { It->SarfEsyalariDagit(N); }
						bYapildi = true;
						break;
					}
					if (!bYapildi)
					{
						UE_LOG(LogTemp, Warning, TEXT("LanetSistemi: AAnahtarDagitici bulunamadi, sarf esyalari konmadi."));
					}
					GSarfTamam = true;
					MuhurlariYereOturt(Ws);
					GHazirDunya = Ws; GHazirZaman = Ws->GetTimeSeconds();
					// Test turu (15.12): bütün sarf eşyaları 1. Kat Çocuk Odası'nın zeminine, ızgara düzeninde dizilir (mahzen.Sarf.CocukOdasi 0 = normal dağılım).
					if (bYapildi && CVarSarfCocukOdasi.GetValueOnGameThread() != 0)
					{
						const FLanetOda* Hedef = nullptr;
						for (const FLanetOda& Od : Odalar)
						{
							if (Od.Ad.Contains(TEXT("1. Kat")) && Od.Ad.Contains(TEXT("Çocuk"))) { Hedef = &Od; break; }
						}
						UClass* AnahtarSinifi = LoadClass<AActor>(nullptr, TEXT("/Game/bm_key.bm_key_C"));
						if (Hedef && AnahtarSinifi)
						{
							TArray<AActor*> Esyalar;
							for (TActorIterator<AActor> It(Ws, AnahtarSinifi); It; ++It)
							{
								if (const FStrProperty* SP = FindFProperty<FStrProperty>(AnahtarSinifi, TEXT("anahtarısmı")))
								{
									if (UEnvanterEkrani::SarfTuru(SP->GetPropertyValue_InContainer(*It)) > 0) { Esyalar.Add(*It); }
								}
							}
							const FVector Mn = Hedef->Kutu.Min + FVector(60.f, 60.f, 0.f);
							const FVector Mx = Hedef->Kutu.Max - FVector(60.f, 60.f, 0.f);
							const float Adim = 45.f;
							const int32 Kol = FMath::Max(1, FMath::FloorToInt((Mx.X - Mn.X) / Adim) + 1);
							const int32 Sat = FMath::Max(1, FMath::FloorToInt((Mx.Y - Mn.Y) / Adim) + 1);
							for (int32 i = 0; i < Esyalar.Num(); ++i)
							{
								const int32 c = i % Kol, r = (i / Kol) % Sat, kat = i / (Kol * Sat);   // dolarsa üst üste ikinci tabaka
								Esyalar[i]->SetActorLocation(FVector(Mn.X + c * Adim, Mn.Y + r * Adim, Hedef->Kutu.Min.Z + 12.f + kat * 18.f), false, nullptr, ETeleportType::TeleportPhysics);
							}
							UE_LOG(LogTemp, Log, TEXT("LanetSistemi: %d sarf esyasi '%s' zeminine dizildi (%d x %d izgara)."), Esyalar.Num(), *Hedef->Ad, Kol, Sat);
						}
						else
						{
							UE_LOG(LogTemp, Warning, TEXT("LanetSistemi: Cocuk Odasi ya da bm_key sinifi bulunamadi, sarf esyalari yerinde kaldi."));
						}
					}
				}
			}
		}
	}

	// Sarf eşyalarının görünümü (mesh/ölçek) her makinede ~1 sn'de bir uygulanır (istemciler, bırakılan eşyalar dahil).
	if ((AdimSayaci % 20) == 11)
	{
		static TWeakObjectPtr<UClass> GAnahtarSinifi;
		UWorld* Wv = GetWorld();
		if (Wv && Wv->GetNetMode() != NM_DedicatedServer)
		{
			if (!GAnahtarSinifi.IsValid())
			{
				GAnahtarSinifi = LoadClass<AActor>(nullptr, TEXT("/Game/bm_key.bm_key_C"));
			}
			if (UClass* AS = GAnahtarSinifi.Get())
			{
				for (TActorIterator<AActor> It(Wv, AS); It; ++It)
				{
					AAnahtarDagitici::SarfEsyaGorunumuUygula(*It);
				}
			}
		}
	}

	// Can çubuğu (15.12): sunucu, her oyuncu pawn'ına can bileşenini ~1 sn'de bir sağlar (çoğaltılır, istemcide kendiliğinden gelir).
	if ((AdimSayaci % 20) == 5)
	{
		UWorld* Wc = GetWorld();
		if (Wc && Wc->GetNetMode() != NM_Client)
		{
			URadyoBileseni::DunyaKur(Wc);
			for (FConstPlayerControllerIterator It = Wc->GetPlayerControllerIterator(); It; ++It)
			{
				if (APawn* Pw = It->IsValid() ? It->Get()->GetPawn() : nullptr)
				{
					UCanBileseni::Sagla(Pw);
					URadyoBileseni::Sagla(Pw);
				}
			}
		}
	}

	// kapıları her 0.25 sn'de bir oku, sisi her adımda (0.05 sn) ilerlet
	if ((AdimSayaci++ % 5) == 0)
	{
		KapilariOku();
		if (GetWorld() && GetWorld()->GetNetMode() == NM_Client) { AskilariEsitle(GetWorld(), Kapilar); }
		// Askılığa bakınca E'nin ne yapacağını ekranda göster.
		UWorld* Wh = GetWorld();
		if (Wh && Wh->GetNetMode() != NM_DedicatedServer)
		{
			if (APawn* Ph = UGameplayStatics::GetPlayerPawn(Wh, 0)) { AskiIpucuGoster(Ph); }
		}
	}

	const float Dt = 0.05f;
	const float Sure = FMath::Max(0.1f, CVarLanetSure.GetValueOnGameThread());
	const bool bEtkin = CVarLanetEtkin.GetValueOnGameThread() != 0;
	const bool bKaynak = CVarLanetKaynak.GetValueOnGameThread() != 0;
	for (FLanetOda& O : Odalar)
	{
		TasmaGuncelle(O, Dt);   // lanetin koridora taşması (can azaltma bölgesi + görsel)
		if (bKaynak)
		{
			// Yeni sistem: sis kaynağı buhurdan; eski oda-geneli sis çıkmaz.
			if (O.Sis.IsValid()) { Kaldir(O); }
			UWorld* W = GetWorld();
			ALanetBuhurdan* B = W ? KaynakBul(W, O.Ad) : nullptr;
			const bool bIster = bEtkin && (O.bLanetli || O.bZorla);
			if (bIster && !B && W)
			{
				KaynakKur(W, O.Ad, O.MuhurAdi, O.Kutu, Kapilar);
			}
			else if (!bIster && B)
			{
				OdaDumaniniSoldur(W, O.Ad);
				if (B->Yaniyor()) { B->Sondur(); }
				else { B->Destroy(); EsikIsiginiSil(W, O.Ad); }
			}
			continue;
		}

		const float Hedef = (bEtkin && (O.bLanetli || O.bZorla)) ? 1.f : 0.f;
		if (FMath::IsNearlyEqual(O.Oran, Hedef) && (Hedef == 0.f || O.Sis.IsValid()))
		{
			if (Hedef > 0.f) { Uygula(O, false); }   // canlı CVar değişikliklerini yakala
			continue;
		}
		O.Oran = FMath::FInterpConstantTo(O.Oran, Hedef, Dt, 1.f / Sure);
		if (O.Oran <= 0.f)
		{
			Kaldir(O);
			continue;
		}
		Uygula(O, !O.Sis.IsValid());
	}
}

void ULanetSistemi::Uygula(FLanetOda& O, bool bIlk)
{
	UWorld* W = GetWorld();
	if (!W) { return; }

	const FVector Merkez = O.Kutu.GetCenter();
	const FVector Yari = O.Kutu.GetExtent();

	if (bIlk || !O.Sis.IsValid())
	{
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ALocalFogVolume* S = W->SpawnActor<ALocalFogVolume>(ALocalFogVolume::StaticClass(), FTransform(Merkez), P);
		if (!S) { return; }
		// Sis hacmi 500 birim yarıçaplı bir küre; odanın kutusuna gerilir.
		const float Taban = ULocalFogVolumeComponent::GetBaseVolumeSize();
		S->SetActorScale3D(FVector(Yari.X / Taban * 1.05f, Yari.Y / Taban * 1.05f, Yari.Z / Taban * 1.1f));
		O.Sis = S;

		const float Isik = CVarLanetIsik.GetValueOnGameThread();
		if (Isik > 0.f)
		{
			APointLight* L = W->SpawnActor<APointLight>(APointLight::StaticClass(),
				FTransform(FVector(Merkez.X, Merkez.Y, O.Kutu.Min.Z + 60.f)), P);
			if (L)
			{
				UPointLightComponent* C = L->PointLightComponent;
				C->SetMobility(EComponentMobility::Movable);
				C->SetCastShadows(false);
				C->SetIntensityUnits(ELightUnits::Candelas);
				C->SetLightColor(LanetSisRengi(5));
				C->SetAttenuationRadius(FMath::Max(Yari.X, Yari.Y) * 1.1f);
				C->SetSourceRadius(80.f);
				C->SetIntensity(0.f);
				O.Isik = L;
			}
		}
	}

	ALocalFogVolume* S = O.Sis.Get();
	ULocalFogVolumeComponent* C = S ? S->GetComponent() : nullptr;
	if (!C) { return; }

	const float E = Yumusat(O.Oran);
	const float HedefSeviye = CVarLanetSeviye.GetValueOnGameThread();
	// Sis yerden yükselir: seviye -1.2'den hedefe çıkar, yoğunluk artar.
	const float Seviye = FMath::Lerp(-1.2f, HedefSeviye, E);
	const float Yog = CVarLanetYogunluk.GetValueOnGameThread() * E;
	const float Hava = CVarLanetHava.GetValueOnGameThread() * E;
	const float Dusus = CVarLanetDusus.GetValueOnGameThread();
	const FLinearColor Parilti = LanetSisRengi(4) * (CVarLanetParilti.GetValueOnGameThread() * E * LanetNefesCarpan());
	const FLinearColor Albedo = LanetSisRengi(3);

	if (!FMath::IsNearlyEqual(C->HeightFogExtinction, Yog, 1e-3f)) { C->SetHeightFogExtinction(Yog); }
	if (!FMath::IsNearlyEqual(C->RadialFogExtinction, Hava, 1e-3f)) { C->SetRadialFogExtinction(Hava); }
	if (!FMath::IsNearlyEqual(C->HeightFogOffset, Seviye, 1e-3f)) { C->SetHeightFogOffset(Seviye); }
	if (!FMath::IsNearlyEqual(C->HeightFogFalloff, Dusus, 0.5f)) { C->SetHeightFogFalloff(Dusus); }
	if (!C->FogAlbedo.Equals(Albedo, 1e-3f)) { C->SetFogAlbedo(Albedo); }
	if (!C->FogEmissive.Equals(Parilti, 1e-4f)) { C->SetFogEmissive(Parilti); }

	if (APointLight* L = O.Isik.Get())
	{
		const float Hedef = CVarLanetIsik.GetValueOnGameThread() * E * LanetNefesCarpan();
		if (!FMath::IsNearlyEqual(L->PointLightComponent->Intensity, Hedef, 1e-3f))
		{
			L->PointLightComponent->SetIntensity(Hedef);
		}
		if (!L->PointLightComponent->GetLightColor().Equals(LanetSisRengi(5), 1e-3f)) { L->PointLightComponent->SetLightColor(LanetSisRengi(5)); }
	}

	// Uzaktaki odanın sisi ve ışığı çizilmez (performans); yaklaşınca geri gelir.
	{
		const float Gorus = CVarLanetGorus.GetValueOnGameThread();
		bool bUzak = false;
		if (Gorus > 0.f)
		{
			FVector Kam = Merkez;
			if (const APlayerController* PCk = W->GetFirstPlayerController())
			{
				if (PCk->PlayerCameraManager) { Kam = PCk->PlayerCameraManager->GetCameraLocation(); }
			}
			const FVector Yk(FMath::Clamp(Kam.X, O.Kutu.Min.X, O.Kutu.Max.X), FMath::Clamp(Kam.Y, O.Kutu.Min.Y, O.Kutu.Max.Y), FMath::Clamp(Kam.Z, O.Kutu.Min.Z, O.Kutu.Max.Z));
			const FVector Fark = Kam - Yk;
			bUzak = FVector(Fark.X, Fark.Y, Fark.Z * 3.f).SizeSquared() > Gorus * Gorus;
		}
		if (S && S->IsHidden() != bUzak) { S->SetActorHiddenInGame(bUzak); }
		if (AActor* Li = O.Isik.Get()) { if (Li->IsHidden() != bUzak) { Li->SetActorHiddenInGame(bUzak); } }
	}
}

void ULanetSistemi::Kaldir(FLanetOda& O)
{
	if (AActor* S = O.Sis.Get()) { S->Destroy(); }
	if (AActor* L = O.Isik.Get()) { L->Destroy(); }
	O.Sis.Reset();
	O.Isik.Reset();
	O.Oran = 0.f;
}

int32 ULanetSistemi::Zorla(const FString& Parca)
{
	if (!bKuruldu) { Kur(); }
	int32 Adet = 0;
	const bool bHepsi = Parca.Equals(TEXT("hepsi"), ESearchCase::IgnoreCase);
	const bool bTemizle = Parca.Equals(TEXT("temizle"), ESearchCase::IgnoreCase);
	for (FLanetOda& O : Odalar)
	{
		if (bTemizle) { if (O.bZorla) { O.bZorla = false; ++Adet; } continue; }
		if (bHepsi || O.Ad.Contains(Parca, ESearchCase::IgnoreCase))
		{
			O.bZorla = !O.bZorla || bHepsi;
			++Adet;
		}
	}
	return Adet;
}

void ULanetSistemi::Dok() const
{
	for (const FLanetOda& O : Odalar)
	{
		UE_LOG(LogTemp, Log, TEXT("Lanet oda: %-24s muhurlu=%d zorla=%d oran=%.2f kutu=%s"),
			*O.Ad, O.bLanetli ? 1 : 0, O.bZorla ? 1 : 0, O.Oran, *O.Kutu.ToString());
	}
}

static FAutoConsoleCommandWithWorldAndArgs GMahzenLanetTestKomutu(
	TEXT("mahzen.LanetTest"),
	TEXT("mahzen.LanetTest <oda adi parcasi | hepsi | temizle> — odayi elle lanetler/geri alir (mühüre dokunmaz). Argumansiz: odalari loga yazar."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda(
		[](const TArray<FString>& Argumanlar, UWorld* W)
	{
		ULanetSistemi* L = W ? W->GetSubsystem<ULanetSistemi>() : nullptr;
		if (!L) { return; }
		if (Argumanlar.Num() == 0) { L->Dok(); return; }
		const int32 N = L->Zorla(FString::Join(Argumanlar, TEXT(" ")));
		UE_LOG(LogTemp, Log, TEXT("mahzen.LanetTest: %d oda etkilendi."), N);
	}));

// 17.12: GirisSekansi'nin kullandığı "harita ve eşyalar hazır mı" kontrolü (başlık değişmesin diye serbest fonksiyon).
bool LanetEsyalarHazirMi(const UWorld* W)
{
	if (!W || W->GetNetMode() == NM_Client) { return true; }
	return GHazirDunya.Get() == W && GHazirZaman >= 0.0 && (W->GetTimeSeconds() - GHazirZaman) > 2.0;
}
