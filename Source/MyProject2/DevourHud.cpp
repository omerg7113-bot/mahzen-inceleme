#include "DevourHud.h"

#include "Misc/App.h"
#include "OyunDurumu.h"
#include "Rendering/DrawElements.h"

void SDevourFenerHalka::Construct(const FArguments& Args)
{
	SetVisibility(EVisibility::HitTestInvisible);
}

void SDevourFenerHalka::Ayarla(float InYuzde, bool bInFenerAcik, const FLinearColor& InRenk)
{
	Yuzde = FMath::Clamp(InYuzde, 0.f, 1.f);
	bFenerAcik = bInFenerAcik;
	PilRengi = InRenk;
}

namespace
{
	void Cizgi(FSlateWindowElementList& L, int32 Layer, const FGeometry& G, const TArray<FVector2f>& Nokta, const FLinearColor& Renk, float Kalinlik)
	{
		if (Nokta.Num() >= 2 && Renk.A > 0.001f)
		{
			FSlateDrawElement::MakeLines(L, Layer, G.ToPaintGeometry(), Nokta, ESlateDrawEffect::None, Renk, true, Kalinlik);
		}
	}

	/** Yay: Bas..Bit (0..1 tur, 0 = tepe, saat yönünde). */
	void YayNoktalari(TArray<FVector2f>& Out, const FVector2f& Orta, float Yaricap, float Bas, float Bit)
	{
		const int32 Adim = FMath::Max(2, FMath::CeilToInt(FMath::Abs(Bit - Bas) * 64.f));
		for (int32 i = 0; i <= Adim; ++i)
		{
			const float T = FMath::Lerp(Bas, Bit, static_cast<float>(i) / Adim);
			const float Aci = T * 2.f * PI - 0.5f * PI;   // tepeden başla
			Out.Add(Orta + FVector2f(FMath::Cos(Aci), FMath::Sin(Aci)) * Yaricap);
		}
	}

	FVector2f Don(const FVector2f& P, float Aci)
	{
		const float C = FMath::Cos(Aci), S = FMath::Sin(Aci);
		return FVector2f(P.X * C - P.Y * S, P.X * S + P.Y * C);
	}
}

int32 SDevourFenerHalka::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	if (UOyunDurumu::Mod() != EOyunModu::Oynanis)
	{
		return LayerId;
	}

	const FVector2f Boyut = AllottedGeometry.GetLocalSize();
	const float O = FMath::Max(0.4f, Boyut.Y / 1080.f);   // 1080p'ye göre ölçek
	const FVector2f Orta(Boyut.X - 96.f * O, 90.f * O);
	const float R = 38.f * O;

	// Açık/kapalı yumuşak geçiş (yaklaşık 0.15 sn).
	static double SonZaman = 0.0;
	const double Simdi = FApp::GetCurrentTime();
	const float Dt = static_cast<float>(FMath::Clamp(Simdi - SonZaman, 0.0, 0.1));
	SonZaman = Simdi;
	AcikAlfa = FMath::FInterpConstantTo(AcikAlfa, bFenerAcik ? 1.f : 0.f, Dt, 7.f);

	const bool bDusuk = PilRengi.R > 0.8f && PilRengi.G < 0.4f;   // kırmızı eşik
	const float Nabiz = bDusuk && Yuzde > 0.f ? 0.65f + 0.35f * FMath::Sin(static_cast<float>(Simdi) * 7.f) : 1.f;
	const float Genel = FMath::Lerp(0.5f, 1.f, AcikAlfa) * Nabiz;

	const FLinearColor Mor(0.50f, 0.28f, 0.95f, 1.f);
	const FLinearColor HalkaRengi = bDusuk ? FLinearColor(1.0f, 0.22f, 0.18f, 1.f) : Mor;

	int32 L = LayerId;

	// 1) Parlama: dışa doğru sönen eşmerkezli halkalar
	for (int32 i = 0; i < 6; ++i)
	{
		TArray<FVector2f> Halka;
		YayNoktalari(Halka, Orta, R + (2.f + i * 2.6f) * O, 0.f, 1.f);
		FLinearColor C = HalkaRengi;
		C.A = 0.16f * Genel * (1.f - i / 6.f);
		Cizgi(OutDrawElements, L, AllottedGeometry, Halka, C, (3.f + i * 1.5f) * O);
	}

	// 2) Soluk tam halka + dolu yay (pil)
	{
		TArray<FVector2f> Tam;
		YayNoktalari(Tam, Orta, R, 0.f, 1.f);
		FLinearColor Iz = HalkaRengi;
		Iz.A = 0.28f * Genel;
		Cizgi(OutDrawElements, L + 1, AllottedGeometry, Tam, Iz, 3.f * O);

		if (Yuzde > 0.002f)
		{
			TArray<FVector2f> Yay;
			YayNoktalari(Yay, Orta, R, 0.f, Yuzde);
			FLinearColor Dolu = HalkaRengi;
			Dolu.A = 0.95f * Genel;
			Cizgi(OutDrawElements, L + 2, AllottedGeometry, Yay, Dolu, 5.5f * O);
		}
	}

	// 3) Tebeşirle çizilmiş diyagonal fener (kafa yukarı-sola, 35° eğik)
	{
		const float Egim = FMath::DegreesToRadians(-35.f);
		const float S = R * 0.82f;
		auto Nokta = [&](float X, float Y) { return Orta + Don(FVector2f(X, Y) * S, Egim); };

		TArray<FVector2f> Kafa = { Nokta(-0.34f, -0.50f), Nokta(0.34f, -0.50f), Nokta(0.20f, -0.20f), Nokta(-0.20f, -0.20f), Nokta(-0.34f, -0.50f) };
		TArray<FVector2f> Govde = { Nokta(-0.20f, -0.20f), Nokta(-0.17f, 0.50f), Nokta(0.17f, 0.50f), Nokta(0.20f, -0.20f) };
		TArray<FVector2f> Dugme = { Nokta(0.f, 0.02f), Nokta(0.f, 0.20f) };
		TArray<FVector2f> Isin1 = { Nokta(-0.24f, -0.62f), Nokta(-0.42f, -0.82f) };
		TArray<FVector2f> Isin2 = { Nokta(0.f, -0.66f), Nokta(0.f, -0.90f) };
		TArray<FVector2f> Isin3 = { Nokta(0.24f, -0.62f), Nokta(0.42f, -0.82f) };

		const float Beyaz = FMath::Lerp(0.55f, 1.f, AcikAlfa);
		const FLinearColor Krem(Beyaz, Beyaz, Beyaz * 0.98f, 0.95f);
		const FLinearColor Golge(0.f, 0.f, 0.f, 0.55f);
		for (const TArray<FVector2f>* P : { &Kafa, &Govde, &Dugme })
		{
			Cizgi(OutDrawElements, L + 3, AllottedGeometry, *P, Golge, 4.6f * O);
			Cizgi(OutDrawElements, L + 4, AllottedGeometry, *P, Krem, 2.2f * O);
		}
		// Işın çizgileri yalnız fener açıkken
		if (AcikAlfa > 0.05f)
		{
			FLinearColor Isin = Krem;
			Isin.A = 0.9f * AcikAlfa;
			for (const TArray<FVector2f>* P : { &Isin1, &Isin2, &Isin3 })
			{
				Cizgi(OutDrawElements, L + 4, AllottedGeometry, *P, Isin, 2.2f * O);
			}
		}
	}

	// 4) Sol üst: taşınan eşyanın tebeşir çizimi simgesi (Devour: sol üstte beyaz karalama simge)
	if (!EsyaId.IsEmpty())
	{
		const FVector2f IO(100.f * O, 84.f * O);
		const float S2 = 30.f * O;
		auto P = [&](float X, float Y) { return IO + FVector2f(X, Y) * S2; };
		auto Daire = [&](float CX, float CY, float Rr)
		{
			TArray<FVector2f> D;
			for (int32 i = 0; i <= 20; ++i)
			{
				const float A = i * 2.f * PI / 20.f;
				D.Add(P(CX + Rr * FMath::Cos(A), CY + Rr * FMath::Sin(A)));
			}
			return D;
		};
		auto Kutu = [&](float X0, float Y0, float X1, float Y1)
		{
			return TArray<FVector2f>{ P(X0, Y0), P(X1, Y0), P(X1, Y1), P(X0, Y1), P(X0, Y0) };
		};
		TArray<TArray<FVector2f>> Ciz;
		const FString Id = EsyaId.ToLower();
		auto Icerir = [&](const TCHAR* A) { return Id.Contains(A); };
		if (Icerir(TEXT("anahtar")) || Icerir(TEXT("key")))
		{
			Ciz.Add(Daire(-0.45f, -0.45f, 0.30f));
			Ciz.Add({ P(-0.24f, -0.24f), P(0.75f, 0.75f) });
			Ciz.Add({ P(0.45f, 0.45f), P(0.68f, 0.22f) });
			Ciz.Add({ P(0.62f, 0.62f), P(0.86f, 0.38f) });
		}
		else if (Icerir(TEXT("sigorta")))
		{
			Ciz.Add(Kutu(-0.26f, -0.50f, 0.26f, 0.50f));
			Ciz.Add({ P(-0.34f, -0.50f), P(0.34f, -0.50f) });
			Ciz.Add({ P(-0.34f, 0.50f), P(0.34f, 0.50f) });
			Ciz.Add({ P(-0.26f, -0.15f), P(0.26f, -0.15f) });
		}
		else if (Icerir(TEXT("yakit")) || Icerir(TEXT("bidon")))
		{
			Ciz.Add(Kutu(-0.50f, -0.30f, 0.50f, 0.75f));
			Ciz.Add({ P(0.05f, -0.30f), P(0.05f, -0.70f), P(0.40f, -0.70f), P(0.40f, -0.30f) });
			Ciz.Add({ P(-0.50f, -0.30f), P(-0.22f, -0.62f), P(-0.05f, -0.62f) });
			Ciz.Add({ P(-0.30f, 0.05f), P(0.30f, 0.05f) });
		}
		else if (Icerir(TEXT("kaset")))
		{
			Ciz.Add(Kutu(-0.80f, -0.50f, 0.80f, 0.50f));
			Ciz.Add(Daire(-0.35f, -0.05f, 0.20f));
			Ciz.Add(Daire(0.35f, -0.05f, 0.20f));
			Ciz.Add({ P(-0.45f, 0.50f), P(-0.30f, 0.28f), P(0.30f, 0.28f), P(0.45f, 0.50f) });
		}
		else if (Icerir(TEXT("foto")))
		{
			Ciz.Add(Kutu(-0.58f, -0.72f, 0.58f, 0.72f));
			Ciz.Add(Kutu(-0.42f, -0.56f, 0.42f, 0.18f));
			Ciz.Add({ P(-0.42f, 0.18f), P(-0.12f, -0.20f), P(0.08f, 0.02f), P(0.22f, -0.12f), P(0.42f, 0.18f) });
		}
		else if (Icerir(TEXT("mum")) || Icerir(TEXT("kibrit")))
		{
			Ciz.Add(Kutu(-0.20f, -0.10f, 0.20f, 0.75f));
			Ciz.Add({ P(0.f, -0.10f), P(-0.16f, -0.42f), P(0.f, -0.88f), P(0.16f, -0.42f), P(0.f, -0.10f) });
		}
		else if (Icerir(TEXT("kafatasi")))
		{
			Ciz.Add(Daire(0.f, -0.12f, 0.56f));
			Ciz.Add({ P(-0.30f, 0.32f), P(-0.30f, 0.70f), P(0.30f, 0.70f), P(0.30f, 0.32f) });
			Ciz.Add(Daire(-0.22f, -0.08f, 0.13f));
			Ciz.Add(Daire(0.22f, -0.08f, 0.13f));
		}
		else if (Icerir(TEXT("levye")))
		{
			Ciz.Add({ P(-0.62f, 0.72f), P(0.32f, -0.52f), P(0.58f, -0.52f), P(0.70f, -0.28f) });
			Ciz.Add({ P(-0.50f, 0.80f), P(0.44f, -0.44f) });
		}
		else if (Icerir(TEXT("telsiz")))
		{
			Ciz.Add(Kutu(-0.68f, -0.30f, 0.68f, 0.62f));
			Ciz.Add({ P(0.42f, -0.30f), P(0.62f, -0.90f) });
			Ciz.Add(Daire(-0.25f, 0.16f, 0.22f));
			Ciz.Add(Daire(0.36f, 0.10f, 0.10f));
		}
		else if (Icerir(TEXT("vana")))
		{
			Ciz.Add(Daire(0.f, 0.f, 0.62f));
			Ciz.Add(Daire(0.f, 0.f, 0.12f));
			Ciz.Add({ P(-0.62f, 0.f), P(0.62f, 0.f) });
			Ciz.Add({ P(0.f, -0.62f), P(0.f, 0.62f) });
		}
		else if (Icerir(TEXT("pim")))
		{
			Ciz.Add({ P(-0.10f, -0.70f), P(-0.10f, 0.50f) });
			Ciz.Add(Daire(-0.10f, 0.62f, 0.14f));
			Ciz.Add({ P(-0.30f, -0.70f), P(0.10f, -0.70f) });
		}
		else
		{
			// Bilinmeyen eşya: genel kutu/paket
			Ciz.Add(Kutu(-0.55f, -0.45f, 0.55f, 0.55f));
			Ciz.Add({ P(-0.55f, -0.45f), P(-0.30f, -0.75f), P(0.30f, -0.75f), P(0.55f, -0.45f) });
			Ciz.Add({ P(0.f, -0.45f), P(0.f, 0.55f) });
		}
		for (const TArray<FVector2f>& C : Ciz)
		{
			Cizgi(OutDrawElements, L + 5, AllottedGeometry, C, FLinearColor(0.f, 0.f, 0.f, 0.55f), 4.6f * O);
			Cizgi(OutDrawElements, L + 6, AllottedGeometry, C, FLinearColor(1.f, 1.f, 0.98f, 0.95f), 2.2f * O);
		}
	}

	return L + 8;
}
