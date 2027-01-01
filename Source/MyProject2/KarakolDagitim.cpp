// Karakol dağıtımı: tek tohumdan bütün eşya yerleri. Sıra sabit kalmalı (co-op'ta her makine kendisi hesaplar).
#include "KarakolDava.h"
#include "KasetIzleyici.h"

#include "Engine/TargetPoint.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Engine/HitResult.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"

namespace
{
	struct FOdaKaydi { const TCHAR* Ad; float X0, X1, Y0, Y1, Z; };
	const FOdaKaydi GOda[FKarDagitim::ODA] = {
		{ TEXT("Bekleme"), 200, 800, 0, 800, 648 }, { TEXT("Giriş"), 800, 1900, 0, 800, 648 }, { TEXT("Müracaat"), 1900, 2700, 0, 800, 648 }, { TEXT("Memur odası"), 2700, 3760, 0, 800, 648 },
		{ TEXT("Çay ocağı"), 3760, 4360, 0, 1240, 648 }, { TEXT("Gözlem"), 1200, 1540, 1140, 1600, 648 }, { TEXT("Sorgu odası"), 1540, 2110, 1140, 1600, 648 }, { TEXT("Kamera odası"), 2450, 3020, 800, 1640, 648 },
		{ TEXT("Silah odası"), 3020, 3760, 800, 1640, 648 }, { TEXT("Temizlik"), 1200, 1700, 1940, 2380, 648 }, { TEXT("Soyunma"), 2040, 2720, 1980, 2530, 648 }, { TEXT("Kanıt deposu"), 2720, 3220, 1980, 2530, 648 },
		{ TEXT("Tuvalet"), 260, 860, 2120, 2720, 648 }, { TEXT("Nezarethane"), 540, 1700, 2720, 3470, 648 }, { TEXT("Garaj"), 3560, 4360, 1980, 3120, 648 }, { TEXT("Kazan dairesi"), 860, 1860, 390, 1240, 356 },
		{ TEXT("Jeneratör"), 1860, 2900, 390, 1240, 356 }, { TEXT("Depo"), 2900, 3760, 390, 1240, 356 }, { TEXT("Eski hücreler"), 640, 1640, 1840, 2740, 356 }, { TEXT("Arşiv"), 1640, 2440, 2580, 3480, 356 },
		{ TEXT("Kapatılan dosya"), 2440, 3040, 2580, 3480, 356 } };
	enum { O_GIRIS = 1, O_MEMUR = 3, O_GOZLEM = 5, O_KAMERA = 7, O_GARAJ = 14 };
	bool HepAcik(int32 i) { return i == O_GIRIS || i == O_MEMUR || i == O_GOZLEM || i == O_KAMERA; }

	/** Kaydın gösterdiği yer ne kadar büyük/iri eşya ister: dar raf küçük eşya, karanlık ve uzak zemin iri eşya. */
	int32 Irilik(const FString& Oda)
	{
		const TCHAR* const S[] = { TEXT("Kanıt deposu"), TEXT("Temizlik"), TEXT("Sorgu odası"), TEXT("Bekleme"), TEXT("Soyunma"), TEXT("Kazan dairesi"), TEXT("Eski hücreler"), TEXT("Nezarethane") };
		for (int32 i = 0; i < UE_ARRAY_COUNT(S); ++i) { if (Oda == S[i]) { return i; } }
		return 4;
	}
}

/** Mahzen kuralı (01.01.2027): eşya önce çekmeceye, sonra masa/raf üstüne; yere hiç konmaz. Yer: çekmece kapalıyken iç tabanının ortası. */
struct FKarCekmece { TWeakObjectPtr<UStaticMeshComponent> B; FVector Yerel = FVector::ZeroVector, Yer = FVector::ZeroVector; int32 Oda = -1; };

/** Bir kere bulunur (çekmeceler kapalıyken). Sıra aktör adından gelir ki her makinede aynı çıksın. */
const TArray<FKarCekmece>& KarCekmeceler(const UWorld* W)
{
	static TMap<TWeakObjectPtr<const UWorld>, TArray<FKarCekmece>> Hepsi;
	for (auto It = Hepsi.CreateIterator(); It; ++It) { if (!It.Key().IsValid()) { It.RemoveCurrent(); } }
	if (const TArray<FKarCekmece>* V = Hepsi.Find(W)) { return *V; }
	TArray<AStaticMeshActor*> A;
	for (TActorIterator<AStaticMeshActor> It(W); It; ++It)
	{
		const UStaticMesh* M = It->GetStaticMeshComponent() ? It->GetStaticMeshComponent()->GetStaticMesh() : nullptr; if (!M) { continue; }
		const FString S = M->GetName();
		if (S.StartsWith(TEXT("drawer_cabinet_drawer_")) || S.StartsWith(TEXT("metal_office_desk_drawer_")) || S.StartsWith(TEXT("steel_frame_shelves_03_drawer_")) || S.StartsWith(TEXT("K_AltCekmece60_drawer_"))) { A.Add(*It); }
	}
	A.Sort([](const AStaticMeshActor& X, const AStaticMeshActor& Y) { return X.GetName() < Y.GetName(); });
	TArray<FKarCekmece> C;
	for (AStaticMeshActor* X : A)
	{
		UStaticMeshComponent* B = X->GetStaticMeshComponent(); const FBox K = B->Bounds.GetBox(); const FVector O = K.GetCenter(); FHitResult V;
		if (!B->LineTraceComponent(V, FVector(O.X, O.Y, K.Max.Z + 5), FVector(O.X, O.Y, K.Min.Z - 5), FCollisionQueryParams(SCENE_QUERY_STAT(KarCek), true))) { continue; }
		FKarCekmece Y; Y.B = B; Y.Yer = V.ImpactPoint; Y.Yerel = B->GetComponentTransform().InverseTransformPosition(V.ImpactPoint); Y.Oda = FKarDagitim::OdaNo(O);
		if (Y.Oda >= 0 && Y.Oda != O_GOZLEM && K.Max.Z - GOda[Y.Oda].Z < 128) { C.Add(Y); }
	}
	UE_LOG(LogTemp, Log, TEXT("KarakolDagitim: %d cekmece"), C.Num());
	return Hepsi.Add(W, C);
}

const TCHAR* FKarDagitim::OdaAdi(int32 i) { return i >= 0 && i < ODA ? GOda[i].Ad : TEXT("Koridor"); }
int32 FKarDagitim::OdaBul(const FString& Ad) { for (int32 i = 0; i < ODA; ++i) { if (Ad == GOda[i].Ad) { return i; } } return -1; }
int32 FKarDagitim::OdaNo(const FVector& K)
{
	for (int32 i = 0; i < ODA; ++i) { const FOdaKaydi& O = GOda[i]; if (K.X > O.X0 && K.X < O.X1 && K.Y > O.Y0 && K.Y < O.Y1 && K.Z > O.Z - 30 && K.Z < O.Z + 262) { return i; } }
	return -1;
}

bool FKarDagitim::Kur(UWorld* W, int32 Tohum)
{
	*this = FKarDagitim();
	FRandomStream Zar(Tohum * 7919 + 13);
	auto Karistir = [&Zar](auto& X) { for (int32 i = X.Num() - 1; i > 0; --i) { X.Swap(i, Zar.RandRange(0, i)); } };

	// Boş yerler: haritadaki işaretler, oda oda. Kayıtların gösterdiği yerlere başka şey konmaz.
	const TArray<FKasetIpucuYeri>& Ip = KasetIpuclari();
	TArray<FVector> Yerler[ODA];
	{
		TArray<FVector> Hepsi;
		for (TActorIterator<ATargetPoint> It(W); It; ++It)
		{
			if (It->Tags.ContainsByPredicate([](const FName& T) { const FString S = T.ToString(); return S.StartsWith(TEXT("YHYer")) || S.StartsWith(TEXT("YHKanit")); })) { Hepsi.Add(It->GetActorLocation()); }
		}
		for (const FVector& K : { FVector(1590, 2345, 730), FVector(1575, 2000, 693), FVector(380, 2660, 742), FVector(440, 2660, 742), FVector(545, 2660, 742), FVector(800, 2465, 694), FVector(1425, 2870, 730), FVector(1470, 2855, 730), FVector(1665, 3335, 694), FVector(1890, 435, 472), FVector(1890, 495, 472), FVector(700, 2095, 434), FVector(955, 1870, 411), FVector(1075, 1870, 411), FVector(1780, 1395, 730), FVector(1825, 1335, 730) }) { Hepsi.Add(K); }
		Hepsi.RemoveAll([](const FVector& K) { const int32 o = OdaNo(K); return o < 0 || K.Z - GOda[o].Z < 30; });   // yerde eşya olmaz
		Hepsi.Sort([](const FVector& A, const FVector& B) { return A.X != B.X ? A.X < B.X : A.Y != B.Y ? A.Y < B.Y : A.Z < B.Z; });
		for (const FVector& K : Hepsi)
		{
			const int32 o = OdaNo(K);
			if (o >= 0 && !Ip.ContainsByPredicate([&K](const FKasetIpucuYeri& X) { return FVector::Dist(X.Yer, K) < 45; })) { Yerler[o].Add(K); }
		}
	}
	// Görünen yüzey ile çarpışma kutusu aynı yerde değilse (rafın içi gibi) oraya konan şey alınamaz: o noktaları ele. Yalnız sabit dünya sayılır ki her makinede aynı çıksın.
	{
		const FCollisionObjectQueryParams Sabit(ECC_WorldStatic); int32 Elenen = 0;
		for (int32 o = 0; o < ODA; ++o)
		{
			const TArray<FVector> Once = Yerler[o];
			Yerler[o].RemoveAll([&](const FVector& K)
			{
				double Z[2] = { 0, 0 };
				for (int32 i = 0; i < 2; ++i) { FHitResult V; if (!W->LineTraceSingleByObjectType(V, K + FVector(0, 0, 8), K - FVector(0, 0, 14), Sabit, FCollisionQueryParams(SCENE_QUERY_STAT(KarYer), i == 1)) || V.bStartPenetrating) { return true; } Z[i] = V.ImpactPoint.Z; }
				return FMath::Abs(Z[0] - Z[1]) > 3.5;
			});
			Elenen += Once.Num() - Yerler[o].Num(); if (Yerler[o].Num() < 4 && Once.Num() > Yerler[o].Num()) { static int32 Yazilan = 0; if (Yazilan < 21) { ++Yazilan; UE_LOG(LogTemp, Warning, TEXT("KarakolDagitim: %s odasinda %d/%d yer kaldi"), OdaAdi(o), Yerler[o].Num(), Once.Num()); } if (!Yerler[o].Num()) { Yerler[o] = Once; } }
		}
		static int32 Son = -1; if (Son != Elenen) { Son = Elenen; UE_LOG(LogTemp, Log, TEXT("KarakolDagitim: %d uygunsuz yer elendi"), Elenen); }
	}
	bool bTamam = true;
	TArray<FVector> Cek[ODA]; for (const FKarCekmece& C : KarCekmeceler(W)) { Cek[C.Oda].Add(C.Yer); }
	auto Koy = [&](EKarTur T, int32 Alt, int32 Oda)
	{
		FKarNesne X; X.Tur = T; X.Alt = Alt; X.Oda = Oda; X.Yon = Zar.FRandRange(0.f, 360.f);
		if (Oda >= 0 && Cek[Oda].Num() && (Yerler[Oda].Num() == 0 || Zar.FRand() < .65f))
		{
			// Aynı dolaba iki şey konmasın; odada başka dolap kalmadıysa yine aynı dolabın başka gözü.
			TArray<FVector>& Y = Cek[Oda]; X.Yer = Y[Zar.RandHelper(Y.Num())]; X.Yon = 90.f * Zar.RandHelper(4);
			TArray<FVector> Uzak = Y.FilterByPredicate([&X](const FVector& V) { return FVector::Dist2D(V, X.Yer) > 60; }); if (Uzak.Num()) { Y = Uzak; } else { Y.RemoveAll([&X](const FVector& V) { return FVector::Dist(V, X.Yer) < 19; }); }
		}
		else if (Oda < 0 || Yerler[Oda].Num() == 0) { bTamam = false; UE_LOG(LogTemp, Error, TEXT("KarakolDagitim: %s odasinda yer yok"), OdaAdi(Oda)); }
		else
		{
			TArray<FVector>& Y = Yerler[Oda]; const int32 n = Zar.RandHelper(Y.Num()); X.Yer = Y[n];
			Y.RemoveAll([&X](const FVector& V) { return FVector::Dist(V, X.Yer) < 26; });
		}
		N.Add(X);
	};
	auto Kilitle = [this](int32 o) { Kilitli |= 1u << o; };

	// 1) İpuçlu dört kayıt ve eşyalar
	TArray<int32> Sira; for (int32 i = 0; i < Ip.Num(); ++i) { Sira.Add(i); }
	Karistir(Sira);
	if (Sira.Num() < 4) { return false; }
	TArray<int32> Secili(Sira.GetData(), 4); TArray<int32> Artan; for (int32 i = 4; i < Sira.Num(); ++i) { Artan.Add(OdaBul(Ip[Sira[i]].Oda)); }
	Secili.Sort([&Ip](int32 A, int32 B) { return Irilik(Ip[A].Oda) < Irilik(Ip[B].Oda); });
	for (int32 i = 0; i < 4; ++i)
	{
		FKarNesne X; X.Tur = EKarTur::Esya; X.Alt = i; X.Oda = OdaBul(Ip[Secili[i]].Oda); X.Yer = Ip[Secili[i]].Yer; X.Yon = Ip[Secili[i]].Yon; N.Add(X);
		EsyaOda[i] = X.Oda; bTamam &= X.Oda >= 0; if (X.Oda >= 0) { Kilitle(X.Oda); }
	}
	TArray<int32> K4 = { 0, 1, 2, 3 }; Karistir(K4);
	for (int32 k = 0; k < 4; ++k) { IpucuOda[k] = EsyaOda[K4[k]]; }

	// 2) Üzücü dört kayıt: geri kalan kilitlenebilir odalardan
	TArray<int32> Uz; for (int32 i = 0; i < ODA; ++i) { if (!HepAcik(i) && i != O_GARAJ && !Ip.ContainsByPredicate([i](const FKasetIpucuYeri& X) { return X.Oda == GOda[i].Ad; })) { Uz.Add(i); } }
	Karistir(Uz);
	if (Uz.Num() < 4) { return false; }
	for (int32 k = 0; k < 4; ++k) { UzucuOda[k] = Uz[k]; Kilitle(Uz[k]); }
	for (int32 i = 4; i < Uz.Num(); ++i) { Artan.Add(Uz[i]); }

	// 3) Anahtarı ortada duran üç oda; kalanlar açık
	Karistir(Artan);
	if (Artan.Num() < SERBEST) { return false; }
	for (int32 i = 0; i < SERBEST; ++i) { SerbestOda[i] = Artan[i]; Kilitle(Artan[i]); }
	TArray<int32> Goz; for (int32 k = 0; k < 4; ++k) { Goz.Add(IpucuOda[k]); Goz.Add(UzucuOda[k]); }
	Goz.Sort();   // sıra hangi odada eşya olduğunu ele vermesin
	for (int32 i = 0; i < GOZ; ++i) { GozOda[i] = Goz[i]; }

	// Araba anahtarı Selim'in masasında: odanın masaya en yakın yeri en başta ayrılır
	FVector Masa(2912, 240, 726); { TArray<FVector>& Y = Yerler[O_MEMUR]; int32 En = -1; for (int32 i = 0; i < Y.Num(); ++i) { if (En < 0 || FVector::Dist(Y[i], Masa) < FVector::Dist(Y[En], Masa)) { En = i; } } if (En >= 0) { Masa = Y[En]; Y.RemoveAt(En); } }

	// 4) Açık dokuz odanın yedisine birer şey: 2 anahtar, 2 not, 3 pil
	TArray<int32> Acik; for (int32 i = 0; i < ODA; ++i) { if (i != O_GARAJ && !((Kilitli >> i) & 1)) { Acik.Add(i); } }
	Karistir(Acik);
	if (Acik.Num() != 9) { UE_LOG(LogTemp, Error, TEXT("KarakolDagitim: %d acik oda (9 olmali)"), Acik.Num()); return false; }
	// Kilitli odalara dağılacak üç fazlalık (2 not, 3. ortadaki anahtar) hep ayrı odalara gider: hiçbir odada üçten fazla şey olmaz.
	TArray<int32> Ek = { IpucuOda[0], IpucuOda[1], IpucuOda[2], IpucuOda[3], UzucuOda[0], UzucuOda[1], UzucuOda[2], UzucuOda[3], SerbestOda[0], SerbestOda[1] }; Karistir(Ek);
	for (int32 g = 0; g < GOZ; ++g) { FKarNesne X; X.Tur = EKarTur::Anahtar; X.Alt = g; X.Oda = O_KAMERA; X.Yer = KasetAnahtarYeri(g).GetLocation(); N.Add(X); }
	Koy(EKarTur::Anahtar, 8, Acik[0]); Koy(EKarTur::Anahtar, 9, Acik[1]); Koy(EKarTur::Anahtar, 10, Ek[2]);

	// 5) Kasetler: ilk ikisi ortadaki anahtarların odasında, kalanı üzücü kayıtların odasında. İki kol ayrı ayrı yürür, biri diğerini beklemez.
	Koy(EKarTur::Kaset, 0, SerbestOda[0]); Koy(EKarTur::Kaset, 1, SerbestOda[1]); Koy(EKarTur::Kaset, 2, UzucuOda[0]); Koy(EKarTur::Kaset, 3, UzucuOda[1]);

	// 6) Notlar: 2 açık, 3 kilitli odada, hepsi ayrı odada. Hangi notun nerede olduğu da rastgele.
	TArray<int32> Nt = { 0, 1, 2, 3, 4 }; Karistir(Nt);
	TArray<int32> Ky = { 0, 1, 2, 3 }; Karistir(Ky);
	Koy(EKarTur::Not, Nt[0], Acik[2]); Koy(EKarTur::Not, Nt[1], Acik[3]); Koy(EKarTur::Not, Nt[2], SerbestOda[2]); Koy(EKarTur::Not, Nt[3], Ek[0]); Koy(EKarTur::Not, Nt[4], Ek[1]);

	// 7) Bilgi kâğıtları: 2 eşya odasında, 2 üzücü kayıt odasında
	TArray<int32> E4 = { 0, 1, 2, 3 }; Karistir(E4);
	Koy(EKarTur::Kagit, Ky[0], EsyaOda[E4[0]]); Koy(EKarTur::Kagit, Ky[1], EsyaOda[E4[1]]); Koy(EKarTur::Kagit, Ky[2], UzucuOda[2]); Koy(EKarTur::Kagit, Ky[3], UzucuOda[3]);

	// 8) Piller: 3 açık odada, 2 kilitli odada, 1 eşya odasında; hepsi ilk beş dakikada bulunup arama bitmesin
	for (int32 i = 0; i < 3; ++i) { Koy(EKarTur::Pil, i, Acik[4 + i]); }
	Koy(EKarTur::Pil, 3, Ek[3]); Koy(EKarTur::Pil, 4, Ek[4]);
	Koy(EKarTur::Pil, 5, EsyaOda[E4[2]]);
	{ FKarNesne X; X.Tur = EKarTur::ArabaAnahtari; X.Oda = O_MEMUR; X.Yer = Masa; X.Yon = 30; N.Add(X); }
	if (!bTamam) { N.Reset(); }
	return bTamam;
}
