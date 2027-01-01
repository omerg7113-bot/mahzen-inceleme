#include "MahzenHarita.h"

#include "AnahtarDagitici.h"
#include "Engine/Engine.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "EtkilesimSunucu.h"
#include "KapiAcici.h"
#include "LobiDurumu.h"
#include "EsyaEsitleyici.h"
#include "MyCharacter.h"
#include "OyunDurumu.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "MobilyaYoneticisi.h"
#include "GorevSistemi.h"
#include "RahatsizBebek.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Engine/GameViewportClient.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"
#include "UObject/UnrealType.h"
#include "Components/StaticMeshComponent.h"

/** Mühür yalnız mahzende (30.12). Yeni haritalarda kapının mühür parçaları görünmez ama yürüme ağını kesiyor,
 *  kız bulunduğu odadan çıkamıyordu. Kapı her kurulduğunda parçaları tazelediği için editörde değil burada kapatılır. */
static void YeniHaritaMuhurKapat(UWorld* W)
{
	bool bYeni = false;
	for (TActorIterator<ATargetPoint> It(W); It && !bYeni; ++It) { bYeni = It->ActorHasTag(TEXT("YHBaslangic")); }
	if (!bYeni) { return; }
	int32 N = 0;
	for (TActorIterator<AActor> It(W); It; ++It)
	{
		if (!It->GetClass()->GetName().StartsWith(TEXT("bp_kap"))) { continue; }
		TInlineComponentArray<UStaticMeshComponent*> Parcalar(*It);
		for (UStaticMeshComponent* P : Parcalar)
		{
			if (!P->GetName().StartsWith(TEXT("Muhur"))) { continue; }
			P->SetCanEverAffectNavigation(false);
			P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			++N;
		}
	}
	UE_LOG(LogTemp, Display, TEXT("YeniHarita: %d muhur parcasi kapatildi"), N);
}

namespace
{
	/** AnahtarDagitici ile aynı sıra: grup 101..110 (1. kat), 111..120 (2. kat). */
	const TCHAR* GOdaAdlari[10] = {
		TEXT("Depo"), TEXT("Kütüphane"), TEXT("Lavabo"), TEXT("Merdiven"), TEXT("Mutfak"),
		TEXT("Ofis"), TEXT("Salon"), TEXT("Tapınak"), TEXT("Yatak Odası"), TEXT("Çocuk Odası")
	};

	bool HaritaKapiMi(const AActor* A)
	{
		return A && A->GetClass()->GetName().StartsWith(TEXT("bp_kap"));
	}

	bool EsyaMi(const AActor* A)
	{
		if (!A)
		{
			return false;
		}
		const FString S = A->GetClass()->GetName();
		return S.StartsWith(TEXT("bm_key")) || S.StartsWith(TEXT("neckale"));
	}

	FString StrOzellik(const AActor* A, const TCHAR* Ad)
	{
		if (!A)
		{
			return FString();
		}
		if (FStrProperty* P = FindFProperty<FStrProperty>(A->GetClass(), Ad))
		{
			return P->GetPropertyValue_InContainer(A);
		}
		return FString();
	}

	bool HaritaBoolOzellik(const AActor* A, const TCHAR* Ad, bool Varsayilan = false)
	{
		if (!A)
		{
			return Varsayilan;
		}
		if (FBoolProperty* P = FindFProperty<FBoolProperty>(A->GetClass(), Ad))
		{
			return P->GetPropertyValue_InContainer(A);
		}
		return Varsayilan;
	}

	/** Karşılaştırma için: baştaki/sondaki boşluklar atılır, küçük harfe inilir. */
	FString Sadelestir(const FString& Metin)
	{
		return Metin.TrimStartAndEnd().ToLower();
	}

	FString ListeyeCevir(const TArray<FString>& Ogeler)
	{
		FString Sonuc;
		for (int32 i = 0; i < Ogeler.Num(); ++i)
		{
			if (i > 0)
			{
				Sonuc += (i == Ogeler.Num() - 1) ? TEXT(" ve ") : TEXT(", ");
			}
			Sonuc += FString::Printf(TEXT("\"%s\""), *Ogeler[i]);
		}
		return Sonuc;
	}

	/** Oyuncunun envanteri (anahtarcantası dizisi), sadeleştirilmiş adlarla. */
	void EnvanteriOku(APawn* Oyuncu, TSet<FString>& Out)
	{
		if (!Oyuncu)
		{
			return;
		}
		FArrayProperty* Dizi = FindFProperty<FArrayProperty>(Oyuncu->GetClass(), TEXT("anahtarcantası"));
		FStrProperty* Ic = Dizi ? CastField<FStrProperty>(Dizi->Inner) : nullptr;
		if (!Dizi || !Ic)
		{
			return;
		}
		FScriptArrayHelper Yardimci(Dizi, Dizi->ContainerPtrToValuePtr<void>(Oyuncu));
		for (int32 i = 0; i < Yardimci.Num(); ++i)
		{
			Out.Add(Sadelestir(Ic->GetPropertyValue(Yardimci.GetRawPtr(i))));
		}
	}
}

// ===================== kurulum =====================

// ===================== yeni haritalar: gezinti turu (29.12) =====================
static TAutoConsoleVariable<float> CVarHaritaTuru(
	TEXT("mahzen.HaritaTuru"), 0.f,   // 31.12: kapalı; test ederken harita kendiliğinden değişiyordu
	TEXT("Yeni haritalarda (Karakol, Mezbaha, YatiliOkul, Otel) kaç saniyede bir sıradakine geçilsin. 0: geçme. PageDown: hemen geç."),
	ECVF_Default);

static const TCHAR* const GTurHaritalari[] = { TEXT("Karakol"), TEXT("Mezbaha"), TEXT("YatiliOkul"), TEXT("Otel") };
static const TCHAR* const GTurAdlari[] = { TEXT("Karakol"), TEXT("Mezbaha"), TEXT("Yatılı okul"), TEXT("Otel") };

static void YeniHaritaHazirla(UWorld& W)
{
	const FString Ad = UWorld::RemovePIEPrefix(W.GetName());
	int32 Sira = INDEX_NONE;
	for (int32 i = 0; i < 4; ++i) { if (Ad == GTurHaritalari[i]) { Sira = i; } }
	if (Sira == INDEX_NONE) { return; }

	// Bu haritalarda ana menü yok: doğrudan Play'e basılınca kip Menu kalıyor ve bütün etkileşim tuşları yok sayılıyordu.
	UOyunDurumu::ModAyarla(EOyunModu::Oynanis);

#if WITH_EDITOR
	if (W.GetNetMode() != NM_Standalone) { return; }
	TWeakObjectPtr<UWorld> Zayif(&W);
	TSharedRef<bool> Birakildi = MakeShared<bool>(false);
	TSharedRef<TSharedPtr<STextBlock>> Yazi = MakeShared<TSharedPtr<STextBlock>>();
	FTimerHandle T;
	W.GetTimerManager().SetTimer(T, FTimerDelegate::CreateLambda([Zayif, Sira, Birakildi, Yazi]()
	{
		UWorld* D = Zayif.Get();
		const float Sure = CVarHaritaTuru.GetValueOnGameThread();
		const APlayerController* PC = D ? D->GetFirstPlayerController() : nullptr;
		if (!PC) { return; }
		// Tuş geçişten kalma basılıysa ikinci haritayı da atlamasın: önce bırakıldığını gör.
		const bool bBasili = PC->IsInputKeyDown(EKeys::PageDown);
		if (!bBasili) { *Birakildi = true; }
		const float Kalan = Sure - D->GetTimeSeconds();
		const int32 Sonraki = (Sira + 1) % 4;
		const int32 Sn = FMath::Max(0, FMath::CeilToInt(Kalan));
		const FText Metin = FText::FromString(FString::Printf(TEXT("%s    |    Sıradaki: %s  %d:%02d    |    PageDown: hemen geç"),
			GTurAdlari[Sira], GTurAdlari[Sonraki], Sn / 60, Sn % 60));
		if (Sure <= 0.f) {}   // tur kapalı: yazı yok, yalnız PageDown çalışır
		else if (Yazi->IsValid()) { (*Yazi)->SetText(Metin); }
		else if (UGameViewportClient* VC = D->GetGameViewport())
		{
			// Harita değişince motor görünüm penceresindeki bütün bileşenleri kaldırır; her haritada yeniden eklenir.
			VC->AddViewportWidgetContent(SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(FMargin(0.f, 14.f)).Visibility(EVisibility::HitTestInvisible)
				[ SAssignNew(*Yazi, STextBlock).Text(Metin).Font(FCoreStyle::GetDefaultFontStyle("Regular", 13))
					.ColorAndOpacity(FLinearColor(0.75f, 0.75f, 0.68f, 0.85f)).ShadowOffset(FVector2D(1.f, 1.f)) ], 60);
		}
		if ((Sure > 0.f && Kalan <= 0.f) || (bBasili && *Birakildi))
		{
			UE_LOG(LogTemp, Log, TEXT("HaritaTuru: %s -> %s"), GTurHaritalari[Sira], GTurHaritalari[Sonraki]);
			UGameplayStatics::OpenLevel(D, FName(*FString::Printf(TEXT("/Game/FirstPerson/Maps/%s"), GTurHaritalari[Sonraki])));
		}
	}), 0.1f, true);
#endif
}

void UMahzenHaritaAltSistemi::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	if (!InWorld.IsGameWorld())
	{
		return;
	}

	YeniHaritaHazirla(InWorld);

	UOyunSonu::EskisiniTemizle(&InWorld);

	// Co-op: oda kodu / katılanlar / TAMAM ön salonu (zorluk ekranının üstünde).
	ALobiDurumu::Baslat(&InWorld);

	// Çekmece / dolap kapağı / sandık kapağı animasyonları (menü haritasında gerekmez).
	if (!UWorld::RemovePIEPrefix(InWorld.GetName()).Contains(TEXT("AnaMenu")))
	{
		AMobilyaYoneticisi::Kur(&InWorld);
		AGorevYoneticisi::Kur(&InWorld);   // oda görevleri: bayraklar, notlar, şifreler, ipucu yazısı

#if WITH_EDITOR
		if (InWorld.GetNetMode() != NM_Client)
		{
			InWorld.GetTimerManager().SetTimer(OdaTestZamanlayici, this, &UMahzenHaritaAltSistemi::OdaTestUygula, 2.0f, true, 3.0f);
		}
#endif
	}

	// 1 saniye gecikme: bütün aktörler yerleşsin, ama oyuncu daha hiçbir kapıyı
	// açmamış olsun — tarama kapılar KAPALIYKEN yapılmalı.
	InWorld.GetTimerManager().SetTimer(
		KurulumZamanlayici, this, &UMahzenHaritaAltSistemi::BaslangicKurulumu, 1.0f, false);
}

// Oda testi: 17.11 — kullanıcı odaları tek tek gezmek için kapıları açık, kızsız/bebeksiz istedi.
// Yalnız editörde çalışır (paketli oyunda derlenmez). Kapatmak: konsola `mahzen.OdaTestModu 0`.
static TAutoConsoleVariable<int32> CVarOdaTestModu(
	TEXT("mahzen.OdaTestModu"), 0,
	TEXT("1: editörde kapılar kilitsiz (oda oda kontrol). 0: kapalı."),
	ECVF_Default);

static TAutoConsoleVariable<int32> CVarOdaTestKizSil(
	TEXT("mahzen.OdaTestKizSil"), 0,
	TEXT("1: OdaTestModu açıkken kız ve bebek de sahneden kaldırılır. 0: kalır (varsayılan)."),
	ECVF_Default);

void UMahzenHaritaAltSistemi::OdaTestUygula()
{
#if WITH_EDITOR
	UWorld* W = GetWorld();
	if (!W || !W->IsGameWorld() || CVarOdaTestModu.GetValueOnGameThread() == 0)
	{
		return;
	}

	int32 Kapi = 0, Silinen = 0;
	TArray<AActor*> Silinecekler;
	for (TActorIterator<AActor> It(W); It; ++It)
	{
		AActor* A = *It;
		const FString Sinif = A->GetClass()->GetName();
		if (Sinif.StartsWith(TEXT("bp_kap")))
		{
			for (const TCHAR* Ad : { TEXT("TestModu_KilitsizAc"), TEXT("bKilidiAcildi") })
			{
				if (const FBoolProperty* P = FindFProperty<FBoolProperty>(A->GetClass(), Ad))
				{
					P->SetPropertyValue_InContainer(A, true);
				}
			}
			++Kapi;
		}
		else if (CVarOdaTestKizSil.GetValueOnGameThread() != 0 && (Sinif.Contains(TEXT("yurume")) || A->IsA<ARahatsizBebek>()))
		{
			Silinecekler.Add(A);
		}
	}
	for (AActor* A : Silinecekler)
	{
		if (const APawn* P = Cast<APawn>(A))
		{
			if (AController* C = P->GetController())
			{
				C->Destroy();
			}
		}
		A->Destroy();
		++Silinen;
	}
	if (Silinen > 0)
	{
		UE_LOG(LogTemp, Log, TEXT("OdaTestModu: %d kapi kilitsiz, %d aktor (kiz/bebek) kaldirildi"), Kapi, Silinen);
	}
#endif
}

void UMahzenHaritaAltSistemi::OtoKaydet()
{
	UWorld* W = GetWorld();
	if (!W || W->GetNetMode() == NM_Client || UOyunDurumu::Mod() != EOyunModu::Oynanis || UOyunSonu::Aktif())
	{
		return;
	}

	// Oyun bitmişse ya da host ölüyse (izleyici) kaydetme: kayıt ölü pawn'ın konumunu tutardı.
	const APawn* Host = UGameplayStatics::GetPlayerPawn(W, 0);
	if (!Host || !UEtkilesimSunucu::YasayanOyuncular(W).Contains(Host))
	{
		return;
	}

	// Yalnız gerçek oyunda: menü haritasında (ya da menüden oyuna geçiş anında) oyuncu karakteri yok;
	// orada alınan kayıt "DEVAM ET"i menü haritasına götürüp nesneleri siliyordu.
	// Karakterin envanteri (anahtarcant*) ve harita adı birlikte kontrol edilir.
	const FString Harita = UWorld::RemovePIEPrefix(W->GetName());
	if (!Host->GetClass()->GetName().Contains(TEXT("FirstPersonCharacter")) || Harita.Contains(TEXT("AnaMenu"))
		|| UOyunDurumu::BeklemedeMi())
	{
		return;
	}
	UOyunDurumu::Kaydet(W);
}

void UMahzenHaritaAltSistemi::BaslangicKurulumu()
{
	Kur();

	UWorld* W = GetWorld();
	if (!W)
	{
		return;
	}


	// --- çözülemez dağıtımı düzelt -------------------------------------------
	// Anahtar dağıtımı oda düzeyinde çalışıyor, gerçek geometriyle her zaman örtüşmüyor.
	// Taramadan sonra oyun daha başlamadan bitirilemiyorsa, çözülebilir bir dağıtım
	// bulana kadar yeniden dağıt. Kayıttan devam ve istemci durumunda dokunma; sabit
	// tohumda her deneme aynı sonucu verir, boşuna döngüye girme.
	if (W->GetNetMode() != NM_Client && !UOyunDurumu::BeklemedeMi())
	{
		AAnahtarDagitici* Dagitici = nullptr;
		for (TActorIterator<AAnahtarDagitici> It(W); It; ++It)
		{
			Dagitici = *It;
			break;
		}

		EOyunSonuTuru Tur = EOyunSonuTuru::Cikmaz;
		FString Sebep;
		if (Dagitici && Dagitici->bEtkin && Dagitici->Tohum == 0 && KilitlendiMi(Tur, Sebep) && Tur == EOyunSonuTuru::Cikmaz)
		{
			int32 Deneme = 0;
			while (Deneme < 50 && KilitlendiMi(Tur, Sebep))
			{
				Dagitici->YenidenDagit();
				++Deneme;
			}
			UE_LOG(LogTemp, Log, TEXT("MahzenHarita: cozulemez dagitim %d yeniden dagitimla %s"),
				Deneme, KilitlendiMi(Tur, Sebep) ? TEXT("DUZELTILEMEDI") : TEXT("duzeltildi"));
		}
	}

	YeniHaritaMuhurKapat(W);
	if (W->GetNetMode() != NM_Client && !UOyunDurumu::BeklemedeMi()) { YeniHaritaDagit(); }

	// Co-op: anahtar/eşya konumlarını sunucuya göre istemcilere eşitle (herkes aynı yerde görsün).
	AEsyaEsitleyici::Baslat(W);

	// Ana menüden "DEVAM ET" ile girildiyse kaydı şimdi uygula: anahtar
	// dağıtımı (PostInitializeComponents) ve bm_key'lerin kendi ışınlanması
	// (BeginPlay) bitmiş oluyor, yani üzerine yazmak güvenli.
	if (UOyunDurumu::BeklemedeMi())
	{
		UOyunDurumu::Uygula(W);
	}

	if (W->GetNetMode() != NM_Client)
	{
		W->GetTimerManager().SetTimer(OtoKayitZamanlayici, this, &UMahzenHaritaAltSistemi::OtoKaydet, 120.0f, true);   // 45 sn'de bir tüm nesneleri gezip diske yazmak takılma yapıyordu
	}

	// --- kıza kapı açma yeteneği tak ----------------------------------------
	// bp_kapı'yı yalnızca oyuncu açabiliyor (KapiyiKullan ilk düğümde
	// BP_FirstPersonCharacter'a cast ediyor). Kız kapalı kapıya dayanıp
	// kalıyordu; bu bileşen oyuncunun kilidini açtığı kapıları ona açtırıyor.
	int32 Takilan = 0;
	for (TActorIterator<AMyCharacter> It(W); It; ++It)
	{
		AMyCharacter* Kiz = *It;
		if (!Kiz || Kiz->FindComponentByClass<UKapiAcici>())
		{
			continue;
		}
		UKapiAcici* Acici = NewObject<UKapiAcici>(Kiz, UKapiAcici::StaticClass(), TEXT("KapiAcici"));
		if (Acici)
		{
			Acici->RegisterComponent();
			Kiz->AddInstanceComponent(Acici);
			++Takilan;
		}
	}
	if (Takilan > 0)
	{
		UE_LOG(LogTemp, Log, TEXT("MahzenHarita: %d karaktere KapiAcici takildi"), Takilan);
	}

	// --- oyun daha başlamadan bitirilemez mi? -------------------------------
	// Anahtar dağıtımı bazı tohumlarda çözülemez çıkıyor. Bunu burada bir kez
	// ölçüp işaretliyoruz; sonra ilk mühürde sahte "çıkmaza girdin" basmıyoruz.
	EOyunSonuTuru Tur = EOyunSonuTuru::Cikmaz;
	FString Sebep;
	if (KilitlendiMi(Tur, Sebep) && Tur == EOyunSonuTuru::Cikmaz)
	{
		bBaslangictaKilitli = true;
		UE_LOG(LogTemp, Error,
			TEXT("MahzenHarita: BU TOHUM BASLANGICTA BITIRILEMEZ (anahtar dagitimi). Cikmaz ekrani bastirilacak.\n%s"),
			*Sebep);
	}

	// Kapı/bölge/eşya dökümü (teşhis): hangi kapı hangi bölgeleri bağlıyor, eşyalar nerede.
	Dok();
}

bool KasetYeriMi(const FVector& P);   // KasetIzleyici.cpp
void UMahzenHaritaAltSistemi::YeniHaritaDagit()
{
	UWorld* W = GetWorld();
	if (!W || !bHazir) { return; }

	TMap<int32, TArray<FVector>> Yerler;   // bölge -> boş eşya yerleri
	int32 Baslangic = INDEX_NONE;
	for (TActorIterator<ATargetPoint> It(W); It; ++It)
	{
		if (It->ActorHasTag(TEXT("YHBaslangic"))) { Baslangic = BolgeNo(It->GetActorLocation()); }
		if (!It->ActorHasTag(TEXT("YHYer"))) { continue; }
		if (W->GetMapName().EndsWith(TEXT("Karakol")) && KasetYeriMi(It->GetActorLocation())) { continue; }
		const int32 B = BolgeNo(It->GetActorLocation());
		if (B != INDEX_NONE) { Yerler.FindOrAdd(B).Add(It->GetActorLocation()); }
	}
	if (Yerler.Num() == 0 || Baslangic == INDEX_NONE) { return; }   // ev haritası: AAnahtarDagitici dağıtır

	TMap<FString, AActor*> Anahtarlar, Lanetler;
	for (TActorIterator<AActor> It(W); It; ++It)
	{
		if (!EsyaMi(*It)) { continue; }
		const FString Ad = Sadelestir(StrOzellik(*It, TEXT("anahtarısmı")));
		if (Ad.IsEmpty()) { continue; }
		(Ad.Contains(TEXT("mühr")) ? Lanetler : Anahtarlar).Add(Ad, *It);
	}

	FRandomStream Zar(FMath::Rand());
	TSet<int32> Acik;
	TArray<int32> Sira;   // açılma sırası: yeni açılan bölge sonda
	TSet<FString> Elde;
	Acik.Add(Baslangic); Sira.Add(Baslangic);
	auto Genislet = [&]()
	{
		for (bool bDegisti = true; bDegisti;)
		{
			bDegisti = false;
			for (const FMahzenKapiKaydi& K : KapiListesi)
			{
				if (K.BolgeA == INDEX_NONE || K.BolgeB == INDEX_NONE || Acik.Contains(K.BolgeA) == Acik.Contains(K.BolgeB)) { continue; }
				if (K.Aktor.IsValid() && !K.Anahtar.IsEmpty() && !Elde.Contains(Sadelestir(K.Anahtar))) { continue; }
				const int32 Yeni = Acik.Contains(K.BolgeA) ? K.BolgeB : K.BolgeA;
				Acik.Add(Yeni); Sira.Add(Yeni); bDegisti = true;
			}
		}
	};
	// Yer seçimi: yarı yarıya son açılan üç bölgeden biri (ilerleme hissi), yoksa açık olan herhangi biri (geri dönüş).
	auto Koy = [&](AActor* A) -> bool
	{
		TArray<int32> Aday;
		const bool bSon = Zar.FRand() < 0.5f;
		for (int32 Tur = 0; Tur < 2 && Aday.Num() == 0; ++Tur)
		{
			for (int32 i = 0; i < Sira.Num(); ++i)
			{
				const TArray<FVector>* Y = Yerler.Find(Sira[i]);
				if (Y && Y->Num() > 0 && (Tur == 1 || !bSon || i >= Sira.Num() - 3)) { Aday.Add(Sira[i]); }
			}
		}
		if (!A || Aday.Num() == 0) { return false; }
		TArray<FVector>& Y = Yerler[Aday[Zar.RandHelper(Aday.Num())]];
		const int32 N = Zar.RandHelper(Y.Num());
		A->SetActorLocation(Y[N], false, nullptr, ETeleportType::TeleportPhysics);
		UE_LOG(LogTemp, Log, TEXT("YeniHaritaDagit: %s -> %s"), *StrOzellik(A, TEXT("anahtarısmı")), *BolgeAdi(BolgeNo(Y[N])));
		Y.RemoveAtSwap(N);
		return true;
	};

	Genislet();
	int32 Konan = 0;
	while (true)
	{
		TArray<FString> Sinir;   // şu an önünde durulan kilitli kapıların anahtarları
		for (const FMahzenKapiKaydi& K : KapiListesi)
		{
			if (K.BolgeA == INDEX_NONE || K.BolgeB == INDEX_NONE || Acik.Contains(K.BolgeA) == Acik.Contains(K.BolgeB)) { continue; }
			const FString Ad = Sadelestir(K.Anahtar);
			if (!Elde.Contains(Ad) && Anahtarlar.Contains(Ad)) { Sinir.AddUnique(Ad); }
		}
		if (Sinir.Num() == 0) { break; }
		const FString Ad = Sinir[Zar.RandHelper(Sinir.Num())];
		if (!Koy(Anahtarlar[Ad])) { break; }
		++Konan;
		Elde.Add(Ad);
		Genislet();
	}
	int32 Artan = 0;
	for (const TPair<FString, AActor*>& A : Anahtarlar) { if (!Elde.Contains(A.Key)) { Koy(A.Value) ? ++Konan : ++Artan; } }
	int32 Lanet = 0;
	for (const TPair<FString, AActor*>& L : Lanetler) { Koy(L.Value) ? ++Lanet : ++Artan; }

	int32 Kapali = 0;
	for (int32 B = 0; B < BolgeAdlari.Num(); ++B) { if (Yerler.Contains(B) && !Acik.Contains(B)) { ++Kapali; } }
	UE_LOG(LogTemp, Log, TEXT("YeniHaritaDagit: %d anahtar, %d lanet kondu; yersiz %d, ulasilamayan oda %d"), Konan, Lanet, Artan, Kapali);
}

void UMahzenHaritaAltSistemi::Kur()
{
	if (bHazir)
	{
		return;
	}

	UWorld* W = GetWorld();
	if (!W || !W->IsGameWorld())
	{
		return;
	}

	const double T0 = FPlatformTime::Seconds();

	// --- 1) kapıları ve hedef noktalarını topla ------------------------------
	TArray<AActor*> Kapilar;
	TArray<TPair<int32, FVector>> Noktalar;
	// Yeni haritalar (30.12): oda adı ve merdiven bağı haritadaki işaretlerden okunur ("YHOda|Sorgu odası", "YHMerdiven|A").
	TArray<TPair<FString, FVector>> OdaIsaretleri;
	TMap<FString, TArray<FVector>> MerdivenIsaretleri;

	for (TActorIterator<AActor> It(W); It; ++It)
	{
		AActor* A = *It;
		if (!A)
		{
			continue;
		}
		if (HaritaKapiMi(A))
		{
			Kapilar.Add(A);
			continue;
		}
		if (const ATargetPoint* TP = Cast<ATargetPoint>(A))
		{
			const FVector L = TP->GetActorLocation();
			if (FMath::Abs(L.Z) > 10000.0f)
			{
				continue;   // bm_key tarafından tüketilip uzağa taşınmış nokta
			}
			for (const FName& Etiket : TP->Tags)
			{
				const FString S = Etiket.ToString();
				if (S.StartsWith(TEXT("YHOda|"))) { OdaIsaretleri.Emplace(S.RightChop(6), L); }
				else if (S.StartsWith(TEXT("YHMerdiven|"))) { MerdivenIsaretleri.FindOrAdd(S.RightChop(11)).Add(L); }
				if (S.StartsWith(TEXT("AnahtarKatman|")))
				{
					const int32 G = FCString::Atoi(*S.RightChop(14));
					if (G == 1 || (G >= 101 && G <= 122))
					{
						Noktalar.Add(TPair<int32, FVector>(G, L));
					}
				}
			}
		}
	}

	if (Kapilar.Num() == 0)
	{
		return;   // ana menü haritası gibi kapısız seviyelerde iş yok
	}

	// --- 2) sınırlar ve katlar ----------------------------------------------
	FVector2D EnAz(FLT_MAX, FLT_MAX);
	FVector2D EnCok(-FLT_MAX, -FLT_MAX);
	TArray<float> Zler;

	auto SinirEkle = [&EnAz, &EnCok](const FVector& L)
	{
		EnAz.X = FMath::Min(EnAz.X, L.X);
		EnAz.Y = FMath::Min(EnAz.Y, L.Y);
		EnCok.X = FMath::Max(EnCok.X, L.X);
		EnCok.Y = FMath::Max(EnCok.Y, L.Y);
	};

	for (const AActor* A : Kapilar)
	{
		const FVector L = A->GetActorLocation();
		SinirEkle(L);
		Zler.Add(L.Z);
	}
	for (const TPair<int32, FVector>& N : Noktalar)
	{
		SinirEkle(N.Value);
	}

	// Kapısı uzakta olan büyük odalar ızgaranın dışında kalıp "bina dışı" sayılmasın.
	for (const TPair<FString, FVector>& O : OdaIsaretleri) { SinirEkle(O.Value); }

	EnAz -= FVector2D(400.0f, 400.0f);
	EnCok += FVector2D(400.0f, 400.0f);

	Zler.Sort();
	KatZ.Reset();
	{
		float Toplam = Zler[0];
		int32 Adet = 1;
		for (int32 i = 1; i <= Zler.Num(); ++i)
		{
			const bool bYeniKume = (i == Zler.Num()) || (Zler[i] - Zler[i - 1] > 150.0f);
			if (bYeniKume)
			{
				KatZ.Add(Toplam / Adet);
				if (i < Zler.Num())
				{
					Toplam = Zler[i];
					Adet = 1;
				}
			}
			else
			{
				Toplam += Zler[i];
				++Adet;
			}
		}
	}

	Kose = EnAz;
	NX = FMath::CeilToInt((EnCok.X - EnAz.X) / Adim) + 1;
	NY = FMath::CeilToInt((EnCok.Y - EnAz.Y) / Adim) + 1;
	const int32 NK = KatZ.Num();

	// --- 3) hücre doluluk testi ---------------------------------------------
	FCollisionQueryParams Sorgu(SCENE_QUERY_STAT(MahzenIzgara), false);
	const FCollisionShape HucreKuresi = FCollisionShape::MakeSphere(28.0f);
	const FCollisionShape KenarKuresi = FCollisionShape::MakeSphere(26.0f);
	const FName PawnProfili(TEXT("Pawn"));

	const int32 ToplamHucre = NK * NX * NY;
	TArray<uint8> Bos;
	Bos.Init(0, ToplamHucre);

	auto Dizin = [this](int32 K, int32 I, int32 J) { return (K * NX + I) * NY + J; };
	auto Merkez = [this](int32 K, int32 I, int32 J)
	{
		return FVector(Kose.X + I * Adim, Kose.Y + J * Adim, KatZ[K] + ProbeYukseklik);
	};

	for (int32 K = 0; K < NK; ++K)
	{
		for (int32 I = 0; I < NX; ++I)
		{
			for (int32 J = 0; J < NY; ++J)
			{
				const FVector P = Merkez(K, I, J);
				const bool bDolu = W->OverlapBlockingTestByProfile(
					P, FQuat::Identity, PawnProfili, HucreKuresi, Sorgu);
				Bos[Dizin(K, I, J)] = bDolu ? 0 : 1;
			}
		}
	}

	// --- 4) bağlı bileşenler (bölgeler) --------------------------------------
	Hucreler.Init(INDEX_NONE, ToplamHucre);
	TArray<int32> BolgeKat;
	TArray<int32> Yigin;

	auto KomsuGecilir = [&](int32 K, int32 I1, int32 J1, int32 I2, int32 J2)
	{
		if (I2 < 0 || J2 < 0 || I2 >= NX || J2 >= NY)
		{
			return false;
		}
		if (!Bos[Dizin(K, I2, J2)])
		{
			return false;
		}
		return !W->SweepTestByProfile(Merkez(K, I1, J1), Merkez(K, I2, J2),
			FQuat::Identity, PawnProfili, KenarKuresi, Sorgu);
	};

	int32 BolgeSayisi = 0;
	for (int32 K = 0; K < NK; ++K)
	{
		for (int32 I = 0; I < NX; ++I)
		{
			for (int32 J = 0; J < NY; ++J)
			{
				const int32 D = Dizin(K, I, J);
				if (!Bos[D] || Hucreler[D] != INDEX_NONE)
				{
					continue;
				}

				const int32 Bolge = BolgeSayisi++;
				BolgeKat.Add(K);
				Hucreler[D] = Bolge;
				Yigin.Reset();
				Yigin.Add(D);

				while (Yigin.Num() > 0)
				{
					const int32 Su = Yigin.Pop(EAllowShrinking::No);
					const int32 SuJ = Su % NY;
					const int32 SuI = (Su / NY) % NX;

					const int32 DI[4] = { 1, -1, 0, 0 };
					const int32 DJ[4] = { 0, 0, 1, -1 };
					for (int32 n = 0; n < 4; ++n)
					{
						const int32 I2 = SuI + DI[n];
						const int32 J2 = SuJ + DJ[n];
						if (!KomsuGecilir(K, SuI, SuJ, I2, J2))
						{
							continue;
						}
						const int32 D2 = Dizin(K, I2, J2);
						if (Hucreler[D2] == INDEX_NONE)
						{
							Hucreler[D2] = Bolge;
							Yigin.Add(D2);
						}
					}
				}
			}
		}
	}

	// 25.12: duvar boşluğu ve eşya arasında kapalı kalan 1-4 hücrelik cepler bölge DEĞİLDİR. Bir eşyaya en yakın
	// hücre böyle bir cepse eşya "koridorda, ulaşılamaz" sayılıyor, oyun başlarken 50 kez boşuna yeniden dağıtılıp
	// yaklaşık bir dakika donuyordu. Cep hücreleri dolu sayılır; eşya en yakın gerçek odaya yazılır. (Asansör 6 hücre, kalır.)
	{
		TArray<int32> Boy;
		Boy.Init(0, BolgeSayisi);
		for (const int32 B : Hucreler)
		{
			if (B != INDEX_NONE) { ++Boy[B]; }
		}
		for (int32& B : Hucreler)
		{
			if (B != INDEX_NONE && Boy[B] <= 4) { B = INDEX_NONE; }
		}
	}

	// --- 5) bölge adları ------------------------------------------------------
	BolgeAdlari.Reset();
	BolgeAdlari.SetNum(BolgeSayisi);

	TMap<int32, TMap<int32, int32>> Oylar;   // bölge -> (grup -> adet)
	for (const TPair<int32, FVector>& N : Noktalar)
	{
		const int32 B = EnYakinBolge(N.Value, 3);
		if (B != INDEX_NONE)
		{
			Oylar.FindOrAdd(B).FindOrAdd(N.Key)++;
		}
	}

	// 11.12: ızgaranın kenarına değen bölge evin DIŞIDIR. Eskiden pencere/duvar
	// dibindeki Mutfak hedef noktaları oy verip evin dışını "1./2. Kat Mutfak"
	// yapıyordu (bütün evi kaplayan sahte bir oda). Dışarıya oda adı verilmez.
	TSet<int32> DisBolgeler;
	for (int32 K = 0; K < KatZ.Num(); ++K)
	{
		for (int32 I = 0; I < NX; ++I)
		{
			for (int32 J = 0; J < NY; ++J)
			{
				if (I != 0 && J != 0 && I != NX - 1 && J != NY - 1) { continue; }
				const int32 B = Hucreler[Dizin(K, I, J)];
				if (B != INDEX_NONE) { DisBolgeler.Add(B); }
			}
		}
	}

	for (int32 B = 0; B < BolgeSayisi; ++B)
	{
		if (DisBolgeler.Contains(B))
		{
			BolgeAdlari[B] = FString::Printf(TEXT("%d. kat dış koridoru"), BolgeKat[B] + 1);
			continue;
		}
		int32 EnIyiGrup = INDEX_NONE;
		int32 EnIyiAdet = 0;
		if (const TMap<int32, int32>* Kutu = Oylar.Find(B))
		{
			for (const TPair<int32, int32>& O : *Kutu)
			{
				if (O.Value > EnIyiAdet)
				{
					EnIyiAdet = O.Value;
					EnIyiGrup = O.Key;
				}
			}
		}

		if (EnIyiGrup == 121 || EnIyiGrup == 122)
		{
			BolgeAdlari[B] = FString::Printf(TEXT("%d. Kat Güvenlik Odası"), EnIyiGrup - 120);
		}
		else if (EnIyiGrup >= 101 && EnIyiGrup <= 120)
		{
			const int32 Kat = (EnIyiGrup <= 110) ? 1 : 2;
			BolgeAdlari[B] = FString::Printf(TEXT("%d. Kat %s"), Kat, GOdaAdlari[(EnIyiGrup - 101) % 10]);
		}
		else
		{
			BolgeAdlari[B] = FString::Printf(TEXT("%d. kat koridoru"), BolgeKat[B] + 1);
		}
	}

	// Eşya bir odayı birkaç bölgeye bölebilir: işaretin düştüğü her bölge odanın adını alır.
	for (const TPair<FString, FVector>& O : OdaIsaretleri)
	{
		const int32 B = EnYakinBolge(O.Value, 3);
		if (B != INDEX_NONE && (!DisBolgeler.Contains(B) || O.Key.StartsWith(TEXT("Dış avlu")))) { BolgeAdlari[B] = O.Key; }   // 31.12: avlu ızgara kenarına değer ama dışarı sayılmaz
	}

	// --- 6) kapıların bağladığı bölgeler -------------------------------------
	KapiListesi.Reset();
	for (AActor* A : Kapilar)
	{
		FMahzenKapiKaydi Kayit;
		Kayit.Aktor = A;
		Kayit.Anahtar = StrOzellik(A, TEXT("gerekenanahtar"));
		Kayit.Muhur = StrOzellik(A, TEXT("GerekliMuhurAdi"));

		// Kapı pivotu menteşede; açıklığın ortası ileri yönde ~52 cm.
		const FVector Orta = A->GetActorLocation() + A->GetActorForwardVector() * 52.0f;
		const FVector Sag = A->GetActorRightVector();
		const float Mesafeler[4] = { 80.0f, 110.0f, 140.0f, 170.0f };
		for (float M : Mesafeler)
		{
			if (Kayit.BolgeA == INDEX_NONE)
			{
				Kayit.BolgeA = EnYakinBolge(Orta + Sag * M, 2);
			}
			if (Kayit.BolgeB == INDEX_NONE)
			{
				Kayit.BolgeB = EnYakinBolge(Orta - Sag * M, 2);
			}
		}

		KapiListesi.Add(Kayit);
	}

	// Merdiven bağı: ızgara kat kat kurulduğu için merdiven boşluğu kenar
	// üretmiyor. Katlar arası geçiş merdiven odalarının içinden olduğundan
	// "k. Kat Merdiven" ile "(k+1). Kat Merdiven" bölgelerini anahtarsız bir
	// kenarla birleştiriyoruz.
	// Ada bakmak güvenilmez: 1. katta merdiven koridorun İÇİNDE kaldığı için o
	// bölge "1. kat koridoru" adını alıyor, "1. Kat Merdiven" hiç oluşmuyor ve
	// bağ kurulamıyordu (PIE'de ölçüldü: bütün 1. kat ulaşılamaz görünüp ilk
	// mühürde sahte game over geliyordu). Bu yüzden önce merdiven hedef
	// NOKTALARININ düştüğü bölgeye bakıyoruz (grup 101+3 = 104, 111+3 = 114),
	// ada ancak yedek olarak düşüyoruz.
	const int32 MerdivenIndeksi = 3;   // GOdaAdlari icindeki sira
	for (const TPair<FString, TArray<FVector>>& M : MerdivenIsaretleri)
	{
		for (int32 i = 1; i < M.Value.Num(); ++i)
		{
			FMahzenKapiKaydi Bag;   // Aktor boş = serbest geçiş
			Bag.BolgeA = EnYakinBolge(M.Value[0], 3);
			Bag.BolgeB = EnYakinBolge(M.Value[i], 3);
			if (Bag.BolgeA != INDEX_NONE && Bag.BolgeB != INDEX_NONE && Bag.BolgeA != Bag.BolgeB) { KapiListesi.Add(Bag); }
			else { UE_LOG(LogTemp, Warning, TEXT("MahzenHarita: merdiven '%s' baglanamadi (%d/%d)"), *M.Key, Bag.BolgeA, Bag.BolgeB); }
		}
	}
	for (int32 Kat = 1; MerdivenIsaretleri.Num() == 0 && Kat < KatZ.Num(); ++Kat)
	{
		const int32 AltGrup = 101 + MerdivenIndeksi + (Kat - 1) * 10;
		const int32 UstGrup = AltGrup + 10;
		int32 AltB = INDEX_NONE;
		int32 UstB = INDEX_NONE;
		for (const TPair<int32, FVector>& N : Noktalar)
		{
			if (N.Key == AltGrup && AltB == INDEX_NONE)
			{
				AltB = EnYakinBolge(N.Value, 3);
			}
			else if (N.Key == UstGrup && UstB == INDEX_NONE)
			{
				UstB = EnYakinBolge(N.Value, 3);
			}
		}

		const FString Alt = FString::Printf(TEXT("%d. Kat Merdiven"), Kat);
		const FString Ust = FString::Printf(TEXT("%d. Kat Merdiven"), Kat + 1);
		if (AltB == INDEX_NONE)
		{
			AltB = BolgeAdlari.IndexOfByKey(Alt);
		}
		if (UstB == INDEX_NONE)
		{
			UstB = BolgeAdlari.IndexOfByKey(Ust);
		}

		if (AltB != INDEX_NONE && UstB != INDEX_NONE && AltB != UstB)
		{
			FMahzenKapiKaydi Bag;   // Aktor boş = serbest geçiş
			Bag.BolgeA = AltB;
			Bag.BolgeB = UstB;
			KapiListesi.Add(Bag);
			UE_LOG(LogTemp, Log, TEXT("MahzenHarita: merdiven bagi %s <-> %s"),
				*BolgeAdlari[AltB], *BolgeAdlari[UstB]);
		}
		else
		{
			UE_LOG(LogTemp, Warning,
				TEXT("MahzenHarita: merdiven bagi kurulamadi (kat %d-%d, grup %d/%d, bolge %d/%d)"),
				Kat, Kat + 1, AltGrup, UstGrup, AltB, UstB);
		}
	}

	bHazir = true;

	UE_LOG(LogTemp, Log,
		TEXT("MahzenHarita: %d kat, %dx%d izgara, %d bolge, %d kapi (%.0f ms)"),
		NK, NX, NY, BolgeSayisi, KapiListesi.Num(), (FPlatformTime::Seconds() - T0) * 1000.0);
}

// ===================== sorgular =====================

int32 UMahzenHaritaAltSistemi::HucreBolgesi(int32 Kat, int32 I, int32 J) const
{
	if (Kat < 0 || Kat >= KatZ.Num() || I < 0 || J < 0 || I >= NX || J >= NY)
	{
		return INDEX_NONE;
	}
	return Hucreler[(Kat * NX + I) * NY + J];
}

int32 UMahzenHaritaAltSistemi::EnYakinBolge(const FVector& Konum, int32 AramaYaricapi) const
{
	if (KatZ.Num() == 0 || Hucreler.Num() == 0)
	{
		return INDEX_NONE;
	}

	int32 Kat = 0;
	float EnIyiFark = FLT_MAX;
	for (int32 K = 0; K < KatZ.Num(); ++K)
	{
		const float Fark = FMath::Abs(Konum.Z - KatZ[K]);
		if (Fark < EnIyiFark)
		{
			EnIyiFark = Fark;
			Kat = K;
		}
	}

	const int32 I0 = FMath::RoundToInt((Konum.X - Kose.X) / Adim);
	const int32 J0 = FMath::RoundToInt((Konum.Y - Kose.Y) / Adim);

	int32 Sonuc = INDEX_NONE;
	int32 EnIyiUzaklik = MAX_int32;
	for (int32 DI = -AramaYaricapi; DI <= AramaYaricapi; ++DI)
	{
		for (int32 DJ = -AramaYaricapi; DJ <= AramaYaricapi; ++DJ)
		{
			const int32 B = HucreBolgesi(Kat, I0 + DI, J0 + DJ);
			if (B == INDEX_NONE)
			{
				continue;
			}
			const int32 U = DI * DI + DJ * DJ;
			if (U < EnIyiUzaklik)
			{
				EnIyiUzaklik = U;
				Sonuc = B;
			}
		}
	}
	return Sonuc;
}

int32 UMahzenHaritaAltSistemi::BolgeNo(const FVector& Konum) const
{
	return EnYakinBolge(Konum, 3);
}

void UMahzenHaritaAltSistemi::KomsuBolgeler(int32 Bolge, TArray<int32>& Out) const
{
	for (const FMahzenKapiKaydi& K : KapiListesi)
	{
		if (K.BolgeA == INDEX_NONE || K.BolgeB == INDEX_NONE)
		{
			continue;
		}
		if (K.BolgeA == Bolge)
		{
			Out.AddUnique(K.BolgeB);
		}
		else if (K.BolgeB == Bolge)
		{
			Out.AddUnique(K.BolgeA);
		}
	}
}

FString UMahzenHaritaAltSistemi::BolgeAdi(int32 Bolge) const
{
	return BolgeAdlari.IsValidIndex(Bolge) ? BolgeAdlari[Bolge] : FString(TEXT("bilinmeyen yer"));
}

void UMahzenHaritaAltSistemi::EsyalariTopla(TArray<FMahzenEsya>& Out) const
{
	UWorld* W = GetWorld();
	if (!W)
	{
		return;
	}

	for (TActorIterator<AActor> It(W); It; ++It)
	{
		AActor* A = *It;
		if (!EsyaMi(A))
		{
			continue;
		}
		const FString Ad = StrOzellik(A, TEXT("anahtarısmı"));
		if (Ad.IsEmpty())
		{
			continue;
		}
		FMahzenEsya Esya;
		Esya.Ad = Ad;
		Esya.Bolge = BolgeNo(A->GetActorLocation());
		Out.Add(Esya);
	}
}

// ===================== kilit analizi =====================

// Tanı (mahzen.DagitimSim): son kilit analizinde karar verildi mi ve hangi eşyalara ulaşılamadı.
bool GMahzenKilitKararVerildi = false;
TArray<FString> GMahzenSonUlasilamayan;

bool UMahzenHaritaAltSistemi::KilitlendiMi(EOyunSonuTuru& OutTur, FString& OutSebep)
{
	UWorld* W = GetWorld();
	if (!W || !bHazir)
	{
		return false;
	}

	// Çok oyunculu: oyun ancak yaşayan HİÇBİR oyuncu bitiremiyorsa bitirilemez sayılır.
	// Anahtarlar bırakılıp devredilebildiği için envanter yaşayanların birleşimidir.
	const TArray<APawn*> Yasayanlar = UEtkilesimSunucu::YasayanOyuncular(W);
	if (Yasayanlar.Num() == 0)
	{
		return false;
	}

	TSet<FString> Birlesik;
	for (APawn* P : Yasayanlar)
	{
		EnvanteriOku(P, Birlesik);
	}

	bool bIlk = true;
	for (APawn* P : Yasayanlar)
	{
		EOyunSonuTuru Tur = EOyunSonuTuru::Cikmaz;
		FString Sebep;
		if (!KilitlendiMiOyuncu(P, Birlesik, Tur, Sebep))
		{
			return false;   // en az bir oyuncunun çıkış yolu var
		}
		if (bIlk)
		{
			OutTur = Tur;
			OutSebep = Sebep;
			bIlk = false;
		}
	}
	return !bIlk;
}

bool UMahzenHaritaAltSistemi::KilitlendiMiOyuncu(APawn* Oyuncu, const TSet<FString>& BirlesikEnvanter,
	EOyunSonuTuru& OutTur, FString& OutSebep)
{
	UWorld* W = GetWorld();
	if (!W || !bHazir || !Oyuncu)
	{
		return false;
	}

	const int32 Baslangic = BolgeNo(Oyuncu->GetActorLocation());
	if (Baslangic == INDEX_NONE)
	{
		return false;   // oyuncuyu ızgarada bulamadıysak karar verme
	}

	// --- emniyet kontrolleri -------------------------------------------------
	// Yanlış bir "oyun bitti" kararı, kaçırılmış bir soft lock'tan çok daha kötü.
	// Harita taraması şüpheliyse hiç karar verme.

	// 1) Oyuncunun bölgesi hiçbir kapıya komşu değilse ızgara onu yanlış yere
	//    oturtmuş demektir (mühürleme anında oyuncu her zaman bir kapının yanında).
	bool bBolgeTanidik = false;
	for (const FMahzenKapiKaydi& K : KapiListesi)
	{
		if (K.BolgeA == Baslangic || K.BolgeB == Baslangic)
		{
			bBolgeTanidik = true;
			break;
		}
	}
	if (!bBolgeTanidik)
	{
		UE_LOG(LogTemp, Warning, TEXT("MahzenHarita: oyuncunun bolgesi (%d) hicbir kapiya komsu degil, kilit kontrolu atlandi"), Baslangic);
		return false;
	}

	// 2) Adlandırılmış oda sayısı, seviyedeki benzersiz mühür sayısının altındaysa
	//    tarama odaları parçalamış olabilir; bu da sahte kilit üretir.
	{
		int32 OdaBolgesi = 0;
		for (const FString& Ad : BolgeAdlari)
		{
			if (Ad.Contains(TEXT(". Kat ")) || (!Ad.IsEmpty() && !Ad.Contains(TEXT("koridor"))))
			{
				++OdaBolgesi;
			}
		}
		TSet<FString> Muhurler;
		for (const FMahzenKapiKaydi& K : KapiListesi)
		{
			if (!K.Muhur.IsEmpty())
			{
				Muhurler.Add(K.Muhur);
			}
		}
		if (OdaBolgesi < Muhurler.Num())
		{
			UE_LOG(LogTemp, Warning,
				TEXT("MahzenHarita: %d oda bolgesi / %d muhur — tarama eksik, kilit kontrolu atlandi"),
				OdaBolgesi, Muhurler.Num());
			return false;
		}
	}

	TSet<FString> Envanter = BirlesikEnvanter;

	// 18.12: kapısındaki askılığa ASILMIŞ ama henüz yakılmamış buhurdan çantadan çıkmıştır; yine de kaybolmadı (çakmakla yakılabilir).
	// Önceden ne çantada ne yerde sayıldığı için "lanet taşına artık ulaşamıyorsun" diye sahte çıkmaz üretiyordu.
	for (TActorIterator<AStaticMeshActor> It(W); It; ++It)
	{
		if (!It->ActorHasTag(TEXT("LanetAsiliBuhurdan")) || It->ActorHasTag(TEXT("LanetYanik")))
		{
			continue;
		}
		for (const FName& T : It->Tags)
		{
			const FString S = T.ToString();
			if (S.StartsWith(TEXT("LanetOda:")))
			{
				Envanter.Add(Sadelestir(S.RightChop(9) + TEXT(" mührü")));
			}
		}
	}

	TArray<FMahzenEsya> Esyalar;
	EsyalariTopla(Esyalar);

	// --- erişilebilirlik sabit noktası ---------------------------------------
	TSet<int32> Ulasilabilir;
	Ulasilabilir.Add(Baslangic);

	bool bDegisti = true;
	while (bDegisti)
	{
		bDegisti = false;

		for (const FMahzenEsya& E : Esyalar)
		{
			if (E.Bolge != INDEX_NONE && Ulasilabilir.Contains(E.Bolge))
			{
				const FString N = Sadelestir(E.Ad);
				if (!Envanter.Contains(N))
				{
					Envanter.Add(N);
					bDegisti = true;
				}
			}
		}

		for (const FMahzenKapiKaydi& K : KapiListesi)
		{
			if (K.BolgeA == INDEX_NONE || K.BolgeB == INDEX_NONE || K.BolgeA == K.BolgeB)
			{
				continue;
			}

			AActor* A = K.Aktor.Get();

			// Aktörsüz kayıt = merdiven bağı, her zaman geçilir.
			// Mühürlü kapı yalnızca oda anahtarıyla açılır (mührü sökmek için de
			// aynı anahtar gerekiyor); mühürsüz ve kilidi açılmış kapı serbesttir.
			bool bGecilir = (A == nullptr);
			if (!bGecilir)
			{
				const bool bAcikKalmis = !HaritaBoolOzellik(A, TEXT("bMuhurlenmis")) && HaritaBoolOzellik(A, TEXT("bKilidiAcildi"));
				bGecilir = K.Anahtar.IsEmpty() || bAcikKalmis || Envanter.Contains(Sadelestir(K.Anahtar));
			}
			if (!bGecilir)
			{
				continue;
			}

			const bool bA = Ulasilabilir.Contains(K.BolgeA);
			const bool bB = Ulasilabilir.Contains(K.BolgeB);
			if (bA && !bB)
			{
				Ulasilabilir.Add(K.BolgeB);
				bDegisti = true;
			}
			else if (bB && !bA)
			{
				Ulasilabilir.Add(K.BolgeA);
				bDegisti = true;
			}
		}
	}

	GMahzenKilitKararVerildi = true;
	GMahzenSonUlasilamayan.Reset();
	for (const FMahzenEsya& E : Esyalar)
	{
		if (E.Bolge == INDEX_NONE || !Ulasilabilir.Contains(E.Bolge))
		{
			GMahzenSonUlasilamayan.Add(FString::Printf(TEXT("%s -> %s"), *E.Ad, E.Bolge == INDEX_NONE ? TEXT("bolge yok") : *BolgeAdi(E.Bolge)));
		}
	}

	// --- kalan mühürler bitirilebilir mi? ------------------------------------
	TSet<FString> AcikMuhurler;
	TMap<FString, bool> KapiUlasilir;

	for (const FMahzenKapiKaydi& K : KapiListesi)
	{
		if (K.Muhur.IsEmpty())
		{
			continue;
		}
		AActor* A = K.Aktor.Get();
		if (!A || HaritaBoolOzellik(A, TEXT("bMuhurlenmis")))
		{
			continue;
		}
		AcikMuhurler.Add(K.Muhur);
		bool& U = KapiUlasilir.FindOrAdd(K.Muhur);
		U = U || Ulasilabilir.Contains(K.BolgeA) || Ulasilabilir.Contains(K.BolgeB);
	}

	auto EsyaNerede = [&](const FString& Ad) -> FString
	{
		const FString N = Sadelestir(Ad);
		for (const FMahzenEsya& E : Esyalar)
		{
			if (Sadelestir(E.Ad) == N)
			{
				return BolgeAdi(E.Bolge);
			}
		}
		return FString();
	};

	TArray<FString> Satirlar;
	for (const FString& M : AcikMuhurler)
	{
		const bool bEsyaVar = Envanter.Contains(Sadelestir(M));
		const bool bKapiVar = KapiUlasilir.FindRef(M);
		if (bEsyaVar && bKapiVar)
		{
			continue;
		}

		FString Neden;
		if (!bEsyaVar)
		{
			const FString Yer = EsyaNerede(M);
			Neden = Yer.IsEmpty()
				? FString(TEXT("buhurdana artık ulaşamıyorsun"))
				: FString::Printf(TEXT("buhurdan %s içinde kaldı"), *Yer);
		}
		else
		{
			Neden = TEXT("kapısına artık ulaşamıyorsun");
		}
		// 20.12: oyuncuya "mührü" değil "laneti" göster (iç ad değişmez)
		FString Gosterim = M;
		Gosterim.ReplaceInline(TEXT("mührü"), TEXT("laneti"), ESearchCase::IgnoreCase);
		Satirlar.Add(FString::Printf(TEXT("%s — %s"), *Gosterim, *Neden));
	}

	if (Satirlar.Num() == 0)
	{
		return false;   // oyun hâlâ bitirilebilir
	}
	Satirlar.Sort();

	// --- arkada kalan anahtarlar ---------------------------------------------
	TArray<FString> KalanAnahtarlar;
	for (const FMahzenEsya& E : Esyalar)
	{
		if (E.Bolge == INDEX_NONE || Ulasilabilir.Contains(E.Bolge))
		{
			continue;
		}
		if (Envanter.Contains(Sadelestir(E.Ad)))
		{
			continue;
		}
		if (!E.Ad.Contains(TEXT("anahtar")))
		{
			continue;
		}
		KalanAnahtarlar.Add(FString::Printf(TEXT("%s → %s"), *E.Ad, *BolgeAdi(E.Bolge)));
	}
	KalanAnahtarlar.Sort();

	const FString BaslangicAdi = BolgeAdi(Baslangic);
	const bool bHapis = (Ulasilabilir.Num() <= 1) && !BaslangicAdi.Contains(TEXT("koridor"));

	FString Metin;

	if (bHapis)
	{
		OutTur = EOyunSonuTuru::KendiniKilitledi;

		TArray<FString> Eksik;
		for (const FMahzenKapiKaydi& K : KapiListesi)
		{
			if (K.BolgeA != Baslangic && K.BolgeB != Baslangic)
			{
				continue;
			}
			if (K.Anahtar.IsEmpty() || Envanter.Contains(Sadelestir(K.Anahtar)))
			{
				continue;
			}
			Eksik.AddUnique(K.Anahtar);
		}
		Eksik.Sort();

		Metin = FString::Printf(TEXT("%s içinde kilitli kaldın.\n"), *BaslangicAdi);
		Metin += Eksik.Num() > 0
			? FString::Printf(TEXT("Bütün çıkışları lanetledin ve %s envanterinde yok."), *ListeyeCevir(Eksik))
			: FString(TEXT("Bütün çıkışları lanetledin."));
	}
	else
	{
		OutTur = EOyunSonuTuru::Cikmaz;
		Metin = TEXT("Oyun artık bitirilemez:\n");

		const int32 Gosterilecek = FMath::Min(Satirlar.Num(), 4);
		for (int32 i = 0; i < Gosterilecek; ++i)
		{
			Metin += FString::Printf(TEXT("\n%s"), *Satirlar[i]);
		}
		if (Satirlar.Num() > Gosterilecek)
		{
			Metin += FString::Printf(TEXT("\n... ve %d lanet daha"), Satirlar.Num() - Gosterilecek);
		}
	}

	if (KalanAnahtarlar.Num() > 0)
	{
		Metin += TEXT("\n\nUlaşamadığın eşyalar:");
		const int32 Gosterilecek = FMath::Min(KalanAnahtarlar.Num(), 3);
		for (int32 i = 0; i < Gosterilecek; ++i)
		{
			Metin += FString::Printf(TEXT("\n%s"), *KalanAnahtarlar[i]);
		}
		if (KalanAnahtarlar.Num() > Gosterilecek)
		{
			Metin += FString::Printf(TEXT("\n... ve %d eşya daha"), KalanAnahtarlar.Num() - Gosterilecek);
		}
	}

	OutSebep = Metin;
	return true;
}

void UMahzenHaritaAltSistemi::Dok()
{
	Kur();
	if (!bHazir)
	{
		UE_LOG(LogTemp, Warning, TEXT("MahzenHarita: harita hazir degil"));
		return;
	}

	UWorld* W = GetWorld();
	APawn* Oyuncu = W ? UGameplayStatics::GetPlayerPawn(W, 0) : nullptr;
	if (Oyuncu)
	{
		UE_LOG(LogTemp, Log, TEXT("MahzenHarita: oyuncu -> %s"), *BolgeAdi(BolgeNo(Oyuncu->GetActorLocation())));
	}

	// 11.12 teşhis: dış bölgeye düşen anahtar hedef noktaları.
	for (TActorIterator<ATargetPoint> It(W); It; ++It)
	{
		FString Grup;
		for (const FName& E : It->Tags) { if (E.ToString().StartsWith(TEXT("AnahtarKatman|"))) { Grup = E.ToString(); } }
		if (Grup.IsEmpty()) { continue; }
		const int32 B = EnYakinBolge(It->GetActorLocation(), 3);
		const FString Ad = BolgeAdi(B);
		if (B == INDEX_NONE || Ad.Contains(TEXT("dış")))
		{
			UE_LOG(LogTemp, Log, TEXT("MahzenHarita: DIS NOKTA %s %s %s -> %s"), *It->GetName(), *Grup,
				*It->GetActorLocation().ToCompactString(), B == INDEX_NONE ? TEXT("bolge yok") : *Ad);
		}
	}

	for (const FMahzenKapiKaydi& K : KapiListesi)
	{
		AActor* A = K.Aktor.Get();
		UE_LOG(LogTemp, Log, TEXT("  kapi %-16s %-28s muhur=%-24s %s <-> %s%s"),
			A ? *A->GetName() : TEXT("?"),
			*K.Anahtar, K.Muhur.IsEmpty() ? TEXT("-") : *K.Muhur,
			*BolgeAdi(K.BolgeA), *BolgeAdi(K.BolgeB),
			HaritaBoolOzellik(A, TEXT("bMuhurlenmis")) ? TEXT("  [MUHURLU]") : TEXT(""));
	}

	TArray<FMahzenEsya> Esyalar;
	EsyalariTopla(Esyalar);
	for (const FMahzenEsya& E : Esyalar)
	{
		UE_LOG(LogTemp, Log, TEXT("  esya %-30s -> %s"), *E.Ad, *BolgeAdi(E.Bolge));
	}

	// Teşhis: kasa anahtarı ve mühürlerin gerçek dünya konumu.
	for (TActorIterator<AActor> It(W); It; ++It)
	{
		const FString Sinif = It->GetClass()->GetName();
		if (!Sinif.StartsWith(TEXT("bm_key")) && !Sinif.StartsWith(TEXT("neckale")))
		{
			continue;
		}
		const FString Ad = StrOzellik(*It, TEXT("anahtarısmı"));
		if (Ad.Contains(TEXT("Kasa Anahtar")) || Ad.Contains(TEXT("mührü")))
		{
			const FVector P = It->GetActorLocation();
			UE_LOG(LogTemp, Log, TEXT("  konum %-34s (%.0f, %.0f, %.0f)"), *Ad, P.X, P.Y, P.Z);
		}
	}

	EOyunSonuTuru Tur;
	FString Sebep;
	if (KilitlendiMi(Tur, Sebep))
	{
		UE_LOG(LogTemp, Warning, TEXT("MahzenHarita: KILITLI (tur=%d)\n%s"), (int32)Tur, *Sebep);
	}
	else
	{
		UE_LOG(LogTemp, Log, TEXT("MahzenHarita: oyun bitirilebilir durumda"));
	}
}

// ===================== blueprint kütüphanesi =====================

namespace
{
	void MuhurDurumu(UWorld* W, TSet<FString>& Tum, TSet<FString>& Muhurlu)
	{
		for (TActorIterator<AActor> It(W); It; ++It)
		{
			AActor* A = *It;
			if (!HaritaKapiMi(A))
			{
				continue;
			}
			const FString Ad = StrOzellik(A, TEXT("GerekliMuhurAdi"));
			if (Ad.IsEmpty())
			{
				continue;
			}
			Tum.Add(Ad);
			if (HaritaBoolOzellik(A, TEXT("bMuhurlenmis")))
			{
				Muhurlu.Add(Ad);
			}
		}
	}

	UWorld* DunyaBul(const UObject* Baglam)
	{
		return GEngine ? GEngine->GetWorldFromContextObject(Baglam, EGetWorldErrorMode::ReturnNull) : nullptr;
	}
}

void UMahzenHarita::MuhurSonrasiDegerlendir(const UObject* DunyaBaglami)
{
	UWorld* W = DunyaBul(DunyaBaglami);
	// Çok oyunculu: karar yalnız sunucuda verilir, sonuç herkese kendi ekranında gönderilir.
	if (!W || W->GetNetMode() == NM_Client || UOyunSonu::Aktif())
	{
		return;
	}

	TSet<FString> Tum, Muhurlu;
	MuhurDurumu(W, Tum, Muhurlu);

	if (Tum.Num() > 0 && Muhurlu.Num() >= Tum.Num())
	{
		// Zafer (06.12): yalnız mühürlere bağlı. Haritada görev nesnesi yok (görevler kaldırıldı), eski görev şartı
		// zaferi imkânsız kılıyordu.
		UEtkilesimSunucu::HerkeseOyunSonu(W, EOyunSonuTuru::Zafer,
			FString::Printf(TEXT("%d odanın hepsini lanetledin. Ev sustu."), Tum.Num()));
		return;
	}

	UMahzenHaritaAltSistemi* Harita = W->GetSubsystem<UMahzenHaritaAltSistemi>();
	if (!Harita)
	{
		return;
	}
	Harita->Kur();

	EOyunSonuTuru Tur = EOyunSonuTuru::Cikmaz;
	FString Sebep;
	if (Harita->KilitlendiMi(Tur, Sebep))
	{
		// Oyuncunun kendini bir odaya kilitlemesi onun kararı, her zaman gösterilir.
		// Ama "çıkmaz" daha oyun başlamadan doğmuşsa suç oyuncuda değil: dağıtım o
		// tohumda çözülemez çıkmış. Böyle bir oyunu ilk mühürde bitirmek yanlış.
		if (Tur == EOyunSonuTuru::Cikmaz && Harita->BaslangictaKilitliMi())
		{
			UE_LOG(LogTemp, Warning,
				TEXT("MahzenHarita: cikmaz ekrani BASTIRILDI (tohum zaten baslangicta bitirilemezdi).\n%s"),
				*Sebep);
			return;
		}
		UEtkilesimSunucu::HerkeseOyunSonu(W, Tur, Sebep);
	}
}

int32 UMahzenHarita::ToplamMuhurSayisi(const UObject* DunyaBaglami)
{
	UWorld* W = DunyaBul(DunyaBaglami);
	if (!W)
	{
		return 0;
	}
	TSet<FString> Tum, Muhurlu;
	MuhurDurumu(W, Tum, Muhurlu);
	return Tum.Num();
}

int32 UMahzenHarita::MuhurlenenSayisi(const UObject* DunyaBaglami)
{
	UWorld* W = DunyaBul(DunyaBaglami);
	if (!W)
	{
		return 0;
	}
	TSet<FString> Tum, Muhurlu;
	MuhurDurumu(W, Tum, Muhurlu);
	return Muhurlu.Num();
}

// ===================== konsol komutları =====================

static FAutoConsoleCommandWithWorld GMahzenHaritaKomutu(
	TEXT("mahzen.harita"),
	TEXT("Bolge haritasini, kapilari, esyalari ve kilit durumunu loga doker."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* W)
	{
		if (!W)
		{
			return;
		}
		if (UMahzenHaritaAltSistemi* H = W->GetSubsystem<UMahzenHaritaAltSistemi>())
		{
			H->Dok();
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GYeniHaritaDagitTest(
	TEXT("mahzen.YeniDagitTest"),
	TEXT("Yeni haritalarda anahtarlari N kez yeniden dagitir (varsayilan 50); ozetleri loga yazar."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Arg, UWorld* W)
	{
		UMahzenHaritaAltSistemi* H = W ? W->GetSubsystem<UMahzenHaritaAltSistemi>() : nullptr;
		if (!H) { return; }
		const int32 N = Arg.Num() > 0 ? FMath::Clamp(FCString::Atoi(*Arg[0]), 1, 500) : 50;
		for (int32 i = 0; i < N; ++i) { H->YeniHaritaDagit(); }
		UE_LOG(LogTemp, Log, TEXT("YeniDagitTest BITTI: %d kez"), N);
	}));

static FAutoConsoleCommandWithWorldAndArgs GMahzenTohumTestKomutu(
	TEXT("mahzen.tohumtest"),
	TEXT("N kez yeniden dagitip kac tanesinin bitirilemez ciktigini loga yazar (varsayilan 100)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda(
		[](const TArray<FString>& Argumanlar, UWorld* W)
	{
		UMahzenHaritaAltSistemi* H = W ? W->GetSubsystem<UMahzenHaritaAltSistemi>() : nullptr;
		AAnahtarDagitici* D = nullptr;
		if (W)
		{
			for (TActorIterator<AAnahtarDagitici> It(W); It; ++It)
			{
				D = *It;
				break;
			}
		}
		if (!H || !D)
		{
			return;
		}
		H->Kur();

		const int32 N = Argumanlar.Num() > 0 ? FMath::Clamp(FCString::Atoi(*Argumanlar[0]), 1, 1000) : 100;
		int32 Kilitli = 0;
		int32 KasaYanlis = 0;   // 07.12: kasa anahtarı kendi odasının dışına düştü
		int32 KasaOlcum = 0;
		int32 YuksekYanlis = 0;   // 20.12: eşya kat zemininin altına/üstüne düştü (ulaşılamaz) -> gerçek çıkmaz sebebi
		int32 EsyaOlcum = 0;
		TMap<FString, int32> GuvenlikYerleri;   // güvenlik odası anahtarı yeri (25 cm hücre) -> kaç dağıtımda
		auto OdaParcasi = [](FString S) -> FString
		{
			S = S.ToLower();
			const int32 I = S.Find(TEXT("kat "));
			if (I == INDEX_NONE) { return FString(); }
			S = S.Mid(I + 4);
			S.ReplaceInline(TEXT(" kasa anahtarı"), TEXT(""));
			return S.TrimStartAndEnd();
		};
		for (int32 i = 0; i < N; ++i)
		{
			D->YenidenDagit();
			EOyunSonuTuru Tur;
			FString Sebep;
			if (H->KilitlendiMi(Tur, Sebep))
			{
				++Kilitli;
				if (Kilitli <= 3)
				{
					UE_LOG(LogTemp, Warning, TEXT("tohumtest kilitli ornek %d:\n%s"), Kilitli, *Sebep);
				}
			}
			for (TActorIterator<AActor> It(W); It; ++It)
			{
				if (!It->GetClass()->GetName().StartsWith(TEXT("bm_key"))) { continue; }
				{
					const double Z = It->GetActorLocation().Z;
					++EsyaOlcum;
					if (Z < 330.0 || Z > 860.0)
					{
						++YuksekYanlis;
						if (YuksekYanlis <= 8)
						{
							const FVector P = It->GetActorLocation();
							UE_LOG(LogTemp, Warning, TEXT("tohumtest: eşya kat dışında: '%s' (%.0f, %.0f, %.0f) bölge '%s'"), *StrOzellik(*It, TEXT("anahtarısmı")), P.X, P.Y, P.Z, *H->BolgeAdi(H->BolgeNo(P)));
						}
					}
				}
				const FString Ad = StrOzellik(*It, TEXT("anahtarısmı"));
				if (Ad.Contains(TEXT("venlik odası anahtar")))
				{
					const FVector P = It->GetActorLocation();
					GuvenlikYerleri.FindOrAdd(FString::Printf(TEXT("%s @ %d,%d,%d"), *Ad.Left(8), FMath::RoundToInt(P.X / 50.f) * 50, FMath::RoundToInt(P.Y / 50.f) * 50, FMath::RoundToInt(P.Z / 50.f) * 50))++;
				}
				if (!Ad.Contains(TEXT("Kasa Anahtar"))) { continue; }
				++KasaOlcum;
				const FString Bolge = H->BolgeAdi(H->BolgeNo(It->GetActorLocation())).ToLower();
				const FString Parca = OdaParcasi(Ad);
				const bool bKatTamam = Ad.Len() > 0 && Bolge.Len() > 0 && Ad[0] == Bolge[0];
				if (Parca.IsEmpty() || !bKatTamam || !Bolge.Contains(Parca))
				{
					++KasaYanlis;
					if (KasaYanlis <= 6)
					{
						const FVector P = It->GetActorLocation();
						UE_LOG(LogTemp, Warning, TEXT("tohumtest: kasa anahtari kendi odasinda degil: %s -> '%s' (%.0f, %.0f, %.0f)"), *Ad, *H->BolgeAdi(H->BolgeNo(P)), P.X, P.Y, P.Z);
					}
				}
			}
		}
		UE_LOG(LogTemp, Log, TEXT("tohumtest: %d dagitimdan %d tanesi bitirilemez"), N, Kilitli);
		GuvenlikYerleri.ValueSort([](int32 A, int32 B) { return A > B; });
		for (const TPair<FString, int32>& G : GuvenlikYerleri) { UE_LOG(LogTemp, Log, TEXT("tohumtest: güvenlik anahtarı yeri %s: %d/%d dağıtım"), *G.Key, G.Value, N); }
		UE_LOG(LogTemp, Log, TEXT("tohumtest: %d eşya ölçüldü, %d tanesi kat zemininin dışında (z<330 veya z>860)"), EsyaOlcum, YuksekYanlis);
		UE_LOG(LogTemp, Log, TEXT("tohumtest: kasa anahtari %d olcumde %d tanesi kendi odasinin disinda"), KasaOlcum, KasaYanlis);
	}));

static FAutoConsoleCommandWithWorldAndArgs GMahzenSonuKomutu(
	TEXT("mahzen.sonu"),
	TEXT("Oyun sonu ekranini test eder: 0=jumpscare 1=zafer 2=kilitli kaldin 3=cikmaz"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda(
		[](const TArray<FString>& Argumanlar, UWorld* W)
	{
		if (!W)
		{
			return;
		}
		const int32 No = Argumanlar.Num() > 0 ? FCString::Atoi(*Argumanlar[0]) : 0;
		const EOyunSonuTuru Tur = static_cast<EOyunSonuTuru>(static_cast<uint8>(FMath::Clamp(No, 0, 3)));
		FString Sebep;
		if (Tur == EOyunSonuTuru::KendiniKilitledi)
		{
			Sebep = TEXT("1. Kat Ofis içinde kilitli kaldın.\nBütün çıkışları lanetledin ve \"1. Kat ofis anahtarı\" envanterinde yok.");
		}
		else if (Tur == EOyunSonuTuru::Cikmaz)
		{
			Sebep = TEXT("Oyun artık bitirilemez:\n\n2. Kat Mutfak laneti — lanet taşı 1. Kat Ofis içinde kaldı\n\nUlaşamadığın eşyalar:\n2. Kat mutfak anahtarı → 1. Kat Ofis");
		}
		else if (Tur == EOyunSonuTuru::Zafer)
		{
			Sebep = TEXT("22 odanın hepsini lanetledin. Ev sustu.");
		}
		UOyunSonu::Goster(W, Tur, Sebep);
	}));
