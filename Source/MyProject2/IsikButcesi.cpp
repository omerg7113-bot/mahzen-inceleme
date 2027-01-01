#include "IsikButcesi.h"
#include "GorevSistemi.h"
#include "MahzenHarita.h"
#include "Components/LightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Misc/QueuedThreadPool.h"
#include "Engine/StaticMesh.h"
#include <atomic>
#include "UObject/UnrealType.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"

float KorkuIsikCarpani(const ULightComponent* L, bool bDisYazar);   // KorkuIsikSistemi.cpp

namespace
{
	TAutoConsoleVariable<int32> CVarIsikButcesi(
		TEXT("mahzen.IsikButcesi"), 1,
		TEXT("1: isik butcesi acik (oda elemesi + golge siniri), 0: kapali."));
	TAutoConsoleVariable<int32> CVarIsikMaks(
		TEXT("mahzen.IsikButcesi.Maks"), 4,
		TEXT("Ayni anda golge atabilecek en fazla hareketli isik sayisi."));
	TAutoConsoleVariable<float> CVarIsikMenzil(
		TEXT("mahzen.IsikButcesi.Menzil"), 1500.f,
		TEXT("Bu mesafeden (cm) uzaktaki isik golge atmaz."));
	TAutoConsoleVariable<int32> CVarOdaEleme(
		TEXT("mahzen.OdaEleme"), 1,
		TEXT("1: oyuncunun odasi ve komsu odalar disindaki isiklari kapat, 0: kapali."));
	TAutoConsoleVariable<int32> CVarOdaAtlama(
		TEXT("mahzen.OdaEleme.Atlama"), 1,
		TEXT("Oyuncunun odasindan kac kapi otesindeki odalarin isigi acik kalsin."));

	constexpr float TaramaAraligi = 30.f;   // tüm aktörleri gezdiği için seyrek (takılma yapmasın)
	constexpr float KararAraligi = 0.2f;
	constexpr float Histerezis = 1.15f;
	constexpr float TutmaSuresi = 1.0f;   // golge degisiminden sonra ayni isik en az bu kadar sabit kalir (yanip sonme olmasin)
	constexpr float FadeAsagi = 0.12f;   // gecis: siddet FadeDip'e iner (golge bu anda degisir)
	constexpr float FadeYukari = 0.25f;  // ...sonra eski siddete doner
	constexpr float FadeDip = 0.55f;   // golgesi acik isik menzilin %15 ustune kadar acik kalir
}

namespace
{
	/** Gölge geçişi (fade) sonrası dönülecek şiddet: elektrik için kapatılmış ışıkta özgün şiddet, değilse anlık şiddet. */
	float IsikTabani(ULightComponent* L)
	{
		float H = 0.f;
		// 25.12: korku kararmasindaki isigin o anki (kisik) siddeti taban sanilmasin.
		return GorevElektrikHedefOku(L, H) ? H : (L ? L->Intensity / FMath::Max(0.05f, KorkuIsikCarpani(L, false)) : 0.f);
	}
}

// ===================== 31.12: YENİ HARİTALAR, GÖRÜNÜRLÜK ELEMESİ =====================
// Karakol / Mezbaha / Okul / Otel lambaları "LanetEsik" etiketi yüzünden yukarıdaki oda elemesine girmez (koridorda yanlış karartıyordu).
// Sonuç: duvar arkasındaki bütün lambalar her karede hesaplanıyordu (otelde 157 ışık, GPU'nun yarısı).
// Burada lamba ancak aydınlattığı bir nokta, oyuncunun şimdi ya da az sonra bulunabileceği yerlerden görülebiliyorsa açık kalır.
// Emin olunamayan her durumda lamba AÇIK kalır; kapı arkasındakiler yakında açık kapı varsa açılır.
namespace
{
	TAutoConsoleVariable<int32> CVarGorunurIsik(TEXT("mahzen.GorunurIsik"), 1,
		TEXT("1: yeni haritalarda gorunmeyen lambalar kapanir, 0: kapali (hepsi acik)."));
	TAutoConsoleVariable<int32> CVarGorunurDok(TEXT("mahzen.GorunurIsik.Dok"), 0, TEXT("1: saniyede bir durum satiri yaz."));

	struct FGorNokta { FVector P; bool bKapi; };
	struct FGorLamba
	{
		TWeakObjectPtr<ULightComponent> L;
		TArray<FGorNokta> Noktalar;
		bool bHazir = false, bAcik = true, bGolge = false;
		float Solma = 1.f, Baz = 0.f, Gereksiz = 0.f;
	};
	struct FGorGoz { FVector P; TArray<uint8> Sonuc; int32 Sira = 0; };   // Sonuc: 0 görünmez, 1 yalnız kapıdan, 2 doğrudan
	struct FGorDurum
	{
		TWeakObjectPtr<UWorld> Dunya;
		TArray<FGorLamba> Lambalar;
		TMap<FIntVector, FGorGoz> Gozler;
		TArray<FBox> Kutular, KapiKutu;
		TArray<TWeakObjectPtr<AActor>> Kapilar;
		TArray<double> KapiSon;
		TArray<FIntVector> Gerekli;
		TArray<TPair<FVector, double>> Kameralar;
		float Karar = 0.f, Dok = 0.f;
		int32 HazirSay = 0;
		bool bToplandi = false;
	};
	FGorDurum GGor;

	/** Yapı parçasını (duvar / zemin / tavan) ya da kapıyı kutu olarak kaydeder. Eksene paralel olmayan parça perde sayılmaz: emin değilsek ışık açık kalır. */
	void GorKutuEkle(const UPrimitiveComponent* C)
	{
		const UStaticMeshComponent* S = Cast<UStaticMeshComponent>(C);
		if (!S || !S->GetStaticMesh() || !S->GetOwner()) { return; }
		if (S->GetOwner()->GetClass()->GetName().StartsWith(TEXT("bp_kap")))
		{
			const FVector E = S->Bounds.BoxExtent;
			if (E.Z > 80.0) { GGor.KapiKutu.Add(S->Bounds.GetBox()); }
			return;
		}
		// Yalnız "Cube": parmaklık, raf, dolap perde değildir (arkalarındaki lambayı yanlış söndürüyordu).
		if (S->GetStaticMesh()->GetFName() != TEXT("Cube") || !S->CastShadow || !S->IsVisible() || S->GetOwner()->IsHidden()) { return; }
		const FVector X = S->GetForwardVector(), Z = S->GetUpVector();
		if (FMath::Max3(FMath::Abs(X.X), FMath::Abs(X.Y), FMath::Abs(X.Z)) < 0.9999 || FMath::Max3(FMath::Abs(Z.X), FMath::Abs(Z.Y), FMath::Abs(Z.Z)) < 0.9999) { return; }
		const FVector E = S->Bounds.BoxExtent;
		const UMaterialInterface* M = S->GetMaterial(0);
		if (E.X + E.Y + E.Z - E.GetMax() - E.GetMin() < 45.0 || !M || M->GetBlendMode() != BLEND_Opaque) { return; }
		GGor.Kutular.Add(S->Bounds.GetBox());
	}

	/** Doğru parçası A + t*D (0..1) kutuya dışarıdan giriyor mu? Giriş oranı döner, yoksa 2. */
	FORCEINLINE double GorKes(const FBox& K, const FVector& A, const FVector& Ters)
	{
		const double X1 = (K.Min.X - A.X) * Ters.X, X2 = (K.Max.X - A.X) * Ters.X;
		const double Y1 = (K.Min.Y - A.Y) * Ters.Y, Y2 = (K.Max.Y - A.Y) * Ters.Y;
		const double Z1 = (K.Min.Z - A.Z) * Ters.Z, Z2 = (K.Max.Z - A.Z) * Ters.Z;
		const double G = FMath::Max3(FMath::Min(X1, X2), FMath::Min(Y1, Y2), FMath::Min(Z1, Z2));
		const double C = FMath::Min3(FMath::Max(X1, X2), FMath::Max(Y1, Y2), FMath::Max(Z1, Z2));
		return (G <= C && G >= 0.0 && G <= 1.0) ? G : 2.0;
	}

	/** 0 kapalı, 1 yalnız kapıdan, 2 açık. Vurus: ilk perdeye çarpılan yer. Fizik kullanmaz, her iş parçacığından çağrılabilir. */
	uint8 GorIz(const FVector& A, const FVector& B, FVector* Vurus = nullptr)
	{
		const FVector D = B - A;
		auto Bol = [](double V) { return 1.0 / (FMath::Abs(V) < 1e-6 ? (V < 0.0 ? -1e-6 : 1e-6) : V); };
		const FVector Ters(Bol(D.X), Bol(D.Y), Bol(D.Z));
		double En = 2.0;
		for (const FBox& K : GGor.Kutular)
		{
			const double T = GorKes(K, A, Ters);
			if (T < En) { En = T; if (!Vurus) { return 0; } }
		}
		if (En <= 1.0) { *Vurus = A + D * En; return 0; }
		for (const FBox& K : GGor.KapiKutu) { if (GorKes(K, A, Ters) <= 1.0) { return 1; } }
		return 2;
	}

	void GorNoktala(const UWorld* W, FGorLamba& G)
	{
		G.bHazir = true;
		const ULightComponent* L = G.L.Get();
		const UPointLightComponent* PL = Cast<UPointLightComponent>(L);
		if (!PL) { return; }
		const USpotLightComponent* S = Cast<USpotLightComponent>(L);
		const FVector K = L->GetComponentLocation();
		const double Boy = PL->AttenuationRadius;
		TArray<FVector> Yon;
		if (S)
		{
			const FVector X = S->GetForwardVector(), Y = S->GetRightVector(), Z = S->GetUpVector();
			Yon.Add(X);
			for (const TPair<double, int32>& H : { TPair<double, int32>(0.5, 6), TPair<double, int32>(0.93, 10) })
			{
				const double A = FMath::DegreesToRadians(FMath::Min(S->OuterConeAngle, 85.f) * H.Key);
				for (int32 i = 0; i < H.Value; ++i)
				{
					const double F = 2.0 * PI * i / H.Value;
					Yon.Add(X * FMath::Cos(A) + (Y * FMath::Cos(F) + Z * FMath::Sin(F)) * FMath::Sin(A));
				}
			}
		}
		else
		{
			for (int32 i = 0; i < 18; ++i)   // küre üzerine eşit dağılım
			{
				const double Zz = 1.0 - (2.0 * i + 1.0) / 18.0, R = FMath::Sqrt(1.0 - Zz * Zz), F = i * 2.399963;
				Yon.Add(FVector(R * FMath::Cos(F), R * FMath::Sin(F), Zz));
			}
		}
		G.Noktalar.Add({ K, false });
		if (!G.bGolge)
		{
			// Gölgesiz ışık duvardan geçer: yan odayı da aydınlatır, o oda görünüyorsa sönmemeli (Otel odası yarı yarıya kararıyordu).
			for (const FVector& D : Yon) { for (const double O : { 0.2, 0.4, 0.6, 0.8 }) { G.Noktalar.Add({ K + D * (Boy * O), false }); } }
			return;
		}
		for (const FVector& D : Yon)
		{
			FVector Son = K + D * Boy;
			const FVector Uc = Son;
			uint8 T = GorIz(K, Uc, &Son);
			bool bKapi = T == 1;
			if (T == 0)
			{
				// Perdeye kadar olan yolda kapı var mı?
				bKapi = GorIz(K, Son - D * 3.0) == 1;
			}
			const double M = FVector::Dist(K, Son);
			if (M > 30.0) { G.Noktalar.Add({ Son - D * 14.0, bKapi }); }
			if (M > 260.0) { G.Noktalar.Add({ K + D * (M * 0.5), bKapi }); }
		}
	}

	void GorLambaBak(const UWorld* W, FGorGoz& G, int32 k)
	{
		const FGorLamba& L = GGor.Lambalar[k];
		const ULightComponent* C = L.L.Get();
		if (!C) { return; }
		const double Uzak = C->MaxDrawDistance > 0.f ? C->MaxDrawDistance + 250.0 : 6000.0;
		if (FVector::DistSquared(G.P, C->GetComponentLocation()) > Uzak * Uzak) { return; }
		uint8 En = 0;
		for (const FGorNokta& P : L.Noktalar)
		{
			if (P.bKapi && En >= 1) { continue; }
			uint8 R = GorIz(G.P, P.P);
			if (R == 2 && P.bKapi) { R = 1; }
			En = FMath::Max(En, R);
			if (En == 2) { break; }
		}
		G.Sonuc[k] = En;
	}

	/** Işınlar iş parçacığı havuzunda. ParallelFor kullanma: Live Coding yamasında editörü çökertti (31.12). */
	struct FGorIs : public IQueuedWork
	{
		const UWorld* W = nullptr;
		FGorGoz* G = nullptr;
		std::atomic<int32>* Sira = nullptr;
		std::atomic<int32>* Kalan = nullptr;
		int32 Son = 0;
		void Calis() { for (int32 k = Sira->fetch_add(1); k < Son; k = Sira->fetch_add(1)) { GorLambaBak(W, *G, k); } }
		virtual void DoThreadedWork() override { Calis(); Kalan->fetch_sub(1); }
		virtual void Abandon() override { Kalan->fetch_sub(1); }
	};

	bool GorGozIsle(const UWorld* W, FGorGoz& G, double Bitis)
	{
		const int32 N = GGor.Lambalar.Num();
		if (G.Sonuc.Num() != N) { G.Sonuc.Init(0, N); G.Sira = 0; }
		constexpr int32 PARCA = 40, ISCI = 7;
		while (G.Sira < N)
		{
			if (FPlatformTime::Seconds() > Bitis) { return false; }
			const int32 Son = FMath::Min(N, G.Sira + PARCA);
			std::atomic<int32> Sira(G.Sira), Kalan(0);
			FGorIs Is[ISCI + 1];
			for (FGorIs& I : Is) { I.W = W; I.G = &G; I.Sira = &Sira; I.Kalan = &Kalan; I.Son = Son; }
			if (GThreadPool)
			{
				Kalan = ISCI;
				for (int32 i = 0; i < ISCI; ++i) { GThreadPool->AddQueuedWork(&Is[i]); }
			}
			Is[ISCI].Calis();
			// Havuz doluysa başlamamış işleri geri al: oyun başka işleri beklemesin.
			for (int32 i = 0; i < ISCI && GThreadPool; ++i) { if (GThreadPool->RetractQueuedWork(&Is[i])) { Kalan.fetch_sub(1); } }
			while (Kalan.load() > 0) { FPlatformProcess::YieldThread(); }
			G.Sira = Son;
		}
		return true;
	}

	FIntVector GorAnahtar(const FVector& P) { return FIntVector(FMath::FloorToInt(P.X / 100.0), FMath::FloorToInt(P.Y / 100.0), FMath::RoundToInt(P.Z / 60.0)); }

	void GorAcKapa(FGorLamba& G, bool bGerek, float Dt)
	{
		ULightComponent* L = G.L.Get();
		if (!L) { return; }
		G.Gereksiz = bGerek ? 0.f : G.Gereksiz + Dt;
		const bool bHedef = bGerek || G.Gereksiz < 1.f;
		if (bHedef && !G.bAcik)
		{
			G.bAcik = true;
			if (!G.bGolge) { G.Solma = 0.f; L->SetIntensity(0.f); }
			L->SetVisibility(true);
		}
		if (G.bGolge)
		{
			if (!bHedef && G.bAcik) { G.bAcik = false; L->SetVisibility(false); }
			return;
		}
		// Gölgesiz dolgu ışığı duvardan sızar: yanındaki odada fark edilmesin diye yumuşak söner.
		if (!G.bAcik) { return; }
		const float Hedef = bHedef ? 1.f : 0.f;
		if (G.Solma == Hedef) { return; }
		// Baz toplanirken alinir: burada okunursa tam karartilmis lambanin tabani 0 sanilir ve lamba bir daha yanmaz.
		G.Solma = FMath::FInterpConstantTo(G.Solma, Hedef, Dt, bHedef ? 3.f : 1.6f);
		L->SetIntensity(G.Baz * G.Solma * KorkuIsikCarpani(L, false));
		if (G.Solma <= 0.f) { G.bAcik = false; L->SetVisibility(false); L->SetIntensity(G.Baz * KorkuIsikCarpani(L, false)); }
	}

	void GorBirak()
	{
		for (FGorLamba& G : GGor.Lambalar)
		{
			ULightComponent* L = G.L.Get();
			if (!L) { continue; }
			if (G.Solma < 1.f && G.bAcik) { L->SetIntensity(G.Baz); }
			if (!G.bAcik) { L->SetVisibility(true); }
		}
		GGor = FGorDurum();
	}

	void GorunurIsle(UWorld* W, float Dt)
	{
		if (!W) { return; }
		if (GGor.Dunya.Get() != W) { GGor = FGorDurum(); GGor.Dunya = W; }
		if (CVarGorunurIsik.GetValueOnGameThread() == 0)
		{
			if (GGor.bToplandi) { GorBirak(); }
			return;
		}
		const double Simdi = W->GetTimeSeconds();
		if (Simdi < 7.0) { return; }   // diğer ışık sistemleri taban şiddetleri okusun
		if (!GGor.bToplandi)
		{
			GGor.bToplandi = true;
			for (TActorIterator<AActor> It(W); It; ++It)
			{
				TArray<UPrimitiveComponent*> Ps;
				It->GetComponents<UPrimitiveComponent>(Ps);
				for (const UPrimitiveComponent* P : Ps) { GorKutuEkle(P); }
				if (It->GetClass()->GetName().StartsWith(TEXT("bp_kap"))) { GGor.Kapilar.Add(*It); GGor.KapiSon.Add(-100.0); }
				if (!It->ActorHasTag(TEXT("LanetEsik")) || !It->ActorHasTag(TEXT("ElektrikDisi"))) { continue; }
				TArray<ULightComponent*> Ls;
				It->GetComponents<ULightComponent>(Ls);
				for (ULightComponent* L : Ls)
				{
					if (!L->IsA<UPointLightComponent>() || L->Mobility == EComponentMobility::Static || !L->IsVisible()) { continue; }
					FGorLamba G;
					G.L = L; G.bGolge = L->CastShadows; G.Baz = L->Intensity / FMath::Max(0.05f, KorkuIsikCarpani(L, false));
					GGor.Lambalar.Add(MoveTemp(G));
				}
			}
			if (GGor.Lambalar.Num() > 0) { UE_LOG(LogTemp, Log, TEXT("GorunurIsik: %d lamba izleniyor, %d duvar, %d kapi kutusu"), GGor.Lambalar.Num(), GGor.Kutular.Num(), GGor.KapiKutu.Num()); }
		}
		if (GGor.Lambalar.Num() == 0) { return; }

		const APlayerController* PC = W->GetFirstPlayerController();
		if (!PC || !PC->IsLocalController()) { return; }
		FVector Kam; FRotator Don;
		PC->GetPlayerViewPoint(Kam, Don);
		const FIntVector Ben = GorAnahtar(Kam);
		const FGorGoz* BenGoz = GGor.Gozler.Find(Ben);
		const bool bAcil = !BenGoz || BenGoz->Sira < GGor.Lambalar.Num();
		const double Bitis = FPlatformTime::Seconds() + (bAcil ? 0.004 : 0.001);

		// 1) Lambaların aydınlattığı noktalar (bir kez).
		for (; GGor.HazirSay < GGor.Lambalar.Num(); ++GGor.HazirSay)
		{
			if (FPlatformTime::Seconds() > Bitis) { return; }
			if (GGor.Lambalar[GGor.HazirSay].L.IsValid()) { GorNoktala(W, GGor.Lambalar[GGor.HazirSay]); }
		}

		// 2) Oyuncunun yaklaşık 2,3 m içinde varabileceği göz yerleri: sekme olmadan önceden hesaplanır.
		GGor.Karar -= Dt;
		if (GGor.Karar <= 0.f || !GGor.Gerekli.Contains(Ben))
		{
			GGor.Karar = 0.1f;
			GGor.Gerekli.Reset();
			GGor.Gerekli.Add(Ben);
			if (!GGor.Gozler.Contains(Ben)) { GGor.Gozler.Add(Ben).P = Kam; }
			for (int32 x = -2; x <= 2; ++x)
			{
				for (int32 y = -2; y <= 2; ++y)
				{
					if ((x == 0 && y == 0) || x * x + y * y > 4) { continue; }
					const FIntVector K(Ben.X + x, Ben.Y + y, Ben.Z);
					const FVector P((K.X + 0.5) * 100.0, (K.Y + 0.5) * 100.0, Kam.Z);
					if (GorIz(Kam, P) == 0) { continue; }
					GGor.Gerekli.Add(K);
					if (!GGor.Gozler.Contains(K)) { GGor.Gozler.Add(K).P = P; }
				}
			}
			for (int32 i = GGor.Kameralar.Num() - 1; i >= 0; --i)   // yayındaki güvenlik kameraları da göz sayılır
			{
				if (Simdi - GGor.Kameralar[i].Value > 1.5) { GGor.Kameralar.RemoveAt(i); continue; }
				const FIntVector K = GorAnahtar(GGor.Kameralar[i].Key);
				GGor.Gerekli.AddUnique(K);
				if (!GGor.Gozler.Contains(K)) { GGor.Gozler.Add(K).P = GGor.Kameralar[i].Key; }
			}
		}
		bool bTamam = true;
		for (const FIntVector& K : GGor.Gerekli)
		{
			if (!GorGozIsle(W, GGor.Gozler.FindChecked(K), Bitis)) { bTamam = false; break; }
		}

		// 3) Yakında açık (ya da yeni kapanan) kapı var mı?
		bool bAcikKapi = false;
		for (int32 i = 0; i < GGor.Kapilar.Num(); ++i)
		{
			const AActor* D = GGor.Kapilar[i].Get();
			if (!D || FVector::DistSquared(D->GetActorLocation(), Kam) > FMath::Square(1800.0)) { continue; }
			static FBoolProperty* Ozellik = nullptr;
			static TWeakObjectPtr<UClass> Sinif;
			if (Sinif.Get() != D->GetClass()) { Sinif = D->GetClass(); Ozellik = FindFProperty<FBoolProperty>(D->GetClass(), TEXT("bAcik")); }
			if (!Ozellik || Ozellik->GetPropertyValue_InContainer(D)) { GGor.KapiSon[i] = Simdi; }
			bAcikKapi |= Simdi - GGor.KapiSon[i] < 1.5;
		}

		// 4) Uygula.
		int32 Acik = 0;
		for (int32 i = 0; i < GGor.Lambalar.Num(); ++i)
		{
			bool bGerek = bAcil;   // bulunduğumuz yer henüz hesaplanmadı (ışınlanma): hepsi açık
			for (int32 k = 0; k < GGor.Gerekli.Num() && !bGerek; ++k)
			{
				const FGorGoz& G = GGor.Gozler.FindChecked(GGor.Gerekli[k]);
				if (i < G.Sira && G.Sonuc.IsValidIndex(i)) { bGerek = G.Sonuc[i] == 2 || (G.Sonuc[i] == 1 && bAcikKapi); }
			}
			if (!bGerek && !bTamam) { GGor.Lambalar[i].Gereksiz = 0.f; if (GGor.Lambalar[i].bAcik) { bGerek = true; } }
			GorAcKapa(GGor.Lambalar[i], bGerek, Dt);
			Acik += GGor.Lambalar[i].bAcik;
		}
		if (CVarGorunurDok.GetValueOnGameThread() > 0 && (GGor.Dok -= Dt) <= 0.f)
		{
			GGor.Dok = 1.f;
			UE_LOG(LogTemp, Log, TEXT("GorunurIsik: acik %d / %d, goz %d (gerekli %d, tamam %d), acik kapi %d"), Acik, GGor.Lambalar.Num(), GGor.Gozler.Num(), GGor.Gerekli.Num(), bTamam, bAcikKapi);
		}
	}
}

/** GuvenlikKameraAgi: kanal görüntü aldıkça kendi yerini bildirir. */
void GorunurIsikGozu(const FVector& Yer)
{
	const double T = GGor.Dunya.IsValid() ? GGor.Dunya->GetTimeSeconds() : 0.0;
	for (TPair<FVector, double>& K : GGor.Kameralar) { if (K.Key.Equals(Yer, 5.0)) { K.Value = T; return; } }
	GGor.Kameralar.Emplace(Yer, T);
}

bool UIsikButcesi::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* W = Cast<UWorld>(Outer);
	return W && W->IsGameWorld() && W->GetNetMode() != NM_DedicatedServer;
}

void UIsikButcesi::Deinitialize()
{
	HepsiniEskiHaleGetir();
	Super::Deinitialize();
}

TStatId UIsikButcesi::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UIsikButcesi, STATGROUP_Tickables);
}

void UIsikButcesi::IsiklariTara()
{
	UWorld* W = GetWorld();
	const UMahzenHaritaAltSistemi* Harita = W ? W->GetSubsystem<UMahzenHaritaAltSistemi>() : nullptr;
	const bool bHaritaHazir = Harita && Harita->Hazir();

	// Bölgesi henüz bilinmeyen ışıkların bölgesini tamamla (ızgara sonradan hazır olabilir).
	TSet<ULightComponent*> Bilinen;
	for (FKayit& K : Kayitlar)
	{
		if (ULightComponent* L = K.Isik.Get())
		{
			Bilinen.Add(L);
			if (K.Bolge == INDEX_NONE && bHaritaHazir)
			{
				K.Bolge = Harita->BolgeNo(L->GetComponentLocation() - FVector(0.0, 0.0, 150.0));
			}
		}
	}

	// Yeni doğan ışıkları yakala; var olanların özgün durumunu koru.
	for (TActorIterator<AActor> It(W); It; ++It)
	{
		AActor* A = *It;
		if (!A || A->IsA<APawn>() || A->GetAttachParentActor() || A->ActorHasTag(TEXT("FenerObjesi")) || A->ActorHasTag(TEXT("LanetEsik")))
		{
			continue;   // lanet eşik ışığı (LanetSistemi yönetir: oda elemesi kapatmasın), el feneri, oyuncuya/karaktere bağlı ışıklar ve bebeğin fener nesnesi (ışıklarını kendisi yönetir; bütçe açıp kapatmasın)
		}
		TArray<ULightComponent*> Isiklar;
		A->GetComponents<ULightComponent>(Isiklar);
		for (ULightComponent* L : Isiklar)
		{
			if (!L || Bilinen.Contains(L) || L->Mobility == EComponentMobility::Static || L->IsA<UDirectionalLightComponent>())   // gunes (direction light) oda elemesine girmez: ModAtmosferi yonetir
			{
				continue;
			}
			FKayit K;
			K.Isik = L;
			K.bOzgunGolge = L->CastShadows;
			K.bGolgeAcik = L->CastShadows;
			K.Bolge = bHaritaHazir ? Harita->BolgeNo(L->GetComponentLocation() - FVector(0.0, 0.0, 150.0)) : INDEX_NONE;
			Kayitlar.Add(K);
		}
	}
}

void UIsikButcesi::HepsiniEskiHaleGetir()
{
	for (FKayit& K : Kayitlar)
	{
		if (ULightComponent* L = K.Isik.Get())
		{
			if (K.bBiziKapattik)
			{
				L->SetVisibility(true);
			}
			if (L->CastShadows != K.bOzgunGolge)
			{
				L->SetCastShadows(K.bOzgunGolge);
			}
		}
		K.bBiziKapattik = false;
		K.bGolgeAcik = K.bOzgunGolge;
		if (K.bFadeSurer)
		{
			if (ULightComponent* LF = K.Isik.Get())
			{
				LF->SetIntensity(K.FadeBaz * KorkuIsikCarpani(LF, false));
			}
			K.bFadeSurer = false;
		}
	}
}

// Golge gecisi: siddet kisa sure FadeDip'e iner, dipte golge degisir, sonra eski siddete doner.
void UIsikButcesi::FadeIsle(float DeltaTime)
{
	for (FKayit& K : Kayitlar)
	{
		if (!K.bFadeSurer)
		{
			continue;
		}
		ULightComponent* L = K.Isik.Get();
		if (!L)
		{
			K.bFadeSurer = false;
			continue;
		}
		{
			float EH = 0.f;
			if (GorevElektrikHedefOku(L, EH) && !GorevElektrikVarMi(GetWorld()))
			{
				K.bFadeSurer = false;   // elektrik yok/kesik: gölge geçişi ışığı geri açmasın (gölge durumu yine de uygulanır)
				L->SetCastShadows(K.bFadeHedefGolge);
				continue;
			}
		}
		K.FadeZaman += DeltaTime;
		float Carpan = 1.f;
		if (K.FadeZaman < FadeAsagi)
		{
			Carpan = FMath::Lerp(1.f, FadeDip, K.FadeZaman / FadeAsagi);
		}
		else
		{
			if (!K.bFadeGolgeUygulandi)
			{
				K.bFadeGolgeUygulandi = true;
				L->SetCastShadows(K.bFadeHedefGolge);
			}
			const float T = (K.FadeZaman - FadeAsagi) / FadeYukari;
			Carpan = FMath::Lerp(FadeDip, 1.f, FMath::Clamp(T, 0.f, 1.f));
			if (T >= 1.f)
			{
				K.bFadeSurer = false;
				L->SetIntensity(K.FadeBaz * KorkuIsikCarpani(L, false));
				continue;
			}
		}
		L->SetIntensity(K.FadeBaz * Carpan * KorkuIsikCarpani(L, false));
	}
}

void UIsikButcesi::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	GorunurIsle(GetWorld(), DeltaTime);

	if (CVarIsikButcesi.GetValueOnGameThread() == 0)
	{
		if (Kayitlar.Num() > 0)
		{
			HepsiniEskiHaleGetir();
		}
		return;
	}

	FadeIsle(DeltaTime);

	TaramaKalan -= DeltaTime;
	if (TaramaKalan <= 0.f)
	{
		TaramaKalan = TaramaAraligi;
		IsiklariTara();
	}

	KararKalan -= DeltaTime;
	if (KararKalan > 0.f)
	{
		return;
	}
	KararKalan = KararAraligi;

	// Yerel oyuncuların kamera konumları (bölünmüş ekran / co-op için hepsi).
	TArray<FVector> Gozler;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		if (PC && PC->IsLocalController())
		{
			FVector Konum; FRotator Donus;
			PC->GetPlayerViewPoint(Konum, Donus);
			Gozler.Add(Konum);
		}
	}
	if (Gozler.Num() == 0)
	{
		return;
	}

	Kayitlar.RemoveAll([](const FKayit& K) { return !K.Isik.IsValid(); });

	// --- 1) ODA ELEME: oyuncunun odası + N kapı ötesi açık kalır ---
	bool bEleme = CVarOdaEleme.GetValueOnGameThread() != 0;
	TSet<int32> IzinliBolgeler;
	if (bEleme)
	{
		const UMahzenHaritaAltSistemi* Harita = GetWorld()->GetSubsystem<UMahzenHaritaAltSistemi>();
		if (!Harita || !Harita->Hazir())
		{
			bEleme = false;
		}
		else
		{
			const int32 Atlama = FMath::Clamp(CVarOdaAtlama.GetValueOnGameThread(), 0, 4);
			for (const FVector& G : Gozler)
			{
				const int32 Oda = Harita->BolgeNo(G);
				if (Oda == INDEX_NONE)
				{
					bEleme = false;   // oyuncunun odası bilinmiyor: hiçbir şeyi karartma
					break;
				}
				TArray<int32> Sinir = { Oda };
				IzinliBolgeler.Add(Oda);
				for (int32 Adim = 0; Adim < Atlama; ++Adim)
				{
					TArray<int32> Yeni;
					for (const int32 B : Sinir)
					{
						TArray<int32> Komsular;
						Harita->KomsuBolgeler(B, Komsular);
						for (const int32 Komsu : Komsular)
						{
							bool bZatenVar = false;
							IzinliBolgeler.Add(Komsu, &bZatenVar);
							if (!bZatenVar)
							{
								Yeni.Add(Komsu);
							}
						}
					}
					Sinir = MoveTemp(Yeni);
				}
			}
		}
	}

	// Oyuncunun bulundugu odalar: golge hakkinda once bu odalardaki isiklar, sonra mesafe.
	TSet<int32> OyuncuOdalari;
	{
		const UMahzenHaritaAltSistemi* HaritaOda = GetWorld()->GetSubsystem<UMahzenHaritaAltSistemi>();
		if (HaritaOda && HaritaOda->Hazir())
		{
			for (const FVector& G : Gozler)
			{
				const int32 Oda = HaritaOda->BolgeNo(G);
				if (Oda != INDEX_NONE)
				{
					OyuncuOdalari.Add(Oda);
				}
			}
		}
	}

	struct FAday { int32 Indeks; float Mesafe; bool bOda; };
	TArray<FAday> Adaylar;

	for (int32 i = 0; i < Kayitlar.Num(); ++i)
	{
		FKayit& K = Kayitlar[i];
		ULightComponent* L = K.Isik.Get();

		const bool bIzinli = !bEleme || K.Bolge == INDEX_NONE || IzinliBolgeler.Contains(K.Bolge);
		if (!bIzinli)
		{
			// Kapat (bir titreşim betiği geri açtıysa tekrar kapat).
			if (L->IsVisible())
			{
				L->SetVisibility(false);
				K.bBiziKapattik = true;
			}
			continue;
		}
		if (K.bBiziKapattik)
		{
			L->SetVisibility(true);
			K.bBiziKapattik = false;
		}

		if (!K.bOzgunGolge)
		{
			continue;   // özgünde gölgesiz olanlar zaten ucuz
		}
		float En = TNumericLimits<float>::Max();
		for (const FVector& G : Gozler)
		{
			En = FMath::Min(En, FVector::Dist(G, L->GetComponentLocation()));
		}
		Adaylar.Add({ i, En, K.Bolge != INDEX_NONE && OyuncuOdalari.Contains(K.Bolge) });
	}

	// --- 2) GÖLGE BÜTÇESİ: açık kalanlar arasında en yakın N ışık gölge atar ---
	const float Menzil = CVarIsikMenzil.GetValueOnGameThread();
	const int32 Maks = FMath::Max(0, CVarIsikMaks.GetValueOnGameThread());
	// Oyuncu odasindaki isiklar once, sonra mesafeye gore.
	Adaylar.Sort([](const FAday& A, const FAday& B)
	{
		if (A.bOda != B.bOda)
		{
			return A.bOda;
		}
		return A.Mesafe < B.Mesafe;
	});

	const float Simdi = GetWorld()->GetTimeSeconds();

	// Istenen kume: siralamada ilk Maks (ve menzil icinde). Gecisler fade ile yapilir.
	TSet<int32> Istenen;
	for (int32 Sira = 0; Sira < Adaylar.Num(); ++Sira)
	{
		const FKayit& K = Kayitlar[Adaylar[Sira].Indeks];
		const float Sinir = K.bGolgeAcik ? Menzil * Histerezis : Menzil;
		if (Sira < Maks && Adaylar[Sira].Mesafe <= Sinir)
		{
			Istenen.Add(Adaylar[Sira].Indeks);
		}
	}

	// 1) Kapanacaklar (en az TutmaSuresi acik kalmis olmali: yanip sonmeyi onler). Hedef durumda sayim hep <= Maks kalir.
	int32 AcikSayisi = 0;
	for (const FAday& A : Adaylar)
	{
		FKayit& K = Kayitlar[A.Indeks];
		if (K.bGolgeAcik && !Istenen.Contains(A.Indeks) && !K.bFadeSurer && Simdi - K.SonDegisim >= TutmaSuresi)
		{
			K.bGolgeAcik = false;
			if (K.SonDegisim < -50.f)
			{
				// Ilk karar (oyun/harita acilisi): hepsi ayni anda kisilmasin diye fade'siz hemen uygula.
				K.Isik->SetCastShadows(false);
				K.SonDegisim = Simdi;
			}
			else
			{
				K.bFadeSurer = true; K.bFadeHedefGolge = false; K.bFadeGolgeUygulandi = false;
				K.FadeZaman = 0.f; K.FadeBaz = IsikTabani(K.Isik.Get()); K.SonDegisim = Simdi;
			}
		}
		if (K.bGolgeAcik)
		{
			++AcikSayisi;
		}
	}
	// Menzil disina cikmis ama aday listesinde olmayan (oda elemesiyle kapanmis vb.) acik isiklar da sayima girer.
	for (int32 i = 0; i < Kayitlar.Num(); ++i)
	{
		const FKayit& K = Kayitlar[i];
		bool bAdayda = false;
		for (const FAday& A : Adaylar)
		{
			if (A.Indeks == i) { bAdayda = true; break; }
		}
		if (!bAdayda && K.bGolgeAcik && K.bOzgunGolge)
		{
			++AcikSayisi;
		}
	}

	// 2) Acilacaklar: yalnizca bos hak varsa (Maks hic asilmaz).
	for (const FAday& A : Adaylar)
	{
		FKayit& K = Kayitlar[A.Indeks];
		if (!K.bGolgeAcik && Istenen.Contains(A.Indeks) && !K.bFadeSurer && AcikSayisi < Maks && Simdi - K.SonDegisim >= TutmaSuresi)
		{
			K.bGolgeAcik = true;
			K.bFadeSurer = true; K.bFadeHedefGolge = true; K.bFadeGolgeUygulandi = false;
			K.FadeZaman = 0.f; K.FadeBaz = IsikTabani(K.Isik.Get()); K.SonDegisim = Simdi;
			++AcikSayisi;
		}
	}
}