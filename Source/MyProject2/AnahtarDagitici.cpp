#include "AnahtarDagitici.h"

#include "KapiGrafi.h"
#include "MahzenKrokiAyar.h"
#include "MahzenHarita.h"

#include "CollisionQueryParams.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Engine/TargetPoint.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Animation/SkeletalMeshActor.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "MobilyaYoneticisi.h"
#include "EngineUtils.h"
#include "Math/RandomStream.h"
#include "UObject/UnrealType.h"
#include "Containers/Ticker.h"
#include "EtkilesimIpucuHUD.h"
#include "EtkilesimSunucu.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"

namespace
{
	constexpr int32 ODA_N = (int32)EMahzenOda::ODA_SAYISI;

	/**
	 * Grup numarası sırası (101..110 ve 111..120). Kasa anahtarı adlarından
	 * okundu: 101=Depo, 102=Kütüphane, 103=Lavabo, 104=Merdiven, 105=Mutfak,
	 * 106=Ofis, 107=Salon, 108=Tapınak, 109=Yatak Odası, 110=Çocuk Odası.
	 */
	const EMahzenOda GrupSirasi[10] = {
		EMahzenOda::Depo,
		EMahzenOda::Kutuphane,
		EMahzenOda::Lavabo,
		EMahzenOda::Merdiven,
		EMahzenOda::Mutfak,
		EMahzenOda::Ofis,
		EMahzenOda::Salon,
		EMahzenOda::Tapinak,
		EMahzenOda::YatakOdasi,
		EMahzenOda::CocukOdasi
	};

	int32 OdaGrupOfseti(EMahzenOda Oda)
	{
		for (int32 i = 0; i < 10; ++i)
		{
			if (GrupSirasi[i] == Oda) { return i; }
		}
		return INDEX_NONE;
	}

	struct FAnahtarKaydi
	{
		TWeakObjectPtr<AActor> Aktor;
		int32 Kat = 0;              // 0 = 1. kat, 1 = 2. kat
		EMahzenOda Oda = EMahzenOda::Koridor;
		FString Ad;
	};
}

AAnahtarDagitici::AAnahtarDagitici()
{
	PrimaryActorTick.bCanEverTick = false;
}

const TCHAR* AAnahtarDagitici::OdaAnahtarParcasi(EMahzenOda Oda)
{
	switch (Oda)
	{
	case EMahzenOda::CocukOdasi: return TEXT("çocuk odası");   // çocuk odası
	case EMahzenOda::YatakOdasi: return TEXT("yatak odası");        // yatak odası
	case EMahzenOda::Ofis:       return TEXT("ofis");
	case EMahzenOda::Lavabo:     return TEXT("lavabo");
	case EMahzenOda::Merdiven:   return TEXT("merdiven");
	case EMahzenOda::Mutfak:     return TEXT("mutfak");
	case EMahzenOda::Tapinak:    return TEXT("tapınak");            // tapınak
	case EMahzenOda::Kutuphane:  return TEXT("kütüphane");     // kütüphane
	case EMahzenOda::Salon:      return TEXT("salon");
	case EMahzenOda::Depo:       return TEXT("depo");
	default:                     return TEXT("");
	}
}

bool AAnahtarDagitici::AdiCozumle(const FString& Ad, int32& OutKat, EMahzenOda& OutOda)
{
	const FString Kucuk = Ad.ToLower();

	// Kasa anahtarları bu dağıtımın dışında: sistemleri aynı kalacak.
	if (Kucuk.Contains(TEXT("kasa")))
	{
		return false;
	}
	// Başlangıç ve koridor anahtarları kat öneki taşımaz, serbest alanda kalır.
	if (!Kucuk.StartsWith(TEXT("1. kat")) && !Kucuk.StartsWith(TEXT("2. kat")))
	{
		return false;
	}

	OutKat = Kucuk.StartsWith(TEXT("1. kat")) ? 0 : 1;

	// "yatak odası" ve "çocuk odası" önce denenmeli: "odası" ortak parçaları var.
	const EMahzenOda Sira[10] = {
		EMahzenOda::CocukOdasi, EMahzenOda::YatakOdasi, EMahzenOda::Kutuphane,
		EMahzenOda::Merdiven, EMahzenOda::Lavabo, EMahzenOda::Mutfak,
		EMahzenOda::Tapinak, EMahzenOda::Salon, EMahzenOda::Depo, EMahzenOda::Ofis
	};
	for (EMahzenOda Oda : Sira)
	{
		if (Kucuk.Contains(OdaAnahtarParcasi(Oda)))
		{
			OutOda = Oda;
			return true;
		}
	}
	return false;
}

bool AAnahtarDagitici::RastgeleAcikNokta(UWorld* Dunya, FVector& OutKonum)
{
	return RastgeleAcikNokta(Dunya, OutKonum, TArray<FVector>());
}

bool AAnahtarDagitici::RastgeleAcikNokta(UWorld* Dunya, FVector& OutKonum, const TArray<FVector>& Dolu)
{
	if (!Dunya)
	{
		return false;
	}

	bool bAcik[2][ODA_N] = {};
	bool bMuhurlu[2][ODA_N] = {};

	for (TActorIterator<AActor> It(Dunya); It; ++It)
	{
		AActor* Kapi = *It;
		if (!Kapi || !Kapi->GetClass()->GetName().ToLower().StartsWith(TEXT("bp_kap")))
		{
			continue;
		}

		FString Gerekli;
		for (TFieldIterator<FStrProperty> P(Kapi->GetClass()); P; ++P)
		{
			if (P->GetName().StartsWith(TEXT("gerekenanahtar")))
			{
				Gerekli = P->GetPropertyValue_InContainer(Kapi);
				break;
			}
		}
		int32 Kat = 0;
		EMahzenOda Oda = EMahzenOda::Koridor;
		if (!AdiCozumle(Gerekli, Kat, Oda))
		{
			continue;
		}

		auto BoolOku = [Kapi](const TCHAR* Ad) -> bool
		{
			const FBoolProperty* B = FindFProperty<FBoolProperty>(Kapi->GetClass(), Ad);
			return B && B->GetPropertyValue_InContainer(Kapi);
		};
		if (BoolOku(TEXT("bMuhurlenmis"))) { bMuhurlu[Kat][(int32)Oda] = true; }
		else if (BoolOku(TEXT("bKilidiAcildi"))) { bAcik[Kat][(int32)Oda] = true; }
	}

	auto Acik = [&](int32 f, EMahzenOda o) { return bAcik[f][(int32)o] && !bMuhurlu[f][(int32)o]; };
	const bool bKat2Acik = Acik(0, EMahzenOda::Merdiven) && Acik(1, EMahzenOda::Merdiven);

	// Erişilebilirlik kapı grafından okunur (sabit oda kuralı yok).
	const FMahzenKapiGrafi KapiGraf = FMahzenKapiGrafi::Kur(Dunya);
	bool bAcikAnahtar[2][ODA_N] = {};
	for (int32 f = 0; f < 2; ++f) { for (int32 o = 0; o < ODA_N; ++o) { bAcikAnahtar[f][o] = Acik(f, (EMahzenOda)o); } }
	bool bGrafErisilir[2][ODA_N] = {};
	KapiGraf.Erisilebilir(bAcikAnahtar, bGrafErisilir);

	TArray<bool> GrafDugumleri;
	KapiGraf.ErisilebilirTam(bAcikAnahtar, GrafDugumleri);

	TSet<int32> Gruplar;
	Gruplar.Add(1);   // serbest alan (giriş/koridor): SerbestKatman varsayılanı
	for (int32 Kume = 1; Kume <= KapiGraf.KumeSayisi; ++Kume)
	{
		// Kilitli koridor kümesi (geçit anahtarıyla açılan bölge): grup 200 + küme
		if (GrafDugumleri.IsValidIndex(FMahzenKapiGrafi::KumeDugumu(Kume)) && GrafDugumleri[FMahzenKapiGrafi::KumeDugumu(Kume)])
		{
			Gruplar.Add(200 + Kume);
		}
	}
	for (int32 f = 0; f < 2; ++f)
	{
		if (f == 1 && !bKat2Acik) { continue; }
		for (int32 i = 0; i < 10; ++i)
		{
			const EMahzenOda Oda = GrupSirasi[i];
			const bool bErisilir = Acik(f, Oda) && bGrafErisilir[f][(int32)Oda];
			if (bErisilir)
			{
				Gruplar.Add((f == 0 ? 101 : 111) + i);
			}
		}
	}

	TArray<FVector> Noktalar;
	for (TActorIterator<ATargetPoint> It(Dunya); It; ++It)
	{
		for (const FName& Etiket : It->Tags)
		{
			const FString S = Etiket.ToString();
			if (S.StartsWith(TEXT("AnahtarKatman|")) && Gruplar.Contains(FCString::Atoi(*S.RightChop(14))))
			{
				const FVector P = It->GetActorLocation();
				const bool bDolu = Dolu.ContainsByPredicate([&P](const FVector& D) { return FVector::DistSquared2D(D, P) < 40.f * 40.f; });
				if (!bDolu)
				{
					Noktalar.Add(P);
				}
				break;
			}
		}
	}
	if (Noktalar.Num() == 0)
	{
		return false;
	}
	OutKonum = Noktalar[FMath::RandRange(0, Noktalar.Num() - 1)];
	return true;
}

namespace
{
	TMap<FString, FVector> GEsyaKonumlari;   // küçük harfli anahtarısmı -> dağıtımdaki konum
	TArray<FVector> GYerlesenKonumlar;       // 18.12: bu dağıtımda konan HER eşyanın (anahtar + sarf) yeri; aynı masaya 4-5 eşya yığılmasın
	struct FKabiKaydi { TWeakObjectPtr<AActor> Kap; FVector Konum = FVector::ZeroVector; bool bBagli = false; };
	TSet<TWeakObjectPtr<const AActor>> GZeminEsya;   // 20.12: zemine konulan (kap/yuzey/aski bulunamayan) esyalar; simulasyon raporu icin
	TMap<TWeakObjectPtr<const AActor>, FKabiKaydi> GAnahtarKabi;   // anahtar aktörü -> içine konduğu çekmece/kapak
	TMap<FIntVector, int32> GKabYuku;        // eşit dağılım: eşya hücresi (150 cm) -> içine konan anahtar sayısı
	constexpr int32 KABA_AZAMI_ANAHTAR = 2;
	TArray<FVector> GAskiKullanilan;        // 18.12: dolu "AnahtarAski" noktaları (sarf turu aynı askıyı tekrar kullanmasın)
	TArray<FVector> GKullanilanNoktalar;   // anahtarların oturduğu grup noktaları (sarf eşyası aynı noktayı kullanmasın)
	TMap<int32, int32> GGrupKullanimSon;   // Dagit(): grup -> yerleşen anahtar sayısı (sarf eşyaları da eklenir)

	FIntVector KabHucresi(const FVector& Merkez)
	{
		return FIntVector(FMath::FloorToInt(Merkez.X / 150.0), FMath::FloorToInt(Merkez.Y / 150.0), FMath::FloorToInt(Merkez.Z / 300.0));
	}

	FString EsyaAdiOku(const AActor* A)
	{
		FString Sonuc;
		if (const FProperty* P = A ? A->GetClass()->FindPropertyByName(FName(TEXT("anahtarısmı"))) : nullptr)
		{
			P->ExportText_InContainer(0, Sonuc, A, A, nullptr, PPF_None);
		}
		return Sonuc.ToLower();
	}
}

AActor* AAnahtarDagitici::AnahtarKabi(const AActor* Anahtar)
{
	const FKabiKaydi* K = Anahtar ? GAnahtarKabi.Find(Anahtar) : nullptr;
	AActor* Kap = K ? K->Kap.Get() : nullptr;
	if (!Kap)
	{
		return nullptr;
	}
	// Çekmeceye bağlı anahtar: bağ sürüyorsa hâlâ içinde. Dolap kapağı arkasındaki: konumundan kıpırdamadıysa hâlâ içinde
	// (oyuncu alıp sonra bırakırsa artık kabın içinde sayılmaz).
	if (K->bBagli)
	{
		return Anahtar->GetAttachParentActor() == Kap ? Kap : nullptr;
	}
	return FVector::DistSquared(Anahtar->GetActorLocation(), K->Konum) < FMath::Square(12.0) ? Kap : nullptr;
}

bool AAnahtarDagitici::EsyaKonumu(const FString& Ad, FVector& OutKonum)
{
	if (const FVector* K = GEsyaKonumlari.Find(Ad.ToLower()))
	{
		OutKonum = *K;
		return true;
	}
	return false;
}

namespace
{
	/** 15.12 sarf eşyası türleri. Ad = çantada görünen ad (anahtarısmı). */
	struct FSarfTur
	{
		const TCHAR* Ad;
		const TCHAR* MeshYolu;
		float HedefBoy;   // cm: en uzun kenar bu boya ölçeklenir
		bool bYatik;      // uzun kenar yatay dursun (pil, şırınga, çakmak); değilse olduğu gibi dik (şişe)
	};
	const FSarfTur GSarfTurleri[4] = {
		{ TEXT("Çakmak (0)"),  TEXT("/Game/Fab/Vintage_Lighter__British_Petrol_Komet_300/scene/StaticMeshes/scene.scene"), 12.f, true  },
		{ TEXT("Çakmak Gazı"), TEXT("/Game/Fab/Gas_Bottle/gas_bottle/StaticMeshes/gas_bottle.gas_bottle"),                  26.f, false },
		{ TEXT("Fener Pili"),  TEXT("/Game/Fab/Realistic_Battery/realistic_battery/StaticMeshes/realistic_battery.realistic_battery"), 14.f, true },
		{ TEXT("Panzehir"),    TEXT("/Game/Fab/Syringe_Prop/scene/StaticMeshes/scene.scene"),                              24.f, true  },
	};
}

bool AAnahtarDagitici::SarfEsyaGorunumuUygula(AActor* Esya)
{
	if (!Esya)
	{
		return false;
	}
	if (Esya->Tags.Contains(FName(TEXT("SarfGorunum"))))
	{
		return true;   // görünüm zaten uygulandı
	}
	FString Ad = EsyaAdiOku(Esya);   // küçük harfli
	if (Ad.IsEmpty())
	{
		return false;
	}
	{
		// "çakmak (3)" gibi yakıt eki görünümü etkilemez
		int32 Parantez = INDEX_NONE;
		if (Ad.FindChar(TEXT('('), Parantez) && Parantez > 0) { Ad = Ad.Left(Parantez).TrimEnd(); }
	}
	const FSarfTur* Tur = nullptr;
	for (const FSarfTur& T : GSarfTurleri)
	{
		// 18.12: tablodaki ad da yakıt ekinden arındırılarak karşılaştırılır ("Çakmak (0)" → "çakmak"); önceden çakmak hiç eşleşmeyip anahtar mesh'i olarak kalıyordu.
		FString TAd = FString(T.Ad).ToLower();
		int32 TP = INDEX_NONE;
		if (TAd.FindChar(TEXT('('), TP) && TP > 0) { TAd = TAd.Left(TP).TrimEnd(); }
		if (Ad == TAd) { Tur = &T; break; }
	}
	if (!Tur)
	{
		return false;
	}
	// bm_key'in kökü anahtar mesh'inin kendisi (fizik + çarpışma burada). Kökü ve alma sistemini bozmamak için o görünmez kalır;
	// asıl görünüm köke bağlı, çarpışmasız ayrı bir bileşendir (kök konumu oynatılamayacağı için dibi zemine oturtma payı burada).
	UStaticMeshComponent* Kok = Cast<UStaticMeshComponent>(Esya->GetRootComponent());
	UStaticMesh* Hedef = Kok ? LoadObject<UStaticMesh>(nullptr, Tur->MeshYolu) : nullptr;
	if (!Kok || !Hedef)
	{
		UE_LOG(LogTemp, Warning, TEXT("AnahtarDagitici: sarf esyasi gorunumu uygulanamadi (%s): kok=%d mesh=%d"), Tur->Ad, Kok != nullptr, Hedef != nullptr);
		Esya->Tags.AddUnique(TEXT("SarfGorunum"));   // her saniye tekrar denemesin
		return true;
	}

	const FBoxSphereBounds B0 = Hedef->GetBounds();
	const FVector Boy = B0.BoxExtent * 2.0;
	const double En = Boy.GetMax();
	const double Olcek = En > 0.001 ? (double)Tur->HedefBoy / En : 1.0;
	FRotator Rot = FRotator::ZeroRotator;
	if (Tur->bYatik && Boy.Z >= Boy.X && Boy.Z >= Boy.Y)
	{
		Rot = FRotator(90.0, 0.0, 0.0);   // dik duran uzun mesh'i yatır
	}
	const FBoxSphereBounds B = B0.TransformBy(FTransform(Rot, FVector::ZeroVector, FVector(Olcek)));
	const FVector Konum(-B.Origin.X, -B.Origin.Y, -(B.Origin.Z - B.BoxExtent.Z) + 0.3);   // dönüşmüş kutunun dibi z=0.3, ortası XY'de

	UStaticMeshComponent* Gorunum = NewObject<UStaticMeshComponent>(Esya, TEXT("SarfGorunum"));
	Gorunum->SetStaticMesh(Hedef);
	Gorunum->SetMobility(EComponentMobility::Movable);
	Gorunum->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Gorunum->SetGenerateOverlapEvents(false);
	Gorunum->SetCastShadow(true);   // 15.12: fenerle gölge düşsün (eşya sayısı az, maliyet küçük)
	Gorunum->SetupAttachment(Kok);
	Gorunum->RegisterComponent();
	Gorunum->SetRelativeTransform(FTransform(Rot, Konum, FVector(Olcek)));
	Kok->SetHiddenInGame(true);
	Esya->Tags.AddUnique(TEXT("SarfGorunum"));
	return true;
}

// 15.12 test turu: sarf eşyaları (çakmak, gaz, pil, panzehir) yalnız 1. kata konur. 0 = iki kata da dağıtılır.
namespace
{
	bool MobilyaYuzeyiBul(UWorld* W, const FVector& P, FRandomStream& R, const TArray<AActor*>& Yoksay, TSet<const AActor*>& Kullanilan, FVector& Out);   // aşağıda tanımlı
}

static TAutoConsoleVariable<int32> CVarSarfEsitDagit(TEXT("mahzen.Sarf.EsitDagit"), 1,
	TEXT("1: sarf esyalari odalara esit sansla ve oda basina sinirli dagitilir (cekmecesi cok oda ayirt edilmez). 0: bos nokta sayisina gore."));
static TAutoConsoleVariable<int32> CVarMuhurKat1Rastgele(TEXT("mahzen.Muhur.Kat1Rastgele"), 1,
	TEXT("1: (yalniz mahzen.Sarf.SadeceKat1=1 iken) 1. Kat muhurleri 1. katta anahtarsiz erisilebilir noktalara rastgele dagitilir. 0: eski konumlar."), ECVF_Default);
static TAutoConsoleVariable<int32> CVarSarfSadeceKat1(TEXT("mahzen.Sarf.SadeceKat1"), 0,
	TEXT("1: sarf esyalari ve muhurler yalniz 1. kata konur (test). 0 (varsayilan, 20.12): iki kata dagitilir. Oyun baslamadan ayarla."));

// 20.12: muhur (neckale) -> dagitim grubu. AnahtarlariYerlestir, KatmanNo ozelligi olmayan muhurleri de bu tabloyla
// anahtarlarla AYNI yolla yerlestirir (once cekmece/dolap/sandik ici, sonra raf/masa ustu; yere yalniz son care).
static TMap<TWeakObjectPtr<AActor>, int32> GMuhurGrup;

void AAnahtarDagitici::SarfEsyalariDagit(int32 OyuncuSayisi)
{
	UWorld* Dunya = GetWorld();
	if (!Dunya || Dunya->GetNetMode() == NM_Client)
	{
		return;
	}
	UClass* Sinif = LoadClass<AActor>(nullptr, TEXT("/Game/bm_key.bm_key_C"));
	if (!Sinif)
	{
		UE_LOG(LogTemp, Warning, TEXT("AnahtarDagitici: bm_key sinifi yuklenemedi, sarf esyalari konmadi"));
		return;
	}
	const int32 N = FMath::Max(1, OyuncuSayisi);
	const int32 Adet[4] = { 4 * N, N + 7, 5 * N, 3 * N };   // çakmak (20.12: 2N -> 4N), gaz, pil, panzehir

	// Grup kapasiteleri (nokta sayısı) ve anahtarsız erişilebilir bölgeler (çakmak/gaz yalnız oralara).
	TMap<int32, int32> Kap;
	for (TActorIterator<ATargetPoint> It(Dunya); It; ++It)
	{
		for (const FName& Etiket : It->Tags)
		{
			const FString S = Etiket.ToString();
			if (S.StartsWith(TEXT("AnahtarKatman|")))
			{
				Kap.FindOrAdd(FCString::Atoi(*S.RightChop(14)))++;
				break;
			}
		}
	}
	TArray<int32> GerekliGruplar;
	TArray<int32> TumGruplar;
	GerekliGruplar.Add(SerbestKatman);
	TumGruplar.Add(SerbestKatman);
	{
		bool bAV[2][ODA_N] = {};
		bool bOE[2][ODA_N] = {};
		const FMahzenKapiGrafi Graf = FMahzenKapiGrafi::Kur(Dunya);
		if (Graf.Kenarlar.Num() > 0)
		{
			Graf.Erisilebilir(bAV, bOE);
		}
		const int32 KatSayisi = CVarSarfSadeceKat1.GetValueOnGameThread() != 0 ? 1 : 2;
		for (int32 f = 0; f < KatSayisi; ++f)
		{
			for (int32 i = 0; i < 10; ++i)
			{
				const int32 G = (f == 0 ? Kat1GrupBaslangic : Kat2GrupBaslangic) + i;
				// 22.12: 2. kat merdiven odasında eşya koyacak mobilya yok (eşya yerde kalıyor): orada yalnız mühür ve oda anahtarı
				// olabilir, sarf eşyası (çakmak, gaz, pil, panzehir) oraya gitmez.
				if (f == 1 && GrupSirasi[i] == EMahzenOda::Merdiven) { continue; }
				TumGruplar.Add(G);
				if (bOE[f][(int32)GrupSirasi[i]]) { GerekliGruplar.Add(G); }
			}
			// 20.12: Güvenlik odası (grup 121/122) oda anahtarı grubu olmadığı için hiç eşya almıyordu; oyuncu orada boşuna arıyordu.
			// 1. kat güvenlik odası oyun başında açık (anahtarı çantada), o yüzden zorunlu gruba da girer; 2. kat yalnız genel havuza.
			const int32 GuvenlikGrup = 121 + f;
			if (Kap.Contains(GuvenlikGrup))
			{
				TumGruplar.Add(GuvenlikGrup);
			}
		}
	}

	FRandomStream Rastgele(Tohum != 0 ? Tohum + 29 : FMath::Rand());
	TMap<int32, int32> Kul = GGrupKullanimSon;   // anahtarların (ve önceki sarf eşyalarının) kullandığı nokta sayısı
	TMap<int32, int32> SarfSayi;                  // bu dağıtımda odaya konan sarf eşyası sayısı (eşit dağıtım sınırı için)
	int32 SarfToplam = 0;
	for (int32 a : Adet) { SarfToplam += a; }
	const int32 SarfOdaSiniri = FMath::Max(2, FMath::CeilToInt(SarfToplam / (float)FMath::Max(1, TumGruplar.Num())) + 1);
	TMap<int32, int32> TipSayi;                   // 20.12: (grup*8+tür) -> odaya konan o türden eşya sayısı (tür bazlı eşit dağıtım)
	auto GrupSec = [&](const TArray<int32>& Aday, bool bKoridorHaric = false, int32 Tur = 0) -> int32
	{
		TArray<int32> Uygun;
		TArray<int32> Agirlik;
		int32 Toplam = 0;
		for (const int32 G : Aday)
		{
			if (bKoridorHaric && G == SerbestKatman) { continue; }   // 17.12: koridor yalnız son çare (önceden gazın çoğu koridora düşüyordu)
			const int32* K = Kap.Find(G);
			if (!K) { continue; }
			const int32 Bos = *K - Kul.FindRef(G);   // boş nokta ne kadar çoksa şans o kadar yüksek
			// 15.12: eşit dağıtım — çekmecesi çok olan oda (Güvenlik Odası) daha çok eşya çekmesin, oyuncuyu oyalamasın. Her uygun oda eşit
				// şansla seçilir ve odaya konan sarf eşyası sayısı sınırlıdır (mahzen.Sarf.EsitDagit 0 = eski "boş nokta ağırlığı").
				const bool bEsit = CVarSarfEsitDagit.GetValueOnGameThread() != 0;
				if (bEsit && SarfSayi.FindRef(G) >= SarfOdaSiniri) { continue; }
				const int32 W = bEsit ? 1 : Bos;
				if (Bos > 0) { Uygun.Add(G); Agirlik.Add(W); Toplam += W; }
		}
		if (Toplam <= 0) { return INDEX_NONE; }
		if (CVarSarfEsitDagit.GetValueOnGameThread() != 0)
		{
			// 20.12: kesin eşit dağıtım — önce toplam eşya sayısı en az olan oda, eşitlikte o türden en az olan; kalan eşitlik rastgele.
			int32 EnAz = MAX_int32;
			// Toplam yük = anahtarlar + bu koşuda konan sarf + (odalar için) o odaya düşecek 1 mühür; böylece TÜM eşyalar haritaya eşit yayılır.
			auto Skor = [&](int32 G) { return (Kul.FindRef(G) + (G != SerbestKatman ? 1 : 2)) * 100 + TipSayi.FindRef(G * 8 + Tur); };
			for (const int32 G : Uygun) { EnAz = FMath::Min(EnAz, Skor(G)); }
			TArray<int32> Esit;
			for (const int32 G : Uygun) { if (Skor(G) == EnAz) { Esit.Add(G); } }
			return Esit[Rastgele.RandRange(0, Esit.Num() - 1)];
		}
		int32 R = Rastgele.RandRange(0, Toplam - 1);
		for (int32 i = 0; i < Uygun.Num(); ++i)
		{
			if (R < Agirlik[i]) { return Uygun[i]; }
			R -= Agirlik[i];
		}
		return Uygun.Last();
	};

	TArray<AActor*> Yeni;
	int32 Atlanan = 0;
	for (int32 t = 0; t < 4; ++t)
	{
		const bool bGerekli = (t <= 1);   // çakmak ve gaz oyunu bitirmek için şart
		for (int32 n = 0; n < Adet[t]; ++n)
		{
			int32 G = INDEX_NONE;
			// 17.12: oyunun başında ulaşılabilir (anahtarsız) yerde yalnız ilk çakmak, ilk gaz ve oyuncu başı 1 pil; kalanı 1. katın TÜM odalarına yayılır
			// (önceden bütün gaz koridora düşüyordu). Anahtarlar sarf eşyasına bağlı olmadığı için kilitli odadaki gaz oyunu kilitlemez.
			const bool bErken = false;   // 20.12: "ilk çakmak/gaz koridora" zorunluluğu kaldırıldı; anahtarlar sarfa bağlı olmadığı için hiçbir oda kilitlenmez
			if (bErken)
			{
				G = GrupSec(GerekliGruplar, false, t);
				if (G == INDEX_NONE && bGerekli) { G = SerbestKatman; }   // kapasite bitse bile serbest alan her zaman erişilebilir
			}
			else
			{
				G = GrupSec(TumGruplar, false, t);   // 20.12: koridor da eşit paya dahil
				if (G == INDEX_NONE) { G = GrupSec(GerekliGruplar, false, t); }
				if (G == INDEX_NONE && bGerekli) { G = SerbestKatman; }
			}
			if (G == INDEX_NONE) { ++Atlanan; continue; }

			const FTransform Baslangic(FRotator::ZeroRotator, GetActorLocation() + FVector(0.f, 0.f, 50.f));
			AActor* A = Dunya->SpawnActorDeferred<AActor>(Sinif, Baslangic, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			if (!A) { ++Atlanan; continue; }
			// BP'nin BeginPlay'i KatmanNo>0 ise kendi ışınlanmasını yapar: önce 0, doğduktan sonra grup yazılır.
			if (FStrProperty* P = FindFProperty<FStrProperty>(Sinif, TEXT("anahtarısmı"))) { P->SetPropertyValue_InContainer(A, FString(GSarfTurleri[t].Ad)); }
			if (FIntProperty* KP = FindFProperty<FIntProperty>(Sinif, TEXT("KatmanNo"))) { KP->SetPropertyValue_InContainer(A, 0); }
			A->FinishSpawning(Baslangic);
			if (FIntProperty* KP = FindFProperty<FIntProperty>(Sinif, TEXT("KatmanNo"))) { KP->SetPropertyValue_InContainer(A, G); }
			Kul.FindOrAdd(G)++;
			SarfSayi.FindOrAdd(G)++; TipSayi.FindOrAdd(G * 8 + t)++;
			GGrupKullanimSon.FindOrAdd(G)++;
			Yeni.Add(A);
		}
	}
	for (AActor* A : Yeni)
	{
		SarfEsyaGorunumuUygula(A);
	}
	AnahtarlariYerlestir(Rastgele, /*bYalnizYeniler*/ true);
	for (AActor* A : Yeni)
	{
		A->SetActorRotation(FRotator(0.f, Rastgele.FRandRange(0.f, 360.f), 0.f));   // hepsi aynı yöne bakmasın
	}

	// 20.12: 1. ve 2. Kat mühürleri (neckale) anahtarlarla AYNI yolla dağıtılır: önce çekmece/dolap/sandık içi, sonra raf/masa üstü;
	// yere yalnız hiç yer bulunamazsa. Her mühüre kendi katının rastgele bir grubu verilir; kap araması o noktanın çevresinde (350-3000 cm)
	// yapıldığı için katın bütün kapları ve yüzeyleri aday olur. Eski "yüzey bulunamazsa zemin" yolu kaldırıldı.
	if (CVarMuhurKat1Rastgele.GetValueOnGameThread() != 0)
	{
		const int32 KatSayisiM = CVarSarfSadeceKat1.GetValueOnGameThread() != 0 ? 1 : 2;
		int32 Atanan = 0;
		for (int32 f = 0; f < KatSayisiM; ++f)
		{
			const int32 Bas = (f == 0) ? Kat1GrupBaslangic : Kat2GrupBaslangic;
			const TCHAR* KatOnek = (f == 0) ? TEXT("1. kat") : TEXT("2. kat");
			TArray<int32> KatGruplari;
			for (int32 i = 0; i < 10; ++i) { if (Kap.Contains(Bas + i)) { KatGruplari.Add(Bas + i); } }
			if (KatGruplari.Num() == 0) { continue; }
			for (int32 i = KatGruplari.Num() - 1; i > 0; --i) { KatGruplari.Swap(i, Rastgele.RandRange(0, i)); }   // karıştır
			int32 Sira = 0;
			for (TActorIterator<AActor> It(Dunya); It; ++It)
			{
				if (!It->GetClass()->GetName().StartsWith(TEXT("neckale"))) { continue; }
				if (!FindFProperty<FStrProperty>(It->GetClass(), TEXT("anahtarısmı")) || !EsyaAdiOku(*It).StartsWith(KatOnek)) { continue; }
				GMuhurGrup.Add(*It, KatGruplari[Sira++ % KatGruplari.Num()]);
				++Atanan;
			}
		}
		if (Atanan > 0) { AnahtarlariYerlestir(Rastgele, /*bYalnizYeniler*/ true); }
		UE_LOG(LogTemp, Log, TEXT("AnahtarDagitici: %d muhur anahtarlarla ayni yolla dagitildi (kat sayisi %d)"), Atanan, KatSayisiM);
	}
	UE_LOG(LogTemp, Log, TEXT("AnahtarDagitici: sarf esyalari konuldu (oyuncu %d): cakmak %d, gaz %d, pil %d, panzehir %d (toplam %d, atlanan %d)"),
		N, Adet[0], Adet[1], Adet[2], Adet[3], Yeni.Num(), Atlanan);
}

void AAnahtarDagitici::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	// GameInstance seviye değişiminde ölmüyor: ölüp yeniden başlayan oyuncu
	// bir önceki denemenin mühür sayısıyla devam ediyordu. Her seviye açılışında
	// sıfırla. (Kazanma kararı artık UMahzenHarita'da, ama HUD bunu okuyor.)
	if (UGameInstance* GI = GetGameInstance())
	{
		if (FIntProperty* Sayac = FindFProperty<FIntProperty>(GI->GetClass(), TEXT("MuhurlenmisOdaSayisi")))
		{
			Sayac->SetPropertyValue_InContainer(GI, 0);
		}
	}

	// BURADA çalışmak kritik: Unreal önce tüm aktörlerin
	// PostInitializeComponents'ini çağırıyor, BeginPlay'leri sonra. Yani
	// bm_key kendi ışınlanmasını yapmadan KatmanNo'sunu yazmış oluyoruz.
	if (bEtkin)
	{
		Dagit();
		FRandomStream YerRastgele(Tohum != 0 ? Tohum + 13 : FMath::Rand());
		AnahtarlariYerlestir(YerRastgele);
	}
}

void AAnahtarDagitici::YenidenDagit()
{
	Dagit();
	FRandomStream YerRastgele(FMath::Rand());
	AnahtarlariYerlestir(YerRastgele);
}

void AAnahtarDagitici::MuhurlariKaristir(FRandomStream& Rastgele)
{
	UWorld* Dunya = GetWorld();
	if (!Dunya)
	{
		return;
	}

	// Eski Blueprint karıştırıcısının listesini boşalt: BeginPlay'deki döngüleri hiçbir şey yapmaz.
	for (TActorIterator<AActor> It(Dunya); It; ++It)
	{
		if (!It->GetClass()->GetName().StartsWith(TEXT("BP_MuhurKaristirici")))
		{
			continue;
		}
		if (FArrayProperty* Dizi = FindFProperty<FArrayProperty>(It->GetClass(), TEXT("MuhurAktorleri")))
		{
			FScriptArrayHelper Yardimci(Dizi, Dizi->ContainerPtrToValuePtr<void>(*It));
			Yardimci.EmptyValues();
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("AnahtarDagitici: BP_MuhurKaristirici.MuhurAktorleri bulunamadi, eski karistirma calisabilir"));
		}
	}

	TArray<AActor*> Muhurler;
	TArray<AActor*> Kasalar;
	for (TActorIterator<AActor> It(Dunya); It; ++It)
	{
		const FString Sinif = It->GetClass()->GetName();
		if (Sinif.StartsWith(TEXT("neckale")) && FindFProperty<FStrProperty>(It->GetClass(), TEXT("anahtarısmı")))
		{
			Muhurler.Add(*It);
		}
		else if (Sinif.StartsWith(TEXT("Bp_Kasa")))
		{
			Kasalar.Add(*It);
		}
	}
	if (Muhurler.Num() < 2)
	{
		return;
	}

	TArray<FVector> Yuvalar;
	for (const AActor* M : Muhurler)
	{
		Yuvalar.Add(M->GetActorLocation());
	}

	// Fisher-Yates: Sira[i] = i. mührün gideceği yuva.
	TArray<int32> Sira;
	for (int32 i = 0; i < Muhurler.Num(); ++i) { Sira.Add(i); }
	for (int32 i = Sira.Num() - 1; i > 0; --i)
	{
		Sira.Swap(i, Rastgele.RandRange(0, i));
	}

	for (int32 i = 0; i < Muhurler.Num(); ++i)
	{
		Muhurler[i]->SetActorLocation(Yuvalar[Sira[i]], false, nullptr, ETeleportType::TeleportPhysics);
		{
			const FString MAd = EsyaAdiOku(Muhurler[i]);
			if (!MAd.IsEmpty())
			{
				GEsyaKonumlari.Add(MAd, Yuvalar[Sira[i]]);
			}
		}

		if (bLogla)
		{
			FString KasaAdi = TEXT("?");
			float EnYakin = 150.f * 150.f;
			for (const AActor* K : Kasalar)
			{
				const float D = FVector::DistSquared(K->GetActorLocation(), Yuvalar[Sira[i]]);
				if (D < EnYakin) { EnYakin = D; KasaAdi = K->GetName(); }
			}
			const FStrProperty* P = FindFProperty<FStrProperty>(Muhurler[i]->GetClass(), TEXT("anahtarısmı"));
			UE_LOG(LogTemp, Log, TEXT("AnahtarDagitici: muhur %-28s -> %s kasasi"),
				*P->GetPropertyValue_InContainer(Muhurler[i]), *KasaAdi);
		}
	}
	UE_LOG(LogTemp, Log, TEXT("AnahtarDagitici: %d muhur karistirildi"), Muhurler.Num());
}

namespace
{
	// Tanı: zemine düşen anahtar için neden yüzey bulunamadığını sayar (1:ışın/normal 2:yükseklik 3:düz değil 4:hacim dolu 5:görüş yok 6:aday)
	int32 GYuzeySay[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
	int32 GKapSay[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };   // tanı: 0 çekmece, 1 çekmece ışın yok, 2 kapak, 3 gövde yok, 4 kapak ışın yok, 5 kapak hacim dolu, 6 erişilemez
	/**
	 * 23.12: kaba (cekmece/dolap/sandik/kapsul) konan esya enine boyuna tasmasin. Ice konan noktadan 4 yone isinla ic duvarlar olculur;
	 * sigmiyorsa 90 derece cevrilir, o da yetmezse kucultulur, sonra kutusu duvarlarin icine kaydirilir.
	 */
	void KabaSigdir(AActor* A, const FVector& Nokta, const TArray<AActor*>& Yoksay)
	{
		UWorld* W = A ? A->GetWorld() : nullptr;
		if (!W) { return; }
		auto Kutu = [A]()
		{
			FBox K(ForceInit);
			TArray<UStaticMeshComponent*> Ms;
			A->GetComponents<UStaticMeshComponent>(Ms);
			for (UStaticMeshComponent* M : Ms)
			{
				if (M->GetStaticMesh() && M->IsVisible() && !M->bHiddenInGame)
				{
					M->UpdateBounds();
					K += M->Bounds.GetBox();
				}
			}
			return K;
		};
		FBox K = Kutu();
		if (!K.IsValid) { return; }
		FCollisionQueryParams Q(SCENE_QUERY_STAT(EsyaKabaSigdir), true);
		Q.AddIgnoredActor(A);
		Q.AddIgnoredActors(Yoksay);
		const FVector Bas = Nokta + FVector(0.0, 0.0, 3.0);
		auto Mesafe = [&](const FVector& Yon)
		{
			FHitResult V;
			return W->LineTraceSingleByChannel(V, Bas, Bas + Yon * 40.0, ECC_Visibility, Q) ? static_cast<double>(V.Distance) : 40.0;
		};
		const double X0 = Mesafe(FVector(-1, 0, 0)), X1 = Mesafe(FVector(1, 0, 0));
		const double Y0 = Mesafe(FVector(0, -1, 0)), Y1 = Mesafe(FVector(0, 1, 0));
		const double AlanX = FMath::Max(4.0, X0 + X1 - 1.0);
		const double AlanY = FMath::Max(4.0, Y0 + Y1 - 1.0);
		const FVector Boy = K.GetSize();
		const double Duz = FMath::Min(AlanX / FMath::Max(1.0, Boy.X), AlanY / FMath::Max(1.0, Boy.Y));
		const double Cevrik = FMath::Min(AlanX / FMath::Max(1.0, Boy.Y), AlanY / FMath::Max(1.0, Boy.X));
		if (Duz < 1.0)
		{
			if (Cevrik > Duz)
			{
				A->AddActorWorldRotation(FRotator(0.0, 90.0, 0.0));
			}
			const double Olcek = FMath::Clamp(FMath::Max(Duz, Cevrik), 0.45, 1.0);
			if (Olcek < 1.0)
			{
				A->SetActorScale3D(A->GetActorScale3D() * Olcek);
			}
			K = Kutu();
		}
		auto Kaydir = [](double Merkez, double Yari, double Alt, double Ust)
		{
			const double En = Alt + 0.5 + Yari, Cok = Ust - 0.5 - Yari;
			return (En <= Cok ? FMath::Clamp(Merkez, En, Cok) : (Alt + Ust) * 0.5) - Merkez;
		};
		const FVector M = K.GetCenter(), E = K.GetExtent();
		const FVector Fark(Kaydir(M.X, E.X, Bas.X - X0, Bas.X + X1), Kaydir(M.Y, E.Y, Bas.Y - Y0, Bas.Y + Y1),
			FMath::Max(0.0, Nokta.Z - 0.3 - K.Min.Z));
		if (!Fark.IsNearlyZero(0.1))
		{
			A->SetActorLocation(A->GetActorLocation() + Fark, false, nullptr, ETeleportType::TeleportPhysics);
		}
		if (Duz < 1.0 || Fark.Size2D() > 1.0)
		{
			UE_LOG(LogTemp, Log, TEXT("AnahtarDagitici: kaba sigdirildi %s boy %.0fx%.0f alan %.0fx%.0f kaydirma %.0f"),
				*A->GetName(), Boy.X, Boy.Y, AlanX, AlanY, Fark.Size2D());
		}
	}

	float GEsyaBoyu = 0.f;   // 23.12: yerlestirilen esyanin pivot ustu boyu (cm); cekmece/dolap/sandik icine sigmiyorsa oraya konmaz

	// Yüzey adayı önbelleği (bir dağıtım turu boyunca geçerli; AnahtarlariYerlestir başında sıfırlanır).
	struct FEsyaOnbellek { TWeakObjectPtr<AActor> A; FBox K; FVector Boy; bool bSandalye; };   // 22.12: AActor: iskelet mesh raflar (Depo_Raf2...) da aday olsun
	TArray<FEsyaOnbellek> GOnbellek;
	bool GOnbellekHazir = false;
	// 30.11: anahtar, başka bir etkileşim nesnesinin (not, görev nesnesi) hemen yanına konmasın: etkileşim hedefi o nesne olur, anahtar alınamaz.
	TArray<FVector> GEtkilesimNoktalari;
	constexpr double GEtkilesimMesafe = 70.0;   // cm (yatay)

	// 22.12: SAYIM KİPİ. GToplayici doluyken aday fonksiyonları seçim yapmaz, dağıtımla AYNI kontrollerden geçen bütün adayları buraya ekler
	// (yükseklik, düz taban, boş hacim, görüş, erişilebilirlik). mahzen.AnahtarYerleri komutu bunu kullanır; normal dağıtımda nullptr.
	struct FToplananYer
	{
		FVector Nokta = FVector::ZeroVector;
		FString Tur;          // cekmece | dolap | sandik | yuzey
		const AActor* A = nullptr;
	};
	TArray<FToplananYer>* GToplayici = nullptr;

	/**
	 * 17.11: anahtarlar yerde durmasın. `P` (oda içinde, anahtarsız ulaşılabilir nokta) çevresindeki
	 * eşyaların (masa, yatak, komodin, dolap, sandık...) ÜST yüzeyinde rastgele bir nokta arar.
	 * Çekmece/kapak gibi hareketli parçaların üstü seçilmez (açılınca anahtar havada kalırdı).
	 * Hiç uygun yüzey yoksa false: çağıran eskisi gibi zemine koyar.
	 */
	bool MobilyaYuzeyiKademe(UWorld* W, const FVector& P, FRandomStream& R, const TArray<AActor*>& Yoksay,
		TSet<const AActor*>& Kullanilan, FVector& Out, float Yaricap, bool bSandalye)
	{
		struct FAday { FVector Nokta; const AActor* Aktor; };
		TArray<FAday> Adaylar;

		// Performans (17.11): P'den bağımsız süzgeçler bir kez hesaplanır (3000+ aktör taraması + dize işlemleri her çağrıda yapılmıyordu).
		if (!GOnbellekHazir)
		{
			GOnbellek.Reset();
			GEtkilesimNoktalari.Reset();
			for (TActorIterator<AActor> Et(W); Et; ++Et)
			{
				const FString Sn = Et->GetClass()->GetName();
				if (Sn.Contains(TEXT("BP_Not")) || Sn.Contains(TEXT("GorevNesnesi")))
				{
					GEtkilesimNoktalari.Add(Et->GetActorLocation());
				}
			}
			for (TActorIterator<AStaticMeshActor> It(W); It; ++It)
			{
				AStaticMeshActor* A = *It;
				const UStaticMeshComponent* C = A->GetStaticMeshComponent();
				if (!C || !C->GetStaticMesh() || A->IsHidden() || !C->IsVisible() || AMobilyaYoneticisi::HareketliParcaMi(A))   // 25.12: gizli mobilyanin ustune esya konmaz
				{
					continue;
				}
				// Devrilen / fizikli / hareketli eşyaların üstüne anahtar konmaz: eşya oynayınca anahtar havada kalır.
				if (C->IsSimulatingPhysics() || C->BodyInstance.bSimulatePhysics
#if WITH_EDITOR
					|| A->GetActorLabel().Contains(TEXT("Devril")) || A->GetActorLabel().Contains(TEXT("Salin"))
					|| A->GetActorLabel().Contains(TEXT("Hareketli"))
#else
					|| A->GetName().Contains(TEXT("Devril")) || A->GetName().Contains(TEXT("Salin"))
					|| A->GetName().Contains(TEXT("Hareketli"))
#endif
					)
				{
					continue;
				}
				const FBox KK = C->Bounds.GetBox();
				const FVector BB = KK.GetSize();
				if (BB.Z < 25.0 || BB.X < 22.0 || BB.Y < 22.0 || FMath::Max(BB.X, BB.Y) > 450.0)
				{
					continue;
				}
				const FString Ad = C->GetStaticMesh()->GetName().ToLower();
				if (Ad.Contains(TEXT("wall")) || Ad.Contains(TEXT("floor")) || Ad.Contains(TEXT("ceiling")) || Ad.Contains(TEXT("doorframe"))
					|| Ad.Contains(TEXT("door")) || Ad.Contains(TEXT("rug")) || Ad.Contains(TEXT("carpet")) || Ad.Contains(TEXT("duvar"))
					|| Ad.Contains(TEXT("zemin")) || Ad.Contains(TEXT("tavan")) || Ad.Contains(TEXT("hali")) || Ad.Contains(TEXT("lamp"))
					|| Ad.Contains(TEXT("kapikanat")) || Ad.Contains(TEXT("pencere")))   // 25.12: dis kapi kanadi ve pencere kasasi ustundeki esya alinamiyordu (AlmaTest)
				{
					continue;
				}
				GOnbellek.Add({ A, KK, BB, Ad.Contains(TEXT("chair")) || Ad.Contains(TEXT("sandalye")) || Ad.Contains(TEXT("stool")) });
			}
			// 22.12: İSKELET MESH eşyalar (raf/komodin gibi): önceden hiç aday olmuyordu (yalnız StaticMeshActor taranıyordu).
			// Ceset, cam gibi parçalar ad süzgecinden, fizikli olanlar ve boyutsuz olanlar elenir.
			for (TActorIterator<ASkeletalMeshActor> SIt(W); SIt; ++SIt)
			{
				ASkeletalMeshActor* SA = *SIt;
				USkeletalMeshComponent* SC = SA ? SA->GetSkeletalMeshComponent() : nullptr;
				if (!SC || !SC->GetSkeletalMeshAsset() || SA->IsHidden() || !SC->IsVisible() || SC->IsSimulatingPhysics() || SC->BodyInstance.bSimulatePhysics)
				{
					continue;
				}
				const FBox SK = SC->Bounds.GetBox();
				const FVector SB = SK.GetSize();
				if (SB.Z < 25.0 || SB.X < 22.0 || SB.Y < 22.0 || FMath::Max(SB.X, SB.Y) > 450.0)
				{
					continue;
				}
				const FString SAd = SC->GetSkeletalMeshAsset()->GetName().ToLower();
				if (SAd.Contains(TEXT("ceset")) || SAd.Contains(TEXT("glass")) || SAd.Contains(TEXT("wall")) || SAd.Contains(TEXT("floor")) || SAd.Contains(TEXT("door"))
					|| SAd.Contains(TEXT("rug")) || SAd.Contains(TEXT("lamp")))
				{
					continue;
				}
				GOnbellek.Add({ SA, SK, SB, SAd.Contains(TEXT("chair")) || SAd.Contains(TEXT("sandalye")) || SAd.Contains(TEXT("stool")) });
			}
			GOnbellekHazir = true;
		}

		for (const FEsyaOnbellek& E : GOnbellek)
		{
			AActor* A = E.A.Get();
			if (!A || (E.bSandalye && !bSandalye))
			{
				continue;
			}
			const FBox K = E.K;
			const FVector Boy = E.Boy;
			const float Yukseklik = static_cast<float>(K.Max.Z - P.Z);
			if (Yukseklik < 35.f || Yukseklik > 420.f)   // 22.12: 260 -> 420: uzun raflar (Depo_Raf2 372 cm, kitaplıklar) hiç aday olmuyordu
			{
				continue;
			}
			const FVector Merk = K.GetCenter();
			if (FVector::Dist2D(Merk, P) - FMath::Max(Boy.X, Boy.Y) * 0.5f > Yaricap)
			{
				continue;
			}

			// 22.12: uzun iskelet mesh raflar (Depo_Raf2, wooden_storage_shelf) tek dolu kutu çarpışmalı: raf katları ışınla bulunamaz.
			// Göz hizasına yakın 2 kat (zeminden 100 ve 122 cm) elle tanımlanır; nokta rafın odaya bakan yüzüne yakın alınır.
			const ASkeletalMeshActor* RafA = Cast<ASkeletalMeshActor>(A);
			const bool bTahtaRaf = RafA && RafA->GetSkeletalMeshComponent()->GetSkeletalMeshAsset()
				&& RafA->GetSkeletalMeshComponent()->GetSkeletalMeshAsset()->GetName().Contains(TEXT("wooden_storage_shelf"));
			if (bTahtaRaf || (RafA && Boy.Z > 200.0 && Boy.X > 60.0 && Boy.Y > 60.0))
			{
				// 22.12: wooden_storage_shelf tahtaları ölçüldü: aktör köküne göre yükseklik 81 ve 140, uzunluk yerel X ekseninde.
				if (bTahtaRaf)
				{
					const FTransform T = A->GetActorTransform();
					const double On = T.InverseTransformPosition(P).Y >= 0.0 ? 12.0 : -12.0;   // odaya bakan kenar
					const double Lx = R.FRandRange(-85.f, 80.f);
					for (const double KatH : { 81.0, 140.0 })
					{
						const FVector Aday = T.TransformPosition(FVector(Lx, On, KatH + 0.6));
						FCollisionQueryParams GP3(SCENE_QUERY_STAT(AnahtarRafGorus), false);
						GP3.AddIgnoredActor(A);
						GP3.AddIgnoredActors(Yoksay);
						if (!W->LineTraceTestByChannel(P + FVector(0.0, 0.0, 90.0), Aday, ECC_Visibility, GP3))
						{
							Adaylar.Add({ Aday, A });
						}
					}
					continue;
				}
				const FVector2D Yon = FVector2D(P.X - Merk.X, P.Y - Merk.Y).GetSafeNormal();
				const double Ix = FMath::Clamp(Yon.X * Boy.X * 0.38, -Boy.X * 0.4, Boy.X * 0.4);
				const double Iy = FMath::Clamp(Yon.Y * Boy.Y * 0.38, -Boy.Y * 0.4, Boy.Y * 0.4);
				for (const double KatH : { 100.0, 122.0 })
				{
					const FVector Aday(Merk.X + Ix, Merk.Y + Iy, P.Z + KatH);
					FCollisionQueryParams GP2(SCENE_QUERY_STAT(AnahtarRafGorus), false);
					GP2.AddIgnoredActor(A);
					GP2.AddIgnoredActors(Yoksay);
					if (W->LineTraceTestByChannel(P + FVector(0.0, 0.0, 90.0), Aday, ECC_Visibility, GP2))
					{
						continue;   // arada duvar var: başka odanın rafı
					}
					Adaylar.Add({ Aday, A });
				}
				continue;
			}

			// Üst yüzeyde rastgele noktalar dene (yatak başlığı gibi yüksek parçaların yanındaki yatak yüzeyi de bulunsun).
			const double MX = FMath::Min(Boy.X * 0.5 - 6.0, Boy.X * 0.4);
			const double MY = FMath::Min(Boy.Y * 0.5 - 6.0, Boy.Y * 0.4);
				int32 Bulunan = 0;
			TArray<double, TInlineAllocator<4>> BulunanZ;
			for (int32 Deneme = 0; Deneme < 14; ++Deneme)
			{
				const double X = Merk.X + R.FRandRange(-static_cast<float>(MX), static_cast<float>(MX));
				const double Y = Merk.Y + R.FRandRange(-static_cast<float>(MY), static_cast<float>(MY));
				FCollisionQueryParams Par(SCENE_QUERY_STAT(AnahtarYuzey), /*bTraceComplex*/ true);
				Par.AddIgnoredActors(Yoksay);
				FHitResult V;
				// Işın kutunun tepesinden zemine yakın bir seviyeye iner: koltuk oturağı / masa gibi yüzeyler kutu tepesinin (arkalık) çok altındadır.
				if (!W->LineTraceSingleByChannel(V, FVector(X, Y, (Deneme % 4 == 0) ? K.Max.Z + 30.0 : FMath::Min(K.Max.Z + 30.0, P.Z + (Deneme % 4 == 1 ? 125.0 : (Deneme % 4 == 2 ? 100.0 : 75.0)))), FVector(X, Y, P.Z + 30.0), ECC_Visibility, Par)
					|| V.GetActor() != A || V.ImpactNormal.Z < 0.85f || V.bStartPenetrating)
				{
					++GYuzeySay[1]; continue;
				}
				const double YuzeyH = V.ImpactPoint.Z - P.Z;   // gerçek yüzey: elle uzanılabilir yükseklik
				if (YuzeyH < 35.0 || YuzeyH > 125.0)
				{
					++GYuzeySay[2]; continue;
				}
				const FVector Aday = V.ImpactPoint + FVector(0.0, 0.0, 0.6);
				// 25.12: mutfaktaki uzun rafin en ust kati goz hizasinin ustunde: 2. katta hicbir durustan alinamiyor (AlmaTest).
				if (const AStaticMeshActor* RafS = Cast<AStaticMeshActor>(A))
				{
					if (Aday.Z - (Aday.Z > 620.0 ? 643.0 : 351.0) > 145.0 && RafS->GetStaticMeshComponent()->GetStaticMesh()->GetName().Contains(TEXT("Shelf_Tall"))) { continue; }
				}

				// Başka bir etkileşim nesnesine (not, görev nesnesi) çok yakınsa bu noktayı kullanma.
				bool bEtkilesimYakin = false;
				for (const FVector& En : GEtkilesimNoktalari)
				{
					if (FVector::Dist2D(En, Aday) < GEtkilesimMesafe && FMath::Abs(En.Z - Aday.Z) < 80.0)
					{
						bEtkilesimYakin = true;
						break;
					}
				}
				if (bEtkilesimYakin)
				{
					++GYuzeySay[7];
					continue;
				}

				// Düz taban: çevresinde 6 cm'de aynı eşyanın aynı yüksekliğindeki yüzey (kenar, eğri yüzey, ince şey değil).
				bool bDuz = true;
				for (const FVector2D& Of : { FVector2D(6, 0), FVector2D(-6, 0), FVector2D(0, 6), FVector2D(0, -6) })
				{
					FHitResult V2;
					if (!W->LineTraceSingleByChannel(V2, Aday + FVector(Of.X, Of.Y, 12.0), Aday + FVector(Of.X, Of.Y, -12.0), ECC_Visibility, Par)
						|| V2.GetActor() != A || FMath::Abs(V2.ImpactPoint.Z - V.ImpactPoint.Z) > 2.5)
					{
						bDuz = false;
						break;
					}
				}
				if (!bDuz)
				{
					++GYuzeySay[3];
					continue;
				}
				// Anahtarın kapladığı hacim boş olmalı (eşyanın içine / başka nesnenin altına girmesin).
				FCollisionQueryParams HP(SCENE_QUERY_STAT(AnahtarHacim), false);
				HP.AddIgnoredActor(A);
				HP.AddIgnoredActors(Yoksay);
				if (W->OverlapBlockingTestByChannel(Aday + FVector(0.0, 0.0, 3.2), FQuat::Identity, ECC_Visibility,
					FCollisionShape::MakeBox(FVector(4.f, 4.f, 2.f)), HP))
				{
					++GYuzeySay[4];
					continue;
				}

				// Görüş: nokta ile eşya arasında duvar olmasın (başka odanın eşyası seçilmesin).
				FCollisionQueryParams GP(SCENE_QUERY_STAT(AnahtarYuzeyGorus), false);
				GP.AddIgnoredActor(A);
				GP.AddIgnoredActors(Yoksay);
				// Alçak bir ışın ara mobilyaya (sandalye, bilgisayar) takılabilir; yüksek ışın yalnız duvarı sayar.
				const bool bAlcakEngelli = W->LineTraceTestByChannel(P + FVector(0.0, 0.0, 90.0), Aday + FVector(0.0, 0.0, 15.0), ECC_Visibility, GP);
				const bool bYuksekEngelli = W->LineTraceTestByChannel(P + FVector(0.0, 0.0, 180.0), Aday + FVector(0.0, 0.0, 60.0), ECC_Visibility, GP);
				if (bAlcakEngelli && bYuksekEngelli)
				{
					++GYuzeySay[5];
					continue;
				}
				// 22.12: erişim testinde (PIE, 370 yerin tamamı) hiçbir ayakta konumdan alınamayan 4 yer; anahtar buraya konmaz.
				{
					static const FVector Yasak[] = { FVector(1985, 2495, 431), FVector(833, 2743, 752), FVector(2077, 2719, 708), FVector(2377, 3812, 714) };
					bool bYasak = false;
					for (const FVector& YasakNokta : Yasak) { if (FVector::Dist(YasakNokta, Aday) < 14.0) { bYasak = true; break; } }
					if (bYasak) { continue; }
				}
				++GYuzeySay[6];
				if (BulunanZ.ContainsByPredicate([&Aday](double Zv) { return FMath::Abs(Zv - Aday.Z) < 8.0; })) { continue; }
				Adaylar.Add({ Aday, A });
				BulunanZ.Add(Aday.Z);
				if (++Bulunan >= 3) { break; }   // 20.12: ayni mobilyada birden cok raf/kat seviyesi aday olur
			}
		}
		if (GToplayici)
		{
			for (const FAday& D : Adaylar)
			{
				FToplananYer Y;
				Y.Nokta = D.Nokta;
				Y.Tur = TEXT("yuzey");
				Y.A = D.Aktor;
				GToplayici->Add(Y);
			}
			return false;
		}
		if (Adaylar.Num() == 0)
		{
			return false;
		}

		// Önce henüz anahtar konmamış eşyalar; hepsi doluysa yine de birini seç.
		TArray<FAday> Taze;
		for (const FAday& A : Adaylar)
		{
			if (!Kullanilan.Contains(A.Aktor))
			{
				Taze.Add(A);
			}
		}
		const TArray<FAday>& Havuz = Taze.Num() > 0 ? Taze : Adaylar;
		const FAday& Secilen = Havuz[R.RandRange(0, Havuz.Num() - 1)];
		Kullanilan.Add(Secilen.Aktor);
		Out = Secilen.Nokta;
		return true;
	}

	/**
	 * 17.11: anahtarlar çoğunlukla ÇEKMECE ve DOLAP İÇİNDE durur. `P` çevresindeki çekmecelerin iç tabanında, ya da dolap kapağının
	 * arkasındaki gövde içi tabanda (kapak kapalıyken gizli) bir nokta arar. Çekmece içine konan anahtar çekmeceye bağlanır (onunla kayar).
	 * Ebeveyn: bağlanacak aktör (çekmece) ya da nullptr (dolap gövdesi sabit).
	 */
	bool KonteynerIciKademe(UWorld* W, const FVector& P, FRandomStream& R, const TArray<AActor*>& Yoksay,
		TSet<const AActor*>& Kullanilan, FVector& Out, AActor*& Ebeveyn, AActor*& KapOut, float Yaricap)
	{
		struct FAday { FVector Nokta; AActor* Kap; AActor* Ebv; FIntVector Hucre; };
		TArray<FAday> Adaylar;
		Ebeveyn = nullptr;
		KapOut = nullptr;

		// Gövde adayları (dolap kapağı arkası için): hareketli olmayan, makul boyda eşyalar.
		TArray<AStaticMeshActor*> Govdeler;
		TArray<AStaticMeshActor*> Parcalar;
		for (TActorIterator<AStaticMeshActor> It(W); It; ++It)
		{
			AStaticMeshActor* A = *It;
			const UStaticMeshComponent* C = A->GetStaticMeshComponent();
			if (!C || !C->GetStaticMesh() || A->IsHidden() || !C->IsVisible())
			{
				continue;
			}
			const FBox KK = C->Bounds.GetBox();
			if (FVector::Dist2D(KK.GetCenter(), P) > Yaricap + 120.0)
			{
				continue;
			}
			if (AMobilyaYoneticisi::HareketliParcaMi(A))
			{
				Parcalar.Add(A);
			}
			else
			{
				const FVector BB = KK.GetSize();
				const FString Ad = C->GetStaticMesh()->GetName().ToLower();
				if (BB.Z >= 25.0 && BB.Z <= 250.0 && FMath::Max(BB.X, BB.Y) <= 450.0
					&& !Ad.Contains(TEXT("wall")) && !Ad.Contains(TEXT("floor")) && !Ad.Contains(TEXT("ceiling")) && !Ad.Contains(TEXT("duvar"))
					&& !Ad.Contains(TEXT("zemin")) && !Ad.Contains(TEXT("tavan")) && !Ad.Contains(TEXT("doorframe")))
				{
					Govdeler.Add(A);
				}
			}
		}

		// 22.12: MinH: yerdeki sandıkların iç tabanı zeminden yalnız 2-6 cm yüksekte; 12 cm şartı bütün sandıkları eliyordu (sandık sayımı 0 çıkıyordu).
		auto Erisilebilir = [&](const FVector& Nokta, const AActor* Kap, double MinH = 12.0) -> bool
		{
			const double H = Nokta.Z - P.Z;
			if (H < MinH || H > 150.0 || FVector::Dist2D(Nokta, P) > Yaricap)
			{
				++GKapSay[6];
				return false;
			}
			FCollisionQueryParams GP(SCENE_QUERY_STAT(AnahtarKapGorus), false);
			GP.AddIgnoredActor(Kap);
			GP.AddIgnoredActors(Yoksay);
			// Hedef: kabın (çekmece/kapak) dışa bakan yüzü; içindeki nokta gövdenin arkasında kaldığı için oraya bakılmaz.
			const FBox KapKutu = Kap->GetComponentsBoundingBox();
			const FVector KapMerk = KapKutu.GetCenter();
			const double KapYari = FMath::Max(KapKutu.GetSize().X, KapKutu.GetSize().Y) * 0.5 + 3.0;
			auto Hedefle = [&](const FVector& Bas) -> FVector
			{
				const FVector Yon = (KapMerk - Bas).GetSafeNormal();
				return KapMerk - Yon * KapYari;
			};
			const bool bAlcak = W->LineTraceTestByChannel(P + FVector(0.0, 0.0, 90.0), Hedefle(P + FVector(0.0, 0.0, 90.0)), ECC_Visibility, GP);
			const bool bYuksek = W->LineTraceTestByChannel(P + FVector(0.0, 0.0, 180.0), Hedefle(P + FVector(0.0, 0.0, 180.0)), ECC_Visibility, GP);
			return !(bAlcak && bYuksek);
		};

		for (AStaticMeshActor* A : Parcalar)
		{
			UStaticMeshComponent* C = A->GetStaticMeshComponent();
			const FString Ad = C->GetStaticMesh()->GetName().ToLower();
			const bool bCekmece = Ad.Contains(TEXT("_drawer_")) || (Ad.Contains(TEXT("gothiccommode")) && Ad.Contains(TEXT("_door")));
			const bool bKapak = !bCekmece && Ad.Contains(TEXT("_door"));
			const bool bKapagi = !bCekmece && !bKapak && Ad.Contains(TEXT("_lid")) && (Ad.Contains(TEXT("crate")) || Ad.Contains(TEXT("chest")));   // 20.12: sandik/kutu kapagi
			if (!bCekmece && !bKapak && !bKapagi)
			{
				continue;
			}
			if (Kullanilan.Contains(A))
			{
				continue;
			}
			const FBox K = C->Bounds.GetBox();
			const FVector Boy = K.GetSize();
			const FVector Merk = K.GetCenter();

			++GKapSay[bCekmece ? 0 : 2];
			if (bCekmece)
			{
				// Çekmece iç tabanı: bileşene karmaşık ışın, kutunun ortasından aşağı. Yalnız alt kısımdaki yukarı bakan yüzey kabul.
				for (int32 Deneme = 0; Deneme < 6; ++Deneme)
				{
					const double X = Merk.X + R.FRandRange(-static_cast<float>(Boy.X * 0.28), static_cast<float>(Boy.X * 0.28));
					const double Y = Merk.Y + R.FRandRange(-static_cast<float>(Boy.Y * 0.28), static_cast<float>(Boy.Y * 0.28));
					FHitResult V;
					FCollisionQueryParams Par(SCENE_QUERY_STAT(AnahtarCekmece), true);
					if (!C->LineTraceComponent(V, FVector(X, Y, K.Max.Z + 1.0), FVector(X, Y, K.Min.Z - 1.0), Par)
						|| V.bStartPenetrating || V.ImpactNormal.Z < 0.85f
						|| V.ImpactPoint.Z - K.Min.Z < 1.0 || V.ImpactPoint.Z - K.Min.Z > Boy.Z * 0.62)
					{
						++GKapSay[1];
						continue;
					}
					const FVector Aday = V.ImpactPoint + FVector(0.0, 0.0, 0.6);
					if (GEsyaBoyu <= K.Max.Z - Aday.Z + 2.0 && Erisilebilir(Aday, A))   // usteki cekmeceye tasmasin
					{
						Adaylar.Add({ Aday, A, A, KabHucresi(Merk) });
						break;
					}
				}
			}
			else if (bKapagi)
			{
				// 20.12: sandik/kutu kapagi: kapagin altindaki govdenin (sandik tabani) ic tabani. Kapak kapaliyken esya alinamaz (kap = kapak parcasi).
				AStaticMeshActor* Govde = nullptr;
				double EnBuyuk = 0.0;
				for (AStaticMeshActor* G : Govdeler)
				{
					const FBox GKG = G->GetStaticMeshComponent()->Bounds.GetBox().ExpandBy(14.0);
					if (GKG.IsInside(Merk))
					{
						const double Hacim = GKG.GetVolume();
						if (Hacim > EnBuyuk) { EnBuyuk = Hacim; Govde = G; }
					}
				}
				if (!Govde) { ++GKapSay[3]; continue; }
				UStaticMeshComponent* GC = Govde->GetStaticMeshComponent();
				const FBox GK = GC->Bounds.GetBox();
				const FVector GB = GK.GetSize();
				for (int32 Deneme = 0; Deneme < 6; ++Deneme)
				{
					const double X = GK.GetCenter().X + R.FRandRange(-static_cast<float>(GB.X * 0.28), static_cast<float>(GB.X * 0.28));
					const double Y = GK.GetCenter().Y + R.FRandRange(-static_cast<float>(GB.Y * 0.28), static_cast<float>(GB.Y * 0.28));
					FHitResult V;
					FCollisionQueryParams Par(SCENE_QUERY_STAT(AnahtarSandik), true);
					if (!GC->LineTraceComponent(V, FVector(X, Y, GK.Max.Z + 1.0), FVector(X, Y, GK.Min.Z - 1.0), Par)
						|| V.bStartPenetrating || V.ImpactNormal.Z < 0.85f
						|| V.ImpactPoint.Z - GK.Min.Z < 1.0 || V.ImpactPoint.Z - GK.Min.Z > GB.Z * 0.62)
					{
						++GKapSay[4];
						continue;
					}
					const FVector Aday = V.ImpactPoint + FVector(0.0, 0.0, 0.6);
					FCollisionQueryParams HP(SCENE_QUERY_STAT(AnahtarSandikHacim), false);
					HP.AddIgnoredActor(Govde);
					HP.AddIgnoredActor(A);
					HP.AddIgnoredActors(Yoksay);
					if (W->OverlapBlockingTestByChannel(Aday + FVector(0.0, 0.0, 1.2 + FMath::Max(2.f, GEsyaBoyu * 0.5f)), FQuat::Identity, ECC_Visibility,
						FCollisionShape::MakeBox(FVector(4.f, 4.f, FMath::Max(2.f, GEsyaBoyu * 0.5f))), HP))
					{
						++GKapSay[5];
						continue;
					}
					if (GEsyaBoyu <= GK.Max.Z - Aday.Z + 6.0 && Erisilebilir(Aday, A, -20.0))   // 22.12: yerdeki sandığın iç tabanı zeminden 2-6 cm; alt sınır kalktı
					{
						Adaylar.Add({ Aday, A, nullptr, KabHucresi(Merk) });
						break;
					}
				}
			}
			else
			{
				// Dolap kapağı: kapağın arkasındaki gövde içi taban. Gövde = kapak merkezini içeren en büyük hacimli eşya.
				AStaticMeshActor* Govde = nullptr;
				double EnBuyuk = 0.0;
				for (AStaticMeshActor* G : Govdeler)
				{
					const FBox GK = G->GetStaticMeshComponent()->Bounds.GetBox().ExpandBy(6.0);
					if (GK.IsInside(Merk))
					{
						const double Hacim = GK.GetVolume();
						if (Hacim > EnBuyuk)
						{
							EnBuyuk = Hacim;
							Govde = G;
						}
					}
				}
				if (!Govde)
				{
					++GKapSay[3];
					continue;
				}
				UStaticMeshComponent* GC = Govde->GetStaticMeshComponent();
				const FBox GK = GC->Bounds.GetBox();
				// Kapağın ince ekseni (yatay): iç yön gövde merkezine doğru.
				const bool bXInce = Boy.X < Boy.Y;
				const FVector GMerk = GK.GetCenter();
				FVector Ic = bXInce ? FVector(FMath::Sign(GMerk.X - Merk.X), 0.0, 0.0) : FVector(0.0, FMath::Sign(GMerk.Y - Merk.Y), 0.0);
				if (Ic.IsNearlyZero())
				{
					continue;
				}
				for (int32 Deneme = 0; Deneme < 5; ++Deneme)
				{
					const double Derin = 9.0 + Deneme * 4.0;
					FVector Q = Merk + Ic * (0.5 * (bXInce ? Boy.X : Boy.Y) + Derin);
					Q.Z = K.Min.Z + Boy.Z * 0.4;
					const FVector Yan = bXInce ? FVector(0.0, 1.0, 0.0) : FVector(1.0, 0.0, 0.0);
					Q += Yan * R.FRandRange(-static_cast<float>(Boy.Size() * 0.12), static_cast<float>(Boy.Size() * 0.12));
					FHitResult V;
					FCollisionQueryParams Par(SCENE_QUERY_STAT(AnahtarDolap), true);
					if (!GC->LineTraceComponent(V, Q, FVector(Q.X, Q.Y, GK.Min.Z - 1.0), Par)
						|| V.bStartPenetrating || V.ImpactNormal.Z < 0.85f || V.ImpactPoint.Z > Q.Z - 3.0)
					{
						++GKapSay[4];
						continue;
					}
					const FVector Aday = V.ImpactPoint + FVector(0.0, 0.0, 0.6);
					FCollisionQueryParams HP(SCENE_QUERY_STAT(AnahtarDolapHacim), false);
					HP.AddIgnoredActor(Govde);
					HP.AddIgnoredActor(A);
					HP.AddIgnoredActors(Yoksay);
					if (W->OverlapBlockingTestByChannel(Aday + FVector(0.0, 0.0, 1.2 + FMath::Max(2.f, GEsyaBoyu * 0.5f)), FQuat::Identity, ECC_Visibility,
						FCollisionShape::MakeBox(FVector(4.f, 4.f, FMath::Max(2.f, GEsyaBoyu * 0.5f))), HP))
					{
						++GKapSay[5];
						continue;
					}
					if (Erisilebilir(Aday, A))
					{
						Adaylar.Add({ Aday, A, nullptr, KabHucresi(Merk) });
						break;
					}
				}
			}
		}
		if (GToplayici)
		{
			for (const FAday& D : Adaylar)
			{
				FToplananYer Y;
				Y.Nokta = D.Nokta;
				const AStaticMeshActor* KA = Cast<AStaticMeshActor>(D.Kap);
				const FString Mn = (KA && KA->GetStaticMeshComponent() && KA->GetStaticMeshComponent()->GetStaticMesh())
					? KA->GetStaticMeshComponent()->GetStaticMesh()->GetName().ToLower() : FString();
				Y.Tur = Mn.Contains(TEXT("_lid")) ? TEXT("sandik") : ((Mn.Contains(TEXT("_drawer_")) || Mn.Contains(TEXT("gothiccommode"))) ? TEXT("cekmece") : TEXT("dolap"));
				Y.A = D.Kap;
				GToplayici->Add(Y);
			}
			return false;
		}
		if (Adaylar.Num() == 0)
		{
			return false;
		}
		// Eşit dağılım: en az yüklü eşyalardan seç; bir eşyaya (çekmeceli dolap/masa) en fazla KABA_AZAMI_ANAHTAR anahtar.
		int32 EnAz = MAX_int32;
		for (const FAday& D : Adaylar)
		{
			EnAz = FMath::Min(EnAz, GKabYuku.FindRef(D.Hucre));
		}
		if (EnAz >= KABA_AZAMI_ANAHTAR)
		{
			return false;
		}
		TArray<int32> Uygun;
		for (int32 i = 0; i < Adaylar.Num(); ++i)
		{
			if (GKabYuku.FindRef(Adaylar[i].Hucre) == EnAz)
			{
				Uygun.Add(i);
			}
		}
		const FAday& S = Adaylar[Uygun[R.RandRange(0, Uygun.Num() - 1)]];
		GKabYuku.FindOrAdd(S.Hucre)++;
		Kullanilan.Add(S.Kap);
		Out = S.Nokta;
		Ebeveyn = S.Ebv;
		KapOut = S.Kap;
		return true;
	}

	/** Kademeli arama: önce yakın (masa/yatak/dolap...), sonra sandalye dahil, sonra geniş yarıçap. */
	bool MobilyaYuzeyiBul(UWorld* W, const FVector& P, FRandomStream& R, const TArray<AActor*>& Yoksay,
		TSet<const AActor*>& Kullanilan, FVector& Out)
	{
		FMemory::Memzero(GYuzeySay);
		const bool bBulundu = MobilyaYuzeyiKademe(W, P, R, Yoksay, Kullanilan, Out, 350.f, false)
			|| MobilyaYuzeyiKademe(W, P, R, Yoksay, Kullanilan, Out, 350.f, true)
			|| MobilyaYuzeyiKademe(W, P, R, Yoksay, Kullanilan, Out, 700.f, false)
			|| MobilyaYuzeyiKademe(W, P, R, Yoksay, Kullanilan, Out, 700.f, true);
		return bBulundu;
	}
}

void AAnahtarDagitici::AnahtarlariYerlestir(FRandomStream& Rastgele, bool bYalnizYeniler)
{
	UWorld* Dunya = GetWorld();
	if (!Dunya)
	{
		return;
	}

	GOnbellekHazir = false;   // eşya adayları bu turda yeniden hesaplanır (bir kez)
	if (!bYalnizYeniler)
	{
		// Tam dağıtım: kap kayıtları ve kullanılan noktalar sıfırlanır. "Yalnız yeniler" (sarf eşyaları) turunda KORUNUR:
		// yoksa kapalı çekmecedeki anahtarların "kap kapalıyken alınamaz" kaydı silinirdi.
		GKabYuku.Reset();
		GZeminEsya.Reset();
		GAnahtarKabi.Reset();
		GKullanilanNoktalar.Reset();
		GAskiKullanilan.Reset();
		GYerlesenKonumlar.Reset();
	}

	// Grup -> noktalar
	TMap<int32, TArray<FVector>> Gruplar;
	for (TActorIterator<ATargetPoint> It(Dunya); It; ++It)
	{
		for (const FName& Etiket : It->Tags)
		{
			const FString S = Etiket.ToString();
			if (S.StartsWith(TEXT("AnahtarKatman|")))
			{
				const FVector Nk = It->GetActorLocation();
				// Sarf eşyası, bir anahtarın oturduğu noktaya konmasın.
				const bool bAnahtarNoktasi = bYalnizYeniler
					&& GKullanilanNoktalar.ContainsByPredicate([&Nk](const FVector& U) { return FVector::DistSquared(U, Nk) < 25.0; });
				if (!bAnahtarNoktasi)
				{
					Gruplar.FindOrAdd(FCString::Atoi(*S.RightChop(14))).Add(Nk);
				}
				break;
			}
		}
	}

	TArray<AActor*> Anahtarlar;
	TArray<AActor*> Yoksay;
	for (TActorIterator<AActor> It(Dunya); It; ++It)
	{
		const FString Sinif = It->GetClass()->GetName();
		if (Sinif.StartsWith(TEXT("bm_key")) || Sinif.StartsWith(TEXT("neckale")))
		{
			Yoksay.Add(*It);
			if (Sinif.StartsWith(TEXT("bm_key")) || (Sinif.StartsWith(TEXT("neckale")) && GMuhurGrup.Contains(*It)))
			{
				Anahtarlar.Add(*It);
			}
		}
	}

	// 07.12: anahtar, planlanan nokta ile AYNI bölgede (oda) kalmalı. Kap/yüzey arama yarıçapı duvarlara bakmadığı için
	// koridor noktasındaki anahtar kilitli bir odanın dolabına düşebiliyordu (soft lock). Bölge, çözücünün kullandığı
	// harita bölgeleriyle aynı tanımdan gelir.
	UMahzenHaritaAltSistemi* BolgeHarita = Dunya->GetSubsystem<UMahzenHaritaAltSistemi>();
	if (BolgeHarita && !BolgeHarita->Hazir())
	{
		BolgeHarita->Kur();
	}
	const bool bBolgeKontrol = BolgeHarita && BolgeHarita->Hazir();
	// 22.12: evin DIŞINA düşen havuz noktaları atılır. Giriş/koridor havuzunda ön kapının ötesinde (dış koridor bölgesi) nokta vardı;
	// buradan hiçbir yüzey bölge denetimini geçemiyor, anahtar da o noktanın zeminine (evin dışına) konuyordu.
	if (bBolgeKontrol)
	{
		int32 DisAtilan = 0;
		for (TPair<int32, TArray<FVector>>& C : Gruplar)
		{
			for (int32 i = C.Value.Num() - 1; i >= 0; --i)
			{
				const int32 B = BolgeHarita->BolgeNo(C.Value[i]);
				if (B != INDEX_NONE && BolgeHarita->BolgeAdi(B).Contains(TEXT("dış koridoru")))
				{
					C.Value.RemoveAtSwap(i);
					++DisAtilan;
				}
			}
		}
		if (DisAtilan > 0)
		{
			UE_LOG(LogTemp, Log, TEXT("AnahtarDagitici: evin disindaki %d havuz noktasi atildi"), DisAtilan);
		}
	}
	int32 BolgeRed = 0;
	int32 Yerlesen = 0;
	int32 Zeminde = 0;
	int32 Mobilyada = 0;
	int32 Konteynerde = 0;
	// 18.12: kullanılan mobilya kümesi sarf turuna da taşınır (önceden her tur boş başlıyor, aynı masaya yine eşya konuyordu).
	static TSet<const AActor*> GKaliciKullanilan;
	if (!bYalnizYeniler) { GKaliciKullanilan.Reset(); }
	TSet<const AActor*>& KullanilanEsyalar = GKaliciKullanilan;
	// 18.12: koridorlarda ve boş odalarda anahtar yere konmaz; tavandan ipe asılı kese/fener askılarına ("AnahtarAski" noktaları,
	// göz hizasında) asılır. Nokta, anahtarın havuz noktasıyla AYNI bölgede olmalı.
	TArray<FVector> AskiNoktalari;
	TArray<bool> AskiDolu;
	TArray<AActor*> AskiKapaklari;   // duvar kapsülü noktalarında: kapsülün kapak aktörü (kapalıyken anahtar alınamaz); halat/askıda nullptr
	for (TActorIterator<ATargetPoint> It(Dunya); It; ++It)
	{
		if (It->Tags.Contains(FName(TEXT("AnahtarAski"))))
		{
			const FVector AN = It->GetActorLocation();
			AActor* KapsulKapagi = nullptr;
			for (const FName& Et : It->Tags)
			{
				const FString ES = Et.ToString();
				if (ES.StartsWith(TEXT("KapsulKapak|")))
				{
					const FName KapAd(*ES.RightChop(12));
					for (TActorIterator<AActor> KIt(Dunya); KIt; ++KIt)
					{
						if (KIt->GetFName() == KapAd)
						{
							KapsulKapagi = *KIt;
							break;
						}
					}
					break;
				}
			}
			AskiKapaklari.Add(KapsulKapagi);
			AskiNoktalari.Add(AN);
			AskiDolu.Add(GAskiKullanilan.ContainsByPredicate([&AN](const FVector& U) { return FVector::DistSquared(U, AN) < 25.0; }));
		}
	}
	// Tanı: her askı/kapsül noktasının bölgesi ve o bölgede havuz noktası olan gruplar (0 grup = o nokta hiç kullanılamaz).
	if (bBolgeKontrol && !bYalnizYeniler)
	{
		for (const FVector& AN : AskiNoktalari)
		{
			const int32 B = BolgeHarita->BolgeNo(AN - FVector(0.f, 0.f, 60.f));
			FString G;
			for (const TPair<int32, TArray<FVector>>& C : Gruplar)
			{
				if (B != INDEX_NONE && C.Value.ContainsByPredicate([&](const FVector& P) { return BolgeHarita->BolgeNo(P) == B; })) { G += FString::Printf(TEXT(" %d"), C.Key); }
			}
			UE_LOG(LogTemp, Log, TEXT("AnahtarAski tani: %s bolge '%s' gruplar:%s"), *AN.ToCompactString(), B == INDEX_NONE ? TEXT("yok") : *BolgeHarita->BolgeAdi(B), *G);
		}
	}
	// 22.12: 1. kat merdiven odasının eşyaları (grup 104) yere değil raf tahtalarının ve varilin üstündeki sabit yerlere konur.
	TArray<FVector> MerdivenYerleri;
	if (bBolgeKontrol)
	{
		auto Ekle = [&](const FVector& N)
		{
			if (N.Z < 360.0 || N.Z > 600.0) { return; }   // mahzendeki raf/variller de aynı bölge adını alıyor: yalnız 1. kat
			const int32 B = BolgeHarita->BolgeNo(N);
			if (B != INDEX_NONE && BolgeHarita->BolgeAdi(B) == TEXT("1. Kat Merdiven")) { MerdivenYerleri.Add(N); }
		};
		for (TActorIterator<ASkeletalMeshActor> It(Dunya); It; ++It)
		{
			const USkeletalMeshComponent* C = It->GetSkeletalMeshComponent();
			if (!C || !C->GetSkeletalMeshAsset() || !C->GetSkeletalMeshAsset()->GetName().Contains(TEXT("wooden_storage_shelf"))) { continue; }
			const FTransform T = It->GetActorTransform();
			for (const double Lz : { 81.6, 140.6 })
			{
				for (const double Lx : { -80.0, -35.0, 10.0, 55.0 }) { Ekle(T.TransformPosition(FVector(Lx, 12.0, Lz))); }
			}
		}
		for (TActorIterator<AStaticMeshActor> It(Dunya); It; ++It)
		{
			const UStaticMeshComponent* C = It->GetStaticMeshComponent();
			if (!C || !C->GetStaticMesh() || !C->GetStaticMesh()->GetName().Contains(TEXT("Barrel"))) { continue; }
			const FBox K = C->Bounds.GetBox();
			for (const double Dx : { -13.0, 13.0 })
			{
				FVector N(K.GetCenter().X + Dx, K.GetCenter().Y, K.Max.Z);
				FHitResult V;
				FCollisionQueryParams VP(SCENE_QUERY_STAT(AnahtarVaril), true);
				if (Dunya->LineTraceSingleByChannel(V, N + FVector(0.0, 0.0, 20.0), N - FVector(0.0, 0.0, 20.0), ECC_Visibility, VP) && V.GetActor() == *It)
				{
					N.Z = V.ImpactPoint.Z;
				}
				Ekle(N + FVector(0.0, 0.0, 0.6));
			}
		}
	}
	for (AActor* A : Anahtarlar)
	{
		FIntProperty* KP = FindFProperty<FIntProperty>(A->GetClass(), TEXT("KatmanNo"));
		const int32* MuhurGrubu = GMuhurGrup.Find(A);
		if (!KP && !MuhurGrubu)
		{
			continue;
		}
		int32 Grup = MuhurGrubu ? *MuhurGrubu : KP->GetPropertyValue_InContainer(A);
		if (Grup <= 0)
		{
			continue;
		}
		TArray<FVector>* Havuz = Gruplar.Find(Grup);
			if ((!Havuz || Havuz->Num() == 0) && !EsyaAdiOku(A).Contains(TEXT("anahtar")))
			{
				// 20.12: odanın boş noktası bitti (anahtarlar/önceki eşyalar kullandı): sarf eşyası ya da mühür koridorda doğduğu yerde
				// kalmasın; aynı kattaki en çok boş noktası olan odaya taşınır (anahtarlara dokunulmaz: onların erişim sırası bozulmasın).
				const bool bKat2 = (Grup >= Kat2GrupBaslangic);
				int32 EnIyiGrup = INDEX_NONE;
				int32 EnIyiPuan = 0;
				for (const TPair<int32, TArray<FVector>>& C : Gruplar)
				{
					if (C.Key == SerbestKatman || C.Key >= 200 || C.Value.Num() == 0) { continue; }
					if (!MuhurGrubu && C.Key == Kat2GrupBaslangic + OdaGrupOfseti(EMahzenOda::Merdiven)) { continue; }   // 22.12: sarf eşyası 2. kat merdivene taşınmaz
					const int32 Puan = C.Value.Num() + (((C.Key >= Kat2GrupBaslangic) == bKat2) ? 1000 : 0);
					if (Puan > EnIyiPuan) { EnIyiPuan = Puan; EnIyiGrup = C.Key; }
				}
				if (EnIyiGrup != INDEX_NONE)
				{
					Grup = EnIyiGrup;
					Havuz = Gruplar.Find(Grup);
					if (KP && !MuhurGrubu) { KP->SetPropertyValue_InContainer(A, Grup); }
				}
			}
		if (!Havuz || Havuz->Num() == 0)
		{
			UE_LOG(LogTemp, Warning, TEXT("AnahtarDagitici: grup %d icin nokta yok, anahtar kendi haline birakildi"), Grup);
			continue;
		}

		// Aynı oda grubundan, üstüne eşya bulunan bir nokta bulunana kadar birkaç noktayı dene (anahtar yerde kalmasın);
		// hiçbirinde eşya yoksa ilk seçilen noktanın zeminine konur. Kullanılan nokta havuzdan çıkarılır.
		FCollisionQueryParams Par(SCENE_QUERY_STAT(AnahtarZemin), /*bTraceComplex*/ true, A);
		Par.AddIgnoredActors(Yoksay);

		TArray<int32> Siralama;
		Siralama.Reserve(Havuz->Num());
		for (int32 i = 0; i < Havuz->Num(); ++i)
		{
			Siralama.Add(i);
		}
		for (int32 i = Siralama.Num() - 1; i > 0; --i)   // Fisher-Yates (tohumlu)
		{
			Siralama.Swap(i, Rastgele.RandRange(0, i));
		}
		const int32 DenemeSayisi = FMath::Min(Siralama.Num(), 8);

		FVector Hedef = FVector::ZeroVector;
		int32 SecilenIdx = Siralama[0];
		bool bMobilyaBulundu = false;
		bool bYedekZeminde = false;
		AActor* SecEbeveyn = nullptr;                              // çekmeceye konduysa anahtar ona bağlanır
		AActor* SecKap = nullptr;                                  // içine konduğu çekmece / dolap kapağı (açıkken alınabilir)
		// 18.11: HER anahtar önce çekmece/dolap içine; yalnız hiç kap bulunamazsa masa üstü/zemin
		bool bKonteynerde = false;
		GEsyaBoyu = 0.f;
		{
			TArray<UStaticMeshComponent*> Boylar;
			A->GetComponents<UStaticMeshComponent>(Boylar);
			for (const UStaticMeshComponent* M : Boylar)
			{
				if (M->GetStaticMesh() && M->IsVisible())
				{
					GEsyaBoyu = FMath::Max(GEsyaBoyu, static_cast<float>(M->Bounds.GetBox().Max.Z - A->GetActorLocation().Z));
				}
			}
		}
		bool bYedekAyarli = false;
		FVector YedekHedef = FVector::ZeroVector;
		// 18.12: kapsül/halat noktaları her tur RASTGELE kullanılır: önce olasılıkla (%40) denenir, tutmazsa normal mobilya araması,
		// o da bulamazsa son çare olarak yine askı denenir (anahtar yere düşmesin). Bölge denetimi (soft lock güvencesi) aynen geçerli.
		const bool bAskiAdayi = bBolgeKontrol && AskiNoktalari.Num() > 0 && EsyaAdiOku(A).Contains(TEXT("anahtar"));   // askılar yalnız anahtarlara; sarf eşyası bunları doldurmasın
		// 18.12: yakında (yatayda Yaricap cm, dikeyde 120 cm) başka bir eşya varsa aday reddedilir; böylece bir masada/çekmece sırasında
		// 4-5 eşya birden çıkmaz, eşyalar haritaya yayılır. Yaricap 0 = denetim kapalı (hiç yer bulunamazsa son çare).
		auto YakinVar = [&](const FVector& N, float Yaricap) -> bool
		{
			if (Yaricap <= 0.f) { return false; }
			for (const FVector& U : GYerlesenKonumlar)
			{
				if (FMath::Abs(U.Z - N.Z) < 120.f && FVector::DistSquared2D(U, N) < FMath::Square(Yaricap)) { return true; }
			}
			return false;
		};
		// bKoridor: aynı bölge yerine aynı KATIN koridorundaki askı/kapsüller (2. kat koridorunun kendi havuz grubu yok, hiç dolmuyordu).
		auto AskiDene = [&](float Yaricap, bool bKoridor = false)
		{
			for (int32 k = 0; k < DenemeSayisi && !bMobilyaBulundu; ++k)
			{
				const FVector P0 = (*Havuz)[Siralama[k]];
				const int32 BolgeP0 = BolgeHarita->BolgeNo(P0);
				if (BolgeP0 == INDEX_NONE)
				{
					continue;
				}
				TArray<int32> Uygun;
				for (int32 ai = 0; ai < AskiNoktalari.Num(); ++ai)
				{
					if (AskiDolu[ai] || YakinVar(AskiNoktalari[ai], Yaricap)) { continue; }
					const int32 BA = BolgeHarita->BolgeNo(AskiNoktalari[ai] - FVector(0.f, 0.f, 60.f));   // 22.12: 130 -> 60: 2. kat kapsulleri 1. kata dusuyordu
					const bool bUyar = !bKoridor ? BA == BolgeP0
						: (BA != INDEX_NONE && BolgeHarita->BolgeAdi(BA).Contains(TEXT("koridoru")) && !BolgeHarita->BolgeAdi(BA).Contains(TEXT("dış"))
							&& (AskiNoktalari[ai].Z > 600.0) == (P0.Z > 600.0));
					if (bUyar)
					{
						Uygun.Add(ai);
					}
				}
				if (Uygun.Num() > 0)
				{
					const int32 ai = Uygun[Rastgele.RandRange(0, Uygun.Num() - 1)];
					AskiDolu[ai] = true;
					GAskiKullanilan.Add(AskiNoktalari[ai]);
					Hedef = AskiNoktalari[ai];
					SecilenIdx = Siralama[k];
					bMobilyaBulundu = true;
					if (AskiKapaklari[ai])
					{
						SecKap = AskiKapaklari[ai];   // kapsül: kapak kapalıyken anahtar alınamaz, açılınca alınır
						bKonteynerde = true;
					}
					break;
				}
			}
		};
		if (Grup == Kat1GrupBaslangic + OdaGrupOfseti(EMahzenOda::Merdiven))
		{
			TArray<FVector> Bos;
			for (const FVector& N : MerdivenYerleri)
			{
				if (!GYerlesenKonumlar.ContainsByPredicate([&N](const FVector& U) { return FVector::DistSquared(U, N) < FMath::Square(20.0); })) { Bos.Add(N); }
			}
			if (Bos.Num() > 0)
			{
				Hedef = Bos[Rastgele.RandRange(0, Bos.Num() - 1)];
				bMobilyaBulundu = true;
			}
			UE_LOG(LogTemp, Log, TEXT("AnahtarDagitici: merdiven raf/varil %d yer, %d bos; %s -> %s"), MerdivenYerleri.Num(), Bos.Num(), *EsyaAdiOku(A), *Hedef.ToCompactString());
		}
		if (bAskiAdayi && Grup != SerbestKatman && Rastgele.FRand() < 0.4f)   // 20.12: koridorda yalnız 4 askı var; güvenlik anahtarları hep aynı 3-4 yere düşüyordu. Koridorda önce mobilya, askı son çare
		{
			AskiDene(150.f);
		}
		// 22.12: oda anahtarlarının küçük bir kısmı aynı katın koridor kapsülüne/halatına. Yalnız oda grupları (101..120);
		// merdiven odaları hariç (koridora geçmeden ulaşılıyorlar: kilitlenme riski).
		if (bAskiAdayi && !bMobilyaBulundu && Grup >= Kat1GrupBaslangic && Grup < Kat2GrupBaslangic + 10
			&& Grup != Kat1GrupBaslangic + OdaGrupOfseti(EMahzenOda::Merdiven) && Grup != Kat2GrupBaslangic + OdaGrupOfseti(EMahzenOda::Merdiven)
			&& Rastgele.FRand() < 0.15f)
		{
			AskiDene(150.f, true);
		}
		// Geçiş 0: grubun TÜM noktalarında yalnız kap (çekmece/dolap) ara. Geçiş 1: kap hiç yoksa masa/yatak üstü.
		// (Eskiden her noktada kapla birlikte yüzey de deneniyordu; ilk noktada yüzey bulununca kap hiç denenmiyordu.)
		for (int32 Tur = 0; Tur < 2 && !bMobilyaBulundu; ++Tur)   // Tur 0: yakında eşya olmayan yerler; Tur 1: denetimsiz (yer kalmadıysa)
		for (int32 Gecis = 0; Gecis < 2 && !bMobilyaBulundu; ++Gecis)
		for (int32 k = 0; k < DenemeSayisi; ++k)
		{
			const float YakinYaricap = Tur == 0 ? 150.f : 0.f;
			const FVector P = (*Havuz)[Siralama[k]];
			FHitResult Vurus;
			FVector Zemin(P.X, P.Y, P.Z);
			bool bZeminde = false;
			if (Dunya->LineTraceSingleByChannel(Vurus, P + FVector(0.f, 0.f, 30.f), P - FVector(0.f, 0.f, 60.f), ECC_Visibility, Par)
				&& !Vurus.bStartPenetrating && Vurus.ImpactNormal.Z > 0.6f)
			{
				Zemin.Z = Vurus.ImpactPoint.Z + 0.6f;
				bZeminde = true;
			}
			if (!bYedekAyarli)
			{
				bYedekAyarli = true;
				YedekHedef = Zemin;
				bYedekZeminde = bZeminde;
			}
			FVector Yuzey;
			AActor* KapEbv = nullptr;
			AActor* KapParca = nullptr;
			const FVector ZeminP(Zemin.X, Zemin.Y, Zemin.Z - 0.6);
			bool bKapta = Gecis == 0 && (KonteynerIciKademe(Dunya, ZeminP, Rastgele, Yoksay, KullanilanEsyalar, Yuzey, KapEbv, KapParca, 350.f)
				|| KonteynerIciKademe(Dunya, ZeminP, Rastgele, Yoksay, KullanilanEsyalar, Yuzey, KapEbv, KapParca, 700.f));
			bool bYuzey = !bKapta && Gecis == 1 && MobilyaYuzeyiBul(Dunya, ZeminP, Rastgele, Yoksay, KullanilanEsyalar, Yuzey);
			if ((bKapta || bYuzey) && YakinVar(Yuzey, YakinYaricap))
			{
				bKapta = false;
				bYuzey = false;
				KapEbv = nullptr;
				KapParca = nullptr;
			}
			if ((bKapta || bYuzey) && bBolgeKontrol)
			{
				const int32 BolgeP = BolgeHarita->BolgeNo(FVector(P.X, P.Y, Zemin.Z));
				const int32 BolgeY = BolgeHarita->BolgeNo(Yuzey);
				if (BolgeP != INDEX_NONE && BolgeY != BolgeP)
				{
					++BolgeRed;
					bKapta = false;
					bYuzey = false;
					KapEbv = nullptr;
					KapParca = nullptr;
				}
			}
			if (bKapta || bYuzey)
			{
				bKonteynerde = bKapta;
				SecEbeveyn = bKapta ? KapEbv : nullptr;
				SecKap = bKapta ? KapParca : nullptr;
				Hedef = Yuzey;
				SecilenIdx = Siralama[k];
				bMobilyaBulundu = true;
				break;
			}
		}
		// 18.12: sarf eşyası (çakmak gazı, pil...) da yere düşmesin diye son çare olarak boş askıya/kapsüle konabilir.
		if (!bMobilyaBulundu && bBolgeKontrol && AskiNoktalari.Num() > 0)
		{
			AskiDene(150.f);
			if (!bMobilyaBulundu) { AskiDene(0.f); }   // normal mobilya bulunamadı: yere düşmesin diye askıya
		}
		// 18.12: anahtar yere BIRAKILMAZ (yerdeki eşya zor bulunuyor). Kap/yüzey bulunamadıysa grubun yedek noktasının
		// çevresinde (1500 cm) aynı bölgedeki herhangi bir mobilya yüzeyine (koridor konsolları dahil) konur.
		if (!bMobilyaBulundu && bYedekAyarli)
		{
			// Önce yakında eşya olmayan bir yüzey (12 rastgele deneme), olmazsa denetimsiz: eşyalar tek masaya yığılmasın.
			for (int32 Deneme = 0; Deneme < 20 && !bMobilyaBulundu; ++Deneme)
			{
				FVector GenisYuzey;
				if (!MobilyaYuzeyiKademe(Dunya, YedekHedef, Rastgele, Yoksay, KullanilanEsyalar, GenisYuzey, 3000.f, true))
				{
					break;
				}
				bool bAyniBolge = true;
				if (bBolgeKontrol)
				{
					const int32 BolgeY0 = BolgeHarita->BolgeNo(FVector(YedekHedef.X, YedekHedef.Y, YedekHedef.Z));
					const int32 BolgeY1 = BolgeHarita->BolgeNo(GenisYuzey);
					bAyniBolge = BolgeY0 == INDEX_NONE || BolgeY1 == BolgeY0;
				}
				if (bAyniBolge && (Deneme >= 12 || !YakinVar(GenisYuzey, 150.f)))
				{
					Hedef = GenisYuzey;
					bMobilyaBulundu = true;
					SecilenIdx = Siralama[0];
				}
			}
		}
		// 22.12: ZEMİN YOK. Buraya kadar yer bulunamadıysa grubun BÜTÜN noktaları geniş yarıçapla (çekmece/dolap 1500, yüzey 3000 cm)
		// denenir; bölge denetimi (soft lock güvencesi) aynen geçerli. Yalnız bunun da tutmadığı durumda aşağıdaki hata günlüğü düşer.
		if (!bMobilyaBulundu && Havuz)
		{
			for (int32 k = 0; k < Siralama.Num() && !bMobilyaBulundu; ++k)
			{
				const FVector P = (*Havuz)[Siralama[k]];
				FVector ZeminK = P;
				FHitResult ZV;
				if (Dunya->LineTraceSingleByChannel(ZV, P + FVector(0.f, 0.f, 30.f), P - FVector(0.f, 0.f, 60.f), ECC_Visibility, Par)
					&& !ZV.bStartPenetrating && ZV.ImpactNormal.Z > 0.6f)
				{
					ZeminK.Z = ZV.ImpactPoint.Z + 0.6f;
				}
				const FVector ZP(ZeminK.X, ZeminK.Y, ZeminK.Z - 0.6);
				FVector Y2 = FVector::ZeroVector;
				AActor* E2 = nullptr;
				AActor* K2 = nullptr;
				const bool bK = KonteynerIciKademe(Dunya, ZP, Rastgele, Yoksay, KullanilanEsyalar, Y2, E2, K2, 1500.f);
				const bool bY = !bK && MobilyaYuzeyiKademe(Dunya, ZP, Rastgele, Yoksay, KullanilanEsyalar, Y2, 3000.f, true);
				if (!bK && !bY)
				{
					continue;
				}
				if (bBolgeKontrol)
				{
					const int32 BolgeP2 = BolgeHarita->BolgeNo(FVector(P.X, P.Y, ZeminK.Z));
					const int32 BolgeY2 = BolgeHarita->BolgeNo(Y2);
					if (BolgeP2 != INDEX_NONE && BolgeY2 != BolgeP2)
					{
						++BolgeRed;
						continue;
					}
				}
				Hedef = Y2;
				SecilenIdx = Siralama[k];
				SecEbeveyn = bK ? E2 : nullptr;
				SecKap = bK ? K2 : nullptr;
				bKonteynerde = bK;
				bMobilyaBulundu = true;
			}
		}
		if (bMobilyaBulundu)
		{
			++Mobilyada;
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("AnahtarDagitici: HATA - grup %d icin hicbir kap/yuzey bulunamadi, anahtar zemine konuluyor (%s)"), Grup, *EsyaAdiOku(A));
			Hedef = YedekHedef;
			SecilenIdx = Siralama[0];
			Zeminde += bYedekZeminde ? 1 : 0;
				GZeminEsya.Add(A);
			UE_LOG(LogTemp, Log, TEXT("AnahtarYuzey: grup %d icin %d noktada esya yuzeyi bulunamadi, zemine konuldu (%.0f,%.0f,%.0f)"),
				Grup, DenemeSayisi, Hedef.X, Hedef.Y, Hedef.Z);
		}
		GKullanilanNoktalar.Add((*Havuz)[SecilenIdx]);
		GYerlesenKonumlar.Add(Hedef);
		Havuz->RemoveAtSwap(SecilenIdx);
		// Anahtar mesh'i fizik simüle ediyordu (yerçekimi): zemin dinamik nesneyi tutmayınca anahtar
		// zeminin altına (z≈101) ya da çekmecenin altına düşüyordu. Fizik kapatılır, anahtar olduğu yerde durur.
		TArray<UStaticMeshComponent*> Mesheler;
		A->GetComponents<UStaticMeshComponent>(Mesheler);
		for (UStaticMeshComponent* M : Mesheler)
		{
			if (M->IsSimulatingPhysics() || M->BodyInstance.bSimulatePhysics)
			{
				M->SetSimulatePhysics(false);
			}
		}
		// Önceki dağıtımdan kalan çekmece bağı kopmalı: yoksa anahtar yeni yerine konsa da eski çekmeceyle birlikte kayar.
		A->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		A->SetActorLocation(Hedef, false, nullptr, ETeleportType::TeleportPhysics);
		if (SecKap)
		{
			KabaSigdir(A, Hedef, Yoksay);
			Hedef = A->GetActorLocation();
		}
		{
			const FString KAd = EsyaAdiOku(A);
			if (!KAd.IsEmpty())
			{
				GEsyaKonumlari.Add(KAd, Hedef);
			}
		}
		if (SecEbeveyn)
		{
			A->AttachToActor(SecEbeveyn, FAttachmentTransformRules::KeepWorldTransform);   // çekmece açılınca anahtar onunla gelir
		}
		if (SecKap)
		{
			GAnahtarKabi.Add(A, FKabiKaydi{ SecKap, Hedef, SecEbeveyn != nullptr });
		}
		Konteynerde += bKonteynerde ? 1 : 0;
		if (KP) { KP->SetPropertyValue_InContainer(A, 0); }   // BP'nin kendi ışınlanması çalışmasın
		GEsyaBoyu = 0.f;
		GMuhurGrup.Remove(A);                                  // mühür bir kez yerleşir
		++Yerlesen;
	}
	if (BolgeRed > 0)
	{
		UE_LOG(LogTemp, Log, TEXT("AnahtarDagitici: %d aday baska bolgeye dustugu icin reddedildi"), BolgeRed);
	}
	UE_LOG(LogTemp, Log, TEXT("AnahtarDagitici: %d anahtar C++ ile yerlestirildi (%d cekmece/dolap icinde, %d mobilya ustunde, %d zeminde)"), Yerlesen, Konteynerde, Mobilyada, FMath::Max(0, Zeminde));
	UE_LOG(LogTemp, Log, TEXT("AnahtarKap tani: cekmece %d (isin yok %d) | kapak %d (govde yok %d, isin yok %d, hacim dolu %d) | erisilemez %d"),
		GKapSay[0], GKapSay[1], GKapSay[2], GKapSay[3], GKapSay[4], GKapSay[5], GKapSay[6]);
}

void AAnahtarDagitici::Dagit()
{
	UWorld* Dunya = GetWorld();
	if (!Dunya)
	{
		return;
	}

	FRandomStream MuhurRastgele(Tohum != 0 ? Tohum + 7 : FMath::Rand());
	MuhurlariKaristir(MuhurRastgele);

	// --- 1) Anahtarları topla -------------------------------------------------
	TArray<FAnahtarKaydi> Anahtarlar;

	for (TActorIterator<AActor> It(Dunya); It; ++It)
	{
		AActor* A = *It;
		if (!A || !A->GetClass()->GetName().StartsWith(TEXT("bm_key")))
		{
			continue;
		}

		FStrProperty* P = FindFProperty<FStrProperty>(A->GetClass(), TEXT("anahtarısmı"));
		FIntProperty* KP = FindFProperty<FIntProperty>(A->GetClass(), TEXT("KatmanNo"));
		if (!P || !KP)
		{
			continue;
		}

		const FString Ad = P->GetPropertyValue_InContainer(A);
		FAnahtarKaydi Kayit;
		if (!AdiCozumle(Ad, Kayit.Kat, Kayit.Oda))
		{
			// 20.12: güvenlik odası anahtarları da diğer oda anahtarlarıyla AYNI yolla dağıtılır (önceden "başlangıç anahtarı" sayılıp hep koridorda kalıyordu).
			// Çözücüde bu odanın enum karşılığı yok; Oda=Koridor "başka odanın erişimini açmaz" anlamına gelen kukla değerdir.
			const FString Kucuk = Ad.ToLower();
			const bool bGuvenlik = Kucuk.Contains(TEXT("venlik")) && !Kucuk.Contains(TEXT("kasa")) && (Kucuk.StartsWith(TEXT("1. kat")) || Kucuk.StartsWith(TEXT("2. kat")));
			if (!bGuvenlik) { continue; }   // kasa / başlangıç / koridor anahtarı: dokunma
			Kayit.Kat = Kucuk.StartsWith(TEXT("1. kat")) ? 0 : 1;
			Kayit.Oda = EMahzenOda::Koridor;
		}
		Kayit.Aktor = A;
		Kayit.Ad = Ad;
		Anahtarlar.Add(Kayit);
	}

	if (Anahtarlar.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("AnahtarDagitici: dagitilacak oda anahtari bulunamadi"));
		return;
	}

	// --- 2) Grup kapasitelerini say ------------------------------------------
	TMap<int32, int32> GrupKapasite;
	for (TActorIterator<ATargetPoint> It(Dunya); It; ++It)
	{
		for (const FName& Etiket : It->Tags)
		{
			const FString S = Etiket.ToString();
			if (S.StartsWith(TEXT("AnahtarKatman|")))
			{
				const int32 No = FCString::Atoi(*S.RightChop(14));
				GrupKapasite.FindOrAdd(No)++;
			}
		}
	}

	TMap<int32, int32> GrupKullanim;   // bu dağıtımda kaç oda anahtarı koyduk

	// --- 3) Yerleştirme: ileri erişilebilirlik -------------------------------
	FRandomStream Rastgele(Tohum != 0 ? Tohum : FMath::Rand());

	bool bAnahtarVar[2][ODA_N] = {};
	bool bOdaErisilir[2][ODA_N] = {};

	// Kapı grafı (veriye dayalı erişim) + bu haritanın K8 yerleşim kısıtları.
	const FMahzenKapiGrafi Graf = FMahzenKapiGrafi::Kur(Dunya);
	if (Graf.Kenarlar.Num() == 0)
	{
		UE_LOG(LogTemp, Error, TEXT("AnahtarDagitici: haritada kapi grafi kurulamadi (gerekenanahtar kat onekli bp_kapi yok), dagitim iptal"));
		return;
	}
	if (const int32 N = Graf.OdaOdaKapiSayisi())
	{
		UE_LOG(LogTemp, Warning, TEXT("AnahtarDagitici: %d oda-oda kapisi var (yeni krokilerde olmamali)"), N);
	}
	TMap<EMahzenOda, EMahzenOda> Kisit;
	UMahzenKrokiAyar::KisitlariAl(Dunya, Kisit);

	TArray<int32> Kalan;
	for (int32 i = 0; i < Anahtarlar.Num(); ++i) { Kalan.Add(i); }

	struct FSonuc { int32 Grup; FString Nereye; };
	TArray<FSonuc> Sonuclar;
	Sonuclar.SetNum(Anahtarlar.Num());

	while (Kalan.Num() > 0)
	{
		Graf.Erisilebilir(bAnahtarVar, bOdaErisilir);
		TArray<bool> GrafDugumleri;
		Graf.ErisilebilirTam(bAnahtarVar, GrafDugumleri);

		// Şu an ulaşılabilen bölgeler: serbest alan + erişilebilir odalar.
		struct FBolge { int32 Grup; int32 Kat; FString Ad; };
		TArray<FBolge> Havuz;

		auto GrupUygun = [&](int32 Grup) -> bool
		{
			const int32* Kap = GrupKapasite.Find(Grup);
			if (!Kap) { return false; }
			const int32 Kullanilan = GrupKullanim.FindRef(Grup);
			return (*Kap - Kullanilan) > GrupYedekPayi;
		};

		// 11.12: koridorlar anahtarla doluyordu (başta ulaşılabilen tek yer koridor
		// olduğu için ilk anahtarların çoğu oraya düşüyordu). Koridora en fazla
		// KoridorAnahtarSiniri anahtar; başka hiçbir yer yoksa yine koridor (bitirilebilirlik).
		const int32 KoridorAnahtarSiniri = 1;   // 20.12: 4 -> 1 (koridor yalnız zorunluysa; oda açılana kadar aşağıdaki yedek yol yine koridoru verir)
		const bool bKoridorUygun = GrupUygun(SerbestKatman);
		const bool bKoridorDolu = GrupKullanim.FindRef(SerbestKatman) >= KoridorAnahtarSiniri;
		if (bKoridorUygun && !bKoridorDolu)
		{
			Havuz.Add({ SerbestKatman, 0, TEXT("Giriş/Koridor") });
		}
		for (int32 f = 0; f < 2; ++f)
		{
			for (int32 i = 0; i < 10; ++i)
			{
				const EMahzenOda Oda = GrupSirasi[i];
				if (!bOdaErisilir[f][(int32)Oda]) { continue; }
				const int32 Grup = (f == 0 ? Kat1GrupBaslangic : Kat2GrupBaslangic) + i;
				if (GrupUygun(Grup))
				{
					Havuz.Add({ Grup, f, FString::Printf(TEXT("%d. Kat %s"), f + 1, OdaAnahtarParcasi(Oda)) });
				}
			}
		}

		// Kilitli koridor kümeleri (geçit anahtarıyla açılanlar): grup 200 + küme
		for (int32 Kume = 1; Kume <= Graf.KumeSayisi; ++Kume)
		{
			if (!GrafDugumleri.IsValidIndex(FMahzenKapiGrafi::KumeDugumu(Kume)) || !GrafDugumleri[FMahzenKapiGrafi::KumeDugumu(Kume)]) { continue; }
			int32 KumeKat = 0;
			for (const FMahzenKapiGrafi::FBolgeKutusu& Bk : Graf.Bolgeler) { if (Bk.Kume == Kume) { KumeKat = Bk.Kat; break; } }
			if (GrupUygun(200 + Kume))
			{
				Havuz.Add({ 200 + Kume, KumeKat, FString::Printf(TEXT("%d. Kat kilitli koridor (kume %d)"), KumeKat + 1, Kume) });
			}
		}

		// Hiç yer yoksa ya da 1. katta yer kalmadıysa (1. kat merdiven anahtarı 1. katta kalmalı) koridor yine açılır.
		if (bKoridorUygun && bKoridorDolu && !Havuz.ContainsByPredicate([](const FBolge& Bo) { return Bo.Kat == 0; }))
		{
			Havuz.Add({ SerbestKatman, 0, TEXT("Giriş/Koridor") });
		}
		if (Havuz.Num() == 0)
		{
			// Olmaması gereken durum: serbest alan her zaman erişilebilir.
			UE_LOG(LogTemp, Error, TEXT("AnahtarDagitici: yerlestirilecek bolge kalmadi (%d anahtar acikta)"), Kalan.Num());
			break;
		}

		// Anahtarları karıştırıp ilk YERLEŞTİRİLEBİLENİ seç: kat kısıtı olan
		// anahtar (1. kat merdiven) uygun bölge bulamazsa sıradakine geç.
		const int32 Basla = Rastgele.RandRange(0, Kalan.Num() - 1);
		int32 SecilenKalanIdx = INDEX_NONE;
		int32 SecilenBolge = INDEX_NONE;
		int32 EnIyiKazanc = -1;   // 20.12: yeni oda açan anahtar önce yerleşir (2. kat erken açılsın, anahtarlar tüm haritaya yayılabilsin)

		for (int32 k = 0; k < Kalan.Num(); ++k)
		{
			const int32 KalanIdx = (Basla + k) % Kalan.Num();
			const FAnahtarKaydi& Kayit = Anahtarlar[Kalan[KalanIdx]];

			// 1. kat merdiven anahtarı 1. KATTA kalmalı: yoksa yukarı çıkılamaz.
			const bool bKat1Zorunlu = (Kayit.Kat == 0 && Kayit.Oda == EMahzenOda::Merdiven);

			TArray<int32> Uygun;
			for (int32 b = 0; b < Havuz.Num(); ++b)
			{
				if (bKat1Zorunlu && Havuz[b].Kat != 0) { continue; }
				Uygun.Add(b);
			}
			// K8: bu anahtar yalnız belirli bir odanın içinde (aynı katta) saklanabilir.
			if (const EMahzenOda* KisitOda = Kisit.Find(Kayit.Oda))
			{
				const int32 HedefGrup = (Kayit.Kat == 0 ? Kat1GrupBaslangic : Kat2GrupBaslangic) + OdaGrupOfseti(*KisitOda);
				Uygun.RemoveAll([&](int32 b) { return Havuz[b].Grup != HedefGrup; });
			}
			if (Uygun.Num() > 0)
			{
				bool bTmpAV[2][ODA_N];
					FMemory::Memcpy(bTmpAV, bAnahtarVar, sizeof(bTmpAV));
					bTmpAV[Kayit.Kat][(int32)Kayit.Oda] = true;
					bool bTmpOE[2][ODA_N] = {};
					Graf.Erisilebilir(bTmpAV, bTmpOE);
					int32 Kazanc = 0;
					for (int32 f = 0; f < 2; ++f) { for (int32 i = 0; i < ODA_N; ++i) { if (bTmpOE[f][i] && !bOdaErisilir[f][i]) { ++Kazanc; } } }
					if (Kazanc <= EnIyiKazanc) { continue; }
					EnIyiKazanc = Kazanc;
					SecilenKalanIdx = KalanIdx;
				// 20.12: erişilebilir bölgeler arasında en az anahtar tutanı seç (eşit dağıtım); erişim sırası (soft lock güvencesi) aynen korunur.
				// Koridor ve kilitli koridor kümeleri fiziksel olarak tek "koridor" sayılır.
				auto Yuk = [&](int32 Grup) -> int32
				{
					if (Grup != SerbestKatman && Grup < 200) { return GrupKullanim.FindRef(Grup); }
					int32 T = 0;
					for (const TPair<int32, int32>& C : GrupKullanim) { if (C.Key == SerbestKatman || C.Key >= 200) { T += C.Value; } }
					return T;
				};
				int32 EnAzYuk = MAX_int32;
				for (const int32 b : Uygun) { EnAzYuk = FMath::Min(EnAzYuk, Yuk(Havuz[b].Grup)); }
				TArray<int32> EnAzAdaylar;
				for (const int32 b : Uygun) { if (Yuk(Havuz[b].Grup) == EnAzYuk) { EnAzAdaylar.Add(b); } }
				SecilenBolge = EnAzAdaylar[Rastgele.RandRange(0, EnAzAdaylar.Num() - 1)];
			}
		}

		if (SecilenKalanIdx == INDEX_NONE)
		{
			UE_LOG(LogTemp, Error, TEXT("AnahtarDagitici: kat kisiti yuzunden yerlestirilemedi"));
			break;
		}

		const int32 AnahtarIdx = Kalan[SecilenKalanIdx];
		const FBolge& B = Havuz[SecilenBolge];

		Sonuclar[AnahtarIdx] = { B.Grup, B.Ad };
		GrupKullanim.FindOrAdd(B.Grup)++;

		const FAnahtarKaydi& Kayit = Anahtarlar[AnahtarIdx];
		bAnahtarVar[Kayit.Kat][(int32)Kayit.Oda] = true;   // artık toplanabilir

		Kalan.RemoveAt(SecilenKalanIdx);
	}

	// --- 4) KatmanNo'ları yaz -------------------------------------------------
	int32 Yazilan = 0;
	for (int32 i = 0; i < Anahtarlar.Num(); ++i)
	{
		AActor* A = Anahtarlar[i].Aktor.Get();
		if (!A || Sonuclar[i].Grup == 0) { continue; }
		FIntProperty* KP = FindFProperty<FIntProperty>(A->GetClass(), TEXT("KatmanNo"));
		if (!KP) { continue; }
		KP->SetPropertyValue_InContainer(A, Sonuclar[i].Grup);
		++Yazilan;

		if (bLogla)
		{
			UE_LOG(LogTemp, Log, TEXT("AnahtarDagitici: %-30s -> %s (grup %d)"),
				*Anahtarlar[i].Ad, *Sonuclar[i].Nereye, Sonuclar[i].Grup);
		}
	}

	GGrupKullanimSon = GrupKullanim;   // sarf eşyaları (SarfEsyalariDagit) kalan kapasiteyi buradan hesaplar
	UE_LOG(LogTemp, Log, TEXT("AnahtarDagitici: %d/%d oda anahtari dagitildi"), Yazilan, Anahtarlar.Num());
}

// ---- 20.12 DAĞITIM SİMÜLASYONU ------------------------------------------------------------------------------------------
// mahzen.DagitimSim <adet>  : oyunda (PIE) <adet> kez tam dağıtım yapar (YenidenDagit + SarfEsyalariDagit(1)), her seferinde eşyaların
//                             hangi bölgeye (oda/koridor) düştüğünü sayar. Sonuçlar birikir; her çağrıda Saved/DagitimSim.csv yeniden yazılır.
// mahzen.DagitimSim sifirla : toplamları sıfırlar.
// Not: dünya dağıtımla bozulur, yalnız ölçüm içindir; sonra oyunu kapat.
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
extern bool GMahzenKilitKararVerildi;            // MahzenHarita.cpp
extern TArray<FString> GMahzenSonUlasilamayan;   // MahzenHarita.cpp
namespace
{
	int32 GSimKilitli = 0;       // oyunun kendi denetimi "bitirilemez" dedi
	int32 GSimKararsiz = 0;      // denetim karar vermeden geçti
	int32 GSimEksikKosu = 0;     // en az bir eşyaya ulaşılamayan koşu
	TMap<FString, int32> GSimEksikEsya;
	struct FSimBolge { int64 Toplam = 0; int32 Min = MAX_int32; int32 Max = 0; TMap<FString, int64> Tur; int64 Kapta = 0; int64 Zemin = 0; TMap<FString, int64> ZeminTur; };
	TMap<FString, FSimBolge> GSimBolgeler;
	int32 GSimKosu = 0;
	int64 GSimKapta = 0;
	int64 GSimTumEsya = 0;
	int64 GSimSandik = 0;
	int64 GSimZemin = 0;
	TMap<FString, TSet<FIntVector>> GSimYerler;   // bolge -> koşular boyunca eşyanın durduğu farklı yerler (10 cm hücre)
	TMap<FString, int64> GSimZeminTur;
	int64 GSimCekmece = 0;
	int64 GSimDolap = 0;
	TMap<FString, TMap<FString, int32>> GSimAnahtarYer;   // 22.12: oda anahtarı adı -> (bölge [+ ZEMİN]) -> kaç koşuda orada çıktı

	FString SimTur(const FString& Ad)
	{
		const FString K = Ad.ToLower();
		if (K.Contains(TEXT("hr")) || K.Contains(TEXT("mühür")) || K.Contains(TEXT("muhur"))) { return TEXT("muhur"); }
		if (K.Contains(TEXT("anahtar"))) { return TEXT("anahtar"); }
		if (K.Contains(TEXT("gaz"))) { return TEXT("gaz"); }
		if (K.Contains(TEXT("akmak"))) { return TEXT("cakmak"); }
		if (K.Contains(TEXT("pil"))) { return TEXT("pil"); }
		if (K.Contains(TEXT("panzehir"))) { return TEXT("panzehir"); }
		return TEXT("diger");
	}

	void SimYaz()
	{
		TArray<FString> Anahtarlar;
		GSimBolgeler.GenerateKeyArray(Anahtarlar);
		Anahtarlar.Sort();
		const TCHAR* Turler[] = { TEXT("muhur"), TEXT("anahtar"), TEXT("cakmak"), TEXT("gaz"), TEXT("pil"), TEXT("panzehir"), TEXT("diger") };
		FString Cikti = TEXT("bolge;ortalama_toplam;en_az;en_cok;ort_muhur;ort_anahtar;ort_cakmak;ort_gaz;ort_pil;ort_panzehir;ort_diger;ort_kapta;ort_zeminde\n");
		const double Kosu = FMath::Max(1, GSimKosu);
		for (const FString& B : Anahtarlar)
		{
			const FSimBolge& S = GSimBolgeler[B];
			Cikti += FString::Printf(TEXT("%s;%.2f;%d;%d"), *B, S.Toplam / Kosu, S.Min == MAX_int32 ? 0 : S.Min, S.Max);
			for (const TCHAR* T : Turler) { Cikti += FString::Printf(TEXT(";%.2f"), S.Tur.FindRef(T) / Kosu); }
			Cikti += FString::Printf(TEXT(";%.2f;%.2f\n"), S.Kapta / Kosu, S.Zemin / Kosu);
		}
		Cikti += FString::Printf(TEXT("TOPLAM (%d kosu);%.2f;;;;;;;;;;%.2f;%.2f\n"), GSimKosu, GSimTumEsya / Kosu, GSimKapta / Kosu, GSimZemin / Kosu);
		FFileHelper::SaveStringToFile(Cikti, *(FPaths::ProjectSavedDir() / TEXT("DagitimSim.csv")), FFileHelper::EEncodingOptions::ForceUTF8);
		{
			TArray<FString> Ak; GSimAnahtarYer.GenerateKeyArray(Ak); Ak.Sort();
			FString AY = FString::Printf(TEXT("anahtar;bolge_ve_durum;kosu_sayisi;yuzde (%d kosu)\n"), GSimKosu);
			for (const FString& An : Ak)
			{
				TArray<TPair<FString, int32>> Sat;
				for (const TPair<FString, int32>& C : GSimAnahtarYer[An]) { Sat.Add(C); }
				Sat.Sort([](const TPair<FString, int32>& A, const TPair<FString, int32>& B) { return A.Value > B.Value; });
				for (const TPair<FString, int32>& C : Sat) { AY += FString::Printf(TEXT("%s;%s;%d;%.0f\n"), *An, *C.Key, C.Value, 100.0 * C.Value / FMath::Max(1, GSimKosu)); }
			}
			FFileHelper::SaveStringToFile(AY, *(FPaths::ProjectSavedDir() / TEXT("DagitimSimAnahtar.csv")), FFileHelper::EEncodingOptions::ForceUTF8);
		}
	}

	void SimKos(const TArray<FString>& Arg, UWorld* W)
	{
		if (Arg.Num() > 0 && Arg[0] == TEXT("sifirla"))
		{
			GSimBolgeler.Reset(); GSimZemin = 0; GSimYerler.Reset(); GSimZeminTur.Reset(); GSimSandik = 0; GSimCekmece = 0; GSimDolap = 0; GSimKosu = 0; GSimKapta = 0; GSimTumEsya = 0; GSimAnahtarYer.Reset();
			GSimKilitli = 0; GSimKararsiz = 0; GSimEksikKosu = 0; GSimEksikEsya.Reset();
			UE_LOG(LogTemp, Log, TEXT("DagitimSim: sifirlandi"));
			return;
		}
		const int32 Adet = Arg.Num() > 0 ? FMath::Clamp(FCString::Atoi(*Arg[0]), 1, 200) : 1;
		AAnahtarDagitici* D = nullptr;
		if (W) { for (TActorIterator<AAnahtarDagitici> It(W); It; ++It) { D = *It; break; } }
		UMahzenHaritaAltSistemi* Harita = W ? W->GetSubsystem<UMahzenHaritaAltSistemi>() : nullptr;
		if (!D || !Harita) { UE_LOG(LogTemp, Warning, TEXT("DagitimSim: dagitici ya da harita altsistemi yok (oyun/PIE dunyasinda calistir)")); return; }
		if (!Harita->Hazir()) { Harita->Kur(); }

		for (int32 Kosu = 0; Kosu < Adet; ++Kosu)
		{
			// Önceki koşunun sarf eşyalarını sil (doğurulanların adında UAID yok); gerçek haritadaki bm_key'lere dokunma.
			TArray<AActor*> Silinecek;
			for (TActorIterator<AActor> It(W); It; ++It)
			{
				if (It->GetClass()->GetName().StartsWith(TEXT("bm_key")) && !It->GetName().Contains(TEXT("UAID"))) { Silinecek.Add(*It); }
			}
			for (AActor* A : Silinecek) { A->Destroy(); }

			D->YenidenDagit();
			D->SarfEsyalariDagit(1);

			// Negatif kontrol: "bozuk" verilirse oda anahtarları harita dışına taşınır; denetim bunu YAKALAMALI.
			if (Arg.Num() > 1 && Arg[1] == TEXT("bozuk"))
			{
				for (TActorIterator<AActor> It(W); It; ++It)
				{
					const FStrProperty* P = It->GetClass()->GetName().StartsWith(TEXT("bm_key")) ? FindFProperty<FStrProperty>(It->GetClass(), TEXT("anahtarısmı")) : nullptr;
					if (P && SimTur(P->GetPropertyValue_InContainer(*It)) == TEXT("anahtar")) { It->SetActorLocation(FVector(0.f, 0.f, 20000.f)); }
				}
			}
			// Kilit denetimi (oyunun kendi analizi, eşyaların gerçek konumlarıyla).
			{
				GMahzenKilitKararVerildi = false;
				GMahzenSonUlasilamayan.Reset();
				EOyunSonuTuru KTur = EOyunSonuTuru::Cikmaz;
				FString KSebep;
				const bool bKilitli = Harita->KilitlendiMi(KTur, KSebep);
				if (bKilitli)
				{
					if (++GSimKilitli <= 5) { UE_LOG(LogTemp, Warning, TEXT("DagitimSim KILITLI (kosu %d): %s"), GSimKosu, *KSebep); }
				}
				if (!GMahzenKilitKararVerildi) { ++GSimKararsiz; }
				if (GMahzenSonUlasilamayan.Num() > 0)
				{
					++GSimEksikKosu;
					for (const FString& E : GMahzenSonUlasilamayan) { GSimEksikEsya.FindOrAdd(E)++; }
				}
			}

			TMap<FString, int32> KosuSay;
			for (TActorIterator<AActor> It(W); It; ++It)
			{
				const FString Sn = It->GetClass()->GetName();
				if (!Sn.StartsWith(TEXT("bm_key")) && !Sn.StartsWith(TEXT("neckale"))) { continue; }
				const FStrProperty* P = FindFProperty<FStrProperty>(It->GetClass(), TEXT("anahtarısmı"));
				if (!P) { continue; }
				const FString Ad = P->GetPropertyValue_InContainer(*It);
				if (Ad.IsEmpty()) { continue; }
				const int32 B = Harita->BolgeNo(It->GetActorLocation());
				const FString Bolge = (B == INDEX_NONE) ? FString(TEXT("bolge yok")) : Harita->BolgeAdi(B);
				FSimBolge* Var = GSimBolgeler.Find(Bolge);
				if (!Var) { Var = &GSimBolgeler.Add(Bolge); if (GSimKosu > 0) { Var->Min = 0; } }
				FSimBolge& S = *Var;
				if (GSimKosu == 0 && Bolge.Contains(TEXT("koridor"))) { UE_LOG(LogTemp, Log, TEXT("DagitimSim koridor: '%s' (%s) %s"), *Ad, *It->GetName(), *It->GetActorLocation().ToString()); }
				S.Tur.FindOrAdd(SimTur(Ad))++;
					if (SimTur(Ad) == TEXT("anahtar"))
					{
						GSimAnahtarYer.FindOrAdd(Ad).FindOrAdd(Bolge + (GZeminEsya.Contains(*It) ? TEXT(" [ZEMINDE]") : (AAnahtarDagitici::AnahtarKabi(*It) ? TEXT(" [kap icinde]") : TEXT(" [mobilya ustu]"))))++;
					}
				if (GZeminEsya.Contains(*It)) { S.Zemin++; ++GSimZemin; S.ZeminTur.FindOrAdd(SimTur(Ad))++; GSimZeminTur.FindOrAdd(SimTur(Ad))++; }
				else { const FVector L = It->GetActorLocation(); GSimYerler.FindOrAdd(Bolge).Add(FIntVector(FMath::RoundToInt(L.X / 10.f), FMath::RoundToInt(L.Y / 10.f), FMath::RoundToInt(L.Z / 10.f))); }
				KosuSay.FindOrAdd(Bolge)++;
				if (AAnahtarDagitici::AnahtarKabi(*It))
				{
					S.Kapta++; ++GSimKapta;
					if (const FKabiKaydi* Kk = GAnahtarKabi.Find(*It))
					{
						const AStaticMeshActor* KapA = Cast<AStaticMeshActor>(Kk->Kap.Get());
						const FString Mn = (KapA && KapA->GetStaticMeshComponent() && KapA->GetStaticMeshComponent()->GetStaticMesh()) ? KapA->GetStaticMeshComponent()->GetStaticMesh()->GetName().ToLower() : FString();
						if (Mn.Contains(TEXT("_lid"))) { ++GSimSandik; }
						else if (Mn.Contains(TEXT("_drawer_")) || Mn.Contains(TEXT("gothiccommode"))) { ++GSimCekmece; }
						else { ++GSimDolap; }
					}
				}
				++GSimTumEsya;
			}
			for (TPair<FString, FSimBolge>& Cift : GSimBolgeler)
			{
				const int32 Say = KosuSay.FindRef(Cift.Key);
				Cift.Value.Toplam += Say;
				Cift.Value.Min = FMath::Min(Cift.Value.Min, Say);
				Cift.Value.Max = FMath::Max(Cift.Value.Max, Say);
			}
			++GSimKosu;
		}
		SimYaz();
		{
			FString K = FString::Printf(TEXT("kosu;%d\nbitirilemez;%d\nkarar_verilemedi;%d\nulasilamayan_esyali_kosu;%d\n"), GSimKosu, GSimKilitli, GSimKararsiz, GSimEksikKosu);
			GSimEksikEsya.ValueSort(TGreater<int32>());
			for (const TPair<FString, int32>& C : GSimEksikEsya) { K += FString::Printf(TEXT("%s;%d\n"), *C.Key, C.Value); }
			FFileHelper::SaveStringToFile(K, *(FPaths::ProjectSavedDir() / TEXT("DagitimKilit.csv")), FFileHelper::EEncodingOptions::ForceUTF8);
		}
		{
			TArray<FString> Bl; GSimYerler.GenerateKeyArray(Bl); Bl.Sort();
			FString Y = TEXT("bolge;farkli_yer_sayisi\n");
			for (const FString& B : Bl) { Y += FString::Printf(TEXT("%s;%d\n"), *B, GSimYerler[B].Num()); }
			FFileHelper::SaveStringToFile(Y, *(FPaths::ProjectSavedDir() / TEXT("DagitimYerler.csv")), FFileHelper::EEncodingOptions::ForceUTF8);
		}
		UE_LOG(LogTemp, Log, TEXT("DagitimSim: toplam %d kosu tamam, sonuc Saved/DagitimSim.csv | kosu basina kapta: sandik %.2f, cekmece %.2f, dolap kapagi %.2f"), GSimKosu,
			GSimSandik / (double)FMath::Max(1, GSimKosu), GSimCekmece / (double)FMath::Max(1, GSimKosu), GSimDolap / (double)FMath::Max(1, GSimKosu));
			{
				FString ZT;
				for (const TPair<FString, int64>& C : GSimZeminTur) { ZT += FString::Printf(TEXT(" %s %.2f;"), *C.Key, C.Value / (double)FMath::Max(1, GSimKosu)); }
				UE_LOG(LogTemp, Log, TEXT("DagitimSim zeminde (kosu basina, tur bazli):%s"), *ZT);
			}
	}

	FAutoConsoleCommandWithWorldAndArgs GKomutDagitimSim(TEXT("mahzen.DagitimSim"),
		TEXT("mahzen.DagitimSim <adet|sifirla>: dagitimi <adet> kez simule eder, bolge basina esya sayisini Saved/DagitimSim.csv'ye yazar."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SimKos));
}

// ---- 20.12 KAPASITE SAYIMI -----------------------------------------------------------------------------------------------
// mahzen.DagitimKapasite : her bolgede (oda/koridor) cekmece, dolap kapagi ve ust yuzeyi uygun mobilya sayisini sayar;
// Saved/DagitimKapasite.csv yazar. (PIE dunyasinda calistir.)
namespace
{
	void KapasiteKos(const TArray<FString>& Arg, UWorld* W)
	{
		UMahzenHaritaAltSistemi* H = W ? W->GetSubsystem<UMahzenHaritaAltSistemi>() : nullptr;
		if (!H) { UE_LOG(LogTemp, Warning, TEXT("DagitimKapasite: harita altsistemi yok (PIE'de calistir)")); return; }
		if (!H->Hazir()) { H->Kur(); }
		struct FK { int32 Cek = 0; int32 Kapak = 0; int32 Yuzey = 0; int32 Nokta = 0; double TabanZ = 1e9; };
		TMap<FString, FK> M;
		auto Ad = [&](const FVector& L) -> FString { const int32 B = H->BolgeNo(L); return B == INDEX_NONE ? FString(TEXT("bolge yok")) : H->BolgeAdi(B); };
		for (TActorIterator<ATargetPoint> It(W); It; ++It)
		{
			for (const FName& Et : It->Tags)
			{
				if (Et.ToString().StartsWith(TEXT("AnahtarKatman|")))
				{
					FK& K = M.FindOrAdd(Ad(It->GetActorLocation()));
					K.Nokta++;
					K.TabanZ = FMath::Min(K.TabanZ, (double)It->GetActorLocation().Z);
					break;
				}
			}
		}
		for (TActorIterator<AStaticMeshActor> It(W); It; ++It)
		{
			AStaticMeshActor* A = *It;
			const UStaticMeshComponent* C = A->GetStaticMeshComponent();
			if (!C || !C->GetStaticMesh()) { continue; }
			const FBox KK = C->Bounds.GetBox();
			const FVector BB = KK.GetSize();
			const FString Mesh = C->GetStaticMesh()->GetName().ToLower();
			const FString Bolge = Ad(KK.GetCenter());
			FK& K = M.FindOrAdd(Bolge);
			if (AMobilyaYoneticisi::HareketliParcaMi(A))
			{
				const bool bCek = Mesh.Contains(TEXT("_drawer_")) || (Mesh.Contains(TEXT("gothiccommode")) && Mesh.Contains(TEXT("_door")));
				const bool bKap = !bCek && Mesh.Contains(TEXT("_door"));
				if (bCek) { K.Cek++; } else if (bKap) { K.Kapak++; }
				continue;
			}
			if (C->IsSimulatingPhysics() || C->BodyInstance.bSimulatePhysics) { continue; }
			if (BB.Z < 25.0 || BB.X < 22.0 || BB.Y < 22.0 || FMath::Max(BB.X, BB.Y) > 450.0) { continue; }
			if (Mesh.Contains(TEXT("wall")) || Mesh.Contains(TEXT("floor")) || Mesh.Contains(TEXT("ceiling")) || Mesh.Contains(TEXT("doorframe"))
				|| Mesh.Contains(TEXT("door")) || Mesh.Contains(TEXT("rug")) || Mesh.Contains(TEXT("carpet")) || Mesh.Contains(TEXT("duvar"))
				|| Mesh.Contains(TEXT("zemin")) || Mesh.Contains(TEXT("tavan")) || Mesh.Contains(TEXT("hali")) || Mesh.Contains(TEXT("lamp"))
				|| Mesh.Contains(TEXT("chair")) || Mesh.Contains(TEXT("sandalye")) || Mesh.Contains(TEXT("stool"))) { continue; }
			K.Yuzey++;   // yukseklik suzgeci asagida (taban bilinince) uygulanamadigi icin ham sayi: ust yuzey adayi mobilya
		}
		TArray<FString> Anahtarlar;
		M.GenerateKeyArray(Anahtarlar);
		Anahtarlar.Sort();
		FString Cikti = TEXT("bolge;mevcut_nokta;cekmece;dolap_kapagi;yuzey_mobilya;toplam_kap_ve_yuzey\n");
		for (const FString& B : Anahtarlar)
		{
			const FK& K = M[B];
			if (K.Nokta == 0 && K.Cek == 0 && K.Kapak == 0 && K.Yuzey < 3) { continue; }
			Cikti += FString::Printf(TEXT("%s;%d;%d;%d;%d;%d\n"), *B, K.Nokta, K.Cek, K.Kapak, K.Yuzey, K.Cek + K.Kapak + K.Yuzey);
		}
		FFileHelper::SaveStringToFile(Cikti, *(FPaths::ProjectSavedDir() / TEXT("DagitimKapasite.csv")), FFileHelper::EEncodingOptions::ForceUTF8);
		UE_LOG(LogTemp, Log, TEXT("DagitimKapasite: yazildi Saved/DagitimKapasite.csv (%d bolge)"), Anahtarlar.Num());
	}
	FAutoConsoleCommandWithWorldAndArgs GKomutKapasite(TEXT("mahzen.DagitimKapasite"),
		TEXT("mahzen.DagitimKapasite: bolge basina cekmece/kapak/yuzey mobilya sayisini Saved/DagitimKapasite.csv'ye yazar."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&KapasiteKos));
}
// ---- 22.12 GERÇEK YER SAYIMI ---------------------------------------------------------------------------------------------
// mahzen.AnahtarYerleri : her bolgede (oda/koridor) anahtar konabilecek YERLERI, dagitimin kendi aday fonksiyonlariyla (ayni yukseklik / duz taban /
// bos hacim / gorus / erisilebilirlik kontrolleri) tek tek toplar. Saved/AnahtarYerleri.csv (her yer bir satir) + Saved/AnahtarYerleriOzet.csv yazar.
// 3 tur yapar (aday ornekleme rastgele; birlesim alinir, tur basina artis loga yazilir). Evin disi ve "bolge yok" sayilmaz. PIE'de calistir.
namespace
{
	struct FAlmaYer { FString Bolge; FString Tur; FString Aktor; FString Mesh; FVector L; FVector ZP; TWeakObjectPtr<AActor> A; };
	TArray<FAlmaYer> GAlmaYerler;   // 25.12: mahzen.AlmaTest icin son sayimin yerleri

	void YerSayKos(const TArray<FString>& Arg, UWorld* W)
	{
		UMahzenHaritaAltSistemi* H = W ? W->GetSubsystem<UMahzenHaritaAltSistemi>() : nullptr;
		if (!H) { UE_LOG(LogTemp, Warning, TEXT("AnahtarYerleri: harita altsistemi yok (PIE'de calistir)")); return; }
		if (!H->Hazir()) { H->Kur(); }

		TArray<AActor*> Yoksay;
		for (TActorIterator<AActor> It(W); It; ++It)
		{
			const FString Sn = It->GetClass()->GetName();
			if (Sn.StartsWith(TEXT("bm_key")) || Sn.StartsWith(TEXT("neckale"))) { Yoksay.Add(*It); }
		}

		struct FNokta { FVector P; FVector ZP; int32 B; };
		TArray<FNokta> Noktalar;
		TMap<FString, int32> NoktaSay;
		FCollisionQueryParams Par(SCENE_QUERY_STAT(YerSayZemin), true);
		Par.AddIgnoredActors(Yoksay);
		for (TActorIterator<ATargetPoint> It(W); It; ++It)
		{
			for (const FName& Et : It->Tags)
			{
				if (!Et.ToString().StartsWith(TEXT("AnahtarKatman|"))) { continue; }
				const FVector P = It->GetActorLocation();
				FVector Zm = P;
				FHitResult V;
				if (W->LineTraceSingleByChannel(V, P + FVector(0.f, 0.f, 30.f), P - FVector(0.f, 0.f, 60.f), ECC_Visibility, Par)
					&& !V.bStartPenetrating && V.ImpactNormal.Z > 0.6f)
				{
					Zm.Z = V.ImpactPoint.Z + 0.6f;
				}
				const int32 B = H->BolgeNo(FVector(P.X, P.Y, Zm.Z));
				Noktalar.Add({ P, FVector(Zm.X, Zm.Y, Zm.Z - 0.6), B });
				NoktaSay.FindOrAdd(B == INDEX_NONE ? FString(TEXT("bolge yok")) : H->BolgeAdi(B))++;
				break;
			}
		}

		GAlmaYerler.Reset();
		struct FYer { FString Bolge; FString Tur; FString Aktor; FString Mesh; FVector L = FVector::ZeroVector; double Yuk = 0.0; };
		TMap<FString, FYer> Yerler;
		FRandomStream R(20221222);
		// Aday ornekleme rastgele oldugu icin tek tur yetmez: tur sayisi arguman (varsayilan 12, en cok 40); art arda 2 turda yeni yer cikmazsa durur.
		const int32 TurSayisi = Arg.Num() > 0 ? FMath::Clamp(FCString::Atoi(*Arg[0]), 1, 40) : 12;
		int32 OncekiSay = 0;
		int32 DurgunTur = 0;
		for (int32 Gec = 0; Gec < TurSayisi && DurgunTur < 2; ++Gec)
		{
			GOnbellekHazir = false;
			for (const FNokta& N : Noktalar)
			{
				if (N.B == INDEX_NONE) { continue; }
				const FString PAd = H->BolgeAdi(N.B);
				if (PAd.Contains(TEXT("dış koridoru"))) { continue; }
				TArray<FToplananYer> Top;
				GToplayici = &Top;
				TSet<const AActor*> Kul;
				FVector Cikis = FVector::ZeroVector;
				AActor* Ebv = nullptr;
				AActor* Kap = nullptr;
				KonteynerIciKademe(W, N.ZP, R, Yoksay, Kul, Cikis, Ebv, Kap, 1500.f);
				MobilyaYuzeyiKademe(W, N.ZP, R, Yoksay, Kul, Cikis, 2000.f, true);
				GToplayici = nullptr;
				for (const FToplananYer& T : Top)
				{
					if (H->BolgeNo(T.Nokta) != N.B) { continue; }   // dagitimdaki bolge guvencesi ile ayni
					const FString Kimlik = FString::Printf(TEXT("%s|%s|%d"), *T.Tur, T.A ? *T.A->GetName() : TEXT("?"), FMath::RoundToInt(T.Nokta.Z / 8.0));
					if (Yerler.Contains(Kimlik)) { continue; }
					FYer Y;
					Y.Bolge = PAd;
					Y.Tur = T.Tur;
					Y.Aktor = T.A ? T.A->GetName() : FString(TEXT("?"));
					const AStaticMeshActor* SA = Cast<AStaticMeshActor>(const_cast<AActor*>(T.A));
					Y.Mesh = (SA && SA->GetStaticMeshComponent() && SA->GetStaticMeshComponent()->GetStaticMesh()) ? SA->GetStaticMeshComponent()->GetStaticMesh()->GetName() : FString();
					Y.L = T.Nokta;
					Y.Yuk = T.Nokta.Z - N.ZP.Z;
					Yerler.Add(Kimlik, Y);
					GAlmaYerler.Add({ PAd, T.Tur, Y.Aktor, Y.Mesh, T.Nokta, N.ZP, const_cast<AActor*>(T.A) });
				}
			}
			DurgunTur = (Yerler.Num() == OncekiSay) ? DurgunTur + 1 : 0;
			OncekiSay = Yerler.Num();
			UE_LOG(LogTemp, Log, TEXT("AnahtarYerleri: tur %d tamam, toplam benzersiz yer %d"), Gec + 1, Yerler.Num());
		}

		struct FOz { int32 Cek = 0; int32 Dolap = 0; int32 Sandik = 0; int32 Yuzey = 0; TSet<FString> Aktorler; };
		TMap<FString, FOz> Oz;
		TArray<FYer> Liste;
		for (const TPair<FString, FYer>& C : Yerler) { Liste.Add(C.Value); }
		Liste.Sort([](const FYer& A, const FYer& B) { return A.Bolge != B.Bolge ? A.Bolge < B.Bolge : (A.Tur != B.Tur ? A.Tur < B.Tur : A.Aktor < B.Aktor); });
		FString Detay = TEXT("bolge;tur;aktor;mesh;x;y;z;yukseklik_zeminden\n");
		for (const FYer& Y : Liste)
		{
			FOz& O = Oz.FindOrAdd(Y.Bolge);
			if (Y.Tur == TEXT("cekmece")) { ++O.Cek; } else if (Y.Tur == TEXT("dolap")) { ++O.Dolap; } else if (Y.Tur == TEXT("sandik")) { ++O.Sandik; } else { ++O.Yuzey; }
			O.Aktorler.Add(Y.Aktor);
			Detay += FString::Printf(TEXT("%s;%s;%s;%s;%.0f;%.0f;%.0f;%.0f\n"), *Y.Bolge, *Y.Tur, *Y.Aktor, *Y.Mesh, Y.L.X, Y.L.Y, Y.L.Z, Y.Yuk);
		}
		FFileHelper::SaveStringToFile(Detay, *(FPaths::ProjectSavedDir() / TEXT("AnahtarYerleri.csv")), FFileHelper::EEncodingOptions::ForceUTF8);

		TArray<FString> Adlar;
		NoktaSay.GenerateKeyArray(Adlar);
		for (const TPair<FString, FOz>& C : Oz) { Adlar.AddUnique(C.Key); }
		Adlar.Sort();
		FString Ozet = TEXT("bolge;hedef_nokta;cekmece;dolap_kapagi;sandik;yuzey;TOPLAM_YER;farkli_mobilya\n");
		for (const FString& B : Adlar)
		{
			if (B.Contains(TEXT("dış koridoru")) || B == TEXT("bolge yok")) { continue; }
			const FOz* O = Oz.Find(B);
			const int32 Cek = O ? O->Cek : 0, Dol = O ? O->Dolap : 0, San = O ? O->Sandik : 0, Yuz = O ? O->Yuzey : 0, Mob = O ? O->Aktorler.Num() : 0;
			Ozet += FString::Printf(TEXT("%s;%d;%d;%d;%d;%d;%d;%d\n"), *B, NoktaSay.FindRef(B), Cek, Dol, San, Yuz, Cek + Dol + San + Yuz, Mob);
			UE_LOG(LogTemp, Log, TEXT("AnahtarYerleri: %s | nokta %d | cekmece %d dolap %d sandik %d yuzey %d | TOPLAM %d (%d mobilya)"), *B, NoktaSay.FindRef(B), Cek, Dol, San, Yuz, Cek + Dol + San + Yuz, Mob);
		}
		FFileHelper::SaveStringToFile(Ozet, *(FPaths::ProjectSavedDir() / TEXT("AnahtarYerleriOzet.csv")), FFileHelper::EEncodingOptions::ForceUTF8);
		UE_LOG(LogTemp, Log, TEXT("AnahtarYerleri: BITTI. %d yer, %d bolge. Saved/AnahtarYerleri.csv + AnahtarYerleriOzet.csv | su an zemine konmus esya: %d"), Liste.Num(), Adlar.Num(), GZeminEsya.Num());
	}
	FAutoConsoleCommandWithWorldAndArgs GKomutAnahtarYerleri(TEXT("mahzen.AnahtarYerleri"),
		TEXT("mahzen.AnahtarYerleri: anahtar konabilecek bütün yerleri dagitimin kendi kontrolleriyle bolge bolge listeler (Saved/AnahtarYerleri*.csv)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&YerSayKos));
}
// mahzen.DagitimMobilya : bolge x mesh adi bazinda mobilya dokumu -> Saved/DagitimMobilya.csv (bolge;mesh;hareketli;adet;ort_boy_z;ort_ust_z)
namespace
{
	void MobilyaDokumKos(const TArray<FString>& Arg, UWorld* W)
	{
		UMahzenHaritaAltSistemi* H = W ? W->GetSubsystem<UMahzenHaritaAltSistemi>() : nullptr;
		if (!H) { UE_LOG(LogTemp, Warning, TEXT("DagitimMobilya: harita altsistemi yok (PIE'de calistir)")); return; }
		if (!H->Hazir()) { H->Kur(); }
		struct FM { int32 Adet = 0; double Z = 0; double Ust = 0; bool bHar = false; };
		TMap<FString, FM> M;
		for (TActorIterator<AStaticMeshActor> It(W); It; ++It)
		{
			AStaticMeshActor* A = *It;
			const UStaticMeshComponent* C = A->GetStaticMeshComponent();
			if (!C || !C->GetStaticMesh()) { continue; }
			const FBox KK = C->Bounds.GetBox();
			const FVector BB = KK.GetSize();
			const FString Mesh = C->GetStaticMesh()->GetName();
			const FString ML = Mesh.ToLower();
			if (ML.Contains(TEXT("wall")) || ML.Contains(TEXT("floor")) || ML.Contains(TEXT("ceiling")) || ML.Contains(TEXT("duvar"))
				|| ML.Contains(TEXT("zemin")) || ML.Contains(TEXT("tavan")) || ML.Contains(TEXT("doorframe")) || FMath::Max(BB.X, BB.Y) > 450.0) { continue; }
			const int32 B = H->BolgeNo(KK.GetCenter());
			if (B == INDEX_NONE) { continue; }
			if (H->BolgeAdi(B).Contains(TEXT("Merdiven")))
			{
				UE_LOG(LogTemp, Log, TEXT("MerdivenMobilya: %s | %s | %s | boy %.0f,%.0f,%.0f"), *H->BolgeAdi(B), *Mesh, *KK.GetCenter().ToCompactString(), BB.X, BB.Y, BB.Z);
			}
			const FString Anahtar = H->BolgeAdi(B) + TEXT("|") + Mesh;
			FM& E = M.FindOrAdd(Anahtar);
			E.Adet++; E.Z += BB.Z; E.Ust += KK.Max.Z; E.bHar = AMobilyaYoneticisi::HareketliParcaMi(A);
		}
		TArray<FString> Anahtarlar;
		M.GenerateKeyArray(Anahtarlar);
		Anahtarlar.Sort();
		FString Cikti = TEXT("bolge;mesh;hareketli;adet;ort_boy_z;ort_ust_z\n");
		for (const FString& K : Anahtarlar)
		{
			FString B, Ms; K.Split(TEXT("|"), &B, &Ms);
			const FM& E = M[K];
			Cikti += FString::Printf(TEXT("%s;%s;%d;%d;%.0f;%.0f\n"), *B, *Ms, E.bHar ? 1 : 0, E.Adet, E.Z / E.Adet, E.Ust / E.Adet);
		}
		FFileHelper::SaveStringToFile(Cikti, *(FPaths::ProjectSavedDir() / TEXT("DagitimMobilya.csv")), FFileHelper::EEncodingOptions::ForceUTF8);
		UE_LOG(LogTemp, Log, TEXT("DagitimMobilya: yazildi (%d satir)"), Anahtarlar.Num());
	}
	FAutoConsoleCommandWithWorldAndArgs GKomutMobilya(TEXT("mahzen.DagitimMobilya"),
		TEXT("mahzen.DagitimMobilya: bolge x mesh mobilya dokumunu Saved/DagitimMobilya.csv'ye yazar."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&MobilyaDokumKos));
}

// ---- 25.12 GERCEK ALMA TESTI -------------------------------------------------------------------------------------------
// mahzen.AlmaTest [bas] [adet] : AnahtarYerleri'nin buldugu HER yere (+ aski noktalari) gercek bir anahtar koyar; oyuncuyu o yerin cevresinde yuruyerek
// varilabilen, govdesinin sigdigi noktalara goturur; kap kapaliysa oyundaki nisan kuraliyla acar; E tusunun hedef seciminden gecirip esyayi alir ve
// cantaya girdigini dogrular. Sonuc Saved/AlmaTest.csv. Yalniz test icin; PIE dunyasinin mevcut esyalarini kenara tasir.
namespace
{
	struct FAlmaTesti
	{
		TWeakObjectPtr<UWorld> W;
		TArray<FAlmaYer> Yerler;
		int32 No = 0, Son = 0, Aday = 0, Adim = 0, Bekle = 0, Nisan = 0, Kap = -1;
		TArray<FVector> Durus;
		TWeakObjectPtr<AActor> Esya;
		FString EsyaAd, Neden;
		FString Cikti;
		int32 Gecen = 0, Kalan = 0;
		bool bKapAcildi = false;
		double BasZaman = 0.0;
	};
	TSharedPtr<FAlmaTesti> GAlma;
	bool GAlmaKapaliKontrol = false;   // ters deneme: kap HIC acilmaz, esya alinamamali

	void AlmaBak(APlayerController* PC, const FVector& H)
	{
		FVector G; FRotator R;
		PC->GetPlayerViewPoint(G, R);
		PC->SetControlRotation((H - G).Rotation());
	}

	TMap<FIntVector, FVector> GAlmaYurunen;   // hucre -> oyuncu govdesinin merkezi (yurunerek varilan)

	/** Oyuncunun kendi kapsuluyle evi adim adim tarar (14 cm izgara, 40 cm basamak). Kapilar acilabilir sayilir. Yol agindan (navmesh) bagimsizdir. */
	void AlmaYuru(UWorld* W, ACharacter* P)
	{
		GAlmaYurunen.Reset();
		const UCapsuleComponent* Kp = P->GetCapsuleComponent();
		const float R = Kp->GetScaledCapsuleRadius() - 1.f, HH = Kp->GetScaledCapsuleHalfHeight() - 1.f;
		const FCollisionShape Sk = FCollisionShape::MakeCapsule(R, HH);
		FCollisionQueryParams Q(SCENE_QUERY_STAT(AlmaYuru), false, P);
		for (TActorIterator<AActor> It(W); It; ++It)
		{
			const FString Sn = It->GetClass()->GetName();
			if (Sn.StartsWith(TEXT("bp_kap")) || It->IsA<APawn>()) { Q.AddIgnoredActor(*It); }
		}
		constexpr double Adm = 14.0, Bsm = 40.0;
		auto Huc = [Adm](const FVector& V) { return FIntVector(FMath::RoundToInt(V.X / Adm), FMath::RoundToInt(V.Y / Adm), FMath::RoundToInt(V.Z / 60.0)); };
		TArray<FVector> Sira;
		for (const FVector& B : { FVector(1640, 1900, 460), FVector(1150, 2540, 745) })
		{
			FHitResult V;
			bool bOldu = false;
			for (int32 k = 0; k < 300 && !bOldu; ++k)
			{
				const FVector B2 = B + FVector((k % 10 - 5) * 30.0, ((k / 10) % 10 - 5) * 30.0, (k / 100) * 12.0);
				bOldu = W->SweepSingleByChannel(V, B2, B2 - FVector(0, 0, 90), FQuat::Identity, ECC_Pawn, Sk, Q) && !V.bStartPenetrating && V.ImpactNormal.Z > 0.7;
			}
			if (bOldu) { Sira.Add(V.Location); GAlmaYurunen.Add(Huc(V.Location), V.Location); UE_LOG(LogTemp, Log, TEXT("AlmaTest: baslangic %s zemin %.0f"), *V.Location.ToCompactString(), V.ImpactPoint.Z); }
			else { UE_LOG(LogTemp, Warning, TEXT("AlmaTest: yurume baslangici bos degil %s: %s"), *B.ToCompactString(), *GetNameSafe(V.GetActor())); }
		}
		for (int32 n = 0; n < Sira.Num() && n < 200000; ++n)
		{
			const FVector C = Sira[n];
			for (int32 y = 0; y < 4; ++y)
			{
				const FVector D(y == 0 ? Adm : (y == 1 ? -Adm : 0.0), y == 2 ? Adm : (y == 3 ? -Adm : 0.0), 0.0);
				const FVector H = C + D;
				if (H.X < -400 || H.X > 2700 || H.Y < 450 || H.Y > 4500) { continue; }   // evin disina tasma
				if (GAlmaYurunen.Contains(Huc(H))) { continue; }
				FHitResult V;
				FVector U = C + FVector(0, 0, 2.0);
				bool bGecis = false;
				for (const double Kal : { 2.0, 12.0, 24.0, Bsm })   // once kucuk adim: alcak tavanli odada 40 cm kalkis tavana carpar
				{
					U = C + FVector(0, 0, Kal);
					if (Kal > 2.0 && W->SweepTestByChannel(C + FVector(0, 0, 2.0), U, FQuat::Identity, ECC_Pawn, Sk, Q)) { break; }
					if (!W->SweepTestByChannel(U, U + D, FQuat::Identity, ECC_Pawn, Sk, Q)) { bGecis = true; break; }
				}
				if (!bGecis) { continue; }
				if (!W->SweepSingleByChannel(V, U + D, H - FVector(0, 0, Bsm), FQuat::Identity, ECC_Pawn, Sk, Q) || V.bStartPenetrating || V.ImpactNormal.Z < 0.5) { continue; }
				const FIntVector K = Huc(V.Location);
				if (GAlmaYurunen.Contains(K)) { continue; }
				GAlmaYurunen.Add(K, V.Location);
				Sira.Add(V.Location);
			}
		}
		UE_LOG(LogTemp, Log, TEXT("AlmaTest: yurunen hucre %d (kapsul r %.0f, yarim boy %.0f)"), GAlmaYurunen.Num(), R, HH);
	}

	/** Yerin cevresinde oyuncunun gercekten yuruyup durabildigi noktalar (yakindan uzaga, 30 cm arayla). */
	void AlmaDuruslar(UWorld* W, ACharacter* P, const FAlmaYer& Y, TArray<FVector>& Out)
	{
		Out.Reset();
		const float HH = P->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		TArray<FVector> T;
		for (const TPair<FIntVector, FVector>& C : GAlmaYurunen)
		{
			const double D = FVector::Dist2D(C.Value, Y.L);
			const double Dz = Y.L.Z - (C.Value.Z - HH);   // ayaktan yukseklik
			if (D < 215.0 && Dz > -40.0 && Dz < 230.0) { T.Add(C.Value); }
		}
		T.Sort([&Y](const FVector& A, const FVector& B) { return FVector::DistSquared2D(A, Y.L) < FVector::DistSquared2D(B, Y.L); });
		for (const FVector& V : T)
		{
			if (Out.Num() < 60 && !Out.ContainsByPredicate([&V](const FVector& O) { return FVector::DistSquared(O, V) < 900.0; })) { Out.Add(V + FVector(0, 0, 2)); }
		}
	}

	bool AlmaTik(float)
	{
		TSharedPtr<FAlmaTesti> T = GAlma;
		UWorld* W = T.IsValid() ? T->W.Get() : nullptr;
		APlayerController* PC = W ? UGameplayStatics::GetPlayerController(W, 0) : nullptr;
		ACharacter* P = PC ? Cast<ACharacter>(PC->GetPawn()) : nullptr;
		UEtkilesimSunucu* Bil = P ? P->FindComponentByClass<UEtkilesimSunucu>() : nullptr;
		AMobilyaYoneticisi* M = W ? AMobilyaYoneticisi::Bul(W) : nullptr;
		if (!Bil || !M) { UE_LOG(LogTemp, Warning, TEXT("AlmaTest: DURDU (oyuncu yok) %d. yerde"), T.IsValid() ? T->No : -1); GAlma.Reset(); return false; }
		if (T->Bekle > 0) { --T->Bekle; return true; }

		auto Bitir = [&](bool bGecti)
		{
			const FAlmaYer& Y = T->Yerler[T->No];
			(bGecti ? T->Gecen : T->Kalan)++;
			T->Cikti += FString::Printf(TEXT("%d;%s;%s;%s;%s;%.0f;%.0f;%.0f;%s;%s;%d;%d\n"), T->No, bGecti ? TEXT("GECTI") : TEXT("KALDI"), *Y.Bolge, *Y.Tur, *Y.Mesh, Y.L.X, Y.L.Y, Y.L.Z,
				*Y.Aktor, bGecti ? TEXT("") : *T->Neden, T->Durus.Num(), T->Aday);
			if (AActor* A = T->Esya.Get()) { A->Destroy(); }
			if (T->Kap >= 0 && M->ParcaAcikMi(T->Kap)) { M->DegistirTest(T->Kap); }
			if (FArrayProperty* AP = UEtkilesimSunucu::CantaOzelligi(P))   // canta dolmasin: yalniz test esyasini cikar
			{
				FScriptArrayHelper Dz(AP, AP->ContainerPtrToValuePtr<void>(P));
				const FStrProperty* Ic = CastField<FStrProperty>(AP->Inner);
				for (int32 i = Dz.Num() - 1; i >= 0; --i) { if (Ic->GetPropertyValue(Dz.GetRawPtr(i)).StartsWith(TEXT("AlmaTest"))) { Dz.RemoveValues(i, 1); } }
			}
			T->No++; T->Adim = 0; T->Aday = 0; T->Nisan = 0; T->Kap = -1; T->bKapAcildi = false; T->Bekle = 2;
		};
		auto SonrakiAday = [&]() { T->Aday++; T->Nisan = 0; T->Adim = 1; };

		if (T->No >= T->Son)
		{
			FFileHelper::SaveStringToFile(T->Cikti, *(FPaths::ProjectSavedDir() / TEXT("AlmaTest.csv")), FFileHelper::EEncodingOptions::ForceUTF8);
			UE_LOG(LogTemp, Log, TEXT("AlmaTest: BITTI. gecti %d, kaldi %d, sure %.0f sn"), T->Gecen, T->Kalan, FPlatformTime::Seconds() - T->BasZaman);
			GAlma.Reset();
			return false;
		}
		const FAlmaYer& Y = T->Yerler[T->No];
		const bool bKapli = Y.Tur != TEXT("yuzey") && Y.Tur != TEXT("aski");
		AActor* Kap = bKapli ? Y.A.Get() : nullptr;

		switch (T->Adim)
		{
		case 0:   // esyayi koy, duruslari bul
		{
			T->Neden = TEXT("");
			UClass* Sinif = nullptr;
			for (TActorIterator<AActor> It(W); It; ++It) { if (It->GetClass()->GetName().StartsWith(TEXT("bm_key"))) { Sinif = It->GetClass(); break; } }
			if (!Sinif) { T->Neden = TEXT("esya sinifi yok"); Bitir(false); return true; }
			const FTransform Bas(FRotator::ZeroRotator, Y.L);
			AActor* A = W->SpawnActorDeferred<AActor>(Sinif, Bas, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			T->EsyaAd = FString::Printf(TEXT("AlmaTest %d"), T->No);
			if (FStrProperty* SP = FindFProperty<FStrProperty>(Sinif, TEXT("anahtarısmı"))) { SP->SetPropertyValue_InContainer(A, T->EsyaAd); }
			if (FIntProperty* KP = FindFProperty<FIntProperty>(Sinif, TEXT("KatmanNo"))) { KP->SetPropertyValue_InContainer(A, 0); }
			A->FinishSpawning(Bas);
			TArray<UStaticMeshComponent*> Ms;
			A->GetComponents<UStaticMeshComponent>(Ms);
			for (UStaticMeshComponent* C : Ms) { C->SetSimulatePhysics(false); }
			A->SetActorLocation(Y.L, false, nullptr, ETeleportType::TeleportPhysics);
			if (Kap)
			{
				KabaSigdir(A, Y.L, {});
				const bool bBagli = Y.Tur == TEXT("cekmece");
				if (bBagli) { A->AttachToActor(Kap, FAttachmentTransformRules::KeepWorldTransform); }
				GAnahtarKabi.Add(A, FKabiKaydi{ Kap, A->GetActorLocation(), bBagli });
			}
			T->Esya = A;
			AlmaDuruslar(W, P, Y, T->Durus);
			if (T->Durus.Num() == 0) { T->Neden = TEXT("yanina yurunemiyor"); Bitir(false); return true; }
			T->Adim = 1;
			return true;
		}
		case 1:   // durusa git
			if (!T->Durus.IsValidIndex(T->Aday) || T->Aday >= 60)
			{
				if (bKapli && !T->bKapAcildi) { T->Neden = TEXT("kap acilamadi"); }
				else if (T->Neden.IsEmpty()) { T->Neden = TEXT("esya hedeflenemedi"); }
				Bitir(false);
				return true;
			}
			P->GetCharacterMovement()->StopMovementImmediately();
			P->SetActorLocation(T->Durus[T->Aday], false, nullptr, ETeleportType::TeleportPhysics);
			T->Adim = (bKapli && !T->bKapAcildi && !GAlmaKapaliKontrol) ? 2 : 4;
			T->Bekle = 1;
			return true;
		case 2:   // kabi nisan alarak ac
		{
			const AStaticMeshActor* SA = Cast<AStaticMeshActor>(Kap);
			if (!SA) { T->Neden = TEXT("kap yok"); Bitir(false); return true; }
			const FBox KK = SA->GetStaticMeshComponent()->Bounds.GetBox();
			FVector G; FRotator R;
			PC->GetPlayerViewPoint(G, R);
			const FVector E = KK.GetExtent() * 0.55;
			const FVector Ofs[] = { FVector(0, 0, 0), FVector(E.X, E.Y, E.Z), FVector(-E.X, -E.Y, E.Z), FVector(E.X, E.Y, -E.Z), FVector(-E.X, -E.Y, -E.Z), FVector(0, 0, KK.GetExtent().Z) };
			for (const FVector& O : Ofs)
			{
				const int32 Ix = M->NisanIndeksi(G, (KK.GetCenter() + O - G).GetSafeNormal(), P);
				if (Ix < 0) { continue; }
				const bool bOnce = M->ParcaAcikMi(Ix);
				if (!bOnce) { M->DegistirTest(Ix); }
				if (M->AktorAcikMi(Kap)) { T->Kap = Ix; T->bKapAcildi = true; break; }
				if (!bOnce && M->ParcaAcikMi(Ix)) { M->DegistirTest(Ix); }   // yanlis parca: geri kapat
			}
			if (!T->bKapAcildi) { SonrakiAday(); return true; }
			T->Adim = 4;
			T->Bekle = 14;   // acilma bitsin
			return true;
		}
		case 4:   // esyaya bak
		{
			AActor* A = T->Esya.Get();
			if (!A) { T->Neden = TEXT("esya kayboldu"); Bitir(false); return true; }
			const FBox B = A->GetComponentsBoundingBox(true);
			AlmaBak(PC, B.IsValid ? B.GetCenter() : A->GetActorLocation());
			T->Adim = 5;
			T->Bekle = 2;
			return true;
		}
		case 5:   // E tusunun hedefi bu esya mi? evetse al
		{
			AActor* A = T->Esya.Get();
			if (EtkilesimIpucuYardim::KapAnahtariBul(PC, P, 250.f) != A) { SonrakiAday(); return true; }
			Bil->EsyayiAl(A);
			T->Adim = 6;
			T->Bekle = 3;
			return true;
		}
		default:   // cantada mi?
			if (UEtkilesimSunucu::CantaOku(P).ContainsByPredicate([&T](const FString& S) { return S.Equals(T->EsyaAd, ESearchCase::IgnoreCase); })) { Bitir(true); return true; }
			T->Neden = TEXT("alindi ama cantaya girmedi");
			SonrakiAday();
			return true;
		}
	}

	void AlmaTestKos(const TArray<FString>& Arg, UWorld* W)
	{
		if (!W || GAlma.IsValid()) { return; }
		if (GAlmaYerler.Num() == 0 || !GAlmaYerler[0].A.IsValid() || GAlmaYerler[0].A->GetWorld() != W)   // onceki oyun oturumunun listesi kullanilmasin
		{
			YerSayKos({}, W);
			// Tavandan sarkan askilar da esya yeri.
			UMahzenHaritaAltSistemi* H = W->GetSubsystem<UMahzenHaritaAltSistemi>();
			for (TActorIterator<ATargetPoint> It(W); It; ++It)
			{
				if (!It->Tags.Contains(FName(TEXT("AnahtarAski")))) { continue; }
				const FVector L = It->GetActorLocation();
				FHitResult V;
				FCollisionQueryParams Q(SCENE_QUERY_STAT(AlmaAski), true);
				const bool bZ = W->LineTraceSingleByObjectType(V, L - FVector(0, 0, 25), L - FVector(0, 0, 400), FCollisionObjectQueryParams(ECC_WorldStatic), Q);
				const int32 B = H ? H->BolgeNo(L) : INDEX_NONE;
				FVector Zm = bZ ? FVector(V.ImpactPoint) : L - FVector(0, 0, 150);
				if (UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(W))
				{
					FNavLocation N;
					if (Nav->ProjectPointToNavigation(Zm, N, FVector(150, 150, 120))) { Zm = N.Location; }
				}
				GAlmaYerler.Add({ B == INDEX_NONE ? FString(TEXT("bolge yok")) : H->BolgeAdi(B), TEXT("aski"), It->GetName(), TEXT(""), L, Zm, nullptr });
			}
		}
		for (TActorIterator<AActor> It(W); It; ++It)
		{
			const FString Sn = It->GetClass()->GetName();
			if (Sn.StartsWith(TEXT("bm_key")) || Sn.StartsWith(TEXT("neckale"))) { It->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform); It->SetActorLocation(FVector(0, 0, 20000)); }
		}
		if (AMobilyaYoneticisi* M = AMobilyaYoneticisi::Bul(W)) { M->AcilmaSuresiSn = 0.05f; }
		{ if (ACharacter* YP = Cast<ACharacter>(UGameplayStatics::GetPlayerPawn(W, 0))) { AlmaYuru(W, YP); } }
		GAlma = MakeShared<FAlmaTesti>();
		GAlmaKapaliKontrol = Arg.Num() > 2 && Arg[2] == TEXT("kapali");
		GAlma->W = W;
		GAlma->Yerler = GAlmaYerler;
		GAlma->No = Arg.Num() > 0 ? FCString::Atoi(*Arg[0]) : 0;
		GAlma->Son = FMath::Min(GAlmaYerler.Num(), Arg.Num() > 1 ? GAlma->No + FCString::Atoi(*Arg[1]) : MAX_int32);
		GAlma->BasZaman = FPlatformTime::Seconds();
		GAlma->Cikti = TEXT("no;sonuc;bolge;tur;mesh;x;y;z;aktor;neden;durus_sayisi;kacinci_durus\n");
		UE_LOG(LogTemp, Log, TEXT("AlmaTest: basladi, %d yer (%d-%d)"), GAlmaYerler.Num(), GAlma->No, GAlma->Son);
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&AlmaTik), 0.f);
	}
	FAutoConsoleCommandWithWorldAndArgs GKomutAlmaTest(TEXT("mahzen.AlmaTest"),
		TEXT("mahzen.AlmaTest [bas] [adet] [kapali]: esya konabilecek her yerden esyanin gercekten alinabildigini dener (Saved/AlmaTest.csv)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&AlmaTestKos));
}
