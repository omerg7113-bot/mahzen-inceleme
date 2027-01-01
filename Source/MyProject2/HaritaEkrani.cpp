#include "HaritaEkrani.h"
#include "EnvanterEkrani.h"

#include "MahzenHarita.h"
#include "GorevSistemi.h"
#include "OyunDurumu.h"

#include "Components/StaticMeshComponent.h"
#include "Components/ModelComponent.h"
#include "Materials/MaterialInterface.h"
#include "Engine/OverlapResult.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "GameFramework/GameStateBase.h"
#include "UObject/StrongObjectPtr.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/PlatformTime.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SLeafWidget.h"

namespace
{
	constexpr float GPanelGen = 1060.f;
	constexpr float GPanelYuk = 714.f;
	constexpr float Kenar = 40.f;
	constexpr float BaslikYuksekligi = 54.f;
		constexpr float AltCubuk = 66.f;

		// Parşömen paleti: sepya mürekkep, kömür grisi, kurumuş kan kırmızısı.
		const FLinearColor GMurekkepRengi = FLinearColor::FromSRGBColor(FColor(0x2A, 0x1A, 0x10));
		const FLinearColor GSolukMurekkep = FLinearColor::FromSRGBColor(FColor(0x6B, 0x5A, 0x4A));
		const FLinearColor GKagitHale(0.62f, 0.55f, 0.40f, 0.62f);
		const FLinearColor GKagitPlaka(0.70f, 0.62f, 0.45f, 0.94f);
		const FLinearColor GDuvarMurekkebi = FLinearColor::FromSRGBColor(FColor(0x3A, 0x26, 0x16));
		const FLinearColor GKanKirmizisi = FLinearColor::FromSRGBColor(FColor(0x8E, 0x1B, 0x14));

	/** Kat planındaki tek bir duvar parçası: dönük dikdörtgen (dünya ölçüsünde). */
	struct FDuvarParcasi
	{
		int32 Kat = 0;
		FVector2D Merkez = FVector2D::ZeroVector;   // dünya X,Y
		FVector2D Boyut = FVector2D::ZeroVector;    // yerel X,Y tam boyu (cm)
		float YawRad = 0.f;
			bool bMerdiven = false;   // merdiven bölgesinde: kısa çizgiler (basamak) atılır
	};

	/** Kapı: dünya X,Y merkez, yaprağın uzun ekseni; kilit durumu çizim anında okunur. */
		struct FKapi
		{
			int32 Kat = 0;
			FVector2D Merkez = FVector2D::ZeroVector;
			FVector2D Eksen = FVector2D(1.f, 0.f);
			float Genislik = 100.f;
			TWeakObjectPtr<AActor> Aktor;
		};

		struct FOdaYazisi
	{
		int32 Kat = 0;
		FVector2D Konum = FVector2D::ZeroVector;    // dünya X,Y
		FString Ad;
	};

	/** Bir odanın duvarlarına yaslanmış dikdörtgeni (dünya X,Y); envanter planı odayı bununla boyar. */
	struct FOdaKutusu
	{
		int32 Kat = 0;
		FString Kimlik;
		FBox2D Kutu = FBox2D(ForceInit);
	};

	// Envanter planı paleti
	const FLinearColor GPlanKemik = FLinearColor::FromSRGBColor(FColor(0xe6, 0xdd, 0xce));
	const FLinearColor GPlanSonuk = FLinearColor::FromSRGBColor(FColor(0x8f, 0x86, 0x7a));
	const FLinearColor GPlanDuvar = FLinearColor::FromSRGBColor(FColor(0x9c, 0x92, 0x83));
	const FLinearColor GPlanAmber = FLinearColor::FromSRGBColor(FColor(0xe9, 0xb2, 0x4c));
	const FLinearColor GPlanYesil = FLinearColor::FromSRGBColor(FColor(0x8f, 0xb9, 0x8f));
	const FLinearColor GPlanKan = FLinearColor::FromSRGBColor(FColor(0xc0, 0x30, 0x2a));
	const FLinearColor GPlanMavi = FLinearColor::FromSRGBColor(FColor(0x8f, 0xbc, 0xe6));

	/**
	 * Haritaya yalnız duvar girer. Duvarlar duvar kaplaması materyali kullanır
	 * (M_Duvar_KagitLambri, MI_Duvar_*, tuğla, duvar fayansı) ya da seviyenin BSP geometrisidir.
	 * Duvara bitişik mobilya/dolap/eşya bu materyalleri kullanmadığı için dışarıda kalır.
	 */
	bool DuvarBileseniMi(const UPrimitiveComponent* C)
	{
		if (!C)
		{
			return false;
		}
		if (C->IsA<UModelComponent>())
		{
			return true;
		}
		const AActor* A = C->GetOwner();
		if (A && A->GetClass()->GetName().StartsWith(TEXT("bp_kap")))
		{
			return false;
		}
		const int32 N = C->GetNumMaterials();
		for (int32 i = 0; i < N; ++i)
		{
			const UMaterialInterface* M = C->GetMaterial(i);
			if (!M) { continue; }
			const FString Ad = M->GetName();
			if (Ad.Contains(TEXT("Duvar")) || Ad.Contains(TEXT("Lambri")) || Ad.Contains(TEXT("Brick")) || Ad.Contains(TEXT("_W_Tiles")))
			{
				return true;
			}
		}
		return false;
	}

	[[maybe_unused]] bool DuvarAdiMi(const AActor* A)
	{
		const FString Ad = A->GetActorNameOrLabel();
		static const TCHAR* Dislanan[] = { TEXT("Dekor"), TEXT("Dk_"), TEXT("MA_"), TEXT("Gv_"), TEXT("Oda_"), TEXT("Merdiven_"), TEXT("Cube6") };
		for (const TCHAR* D : Dislanan)
		{
			if (Ad.StartsWith(D)) { return false; }
		}
#if WITH_EDITOR
		const FName Klasor = A->GetFolderPath();
#else
		const FName Klasor = NAME_None;
#endif
		if (!Klasor.IsNone())
		{
			const FString K = Klasor.ToString();
			if (K.Contains(TEXT("Dekor")) || K.Contains(TEXT("Merdiven")) || K.Contains(TEXT("DuvarKaplama")) || K.Contains(TEXT("Guvenlik")))
			{
				return false;
			}
		}
		return true;
	}

	/** Nesnenin bir özelliğini (String/Name/Text fark etmez) metne çevirir; yoksa boş. */
	FString KapiMetniOku(const UObject* Nesne, const TCHAR* Ad)
	{
		FString Sonuc;
		if (const FProperty* P = Nesne ? Nesne->GetClass()->FindPropertyByName(FName(Ad)) : nullptr)
		{
			P->ExportText_InContainer(0, Sonuc, Nesne, Nesne, nullptr, PPF_None);
		}
		return Sonuc;
	}

	// ---- 06.12 canlı harita: hangi oda kim tarafından mühürlendi (yerel gözlem; yeni UPROPERTY yok) ----
	struct FMuhurIzleme
	{
		TWeakObjectPtr<UWorld> Dunya;
		TSet<FString> Gorulen;
		TMap<FString, FString> Kim;   // "2. Kat Kütüphane mührü" -> oyuncu adı
		double SonTarama = -100.0;
		bool bIlk = true;
	};
	FMuhurIzleme& MuhurIzlemeDurumu() { static FMuhurIzleme D; return D; }

	FString MuhurKimi(const FString& MuhurAdi)
	{
		const FString* F = MuhurIzlemeDurumu().Kim.Find(MuhurAdi);
		return F ? *F : FString();
	}

	void MuhurTakipGuncelle(UWorld* W)
	{
		FMuhurIzleme& D = MuhurIzlemeDurumu();
		if (D.Dunya.Get() != W) { D = FMuhurIzleme(); D.Dunya = W; }
		const double Simdi = FPlatformTime::Seconds();
		if (Simdi - D.SonTarama < 0.5) { return; }
		D.SonTarama = Simdi;

		TArray<const APawn*> Oyuncular;
		for (TActorIterator<APawn> It(W); It; ++It)
		{
			const APlayerState* PS = It->GetPlayerState();
			if (PS && !PS->IsABot()) { Oyuncular.Add(*It); }
		}
		for (TActorIterator<AActor> It(W); It; ++It)
		{
			AActor* A = *It;
			if (!A->GetClass()->GetName().StartsWith(TEXT("bp_kap"))) { continue; }
			const FString Ad = KapiMetniOku(A, TEXT("GerekliMuhurAdi"));
			if (Ad.IsEmpty() || D.Gorulen.Contains(Ad)) { continue; }
			const FBoolProperty* BP = CastField<FBoolProperty>(A->GetClass()->FindPropertyByName(TEXT("bMuhurlenmis")));
			if (!BP || !BP->GetPropertyValue_InContainer(A)) { continue; }
			D.Gorulen.Add(Ad);
			if (D.bIlk) { continue; }   // ilk tarama: yüklemeden gelen mühür, kimin yaptığı bilinmiyor

			// en yakın oyuncu mühürleyendir
			const APawn* Yakin = nullptr;
			float EnKisa = FLT_MAX;
			for (const APawn* P : Oyuncular)
			{
				const float Uz = static_cast<float>(FVector::DistSquared(P->GetActorLocation(), A->GetActorLocation()));
				if (Uz < EnKisa) { EnKisa = Uz; Yakin = P; }
			}
			if (!Yakin || !Yakin->GetPlayerState()) { continue; }
			const FString Kim = Yakin->GetPlayerState()->GetPlayerName();
			D.Kim.Add(Ad, Kim);
			if (Oyuncular.Num() > 1)
			{
				if (AGorevYoneticisi* GY = AGorevYoneticisi::Bul(W))
				{
					FString Oda = Ad;
					Oda.RemoveFromEnd(TEXT(" mührü"));
					const int32 KatIx = Oda.Find(TEXT("Kat "), ESearchCase::IgnoreCase);
					if (KatIx != INDEX_NONE) { Oda = Oda.RightChop(KatIx + 4); }
					GY->YerelMesaj(FString::Printf(TEXT("%s, %s odasını lanetledi."), *Kim, *Oda), true);
				}
			}
		}
		D.bIlk = false;
	}

	class SHaritaPaneli : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SHaritaPaneli) {}
		SLATE_END_ARGS()

		void Construct(const FArguments& Args, UWorld* InDunya, UMahzenHaritaAltSistemi* InHarita)
		{
			Dunya = InDunya;
			Harita = InHarita;
			Nokta = FSlateRoundedBoxBrush(FLinearColor(0.75f, 0.04f, 0.04f, 1.f), 9.f);
			NoktaHalka = FSlateRoundedBoxBrush(FLinearColor(0.08f, 0.03f, 0.02f, 1.f), 12.f);
			MuhurHalka = FSlateRoundedBoxBrush(FLinearColor(GKanKirmizisi.R, GKanKirmizisi.G, GKanKirmizisi.B, 0.92f), 20.f, FLinearColor::FromSRGBColor(FColor(0xF2, 0xE6, 0xC8)), 3.f);
			NabizHalka = FSlateRoundedBoxBrush(FLinearColor::Transparent, 30.f, FLinearColor::White, 2.f);
			HaleFirca = FSlateRoundedBoxBrush(FLinearColor::White, 8.f);
			DiskFirca = FSlateRoundedBoxBrush(FLinearColor::White);
		}

		/** Ağır duvar taramasını önceden yapar (önbellek tüm panellerle paylaşılır). */
		void Onisle() const { if (Dunya) { Hazirla(); } }

		float PGen() const { return GPanelGen; }
		float PYuk() const { return GPanelYuk; }

		virtual FVector2D ComputeDesiredSize(float) const override
		{
			return FVector2D(PGen(), PYuk());
		}

		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geo, const FSlateRect& Kirp,
			FSlateWindowElementList& Liste, int32 Katman, const FWidgetStyle& Stil, bool bEtkin) const override
		{
			const FSlateBrush* Beyaz = FCoreStyle::Get().GetBrush("WhiteBrush");
			auto Yazi = [&](const FString& Metin, FVector2D Konum, int32 Boyut, const FLinearColor& Renk, int32 K, bool bOrtala)
			{
				const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Bold", Boyut);
				if (bOrtala)
				{
					const TSharedRef<FSlateFontMeasure> Olcu = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
					const FVector2D Olcum = Olcu->Measure(Metin, Font);
					Konum -= Olcum * 0.5f;
				}
				FSlateDrawElement::MakeText(Liste, K,
					Geo.ToPaintGeometry(FVector2f(400.f, 40.f), FSlateLayoutTransform(FVector2f(Konum))),
					Metin, Font, ESlateDrawEffect::None, Renk);
			};

			const FLinearColor MurekkepRengi = GMurekkepRengi;
			const FLinearColor SolukMurekkep = GSolukMurekkep;
			const FLinearColor KagitHale = GKagitHale;
			const FLinearColor KagitPlaka = GKagitPlaka;
			const FLinearColor DuvarMurekkebi = GDuvarMurekkebi;
			const FLinearColor KanKirmizisi = GKanKirmizisi;

			const FSlateBrush* ZeminFirca = ParsomenFircasi();
			const FLinearColor ZeminRenk = (ZeminFirca ? FLinearColor::White : FLinearColor(0.78f, 0.62f, 0.38f, 1.f));
				if (!ZeminFirca) { ZeminFirca = Beyaz; }

				int32 L = Katman;
			FSlateDrawElement::MakeBox(Liste, L++,
				Geo.ToPaintGeometry(FVector2f(PGen(), PYuk()), FSlateLayoutTransform()),
				ZeminFirca, ESlateDrawEffect::None, ZeminRenk);

			if (!Dunya)
			{
				return L;
			}
			Hazirla();

			if (Duvarlar.Num() == 0)
			{
				Yazi(TEXT("Kat planı bulunamadı"), FVector2D(PGen() * 0.5f, PYuk() * 0.5f), 16, FLinearColor::White, L++, true);
				return L;
			}

			// --- oyuncu ve kat --------------------------------------------------
			FVector Konum = FVector::ZeroVector;
			bool bOyuncuVar = false;
			if (APlayerController* PC = Dunya->GetFirstPlayerController())
			{
				if (const APawn* P = PC->GetPawn())
				{
					Konum = P->GetActorLocation();
					bOyuncuVar = true;
				}
			}
			int32 Kat = 0;
			float EnYakin = FLT_MAX;
			for (int32 K = 0; K < KatZ.Num(); ++K)
			{
				const float D = FMath::Abs(Konum.Z - KatZ[K]);
				if (D < EnYakin) { EnYakin = D; Kat = K; }
			}


				// başlık plakası: yarı saydam kâğıt yastığı, okunurluk için
			FSlateDrawElement::MakeBox(Liste, L++,
				Geo.ToPaintGeometry(FVector2f(116.f, 38.f), FSlateLayoutTransform(FVector2f(Kenar - 8.f, 10.f))),
				&HaleFirca, ESlateDrawEffect::None, KagitHale);
			Yazi(FString::Printf(TEXT("%d. KAT"), Kat + 1), FVector2D(Kenar, 14.f), 24, MurekkepRengi, L++, false);
			{
				// 06.12: tüm evdeki ilerleme (bütün katlar)
				const int32 Top = UMahzenHarita::ToplamMuhurSayisi(Dunya);
				if (Top > 0)
				{
					Yazi(FString::Printf(TEXT("LANETLİ ODA  %d / %d"), UMahzenHarita::MuhurlenenSayisi(Dunya), Top), FVector2D(Kenar + 130.f, 18.f), 20, KanKirmizisi, L++, false);
				}
			}
			FSlateDrawElement::MakeBox(Liste, L++,
				Geo.ToPaintGeometry(FVector2f(92.f, 2.f), FSlateLayoutTransform(FVector2f(Kenar, 44.f))),
				Beyaz, ESlateDrawEffect::None, MurekkepRengi);
			const FString AltMetin = TEXT("Ok: sen    Beyaz lanet (atar): lanetlenecek    Kırmızı lanet: lanetli    Yay: kapı    Kilit: kilitli    H : kapat");
				const FSlateFontInfo AltFont = FCoreStyle::GetDefaultFontStyle("Bold", 17);
				const FVector2D AltOlcum = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(AltMetin, AltFont);
				const FVector2D AltPlaka = AltOlcum + FVector2D(28.f, 10.f);
				const FVector2D AltMerkez(PGen() * 0.5f, PYuk() - 34.f);
				FSlateDrawElement::MakeBox(Liste, L++,
					Geo.ToPaintGeometry(FVector2f(AltPlaka), FSlateLayoutTransform(FVector2f(AltMerkez - AltPlaka * 0.5f))),
					&HaleFirca, ESlateDrawEffect::None, KagitPlaka);
				Yazi(AltMetin, AltMerkez, 17, MurekkepRengi, L++, true);

			// --- ölçek: gerçek oranlar. Üst = küçük X, sağ = küçük Y -------------
			const float DunyaG = FMath::Max(1.f, MaksY - MinY);   // ekranda yatay
			const float DunyaY = FMath::Max(1.f, MaksX - MinX);   // ekranda dikey
			const float AlanG = PGen() - 2.f * Kenar;
			const float AlanY = PYuk() - (BaslikYuksekligi) - (AltCubuk);
			const float S = FMath::Min(AlanG / DunyaG, AlanY / DunyaY);
			const FVector2D Baslangic(
				(PGen() - S * DunyaG) * 0.5f,
				(BaslikYuksekligi) + (AlanY - S * DunyaY) * 0.5f);

			auto Ekran = [&](const FVector2D& D)
			{
				return Baslangic + FVector2D((MaksY - D.Y) * S, (D.X - MinX) * S);
			};

			// --- duvarlar ------------------------------------------------------
			const FLinearColor DuvarRengi(DuvarMurekkebi.R, DuvarMurekkebi.G, DuvarMurekkebi.B, 0.95f);
				const FLinearColor DuvarGolgesi = FLinearColor(0.20f, 0.11f, 0.05f, 0.16f);
			for (const FDuvarParcasi& D : Duvarlar)
			{
				if (D.Kat != Kat) { continue; }
				if (FMath::Max(D.Boyut.X, D.Boyut.Y) < (40.f)) { continue; }
				   // basamak/kısa kesitler "barkod" gibi görünüyordu
				FVector2D Boyut(D.Boyut.X * S, D.Boyut.Y * S);
				// ince mürekkep çizgisi: kısa kenar sabit ~2 px, uzun kenar gerçek boy
					const bool bXKisa = Boyut.X < Boyut.Y;
					const float Kal = 2.f;
					Boyut.X = bXKisa ? Kal : FMath::Max(Boyut.X, Kal);
				Boyut.Y = bXKisa ? FMath::Max(Boyut.Y, Kal) : Kal;
				const FVector2D Orta = Ekran(D.Merkez);
				// Dünya +X ekranda aşağı, dünya +Y ekranda sola gider: yerel X ekseni ekranda (-sin, cos).
				const float Aci = D.YawRad + HALF_PI;
					const FVector2D GolgeBoyut = Boyut + FVector2D(2.f, 2.f);   // mürekkebin kâğıda sızması
					FSlateDrawElement::MakeRotatedBox(Liste, L,
						Geo.ToPaintGeometry(FVector2f(GolgeBoyut), FSlateLayoutTransform(FVector2f(Orta - GolgeBoyut * 0.5f))),
						Beyaz, ESlateDrawEffect::None, Aci, TOptional<FVector2f>(), FSlateDrawElement::RelativeToElement, DuvarGolgesi);
				FSlateDrawElement::MakeRotatedBox(Liste, L,
					Geo.ToPaintGeometry(FVector2f(Boyut), FSlateLayoutTransform(FVector2f(Orta - Boyut * 0.5f))),
					Beyaz, ESlateDrawEffect::None, Aci, TOptional<FVector2f>(), FSlateDrawElement::RelativeToElement, DuvarRengi);
			}
			++L;

			// --- kapılar: yay + kilitli olanlara asma kilit ------------------------
			const FPaintGeometry PGTum = Geo.ToPaintGeometry(FVector2f(PGen(), PYuk()), FSlateLayoutTransform());
			auto BoolOku = [](const UObject* O, const TCHAR* Ad, bool& Sonuc)
			{
				if (const FBoolProperty* P = FindFProperty<FBoolProperty>(O->GetClass(), Ad))
				{
					Sonuc = P->GetPropertyValue_InContainer(O);
					return true;
				}
				return false;
			};
			for (const FKapi& Kp : Kapilar)
			{
				if (Kp.Kat != Kat) { continue; }
				const FVector2D C = Ekran(Kp.Merkez);
				const FVector2D Eks(-Kp.Eksen.Y, Kp.Eksen.X);   // dünya (x,y) -> ekran (-y,x)
				const FVector2D Dik(-Eks.Y, Eks.X);
				const float Boy = FMath::Max(Kp.Genislik * S, 15.f);
				const FVector2D Mentese = C - Eks * (Boy * 0.5f);
				TArray<FVector2f> Yay;
				for (int32 I = 0; I <= 8; ++I)
				{
					const float A = HALF_PI * I / 8.f;
					Yay.Add(FVector2f(Mentese + (Eks * FMath::Cos(A) + Dik * FMath::Sin(A)) * Boy));
				}
				const FLinearColor KapiRengi(DuvarMurekkebi.R, DuvarMurekkebi.G, DuvarMurekkebi.B, 0.9f);
				FSlateDrawElement::MakeLines(Liste, L, PGTum, Yay, ESlateDrawEffect::None, KapiRengi, true, 1.5f);
				TArray<FVector2f> Yaprak = { FVector2f(Mentese), FVector2f(Mentese + Dik * Boy) };
				FSlateDrawElement::MakeLines(Liste, L, PGTum, Yaprak, ESlateDrawEffect::None, KapiRengi, true, 2.f);

				bool bKilitli = false;
				bool bDeger = false;
				if (const AActor* Ak = Kp.Aktor.Get())
				{
					if (BoolOku(Ak, TEXT("bMuhurlenmis"), bDeger) && bDeger) { bKilitli = true; }
					if (BoolOku(Ak, TEXT("bKilidiAcildi"), bDeger) && !bDeger) { bKilitli = true; }
				}
				// ---- envanterde gömülü görünüm: kapı durumu işaretleri ve seçili eşyanın kapısı ----
				bool bMuhurluKapi = false;
				

				if (bKilitli && !bMuhurluKapi)
				{
					const FVector2D KC = C + Dik * (Boy * 0.35f);
					auto Disk = [&](const FVector2D& Mrk, float Cap, const FLinearColor& R)
					{
						FSlateDrawElement::MakeBox(Liste, L + 1,
							Geo.ToPaintGeometry(FVector2f(Cap, Cap), FSlateLayoutTransform(FVector2f(Mrk - FVector2D(Cap, Cap) * 0.5f))),
							&DiskFirca, ESlateDrawEffect::None, R);
					};
					Disk(KC, 22.f, FLinearColor(0.80f, 0.72f, 0.52f, 0.95f));
					FSlateDrawElement::MakeBox(Liste, L + 2,
						Geo.ToPaintGeometry(FVector2f(11.f, 8.f), FSlateLayoutTransform(FVector2f(KC.X - 5.5f, KC.Y - 1.f))),
						Beyaz, ESlateDrawEffect::None, MurekkepRengi);
					TArray<FVector2f> Kulp;
					for (int32 I = 0; I <= 8; ++I)
					{
						const float A = PI * I / 8.f;
						Kulp.Add(FVector2f(KC.X - 3.5f * FMath::Cos(A), KC.Y - 1.f - 4.5f * FMath::Sin(A)));
					}
					FSlateDrawElement::MakeLines(Liste, L + 2, PGTum, Kulp, ESlateDrawEffect::None, MurekkepRengi, true, 2.f);
				}
			}
			L += 3;

			

			// --- oda adları ----------------------------------------------------
			const double Simdi = FPlatformTime::Seconds();
			const float Nabiz = 0.5f + 0.5f * FMath::Sin(static_cast<float>(Simdi) * 4.f);
			const FSlateFontInfo OdaFont = FCoreStyle::GetDefaultFontStyle("Bold", 15);
			const TSharedRef<FSlateFontMeasure> OdaOlcu = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
			for (const FOdaYazisi& O : Yazilar)
			{
				if (O.Kat != Kat) { continue; }
				FVector2D YP = Ekran(O.Konum);
				if (O.Ad.Contains(TEXT("Merdiven"))) { YP.Y -= 60.f; }   // bölge ağırlık merkezi merdiven için fazla aşağıda kalıyordu
				const FVector2D Yastik = OdaOlcu->Measure(O.Ad, OdaFont) + FVector2D(14.f, 6.f);
				// yazının arkasına yarı saydam kâğıt yastığı: duvar çizgisiyle çakışmasın
				FSlateDrawElement::MakeBox(Liste, L,
					Geo.ToPaintGeometry(FVector2f(Yastik), FSlateLayoutTransform(FVector2f(YP - Yastik * 0.5f))),
					&HaleFirca, ESlateDrawEffect::None, KagitHale);
				// mühür işareti yazının ÜSTÜNDE durur, yazıyı kapatmaz
				// Gerçek durum: bu odanın mührünü isteyen kapı var mı, mühürlendi mi?
				bool bMuhurVar = false;
				bool bMuhurlendi = false;
				{
					const FString Hedef = FString::Printf(TEXT("%d. Kat %s mührü"), Kat + 1, *O.Ad);
					for (const FKapi& Kp : Kapilar)
					{
						const AActor* Ak = Kp.Aktor.Get();
						if (!Ak) { continue; }
						const FStrProperty* SP = FindFProperty<FStrProperty>(Ak->GetClass(), TEXT("GerekliMuhurAdi"));
						if (!SP || SP->GetPropertyValue_InContainer(Ak) != Hedef) { continue; }
						bMuhurVar = true;
						bool bM = false;
						if (BoolOku(Ak, TEXT("bMuhurlenmis"), bM) && bM) { bMuhurlendi = true; }
					}
				}
				if (bMuhurVar)
				{
					const float BoyT = 46.f;
					const float Boy = bMuhurlendi ? BoyT : BoyT + (8.f) * Nabiz;
					const FVector2D MC = YP - FVector2D(0.f, Yastik.Y * 0.5f + 8.f + Boy * 0.5f);
					auto Disk = [&](float Cap, const FLinearColor& R)
					{
						FSlateDrawElement::MakeBox(Liste, L + 1,
							Geo.ToPaintGeometry(FVector2f(Cap, Cap), FSlateLayoutTransform(FVector2f(MC - FVector2D(Cap, Cap) * 0.5f))),
							&DiskFirca, ESlateDrawEffect::None, R);
					};
					Disk(Boy + 9.f, FLinearColor(0.05f, 0.02f, 0.01f, 0.95f));   // koyu dış çizgi
					const FLinearColor Krem = FLinearColor::FromSRGBColor(FColor(0xF2, 0xE6, 0xC8));
					if (bMuhurlendi)
					{
						// mühürlü: kırmızı mum mühür, krem halka, durağan
						Disk(Boy, KanKirmizisi);
						Disk(Boy - 11.f, Krem);
						Disk(Boy - 15.f, KanKirmizisi);
					}
					else
					{
						// mühürlenecek: beyaz disk, nabız atar; ortada kırmızı nokta DEĞİL, boş mühür yatağı
						Disk(Boy, Krem);
						Disk(Boy - 12.f, FLinearColor(0.82f, 0.76f, 0.60f, 1.f));
					}
				}
				Yazi(O.Ad, YP, 15, MurekkepRengi, L + 2, true);
				{
					// 06.12: mühürleyen oyuncunun adı (yalnızca bu oturumda mühürlenenlerde bilinir)
					const FString MuhurKim = MuhurKimi(FString::Printf(TEXT("%d. Kat %s mührü"), Kat + 1, *O.Ad));
					if (!MuhurKim.IsEmpty() && Dunya->GetGameState() && Dunya->GetGameState()->PlayerArray.Num() > 1)   // 23.12: tek oyuncuda bilgisayar adi yazilmaz
					{
						Yazi(FString(TEXT("lanetleyen: ")) + MuhurKim, YP + FVector2D(0.f, Yastik.Y * 0.5f + 10.f), 12, SolukMurekkep, L + 2, true);
					}
				}
				if (O.Ad.Contains(TEXT("Merdiven")))
				{
					// basamak: dört basamaklı zigzag
					const FVector2D B0 = YP + FVector2D(-18.f, Yastik.Y * 0.5f + 22.f);
					TArray<FVector2f> Basamak;
					for (int32 I = 0; I < 4; ++I)
					{
						Basamak.Add(FVector2f(B0 + FVector2D(I * 9.f, -I * 5.f)));
						Basamak.Add(FVector2f(B0 + FVector2D(I * 9.f, -(I + 1) * 5.f)));
					}
					Basamak.Add(FVector2f(B0 + FVector2D(36.f, -20.f)));
					FSlateDrawElement::MakeLines(Liste, L + 2, PGTum, Basamak, ESlateDrawEffect::None, MurekkepRengi, true, 2.5f);
				}
			}
			L += 3;

			// --- oyuncular: yön oku + görüş konisi + nabız halkası -----------------
			struct FOyuncu { FVector2D Konum; float Yaw; int32 Kat; int32 Id; FString Ad; };
			TArray<FOyuncu> Oyuncular;
			for (TActorIterator<APawn> It(Dunya); It; ++It)
			{
				const APawn* P = *It;
				const APlayerState* PS = P->GetPlayerState();
				if (!PS || PS->IsABot()) { continue; }
				int32 PKat = 0;
				float PEn = FLT_MAX;
				for (int32 K = 0; K < KatZ.Num(); ++K)
				{
					const float D = FMath::Abs(P->GetActorLocation().Z - KatZ[K]);
					if (D < PEn) { PEn = D; PKat = K; }
				}
				Oyuncular.Add({ FVector2D(P->GetActorLocation().X, P->GetActorLocation().Y), static_cast<float>(P->GetBaseAimRotation().Yaw), PKat, PS->GetPlayerId(), PS->GetPlayerName() });
			}
			if (Oyuncular.Num() == 0 && bOyuncuVar)
			{
				float Yaw = 0.f;
				if (APlayerController* PC = Dunya->GetFirstPlayerController()) { Yaw = static_cast<float>(PC->GetControlRotation().Yaw); }
				Oyuncular.Add({ FVector2D(Konum.X, Konum.Y), Yaw, Kat, 0, FString() });
			}
			Oyuncular.Sort([](const FOyuncu& A, const FOyuncu& B) { return A.Id < B.Id; });

			// Renk + harf birlikte (renk körlüğü): P1 krem, P2 mavi-gri, P3 adaçayı, P4 hardal
			const FLinearColor OyuncuRenkleri[4] = {
				FLinearColor::FromSRGBColor(FColor(0xF2, 0xE6, 0xC8)),
				FLinearColor::FromSRGBColor(FColor(0xA9, 0xC1, 0xD6)),
				FLinearColor::FromSRGBColor(FColor(0xB4, 0xCC, 0xA0)),
				FLinearColor::FromSRGBColor(FColor(0xE0, 0xB8, 0x70)) };
			for (int32 Ix = 0; Ix < Oyuncular.Num(); ++Ix)
			{
				const FOyuncu& Oy = Oyuncular[Ix];
				// 06.12: birden fazla oyuncu varsa sağ üstte renk + numara + ad listesi (her katta görünür)
				if (Oyuncular.Num() > 1)
				{
					const FLinearColor LR = OyuncuRenkleri[Ix % 4];
					const FVector2D LP(PGen() - 250.f, 24.f + Ix * 26.f);
					FSlateDrawElement::MakeBox(Liste, L + 3,
						Geo.ToPaintGeometry(FVector2f(22.f, 22.f), FSlateLayoutTransform(FVector2f(LP - FVector2D(11.f, 11.f)))),
						&DiskFirca, ESlateDrawEffect::None, FLinearColor(0.05f, 0.02f, 0.01f, 0.95f));
					FSlateDrawElement::MakeBox(Liste, L + 3,
						Geo.ToPaintGeometry(FVector2f(18.f, 18.f), FSlateLayoutTransform(FVector2f(LP - FVector2D(9.f, 9.f)))),
						&DiskFirca, ESlateDrawEffect::None, LR);
					Yazi(FString::FromInt(Ix + 1), LP, 13, MurekkepRengi, L + 4, true);
					Yazi(Oy.Ad.IsEmpty() ? FString(TEXT("Oyuncu")) : Oy.Ad, LP + FVector2D(20.f, -9.f), 16, MurekkepRengi, L + 4, false);
				}
				if (Oy.Kat != Kat) { continue; }
				const FLinearColor Renk = OyuncuRenkleri[Ix % 4];
				// 06.12: oyuncu hangi odadaysa o odanın adının altında renkli numara rozeti
				if (Oyuncular.Num() > 1 && Harita && Harita->Hazir() && Oy.Kat < Harita->GetKatZ().Num())
				{
					const int32 B = Harita->BolgeNo(FVector(Oy.Konum.X, Oy.Konum.Y, Harita->GetKatZ()[Oy.Kat] + 60.f));
					FString BAd = (B != INDEX_NONE) ? Harita->BolgeAdi(B) : FString();
					const int32 KIx = BAd.Find(TEXT("Kat "), ESearchCase::IgnoreCase);
					if (BAd.Contains(TEXT("koridoru"))) { BAd = TEXT("Ana Koridor"); }
					else if (KIx != INDEX_NONE) { BAd = BAd.RightChop(KIx + 4); }
					for (const FOdaYazisi& OY : Yazilar)
					{
						if (OY.Kat != Kat || OY.Ad != BAd) { continue; }
						int32 Sira = 0;
						for (int32 Jx = 0; Jx < Ix; ++Jx)
						{
							// aynı odadaki önceki oyuncuları say (rozetler yan yana dizilsin)
							if (Oyuncular[Jx].Kat != Kat || !Harita) { continue; }
							const int32 B2 = Harita->BolgeNo(FVector(Oyuncular[Jx].Konum.X, Oyuncular[Jx].Konum.Y, Harita->GetKatZ()[Kat] + 60.f));
							if (B2 == B) { ++Sira; }
						}
						const FVector2D RC = Ekran(OY.Konum) + FVector2D(-10.f + Sira * 22.f, 36.f);
						FSlateDrawElement::MakeBox(Liste, L + 3,
							Geo.ToPaintGeometry(FVector2f(22.f, 22.f), FSlateLayoutTransform(FVector2f(RC - FVector2D(11.f, 11.f)))),
							&DiskFirca, ESlateDrawEffect::None, FLinearColor(0.05f, 0.02f, 0.01f, 0.95f));
						FSlateDrawElement::MakeBox(Liste, L + 3,
							Geo.ToPaintGeometry(FVector2f(18.f, 18.f), FSlateLayoutTransform(FVector2f(RC - FVector2D(9.f, 9.f)))),
							&DiskFirca, ESlateDrawEffect::None, Renk);
						Yazi(FString::FromInt(Ix + 1), RC, 13, MurekkepRengi, L + 4, true);
						break;
					}
				}
				const FVector2D P = Ekran(Oy.Konum);
				const float R = FMath::DegreesToRadians(Oy.Yaw);
				const FVector2D Yon(-FMath::Sin(R), FMath::Cos(R));   // dünya +X ekranda aşağı, +Y sola
				const FVector2D Yan(-Yon.Y, Yon.X);

				// görüş konisi: iki soluk çizgi
				for (const float Sapma : { -0.5f, 0.5f })
				{
					const float C = FMath::Cos(Sapma), Sn = FMath::Sin(Sapma);
					const FVector2D Kol(Yon.X * C - Yon.Y * Sn, Yon.X * Sn + Yon.Y * C);
					TArray<FVector2f> Kon = { FVector2f(P + Yon * 20.f), FVector2f(P + Kol * 84.f) };
					FSlateDrawElement::MakeLines(Liste, L, Geo.ToPaintGeometry(FVector2f(PGen(), PYuk()), FSlateLayoutTransform()),
						Kon, ESlateDrawEffect::None, FLinearColor(0.05f, 0.02f, 0.01f, 0.6f), true, 5.f);
					FSlateDrawElement::MakeLines(Liste, L + 1, Geo.ToPaintGeometry(FVector2f(PGen(), PYuk()), FSlateLayoutTransform()),
						Kon, ESlateDrawEffect::None, FLinearColor(Renk.R, Renk.G, Renk.B, 0.85f), true, 2.5f);
				}
				// nabız halkası
				const float HB = 46.f + 12.f * Nabiz;
				FSlateDrawElement::MakeBox(Liste, L,
					Geo.ToPaintGeometry(FVector2f(HB, HB), FSlateLayoutTransform(FVector2f(P - FVector2D(HB, HB) * 0.5f))),
					&NabizHalka, ESlateDrawEffect::None, FLinearColor(Renk.R, Renk.G, Renk.B, 0.7f * (1.f - Nabiz)));

				// ok: koyu dış çizgi, krem dolgu
				const FVector2D Uc = P + Yon * 26.f;
				const FVector2D Sol = P - Yon * 16.f + Yan * 16.f;
				const FVector2D Sag = P - Yon * 16.f - Yan * 16.f;
				const FVector2D Girinti = P - Yon * 6.f;
				TArray<FVector2f> Cerceve = { FVector2f(Uc), FVector2f(Sag), FVector2f(Girinti), FVector2f(Sol), FVector2f(Uc) };
				const FPaintGeometry PG = Geo.ToPaintGeometry(FVector2f(PGen(), PYuk()), FSlateLayoutTransform());
				FSlateDrawElement::MakeLines(Liste, L + 1, PG, Cerceve, ESlateDrawEffect::None, FLinearColor(0.05f, 0.02f, 0.01f, 1.f), true, 10.f);
				for (int32 T = 0; T <= 6; ++T)
				{
					const FVector2D Arka = FMath::Lerp(Sol, Sag, T / 6.f);
					TArray<FVector2f> Dolgu = { FVector2f(Uc), FVector2f(FMath::Lerp(Arka, Girinti, 0.5f)) };
					FSlateDrawElement::MakeLines(Liste, L + 2, PG, Dolgu, ESlateDrawEffect::None, Renk, true, 6.f);
				}
				FSlateDrawElement::MakeLines(Liste, L + 2, PG, Cerceve, ESlateDrawEffect::None, Renk, true, 2.f);

				if (Oyuncular.Num() > 1)
				{
					Yazi(FString::Printf(TEXT("P%d"), Ix + 1), P - Yon * 24.f, 13, MurekkepRengi, L + 3, true);
				}
			}
			L += 4;
			return L;
		}


	private:
		/** Parşömen dokusunu bir kez yükler; yoksa nullptr (düz sepya zemine düşülür). */
		const FSlateBrush* ParsomenFircasi() const
		{
			if (!bParsomenDenendi)
			{
				bParsomenDenendi = true;
				if (UTexture2D* T = LoadObject<UTexture2D>(nullptr, TEXT("/Game/Harita/T_HaritaParsomen.T_HaritaParsomen"), nullptr, LOAD_NoWarn))
				{
					ParsomenDoku.Reset(T);
					ParsomenFirca.SetResourceObject(T);
					ParsomenFirca.ImageSize = FVector2f(PGen(), PYuk());
					ParsomenFirca.DrawAs = ESlateBrushDrawType::Image;
				}
			}
			return ParsomenDoku.IsValid() ? &ParsomenFirca : nullptr;
		}

	protected:
		/** İlk çizimde bir kez: duvar nesnelerini topla, oda adı konumlarını çıkar. */
		void Hazirla() const
		{
			if (bHazirlandi && HazirDunya.Get() == Dunya)
			{
				return;
			}
			bHazirlandi = true;
			HazirDunya = Dunya;
			Duvarlar.Reset();
			Yazilar.Reset();
			Kutular.Reset();

			KatZ.Reset();
			if (Harita && Harita->Hazir())
			{
				KatZ = Harita->GetKatZ();
			}
			if (KatZ.Num() == 0)
			{
				KatZ = { 350.f, 645.f };
			}

			MinX = MinY = FLT_MAX;
			MaksX = MaksY = -FLT_MAX;

			// 07.12 KESİN DUVARLAR: duvar mesh'lerinin gerçek yönlü kutuları (ızgara örneklemesi yerine).
			// Her kat için göğüs yüksekliğindeki (kat + 150 cm) kesite giren, en az 150 cm yüksekliğindeki parçalar.
			int32 KesinSayi = 0;
			if (Dunya && Harita && Harita->Hazir())
			{
				const int32 NKat = Harita->GetKatZ().Num();
				for (TActorIterator<AActor> It(Dunya); It; ++It)
				{
					const AActor* A = *It;
					if (!A || A->IsHidden() || A->GetClass()->GetName().StartsWith(TEXT("bp_kap"))) { continue; }
					TArray<UStaticMeshComponent*> Bilesenler;
					A->GetComponents(Bilesenler);
					for (const UStaticMeshComponent* C : Bilesenler)
					{
						if (!C || !C->GetStaticMesh() || !C->IsVisible() || !DuvarBileseniMi(C)) { continue; }
						const FBoxSphereBounds YB = C->GetStaticMesh()->GetBounds();
						const FTransform T = C->GetComponentTransform();
						float ZMin = FLT_MAX, ZMaks = -FLT_MAX;
						for (int32 K8 = 0; K8 < 8; ++K8)
						{
							const FVector Yerel = YB.Origin + FVector((K8 & 1) ? YB.BoxExtent.X : -YB.BoxExtent.X, (K8 & 2) ? YB.BoxExtent.Y : -YB.BoxExtent.Y, (K8 & 4) ? YB.BoxExtent.Z : -YB.BoxExtent.Z);
							const float Zd = static_cast<float>(T.TransformPosition(Yerel).Z);
							ZMin = FMath::Min(ZMin, Zd);
							ZMaks = FMath::Max(ZMaks, Zd);
						}
						if (ZMaks - ZMin < 150.f) { continue; }   // zemin/tavan/kiriş/süpürgelik değil
						const bool bDikey = FMath::Abs(static_cast<float>(T.GetUnitAxis(EAxis::Z).Z)) > 0.999f;
						const FVector Orta3 = T.TransformPosition(YB.Origin);
						for (int32 K = 0; K < NKat; ++K)
						{
							const float Zc = Harita->GetKatZ()[K] + 150.f;
							if (Zc < ZMin || Zc > ZMaks) { continue; }
							FDuvarParcasi D;
							D.Kat = K;
							D.Merkez = FVector2D(Orta3.X, Orta3.Y);
							if (bDikey)
							{
								const FVector Olcek = T.GetScale3D();
								D.Boyut = FVector2D(YB.BoxExtent.X * FMath::Abs(static_cast<float>(Olcek.X)) * 2.f, YB.BoxExtent.Y * FMath::Abs(static_cast<float>(Olcek.Y)) * 2.f);
								D.YawRad = FMath::DegreesToRadians(static_cast<float>(T.Rotator().Yaw));
							}
							else
							{
								// yan yatmış parça: yönlü kutu yerine dünya eksenli taban
								float X0 = FLT_MAX, X1 = -FLT_MAX, Y0 = FLT_MAX, Y1 = -FLT_MAX;
								for (int32 K8 = 0; K8 < 8; ++K8)
								{
									const FVector Yerel = YB.Origin + FVector((K8 & 1) ? YB.BoxExtent.X : -YB.BoxExtent.X, (K8 & 2) ? YB.BoxExtent.Y : -YB.BoxExtent.Y, (K8 & 4) ? YB.BoxExtent.Z : -YB.BoxExtent.Z);
									const FVector Dn = T.TransformPosition(Yerel);
									X0 = FMath::Min(X0, static_cast<float>(Dn.X)); X1 = FMath::Max(X1, static_cast<float>(Dn.X));
									Y0 = FMath::Min(Y0, static_cast<float>(Dn.Y)); Y1 = FMath::Max(Y1, static_cast<float>(Dn.Y));
								}
								D.Merkez = FVector2D((X0 + X1) * 0.5f, (Y0 + Y1) * 0.5f);
								D.Boyut = FVector2D(X1 - X0, Y1 - Y0);
								D.YawRad = 0.f;
							}
							Duvarlar.Add(D);
							++KesinSayi;
							const float Yw = D.YawRad;
							const float HX = 0.5f * (FMath::Abs(FMath::Cos(Yw)) * D.Boyut.X + FMath::Abs(FMath::Sin(Yw)) * D.Boyut.Y);
							const float HY = 0.5f * (FMath::Abs(FMath::Sin(Yw)) * D.Boyut.X + FMath::Abs(FMath::Cos(Yw)) * D.Boyut.Y);
							MinX = FMath::Min(MinX, D.Merkez.X - HX);
							MaksX = FMath::Max(MaksX, D.Merkez.X + HX);
							MinY = FMath::Min(MinY, D.Merkez.Y - HY);
							MaksY = FMath::Max(MaksY, D.Merkez.Y + HY);
						}
					}
				}
			}

			if (KesinSayi > 0)
			{
				// 07.12 temizlik (eksen hizalı duvarlar): duvar içinde kalan minik parçaları ve hiçbir duvara değmeyen kısa
				// çizgileri at; <=40 cm boşlukları kapat; dik duvarı <=90 cm aşan uçları kes. Kapı boşlukları (>=80 cm) korunur.
				struct FAks { int32 Idx; int32 Kat; bool bYatay; float X0, X1, Y0, Y1; };
				TArray<FAks> Ak;
				TArray<FDuvarParcasi> Sonuc;
				for (int32 i = 0; i < Duvarlar.Num(); ++i)
				{
					const FDuvarParcasi& D = Duvarlar[i];
					const float M = FMath::Fmod(FMath::Abs(FMath::RadiansToDegrees(D.YawRad)), 180.f);
					const bool b90 = FMath::Abs(M - 90.f) < 1.f;
					if (!(M < 1.f || M > 179.f || b90)) { Sonuc.Add(D); continue; }   // eğik duvar: olduğu gibi
					const float BX = b90 ? D.Boyut.Y : D.Boyut.X;
					const float BY = b90 ? D.Boyut.X : D.Boyut.Y;
					if (FMath::Max(BX, BY) < 70.f) { continue; }
					Ak.Add({ i, D.Kat, BX >= BY, static_cast<float>(D.Merkez.X - BX * 0.5f), static_cast<float>(D.Merkez.X + BX * 0.5f), static_cast<float>(D.Merkez.Y - BY * 0.5f), static_cast<float>(D.Merkez.Y + BY * 0.5f) });
				}
				// 1) başka duvarın (15 cm genişletilmiş) içinde kalan parçaları at
				TArray<FAks> Tut;
				for (int32 i = 0; i < Ak.Num(); ++i)
				{
					const FAks& A = Ak[i];
					bool bIc = false;
					for (int32 j = 0; j < Ak.Num() && !bIc; ++j)
					{
						const FAks& B = Ak[j];
						if (i == j || A.Kat != B.Kat) { continue; }
						if (A.X0 >= B.X0 - 15.f && A.X1 <= B.X1 + 15.f && A.Y0 >= B.Y0 - 15.f && A.Y1 <= B.Y1 + 15.f)
						{
							const float AlanA = (A.X1 - A.X0) * (A.Y1 - A.Y0), AlanB = (B.X1 - B.X0) * (B.Y1 - B.Y0);
							if (AlanB > AlanA || j < i) { bIc = true; }
						}
					}
					if (!bIc) { Tut.Add(A); }
				}
				// 2) hiçbir duvara değmeyen kısa (<150 cm) parçaları at
				TArray<FAks> Kalan;
				for (int32 i = 0; i < Tut.Num(); ++i)
				{
					const FAks& A = Tut[i];
					bool bDokunur = false;
					for (int32 j = 0; j < Tut.Num() && !bDokunur; ++j)
					{
						const FAks& B = Tut[j];
						if (i == j || A.Kat != B.Kat) { continue; }
						bDokunur = !(B.X0 > A.X1 + 6.f || B.X1 < A.X0 - 6.f || B.Y0 > A.Y1 + 6.f || B.Y1 < A.Y0 - 6.f);
					}
					if (FMath::Max(A.X1 - A.X0, A.Y1 - A.Y0) < 150.f && !bDokunur) { continue; }
					Kalan.Add(A);
				}
				// 3) boşluk kapat / taşma kes
				TArray<FAks> Yeni = Kalan;
				for (int32 a = 0; a < Kalan.Num(); ++a)
				{
					const FAks& W = Kalan[a];
					FAks& R = Yeni[a];
					for (int32 b = 0; b < Kalan.Num(); ++b)
					{
						const FAks& P = Kalan[b];
						if (a == b || P.bYatay == W.bYatay || P.Kat != W.Kat) { continue; }
						const float WA0 = W.bYatay ? W.X0 : W.Y0, WA1 = W.bYatay ? W.X1 : W.Y1;
						const float WB0 = W.bYatay ? W.Y0 : W.X0, WB1 = W.bYatay ? W.Y1 : W.X1;
						const float PA0 = W.bYatay ? P.X0 : P.Y0, PA1 = W.bYatay ? P.X1 : P.Y1;
						const float PB0 = W.bYatay ? P.Y0 : P.X0, PB1 = W.bYatay ? P.Y1 : P.X1;
						const float Wc = (WB0 + WB1) * 0.5f;
						if (Wc < PB0 - 40.f || Wc > PB1 + 40.f) { continue; }   // dik duvar bu hizada değil
						float& RA0 = W.bYatay ? R.X0 : R.Y0;
						float& RA1 = W.bYatay ? R.X1 : R.Y1;
						if (WA1 < PA0 && PA0 - WA1 <= 40.f) { RA1 = FMath::Max(RA1, PA0); }
						else if (WA1 > PA1 && WA1 - PA1 <= 90.f && WA0 < PA0) { RA1 = FMath::Min(RA1, PA1); }
						if (WA0 > PA1 && WA0 - PA1 <= 40.f) { RA0 = FMath::Min(RA0, PA1); }
						else if (WA0 < PA0 && PA0 - WA0 <= 90.f && WA1 > PA1) { RA0 = FMath::Max(RA0, PA0); }
					}
				}
				for (const FAks& R : Yeni)
				{
					FDuvarParcasi D;
					D.Kat = R.Kat;
					D.Merkez = FVector2D((R.X0 + R.X1) * 0.5f, (R.Y0 + R.Y1) * 0.5f);
					D.Boyut = FVector2D(R.X1 - R.X0, R.Y1 - R.Y0);
					D.YawRad = 0.f;
					Sonuc.Add(D);
				}
				Duvarlar = MoveTemp(Sonuc);
				MinX = MinY = FLT_MAX;
				MaksX = MaksY = -FLT_MAX;
				for (const FDuvarParcasi& D : Duvarlar)
				{
					const float Yw = D.YawRad;
					const float HX = 0.5f * (FMath::Abs(FMath::Cos(Yw)) * D.Boyut.X + FMath::Abs(FMath::Sin(Yw)) * D.Boyut.Y);
					const float HY = 0.5f * (FMath::Abs(FMath::Sin(Yw)) * D.Boyut.X + FMath::Abs(FMath::Cos(Yw)) * D.Boyut.Y);
					MinX = FMath::Min(MinX, D.Merkez.X - HX);
					MaksX = FMath::Max(MaksX, D.Merkez.X + HX);
					MinY = FMath::Min(MinY, D.Merkez.Y - HY);
					MaksY = FMath::Max(MaksY, D.Merkez.Y + HY);
				}
			}

			if (KesinSayi == 0 && Harita && Harita->Hazir())
			{
				// YEDEK: kesin duvar bulunamazsa eski ızgara örneklemesi.
				// Yatay kesit: her katta göğüs yüksekliğinde (150 cm) 25 cm aralıkla çarpışma testi.
				// Duvarlar (BSP dahil) dolu çıkar; masa/yatak gibi alçak eşyalar kesitin altında kalır.
				constexpr float Hucre = 25.f;
				constexpr float KesitYuksekligi = 150.f;
				const int32 NK = Harita->GetKatZ().Num();
				const int32 CX = Harita->GetNX() * 2;
				const int32 CY = Harita->GetNY() * 2;
				const float OrjX = Harita->GetKose().X - Harita->GetAdim() * 0.5f;
				const float OrjY = Harita->GetKose().Y - Harita->GetAdim() * 0.5f;

				const FName PawnProfili(TEXT("Pawn"));
				const FCollisionShape Kure = FCollisionShape::MakeSphere(10.f);
				FCollisionQueryParams Par(SCENE_QUERY_STAT(HaritaKesit), false);

				for (int32 K = 0; K < NK; ++K)
				{
					TArray<uint8> Maske;
					Maske.Init(0, CX * CY);
					for (int32 I = 0; I < CX; ++I)
					{
						for (int32 J = 0; J < CY; ++J)
						{
							const FVector P(OrjX + (I + 0.5f) * Hucre, OrjY + (J + 0.5f) * Hucre, Harita->GetKatZ()[K] + KesitYuksekligi);
							TArray<FOverlapResult> Carpan;
							if (Dunya->OverlapMultiByProfile(Carpan, P, FQuat::Identity, PawnProfili, Kure, Par))
							{
								for (const FOverlapResult& Sonuc : Carpan)
								{
									if (DuvarBileseniMi(Sonuc.GetComponent()))
									{
										Maske[I * CY + J] = 1;
										break;
									}
								}
							}
						}
					}

					// Küçük adacıkları (sütun, uzun mobilya, dışarıdan gelen parçalar) at: 8 komşuluk.
					TArray<uint8> Gezildi;
					Gezildi.Init(0, CX * CY);
					constexpr int32 EnAzHucre = 24;
					for (int32 Bas = 0; Bas < CX * CY; ++Bas)
					{
						if (!Maske[Bas] || Gezildi[Bas]) { continue; }
						TArray<int32> Yigin, Bilesen;
						Yigin.Add(Bas);
						Gezildi[Bas] = 1;
						while (Yigin.Num() > 0)
						{
							const int32 Su = Yigin.Pop(EAllowShrinking::No);
							Bilesen.Add(Su);
							const int32 SI = Su / CY, SJ = Su % CY;
							for (int32 di = -1; di <= 1; ++di)
							{
								for (int32 dj = -1; dj <= 1; ++dj)
								{
									const int32 i2 = SI + di, j2 = SJ + dj;
									if (i2 < 0 || j2 < 0 || i2 >= CX || j2 >= CY) { continue; }
									const int32 N = i2 * CY + j2;
									if (Maske[N] && !Gezildi[N]) { Gezildi[N] = 1; Yigin.Add(N); }
								}
							}
						}
						if (Bilesen.Num() < EnAzHucre)
						{
							for (int32 N : Bilesen) { Maske[N] = 0; }
						}
					}

					// Satır içi bitişik hücreleri tek dikdörtgene birleştir (dünya Y yönünde).
					for (int32 I = 0; I < CX; ++I)
					{
						for (int32 J = 0; J < CY;)
						{
							if (!Maske[I * CY + J]) { ++J; continue; }
							int32 Son = J;
							while (Son + 1 < CY && Maske[I * CY + Son + 1]) { ++Son; }
							FDuvarParcasi D;
							D.Kat = K;
							D.Merkez = FVector2D(OrjX + (I + 0.5f) * Hucre, OrjY + (J + Son + 1) * 0.5f * Hucre);
							D.Boyut = FVector2D(Hucre, (Son - J + 1) * Hucre);
							D.YawRad = 0.f;
							Duvarlar.Add(D);
							MinX = FMath::Min(MinX, D.Merkez.X - Hucre * 0.5f);
							MaksX = FMath::Max(MaksX, D.Merkez.X + Hucre * 0.5f);
							MinY = FMath::Min(MinY, D.Merkez.Y - D.Boyut.Y * 0.5f);
							MaksY = FMath::Max(MaksY, D.Merkez.Y + D.Boyut.Y * 0.5f);
							J = Son + 1;
						}
					}
				}
			}

			// Merdiven bölgesindeki duvar parçalarını işaretle (basamak kenarları "barkod" gibi görünüyordu).
			if (Harita && Harita->Hazir())
			{
				const int32 HNX = Harita->GetNX();
				const int32 HNY = Harita->GetNY();
				for (FDuvarParcasi& D : Duvarlar)
				{
					const int32 I = FMath::FloorToInt((D.Merkez.X - Harita->GetKose().X) / Harita->GetAdim());
					const int32 J = FMath::FloorToInt((D.Merkez.Y - Harita->GetKose().Y) / Harita->GetAdim());
					if (I < 0 || J < 0 || I >= HNX || J >= HNY || D.Kat >= Harita->GetKatZ().Num()) { continue; }
					const int32 B = Harita->GetHucreler()[(D.Kat * HNX + I) * HNY + J];
					if (B != INDEX_NONE && Harita->BolgeAdi(B).Contains(TEXT("Merdiven"))) { D.bMerdiven = true; }
				}
			}

			// Kapılar: bp_kapı örneklerinin kapı modeli (yaprağın uzun ekseni = bileşenin X'i).
			Kapilar.Reset();
			if (Dunya)
			{
				for (TActorIterator<AActor> It(Dunya); It; ++It)
				{
					AActor* A = *It;
					if (!A->GetClass()->GetName().StartsWith(TEXT("bp_kap"))) { continue; }
					const UStaticMeshComponent* M = nullptr;
					for (const UActorComponent* C : A->GetComponents())
					{
						if (C->GetName() == TEXT("kapımodeli")) { M = Cast<UStaticMeshComponent>(C); break; }
					}
					const FVector Org = M ? M->Bounds.Origin : A->GetActorLocation();
					const FVector Ileri = M ? M->GetForwardVector() : A->GetActorForwardVector();
					FKapi Kp;
					Kp.Aktor = A;
					Kp.Merkez = FVector2D(Org.X, Org.Y);
					Kp.Eksen = FVector2D(Ileri.X, Ileri.Y).GetSafeNormal();
					float En = FLT_MAX;
					for (int32 K = 0; K < KatZ.Num(); ++K)
					{
						const float D = FMath::Abs(static_cast<float>(Org.Z) - KatZ[K]);
						if (D < En) { En = D; Kp.Kat = K; }
					}
					Kapilar.Add(Kp);
				}
			}

			// Oda adları: tarayıcının adlandırdığı (koridor olmayan) bölgelerin hücre merkezleri.
			if (Harita && Harita->Hazir())
			{
				const int32 NK = Harita->GetKatZ().Num();
				const int32 NX = Harita->GetNX();
				const int32 NY = Harita->GetNY();
				for (int32 K = 0; K < NK; ++K)
				{
					TMap<int32, FVector3f> Toplam;   // X: sum I, Y: sum J, Z: adet
					for (int32 I = 0; I < NX; ++I)
					{
						for (int32 J = 0; J < NY; ++J)
						{
							const int32 B = Harita->GetHucreler()[(K * NX + I) * NY + J];
							if (B == INDEX_NONE) { continue; }
							FVector3f& T = Toplam.FindOrAdd(B, FVector3f::ZeroVector);
							T.X += I; T.Y += J; T.Z += 1.f;
						}
					}
					int32 KorAnahtar = INDEX_NONE;
					float KorAdet = 0.f;
					for (const TPair<int32, FVector3f>& T : Toplam)
					{
						if (Harita->BolgeAdi(T.Key).Contains(TEXT("koridoru")) && !Harita->BolgeAdi(T.Key).Contains(TEXT("dış")) && T.Value.Z > KorAdet) { KorAdet = T.Value.Z; KorAnahtar = T.Key; }
					}
					for (const TPair<int32, FVector3f>& T : Toplam)
					{
						if (T.Value.Z < 12.f) { continue; }
						const FString Ad = Harita->BolgeAdi(T.Key);
						const bool bKor = Ad.Contains(TEXT("koridoru"));
						if (Ad.IsEmpty() || (bKor && T.Key != KorAnahtar)) { continue; }
						const int32 KatIx = Ad.Find(TEXT("Kat "), ESearchCase::IgnoreCase);
						FOdaYazisi O;
						O.Kat = K;
						O.Ad = bKor ? FString(TEXT("Ana Koridor")) : ((KatIx != INDEX_NONE) ? Ad.RightChop(KatIx + 4) : Ad);
						O.Konum = FVector2D(
							Harita->GetKose().X + (T.Value.X / T.Value.Z) * Harita->GetAdim(),
							Harita->GetKose().Y + (T.Value.Y / T.Value.Z) * Harita->GetAdim());
						Yazilar.Add(O);
						if (!bKor) { OdaKutusuEkle(K, T.Key, Ad); }
					}
				}
			}
		}

		/** Bölgenin hücre sınırlarını en yakın duvar çizgisine kadar genişletir (hücreler duvara ~40 cm uzakta biter). */
		void OdaKutusuEkle(int32 K, int32 Bolge, const FString& Ad) const
		{
			const int32 NX = Harita->GetNX(), NY = Harita->GetNY();
			TArray<int32> Satir, Sutun;
			Satir.Init(0, NX); Sutun.Init(0, NY);
			for (int32 I = 0; I < NX; ++I)
			{
				for (int32 J = 0; J < NY; ++J)
				{
					if (Harita->GetHucreler()[(K * NX + I) * NY + J] == Bolge) { ++Satir[I]; ++Sutun[J]; }
				}
			}
			auto Uc = [](const TArray<int32>& D, int32& A, int32& B)   // tek tük taşan hücre kutuyu şişirmesin
			{
				A = D.IndexOfByPredicate([](int32 N) { return N >= 2; });
				B = D.FindLastByPredicate([](int32 N) { return N >= 2; });
			};
			int32 I0, I1, J0, J1;
			Uc(Satir, I0, I1); Uc(Sutun, J0, J1);
			if (I0 == INDEX_NONE || J0 == INDEX_NONE) { return; }
			const double A = Harita->GetAdim();
			const FVector2D Ks = Harita->GetKose();
			const FBox2D H(FVector2D(Ks.X + I0 * A, Ks.Y + J0 * A), FVector2D(Ks.X + I1 * A, Ks.Y + J1 * A));
			FBox2D G(H.Min - FVector2D(30, 30), H.Max + FVector2D(30, 30));
			double Uzak[4] = { 230, 230, 230, 230 };   // X-, X+, Y-, Y+ yönünde en yakın duvar
			for (const FDuvarParcasi& D : Duvarlar)
			{
				if (D.Kat != K || D.YawRad != 0.f || FMath::Max(D.Boyut.X, D.Boyut.Y) < 70.0) { continue; }
				const FVector2D D0 = D.Merkez - D.Boyut * 0.5, D1 = D.Merkez + D.Boyut * 0.5;
				auto Dene = [&Uzak](int32 No, double Mesafe, double& Sinir, double Yer)
				{
					if (Mesafe > -15.0 && Mesafe < Uzak[No]) { Uzak[No] = Mesafe; Sinir = Yer; }
				};
				if (D.Boyut.X < D.Boyut.Y)   // sabit X'te duran duvar
				{
					if (FMath::Min(D1.Y, H.Max.Y) - FMath::Max(D0.Y, H.Min.Y) < 0.25 * (H.Max.Y - H.Min.Y)) { continue; }
					Dene(0, H.Min.X - D.Merkez.X, G.Min.X, D.Merkez.X);
					Dene(1, D.Merkez.X - H.Max.X, G.Max.X, D.Merkez.X);
				}
				else
				{
					if (FMath::Min(D1.X, H.Max.X) - FMath::Max(D0.X, H.Min.X) < 0.25 * (H.Max.X - H.Min.X)) { continue; }
					Dene(2, H.Min.Y - D.Merkez.Y, G.Min.Y, D.Merkez.Y);
					Dene(3, D.Merkez.Y - H.Max.Y, G.Max.Y, D.Merkez.Y);
				}
			}
			Kutular.Add({ K, UKatPlaniWidget::OdaKimligi(Ad), G });
		}

		UWorld* Dunya = nullptr;
		UMahzenHaritaAltSistemi* Harita = nullptr;
		FSlateRoundedBoxBrush Nokta = FSlateRoundedBoxBrush(FLinearColor::Blue, 9.f);
		FSlateRoundedBoxBrush NoktaHalka = FSlateRoundedBoxBrush(FLinearColor::White, 12.f);

		FSlateRoundedBoxBrush MuhurHalka = FSlateRoundedBoxBrush(FLinearColor::Red, 20.f);
		FSlateRoundedBoxBrush NabizHalka = FSlateRoundedBoxBrush(FLinearColor::Transparent, 30.f);
		FSlateRoundedBoxBrush HaleFirca = FSlateRoundedBoxBrush(FLinearColor::White, 8.f);
		FSlateRoundedBoxBrush DiskFirca = FSlateRoundedBoxBrush(FLinearColor::White);
		mutable FSlateBrush ParsomenFirca;
		mutable TStrongObjectPtr<UTexture2D> ParsomenDoku;
		mutable bool bParsomenDenendi = false;

		// Duvar/kapı/oda verisi TÜM panellerce paylaşılır (H haritası + envanter) ve dünya değişene kadar korunur.
		static inline bool bHazirlandi = false;
		static inline TWeakObjectPtr<UWorld> HazirDunya;
		static inline TArray<float> KatZ;
		static inline TArray<FDuvarParcasi> Duvarlar;
		static inline TArray<FOdaYazisi> Yazilar;
		static inline TArray<FKapi> Kapilar;
		static inline TArray<FOdaKutusu> Kutular;
		static inline float MinX = 0.f, MaksX = 0.f, MinY = 0.f, MaksY = 0.f;

	};

	// ===================== envanter planı =====================

	/** Envanterin orta sütunu: her oda durumunun rengine boyanır, içinde simge + ad + kısa durum yazar. Duvar/kapı verisi H haritasıyla ortak. */
	class SEnvanterPlani : public SHaritaPaneli
	{
	public:
		int32 Kat = 0;             // 0 tabanlı
		FString Secili;            // FPlanOda::Kimlik
		FString Uzerinde;
		TArray<FPlanOda> Odalar;

		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(400.f, 400.f); }

		/** Ekran noktasındaki odanın kimliği; oda yoksa boş. */
		FString OdaBul(const FVector2D& EkranNoktasi) const
		{
			const FGeometry& Geo = GetCachedGeometry();
			if (!Geo.IsUnderLocation(EkranNoktasi)) { return FString(); }
			const FVector2D Y = Geo.AbsoluteToLocal(EkranNoktasi);
			const FOlcek O = OlcekAl(Geo);
			for (const FOdaKutusu& K : Kutular)
			{
				if (K.Kat == Kat && O.Kutu(K.Kutu).IsInside(Y) && Bul(K.Kimlik)) { return K.Kimlik; }
			}
			return FString();
		}

		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geo, const FSlateRect& Kirp,
			FSlateWindowElementList& Liste, int32 Katman, const FWidgetStyle& Stil, bool bEtkin) const override
		{
			if (!Dunya) { return Katman; }
			Hazirla();
			const FSlateBrush* Beyaz = FCoreStyle::Get().GetBrush("WhiteBrush");
			const TSharedRef<FSlateFontMeasure> Olcu = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
			auto Yaz = [&](const FString& M, const FVector2D& Orta, int32 Boyut, const FLinearColor& R, int32 K, bool bKalin)
			{
				const FSlateFontInfo F = FCoreStyle::GetDefaultFontStyle(bKalin ? "Bold" : "Regular", Boyut);
				const FVector2D B = Olcu->Measure(M, F);
				FSlateDrawElement::MakeText(Liste, K, Geo.ToPaintGeometry(FVector2f(B), FSlateLayoutTransform(FVector2f(Orta - B * 0.5f))), M, F, ESlateDrawEffect::None, R);
			};
			auto Kutucuk = [&](const FVector2D& Sol, const FVector2D& Boyut, const FLinearColor& R, int32 K, const FSlateBrush* F = nullptr)
			{
				FSlateDrawElement::MakeBox(Liste, K, Geo.ToPaintGeometry(FVector2f(Boyut), FSlateLayoutTransform(FVector2f(Sol))), F ? F : Beyaz, ESlateDrawEffect::None, R);
			};
			auto Cizgi = [&](const TArray<FVector2f>& N, const FLinearColor& R, float Kalinlik, int32 K)
			{
				FSlateDrawElement::MakeLines(Liste, K, Geo.ToPaintGeometry(), N, ESlateDrawEffect::None, R, true, Kalinlik);
			};
			const FVector2D Alan = Geo.GetLocalSize();
			if (Duvarlar.Num() == 0)
			{
				Yaz(TEXT("Kat planı henüz hazır değil"), Alan * 0.5, 16, GPlanSonuk, Katman, false);
				return Katman;
			}
			const FOlcek O = OlcekAl(Geo);
			const float Nabiz = 0.5f + 0.5f * FMath::Sin(static_cast<float>(FPlatformTime::Seconds()) * 4.f);

			// --- oda zeminleri ---
			for (const FOdaKutusu& K : Kutular)
			{
				const FPlanOda* Od = K.Kat == Kat ? Bul(K.Kimlik) : nullptr;
				if (!Od) { continue; }
				const FBox2D B = O.Kutu(K.Kutu);
				FLinearColor Zemin = PlanZemini(Od->Durum);
				if (Od->Durum == EPlanDurum::Yapilacak) { Zemin = Zemin * (0.85f + 0.35f * Nabiz); Zemin.A = 1.f; }
				if (K.Kimlik == Uzerinde || K.Kimlik == Secili) { Zemin = Zemin * 1.5f; Zemin.A = 1.f; }
				Kutucuk(B.Min, B.GetSize(), Zemin, Katman);
			}

			// --- duvarlar ---
			for (const FDuvarParcasi& D : Duvarlar)
			{
				if (D.Kat != Kat || FMath::Max(D.Boyut.X, D.Boyut.Y) < 70.f) { continue; }
				FVector2D B(D.Boyut.X * O.S, D.Boyut.Y * O.S);
				const bool bXKisa = B.X < B.Y;
				(bXKisa ? B.X : B.Y) = 3.f;
				const FVector2D Orta = O.Nokta(D.Merkez);
				FSlateDrawElement::MakeRotatedBox(Liste, Katman + 1, Geo.ToPaintGeometry(FVector2f(B), FSlateLayoutTransform(FVector2f(Orta - B * 0.5f))),
					Beyaz, ESlateDrawEffect::None, D.YawRad + HALF_PI, TOptional<FVector2f>(), FSlateDrawElement::RelativeToElement, GPlanDuvar);
			}

			// --- kapılar: boşlukta tek çizgi; kilitli = koyu sürgü, açık = açık renk ince çizgi, seçili odanınki amber ---
			for (const FKapi& Kp : Kapilar)
			{
				if (Kp.Kat != Kat) { continue; }
				bool bAcik = false, bMuhurlu = false;
				FString Kimlik;
				if (const AActor* A = Kp.Aktor.Get())
				{
					const FBoolProperty* P1 = FindFProperty<FBoolProperty>(A->GetClass(), TEXT("bKilidiAcildi"));
					const FBoolProperty* P2 = FindFProperty<FBoolProperty>(A->GetClass(), TEXT("bMuhurlenmis"));
					bAcik = P1 && P1->GetPropertyValue_InContainer(A);
					bMuhurlu = P2 && P2->GetPropertyValue_InContainer(A);
					Kimlik = UKatPlaniWidget::OdaKimligi(KapiMetniOku(A, TEXT("GerekliMuhurAdi")));
				}
				const bool bSec = !Kimlik.IsEmpty() && Kimlik == Secili;
				const FVector2D C = O.Nokta(Kp.Merkez), Eks(-Kp.Eksen.Y, Kp.Eksen.X);
				const double Yari = FMath::Max(Kp.Genislik * O.S, 16.0) * 0.5;
				const FLinearColor R = bMuhurlu ? GPlanKan : bAcik ? GPlanYesil : FLinearColor(0.30f, 0.27f, 0.23f, 1.f);
				if (bSec) { Cizgi({ FVector2f(C - Eks * (Yari + 4)), FVector2f(C + Eks * (Yari + 4)) }, GPlanAmber, 13.f, Katman + 2); }
				Cizgi({ FVector2f(C - Eks * Yari), FVector2f(C + Eks * Yari) }, R, 7.f, Katman + 3);
			}

			// --- seçili / üzerine gelinen odanın çerçevesi ---
			for (const FOdaKutusu& K : Kutular)
			{
				const bool bSec = K.Kimlik == Secili;
				if (K.Kat != Kat || (!bSec && K.Kimlik != Uzerinde) || !Bul(K.Kimlik)) { continue; }
				const FBox2D B = O.Kutu(K.Kutu);
				const FVector2f A(B.Min), Z(B.Max);
				Cizgi({ A, FVector2f(Z.X, A.Y), Z, FVector2f(A.X, Z.Y), A }, bSec ? GPlanAmber : GPlanSonuk, bSec ? 4.f : 2.f, Katman + 2);
			}

			// --- oda içi: simge, ad, durum ---
			for (const FOdaKutusu& K : Kutular)
			{
				const FPlanOda* Od = K.Kat == Kat ? Bul(K.Kimlik) : nullptr;
				if (!Od) { continue; }
				const FBox2D B = O.Kutu(K.Kutu);
				const FVector2D C = B.GetCenter();
				const FLinearColor R = PlanRengi(Od->Durum);
				int32 Pt = 16;
				while (Pt > 10 && Olcu->Measure(Od->Ad, FCoreStyle::GetDefaultFontStyle("Bold", Pt)).X > B.GetSize().X - 8.0) { --Pt; }
				EnvanterSimgeCiz(Liste, Katman + 4, Geo, C - FVector2D(0, 27), 30.f, PlanSimgesi(Od->Durum), R);
				Yaz(Od->Ad, C + FVector2D(0, 3), Pt, Od->Durum == EPlanDurum::Kilitli ? GPlanSonuk : GPlanKemik, Katman + 5, true);
				Yaz(Od->Kisa, C + FVector2D(0, 23), 12, R, Katman + 5, false);
			}

			// --- oyuncular ---
			const APlayerController* PC = Dunya->GetFirstPlayerController();
			for (TActorIterator<APawn> It(Dunya); It; ++It)
			{
				const APlayerState* PS = It->GetPlayerState();
				if (!PS || PS->IsABot() || KatNo(It->GetActorLocation().Z) != Kat) { continue; }
				const bool bBen = PC && PC->GetPawn() == *It;
				const FLinearColor R = bBen ? FLinearColor::White : GPlanMavi;
				const FVector2D P = O.Nokta(FVector2D(It->GetActorLocation()));
				const float A = FMath::DegreesToRadians(static_cast<float>(It->GetBaseAimRotation().Yaw));
				const FVector2D Yon(-FMath::Sin(A), FMath::Cos(A)), Yan(-Yon.Y, Yon.X);
				const float H = 30.f + 14.f * Nabiz;
				Kutucuk(P - FVector2D(H, H) * 0.5, FVector2D(H, H), FLinearColor(R.R, R.G, R.B, 0.16f), Katman + 6, &DiskFirca);
				Kutucuk(P - FVector2D(11, 11), FVector2D(22, 22), FLinearColor(0.004f, 0.003f, 0.003f, 1.f), Katman + 6, &DiskFirca);
				Kutucuk(P - FVector2D(7, 7), FVector2D(14, 14), R, Katman + 7, &DiskFirca);
				Cizgi({ FVector2f(P + Yon * 13 + Yan * 8), FVector2f(P + Yon * 23), FVector2f(P + Yon * 13 - Yan * 8) }, R, 3.5f, Katman + 7);
				const FString Ad = bBen ? FString(TEXT("SEN")) : PS->GetPlayerName().Left(12);
				const FVector2D AdB = Olcu->Measure(Ad, FCoreStyle::GetDefaultFontStyle("Bold", 11)) + FVector2D(10, 2);
				const FVector2D AdC = P + FVector2D(0, bBen ? -30 : 32);   // sen üstte, arkadaş altta: yan yana durunca adlar binmesin
				Kutucuk(AdC - AdB * 0.5, AdB, FLinearColor(0.004f, 0.003f, 0.003f, 0.9f), Katman + 7, &HaleFirca);
				Yaz(Ad, AdC, 11, R, Katman + 8, true);
			}
			return Katman + 8;
		}

	private:
		struct FOlcek
		{
			float S = 1.f;
			FVector2D Bas = FVector2D::ZeroVector;
			/** Dünya X,Y -> ekran: üst = küçük X, sağ = küçük Y. */
			FVector2D Nokta(const FVector2D& D) const { return Bas + FVector2D((MaksY - D.Y) * S, (D.X - MinX) * S); }
			FBox2D Kutu(const FBox2D& K) const { return FBox2D(Nokta(FVector2D(K.Min.X, K.Max.Y)), Nokta(FVector2D(K.Max.X, K.Min.Y))); }
		};

		FOlcek OlcekAl(const FGeometry& Geo) const
		{
			constexpr double Pay = 14.0;
			const FVector2D A = Geo.GetLocalSize();
			const double G = FMath::Max(1.f, MaksY - MinY), Y = FMath::Max(1.f, MaksX - MinX);
			FOlcek O;
			O.S = static_cast<float>(FMath::Min((A.X - 2 * Pay) / G, (A.Y - 2 * Pay) / Y));
			O.Bas = FVector2D((A.X - O.S * G) * 0.5, (A.Y - O.S * Y) * 0.5);
			return O;
		}

		const FPlanOda* Bul(const FString& Kimlik) const { return Odalar.FindByPredicate([&](const FPlanOda& X) { return X.Kimlik == Kimlik; }); }

		static int32 KatNo(double Z)
		{
			int32 En = 0;
			for (int32 K = 1; K < KatZ.Num(); ++K) { if (FMath::Abs(Z - KatZ[K]) < FMath::Abs(Z - KatZ[En])) { En = K; } }
			return En;
		}
	};
}

// ===================== ortak durum dili (liste, plan ve lejant aynı renk + simgeyi kullanır) =====================

FLinearColor PlanRengi(EPlanDurum D)
{
	return D == EPlanDurum::Lanetli ? FLinearColor::FromSRGBColor(FColor(0xe8, 0x6a, 0x5c)) : D == EPlanDurum::Yapilacak ? GPlanAmber
		: D == EPlanDurum::Acik ? GPlanYesil : GPlanSonuk;
}

FLinearColor PlanZemini(EPlanDurum D)
{
	return FLinearColor::FromSRGBColor(D == EPlanDurum::Lanetli ? FColor(0x45, 0x12, 0x12) : D == EPlanDurum::Yapilacak ? FColor(0x45, 0x33, 0x12)
		: D == EPlanDurum::Acik ? FColor(0x1e, 0x2c, 0x21) : FColor(0x1a, 0x17, 0x15));
}

EEnvanterSimge PlanSimgesi(EPlanDurum D)
{
	return D == EPlanDurum::Lanetli ? EEnvanterSimge::Alev : D == EPlanDurum::Yapilacak ? EEnvanterSimge::Unlem
		: D == EPlanDurum::Acik ? EEnvanterSimge::Kapi : EEnvanterSimge::Kilit;
}

void EnvanterSimgeCiz(FSlateWindowElementList& Liste, int32 Katman, const FGeometry& Geo, const FVector2D& Merkez, float Boyut, EEnvanterSimge Simge, const FLinearColor& Renk)
{
	const double O = Boyut / 40.0;   // simgeler 40x40'lık karede tanımlı
	const FVector2D Kose = Merkez - FVector2D(Boyut, Boyut) * 0.5;
	auto Ciz = [&](std::initializer_list<FVector2f> N, float Kalinlik = 2.6f)
	{
		TArray<FVector2f> D;
		for (const FVector2f& P : N) { D.Add(FVector2f(Kose + FVector2D(P) * O)); }
		FSlateDrawElement::MakeLines(Liste, Katman, Geo.ToPaintGeometry(), D, ESlateDrawEffect::None, Renk, true, FMath::Max(1.4f, Kalinlik * static_cast<float>(O)));
	};
	auto Yay = [&](float X, float Y, float R, float A0, float A1, float Kalinlik = 2.6f)
	{
		TArray<FVector2f> D;
		for (int32 i = 0; i <= 24; ++i)
		{
			const float A = FMath::DegreesToRadians(FMath::Lerp(A0, A1, i / 24.f));
			D.Add(FVector2f(Kose + FVector2D(X + R * FMath::Cos(A), Y + R * FMath::Sin(A)) * O));
		}
		FSlateDrawElement::MakeLines(Liste, Katman, Geo.ToPaintGeometry(), D, ESlateDrawEffect::None, Renk, true, FMath::Max(1.4f, Kalinlik * static_cast<float>(O)));
	};
	switch (Simge)
	{
	case EEnvanterSimge::Kilit:
		Ciz({ {10, 18}, {30, 18}, {30, 33}, {10, 33}, {10, 18}, {30, 18} });
		Yay(20, 15, 7, 180, 360); Ciz({ {13, 15}, {13, 18} }); Ciz({ {27, 15}, {27, 18} }); Ciz({ {20, 23}, {20, 28} }, 3.f);
		break;
	case EEnvanterSimge::Kapi:   // aralık kapı
		Ciz({ {8, 34}, {32, 34} }); Ciz({ {11, 34}, {11, 6}, {29, 6}, {29, 34} }); Ciz({ {11, 6}, {22, 10}, {22, 38}, {11, 34} }); Ciz({ {18, 22}, {18, 25} }, 3.f);
		break;
	case EEnvanterSimge::Alev:
		Ciz({ {21, 5}, {22, 11}, {27, 17}, {30, 23}, {28, 31}, {20, 35}, {12, 31}, {10, 23}, {13, 16}, {17, 20}, {17, 12}, {21, 5} });
		Ciz({ {20, 22}, {24, 27}, {22, 32}, {18, 32}, {16, 27}, {20, 22} }, 2.f);
		break;
	case EEnvanterSimge::Anahtar:
		Yay(12, 20, 7, 0, 360); Ciz({ {19, 20}, {35, 20}, {35, 27} }); Ciz({ {29, 20}, {29, 25} });
		break;
	case EEnvanterSimge::Unlem:
		Yay(20, 20, 16, 0, 360); Ciz({ {20, 11}, {20, 22} }, 3.6f); Ciz({ {20, 27}, {20, 29} }, 3.6f);
		break;
	case EEnvanterSimge::Tik:
		Ciz({ {9, 21}, {17, 29}, {32, 11} }, 3.6f);
		break;
	case EEnvanterSimge::Bos:
		Yay(20, 20, 10, 0, 360, 2.f);
		break;
	case EEnvanterSimge::Cakmak:
		Ciz({ {13, 18}, {27, 18}, {27, 36}, {13, 36}, {13, 18}, {27, 18} }); Ciz({ {17, 18}, {17, 13}, {23, 13}, {23, 18} }); Ciz({ {20, 11}, {17, 7}, {20, 2}, {23, 7}, {20, 11} }, 2.f);
		break;
	case EEnvanterSimge::Gaz:
		Ciz({ {12, 14}, {28, 14}, {28, 36}, {12, 36}, {12, 14}, {28, 14} }); Ciz({ {16, 14}, {18, 9}, {22, 9}, {24, 14} }); Ciz({ {20, 9}, {20, 4} }); Ciz({ {12, 21}, {28, 21} }, 2.f); Ciz({ {12, 29}, {28, 29} }, 2.f);
		break;
	case EEnvanterSimge::Pil:
		Ciz({ {5, 13}, {32, 13}, {32, 27}, {5, 27}, {5, 13}, {32, 13} }); Ciz({ {35, 17}, {35, 23} }, 3.6f); Ciz({ {20, 15}, {15, 21}, {21, 20}, {17, 25} }, 2.2f);
		break;
	case EEnvanterSimge::Kalp:
		Yay(13.5f, 14, 7.5f, 150, 345); Yay(26.5f, 14, 7.5f, 195, 390); Ciz({ {7, 18}, {20, 34}, {33, 18} });
		break;
	case EEnvanterSimge::Siringa:
		Ciz({ {6, 34}, {13, 27} }, 2.f); Ciz({ {11, 25}, {15, 29}, {29, 15}, {25, 11}, {11, 25} }); Ciz({ {27, 13}, {33, 7} }); Ciz({ {30, 4}, {36, 10} }); Ciz({ {18, 22}, {21, 25} }, 2.f); Ciz({ {22, 18}, {25, 21} }, 2.f);
		break;
	}
}

bool UHaritaEkraniAltSistemi::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* W = Cast<UWorld>(Outer);
	return W && W->IsGameWorld() && W->GetNetMode() != NM_DedicatedServer;
}

void UHaritaEkraniAltSistemi::Deinitialize()
{
	Kapat();
	Super::Deinitialize();
}

void UHaritaEkraniAltSistemi::Kapat()
{
	if (Pencere.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(Pencere.ToSharedRef());
	}
	Pencere.Reset();
}

void UHaritaEkraniAltSistemi::Degistir()
{
	if (Pencere.IsValid())
	{
		Kapat();
		return;
	}

	UWorld* W = GetWorld();
	UMahzenHaritaAltSistemi* Harita = W ? W->GetSubsystem<UMahzenHaritaAltSistemi>() : nullptr;
	if (!W || !GEngine || !GEngine->GameViewport)
	{
		return;
	}

	TSharedRef<SHaritaPaneli> Panel = SNew(SHaritaPaneli, W, Harita);
	Pencere = SNew(SBox)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			Panel
		];
	GEngine->GameViewport->AddViewportWidgetContent(Pencere.ToSharedRef(), 70);
}

void UHaritaEkraniAltSistemi::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UWorld* W = GetWorld();
	if (!W)
	{
		return;
	}

	const bool bEnvanter = UEnvanterEkrani::Aktif() != nullptr;   // envanterin kendi planı var: parşömen üstüne binmesin
	if (Pencere.IsValid() && (bEnvanter || UOyunDurumu::Mod() != EOyunModu::Oynanis))
	{
		Kapat();
		return;
	}

	// Ağır duvar taraması oyun başlayınca bir kez (envanter ve H haritası aynı önbelleği kullanır).
	if (!bIsitildi && UOyunDurumu::Mod() == EOyunModu::Oynanis)
	{
		OynanisSuresi += DeltaTime;
		UMahzenHaritaAltSistemi* Hrt = W->GetSubsystem<UMahzenHaritaAltSistemi>();
		if (OynanisSuresi > 2.5f && Hrt && Hrt->Hazir())
		{
			bIsitildi = true;
			TSharedRef<SHaritaPaneli> Gecici = SNew(SHaritaPaneli, W, Hrt);
			Gecici->Onisle();
		}
	}

	if (UOyunDurumu::Mod() == EOyunModu::Oynanis) { MuhurTakipGuncelle(W); }   // 06.12: kim hangi odayı mühürledi

	APlayerController* PC = W->GetFirstPlayerController();
	if (PC && !bEnvanter && PC->IsLocalController() && UOyunDurumu::Mod() == EOyunModu::Oynanis
		&& PC->WasInputKeyJustPressed(EKeys::H))
	{
		Degistir();
	}
}

// ===================== envantere gömülen kat planı =====================

TSharedRef<SWidget> UKatPlaniWidget::RebuildWidget()
{
	UWorld* W = GetWorld();
	Panel = SNew(SEnvanterPlani, W, W ? W->GetSubsystem<UMahzenHaritaAltSistemi>() : nullptr);
	return Panel.ToSharedRef();
}

void UKatPlaniWidget::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	Panel.Reset();
}

void UKatPlaniWidget::Ayarla(int32 Kat, const FString& SeciliKimlik, const TArray<FPlanOda>& Odalar)
{
	if (!Panel.IsValid()) { TakeWidget(); }
	SEnvanterPlani* P = static_cast<SEnvanterPlani*>(Panel.Get());
	P->Kat = Kat - 1;
	P->Secili = SeciliKimlik;
	P->Odalar = Odalar;
}

void UKatPlaniWidget::UzerindeAyarla(const FString& Kimlik)
{
	if (Panel.IsValid()) { static_cast<SEnvanterPlani*>(Panel.Get())->Uzerinde = Kimlik; }
}

FString UKatPlaniWidget::OdaBul(const FVector2D& EkranNoktasi) const
{
	return Panel.IsValid() ? static_cast<const SEnvanterPlani*>(Panel.Get())->OdaBul(EkranNoktasi) : FString();
}

FString UKatPlaniWidget::OdaKimligi(const FString& Ad)
{
	FString R;
	for (const TCHAR C : Ad)
	{
		switch (static_cast<uint32>(C))   // FString::ToLower Türkçe harfleri çevirmiyor
		{
		case 0xC7: R.AppendChar(static_cast<TCHAR>(0xE7)); break;    // Ç
		case 0x11E: R.AppendChar(static_cast<TCHAR>(0x11F)); break;  // Ğ
		case 0x130: R.AppendChar(TEXT('i')); break;                  // İ
		case 0xD6: R.AppendChar(static_cast<TCHAR>(0xF6)); break;    // Ö
		case 0x15E: R.AppendChar(static_cast<TCHAR>(0x15F)); break;  // Ş
		case 0xDC: R.AppendChar(static_cast<TCHAR>(0xFC)); break;    // Ü
		default: R.AppendChar(FChar::ToLower(C)); break;
		}
	}
	R.RemoveFromEnd(TEXT(" mührü"));
	R.RemoveFromEnd(TEXT(" anahtarı"));
	return R.TrimStartAndEnd();
}
