#include "MobilyaYoneticisi.h"

#include "Components/StaticMeshComponent.h"
#include "Containers/StaticArray.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Blueprint/UserWidget.h"
#include "PhysicsEngine/BodySetup.h"
#include "EtkilesimIpucuHUD.h"
#include "ElBileseni.h"
#include "EtkilesimSunucu.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "MahzenAyar.h"
#include "GorevSistemi.h"
#include "Net/UnrealNetwork.h"
#include "OyunDurumu.h"
#include "Sound/SoundBase.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

extern bool GKarIpucuVar;   // KarakolDava.cpp

namespace
{
	// Mesh adından parça türü. Dönüş: false = hareketli parça değil.
	bool TurBul(const FString& MeshAdi, EMobilyaTuru& OutTur)
	{
		const FString A = MeshAdi.ToLower();
		if (A.Contains(TEXT("doorframe")) || A.Contains(TEXT("doormat")) || A.Contains(TEXT("lantern"))
			|| A.Contains(TEXT("tray")))
		{
			return false;
		}
		// 17.11: GothicCommode_01_door01..03 adi "kapak" ama 100x54x25 cm yassi CEKMECE (mentese gibi donunce capraz aciliyordu)
		if (A.Contains(TEXT("gothiccommode")) && A.Contains(TEXT("_door")))
		{
			OutTur = EMobilyaTuru::Cekmece;
			return true;
		}
		// 17.11: eski K_AltCekmece60 tek parca modul (govde+cekmeceler) tum blogu yana kaydiriyordu; artik yalniz ayri cekmece parcalari (..._drawer_NN) hareket eder.
		if (A.Contains(TEXT("_drawer_")))
		{
			OutTur = EMobilyaTuru::Cekmece;
			return true;
		}
		// "_door_01", "_door1", "_door01": "_door" ardından rakam ya da "_rakam"
		int32 Idx = A.Find(TEXT("_door"));
		if (Idx != INDEX_NONE)
		{
			const FString Son = A.Mid(Idx + 5);
			if (Son.Len() > 0 && (FChar::IsDigit(Son[0]) || (Son[0] == TEXT('_') && Son.Len() > 1 && FChar::IsDigit(Son[1]))))
			{
				OutTur = EMobilyaTuru::Kapak;
				return true;
			}
		}
		if (A.Contains(TEXT("_lid")))   // 07.12: bavul kapaklari artik acilmaz (kullanici istegi)
		{
			OutTur = EMobilyaTuru::Kapagi;
			return true;
		}
		return false;
	}

	bool AktorParcaMi(const AActor* A, EMobilyaTuru& OutTur)
	{
		const AStaticMeshActor* SMA = Cast<AStaticMeshActor>(A);
		if (!SMA)
		{
			return false;
		}
		// 15.12: "CekmeceSabit" etiketli çekmece açılmaz ve içine eşya/anahtar konmaz (Güvenlik Odası'ndaki 33 çekmece oyuncuyu çok
		// oyalıyordu; yalnız birkaçı açılır, kalanı kapalı dekor kalır). AnahtarDagitici de aynı fonksiyonla aday topladığı için ikisi birden elenir.
		if (A->ActorHasTag(TEXT("CekmeceSabit")))
		{
			return false;
		}
		const UStaticMeshComponent* C = SMA->GetStaticMeshComponent();
		return C && C->GetStaticMesh() && TurBul(C->GetStaticMesh()->GetName(), OutTur);
	}

	float OBBYariBoy(const UStaticMeshComponent* C, const FVector& Eksen)
	{
		// Parçanın verilen dünya ekseni boyunca yarı uzunluğu (yönlü kutu).
		const FBoxSphereBounds Yerel = C->GetStaticMesh()->GetBounds();
		const FVector Olcek = C->GetComponentScale().GetAbs();
		const FVector Yari = Yerel.BoxExtent * Olcek;
		const FQuat Q = C->GetComponentQuat();
		return FMath::Abs(FVector::DotProduct(Eksen, Q.GetAxisX())) * Yari.X
			+ FMath::Abs(FVector::DotProduct(Eksen, Q.GetAxisY())) * Yari.Y
			+ FMath::Abs(FVector::DotProduct(Eksen, Q.GetAxisZ())) * Yari.Z;
	}

	FVector OBBMerkez(const UStaticMeshComponent* C)
	{
		return C->GetComponentTransform().TransformPosition(C->GetStaticMesh()->GetBounds().Origin * 1.0f);
	}

	float MobilyaYumusat(float T)
	{
		T = FMath::Clamp(T, 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}
}

AMobilyaYoneticisi::AMobilyaYoneticisi()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(5.f);
	SetReplicatingMovement(false);

	USceneComponent* Kok = CreateDefaultSubobject<USceneComponent>(TEXT("Kok"));
	SetRootComponent(Kok);
}

void AMobilyaYoneticisi::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AMobilyaYoneticisi, Durum);
}

AMobilyaYoneticisi* AMobilyaYoneticisi::Bul(const UObject* DunyaBaglami)
{
	UWorld* W = GEngine ? GEngine->GetWorldFromContextObject(DunyaBaglami, EGetWorldErrorMode::ReturnNull) : nullptr;
	if (!W)
	{
		return nullptr;
	}
	for (TActorIterator<AMobilyaYoneticisi> It(W); It; ++It)
	{
		return *It;
	}
	return nullptr;
}

AMobilyaYoneticisi* AMobilyaYoneticisi::Kur(UWorld* Dunya)
{
	if (!Dunya || !Dunya->IsGameWorld() || Dunya->GetNetMode() == NM_Client)
	{
		return nullptr;
	}
	if (AMobilyaYoneticisi* Var = Bul(Dunya))
	{
		return Var;
	}
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	// 07.12: etkilesim menzili 250 -> 170 cm (koridorda uzaktan "E"/"Anahtar" ipucu cikmasin)
	AMobilyaYoneticisi* Yeni = Dunya->SpawnActor<AMobilyaYoneticisi>(AMobilyaYoneticisi::StaticClass(), FTransform::Identity, P);
	if (Yeni) { Yeni->EtkilesimMenzili = 170.f; }
	return Yeni;
}

bool AMobilyaYoneticisi::HareketliParcaMi(const AActor* A)
{
	EMobilyaTuru T;
	return AktorParcaMi(A, T);
}

void AMobilyaYoneticisi::BeginPlay()
{
	Super::BeginPlay();
	ParcalariBul();
	if (HasAuthority())
	{
		Durum.Init(0, Parcalar.Num());
	}
	else
	{
		DurumuUygula(false);
	}
}

void AMobilyaYoneticisi::EndPlay(const EEndPlayReason::Type Sebep)
{
	IpucuGizle();
	Super::EndPlay(Sebep);
}

// 23.12: birbirinin icinden gecen acilir parca ciftleri. Biri acilirken digeri aciksa kapatilir.
namespace
{
	TMap<TWeakObjectPtr<const UObject>, TMultiMap<int32, int32>> GMobilyaCakisan;

	struct FMobilyaKutu
	{
		FVector Merkez;
		FVector Eksen[3];
		FVector Yari;
	};

	// Ayirici eksen testi: iki yonlu kutu ic ice mi.
	bool MobilyaKutularKesisir(const FMobilyaKutu& A, const FMobilyaKutu& B)
	{
		auto Ayrik = [&](const FVector& N)
		{
			if (N.SizeSquared() < 1.e-4f) { return false; }
			double Ra = 0.0, Rb = 0.0;
			for (int32 i = 0; i < 3; ++i)
			{
				Ra += A.Yari[i] * FMath::Abs(FVector::DotProduct(A.Eksen[i], N));
				Rb += B.Yari[i] * FMath::Abs(FVector::DotProduct(B.Eksen[i], N));
			}
			return FMath::Abs(FVector::DotProduct(B.Merkez - A.Merkez, N)) > Ra + Rb;
		};
		for (int32 i = 0; i < 3; ++i)
		{
			if (Ayrik(A.Eksen[i]) || Ayrik(B.Eksen[i])) { return false; }
			for (int32 j = 0; j < 3; ++j)
			{
				if (Ayrik(FVector::CrossProduct(A.Eksen[i], B.Eksen[j]))) { return false; }
			}
		}
		return true;
	}
}

void AMobilyaYoneticisi::ParcalariBul()
{
	UWorld* W = GetWorld();
	if (!W || bBulundu)
	{
		return;
	}
	bBulundu = true;

	TArray<AActor*> ParcaAktorleri;
	TArray<AActor*> Govdeler;
	for (TActorIterator<AStaticMeshActor> It(W); It; ++It)
	{
		AStaticMeshActor* A = *It;
		EMobilyaTuru T;
		if (AktorParcaMi(A, T))
		{
			ParcaAktorleri.Add(A);
			continue;
		}
		const UStaticMeshComponent* C = A->GetStaticMeshComponent();
		if (!C || !C->GetStaticMesh())
		{
			continue;
		}
		const FString Ad = C->GetStaticMesh()->GetName().ToLower();
		if (Ad.Contains(TEXT("wall")) || Ad.Contains(TEXT("floor")) || Ad.Contains(TEXT("ceiling"))
			|| Ad.Contains(TEXT("doorframe")) || Ad.Contains(TEXT("duvar")) || Ad.Contains(TEXT("zemin")) || Ad.Contains(TEXT("tavan")))
		{
			continue;
		}
		const FVector Boy = C->Bounds.BoxExtent * 2.0;
		// 18.12: duvar anahtar kapsülü (SM_Kapsul_Govde) yalnız ~21 cm yüksek; alçak diye elenirse kapağı gövdesiz kalıp açılmıyordu.
		const bool bKapsul = Ad.Contains(TEXT("kapsul"));
		if (FMath::Max(Boy.X, Boy.Y) > 450.0 || Boy.Z > 250.0 || (Boy.Z < 25.0 && !bKapsul))
		{
			continue;
		}
		Govdeler.Add(A);
	}

	// Her makinede AYNI sıra: etiket sıralı (indeksler ağda eşleşmeli).
	ParcaAktorleri.Sort([](const AActor& A, const AActor& B) {
#if WITH_EDITOR
		return A.GetActorLabel() < B.GetActorLabel() ||
			(A.GetActorLabel() == B.GetActorLabel() && A.GetName() < B.GetName());
#else
		return A.GetName() < B.GetName();   // paketli oyunda etiket yok; ad her makinede aynı
#endif
	});

	// 1) Gövde + yön puanları
	for (AActor* A : ParcaAktorleri)
	{
		FMobilyaParca P;
		P.Aktor = A;
		P.Bilesen = Cast<AStaticMeshActor>(A)->GetStaticMeshComponent();
		AktorParcaMi(A, P.Tur);
		if (P.Bilesen.IsValid() && P.Bilesen->GetStaticMesh())
		{
			P.MeshAdi = P.Bilesen->GetStaticMesh()->GetName();
			if (AActor* G = GovdeBul(P, Govdeler))
			{
				P.Govde = G;
				P.bGecerli = true;
				EksenPuanla(P, ParcaAktorleri);
			}
		}
		Parcalar.Add(MoveTemp(P));
	}

	// 2) Aynı mesh'in bütün örneklerinin puanı toplanır: eksen oy çokluğuyla seçilir.
	TMap<FString, TStaticArray<float, 4>> Oylar;
	// Bölünmüş masa/dolap ailelerinde (antique_desk_drawer_03 gibi) tüm parçalar aynı yöne açılır: oy aile adıyla toplanır.
	auto OyAnahtari = [](const FString& Ad) -> FString
	{
		static const TCHAR* Aileler[] = { TEXT("antique_desk_drawer_"), TEXT("rustic_desk_drawer_"), TEXT("nightstand_drawer_"), TEXT("tv_stand_door_"), TEXT("banyo_door_") };
		for (const TCHAR* Aile : Aileler)
		{
			if (Ad.StartsWith(Aile))
			{
				return FString(Aile);
			}
		}
		return Ad;
	};
	for (const FMobilyaParca& P : Parcalar)
	{
		if (!P.bGecerli)
		{
			continue;
		}
		const float Toplam = P.EksenPuani[0] + P.EksenPuani[1] + P.EksenPuani[2] + P.EksenPuani[3];
		if (Toplam <= KINDA_SMALL_NUMBER)
		{
			continue;
		}
		TStaticArray<float, 4>& O = Oylar.FindOrAdd(OyAnahtari(P.MeshAdi));
		for (int32 i = 0; i < 4; ++i)
		{
			O[i] += P.EksenPuani[i] / Toplam;   // her örnek en çok 1 oy
		}
	}
	for (FMobilyaParca& P : Parcalar)
	{
		if (const TStaticArray<float, 4>* O = Oylar.Find(OyAnahtari(P.MeshAdi)))
		{
			int32 En = 0;
			for (int32 i = 1; i < 4; ++i)
			{
				if ((*O)[i] > (*O)[En])
				{
					En = i;
				}
			}
			P.OyEksen = En;
		}
	}

	// 3) Geometri
	int32 Basarisiz = 0;
	for (FMobilyaParca& P : Parcalar)
	{
		P.bGecerli = P.bGecerli && GeometriKur(P);
		if (!P.bGecerli)
		{
			++Basarisiz;
		}
		else
		{
			P.Bilesen->SetMobility(EComponentMobility::Movable);
		}
	}
	UE_LOG(LogTemp, Log, TEXT("Mobilya: %d parca bulundu, %d tanesinin govdesi/geometrisi cozulemedi"), Parcalar.Num(), Basarisiz);

	// 22.12: kapak/cekmece baska bir seyin icine girmesin: acilma adim adim denenir, degecegi yerden hemen once durur.
	// Yalniz haritanin sabit nesneleri ve oda kapilari engel sayilir (anahtar/oyuncu degil: her makinede ayni sonuc).
	TSet<const AActor*> Hareketliler;
	Hareketliler.Append(ParcaAktorleri);
	int32 Sinirlanan = 0;
	for (FMobilyaParca& P : Parcalar)
	{
		UStaticMeshComponent* C = P.Bilesen.Get();
		const AActor* G = P.Govde.Get();
		if (!P.bGecerli || !C || !G)
		{
			continue;
		}
		const FVector GovdeKonum = G->GetActorLocation();
		auto Degenler = [&](float Oran)
		{
			FVector Konum = P.KapaliKonum;
			FQuat Donus = P.KapaliDonus;
			if (P.Tur == EMobilyaTuru::Cekmece)
			{
				Konum += P.KaymaVektoru * Oran;
			}
			else
			{
				const FQuat R(P.Eksen, P.Aci * Oran);
				Konum = P.Pivot + R.RotateVector(P.KapaliKonum - P.Pivot);
				Donus = R * P.KapaliDonus;
			}
			FComponentQueryParams Q(SCENE_QUERY_STAT(MobilyaAcilma));
			Q.AddIgnoredActor(P.Aktor.Get());
			Q.AddIgnoredActor(G);
			TArray<FOverlapResult> Sonuc;
			FCollisionObjectQueryParams Turler(FCollisionObjectQueryParams::AllObjects);
			W->ComponentOverlapMulti(Sonuc, C, Konum, Donus, Q, Turler);
			TSet<const AActor*> Kume;
			for (const FOverlapResult& S : Sonuc)
			{
				const AActor* A = S.GetActor();
				if (!A || Hareketliler.Contains(A))
				{
					continue;
				}
				const bool bKapi = A->GetClass()->GetName().StartsWith(TEXT("bp_kap"));
				const AStaticMeshActor* SM = Cast<AStaticMeshActor>(A);
				if (!bKapi && !SM)
				{
					continue;
				}
				// Ayni mobilyanin mandal/kulp parcalari govdeyle ayni noktadadir; halinin carpisma kutusu yuksek oldugu icin sayilmaz.
				if (SM && (SM->GetActorLocation().Equals(GovdeKonum, 1.0)
					|| (SM->GetStaticMeshComponent()->GetStaticMesh() && SM->GetStaticMeshComponent()->GetStaticMesh()->GetName().Contains(TEXT("Rug")))))
				{
					continue;
				}
				Kume.Add(A);
			}
			return Kume;
		};

		const TSet<const AActor*> Kapali = Degenler(0.f);
		constexpr int32 Adim = 20;
		float Sinir = 1.f;
		for (int32 k = 1; k <= Adim && Sinir >= 1.f; ++k)
		{
			for (const AActor* A : Degenler(static_cast<float>(k) / Adim))
			{
				if (!Kapali.Contains(A))
				{
					Sinir = static_cast<float>(k - 1) / Adim;
					UE_LOG(LogTemp, Log, TEXT("Mobilya sinir: %s (%.0f,%.0f,%.0f) -> %s, oran %.2f"),
						*P.MeshAdi, P.KapaliKonum.X, P.KapaliKonum.Y, P.KapaliKonum.Z, *A->GetName(), Sinir);
					break;
				}
			}
		}
		if (Sinir >= 1.f)
		{
			continue;
		}
		if (Sinir < 0.35f)
		{
			// Bu kadar az acilirsa ici kullanilamaz: tam acik birak, haritadan duzeltilmesi gerek.
			UE_LOG(LogTemp, Warning, TEXT("Mobilya sinir: %s cok az acilabiliyor (%.2f), sinirlanmadi"), *P.MeshAdi, Sinir);
			continue;
		}
		P.KaymaVektoru *= Sinir;
		P.Aci *= Sinir;
		++Sinirlanan;
	}
	UE_LOG(LogTemp, Log, TEXT("Mobilya: %d parcanin acilmasi sinirlandi"), Sinirlanan);

	// Parca-parca: mesh sinir kutusu 1.5 cm iceri cekilerek denenir (yan yana duran cekmeceler degiyor sayilmasin).
	auto KutuAl = [](const FMobilyaParca& P, float Oran, FMobilyaKutu& K)
	{
		const UStaticMeshComponent* C = P.Bilesen.Get();
		if (!C || !C->GetStaticMesh()) { return false; }
		FVector Konum = P.KapaliKonum;
		FQuat Donus = P.KapaliDonus;
		if (P.Tur == EMobilyaTuru::Cekmece)
		{
			Konum += P.KaymaVektoru * Oran;
		}
		else
		{
			const FQuat R(P.Eksen, P.Aci * Oran);
			Konum = P.Pivot + R.RotateVector(P.KapaliKonum - P.Pivot);
			Donus = R * P.KapaliDonus;
		}
		const FBox Yerel = C->GetStaticMesh()->GetBoundingBox();
		const FVector Olcek = C->GetComponentScale();
		K.Merkez = Konum + Donus.RotateVector(Yerel.GetCenter() * Olcek);
		K.Eksen[0] = Donus.GetAxisX();
		K.Eksen[1] = Donus.GetAxisY();
		K.Eksen[2] = Donus.GetAxisZ();
		K.Yari = (Yerel.GetExtent() * Olcek.GetAbs() - FVector(1.5f)).ComponentMax(FVector(0.1f));
		return true;
	};

	TMultiMap<int32, int32>& Cakisan = GMobilyaCakisan.FindOrAdd(this);
	Cakisan.Reset();
	int32 Cift = 0;
	for (int32 i = 0; i < Parcalar.Num(); ++i)
	{
		for (int32 j = i + 1; j < Parcalar.Num(); ++j)
		{
			const FMobilyaParca& A = Parcalar[i];
			const FMobilyaParca& B = Parcalar[j];
			if (!A.bGecerli || !B.bGecerli || FVector::DistSquared(A.KapaliKonum, B.KapaliKonum) > FMath::Square(220.f))
			{
				continue;
			}
			FMobilyaKutu Ka, Kb;
			if (!KutuAl(A, 0.f, Ka) || !KutuAl(B, 0.f, Kb) || MobilyaKutularKesisir(Ka, Kb))
			{
				continue;
			}
			bool bCakisir = false;
			for (int32 k = 1; k <= 10 && !bCakisir; ++k)
			{
				const float Oran = k / 10.f;
				FMobilyaKutu Yol;
				// Biri tam acikken digerinin acilma yolu (iki sira da).
				bCakisir = (KutuAl(A, Oran, Yol) && KutuAl(B, 1.f, Kb) && MobilyaKutularKesisir(Yol, Kb))
					|| (KutuAl(B, Oran, Yol) && KutuAl(A, 1.f, Ka) && MobilyaKutularKesisir(Yol, Ka));
			}
			if (bCakisir)
			{
				Cakisan.Add(i, j);
				Cakisan.Add(j, i);
				++Cift;
				UE_LOG(LogTemp, Log, TEXT("Mobilya cakisan: %s (%.0f,%.0f,%.0f) <-> %s (%.0f,%.0f,%.0f)"),
					*A.MeshAdi, A.KapaliKonum.X, A.KapaliKonum.Y, A.KapaliKonum.Z, *B.MeshAdi, B.KapaliKonum.X, B.KapaliKonum.Y, B.KapaliKonum.Z);
			}
		}
	}
	UE_LOG(LogTemp, Log, TEXT("Mobilya: %d cakisan parca cifti"), Cift);
}

AActor* AMobilyaYoneticisi::GovdeBul(const FMobilyaParca& P, const TArray<AActor*>& Govdeler) const
{
	const UStaticMeshComponent* C = P.Bilesen.Get();
	const FBox Genis = C->Bounds.GetBox().ExpandBy(6.0);

	// Parçayla en çok çakışan (ortak hacim) uygun gövde.
	AActor* EnIyi = nullptr;
	double EnIyiHacim = 0.0;
	for (AActor* G : Govdeler)
	{
		const UStaticMeshComponent* GC = Cast<AStaticMeshActor>(G)->GetStaticMeshComponent();
		const FBox GK = GC->Bounds.GetBox();
		if (!GK.Intersect(Genis))
		{
			continue;
		}
		const FVector Min = FVector(FMath::Max(GK.Min.X, Genis.Min.X), FMath::Max(GK.Min.Y, Genis.Min.Y), FMath::Max(GK.Min.Z, Genis.Min.Z));
		const FVector Max = FVector(FMath::Min(GK.Max.X, Genis.Max.X), FMath::Min(GK.Max.Y, Genis.Max.Y), FMath::Min(GK.Max.Z, Genis.Max.Z));
		const FVector D = (Max - Min).ComponentMax(FVector::ZeroVector);
		const double Hacim = D.X * D.Y * D.Z;
		if (Hacim > EnIyiHacim)
		{
			EnIyiHacim = Hacim;
			EnIyi = G;
		}
	}
	return EnIyi;
}

namespace
{
	/** Parça-yerel yatay eksen i (0:+X, 1:-X, 2:+Y, 3:-Y) dünya yönü. */
	FVector YerelYatayYon(const UStaticMeshComponent* C, int32 i)
	{
		const FQuat Q = C->GetComponentQuat();
		const FVector A = (i < 2) ? Q.GetAxisX() : Q.GetAxisY();
		FVector H(A.X, A.Y, 0.0);
		H = H.GetSafeNormal();
		return (i % 2 == 0) ? H : -H;
	}
}

void AMobilyaYoneticisi::EksenPuanla(FMobilyaParca& P, const TArray<AActor*>& ParcaAktorleri) const
{
	UStaticMeshComponent* C = P.Bilesen.Get();
	const AActor* G = P.Govde.Get();
	UWorld* W = GetWorld();
	if (!C || !G || !W)
	{
		return;
	}
	const UStaticMeshComponent* GC = Cast<AStaticMeshActor>(G)->GetStaticMeshComponent();
	const FVector GMerkez = GC->Bounds.Origin;
	const FVector GBoy = GC->Bounds.BoxExtent * 2.0;
	const double GHacim = GBoy.X * GBoy.Y * GBoy.Z;
	const FVector PMerkez = OBBMerkez(C);

	FCollisionQueryParams QP(SCENE_QUERY_STAT(MobilyaEksen), false);
	QP.AddIgnoredActor(G);
	QP.AddIgnoredActors(ParcaAktorleri);

	for (int32 i = 0; i < 4; ++i)
	{
		const FVector D = YerelYatayYon(C, i);
		if (D.IsNearlyZero())
		{
			continue;
		}
		const FVector Ek = D.GetAbs();
		const double GYari = Ek.X * GC->Bounds.BoxExtent.X + Ek.Y * GC->Bounds.BoxExtent.Y;
		const double PYari = OBBYariBoy(C, D);
		const double GYuz = FVector::DotProduct(GMerkez, D) + GYari;     // gövde yüzü
		const double PYuz = FVector::DotProduct(PMerkez, D) + PYari;     // parça yüzü
		const double Aralik = GYuz - PYuz;
		const double YuzAlani = GHacim / FMath::Max(1.0, GYari * 2.0);

		// Serbest mesafe: gövdenin o yüzünden dışa doğru.
		const FVector Bas = FVector(GMerkez.X, GMerkez.Y, PMerkez.Z) + D * (GYari + 2.0);
		FHitResult V;
		double Serbest = 300.0;
		if (W->LineTraceSingleByChannel(V, Bas, Bas + D * 300.0, ECC_Visibility, QP))
		{
			Serbest = V.Distance;
		}
		Serbest = FMath::Clamp(Serbest, 30.0, 300.0);

		double Puan = 0.0;
		switch (P.Tur)
		{
		case EMobilyaTuru::Cekmece:
			// Çekmece önü, gövdenin ön yüzüyle hizalıdır (arkası da hizalı olabilir; serbest mesafe ve yüz alanı ayırır).
			// Gövde yüzüne en yakın (en hizalı) yüz öne çıkar: yan yüz birkaç cm içerideyse ön yüzle karışmasın.
			Puan = (Aralik > -15.0 && Aralik < 10.0) ? YuzAlani * Serbest / (1.0 + FMath::Abs(Aralik) / 3.0) : 0.0;
			break;
		case EMobilyaTuru::Kapak:
		{
			// Kapak paneli ince: dışa bakan eksen onun ince ekseni.
			// Eksen KESİN ince eksendir (vitrin gibi gövdeye gömülü kapaklarda hizalı yüz yoktur; yine de eksen değişmez).
			// Hizalı yüz yalnız yönü (iki işaret arasında) belirlemeye yarar; yoksa serbest alan karar verir.
			const FVector Dik = FVector::CrossProduct(FVector::UpVector, D).GetSafeNormal();
			const bool bInce = PYari < OBBYariBoy(C, Dik) * 0.5;
			Puan = bInce ? (((Aralik > -15.0 && Aralik < 10.0) ? YuzAlani * Serbest : 0.0) + Serbest) : 0.0;
			break;
		}
		default:
		{
			// Kapağı: uzun kenara dik (kısa yatay eksen) yönde; serbest taraf tercih edilir.
			const FVector Dik = FVector::CrossProduct(FVector::UpVector, D).GetSafeNormal();
			const bool bKisa = PYari <= OBBYariBoy(C, Dik) + 1.0;
			Puan = bKisa ? Serbest : 0.0;
			break;
		}
		}
		P.EksenPuani[i] = static_cast<float>(Puan);
	}

	// Hiç hizalı yüz bulunamadıysa (örn. çekmece gövdeye gömülü): hizayı yok sayıp serbest alana göre puanla.
	if (P.EksenPuani[0] + P.EksenPuani[1] + P.EksenPuani[2] + P.EksenPuani[3] <= KINDA_SMALL_NUMBER)
	{
		for (int32 i = 0; i < 4; ++i)
		{
			const FVector D = YerelYatayYon(C, i);
			const FVector Ek = D.GetAbs();
			const double GYari = Ek.X * GC->Bounds.BoxExtent.X + Ek.Y * GC->Bounds.BoxExtent.Y;
			const FVector Bas = FVector(GMerkez.X, GMerkez.Y, PMerkez.Z) + D * (GYari + 2.0);
			FHitResult V;
			double Serbest = 300.0;
			if (W->LineTraceSingleByChannel(V, Bas, Bas + D * 300.0, ECC_Visibility, QP))
			{
				Serbest = V.Distance;
			}
			P.EksenPuani[i] = static_cast<float>(FMath::Clamp(Serbest, 30.0, 300.0));
		}
	}
}

bool AMobilyaYoneticisi::GeometriKur(FMobilyaParca& P)
{
	UStaticMeshComponent* C = P.Bilesen.Get();
	const AActor* G = P.Govde.Get();
	if (!C || !C->GetStaticMesh() || !G)
	{
		return false;
	}
	const FBox Kutu = C->Bounds.GetBox();
	const FVector Merkez = OBBMerkez(C);
	const FVector GovdeMerkez = Cast<AStaticMeshActor>(G)->GetStaticMeshComponent()->Bounds.Origin;

	// Dışa (öne) bakan yön: aynı mesh'in örneklerinin oyuyla seçilen yerel eksen.
	FVector O = FVector::ForwardVector;
	if (P.OyEksen >= 0)
	{
		O = YerelYatayYon(C, P.OyEksen);
	}
	// 18.12: duvar anahtar kapsülü kapağı: serbest alan sezgisi güvenilmez (gövde duvara yaslı, ışın duvarın arkasına düşüp "serbest" sayılıyordu
	// ve kapak menteşesi bazen koridor tarafına çıkıyordu). Kapağın mesh'inde menteşe yerel orijinde, kilit dili yerel +Y'de: ön = yerel +Y.
	if (P.MeshAdi.ToLower().Contains(TEXT("kapsul")))
	{
		O = YerelYatayYon(C, 2);
	}
	if (O.IsNearlyZero())
	{
		return false;
	}

	// Çekmece yön denetimi (25.11, salon çekmeceleri arkaya açılıyordu): aynı mesh'in örneklerinin ortak oyu bazı örneklerde
	// ters çıkabiliyor. Çekmecenin merkezinden iki yöne (gövde ve çekmece yok sayılarak) ışın at; arka taraf (duvar) kısa,
	// öbür taraf belirgin şekilde daha serbestse yön ters çevrilir.
	if (P.Tur == EMobilyaTuru::Cekmece)
	{
		if (UWorld* Dunya = GetWorld())
		{
			FCollisionQueryParams Q(SCENE_QUERY_STAT(MobilyaCekmeceYon), false);
			Q.AddIgnoredActor(G);
			if (AActor* PA = P.Aktor.Get()) { Q.AddIgnoredActor(PA); }
			auto Serbest = [&](const FVector& D)
			{
				FHitResult V;
				return Dunya->LineTraceSingleByChannel(V, Merkez, Merkez + D * 250.0, ECC_Visibility, Q) ? static_cast<double>(V.Distance) : 250.0;
			};
			const double On = Serbest(O);
			const double Arka = Serbest(-O);
			if (Arka > On + 30.0)
			{
				O = -O;
				UE_LOG(LogTemp, Log, TEXT("Mobilya: cekmece yonu ters cevrildi (%s) on=%.0f arka=%.0f"), *G->GetName(), On, Arka);
			}
		}
	}

	// Yatak odası tuvalet masası çekmeceleri (dressing_drawer): masa batı duvara dayalı, ön yüzü odaya (+X) bakar. Işın sezgisi masa
	// parçalarına çarpıp yönü yanlış çevirdiği için bu mesh için yön sabit (25.11, kullanıcı: "çekmece arkaya açıldı").
	if (P.MeshAdi.ToLower().Contains(TEXT("dressing_drawer")))
	{
		O = FVector::ForwardVector;
	}

	P.KapaliKonum = C->GetComponentLocation();
	P.KapaliDonus = C->GetComponentQuat();
	P.DunyaKutusu = Kutu;

	const float YariO = OBBYariBoy(C, O);

	if (P.Tur == EMobilyaTuru::Cekmece)
	{
		float Mesafe = FMath::Clamp(YariO * 2.f * 0.7f, 18.f, 50.f);
		if (P.MeshAdi.Contains(TEXT("metal_office_desk")))
		{
			Mesafe *= 2.f / 3.f;   // 17.11: guvenlik odasi cekmeceleri cok one geliyordu; 3'te 2'si
		}
		P.KaymaVektoru = O * Mesafe;
		return true;
	}

	if (P.Tur == EMobilyaTuru::Kapak)
	{
		const FVector Yan = FVector::CrossProduct(FVector::UpVector, O).GetSafeNormal();
		const float YariGenislik = OBBYariBoy(C, Yan);
		// Menteşe: gövdenin yanal ucuna yakın (dış) kenar. Merkezdeyse (tek kapı) iki kenar da ucundadır: fark etmez.
		const double Isaret = FVector::DotProduct(Merkez - GovdeMerkez, Yan) >= 0.0 ? 1.0 : -1.0;
		const FVector Mentese = Merkez + Yan * (Isaret * YariGenislik);
		const FVector Serbest = -Yan * (Isaret * YariGenislik * 2.0);   // menteşeden serbest kenara
		const float Aci = FMath::DegreesToRadians(KapakAcisiDerece);
		const FVector Pozitif = FQuat(FVector::UpVector, Aci).RotateVector(Serbest);
		const FVector Negatif = FQuat(FVector::UpVector, -Aci).RotateVector(Serbest);
		P.Pivot = Mentese;
		P.Eksen = FVector::UpVector;
		P.Aci = (FVector::DotProduct(Pozitif, O) >= FVector::DotProduct(Negatif, O)) ? Aci : -Aci;
		return true;
	}

	// Kapağı: arka kenarın alt çizgisinden yukarı kalkar (kapak gövdenin üstünde oturur, menteşe tam altında).
	{
		const double YariZ = OBBYariBoy(C, FVector::UpVector);
		const FVector Arka = Merkez - O * YariO;
		const FVector Eksen = FVector::CrossProduct(FVector::UpVector, O).GetSafeNormal();
		const float Aci = FMath::DegreesToRadians(KapagiAcisiDerece);
		const FVector On = O * (YariO * 2.0);
		const FVector Pozitif = FQuat(Eksen, Aci).RotateVector(On);
		P.Pivot = FVector(Arka.X, Arka.Y, Merkez.Z - YariZ);
		P.Eksen = Eksen;
		P.Aci = (Pozitif.Z >= 0.0) ? Aci : -Aci;
		// 23.12: duvar kapsülünün arkası duvara yaslı. Menteşe alt kenarda ve açı 105° iken kapak duvara giriyordu:
		// menteşe üst-arka kenara (mesh 0.6 cm geri taşıyor, o kadar öne) alınır, açı 88°'de durur.
		if (P.MeshAdi.ToLower().Contains(TEXT("kapsul")))
		{
			P.Pivot = FVector(Arka.X, Arka.Y, Merkez.Z + YariZ) + O * 0.6;
			P.Aci = FMath::Sign(P.Aci) * FMath::DegreesToRadians(88.f);
		}
		return true;
	}
}

void AMobilyaYoneticisi::Konumla(FMobilyaParca& P) const
{
	UStaticMeshComponent* C = P.Bilesen.Get();
	if (!C)
	{
		return;
	}
	const float E = MobilyaYumusat(P.Oran);
	if (P.Tur == EMobilyaTuru::Cekmece)
	{
		C->SetWorldLocationAndRotation(P.KapaliKonum + P.KaymaVektoru * E, P.KapaliDonus, false, nullptr, ETeleportType::TeleportPhysics);
		return;
	}
	const FQuat R(P.Eksen, P.Aci * E);
	C->SetWorldLocationAndRotation(P.Pivot + R.RotateVector(P.KapaliKonum - P.Pivot), R * P.KapaliDonus, false, nullptr, ETeleportType::TeleportPhysics);
}

// Türe göre ses: çekmece (ahşap sürtünme+tok vuruş), dolap kapağı (menteşe gıcırtısı+mandal), sandık kapağı (ağır gıcırtı), metal (mandal/tınlama).
USoundBase* AMobilyaYoneticisi::TurSesi(const FMobilyaParca& P, bool bAcilma) const
{
	const FString Ad = P.MeshAdi.ToLower();
	const bool bMetal = Ad.Contains(TEXT("metal")) || Ad.Contains(TEXT("locker")) || Ad.Contains(TEXT("steel")) || Ad.Contains(TEXT("iron")) || Ad.Contains(TEXT("safe"));
	const TCHAR* Aile = bMetal ? TEXT("Metal") : (P.Tur == EMobilyaTuru::Cekmece ? TEXT("Cekmece") : (P.Tur == EMobilyaTuru::Kapagi ? TEXT("Kapak") : TEXT("Dolap")));
	const FString Yol = FString::Printf(TEXT("/Game/Audio/Mobilya/Mob_%s_%s_%d"), Aile, bAcilma ? TEXT("Ac") : TEXT("Kapat"), FMath::RandRange(1, 2));
	return LoadObject<USoundBase>(nullptr, *Yol);
}

void AMobilyaYoneticisi::DurumuUygula(bool bAnimasyonlu)
{
	for (int32 i = 0; i < Parcalar.Num(); ++i)
	{
		FMobilyaParca& P = Parcalar[i];
		const bool bAcik = Durum.IsValidIndex(i) && Durum[i] != 0;
		if (P.bHedefAcik != bAcik)
		{
			P.bHedefAcik = bAcik;
			if (!bAnimasyonlu)
			{
				P.Oran = bAcik ? 1.f : 0.f;
				Konumla(P);
			}
			else if (P.bGecerli && P.Bilesen.IsValid())
			{
				USoundBase* Secilen = TurSesi(P, bAcik);
				// 07.12: cok gurultulu cekmece sesi: ayni anda birkac parca (guvenlik odasi) acilinca ust uste biniyordu -> 0.35 sn'de en fazla bir ses, siddet 0.9 -> 0.4.
				static double SonMobilyaSesi = -10.0;
				const double Simdi = FPlatformTime::Seconds();
				if (Simdi - SonMobilyaSesi < 0.35)
				{
					continue;
				}
				if (USoundBase* Ses = Secilen ? Secilen : (bAcik ? AcmaSesi : KapamaSesi).LoadSynchronous())
				{
					SonMobilyaSesi = Simdi;
					UGameplayStatics::PlaySoundAtLocation(this, Ses, P.Bilesen->GetComponentLocation(), FRotator::ZeroRotator, 0.4f, FMath::FRandRange(0.94f, 1.06f));
				}
			}
		}
	}
}

void AMobilyaYoneticisi::OnRep_Durum()
{
	DurumuUygula(true);
}

// Görev bağlı kilitli çekmeceler (25.11): yatak odası tuvalet masası çekmeceleri `yatak.tamam` bayrağı gelene kadar kilitli
// (içlerinde levye ve ödüller var). Yeni kilit eklemek için buraya mesh adı parçası → bayrak ekle.
FName AMobilyaYoneticisi::KilitBayragiOku(const FMobilyaParca& P)
{
	// 07.12: kullanici istegi, gorev bagli kilitler kaldirildi (yatak odasi cekmeceleri artik serbest).
	(void)P;
	return NAME_None;
}

// 15.12 test: 1 = tüm kilitli çekmece/dolap/mobilya parçaları açık (görev bayrağı gerekmez). Kapılar için mahzen.OdaTestModu (editörde varsayılan açık).
static TAutoConsoleVariable<int32> CVarMobilyaKilitleriAcik(TEXT("mahzen.KilitlerAcik"), 0,
	TEXT("1: tum kilitli mobilya parcalari acilabilir (test). 0: normal gorev kilitleri."));

bool AMobilyaYoneticisi::KilitliMi(int32 Indeks) const
{
	if (!Parcalar.IsValidIndex(Indeks)) { return false; }
	if (CVarMobilyaKilitleriAcik.GetValueOnGameThread() != 0) { return false; }
	const FName Bayrak = KilitBayragiOku(Parcalar[Indeks]);
	if (Bayrak.IsNone()) { return false; }
	const AGorevYoneticisi* G = AGorevYoneticisi::Bul(this);
	return !(G && G->BayrakVar(Bayrak));
}

void AMobilyaYoneticisi::Degistir(int32 Indeks)
{
	if (!HasAuthority() || !Parcalar.IsValidIndex(Indeks) || !Parcalar[Indeks].bGecerli)
	{
		return;
	}
	if (KilitliMi(Indeks) && !(Durum.IsValidIndex(Indeks) && Durum[Indeks]))
	{
		return;   // kilitli (kapalı çekmece açılamaz)
	}
	if (!Durum.IsValidIndex(Indeks))
	{
		Durum.SetNumZeroed(Parcalar.Num());
	}
	Durum[Indeks] = Durum[Indeks] ? 0 : 1;
	if (Durum[Indeks])
	{
		if (const TMultiMap<int32, int32>* Cakisan = GMobilyaCakisan.Find(this))
		{
			TArray<int32> Digerleri;
			Cakisan->MultiFind(Indeks, Digerleri);
			for (const int32 j : Digerleri)
			{
				if (Durum.IsValidIndex(j)) { Durum[j] = 0; }
			}
		}
	}
	DurumuUygula(true);  // sunucu/dinleyici makinesi de aynı kareden hareketlensin

	// Sürpriz (yatak odası): kilitli tuvalet masası çekmecesi açılınca bazen örümcek fırlar (tek sefer; her istemci kendi örümceğini üretir).
	if (Durum[Indeks] == 1 && KilitBayragiOku(Parcalar[Indeks]) == FName(TEXT("yatak.tamam")))
	{
		if (AGorevYoneticisi* G = AGorevYoneticisi::Bul(this))
		{
			if (G->BayrakVar(TEXT("surpriz.yatak")) && !G->BayrakVar(TEXT("olay.orumcek")) && FMath::FRand() < 0.6f)
			{
				G->BayrakVer(TEXT("olay.orumcek"));
			}
		}
	}
}

void AMobilyaYoneticisi::BolgedekiKapaklariAc(const FBox& Kutu)
{
	if (!HasAuthority()) { return; }
	if (Durum.Num() != Parcalar.Num()) { Durum.SetNumZeroed(Parcalar.Num()); }
	bool bDegisti = false;
	for (int32 i = 0; i < Parcalar.Num(); ++i)
	{
		const FMobilyaParca& P = Parcalar[i];
		if (P.bGecerli && P.Tur == EMobilyaTuru::Kapak && Kutu.IsInside(P.KapaliKonum) && !Durum[i] && !KilitliMi(i))
		{
			Durum[i] = 1;
			bDegisti = true;
		}
	}
	if (bDegisti) { DurumuUygula(true); }
}

void AMobilyaYoneticisi::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float Hiz = 1.f / FMath::Max(0.1f, AcilmaSuresiSn);
	for (FMobilyaParca& P : Parcalar)
	{
		if (!P.bGecerli)
		{
			continue;
		}
		const float Hedef = P.bHedefAcik ? 1.f : 0.f;
		if (!FMath::IsNearlyEqual(P.Oran, Hedef))
		{
			P.Oran = FMath::FInterpConstantTo(P.Oran, Hedef, DeltaSeconds, Hiz);
			Konumla(P);
		}
	}

	IpucuBirikim += DeltaSeconds;
	IpucuCiz(DeltaSeconds);   // çerçeve her karede hedefin ekran izdüşümüne oturur
	if (IpucuBirikim >= 0.06f)
	{
		IpucuBirikim = 0.f;
		IpucuGuncelle();
	}
}

int32 AMobilyaYoneticisi::NisanAlinan(const APawn* Pawn) const
{
	const APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (!PC || !PC->IsLocalController() || !GetWorld())
	{
		return -1;
	}
	FVector Goz;
	FRotator Bakis;
	PC->GetPlayerViewPoint(Goz, Bakis);
	return NisanIndeksi(Goz, Bakis.Vector(), const_cast<APawn*>(Pawn));
}

int32 AMobilyaYoneticisi::NisanIndeksi(FVector Goz, FVector Yon, APawn* YoksayPawn) const
{
	UWorld* W = GetWorld();
	if (!W)
	{
		return -1;
	}
	Yon = Yon.GetSafeNormal();
	const FVector Son = Goz + Yon * EtkilesimMenzili;

	int32 EnIyi = -1;
	float EnIyiZaman = TNumericLimits<float>::Max();
	FVector EnIyiNokta = FVector::ZeroVector;
	// Lazer: parçanın GERÇEK geometrisine ince ışın (kutu/yuvarlak tahmini yok); daha yakın gerçek vuruş varsa true.
	auto LazerVurdu = [](const FMobilyaParca& Parca, const FVector& A, const FVector& B, float Sinir, float& OutZaman, FVector& OutNokta) -> bool
	{
		FHitResult H;
		FCollisionQueryParams PQ(SCENE_QUERY_STAT(MobilyaLazer), true);
		const UBodySetup* BS = Parca.Bilesen->GetBodySetup();
		if ((!BS || BS->AggGeom.GetElementCount() == 0) && Parca.Bilesen->GetStaticMesh())
		{
			// Çarpışma verisi olmayan eski varlık: ışın parçanın yerel kutusuna (nesne yönlü, tam oturan) çarpıyor mu.
			const FTransform T = Parca.Bilesen->GetComponentTransform();
			const FVector LA = T.InverseTransformPosition(A), LB = T.InverseTransformPosition(B);
			const FBox YerelKutu = Parca.Bilesen->GetStaticMesh()->GetBoundingBox();
			FVector Nok, Nor;
			float Zam = 0.f;
			if (FMath::LineExtentBoxIntersection(YerelKutu, LA, LB, FVector::ZeroVector, Nok, Nor, Zam) && Zam < Sinir)
			{
				OutZaman = Zam;
				OutNokta = T.TransformPosition(Nok);
				return true;
			}
			return false;
		}
		if (Parca.Bilesen->LineTraceComponent(H, A, B, PQ) && H.Time < Sinir)
		{
			OutZaman = H.Time;
			OutNokta = H.ImpactPoint;
			return true;
		}
		return false;
	};
	for (int32 i = 0; i < Parcalar.Num(); ++i)
	{
		const FMobilyaParca& P = Parcalar[i];
		if (!P.bGecerli || !P.Bilesen.IsValid())
		{
			continue;
		}
		const FBox Kutu = P.Bilesen->Bounds.GetBox().ExpandBy(3.0);
		FVector Nokta, Normal;
		float Zaman = 0.f;
		if (FMath::LineExtentBoxIntersection(Kutu, Goz, Son, FVector::ZeroVector, Nokta, Normal, Zaman) && Zaman < EnIyiZaman && LazerVurdu(P, Goz, Son, EnIyiZaman, Zaman, Nokta))
		{
			EnIyiZaman = Zaman;
			EnIyi = i;
			EnIyiNokta = Nokta;
		}
	}
	if (EnIyi < 0)
	{
		// 17.12: nişan toleransı. Tam geometriye tek ince ışın alt çekmeceleri zor yakalıyordu; ışına 9 cm içindeki en yakın parça seçilir.
		float EnIyiSkor = TNumericLimits<float>::Max();
		for (int32 i = 0; i < Parcalar.Num(); ++i)
		{
			const FMobilyaParca& P = Parcalar[i];
			if (!P.bGecerli || !P.Bilesen.IsValid()) { continue; }
			const FBox PKutu = P.Bilesen->Bounds.GetBox();
			const float T = FMath::Clamp(static_cast<float>(FVector::DotProduct(PKutu.GetCenter() - Goz, Yon)), 0.f, static_cast<float>(EtkilesimMenzili));
			const FVector Q = Goz + Yon * T;
			const FVector Yakin = PKutu.GetClosestPointTo(Q);
			const float D = static_cast<float>(FVector::Dist(Q, Yakin));
			const float Skor = D + T * 0.02f;
			if (D < 9.f && Skor < EnIyiSkor) { EnIyiSkor = Skor; EnIyi = i; EnIyiNokta = Yakin; }
		}
	}
	if (EnIyi < 0)
	{
		return -1;
	}

	// Görüş: arada duvar/başka nesne olmasın (parçanın kendisi ve çevresindeki mobilya gövdesi sayılmaz).
	FCollisionQueryParams QP(SCENE_QUERY_STAT(MobilyaNisan), false, YoksayPawn);
	if (AActor* A = Parcalar[EnIyi].Aktor.Get())
	{
		QP.AddIgnoredActor(A);
	}
	FHitResult Vurus;
	if (W->LineTraceSingleByChannel(Vurus, Goz, EnIyiNokta, ECC_Visibility, QP))
	{
		const FBox ParcaKutu = Parcalar[EnIyi].Bilesen->Bounds.GetBox().ExpandBy(45.0);
		if (!ParcaKutu.IsInside(Vurus.ImpactPoint))
		{
			return -1;   // arada uzak bir engel var
		}
	}
	return EnIyi;
}

void AMobilyaYoneticisi::ElAnimasyonuBaslat(APawn* Pawn, int32 Indeks) const
{
	if (!Parcalar.IsValidIndex(Indeks))
	{
		return;
	}
	const FMobilyaParca& P = Parcalar[Indeks];
	UStaticMeshComponent* B = P.Bilesen.Get();
	if (!B)
	{
		return;
	}
	// Kapalıysa tam kapalı konumdaki kutuya (kulp), açıksa şimdiki konumdaki kutuya uzan.
	UElBileseni::ElUzat(Pawn, B->Bounds.GetBox(), EElPozu::Tut, AcilmaSuresiSn + 0.3f, B);
}

bool AMobilyaYoneticisi::YerelTusla(APawn* Pawn)
{
	AMobilyaYoneticisi* M = Bul(Pawn);
	if (!M || !Pawn)
	{
		return false;
	}
	const int32 Idx = M->NisanAlinan(Pawn);
	if (Idx < 0)
	{
		return false;
	}
	if (M->KilitliMi(Idx))
	{
		if (AGorevYoneticisi* G = AGorevYoneticisi::Bul(Pawn))
		{
			G->YerelMesaj(TEXT("Çekmece kilitli. Önce odadaki görevi tamamla."), false);
		}
		return true;
	}
	M->ElAnimasyonuBaslat(Pawn, Idx);
	if (UEtkilesimSunucu* ES = Pawn->FindComponentByClass<UEtkilesimSunucu>())
	{
		ES->MobilyaDegistir(Idx);
	}
	else if (M->HasAuthority())
	{
		M->Degistir(Idx);
	}
	return true;
}

// --- ipucu ---------------------------------------------------------------------

namespace
{
	FString MobilyaIsmi(const FMobilyaParca& P)
	{
		const FString A = P.MeshAdi.ToLower();
		if (P.Tur == EMobilyaTuru::Cekmece)
		{
			return TEXT("Çekmece");
		}
		if (P.Tur == EMobilyaTuru::Kapak)
		{
			return TEXT("Dolap kapağı");
		}
		if (A.Contains(TEXT("suitcase")))
		{
			return TEXT("Bavul");
		}
		if (A.Contains(TEXT("crate")) || A.Contains(TEXT("chest")) || A.Contains(TEXT("military")))
		{
			return TEXT("Sandık");
		}
		return TEXT("Kapak");
	}
}

bool AMobilyaYoneticisi::YerelEtkilesimHedefiVar(APawn* Pawn)
{
	if (!Pawn)
	{
		return false;
	}
	if (const AMobilyaYoneticisi* M = Bul(Pawn))
	{
		if (M->NisanAlinan(Pawn) >= 0)
		{
			return true;
		}
	}
	APlayerController* PC = Cast<APlayerController>(Pawn->GetController());
	if (PC && EtkilesimIpucuYardim::KapAnahtariBul(PC, Pawn, 250.f))
	{
		return true;
	}
	AActor* H = nullptr;
	FString Eylem, Tus;
	bool bGorunur = true;
	return PC && EtkilesimIpucuYardim::BPHedefOku(Pawn, H, Eylem, Tus, bGorunur) && H
		&& EtkilesimIpucuYardim::HedefErisilebilir(PC, Pawn, H, 250.f);
}

void AMobilyaYoneticisi::IpucuGuncelle()
{
	UWorld* W = GetWorld();
	if (!W || W->GetNetMode() == NM_DedicatedServer || !GEngine || !GEngine->GameViewport)
	{
		return;
	}
	IpucuMod = 0;
	SonIpucuIndeksi = -1;
	IpucuBPAktor.Reset();
	APlayerController* PC = UGameplayStatics::GetPlayerController(W, 0);
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (Pawn && !GKarIpucuVar && UOyunDurumu::Mod() == EOyunModu::Oynanis)
	{
		// 1) Mobilya: kamera ortasından ince lazer, parçanın gerçek geometrisine çarparsa o parça.
		// 0) Acik cekmece/dolap icindeki anahtar: mobilya parcasindan ve BP hedefinden once (BP onu secemiyor).
		AActor* KapAnahtari = EtkilesimIpucuYardim::KapAnahtariBul(PC, Pawn, EtkilesimMenzili);
		const int32 Idx = KapAnahtari ? -1 : NisanAlinan(Pawn);
		if (KapAnahtari)
		{
			IpucuMod = 2;
			IpucuBPAktor = KapAnahtari;
			IpucuIsim = FString();   // 07.12: "Anahtar" yazisi gereksiz (yalniz eylem + tus)
			IpucuEylem = TEXT("Al");
			IpucuTus = UMahzenAyar::TusHarfi(TEXT("Etkilesim"));
		}
		else if (Idx >= 0)
		{
			IpucuMod = 1;
			SonIpucuIndeksi = Idx;
			IpucuIsim = MobilyaIsmi(Parcalar[Idx]);
			IpucuTus = UMahzenAyar::TusHarfi(TEXT("NotKapi"));
		}
		else
		{
			// 2) Eski Blueprint hedefi (kapı, anahtar, kasa...): yalnız lazerin değdiği eşyaysa gösterilir.
			AActor* H = nullptr;
			FString Eylem, Tus;
			bool bGorunur = true;
			if (EtkilesimIpucuYardim::BPHedefOku(Pawn, H, Eylem, Tus, bGorunur) && bGorunur && !Eylem.IsEmpty()
				&& EtkilesimIpucuYardim::HedefErisilebilir(PC, Pawn, H, EtkilesimMenzili))
			{
				FString Isim;
				int32 Iki = INDEX_NONE;
				if (Eylem.FindChar(TEXT(':'), Iki))
				{
					Isim = Eylem.Mid(Iki + 1).TrimStartAndEnd();
					Eylem = Eylem.Left(Iki).TrimStartAndEnd();
				}
				if (Tus.IsEmpty())
				{
					Tus = UMahzenAyar::TusHarfi(TEXT("NotKapi"));
				}
				IpucuMod = 2;
				IpucuBPAktor = H;
				Isim.TrimStartAndEndInline();
					if (Isim.StartsWith(TEXT("b "))) { Isim.RightChopInline(2); }   // BP etiketi "b mutfak anahtari" -> "Mutfak anahtari"
					if (Isim.Len() > 0) { Isim[0] = FChar::ToUpper(Isim[0]); }
					if (Isim.Contains(TEXT("anahtar"), ESearchCase::IgnoreCase)) { Isim.Reset(); }   // 07.12: anahtar adi yazilmaz
					// 08.12: kapının görünen adı BP'deki "OdaAdi"ndan geliyordu ve 12 kapıda yanlıştı ("Giriş" diye oda yok,
					// güvenlik odası kapıları "Giriş/Koridor"). Gerçek oda, kapının gerektirdiği anahtardan okunur.
					if (H && H->GetClass()->GetName().StartsWith(TEXT("bp_kap"), ESearchCase::IgnoreCase))
					{
						if (const FStrProperty* GP = FindFProperty<FStrProperty>(H->GetClass(), TEXT("gerekenanahtar")))
						{
							FString G = GP->GetPropertyValue_InContainer(H).ToLower();
							if (G.Len() > 7 && FChar::IsDigit(G[0]) && G.Mid(1, 6) == TEXT(". kat ")) { G.RightChopInline(7); }
							G.ReplaceInline(TEXT(" anahtarı"), TEXT(""));
							G.TrimStartAndEndInline();
							if (!G.IsEmpty())
							{
								// Türkçe baş harf büyütme (i -> İ, ı -> I) her sözcük için
								TArray<FString> Sozcukler;
								G.ParseIntoArray(Sozcukler, TEXT(" "), true);
								FString Sonuc;
								for (FString& S : Sozcukler)
								{
									const TCHAR C0 = S[0];
									const TCHAR Buyuk = C0 == TEXT('i') ? TEXT('İ') : C0 == TEXT('ı') ? TEXT('I') : C0 == TEXT('ç') ? TEXT('Ç')
										: C0 == TEXT('ö') ? TEXT('Ö') : C0 == TEXT('ü') ? TEXT('Ü') : C0 == TEXT('ş') ? TEXT('Ş') : C0 == TEXT('ğ') ? TEXT('Ğ') : FChar::ToUpper(C0);
									S[0] = Buyuk;
									Sonuc += (Sonuc.IsEmpty() ? TEXT("") : TEXT(" ")) + S;
								}
								Isim = Sonuc;
							}
						}
					}
					IpucuIsim = Isim;
				IpucuEylem = Eylem;
				IpucuTus = Tus;
			}
		}
	}
	if (IpucuMod != 0 && !IpucuWidget.IsValid())
	{
		IpucuWidget = SNew(SEtkilesimIpucu);
		GEngine->GameViewport->AddViewportWidgetContent(IpucuWidget.ToSharedRef(), 70);
	}
}

/** Her karede: çerçeveyi hedefin güncel ekran izdüşümüne oturtur; hedef kaybolunca yumuşakça söner. */
void AMobilyaYoneticisi::IpucuCiz(float DeltaSn)
{
	if (!IpucuWidget.IsValid())
	{
		return;
	}
	UWorld* W = GetWorld();
	APlayerController* PC = W ? UGameplayStatics::GetPlayerController(W, 0) : nullptr;
	FBox2D Kutu(ForceInit);
	FString Eylem = IpucuEylem;
	bool bKutu = false;
	if (PC && IpucuMod == 1 && Parcalar.IsValidIndex(SonIpucuIndeksi) && Parcalar[SonIpucuIndeksi].Bilesen.IsValid())
	{
		const FMobilyaParca& P = Parcalar[SonIpucuIndeksi];
		Eylem = KilitliMi(SonIpucuIndeksi) ? TEXT("Kilitli") : (P.bHedefAcik ? TEXT("Kapat") : TEXT("Aç"));
		bKutu = EtkilesimIpucuYardim::BilesenKutusu(PC, P.Bilesen.Get(), Kutu);
	}
	else if (PC && IpucuMod == 2 && IpucuBPAktor.IsValid())
	{
		bKutu = EtkilesimIpucuYardim::AktorKutusu(PC, IpucuBPAktor.Get(), Kutu);
	}
	int32 VX = 0, VY = 0;
	if (PC)
	{
		PC->GetViewportSize(VX, VY);
	}
	float MobMesafe = 0.f;
	if (PC && PC->GetPawn() && IpucuMod == 1 && Parcalar.IsValidIndex(SonIpucuIndeksi) && Parcalar[SonIpucuIndeksi].Bilesen.IsValid())
	{
		MobMesafe = static_cast<float>(FVector::Dist(PC->GetPawn()->GetActorLocation(), Parcalar[SonIpucuIndeksi].Bilesen->GetComponentLocation()));
	}
	else if (PC && PC->GetPawn() && IpucuMod == 2 && IpucuBPAktor.IsValid())
	{
		MobMesafe = static_cast<float>(FVector::Dist(PC->GetPawn()->GetActorLocation(), IpucuBPAktor->GetActorLocation()));
	}
	IpucuWidget->Ayarla(IpucuMod != 0, bKutu, Kutu, FVector2D(VX, VY), IpucuIsim, Eylem, IpucuTus, DeltaSn, MobMesafe);
	if (IpucuMod == 0 && IpucuWidget->Sonmus())
	{
		IpucuGizle();
	}
}

void AMobilyaYoneticisi::IpucuGizle()
{
	IpucuMod = 0;
	if (IpucuWidget.IsValid())
	{
		if (GEngine && GEngine->GameViewport)
		{
			GEngine->GameViewport->RemoveViewportWidgetContent(IpucuWidget.ToSharedRef());
		}
		IpucuWidget.Reset();
	}
}


