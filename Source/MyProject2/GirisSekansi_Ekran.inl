// GirisSekansi.cpp tarafından dahil edilir: zaman çizelgesi sabitleri + Slate ekran/perde/girdi sınıfları (v3: korku sinema dili).
// Tasarım dayanağı: oyun içi belgeler (not sayfaları), CCTV/kamera kaydı görünümü (REC, zaman damgası, grenli görüntü),
// daktilo yazısı, kanla yazılmış başlık, el yazısı kırmızı notlar, film grenleri/çizikler/vinyet.

namespace
{
	bool GBekliyor = false;

	// ------------------------------------------------------------------ zaman çizelgesi (gerçek saniye)
	constexpr float T_S1 = 1.0f,  T_S1B = 4.4f;
	constexpr float T_S2 = 4.9f,  T_S2B = 8.1f;
	constexpr float T_S3 = 8.6f,  T_S3B = 11.8f;
	constexpr float T_DOC0 = 12.4f, T_DOC1 = 19.0f;      // ayin sayfası
	constexpr float T_A0 = 20.0f,  T_A1 = 25.0f;         // hol (kamera 01)
	constexpr float T_B0 = 26.2f,  T_B1 = 31.2f;         // tapınak (kamera 02)
	constexpr float T_M0 = 32.6f;                        // oda montajı başı
	constexpr float ODA_SURE = 1.4f;
	constexpr int32 ODA_SAYISI = 8;
	constexpr float T_M1 = T_M0 + ODA_SAYISI * ODA_SURE;   // 43.8
	constexpr float T_FLAS0 = 44.2f, T_FLAS1 = 44.6f;    // tek karelik kanlı yazı
	constexpr float T_BASLIK0 = 45.4f, T_BASLIK1 = 51.0f;
	constexpr float T_BILGI0 = 51.8f,  T_BILGI1 = 60.6f;  // notun üstüne kırmızı el yazısı: sayılar
	constexpr float T_NASIL0 = 61.2f,  T_NASIL1 = 73.0f;  // üç not kartı
	constexpr float T_OYUNA = 73.6f;                      // görünüm oyuncuya döner, perde açılır
	constexpr float T_PERDE_ACIK = 75.0f;
	constexpr float T_HEDEF0 = 75.6f,  T_HEDEF1 = 87.6f;
	constexpr float T_BITIS = 88.0f;

	struct FYazi { float Bas; float Bit; const TCHAR* Metin; float X; float Y; int32 Boyut; };
	const FYazi Yazilar[] = {
		{ T_S1,  T_S1B,  TEXT("MAHZEN KONAĞI\n1974"), 0.5f, 0.47f, 48 },
		{ T_S2,  T_S2B,  TEXT("Evin her odası bir mühürle kilitliydi."), 0.5f, 0.47f, 38 },
		{ T_S3,  T_S3B,  TEXT("Küçük Elif mühürlere dokunduğu gece,\nev uyandı."), 0.5f, 0.47f, 38 },
		{ 13.2f, 18.6f,  TEXT("Mühürler ayrı kaldıkça,\no duvarların içinde uyur."), 0.76f, 0.46f, 34 },
		{ 21.0f, 24.4f,  TEXT("Ama bir şey uyanmıştı."), 0.5f, 0.83f, 32 },
		{ 27.2f, 30.6f,  TEXT("Her gece koridorlarda dolaşır."), 0.5f, 0.83f, 32 },
		{ 40.9f, 43.5f,  TEXT("Seni yakalarsa, her şey biter."), 0.5f, 0.85f, 32 },
	};

	struct FCekim { float Bas; float Bit; FVector A; FVector B; FRotator RA; FRotator RB; float Fov; const TCHAR* Ad; };
	const FCekim Cekimler[] = {
		{ T_A0, T_A1, FVector(700, 2050, 430),  FVector(1100, 2050, 432), FRotator(-2, 0, 0),   FRotator(-2, 2, 0),   74.f, TEXT("CAM 01  ·  HOL") },
		{ T_B0, T_B1, FVector(1180, 3532, 436), FVector(1180, 3622, 430), FRotator(-5, 90, 0),  FRotator(-7, 90, 0),  72.f, TEXT("CAM 02  ·  TAPINAK") },
	};

	struct FOda { const TCHAR* Ad; const TCHAR* Alt; FVector Konum; float Yaw; };
	// Konumlar editörde capture_from ile tek tek doğrulandı (grup noktaları, göz hizası z=430).
	const FOda Odalar[ODA_SAYISI] = {
		{ TEXT("CAM 03  ·  DEPO"),        TEXT("1. KAT"), FVector(441, 1216, 430),  -128.f },
		{ TEXT("CAM 04  ·  KÜTÜPHANE"),   TEXT("1. KAT"), FVector(1443, 3138, 430), -136.f },
		{ TEXT("CAM 05  ·  MUTFAK"),      TEXT("1. KAT"), FVector(416, 3896, 430),  -128.f },
		{ TEXT("CAM 06  ·  OFİS"),        TEXT("1. KAT"), FVector(2490, 1752, 430), -133.f },
		{ TEXT("CAM 07  ·  SALON"),       TEXT("1. KAT"), FVector(323, 2611, 430),  -102.f },
		{ TEXT("CAM 08  ·  YATAK ODASI"), TEXT("1. KAT"), FVector(2362, 2953, 430), -105.f },
		{ TEXT("CAM 09  ·  ÇOCUK ODASI"), TEXT("1. KAT"), FVector(2248, 3572, 430), -153.f },
		{ TEXT("CAM 10  ·  MERDİVEN"),    TEXT("1. KAT"), FVector(1912, 779, 430),  180.f },
	};

	float Yumusat(float T) { T = FMath::Clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); }

	/** [Bas,Bit] aralığında 0->1->0 yumuşak görünüm. */
	float Pencere(float T, float Bas, float Bit, float Gecis)
	{
		return Yumusat((T - Bas) / Gecis) * Yumusat((Bit - T) / Gecis);
	}

	const FLinearColor KAN(0.62f, 0.05f, 0.05f, 1.f);
	const FLinearColor KREM(0.93f, 0.91f, 0.86f, 1.f);
	const FLinearColor MUREKKEP(0.14f, 0.10f, 0.08f, 1.f);

	FVector2f Dondur(const FVector2f& V, float Aci)
	{
		const float C = FMath::Cos(Aci), S = FMath::Sin(Aci);
		return FVector2f(V.X * C - V.Y * S, V.X * S + V.Y * C);
	}
}

// ====================================================================== ekran
class SGirisEkrani : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SGirisEkrani) {}
	SLATE_END_ARGS()

	void Construct(const FArguments&)
	{
		SetVisibility(EVisibility::HitTestInvisible);
		DaireFirca.DrawAs = ESlateBrushDrawType::RoundedBox;
		DaireFirca.TintColor = FLinearColor::White;
		DaireFirca.OutlineSettings.RoundingType = ESlateBrushRoundingType::HalfHeightRadius;
	}
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1.0, 1.0); }

	// Durum (denetleyici yazar)
	float T = 0.f;
	bool bNormal = true;
	float Cubuk = 0.f;
	float AtlaA = 0.f;
	float HedefA = 0.f;
	bool bKameraGorunumu = false;
	FString KameraAdi;
	int32 SayiOda = 0, SayiKasa = 0, SayiAnahtar = 0;
	FString HedefMetni, FenerTusu, EnvanterTusu, EtkTusu, NotTusu, KasaTusu, MuhurTusu;
	const UObject* DaktiloFont = nullptr;
	const UObject* ElFont = nullptr;
	FSlateBrush FircaMahzen, FircaRitual, FircaNotRitual, FircaNotEv, FircaKagit;
	bool bGlitch = false;

	void FircaKur(FSlateBrush& F, UTexture2D* Tex)
	{
		if (Tex)
		{
			F.SetResourceObject(Tex);
			F.ImageSize = FVector2f(static_cast<float>(Tex->GetSizeX()), static_cast<float>(Tex->GetSizeY()));
			F.DrawAs = ESlateBrushDrawType::Image;
			F.TintColor = FLinearColor::White;
		}
	}

	FSlateFontInfo Daktilo(int32 Boyut, float Alfa, int32 Kenar = 1) const
	{
		FSlateFontInfo F = DaktiloFont ? FSlateFontInfo(DaktiloFont, Boyut) : FCoreStyle::GetDefaultFontStyle("Regular", Boyut);
		if (Kenar > 0)
		{
			F.OutlineSettings.OutlineSize = Kenar;
			F.OutlineSettings.OutlineColor = FLinearColor(0.f, 0.f, 0.f, Alfa);
		}
		return F;
	}
	FSlateFontInfo El(int32 Boyut, float Alfa, int32 Kenar = 0) const
	{
		FSlateFontInfo F = ElFont ? FSlateFontInfo(ElFont, Boyut) : FCoreStyle::GetDefaultFontStyle("Bold", Boyut);
		if (Kenar > 0)
		{
			F.OutlineSettings.OutlineSize = Kenar;
			F.OutlineSettings.OutlineColor = FLinearColor(0.f, 0.f, 0.f, Alfa);
		}
		return F;
	}

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& G, const FSlateRect& Cull, FSlateWindowElementList& Out,
		int32 LayerId, const FWidgetStyle& Style, bool bParentEnabled) const override
	{
		const FVector2f B = G.GetLocalSize();
		int32 L = LayerId;
		TSharedRef<FSlateFontMeasure> Olcum = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();

		auto Kutu = [&](const FVector2f& Poz, const FVector2f& Boy, const FLinearColor& Renk)
		{
			FSlateDrawElement::MakeBox(Out, L++, G.ToPaintGeometry(Boy, FSlateLayoutTransform(Poz)), &Beyaz, ESlateDrawEffect::None, Renk);
		};
		auto Daire = [&](const FVector2f& Merkez, float Yaricap, const FLinearColor& Renk)
		{
			FSlateDrawElement::MakeBox(Out, L++, G.ToPaintGeometry(FVector2f(Yaricap * 2.f), FSlateLayoutTransform(Merkez - FVector2f(Yaricap))), &DaireFirca, ESlateDrawEffect::None, Renk);
		};
		auto Cizgi = [&](const TArray<FVector2f>& Nk, const FLinearColor& Renk, float Kalinlik)
		{
			FSlateDrawElement::MakeLines(Out, L++, G.ToPaintGeometry(), Nk, ESlateDrawEffect::None, Renk, true, Kalinlik);
		};
		auto Yazi = [&](const FString& Metin, const FSlateFontInfo& F, const FVector2f& Poz, const FLinearColor& Renk)
		{
			const FVector2f Boy = FVector2f(Olcum->Measure(Metin, F));
			FSlateDrawElement::MakeText(Out, L++, G.ToPaintGeometry(Boy, FSlateLayoutTransform(Poz)), Metin, F, ESlateDrawEffect::None, Renk);
		};
		// Döndürülmüş görsel (merkez, boyut, açı)
		auto Gorsel = [&](const FSlateBrush& Firca, const FVector2f& Merkez, const FVector2f& Boy, float Aci, const FLinearColor& Renk)
		{
			const FGeometry C = G.MakeChild(Boy, FSlateLayoutTransform(Merkez - Boy * 0.5f), FSlateRenderTransform(TQuat2<float>(Aci)), FVector2f(0.5f, 0.5f));
			FSlateDrawElement::MakeBox(Out, L++, C.ToPaintGeometry(), &Firca, ESlateDrawEffect::None, Renk);
		};
		// Döndürülmüş yazı (merkezli)
		auto DonukYazi = [&](const FString& Metin, const FSlateFontInfo& F, const FVector2f& Merkez, float Aci, const FLinearColor& Renk)
		{
			const FVector2f Boy = FVector2f(Olcum->Measure(Metin, F));
			const FGeometry C = G.MakeChild(Boy, FSlateLayoutTransform(Merkez - Boy * 0.5f), FSlateRenderTransform(TQuat2<float>(Aci)), FVector2f(0.5f, 0.5f));
			FSlateDrawElement::MakeText(Out, L++, C.ToPaintGeometry(), Metin, F, ESlateDrawEffect::None, Renk);
		};
		// Daktilo: yazı harf harf belirir. Satırlar kendi genişliğiyle ortalanır (tam metin ölçülür; kayma olmaz).
		auto Daktiloyla = [&](const FYazi& Y, float A, float Gecen, int32 BoyutOlcek)
		{
			const FSlateFontInfo F = Daktilo(Y.Boyut * BoyutOlcek / 100, A);
			TArray<FString> Satirlar;
			FString(Y.Metin).ParseIntoArray(Satirlar, TEXT("\n"), false);
			const float SatirY = static_cast<float>(Olcum->GetMaxCharacterHeight(F)) * 1.3f;
			float Yy = B.Y * Y.Y - SatirY * Satirlar.Num() * 0.5f;
			int32 Kalan = FMath::Max(0, FMath::FloorToInt(Gecen / 0.05f));
			for (const FString& S : Satirlar)
			{
				const FVector2f Tam = FVector2f(Olcum->Measure(S, F));
				const int32 Goster = FMath::Min(Kalan, S.Len());
				Kalan -= Goster;
				if (Goster > 0)
				{
					const FString Parca = S.Left(Goster);
					const FVector2f Boy = FVector2f(Olcum->Measure(Parca, F));
					FSlateDrawElement::MakeText(Out, L++, G.ToPaintGeometry(Boy, FSlateLayoutTransform(FVector2f(B.X * Y.X - Tam.X * 0.5f, Yy))), Parca, F, ESlateDrawEffect::None, FLinearColor(0.88f, 0.85f, 0.78f, A));
				}
				Yy += SatirY;
			}
		};

		// ------------------------------------------------------------------ 1) daktilo yazıları
		for (const FYazi& Y : Yazilar)
		{
			if (T >= Y.Bas && T <= Y.Bit && bNormal)
			{
				Daktiloyla(Y, Pencere(T, Y.Bas, Y.Bit, 0.6f), T - Y.Bas, 100);
			}
		}

		// ------------------------------------------------------------------ 2) belge: ayin sayfası (oyun içi not dokusu)
		if (bNormal && T >= T_DOC0 - 0.2f && T <= T_DOC1 + 0.2f && FircaNotRitual.GetResourceObject())
		{
			const float A = Pencere(T, T_DOC0, T_DOC1, 0.9f);
			const float Yakin = 0.93f + 0.07f * Yumusat((T - T_DOC0) / (T_DOC1 - T_DOC0));
			const float Boyu = B.Y * 0.90f * Yakin;
			const FVector2f Boy(Boyu * FircaNotRitual.ImageSize.X / FircaNotRitual.ImageSize.Y, Boyu);
			const FVector2f Merkez(B.X * 0.33f, B.Y * 0.5f + (1.f - A) * 20.f);
			const float Aci = FMath::DegreesToRadians(-2.6f + FMath::Sin(T * 0.6f) * 0.3f);
			Gorsel(Beyaz, Merkez + FVector2f(14.f, 18.f), Boy, Aci, FLinearColor(0.f, 0.f, 0.f, 0.55f * A));
			Gorsel(FircaNotRitual, Merkez, Boy, Aci, FLinearColor(0.95f, 0.93f, 0.9f, A));
		}

		// ------------------------------------------------------------------ 3) kamera görünümü (REC / CCTV)
		if (bKameraGorunumu)
		{
			const float Ek = 0.9f;
			const float M = B.X * 0.03f;
			const float Ust = B.Y * 0.135f;     // letterbox'un hemen altı
			const bool bYanik = FMath::Fmod(T, 1.f) < 0.6f;
			if (bYanik) { Daire(FVector2f(M + 9.f, Ust + 14.f), 8.f, FLinearColor(0.85f, 0.06f, 0.06f, Ek)); }
			Yazi(TEXT("REC"), Daktilo(22, Ek, 2), FVector2f(M + 26.f, Ust), FLinearColor(0.95f, 0.95f, 0.95f, Ek));
			Yazi(KameraAdi, Daktilo(21, Ek, 2), FVector2f(M, Ust + 30.f), FLinearColor(0.9f, 0.9f, 0.9f, Ek * 0.9f));
			const int32 Toplam = 2 * 3600 + 14 * 60 + 7 + FMath::FloorToInt(T);
			const FString Damga = FString::Printf(TEXT("1974.11.03  %02d:%02d:%02d"), (Toplam / 3600) % 24, (Toplam / 60) % 60, Toplam % 60);
			const FSlateFontInfo DF = Daktilo(21, Ek, 2);
			const FVector2f DB = FVector2f(Olcum->Measure(Damga, DF));
			Yazi(Damga, DF, FVector2f(B.X - M - DB.X, Ust), FLinearColor(0.9f, 0.9f, 0.9f, Ek * 0.9f));
		}

		// ------------------------------------------------------------------ 4) tek karelik kanlı yazı
		if (bNormal && T >= T_FLAS0 && T <= T_FLAS1 && FircaRitual.GetResourceObject())
		{
			const float Boyu = B.Y * 0.95f;
			const float Titre = (FMath::FloorToInt(T * 40.f) % 2) ? 1.f : 0.55f;
			Gorsel(FircaRitual, B * 0.5f, FVector2f(Boyu), 0.f, FLinearColor(0.9f, 0.1f, 0.1f, Titre));
		}

		// ------------------------------------------------------------------ 5) başlık: kanla yazılmış MAHZEN
		if (bNormal && T >= T_BASLIK0 - 0.2f && T <= T_BASLIK1 + 0.2f && FircaMahzen.GetResourceObject())
		{
			const float A = Pencere(T, T_BASLIK0, T_BASLIK1, 1.0f);
			const float Gen = B.X * 0.78f;
			const FVector2f Boy(Gen, Gen * FircaMahzen.ImageSize.Y / FircaMahzen.ImageSize.X);
			const FVector2f Merkez(B.X * 0.5f, B.Y * 0.43f);
			if (bGlitch)
			{
				Gorsel(FircaMahzen, Merkez + FVector2f(-9.f, 2.f), Boy, 0.f, FLinearColor(0.f, 0.7f, 0.8f, 0.30f * A));
				Gorsel(FircaMahzen, Merkez + FVector2f(9.f, -2.f), Boy, 0.f, FLinearColor(0.9f, 0.f, 0.f, 0.45f * A));
			}
			Gorsel(FircaMahzen, Merkez, Boy, 0.f, FLinearColor(0.78f, 0.05f, 0.05f, A));
			const float AT = Pencere(T, T_BASLIK0 + 1.6f, T_BASLIK1, 0.7f);
			if (AT > 0.003f)
			{
				const FSlateFontInfo F = Daktilo(30, AT);
				const FString Metin(TEXT("Evi mühürle. Hayatta kal."));
				const int32 N = FMath::Clamp(FMath::FloorToInt((T - (T_BASLIK0 + 1.6f)) / 0.05f), 0, Metin.Len());
				const FVector2f Tam = FVector2f(Olcum->Measure(Metin, F));
				const FString P = Metin.Left(N);
				Yazi(P, F, FVector2f(B.X * 0.5f - Tam.X * 0.5f, B.Y * 0.70f), FLinearColor(0.85f, 0.82f, 0.76f, AT));
			}
		}

		// ------------------------------------------------------------------ 6) bilgi: not sayfası + kırmızı el yazısı
		if (bNormal && T >= T_BILGI0 - 0.2f && T <= T_BILGI1 + 0.2f && FircaNotEv.GetResourceObject())
		{
			const float A = Pencere(T, T_BILGI0, T_BILGI1, 0.9f);
			const float Boyu = B.Y * 0.90f;
			const FVector2f Boy(Boyu * FircaNotEv.ImageSize.X / FircaNotEv.ImageSize.Y, Boyu);
			const FVector2f Merkez(B.X * 0.5f, B.Y * 0.5f);
			const float Aci = FMath::DegreesToRadians(1.6f);
			Gorsel(Beyaz, Merkez + FVector2f(14.f, 18.f), Boy, Aci, FLinearColor(0.f, 0.f, 0.f, 0.55f * A));
			Gorsel(FircaNotEv, Merkez, Boy, Aci, FLinearColor(0.95f, 0.93f, 0.9f, A));

			const float Gecen = T - T_BILGI0;
			auto Not = [&](float Ac, const FString& Metin, int32 Boyut, const FVector2f& Konum, float Derece)
			{
				const float NA = A * Yumusat((Gecen - Ac) / 0.5f);
				if (NA <= 0.003f) { return; }
				const FSlateFontInfo F = El(Boyut, NA, 0);
				DonukYazi(Metin, F, FVector2f(B.X * Konum.X, B.Y * Konum.Y), FMath::DegreesToRadians(Derece), FLinearColor(0.78f, 0.06f, 0.06f, NA));
			};
			auto Altcizgi = [&](float Ac, const FVector2f& Bas, const FVector2f& Son)
			{
				const float NA = A * Yumusat((Gecen - Ac) / 0.4f);
				if (NA <= 0.003f) { return; }
				const FVector2f P0(B.X * Bas.X, B.Y * Bas.Y), P1(B.X * Son.X, B.Y * Son.Y);
				const FVector2f Ara = (P0 + P1) * 0.5f + FVector2f(0.f, 7.f);
				TArray<FVector2f> Nk; Nk.Add(P0); Nk.Add(Ara); Nk.Add(P1);
				Cizgi(Nk, FLinearColor(0.78f, 0.06f, 0.06f, NA), 3.f);
			};
			// sağ kenar notları (sayfa dışında): sayılar oyundan okunur
			Not(0.8f, FString::Printf(TEXT("%d oda"), SayiOda), 78, FVector2f(0.80f, 0.20f), -4.f);
			Altcizgi(1.2f, FVector2f(0.72f, 0.265f), FVector2f(0.885f, 0.255f));
			Not(1.7f, FString::Printf(TEXT("%d mühür"), SayiOda), 78, FVector2f(0.805f, 0.36f), 3.f);
			Not(2.6f, FString::Printf(TEXT("%d kasa"), SayiKasa), 78, FVector2f(0.80f, 0.52f), -2.f);
			Altcizgi(3.0f, FVector2f(0.72f, 0.585f), FVector2f(0.875f, 0.60f));
			Not(3.5f, TEXT("2 kat"), 78, FVector2f(0.79f, 0.69f), 4.f);
			Not(4.5f, FString::Printf(TEXT("%d anahtar"), SayiAnahtar), 60, FVector2f(0.80f, 0.80f), -3.f);
			Not(5.0f, TEXT("çekmecelerde,\ndolaplarda!"), 40, FVector2f(0.80f, 0.885f), 2.f);
			// sol kenar: kural
			Not(6.0f, TEXT("hepsini\nmühürlersen\nev susar"), 56, FVector2f(0.19f, 0.46f), -5.f);
			// kağıdın üstüne çizilmiş daire ve ok
			const float DA = A * Yumusat((Gecen - 1.0f) / 0.6f);
			if (DA > 0.003f)
			{
				TArray<FVector2f> Ok;
				Ok.Add(FVector2f(B.X * 0.705f, B.Y * 0.215f)); Ok.Add(FVector2f(B.X * 0.66f, B.Y * 0.30f)); Ok.Add(FVector2f(B.X * 0.62f, B.Y * 0.40f));
				Cizgi(Ok, FLinearColor(0.78f, 0.06f, 0.06f, DA), 3.f);
				TArray<FVector2f> Uc;
				Uc.Add(FVector2f(B.X * 0.632f, B.Y * 0.375f)); Uc.Add(FVector2f(B.X * 0.62f, B.Y * 0.40f)); Uc.Add(FVector2f(B.X * 0.645f, B.Y * 0.402f));
				Cizgi(Uc, FLinearColor(0.78f, 0.06f, 0.06f, DA), 3.f);
			}
		}

		// ------------------------------------------------------------------ 7) nasıl oynanır: üç not kartı
		if (bNormal && T >= T_NASIL0 - 0.2f && T <= T_NASIL1 + 0.2f && FircaKagit.GetResourceObject())
		{
			const float A = Pencere(T, T_NASIL0, T_NASIL1, 1.0f);
			const float Gecen = T - T_NASIL0;
			struct FKart { const TCHAR* No; const TCHAR* Baslik; const TCHAR* Satir1; const TCHAR* Satir2; const TCHAR* Satir3; float Aci; float X; };
			const FKart Kartlar[3] = {
				{ TEXT("1"), TEXT("ARA"),     TEXT("Çekmece, dolap ve kapıları aç."), TEXT("Anahtarlar içlerinde"), TEXT("saklı."), -3.2f, 0.19f },
				{ TEXT("2"), TEXT("AÇ"),      TEXT("Anahtarı al, doğru kasayı aç."), TEXT("İçinde bir mühür var."), TEXT(""), 1.4f, 0.5f },
				{ TEXT("3"), TEXT("MÜHÜRLE"), TEXT("Mührü bir odanın kapısına bas."), TEXT("Hepsi mühürlenince"), TEXT("ev susar."), -1.8f, 0.81f },
			};
			const TArray<FString> Tuslar[3] = { { NotTusu }, { EtkTusu, KasaTusu }, { MuhurTusu } };
			const float KartH = B.Y * 0.62f;
			const FVector2f KartBoy(KartH * FircaKagit.ImageSize.X / FircaKagit.ImageSize.Y, KartH);
			for (int32 i = 0; i < 3; ++i)
			{
				const float KA = A * Yumusat((Gecen - i * 1.1f) / 0.7f);
				if (KA <= 0.003f) { continue; }
				const float Aci = FMath::DegreesToRadians(Kartlar[i].Aci);
				const FVector2f Merkez(B.X * Kartlar[i].X, B.Y * 0.48f + (1.f - KA) * 24.f);
				Gorsel(Beyaz, Merkez + FVector2f(10.f, 14.f), KartBoy, Aci, FLinearColor(0.f, 0.f, 0.f, 0.55f * KA));
				Gorsel(FircaKagit, Merkez, KartBoy, Aci, FLinearColor(0.97f, 0.95f, 0.92f, KA));
				// raptiye
				const FVector2f Ras = Merkez + Dondur(FVector2f(0.f, -KartH * 0.455f), Aci);
				Daire(Ras + FVector2f(2.f, 3.f), 9.f, FLinearColor(0.f, 0.f, 0.f, 0.45f * KA));
				Daire(Ras, 9.f, FLinearColor(0.70f, 0.05f, 0.05f, KA));
				Daire(Ras + FVector2f(-2.5f, -2.5f), 3.f, FLinearColor(1.f, 0.7f, 0.7f, 0.7f * KA));
				// içerik (kartın dönüşüne göre konumlanır)
				auto Yer = [&](float Dx, float Dy) { return Merkez + Dondur(FVector2f(KartBoy.X * Dx, KartBoy.Y * Dy), Aci); };
				DonukYazi(FString(Kartlar[i].No) + TEXT("  ") + Kartlar[i].Baslik, El(60, KA), Yer(0.f, -0.30f), Aci, FLinearColor(0.70f, 0.05f, 0.05f, KA));
				const TCHAR* Satirlar[3] = { Kartlar[i].Satir1, Kartlar[i].Satir2, Kartlar[i].Satir3 };
				for (int32 s = 0; s < 3; ++s)
				{
					if (FCString::Strlen(Satirlar[s]) == 0) { continue; }
					const FString Metin = Satirlar[s];
					const int32 N = FMath::Clamp(FMath::FloorToInt((Gecen - i * 1.1f - 0.7f - s * 0.9f) / 0.04f), 0, Metin.Len());
					if (N <= 0) { continue; }
					const FSlateFontInfo F = Daktilo(20, KA, 0);
					const FString Tam = Metin;
					const FVector2f TamBoy = FVector2f(Olcum->Measure(Tam, F));
					const FString P = Metin.Left(N);
					const FVector2f PB = FVector2f(Olcum->Measure(P, F));
					// sol hizalı: tam genişliğin yarısı kadar sola
					DonukYazi(P, F, Yer(0.f, -0.08f + 0.075f * s) + Dondur(FVector2f(-(TamBoy.X - PB.X) * 0.5f, 0.f), Aci), Aci, FLinearColor(MUREKKEP.R, MUREKKEP.G, MUREKKEP.B, KA));
				}
				// mürekkep tuş kutuları
				float Toplam = 0.f;
				for (const FString& Tus : Tuslar[i]) { Toplam += FMath::Max(54.f, static_cast<float>(Olcum->Measure(Tus, El(46, 1.f)).X) + 26.f) + 12.f; }
				float X = -(Toplam - 12.f) * 0.5f;
				for (const FString& Tus : Tuslar[i])
				{
					const FSlateFontInfo F = El(46, KA);
					const float W = FMath::Max(54.f, static_cast<float>(Olcum->Measure(Tus, F).X) + 26.f);
					const float H = 58.f;
					const FVector2f Orta = Yer(0.f, 0.30f) + Dondur(FVector2f(X + W * 0.5f, 0.f), Aci);
					TArray<FVector2f> Cerceve;
					const FVector2f K[5] = { FVector2f(-W * 0.5f, -H * 0.5f), FVector2f(W * 0.5f + 2.f, -H * 0.5f + 1.f), FVector2f(W * 0.5f, H * 0.5f), FVector2f(-W * 0.5f - 1.f, H * 0.5f + 2.f), FVector2f(-W * 0.5f, -H * 0.5f - 1.f) };
					for (const FVector2f& Nokta : K) { Cerceve.Add(Orta + Dondur(Nokta, Aci)); }
					Cizgi(Cerceve, FLinearColor(MUREKKEP.R, MUREKKEP.G, MUREKKEP.B, KA), 3.5f);
					DonukYazi(Tus, F, Orta, Aci, FLinearColor(MUREKKEP.R, MUREKKEP.G, MUREKKEP.B, KA));
					X += W + 12.f;
				}
			}
			// alt satır: fener + envanter, kırmızı uyarı
			const float AA = A * Yumusat((Gecen - 4.2f) / 0.6f);
			if (AA > 0.003f)
			{
				const FSlateFontInfo F = Daktilo(24, AA);
				const FString Metin = FString::Printf(TEXT("[%s] fener (pili biter)      [%s] envanter"), *FenerTusu, *EnvanterTusu);
				const FVector2f Boy = FVector2f(Olcum->Measure(Metin, F));
				Yazi(Metin, F, FVector2f(B.X * 0.5f - Boy.X * 0.5f, B.Y * 0.835f), FLinearColor(0.85f, 0.82f, 0.76f, AA));
			}
			const float AU = A * Yumusat((Gecen - 5.4f) / 0.7f);
			if (AU > 0.003f)
			{
				DonukYazi(TEXT("Elif'i görürsen — saklan. Seni yakalarsa her şey biter."), El(46, AU), FVector2f(B.X * 0.5f, B.Y * 0.915f), FMath::DegreesToRadians(-1.2f), FLinearColor(0.80f, 0.07f, 0.07f, AU));
			}
		}

		// ------------------------------------------------------------------ 8) hedef (oyuna geçince)
		if (HedefA > 0.003f)
		{
			Yazi(TEXT("HEDEF"), Daktilo(18, HedefA, 2), FVector2f(B.X * 0.035f, B.Y * 0.835f), FLinearColor(0.78f, 0.12f, 0.12f, HedefA));
			Yazi(HedefMetni, Daktilo(26, HedefA, 2), FVector2f(B.X * 0.035f, B.Y * 0.865f), FLinearColor(0.95f, 0.95f, 0.95f, HedefA));
		}
		if (AtlaA > 0.003f)
		{
			const FString Metin(TEXT("Atlamak için herhangi bir tuş"));
			const FSlateFontInfo F = Daktilo(17, AtlaA, 1);
			const FVector2f Boy = FVector2f(Olcum->Measure(Metin, F));
			Yazi(Metin, F, FVector2f(B.X - Boy.X - B.X * 0.025f, B.Y * 0.945f), FLinearColor(0.8f, 0.8f, 0.8f, AtlaA));
		}

		// ------------------------------------------------------------------ 9) film dokusu: vinyet, gren, çizik, toz, titreme
		{
			// vinyet: kenarlardan siyaha gradyan
			const float V = 0.55f;
			auto Gradyan = [&](const FVector2f& Poz, const FVector2f& Boy, EOrientation Yon, float A0, float A1)
			{
				TArray<FSlateGradientStop> Duraklar;
				Duraklar.Add(FSlateGradientStop(FVector2D(0, 0), FLinearColor(0.f, 0.f, 0.f, A0)));
				Duraklar.Add(FSlateGradientStop(FVector2D(Boy.X, Boy.Y), FLinearColor(0.f, 0.f, 0.f, A1)));
				FSlateDrawElement::MakeGradient(Out, L++, G.ToPaintGeometry(Boy, FSlateLayoutTransform(Poz)), Duraklar, Yon, ESlateDrawEffect::None, FVector4f(0.f));
			};

			// gren + toz + çizik: her 1/18 sn'de yeniden dağılır
			FRandomStream R(FMath::FloorToInt(T * 18.f) * 7919 + 13);
			for (int32 i = 0; i < 170; ++i)
			{
				const float X = R.FRand() * B.X, Y = R.FRand() * B.Y;
				const float S = 1.f + R.FRand() * 2.2f;
				const bool bAcik = R.FRand() > 0.45f;
				Kutu(FVector2f(X, Y), FVector2f(S, S), bAcik ? FLinearColor(1.f, 1.f, 1.f, 0.05f + R.FRand() * 0.10f) : FLinearColor(0.f, 0.f, 0.f, 0.10f + R.FRand() * 0.12f));
			}
			if (R.FRand() > 0.55f)
			{
				const float X = R.FRand() * B.X;
				Kutu(FVector2f(X, 0.f), FVector2f(1.4f, B.Y), FLinearColor(1.f, 1.f, 1.f, 0.05f + R.FRand() * 0.06f));
			}
			if (R.FRand() > 0.93f)
			{
				// nadir: yatay parazit çubuğu (CCTV)
				if (bKameraGorunumu)
				{
					const float Y = R.FRand() * B.Y;
					Kutu(FVector2f(0.f, Y), FVector2f(B.X, 2.f + R.FRand() * 6.f), FLinearColor(1.f, 1.f, 1.f, 0.10f));
				}
			}
			if (bKameraGorunumu)
			{
				// tarama çizgileri (çok hafif)
				for (float Y = 0.f; Y < B.Y; Y += 4.f)
				{
					Kutu(FVector2f(0.f, Y), FVector2f(B.X, 1.f), FLinearColor(0.f, 0.f, 0.f, 0.10f));
				}
			}
		}

		// ------------------------------------------------------------------ 10) letterbox (en üstte)
		if (Cubuk > 0.003f)
		{
			const float H = B.Y * 0.115f * Cubuk;
			Kutu(FVector2f(0.f, 0.f), FVector2f(B.X, H), FLinearColor::Black);
			Kutu(FVector2f(0.f, B.Y - H), FVector2f(B.X, H), FLinearColor::Black);
		}
		return L;
	}

	FSlateColorBrush Beyaz = FSlateColorBrush(FLinearColor::White);
	FSlateBrush DaireFirca;
};

/** Perde (siyah) + parlama (beyaz) katmanı; yazıların altında kalır. */
class SGirisPerde : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SGirisPerde) {}
	SLATE_END_ARGS()
	void Construct(const FArguments&) { SetVisibility(EVisibility::HitTestInvisible); }
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1.0, 1.0); }
	float Siyah = 1.f;
	float Flas = 0.f;
	virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out,
		int32 LayerId, const FWidgetStyle&, bool) const override
	{
		if (Siyah > 0.002f)
		{
			FSlateDrawElement::MakeBox(Out, LayerId, G.ToPaintGeometry(), &Firca, ESlateDrawEffect::None, FLinearColor(0.f, 0.f, 0.f, Siyah));
		}
		if (Flas > 0.002f)
		{
			FSlateDrawElement::MakeBox(Out, LayerId + 1, G.ToPaintGeometry(), &Firca, ESlateDrawEffect::None, FLinearColor(1.f, 0.93f, 0.85f, Flas));
		}
		return LayerId + 1;
	}
	FSlateColorBrush Firca = FSlateColorBrush(FLinearColor::White);
};

// ====================================================================== girdi
class FGirisGirdiIsleyici : public IInputProcessor
{
public:
	bool bBasildi = false;
	virtual void Tick(const float, FSlateApplication&, TSharedRef<ICursor>) override {}
	virtual bool HandleKeyDownEvent(FSlateApplication&, const FKeyEvent& E) override
	{
		if (!E.IsRepeat() && !E.GetKey().IsMouseButton())
		{
			bBasildi = true;
		}
		return false;
	}
	virtual bool HandleMouseButtonDownEvent(FSlateApplication&, const FPointerEvent&) override
	{
		bBasildi = true;
		return false;
	}
	virtual const TCHAR* GetDebugName() const override { return TEXT("GirisGirdiIsleyici"); }
};

namespace
{
	TSharedPtr<SGirisPerde> GPerde;
}
