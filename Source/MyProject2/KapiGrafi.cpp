#include "KapiGrafi.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "UObject/UnrealType.h"
#include "MahzenKrokiAyar.h"

namespace
{
	FString StrOku(AActor* A, const TCHAR* Ad)
	{
		if (const FStrProperty* P = FindFProperty<FStrProperty>(A->GetClass(), Ad))
		{
			return P->GetPropertyValue_InContainer(A);
		}
		return FString();
	}

	bool VektorOku(AActor* A, const TCHAR* Ad, FVector& Out)
	{
		const FStructProperty* P = CastField<FStructProperty>(FindFProperty<FProperty>(A->GetClass(), Ad));
		if (!P || P->Struct != TBaseStructure<FVector>::Get())
		{
			return false;
		}
		Out = *P->ContainerPtrToValuePtr<FVector>(A);
		return true;
	}

	struct FOdaKutusu
	{
		int32 Kat = 0;
		EMahzenOda Oda = EMahzenOda::Koridor;
		FVector Merkez = FVector::ZeroVector;
		FVector Yari = FVector::ZeroVector;
	};
}

FString FMahzenKapiGrafi::Normalle(const FString& Ad)
{
	FString S = Ad.ToLower();
	S.ReplaceInline(TEXT("ç"), TEXT("c"));
	S.ReplaceInline(TEXT("ğ"), TEXT("g"));
	S.ReplaceInline(TEXT("ı"), TEXT("i"));
	S.ReplaceInline(TEXT("ö"), TEXT("o"));
	S.ReplaceInline(TEXT("ş"), TEXT("s"));
	S.ReplaceInline(TEXT("ü"), TEXT("u"));
	return S.TrimStartAndEnd();
}

bool FMahzenKapiGrafi::OdaAdindanEnum(const FString& Ad, EMahzenOda& Out)
{
	const FString N = Normalle(Ad);
	for (int32 i = 1; i < ODA_N; ++i)
	{
		if (Normalle(AAnahtarDagitici::OdaAnahtarParcasi((EMahzenOda)i)) == N)
		{
			Out = (EMahzenOda)i;
			return true;
		}
	}
	return false;
}

FString FMahzenKapiGrafi::OdaGorunenAdi(EMahzenOda Oda)
{
	switch (Oda)
	{
	case EMahzenOda::CocukOdasi: return TEXT("Çocuk Odası");
	case EMahzenOda::YatakOdasi: return TEXT("Yatak Odası");
	case EMahzenOda::Ofis:       return TEXT("Ofis");
	case EMahzenOda::Lavabo:     return TEXT("Lavabo");
	case EMahzenOda::Merdiven:   return TEXT("Merdiven");
	case EMahzenOda::Mutfak:     return TEXT("Mutfak");
	case EMahzenOda::Tapinak:    return TEXT("Tapınak");
	case EMahzenOda::Kutuphane:  return TEXT("Kütüphane");
	case EMahzenOda::Salon:      return TEXT("Salon");
	case EMahzenOda::Depo:       return TEXT("Depo");
	default:                     return TEXT("Koridor");
	}
}

int32 FMahzenKapiGrafi::KumeBul(int32 Kat, double X, double Y) const
{
	for (const FBolgeKutusu& B : Bolgeler)
	{
		if (B.Kat == Kat && X >= B.Min.X && X <= B.Max.X && Y >= B.Min.Y && Y <= B.Max.Y)
		{
			return B.Kume;
		}
	}
	return INDEX_NONE;
}

FMahzenKapiGrafi FMahzenKapiGrafi::Kur(UWorld* Dunya)
{
	FMahzenKapiGrafi G;
	if (!Dunya)
	{
		return G;
	}

	// Koridor bölgeleri (DefaultGame.ini [MahzenBolgeler]); yoksa tek koridor düğümü gibi çalışır (uyarı).
	if (const UMahzenBolgeler* BA = GetDefault<UMahzenBolgeler>())
	{
		for (const FString& Satir : BA->Bolgeler)
		{
			TArray<FString> P;
			Satir.ParseIntoArray(P, TEXT("|"), true);
			if (P.Num() < 7) { continue; }
			FBolgeKutusu B;
			B.Ad = P[0];
			B.Kat = FCString::Atoi(*P[1]) - 1;
			B.Min = FVector2D(FCString::Atod(*P[2]), FCString::Atod(*P[3]));
			B.Max = FVector2D(FCString::Atod(*P[4]), FCString::Atod(*P[5]));
			B.Kume = FCString::Atoi(*P[6]);
			G.KumeSayisi = FMath::Max(G.KumeSayisi, B.Kume);
			G.Bolgeler.Add(B);
		}
	}
	if (G.Bolgeler.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("KapiGrafi: [MahzenBolgeler] tablosu yok, koridor tek bolge sayiliyor"));
	}

	struct FKapi { AActor* Aktor; int32 Kat; EMahzenOda Oda; };
	TArray<FKapi> Kapilar;
	TArray<FOdaKutusu> Kutular;

	for (TActorIterator<AActor> It(Dunya); It; ++It)
	{
		AActor* A = *It;
		if (!A || !A->GetClass()->GetName().ToLower().StartsWith(TEXT("bp_kap")))
		{
			continue;
		}
		int32 Kat = 0;
		EMahzenOda Oda = EMahzenOda::Koridor;
		if (!AAnahtarDagitici::AdiCozumle(StrOku(A, TEXT("gerekenanahtar")), Kat, Oda))
		{
			continue;   // koridor / giriş / güvenlik kapısı: grafın dışında
		}
		Kapilar.Add({ A, Kat, Oda });

		FVector M, Y;
		if (VektorOku(A, TEXT("OdaMerkez"), M) && VektorOku(A, TEXT("OdaYariBoyut"), Y) && Y.X > 1.0 && Y.Y > 1.0)
		{
			const bool bVar = Kutular.ContainsByPredicate([Kat, Oda](const FOdaKutusu& K) { return K.Kat == Kat && K.Oda == Oda; });
			if (!bVar)
			{
				FOdaKutusu Yeni;
				Yeni.Kat = Kat;
				Yeni.Oda = Oda;
				Yeni.Merkez = M;
				Yeni.Yari = Y;
				Kutular.Add(Yeni);
			}
		}
	}

	for (const FKapi& K : Kapilar)
	{
		FKenar E;
		E.AnahtarKat = K.Kat;
		E.AnahtarOda = K.Oda;
		E.A = Bolge(K.Kat, K.Oda);
		E.B = Bolge(K.Kat, EMahzenOda::Koridor);
		E.KapiAdi = K.Aktor->GetActorNameOrLabel();

		const FVector P = K.Aktor->GetActorLocation();

		// Kapı merkezi = konum + ileri * 52 (kapı genişliği yönü). Kapının iki yanı genişliğe dik yönde 50 cm.
		if (G.Bolgeler.Num() > 0)
		{
			FVector Ileri = K.Aktor->GetActorForwardVector();
			Ileri.Z = 0.0;
			if (Ileri.SizeSquared() < 0.09) { Ileri = FRotationMatrix(FRotator(0.0, K.Aktor->GetActorRotation().Yaw, 0.0)).GetUnitAxis(EAxis::X); }
			Ileri.Normalize();
			const FVector Merkez = P + Ileri * 52.0;
			const FVector N(-Ileri.Y, Ileri.X, 0.0);
			const int32 K1 = G.KumeBul(K.Kat, Merkez.X + N.X * 50.0, Merkez.Y + N.Y * 50.0);
			const int32 K2 = G.KumeBul(K.Kat, Merkez.X - N.X * 50.0, Merkez.Y - N.Y * 50.0);
			if (K1 != INDEX_NONE && K2 != INDEX_NONE)
			{
				// Koridor geçidi: iki taraf da koridor. Farklı kümeleri bağlar (aynı kümeyse kısayol, etkisiz).
				E.bGecit = true;
				E.A = (K1 == 0) ? Bolge(K.Kat, EMahzenOda::Koridor) : KumeDugumu(K1);
				E.B = (K2 == 0) ? Bolge(K.Kat, EMahzenOda::Koridor) : KumeDugumu(K2);
				G.Kenarlar.Add(E);
				continue;
			}
			const int32 Kor = (K1 != INDEX_NONE) ? K1 : K2;
			if (Kor > 0) { E.B = KumeDugumu(Kor); }
		}

		for (const FOdaKutusu& O : Kutular)
		{
			if (O.Kat != K.Kat || O.Oda == K.Oda)
			{
				continue;
			}
			const double Dx = FMath::Max(FMath::Abs(P.X - O.Merkez.X) - O.Yari.X, 0.0);
			const double Dy = FMath::Max(FMath::Abs(P.Y - O.Merkez.Y) - O.Yari.Y, 0.0);
			if (FMath::Sqrt(Dx * Dx + Dy * Dy) <= 60.0)
			{
				E.B = Bolge(K.Kat, O.Oda);
				E.bOdaOda = true;
				break;
			}
		}
		G.Kenarlar.Add(E);
	}
	return G;
}

void FMahzenKapiGrafi::ErisilebilirTam(const bool bAnahtarVar[2][ODA_N], TArray<bool>& Dugumler) const
{
	Dugumler.Init(false, DugumSayisi());
	Dugumler[Bolge(0, EMahzenOda::Koridor)] = true;   // 1. kat koridoru her zaman açık: oyun orada başlar

	bool bDegisti = true;
	for (int32 Tur = 0; bDegisti && Tur < 64; ++Tur)
	{
		bDegisti = false;

		// 2. kat koridoruna çıkmak: iki katın Merdiven anahtarı gerekir.
		if (!Dugumler[Bolge(1, EMahzenOda::Koridor)] && bAnahtarVar[0][(int32)EMahzenOda::Merdiven] && bAnahtarVar[1][(int32)EMahzenOda::Merdiven]
			&& Dugumler[Bolge(0, EMahzenOda::Merdiven)])
		{
			Dugumler[Bolge(1, EMahzenOda::Koridor)] = true;
			bDegisti = true;
		}

		for (const FKenar& E : Kenarlar)
		{
			if (!bAnahtarVar[E.AnahtarKat][(int32)E.AnahtarOda])
			{
				continue;
			}
			if (Dugumler[E.A] && !Dugumler[E.B]) { Dugumler[E.B] = true; bDegisti = true; }
			else if (Dugumler[E.B] && !Dugumler[E.A]) { Dugumler[E.A] = true; bDegisti = true; }
		}
	}
}

void FMahzenKapiGrafi::Erisilebilir(const bool bAnahtarVar[2][ODA_N], bool bOdaErisilir[2][ODA_N]) const
{
	TArray<bool> D;
	ErisilebilirTam(bAnahtarVar, D);
	for (int32 f = 0; f < 2; ++f)
	{
		for (int32 o = 0; o < ODA_N; ++o)
		{
			bOdaErisilir[f][o] = D[Bolge(f, (EMahzenOda)o)];
		}
	}
}

int32 FMahzenKapiGrafi::OdaOdaKapiSayisi() const
{
	int32 N = 0;
	for (const FKenar& E : Kenarlar)
	{
		N += (E.bOdaOda && !E.bGecit) ? 1 : 0;
	}
	return N;
}

TMap<FString, FString> FMahzenKapiGrafi::EkKosulHaritasi() const
{
	TMap<FString, FString> M;
	for (const FKenar& E : Kenarlar)
	{
		if (!E.bOdaOda || E.bGecit)
		{
			continue;
		}
		const EMahzenOda Diger = (EMahzenOda)(E.B % ODA_N);
		// Kütüphane kapısı tapınağa açılır ama tapınağın yazması için gerekmez (kullanıcı kuralı).
		if (E.AnahtarOda == EMahzenOda::Kutuphane && Diger == EMahzenOda::Tapinak)
		{
			continue;
		}
		M.Add(OdaGorunenAdi(Diger), OdaGorunenAdi(E.AnahtarOda));
	}
	return M;
}
