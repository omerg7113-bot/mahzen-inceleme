#include "TestRehberi.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Components/BoxComponent.h"
#include "EtkilesimIpucuHUD.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Widgets/SViewport.h"
#include "InputCoreTypes.h"
#include "KarakolDava.h"
#include "KasetIzleyici.h"
bool SelimSahnesi(const UWorld* W);   // SelimGiris.cpp
#include "MahzenAyar.h"
#include "MahzenHarita.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "OyunSonu.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "UObject/UnrealType.h"
#include "Widgets/SLeafWidget.h"

static TAutoConsoleVariable<int32> CVarTestRehberi(TEXT("mahzen.TestRehberi"), 1, TEXT("Yalniz editorde: 1 siradaki test adimini gosterir, 0 kapali. Home tusu gizler/gosterir."));

#if !UE_BUILD_SHIPPING
static FAutoConsoleCommandWithWorld GRehberAtla(TEXT("mahzen.RehberAtla"), TEXT("Oyuncuyu test rehberinin siradaki hedefine tasir."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* W) { if (UTestRehberi* R = W ? W->GetSubsystem<UTestRehberi>() : nullptr) { R->HedefeAtla(); } }));
static FAutoConsoleCommand GRehberKare(TEXT("mahzen.RehberKare"), TEXT("Oyun gorunumunu arayuzle birlikte Saved/Karakol/rehber altina kaydeder."),
	FConsoleCommandDelegate::CreateLambda([]()
	{
		const TSharedPtr<SViewport> V = GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetGameViewportWidget() : nullptr;
		TArray<FColor> Renk;
		FIntVector Boy;
		if (!V.IsValid() || !FSlateApplication::Get().TakeScreenshot(V.ToSharedRef(), Renk, Boy)) { UE_LOG(LogTemp, Warning, TEXT("RehberKare: alinamadi")); return; }
		for (FColor& C : Renk) { C.A = 255; }
		TArray64<uint8> Png;
		FImageUtils::PNGCompressImageArray(Boy.X, Boy.Y, Renk, Png);
		const FString Yol = FPaths::ProjectSavedDir() / FString::Printf(TEXT("Karakol/rehber/%s.png"), *FDateTime::Now().ToString());
		UE_LOG(LogTemp, Log, TEXT("RehberKare: %d %s"), FFileHelper::SaveArrayToFile(Png, *Yol) ? 1 : 0, *Yol);
	}));
#endif

namespace
{
	FString RehberSade(const FString& S) { return S.TrimStartAndEnd().ToLower(); }

	FString RehberMetin(const AActor* A, const TCHAR* Ad)
	{
		const FStrProperty* P = A ? FindFProperty<FStrProperty>(A->GetClass(), Ad) : nullptr;
		return P ? P->GetPropertyValue_InContainer(A) : FString();
	}

	bool RehberBool(const AActor* A, const TCHAR* Ad)
	{
		const FBoolProperty* P = A ? FindFProperty<FBoolProperty>(A->GetClass(), Ad) : nullptr;
		return P && P->GetPropertyValue_InContainer(A);
	}

	void RehberCanta(const APawn* P, TSet<FString>& Out)
	{
		const FArrayProperty* D = FindFProperty<FArrayProperty>(P->GetClass(), TEXT("anahtarcantası"));
		const FStrProperty* Ic = D ? CastField<FStrProperty>(D->Inner) : nullptr;
		if (!Ic) { return; }
		FScriptArrayHelper H(D, D->ContainerPtrToValuePtr<void>(P));
		for (int32 i = 0; i < H.Num(); ++i) { Out.Add(RehberSade(Ic->GetPropertyValue(H.GetRawPtr(i)))); }
	}

	struct FRehberOda { FString Ad; FVector Yer = FVector::ZeroVector; FBox Kutu; int32 Bolge = INDEX_NONE; };
	bool GRehberAnomali = false;   // olayları rehber mi kapattı
	FString GRehberSecili;
	FString GRehberKisa;    // hedefte yapılacak iş: "anahtarı al [E]"
	FString GRehberKomut;   // şu an yapılacak tek hareket
	FString GRehberEtiket;  // işaretin altındaki yazı
	TArray<FRehberOda> GRehberOda;   // görevi olmayan haritaların odaları; oyun kapanınca boşalır

	/** Harita "2. kat koridoru" der; sayım en alttan başladığı için Karakol'da bu zemin kattır. Oyuncunun anlayacağı ada çevirir. */
	FString RehberYer(const UMahzenHaritaAltSistemi* H, int32 Bolge)
	{
		for (const FRehberOda& O : GRehberOda) { if (O.Bolge == Bolge) { return O.Ad; } }
		FString S = H->BolgeAdi(Bolge);
		const FString Ad = UWorld::RemovePIEPrefix(H->GetWorld()->GetName());
		const bool bBodrum = Ad == TEXT("Karakol") || Ad == TEXT("Otel");
		S.ReplaceInline(TEXT("1. kat "), bBodrum ? TEXT("Bodrum ") : TEXT("Zemin kat "));
		S.ReplaceInline(TEXT("2. kat "), bBodrum ? TEXT("Zemin kat ") : TEXT("Üst kat "));
		S.ReplaceInline(TEXT("3. kat "), TEXT("Üst kat "));
		return S;
	}

	FString RehberTus(const TCHAR* Eylem) { return UMahzenAyar::TusOku(FName(Eylem)).GetDisplayName().ToString(); }

}

// ---------------------------------------------------------------- ekran
class SRehberEkrani : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SRehberEkrani) {}
	SLATE_END_ARGS()
	void Construct(const FArguments&) {}

	FString Baslik, Is, Yol, Beklenen, IsaretYazi;
	FVector2f IsaretOran = FVector2f(0.5f, 0.5f);   // görünüm penceresine oran
	bool bIsaret = false;

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(10, 10); }

	virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 L, const FWidgetStyle&, bool) const override
	{
		if (Is.IsEmpty() || EtkilesimIpucuYardim::MenuAcik(GWorld)) { return L; }
		const FVector2f S = G.GetLocalSize();
		const FSlateBrush* B = FCoreStyle::Get().GetBrush("WhiteBrush");
		const TSharedRef<FSlateFontMeasure> M = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
		const FSlateFontInfo Kucuk = FCoreStyle::GetDefaultFontStyle("Regular", 15);
		const FSlateFontInfo Orta = FCoreStyle::GetDefaultFontStyle("Bold", 17);
		const FSlateFontInfo Buyuk = FCoreStyle::GetDefaultFontStyle("Bold", 26);
		const float Genis = 760.f;

		struct FSatir { FString T; const FSlateFontInfo* F; FLinearColor C; };
		TArray<FSatir> Satirlar;
		auto Ekle = [&](const FString& T, const FSlateFontInfo& F, const FLinearColor& C)
		{
			TArray<FString> Kelime;
			T.ParseIntoArray(Kelime, TEXT(" "));
			FString Su;
			for (const FString& K : Kelime)
			{
				const FString Yeni = Su.IsEmpty() ? K : Su + TEXT(" ") + K;
				if (!Su.IsEmpty() && M->Measure(Yeni, F).X > Genis) { Satirlar.Add({ Su, &F, C }); Su = K; }
				else { Su = Yeni; }
			}
			if (!Su.IsEmpty()) { Satirlar.Add({ Su, &F, C }); }
		};
		Ekle(Baslik, Kucuk, FLinearColor(0.55f, 0.55f, 0.5f));
		Ekle(Is, Buyuk, FLinearColor(1.f, 0.95f, 0.82f));
		Ekle(Yol, Kucuk, FLinearColor(0.8f, 0.8f, 0.75f));
		Ekle(Beklenen, Kucuk, FLinearColor(0.5f, 0.75f, 0.5f));
		float Boy = 0.f;
		for (const FSatir& R : Satirlar) { Boy += M->Measure(R.T, *R.F).Y + 4.f; }
		const FVector2f K0((S.X - Genis - 28.f) * 0.5f, 26.f);
		FSlateDrawElement::MakeBox(Out, L++, G.ToPaintGeometry(FVector2f(Genis + 28.f, Boy + 20.f), FSlateLayoutTransform(K0)), B, ESlateDrawEffect::None, FLinearColor(0.f, 0.f, 0.f, 0.88f));
		float Y = K0.Y + 10.f;
		for (const FSatir& R : Satirlar)
		{
			const FVector2f Z = FVector2f(M->Measure(R.T, *R.F));
			FSlateDrawElement::MakeText(Out, L, G.ToPaintGeometry(Z, FSlateLayoutTransform(FVector2f(K0.X + 14.f + (Genis - Z.X) * 0.5f, Y))), R.T, *R.F, ESlateDrawEffect::None, R.C);
			Y += Z.Y + 4.f;
		}
		++L;
		if (bIsaret)
		{
			const FVector2f P = S * IsaretOran;
			const FLinearColor Renk(1.f, 0.78f, 0.25f, 0.95f);
			const float R = 30.f + 7.f * FMath::Sin(static_cast<float>(FMath::Fmod(FPlatformTime::Seconds() * 5.0, 2.0 * PI)));
			TArray<FVector2f> Halka;
			for (int32 i = 0; i <= 32; ++i) { const float A = 2.f * PI * i / 32.f; Halka.Add(P + FVector2f(FMath::Cos(A), FMath::Sin(A)) * R); }
			FSlateDrawElement::MakeLines(Out, L++, G.ToPaintGeometry(), Halka, ESlateDrawEffect::None, FLinearColor(0.f, 0.f, 0.f, 0.7f), true, 8.f);
			FSlateDrawElement::MakeLines(Out, L++, G.ToPaintGeometry(), Halka, ESlateDrawEffect::None, Renk, true, 4.f);
			const FVector2f Z = FVector2f(M->Measure(IsaretYazi, Orta));
			const FVector2f T(FMath::Clamp(P.X - Z.X * 0.5f, 6.f, S.X - Z.X - 6.f), P.Y + 42.f);
			FSlateDrawElement::MakeText(Out, L++, G.ToPaintGeometry(Z, FSlateLayoutTransform(T + FVector2f(1.f, 1.f))), IsaretYazi, Orta, ESlateDrawEffect::None, FLinearColor::Black);
			FSlateDrawElement::MakeText(Out, L++, G.ToPaintGeometry(Z, FSlateLayoutTransform(T)), IsaretYazi, Orta, ESlateDrawEffect::None, Renk);
		}
		return L;
	}
};

// ---------------------------------------------------------------- alt sistem
bool UTestRehberi::ShouldCreateSubsystem(UObject* Outer) const
{
#if WITH_EDITOR
	const UWorld* W = Cast<UWorld>(Outer);
	if (!W || !W->IsGameWorld() || !Super::ShouldCreateSubsystem(Outer)) { return false; }
	const FString Ad = UWorld::RemovePIEPrefix(W->GetName());
	return Ad == TEXT("Karakol") || Ad == TEXT("Mezbaha") || Ad == TEXT("YatiliOkul") || Ad == TEXT("Otel");
#else
	return false;
#endif
}

TStatId UTestRehberi::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(UTestRehberi, STATGROUP_Tickables); }

void UTestRehberi::Kapat()
{
	if (Ekran.IsValid() && GEngine && GEngine->GameViewport) { GEngine->GameViewport->RemoveViewportWidgetContent(Ekran.ToSharedRef()); }
	Ekran.Reset();
}

void UTestRehberi::Deinitialize()
{
	Kapat();
	GRehberOda.Reset();
	GRehberSecili.Reset();
	if (GRehberAnomali)
	{
		GRehberAnomali = false;
		if (IConsoleVariable* A = IConsoleManager::Get().FindConsoleVariable(TEXT("mahzen.Anomali"))) { A->SetWithCurrentPriority(1); }
	}
	Super::Deinitialize();
}

bool UTestRehberi::KapiGecilir(int32 No, const TSet<FString>& Anahtarlar) const
{
	const FMahzenKapiKaydi& K = GetWorld()->GetSubsystem<UMahzenHaritaAltSistemi>()->KapiListesi[No];
	const AActor* A = K.Aktor.Get();
	const FString Gerek = A ? RehberMetin(A, TEXT("gerekenanahtar")) : FString();   // Karakol anahtarları her oyunda yeniden yazar
	if (!A || Gerek.TrimStartAndEnd().IsEmpty()) { return true; }
	const bool bAcik = !RehberBool(A, TEXT("bMuhurlenmis")) && (RehberBool(A, TEXT("bKilidiAcildi")) || RehberBool(A, TEXT("TestModu_KilitsizAc")));
	return bAcik || Anahtarlar.Contains(RehberSade(Gerek));
}

bool UTestRehberi::Hesapla(APlayerController* PC, APawn* P, FAdim& Out)
{
	UWorld* W = GetWorld();
	UMahzenHaritaAltSistemi* H = W->GetSubsystem<UMahzenHaritaAltSistemi>();
	if (!H || !H->Hazir()) { return false; }
	const int32 Simdi = H->BolgeNo(P->GetActorLocation());
	if (Simdi != INDEX_NONE)
	{
		if (BaslangicBolge == INDEX_NONE) { BaslangicBolge = Simdi; }
		Gezilen.Add(RehberYer(H, Simdi));
	}
	if (BaslangicBolge == INDEX_NONE) { return false; }
	Elde.Reset();
	RehberCanta(P, Elde);

	// Yerdeki anahtarlar.
	TMap<FString, AActor*> Yerde;
	for (TActorIterator<AActor> It(W); It; ++It)
	{
		const FString S = It->GetClass()->GetName();
		if (It->IsHidden() || !(S.StartsWith(TEXT("bm_key")) || S.StartsWith(TEXT("neckale")))) { continue; }
		const FString Ad = RehberSade(RehberMetin(*It, TEXT("anahtarısmı")));
		if (!Ad.IsEmpty() && !Ad.Contains(TEXT("mühr"))) { Yerde.Add(Ad, *It); }
	}

	// İleri çözüm: başlangıçtan açılabilen bölgeler; her bölgeye ilk hangi kapıdan, hangi anahtarla girildiği.
	struct FGiris { int32 Onceki = INDEX_NONE; FString Anahtar; };
	TMap<int32, FGiris> Giris;
	Giris.Add(BaslangicBolge);
	if (Simdi != INDEX_NONE) { Giris.FindOrAdd(Simdi); }
	TSet<FString> Hepsi = Elde;
	for (bool bDegisti = true; bDegisti;)
	{
		bDegisti = false;
		for (int32 i = 0; i < H->KapiListesi.Num(); ++i)
		{
			const FMahzenKapiKaydi& K = H->KapiListesi[i];
			if (K.BolgeA == INDEX_NONE || K.BolgeB == INDEX_NONE || Giris.Contains(K.BolgeA) == Giris.Contains(K.BolgeB) || !KapiGecilir(i, Hepsi)) { continue; }
			FGiris Y;
			Y.Onceki = Giris.Contains(K.BolgeA) ? K.BolgeA : K.BolgeB;
			if (!KapiGecilir(i, Elde)) { Y.Anahtar = RehberSade(K.Anahtar); }
			Giris.Add(Y.Onceki == K.BolgeA ? K.BolgeB : K.BolgeA, Y);
			bDegisti = true;
		}
		if (bDegisti) { continue; }
		for (const TPair<FString, AActor*>& A : Yerde)
		{
			if (!Hepsi.Contains(A.Key) && Giris.Contains(H->BolgeNo(A.Value->GetActorLocation()))) { Hepsi.Add(A.Key); bDegisti = true; }
		}
	}
	// Bölgeye varmak için gereken İLK anahtar (boşsa yol açık) ve toplam kilit sayısı.
	auto IlkAnahtar = [&](int32 Hedef, int32& Kilit) -> FString
	{
		FString Son;
		Kilit = 0;
		for (int32 Tur = 0; Tur < 64; ++Tur)
		{
			FString Ilk;
			for (int32 B = Hedef; B != INDEX_NONE && Giris.Contains(B); B = Giris[B].Onceki) { if (!Giris[B].Anahtar.IsEmpty()) { Ilk = Giris[B].Anahtar; } }
			if (Ilk.IsEmpty() || !Yerde.Contains(Ilk)) { break; }
			Son = Ilk;
			++Kilit;
			Hedef = H->BolgeNo(Yerde[Ilk]->GetActorLocation());
		}
		return Son;
	};
	// Hedefe git; yol kilitliyse önce anahtarı al.
	auto Ayarla = [&](const FString& Kisa, const FString& Is, const FString& Beklenen, const FVector& Yer, int32 Bolge)
	{
		GRehberKisa = Kisa;
		int32 Kilit = 0;
		const FString A = IlkAnahtar(Bolge, Kilit);
		if (A.IsEmpty())
		{
			Out.Is = Is; Out.Beklenen = Beklenen; Out.Yer = Yer; Out.Bolge = Bolge;
		}
		else
		{
			AActor* E = Yerde[A];
			GRehberKisa = FString::Printf(TEXT("anahtarı al [%s]"), *RehberTus(TEXT("Etkilesim")));
			Out.Yer = E->GetActorLocation();
			Out.Bolge = H->BolgeNo(Out.Yer);
			Out.Is = FString::Printf(TEXT("%s: \"%s\" al [%s]"), *RehberYer(H, Out.Bolge), *RehberMetin(E, TEXT("anahtarısmı")), *RehberTus(TEXT("Etkilesim")));
			Out.Beklenen = FString::Printf(TEXT("Anahtar çantaya girmeli. Bunu %s için topluyorsun."), *RehberYer(H, Bolge));
		}
		Out.bHedef = true;
		return true;
	};

	if (const AKarakolDava* D = AKarakolDava::Bul(W))
	{
		if (!D->Hazir()) { return false; }
		if (D->Bindi(P))
		{
			Out.Is = TEXT("Arabada bekle");
			Out.Beklenen = TEXT("6 saniye sonra motor çalışıp kaçış ekranı gelmeli.");
			return true;
		}
		FKarAdim A;
		if (!D->Siradaki(P, A)) { Out.Is = TEXT("HATA: yapılacak iş kalmadı ama oyun bitmedi"); Out.Beklenen = TEXT("Bu bir oyun hatası, bana bildir."); return true; }
		const FString F = FString::Printf(TEXT(" [%s]"), *RehberTus(TEXT("NotKapi")));
		int32 B = H->BolgeNo(A.Yer);
		if (A.No == 30 && B == INDEX_NONE) { B = H->BolgeNo(A.Yer + FVector(-D->ArabaYari.X - 90.0, 0.0, 0.0)); }
		// Duvara ya da rafa denk gelen yerlerde bölge bulunamayabilir: odanın içinden dene.
		for (int32 i = 0; i < 16 && B == INDEX_NONE; ++i) { const double a = i * PI / 4, u = i < 8 ? 60.0 : 110.0; B = H->BolgeNo(A.Yer + FVector(FMath::Cos(a) * u, FMath::Sin(a) * u, 0.0)); }
		return Ayarla(A.Kisa + F, A.Is + F, A.Beklenen, A.Yer, B);
	}

	// Görevi olmayan harita: bütün odaları gezdir.
	// Bu haritalarda oda işareti yok: oda adı ve yeri zemin parçasından ("KK_Zemin_Mutfak"; "K " ile başlayan koridordur).
#if WITH_EDITOR
	if (GRehberOda.Num() == 0)
	{
		for (TActorIterator<AActor> It(W); It; ++It)
		{
			FString Ad = It->GetActorLabel();
			if (!Ad.RemoveFromStart(TEXT("KK_Zemin_")) || Ad.StartsWith(TEXT("K ")) || Ad.Contains(TEXT("avlu"))) { continue; }
			const FBox Kutu = It->GetComponentsBoundingBox(true);
			const FVector Orta = Kutu.GetCenter();
			FRehberOda O;
			double EnYakin = MAX_dbl;
			for (int32 k = 0; k < H->KatZ.Num(); ++k)
			{
				if (FMath::Abs(H->KatZ[k] - Kutu.Max.Z) > 120.0) { continue; }
				for (int32 x = 0; x < H->NX; ++x)
				{
					for (int32 y = 0; y < H->NY; ++y)
					{
						const FVector Y(H->Kose.X + x * H->Adim, H->Kose.Y + y * H->Adim, H->KatZ[k]);
						if (Y.X < Kutu.Min.X || Y.X > Kutu.Max.X || Y.Y < Kutu.Min.Y || Y.Y > Kutu.Max.Y || H->HucreBolgesi(k, x, y) == INDEX_NONE) { continue; }
						const double U = FVector::DistSquared2D(Y, Orta);
						if (U < EnYakin) { EnYakin = U; O.Yer = Y; O.Bolge = H->HucreBolgesi(k, x, y); }
					}
				}
			}
			if (O.Bolge == INDEX_NONE) { continue; }
			O.Ad = Ad;
			O.Kutu = Kutu.ExpandBy(FVector(0.0, 0.0, 200.0));
			GRehberOda.Add(O);
		}
		// Bu haritalarda merdiven işareti de yok: aynı addaki merdiven parçalarını ("Merdiven A bodrum / A / A üst") kat kat bağla.
		TMap<FString, TArray<FRehberOda>> Merdiven;
		for (const FRehberOda& O : GRehberOda)
		{
			FString Ad = O.Ad;
			if (!Ad.StartsWith(TEXT("Merdiven"))) { continue; }
			for (const TCHAR* Ek : { TEXT(" bodrum"), TEXT(" alt"), TEXT(" üst") }) { Ad.RemoveFromEnd(Ek); }
			Merdiven.FindOrAdd(Ad).Add(O);
		}
		int32 Bagli = 0;
		for (TPair<FString, TArray<FRehberOda>>& M : Merdiven)
		{
			M.Value.Sort([](const FRehberOda& A, const FRehberOda& B) { return A.Yer.Z < B.Yer.Z; });
			for (int32 i = 1; i < M.Value.Num(); ++i)
			{
				FMahzenKapiKaydi Bag;   // aktörsüz = serbest geçiş
				Bag.BolgeA = M.Value[i - 1].Bolge;
				Bag.BolgeB = M.Value[i].Bolge;
				if (Bag.BolgeA != Bag.BolgeB) { H->KapiListesi.Add(Bag); ++Bagli; }
			}
		}
		// Merdiven ve asansör gezilecek oda değil, geçiş yeri.
		GRehberOda.RemoveAll([](const FRehberOda& O) { return O.Ad.StartsWith(TEXT("Merdiven")) || O.Ad.StartsWith(TEXT("Asansör")); });
		UE_LOG(LogTemp, Log, TEXT("Rehber: %d merdiven bagi"), Bagli);
		GRehberOda.Sort([](const FRehberOda& A, const FRehberOda& B) { return A.Ad < B.Ad; });
		UE_LOG(LogTemp, Log, TEXT("Rehber: %d oda bulundu"), GRehberOda.Num());
	}
#endif
	for (const FRehberOda& O : GRehberOda) { if (O.Kutu.IsInsideOrOn(P->GetActorLocation())) { Gezilen.Add(O.Ad); } }
	int32 Sec = INDEX_NONE, Kaldi = 0;
	double EnIyi = MAX_dbl;
	for (int32 i = 0; i < GRehberOda.Num(); ++i)
	{
		const FRehberOda& O = GRehberOda[i];
		if (Gezilen.Contains(O.Ad)) { continue; }
		++Kaldi;
		int32 Kilit = 0;
		if (!Giris.Contains(O.Bolge)) { continue; }
		IlkAnahtar(O.Bolge, Kilit);
		// Önce az kilitli, sonra aynı kattaki, sonra yakın oda; seçilen oda gezilene kadar değişmez.
		const FVector Fark = O.Yer - P->GetActorLocation();
		const double Puan = O.Ad == GRehberSecili ? -1.0 : Kilit * 1e7 + (FMath::Abs(Fark.Z) > 220.0 ? 1e6 : 0.0) + Fark.Size2D();
		if (Puan < EnIyi) { EnIyi = Puan; Sec = i; }
	}
	GRehberSecili = Sec == INDEX_NONE ? FString() : GRehberOda[Sec].Ad;
	if (GRehberOda.Num() == 0) { Out.Is = TEXT("HATA: bu haritada oda bulunamadı"); return true; }
	if (Sec == INDEX_NONE)
	{
		Out.Is = Kaldi == 0 ? FString(TEXT("Bütün odaları gezdin, test bitti")) : FString::Printf(TEXT("HATA: %d yere giden yol yok"), Kaldi);
		Out.Beklenen = TEXT("Bu haritanın görevi henüz yapılmadı.");
		return true;
	}
	return Ayarla(TEXT("odaya bak"), FString::Printf(TEXT("Gez: %s (kalan yer: %d)"), *GRehberOda[Sec].Ad, Kaldi),
		TEXT("Görev yok, yalnız gezi: karanlık mı, garip duran eşya var mı bak."), GRehberOda[Sec].Yer, GRehberOda[Sec].Bolge);
}

/** Sıradaki kapı / hedef ve oraya giden yolda birkaç metre ilerideki nokta. */
void UTestRehberi::Isaretle(APlayerController* PC, APawn* P)
{
	UWorld* W = GetWorld();
	UMahzenHaritaAltSistemi* H = W->GetSubsystem<UMahzenHaritaAltSistemi>();
	const FVector Ben = P->GetActorLocation();
	const int32 Simdi = H->BolgeNo(Ben);
	FVector Nokta = Adim.Yer;
	Durak = TEXT("Hedef bu odada, sarı işarete git.");
	const AActor* KapiAktor = nullptr;
	GRehberKomut = TEXT("Sarı daireye git, ") + GRehberKisa;
	GRehberEtiket = GRehberKisa;

	if (Simdi != INDEX_NONE && Simdi != Adim.Bolge)
	{
		TMap<int32, int32> Kapi;   // bölge -> girilen kapı
		TMap<int32, int32> Once;
		TArray<int32> Sira = { Simdi };
		Once.Add(Simdi, INDEX_NONE);
		for (int32 s = 0; s < Sira.Num() && !Once.Contains(Adim.Bolge); ++s)
		{
			for (int32 i = 0; i < H->KapiListesi.Num(); ++i)
			{
				const FMahzenKapiKaydi& K = H->KapiListesi[i];
				const int32 Y = K.BolgeA == Sira[s] ? K.BolgeB : K.BolgeB == Sira[s] ? K.BolgeA : INDEX_NONE;
				if (Y == INDEX_NONE || Once.Contains(Y) || !KapiGecilir(i, Elde)) { continue; }
				Once.Add(Y, Sira[s]);
				Kapi.Add(Y, i);
				Sira.Add(Y);
			}
		}
		if (!Once.Contains(Adim.Bolge)) { Durak = TEXT("Yol bulunamadı."); }
		else
		{
			TArray<int32> Yol;
			for (int32 B = Adim.Bolge; B != Simdi; B = Once[B]) { Yol.Insert(B, 0); }
			Durak = TEXT("Merdivenden geç, sarı işareti izle.");
			GRehberKomut = Adim.Yer.Z > Ben.Z ? TEXT("Sarı daireyi izle, merdivenden çık") : TEXT("Sarı daireyi izle, merdivenden in");
			GRehberEtiket = TEXT("merdiven");
			for (int32 B : Yol)
			{
				const FMahzenKapiKaydi& K = H->KapiListesi[Kapi[B]];
				if (const AActor* A = K.Aktor.Get())
				{
					Nokta = A->GetComponentsBoundingBox(true).GetCenter();
					KapiAktor = A;
					if (B == Yol[0])
					{
						GRehberKomut = FString::Printf(TEXT("Sarı dairedeki kapıya git, aç ve geç [%s]"), *RehberTus(TEXT("NotKapi")));
						GRehberEtiket = FString::Printf(TEXT("kapıyı aç [%s]"), *RehberTus(TEXT("NotKapi")));
					}
					const bool bKilitli = !K.Anahtar.TrimStartAndEnd().IsEmpty() && !KapiGecilir(Kapi[B], TSet<FString>());
					Durak = FString::Printf(TEXT("%sSıradaki kapı: %s [%s]%s."), B == Yol[0] ? TEXT("") : TEXT("Merdivenden geç. "), *RehberYer(H, B), *RehberTus(TEXT("NotKapi")),
						bKilitli ? *FString::Printf(TEXT(", kilidi elindeki \"%s\" açar"), *K.Anahtar) : TEXT(""));
					break;
				}
			}
		}
	}
	const double Dz = Adim.Yer.Z - Ben.Z;
	if (FMath::Abs(Dz) > 220.0) { Durak += Dz > 0.0 ? TEXT(" Hedef üst katta.") : TEXT(" Hedef alt katta."); }

	// İşaret: yürüme yolunun 4 m ilerisi; yol yoksa doğrudan nokta.
	Isaret = Nokta;
	Uzaklik = static_cast<float>(FVector::Dist(Ben, Nokta)) / 100.f;
	{
		// Hedef görünüyorsa doğrudan üstünü göster; arada duvar varsa yürüme yolunun ilerisini.
		FVector Goz;
		FRotator Bakis;
		PC->GetPlayerViewPoint(Goz, Bakis);
		FHitResult V;
		const bool bEngel = W->LineTraceSingleByChannel(V, Goz, Nokta, ECC_Visibility, FCollisionQueryParams(SCENE_QUERY_STAT(RehberGor), false, P));
		if (Uzaklik < 2.5f || !bEngel || V.GetActor() == KapiAktor || FVector::Dist(V.ImpactPoint, Nokta) < 60.0) { return; }
		GRehberEtiket = TEXT("buraya yürü");
	}
	if (const UNavigationPath* Y = UNavigationSystemV1::FindPathToLocationSynchronously(W, Ben, Nokta, P))
	{
		if (Y->IsValid() && Y->PathPoints.Num() > 1)
		{
			Uzaklik = static_cast<float>(Y->GetPathLength()) / 100.f;
			double Kalan = 400.0;
			for (int32 i = 1; i < Y->PathPoints.Num(); ++i)
			{
				const double Uz = FVector::Dist(Y->PathPoints[i - 1], Y->PathPoints[i]);
				if (Uz >= Kalan) { Isaret = FMath::Lerp(Y->PathPoints[i - 1], Y->PathPoints[i], Kalan / Uz) + FVector(0.0, 0.0, 60.0); break; }
				Kalan -= Uz;
			}
		}
	}
}

void UTestRehberi::Tick(float Dt)
{
	Super::Tick(Dt);
	UWorld* W = GetWorld();
	if (KasetAcikMi() || SelimSahnesi(W)) { Kapat(); return; }
	APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
	APawn* P = PC ? PC->GetPawn() : nullptr;
	if (!P || !PC->IsLocalController() || CVarTestRehberi.GetValueOnGameThread() == 0 || UOyunSonu::Aktif()) { Kapat(); return; }
	// Işıkları söndüren olaylar test ederken yolu gizliyordu: rehber açıkken kapalı.
	if (IConsoleVariable* A = IConsoleManager::Get().FindConsoleVariable(TEXT("mahzen.Anomali"))) { if (!GRehberAnomali && A->GetInt() != 0) { GRehberAnomali = true; A->SetWithCurrentPriority(0); } }
	const bool bBasili = PC->IsInputKeyDown(EKeys::Home);
	if (bBasili && !bTusBasili) { bGizli = !bGizli; }
	bTusBasili = bBasili;

	Sayac -= Dt;
	if (Sayac <= 0.f)
	{
		Sayac = 0.3f;
		FAdim Yeni;
		if (!Hesapla(PC, P, Yeni)) { Yeni = FAdim(); }
		Adim = Yeni;
		if (Adim.bHedef) { Isaretle(PC, P); } else { Durak.Reset(); }
		// Sayaçlı yazılar (kaçış süresi) yeni adım sayılmaz.
		const FString Kisa = Adim.bHedef ? Adim.Is : Adim.Beklenen;
		if (!Kisa.IsEmpty() && Kisa != SonIs)
		{
			SonIs = Kisa;
			++AdimNo;
			UE_LOG(LogTemp, Log, TEXT("Rehber %d: %s | %s | %.0f m"), AdimNo, *Adim.Is, *Durak, Uzaklik);
		}
	}
	if (bGizli || Adim.Is.IsEmpty()) { Kapat(); return; }
	if (!Ekran.IsValid())
	{
		if (!GEngine || !GEngine->GameViewport || !FSlateApplication::IsInitialized()) { return; }
		SAssignNew(Ekran, SRehberEkrani).Visibility(EVisibility::HitTestInvisible);
		GEngine->GameViewport->AddViewportWidgetContent(Ekran.ToSharedRef(), 60);
	}
	const AKarakolDava* Dv = AKarakolDava::Bul(W);
	Ekran->Baslik = Dv && Dv->Hazir() ? FString::Printf(TEXT("Not %d/5   Eşya %d/4   Kâğıt %d/4   Kaset %d/4   Anahtar %d/11"), Dv->Sayi(EKarTur::Not), Dv->Sayi(EKarTur::Esya), Dv->Sayi(EKarTur::Kagit), Dv->Sayi(EKarTur::Kaset), Dv->Sayi(EKarTur::Anahtar))
		: FString(TEXT("Bu haritada görev henüz yok, yalnız gez."));
	Ekran->Is = Adim.bHedef ? GRehberKomut : Adim.Is;
	Ekran->Yol = Adim.bHedef ? FString::Printf(TEXT("Adım %d  -  %s"), AdimNo, *Adim.Is) : FString();
	Ekran->Beklenen.Reset();
	Ekran->bIsaret = Adim.bHedef;
	if (Adim.bHedef)
	{
		FVector Goz;
		FRotator Bakis;
		PC->GetPlayerViewPoint(Goz, Bakis);
		const double Aci = FRotator::NormalizeAxis((Isaret - Goz).Rotation().Yaw - Bakis.Yaw);
		int32 X = 0, Y = 0;
		PC->GetViewportSize(X, Y);
		FVector2D E;
		const bool bGorunur = X > 0 && Y > 0 && FMath::Abs(Aci) < 80.0 && PC->ProjectWorldLocationToScreen(Isaret, E, true);
		FVector2f O = bGorunur ? FVector2f(E.X / X, E.Y / Y) : FVector2f(Aci > 0.0 ? 1.f : 0.f, 0.5f);
		const bool bDisarida = O.X < 0.03f || O.X > 0.97f;
		Ekran->IsaretOran = FVector2f(FMath::Clamp(O.X, 0.03f, 0.97f), FMath::Clamp(O.Y, 0.08f, 0.88f));
		Ekran->IsaretYazi = !bDisarida ? FString::Printf(TEXT("%s  -  %.0f m"), *GRehberEtiket, Uzaklik) : FMath::Abs(Aci) > 135.0 ? FString(TEXT("arkanda")) : FString(Aci > 0.0 ? TEXT("sağa dön") : TEXT("sola dön"));
	}
}

void UTestRehberi::HedefeAtla()
{
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	APawn* P = PC ? PC->GetPawn() : nullptr;
	if (!P || !Adim.bHedef) { return; }
	// Hedefin çevresinde, onu gören ve sığan ilk yer.
	FCollisionQueryParams QP(SCENE_QUERY_STAT(RehberAtla), false, P);
	int32 Neden[4] = { 0, 0, 0, 0 };
	for (const double R : { 110.0, 150.0, 190.0, 75.0 })
	{
		for (int32 i = 0; i < 12; ++i)
		{
			const FVector Yan = Adim.Yer + FRotator(0.0, i * 30.0, 0.0).Vector() * R + FVector(0.0, 0.0, 60.0);
			FHitResult Z;
			if (!GetWorld()->LineTraceSingleByChannel(Z, Yan, Yan - FVector(0.0, 0.0, 400.0), ECC_Visibility, QP)) { ++Neden[0]; continue; }
			const FVector Yer = Z.ImpactPoint + FVector(0.0, 0.0, 100.0);
			const FVector Goz = Yer + FVector(0.0, 0.0, 60.0);
			if (GetWorld()->GetSubsystem<UMahzenHaritaAltSistemi>()->BolgeNo(Yer) != Adim.Bolge) { ++Neden[1]; continue; }
			if (GetWorld()->OverlapBlockingTestByChannel(Yer, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(34.f, 88.f), QP)) { ++Neden[2]; continue; }
			const FVector Hedef = Adim.Yer + FVector(0.0, 0.0, 8.0);
			if (GetWorld()->LineTraceSingleByChannel(Z, Goz, Hedef, ECC_Visibility, QP) && FVector::Dist(Z.ImpactPoint, Hedef) > (Adim.Is.Contains(TEXT("arabaya")) ? 240.0 : 45.0))   { ++Neden[3]; continue; }   // araba kendi gövdesinin arkasında kalır
			P->SetActorLocation(Yer, false, nullptr, ETeleportType::TeleportPhysics);
			PC->SetControlRotation((Hedef - Goz).Rotation());
			UE_LOG(LogTemp, Log, TEXT("RehberAtla: %s"), *Adim.Is);
			return;
		}
	}
	UE_LOG(LogTemp, Warning, TEXT("RehberAtla: yer bulunamadi (zemin %d, bolge %d, sigmaz %d, gormez %d), %s"), Neden[0], Neden[1], Neden[2], Neden[3], *Adim.Is);
}
