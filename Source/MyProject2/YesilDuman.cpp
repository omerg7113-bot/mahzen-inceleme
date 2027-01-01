#include "YesilDuman.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

// LanetSistemi.cpp: lanet sisi rengi (mahzen.Lanet.SisRenk) ve yavas "nefes" (16.12)
FLinearColor LanetSisRengi(int32 Yuva);
float LanetNefes();

static TAutoConsoleVariable<float> CVarDumanParlamaCarpan(TEXT("mahzen.Lanet.DumanParlamaCarpan"), 0.3f,
	TEXT("Oda dumaninin kendi parlamasi carpani. 1 = varsayilan, kucuk = daha koyu (isik alarak gorunur)."));
static TAutoConsoleVariable<float> CVarOdaDumanOpak(TEXT("mahzen.Lanet.OdaDumanOpaklik"), 0.25f,
	TEXT("Oda ici duman parcaciklarinin opaklik carpani (16.12: sis agirlikli gorunum). 1 = eski yogun duman."));
static float ParlamaCarpan() { return CVarDumanParlamaCarpan.GetValueOnGameThread(); }
#include "Math/RotationMatrix.h"
#include "Scalability.h"

namespace
{
	/** Referans zaman çizelgesi (s = 0..~27 sn): saniyedeki doğan bulut sayısı (iki ağızdan toplam). */
	float DogumHizi(float S)
	{
		if (S < 1.f)  { return 95.f; }   // ilk saniye: en güçlü püskürtme
		if (S < 2.f)  { return 75.f; }
		if (S < 6.f)  { return 46.f; }   // sütunlar kabararak yükselir
		if (S < 10.f) { return 34.f; }
		if (S < 18.f) { return 24.f; }   // bölgeyi dolduran büyük bulut
		if (S < 24.f) { return FMath::Lerp(24.f, 3.f, (S - 18.f) / 6.f); }   // kaynak zayıflar
		return 0.f;
	}

	/** Oda modu (başlık değiştirmeden aktör etiketleriyle): kaynaktan çıkıp odayı tamamen doldurur, kalıcıdır.
	 *  Etiketler: "OdaYaricap:<cm>", "OdaZemin:<Z>", "OdaTavan:<Z>". */
	struct FOdaAyar { bool bAktif = false; float Yaricap = 500.f; float Zemin = 0.f; float Tavan = 300.f; bool bKutu = false; FVector Mn = FVector::ZeroVector; FVector Mx = FVector::ZeroVector; bool bKapi = false; FVector Kapi = FVector::ZeroVector; bool bSiz = false; FVector SizYon = FVector::ZeroVector; float SizDis = 50.f; bool bBuh = false; FVector BuhKonum = FVector::ZeroVector; };
	TMap<const AYesilDuman*, FOdaAyar> GOda;

	/** Odanın kapı(lar)ının açık/kapalı durumu (yalnız oda modu). Kapı aktörleri "GerekliMuhurAdi" = "<oda> mührü" ile bulunur. */
	struct FKapiDurum { bool bToplandi = false; bool bAcik = false; float Zaman = 99.f; TArray<TWeakObjectPtr<AActor>> Kapilar; };
	TMap<const AYesilDuman*, FKapiDurum> GKapi;
	TAutoConsoleVariable<int32> CVarDumanKapiZorla(TEXT("mahzen.Duman.KapiZorla"), -1,
		TEXT("Hata ayıklama: -1 = kapı durumunu otomatik oku, 0 = kapalı say, 1 = açık say."), ECVF_Default);

	/** Kaba 3B akışkan ızgarası (Stable Fluids, hücre merkezli): kaynak jeti, yoğunluk gradyanından genleşme,
	 *  basınç izdüşümü (sıkıştırılamazlık), engeller (duvar/mobilya/kapı) ve oyuncunun itmesi.
	 *  Yalnız oda modunda çalışır; başlık değiştirmemek için aktör verisi bu dosyada tutulur. */
	struct FAkis
	{
		int32 NX = 1, NY = 1, NZ = 1;
		float H = 45.f;
		FVector Min = FVector::ZeroVector;
		int32 NSerbest = 1;
		TArray<uint8> Kati;
		TArray<float> U, V, W, U0, V0, W0, P, Dv, Dn, Dn2, Phi;

		int32 Idx(int32 X, int32 Y, int32 Z) const { return X + NX * (Y + NY * Z); }
		bool Kat(int32 X, int32 Y, int32 Z) const
		{
			return X < 0 || Y < 0 || Z < 0 || X >= NX || Y >= NY || Z >= NZ || Kati[Idx(X, Y, Z)] != 0;
		}
		FVector Merkez(int32 X, int32 Y, int32 Z) const { return Min + FVector((X + 0.5f) * H, (Y + 0.5f) * H, (Z + 0.5f) * H); }

		void Kur(const FVector& Mn, const FVector& Mx, float HedefH)
		{
			Min = Mn; H = HedefH;
			const FVector Boy = (Mx - Mn).ComponentMax(FVector(2.f * H));
			while ((int64)FMath::CeilToInt(Boy.X / H) * FMath::CeilToInt(Boy.Y / H) * FMath::CeilToInt(Boy.Z / H) > 20000) { H *= 1.15f; }
			NX = FMath::Max(2, FMath::CeilToInt(Boy.X / H)); NY = FMath::Max(2, FMath::CeilToInt(Boy.Y / H)); NZ = FMath::Max(2, FMath::CeilToInt(Boy.Z / H));
			const int32 N = NX * NY * NZ;
			Kati.Init(0, N);
			for (TArray<float>* A : { &U, &V, &W, &U0, &V0, &W0, &P, &Dv, &Dn, &Dn2, &Phi }) { A->Init(0.f, N); }
			NSerbest = N;
		}

		/** Hücre merkezlerinde kutu taraması: statik/dinamik geometri olan hücreler katıdır. Kaynak çevresi her zaman akışkandır. */
		void Engeller(UWorld* Dunya, const FVector& Kaynak, const AActor* Yoksay)
		{
			if (!Dunya) { return; }
			FCollisionObjectQueryParams Nes;
			Nes.AddObjectTypesToQuery(ECC_WorldStatic);
			Nes.AddObjectTypesToQuery(ECC_WorldDynamic);
			FCollisionQueryParams Sq(SCENE_QUERY_STAT(YesilDumanAkis), false, Yoksay);
			const FCollisionShape Kutu = FCollisionShape::MakeBox(FVector(H * 0.25f));
			NSerbest = 0;
			for (int32 Z = 0; Z < NZ; ++Z) for (int32 Y = 0; Y < NY; ++Y) for (int32 X = 0; X < NX; ++X)
			{
				const FVector C = Merkez(X, Y, Z);
				bool bKati = Dunya->OverlapAnyTestByObjectType(C, FQuat::Identity, Nes, Kutu, Sq);
				if (FVector::Dist(C, Kaynak) < 1.8f * H) { bKati = false; }
				Kati[Idx(X, Y, Z)] = bKati ? 1 : 0;
				if (!bKati) { ++NSerbest; }
			}
			NSerbest = FMath::Max(NSerbest, 1);
		}

		float KapiZaman = 0.f;

		/** Katı hücreleri yok sayan (Neumann) üç doğrusal örnekleme: duvar yakınında yanlış eğim üretmez. */
		float OrnekMaskeli(const TArray<float>& F, const FVector& Pos) const
		{
			const FVector G = (Pos - Min) / H - FVector(0.5f);
			const int32 X0 = FMath::FloorToInt(G.X), Y0 = FMath::FloorToInt(G.Y), Z0 = FMath::FloorToInt(G.Z);
			const float FX = G.X - X0, FY = G.Y - Y0, FZ = G.Z - Z0;
			float R = 0.f, Wt = 0.f;
			for (int32 k = 0; k < 2; ++k) for (int32 j = 0; j < 2; ++j) for (int32 i = 0; i < 2; ++i)
			{
				const int32 X = X0 + i, Y = Y0 + j, Z = Z0 + k;
				if (Kat(X, Y, Z)) { continue; }
				const float Ag = (i ? FX : 1.f - FX) * (j ? FY : 1.f - FY) * (k ? FZ : 1.f - FZ);
				R += F[Idx(X, Y, Z)] * Ag; Wt += Ag;
			}
			return Wt > 1e-4f ? R / Wt : 0.f;
		}

		/** Yoğunluktan çıkan uzun menzilli "genleşme" hızı: dumanı yoğun yerden seyrek yere, oda boyunca iter. Yoğunluk eşitlenince sıfırlanır. */
		FVector Gen(const FVector& Pos, float Kp, float Sinir) const
		{
			const float E = H;
			const float Gx = (OrnekMaskeli(Phi, Pos + FVector(E, 0, 0)) - OrnekMaskeli(Phi, Pos - FVector(E, 0, 0))) / (2.f * E);
			const float Gy = (OrnekMaskeli(Phi, Pos + FVector(0, E, 0)) - OrnekMaskeli(Phi, Pos - FVector(0, E, 0))) / (2.f * E);
			const float Gz = (OrnekMaskeli(Phi, Pos + FVector(0, 0, E)) - OrnekMaskeli(Phi, Pos - FVector(0, 0, E))) / (2.f * E);
			return (FVector(Gx, Gy, Gz) * Kp).GetClampedToMaxSize(Sinir);
		}

		/** Kapı açılıp kapanınca kapı çevresindeki hücreleri yeniden tarar: açık kapıdan akış olsun. */
		void KapiGuncelle(UWorld* Dunya, const FVector& Kapi, float Yaricap, const AActor* Yoksay)
		{
			if (!Dunya) { return; }
			FCollisionObjectQueryParams Nes;
			Nes.AddObjectTypesToQuery(ECC_WorldStatic);
			Nes.AddObjectTypesToQuery(ECC_WorldDynamic);
			FCollisionQueryParams Sq(SCENE_QUERY_STAT(YesilDumanKapi), false, Yoksay);
			const FCollisionShape Kutu = FCollisionShape::MakeBox(FVector(H * 0.25f));
			for (int32 Z = 0; Z < NZ; ++Z) for (int32 Y = 0; Y < NY; ++Y) for (int32 X = 0; X < NX; ++X)
			{
				const FVector C = Merkez(X, Y, Z);
				if (FVector::Dist2D(C, Kapi) > Yaricap) { continue; }
				Kati[Idx(X, Y, Z)] = Dunya->OverlapAnyTestByObjectType(C, FQuat::Identity, Nes, Kutu, Sq) ? 1 : 0;
			}
			int32 S = 0;
			for (uint8 K : Kati) { if (!K) { ++S; } }
			NSerbest = FMath::Max(S, 1);
		}

		float Ornek(const TArray<float>& F, const FVector& Pos) const
		{
			const FVector G = (Pos - Min) / H - FVector(0.5f);
			const int32 X0 = FMath::FloorToInt(G.X), Y0 = FMath::FloorToInt(G.Y), Z0 = FMath::FloorToInt(G.Z);
			const float FX = G.X - X0, FY = G.Y - Y0, FZ = G.Z - Z0;
			float R = 0.f;
			for (int32 k = 0; k < 2; ++k) for (int32 j = 0; j < 2; ++j) for (int32 i = 0; i < 2; ++i)
			{
				const int32 X = FMath::Clamp(X0 + i, 0, NX - 1), Y = FMath::Clamp(Y0 + j, 0, NY - 1), Z = FMath::Clamp(Z0 + k, 0, NZ - 1);
				R += F[Idx(X, Y, Z)] * (i ? FX : 1.f - FX) * (j ? FY : 1.f - FY) * (k ? FZ : 1.f - FZ);
			}
			return R;
		}
		FVector Hiz(const FVector& Pos) const
		{
			const FVector Mx = Min + FVector(NX * H, NY * H, NZ * H);
			if (Pos.X < Min.X || Pos.Y < Min.Y || Pos.Z < Min.Z || Pos.X > Mx.X || Pos.Y > Mx.Y || Pos.Z > Mx.Z) { return FVector::ZeroVector; }
			return FVector(Ornek(U, Pos), Ornek(V, Pos), Ornek(W, Pos));
		}

		void Adim(float Dt, const TArray<FVector>& Pz, const FVector& Kaynak, const FVector& JetYon, float JetGuc,
			bool bOyuncu, const FVector& OKonum, const FVector& OHiz)
		{
			const int32 N = NX * NY * NZ;
			// 1) yoğunluk: parçacık sayısı / ortalama, iki kez yumuşatılır
			Dn.Init(0.f, N);
			for (const FVector& K : Pz)
			{
				const FVector G = (K - Min) / H;
				const int32 X = FMath::FloorToInt(G.X), Y = FMath::FloorToInt(G.Y), Z = FMath::FloorToInt(G.Z);
				if (X >= 0 && Y >= 0 && Z >= 0 && X < NX && Y < NY && Z < NZ) { Dn[Idx(X, Y, Z)] += 1.f; }
			}
			const float Ort = FMath::Max((float)Pz.Num() / (float)NSerbest, 0.5f);
			for (float& D : Dn) { D /= Ort; }
			for (int32 Gec = 0; Gec < 2; ++Gec)
			{
				for (int32 Z = 0; Z < NZ; ++Z) for (int32 Y = 0; Y < NY; ++Y) for (int32 X = 0; X < NX; ++X)
				{
					const int32 i = Idx(X, Y, Z);
					if (Kati[i]) { Dn2[i] = 0.f; continue; }
					float T = Dn[i]; int32 C = 1;
					const int32 Kom[6][3] = { {1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1} };
					for (const auto& O : Kom) { if (!Kat(X + O[0], Y + O[1], Z + O[2])) { T += Dn[Idx(X + O[0], Y + O[1], Z + O[2])]; ++C; } }
					Dn2[i] = T / C;
				}
				Swap(Dn, Dn2);
			}

			// 1b) uzun menzilli potansiyel: (∇² − α²)Phi = yoğunluk, Gauss-Seidel + sıcak başlangıç. Katı hücrelerde Neumann.
			{
				const float A2 = 0.004f;
				const int32 Kom[6][3] = { {1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1} };
				// Kaynağa bağlı serbest hücreler (oda + açık kapıdan koridor). Kapalı bölgede ortalama yoğunluk çıkarılır:
				// böylece eşit yoğunlukta kuvvet sıfırlanır (aksi halde her yerde duvara doğru kuvvet kalır ve duman duvarda yığılır).
				TArray<uint8> Bag; Bag.Init(0, NX * NY * NZ);
				TArray<int32> Yig;
				const FVector Gk = (Kaynak - Min) / H;
				const int32 Bsl = Idx(FMath::Clamp(FMath::FloorToInt(Gk.X), 0, NX - 1), FMath::Clamp(FMath::FloorToInt(Gk.Y), 0, NY - 1), FMath::Clamp(FMath::FloorToInt(Gk.Z), 0, NZ - 1));
				if (!Kati[Bsl]) { Bag[Bsl] = 1; Yig.Add(Bsl); }
				double TopD = 0.0; int32 nC = 0;
				while (Yig.Num() > 0)
				{
					const int32 c = Yig.Pop(EAllowShrinking::No);
					++nC; TopD += Dn[c];
					const int32 cx = c % NX, cy = (c / NX) % NY, cz = c / (NX * NY);
					for (const auto& O : Kom)
					{
						if (Kat(cx + O[0], cy + O[1], cz + O[2])) { continue; }
						const int32 j = Idx(cx + O[0], cy + O[1], cz + O[2]);
						if (!Bag[j]) { Bag[j] = 1; Yig.Add(j); }
					}
				}
				const float OrtC = nC > 0 ? (float)(TopD / nC) : 0.f;
				for (int32 Gec = 0; Gec < 36; ++Gec)
				{
					for (int32 Z = 0; Z < NZ; ++Z) for (int32 Y = 0; Y < NY; ++Y) for (int32 X = 0; X < NX; ++X)
					{
						const int32 i = Idx(X, Y, Z);
						if (Kati[i] || !Bag[i]) { continue; }
						float Top = 0.f; int32 nF = 0;
						for (const auto& O : Kom) { if (!Kat(X + O[0], Y + O[1], Z + O[2])) { Top += Phi[Idx(X + O[0], Y + O[1], Z + O[2])]; ++nF; } }
						Phi[i] = nF > 0 ? (Top - H * H * (Dn[i] - OrtC)) / ((float)nF + A2) : 0.f;
					}
				}
			}

			// 2) kuvvetler: kaynak jeti, oyuncunun itmesi, sönüm (genleşme artık parçacıklara doğrudan uygulanır: Gen())
			const float Genlesme = 0.f;
			const float Sonum = FMath::Exp(-0.25f * Dt);
			for (int32 Z = 0; Z < NZ; ++Z) for (int32 Y = 0; Y < NY; ++Y) for (int32 X = 0; X < NX; ++X)
			{
				const int32 i = Idx(X, Y, Z);
				if (Kati[i]) { U[i] = V[i] = W[i] = 0.f; continue; }
				auto Yg = [&](int32 a, int32 b, int32 c) { return Kat(a, b, c) ? Dn[i] : Dn[Idx(a, b, c)]; };
				U[i] -= Genlesme * (Yg(X + 1, Y, Z) - Yg(X - 1, Y, Z)) / (2.f * H) * Dt;
				V[i] -= Genlesme * (Yg(X, Y + 1, Z) - Yg(X, Y - 1, Z)) / (2.f * H) * Dt;
				W[i] -= Genlesme * (Yg(X, Y, Z + 1) - Yg(X, Y, Z - 1)) / (2.f * H) * Dt;
				const FVector C = Merkez(X, Y, Z);
				const float Dk = FVector::Dist(C, Kaynak);
				if (Dk < 2.2f * H)
				{
					const float Wt = FMath::Clamp(1.f - Dk / (2.2f * H), 0.f, 1.f) * FMath::Min(1.f, Dt * 8.f);
					U[i] += (JetYon.X * JetGuc - U[i]) * Wt; V[i] += (JetYon.Y * JetGuc - V[i]) * Wt; W[i] += (JetYon.Z * JetGuc - W[i]) * Wt;
				}
				if (bOyuncu)
				{
					const float Do = FVector::Dist(C, OKonum + FVector(0.f, 0.f, -40.f));
					if (Do < 110.f)
					{
						const float Wt = FMath::Clamp(1.f - Do / 110.f, 0.f, 1.f) * FMath::Min(1.f, Dt * 6.f) * 0.8f;
						U[i] += (OHiz.X - U[i]) * Wt; V[i] += (OHiz.Y - V[i]) * Wt; W[i] += (OHiz.Z * 0.5f - W[i]) * Wt;
					}
				}
				U[i] *= Sonum; V[i] *= Sonum; W[i] *= Sonum;
			}

			// 3) adveksiyon (yarı-Lagrange)
			U0 = U; V0 = V; W0 = W;
			for (int32 Z = 0; Z < NZ; ++Z) for (int32 Y = 0; Y < NY; ++Y) for (int32 X = 0; X < NX; ++X)
			{
				const int32 i = Idx(X, Y, Z);
				if (Kati[i]) { continue; }
				const FVector Geri = Merkez(X, Y, Z) - FVector(U0[i], V0[i], W0[i]) * Dt;
				U[i] = Ornek(U0, Geri); V[i] = Ornek(V0, Geri); W[i] = Ornek(W0, Geri);
			}

			// 4) basınç izdüşümü: sıkıştırılamazlık, katı hücrelerde akış yok
			auto Hz = [&](const TArray<float>& F, int32 a, int32 b, int32 c) { return Kat(a, b, c) ? 0.f : F[Idx(a, b, c)]; };
			for (int32 Z = 0; Z < NZ; ++Z) for (int32 Y = 0; Y < NY; ++Y) for (int32 X = 0; X < NX; ++X)
			{
				const int32 i = Idx(X, Y, Z);
				P[i] = 0.f;
				Dv[i] = Kati[i] ? 0.f : (Hz(U, X + 1, Y, Z) - Hz(U, X - 1, Y, Z) + Hz(V, X, Y + 1, Z) - Hz(V, X, Y - 1, Z) + Hz(W, X, Y, Z + 1) - Hz(W, X, Y, Z - 1)) / (2.f * H);
			}
			for (int32 Iter = 0; Iter < 16; ++Iter)
			{
				for (int32 Z = 0; Z < NZ; ++Z) for (int32 Y = 0; Y < NY; ++Y) for (int32 X = 0; X < NX; ++X)
				{
					const int32 i = Idx(X, Y, Z);
					if (Kati[i]) { continue; }
					auto Pg = [&](int32 a, int32 b, int32 c) { return Kat(a, b, c) ? P[i] : P[Idx(a, b, c)]; };
					P[i] = (Pg(X + 1, Y, Z) + Pg(X - 1, Y, Z) + Pg(X, Y + 1, Z) + Pg(X, Y - 1, Z) + Pg(X, Y, Z + 1) + Pg(X, Y, Z - 1) - Dv[i] * H * H) / 6.f;
				}
			}
			for (int32 Z = 0; Z < NZ; ++Z) for (int32 Y = 0; Y < NY; ++Y) for (int32 X = 0; X < NX; ++X)
			{
				const int32 i = Idx(X, Y, Z);
				if (Kati[i]) { U[i] = V[i] = W[i] = 0.f; continue; }
				auto Pg = [&](int32 a, int32 b, int32 c) { return Kat(a, b, c) ? P[i] : P[Idx(a, b, c)]; };
				U[i] -= (Pg(X + 1, Y, Z) - Pg(X - 1, Y, Z)) / (2.f * H);
				V[i] -= (Pg(X, Y + 1, Z) - Pg(X, Y - 1, Z)) / (2.f * H);
				W[i] -= (Pg(X, Y, Z + 1) - Pg(X, Y, Z - 1)) / (2.f * H);
				const float Hs = FMath::Sqrt(U[i] * U[i] + V[i] * V[i] + W[i] * W[i]);
				if (Hs > 900.f) { const float K = 900.f / Hs; U[i] *= K; V[i] *= K; W[i] *= K; }
			}
		}
	};
	TMap<TWeakObjectPtr<const AYesilDuman>, TSharedPtr<FAkis>> GAkis;
	uint32 GKare = 0;   // çarpışma taramalarını kareler arasında bölmek için
	TAutoConsoleVariable<int32> CVarDumanIzgara(TEXT("mahzen.Duman.Izgara"), 0, TEXT("Yesil Duman: 1 = akiskan izgarasi (deneysel, dar alanda kalabilir), 0 = basit kuvvet modeli (odayi doldurur)."), ECVF_Default);
	TAutoConsoleVariable<float> CVarDumanGenlesme(TEXT("mahzen.Duman.Genlesme"), 2.5f, TEXT("Yesil Duman: odayi dolduran genlesme kuvveti (oda modu)."), ECVF_Default);

	float YumusakAdim(float A, float B, float X)
	{
		const float T = FMath::Clamp((X - A) / FMath::Max(B - A, KINDA_SMALL_NUMBER), 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}
}

AYesilDuman::AYesilDuman()
{
	PrimaryActorTick.bCanEverTick = true;
	SetReplicates(false);           // yalnız yerel görüntü: ağ eşitlemesi yok
	SetCanBeDamaged(false);

	Sprite = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Sprite"));
	SetRootComponent(Sprite);
	Sprite->SetMobility(EComponentMobility::Movable);
	Sprite->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sprite->SetGenerateOverlapEvents(false);
	Sprite->SetCastShadow(false);
	Sprite->bAffectDynamicIndirectLighting = false;
	Sprite->bAffectDistanceFieldLighting = false;
	Sprite->SetCanEverAffectNavigation(false);
	Sprite->NumCustomDataFloats = 0;   // örnek verisi kullanılmıyor: doğma/solma boyla verilir (veri GPU'ya ulaşmıyordu, saydamlık 0 kalıyordu)
}

void AYesilDuman::BeginPlay()
{
	Super::BeginPlay();

	Orijin = GetActorLocation();
	const bool bDusukKalite = Scalability::GetQualityLevels().EffectsQuality <= 1;
	const bool bOdaEtiket = Tags.ContainsByPredicate([](const FName& N) { return N.ToString().StartsWith(TEXT("OdaYaricap:")); });
	float HavuzYaricap = 350.f;
	for (const FName& Tg : Tags) { const FString Ts = Tg.ToString(); if (Ts.StartsWith(TEXT("OdaYaricap:"))) { HavuzYaricap = FCString::Atof(*Ts.Mid(11)); } }
	const float HavuzOlcek = FMath::Clamp(HavuzYaricap / 350.f, 1.f, 3.f);   // büyük odada daha çok parçacık (Salon ~2.5x)
	const bool bSizEtiket = Tags.ContainsByPredicate([](const FName& N) { return N.ToString().StartsWith(TEXT("OdaSizinti:")); });   // kapı altı sızıntı modu: püskürtme için daha çok parçacık
	Havuz = bDusukKalite ? (bSizEtiket ? 420 : 260) : (bOdaEtiket ? (CVarDumanIzgara.GetValueOnGameThread() > 0 ? 900 : FMath::RoundToInt((bSizEtiket ? 980.f : 560.f) * FMath::Pow(HavuzOlcek, 0.8f))) : 520);

	if (UStaticMesh* Duzlem = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")))
	{
		Sprite->SetStaticMesh(Duzlem);
	}
	if (UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Lanet/M_YesilDuman.M_YesilDuman")))
	{
		Sprite->SetMaterial(0, Mat);
		if (UMaterialInstanceDynamic* MID = Sprite->CreateDynamicMaterialInstance(0, Mat))
		{
			MID->SetScalarParameterValue(TEXT("Parlama"), Parlama);
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("YesilDuman: /Game/Lanet/M_YesilDuman bulunamadi (Tools/YesilDuman/materyal_kur.py ile uretilir)."));
	}

	// Ölü örnekler çok küçük ölçekte kaynakta bekler; iki çapa sınır kutusunu bulutun kaplayacağı alana yayar.
	Puflar.SetNum(Havuz);
	for (int32 i = 0; i < Havuz; ++i)
	{
		Sprite->AddInstance(FTransform(FRotator::ZeroRotator, Orijin, FVector(0.001f)), true);
	}
	FOdaAyar Oda;
	for (const FName& Etiket : Tags)
	{
		const FString S = Etiket.ToString();
		if (S.StartsWith(TEXT("OdaYaricap:"))) { Oda.Yaricap = FCString::Atof(*S.Mid(11)); Oda.bAktif = true; }
		else if (S.StartsWith(TEXT("OdaZemin:"))) { Oda.Zemin = FCString::Atof(*S.Mid(9)); }
		else if (S.StartsWith(TEXT("OdaTavan:"))) { Oda.Tavan = FCString::Atof(*S.Mid(9)); }
		else if (S.StartsWith(TEXT("OdaKapi:")))
		{
			TArray<FString> P3;
			S.Mid(8).ParseIntoArray(P3, TEXT(","));
			if (P3.Num() == 3)
			{
				Oda.bKapi = true;
				Oda.Kapi = FVector(FCString::Atof(*P3[0]), FCString::Atof(*P3[1]), FCString::Atof(*P3[2]));
			}
		}
		else if (S.StartsWith(TEXT("OdaSizinti:")))
		{
			TArray<FString> P3;
			S.Mid(11).ParseIntoArray(P3, TEXT(","));
			if (P3.Num() == 3)
			{
				Oda.bSiz = true;
				Oda.SizYon = FVector(FCString::Atof(*P3[0]), FCString::Atof(*P3[1]), 0.f).GetSafeNormal();
				Oda.SizDis = FCString::Atof(*P3[2]);
			}
		}
		else if (S.StartsWith(TEXT("OdaBuhur:")))
		{
			TArray<FString> P3;
			S.Mid(9).ParseIntoArray(P3, TEXT(","));
			if (P3.Num() == 3)
			{
				Oda.bBuh = true;
				Oda.BuhKonum = FVector(FCString::Atof(*P3[0]), FCString::Atof(*P3[1]), FCString::Atof(*P3[2]));
			}
		}
		else if (S.StartsWith(TEXT("OdaKutu:")))
		{
			TArray<FString> P6;
			S.Mid(8).ParseIntoArray(P6, TEXT(","));
			if (P6.Num() == 6)
			{
				Oda.bKutu = true;
				Oda.Mn = FVector(FCString::Atof(*P6[0]), FCString::Atof(*P6[1]), FCString::Atof(*P6[2]));
				Oda.Mx = FVector(FCString::Atof(*P6[3]), FCString::Atof(*P6[4]), FCString::Atof(*P6[5]));
			}
		}
	}
	GOda.FindOrAdd(this) = Oda;
	GKapi.Remove(this);   // bayat kapı listesi (adres yeniden kullanımı) kalmasın
	if (Oda.bAktif && CVarDumanIzgara.GetValueOnGameThread() > 0)
	{
		// Akışkan ızgarası: oda kutusu (yoksa yarıçap/zemin/tavandan), ~45 cm hücre; engeller bir kez taranır.
		for (auto It = GAkis.CreateIterator(); It; ++It) { if (!It.Key().IsValid()) { It.RemoveCurrent(); } }
		const FVector Marj(320.f, 320.f, 0.f);   // kapı açılınca duman koridora çıkabilsin diye oda dışında da ızgara var
		const FVector Mn = (Oda.bKutu ? Oda.Mn : FVector(Orijin.X - Oda.Yaricap, Orijin.Y - Oda.Yaricap, Oda.Zemin)) - Marj;
		const FVector Mx = (Oda.bKutu ? Oda.Mx : FVector(Orijin.X + Oda.Yaricap, Orijin.Y + Oda.Yaricap, Oda.Tavan)) + Marj;
		TSharedPtr<FAkis> A = MakeShared<FAkis>();
		A->Kur(Mn, Mx, 45.f);
		A->Engeller(GetWorld(), Orijin, this);
		GAkis.Add(TWeakObjectPtr<const AYesilDuman>(this), A);
		{
			FString Kat;
			for (int32 Z = 0; Z < A->NZ; ++Z)
			{
				int32 Sb = 0;
				for (int32 Y = 0; Y < A->NY; ++Y) for (int32 X = 0; X < A->NX; ++X) { if (!A->Kat(X, Y, Z)) { ++Sb; } }
				Kat += FString::Printf(TEXT("%d "), Sb);
			}
			UE_LOG(LogTemp, Log, TEXT("YesilDuman: katman basina serbest hucre (alttan uste): %s"), *Kat);
		}
		UE_LOG(LogTemp, Log, TEXT("YesilDuman: akiskan izgarasi %dx%dx%d (hucre %.0f cm), serbest hucre %d."), A->NX, A->NY, A->NZ, A->H, A->NSerbest);
	}
	const float Yay = Oda.bAktif ? Oda.Yaricap : 330.f * Boyut;
	const float AnkUst = Oda.bAktif ? Oda.Tavan : Orijin.Z + 420.f * Boyut;
	const float AnkAlt = Oda.bAktif ? Oda.Zemin : Orijin.Z;
	Sprite->AddInstance(FTransform(FRotator::ZeroRotator, FVector(Orijin.X + Yay, Orijin.Y + Yay, AnkUst), FVector(0.001f)), true);
	Sprite->AddInstance(FTransform(FRotator::ZeroRotator, FVector(Orijin.X - Yay, Orijin.Y - Yay, AnkAlt), FVector(0.001f)), true);
	bHazir = true;
}

void AYesilDuman::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bHazir || !Sprite) { return; }

	const float Dt = FMath::Min(DeltaSeconds, 0.05f);
	++GKare;
	Zaman += Dt;
	const float K = FMath::Max(Sure, 6.f) / 27.f;     // zaman ölçeği
	const float S = Zaman / K;                        // referans saniye
	const float Bz = FMath::Max(Boyut, 0.2f);
	UWorld* Dunya = GetWorld();
	// 16.12: lanet alınınca (etiket "DumanSonT:<zaman>") yeni duman doğmaz, mevcut duman ~6 sn'de solup silinir.
	float SonKalan = 1.f;
	if (Dunya && ActorHasTag(TEXT("DumanSon")))
	{
		for (const FName& Et : Tags)
		{
			const FString Es = Et.ToString();
			if (Es.StartsWith(TEXT("DumanSonT:")))
			{
				SonKalan = 1.f - (Dunya->GetTimeSeconds() - FCString::Atof(*Es.RightChop(10))) / 6.f;
				break;
			}
		}
		if (SonKalan <= 0.f) { GOda.Remove(this); Destroy(); return; }
	}
	const FOdaAyar* OdaP = GOda.Find(this);
	const bool bOda = OdaP && OdaP->bAktif;
	const FOdaAyar Oda = bOda ? *OdaP : FOdaAyar();

	FVector KameraKonum = Orijin + FVector(0.f, 0.f, 160.f);
	if (const APlayerController* PC = Dunya ? Dunya->GetFirstPlayerController() : nullptr)
	{
		if (PC->PlayerCameraManager) { KameraKonum = PC->PlayerCameraManager->GetCameraLocation(); }
	}

	// Performans (15.12): oyuncudan uzaktaki odanın dumanı çizilmez ve benzetimi durur (mahzen.Lanet.GorusMesafe, LanetSistemi'nde).
	if (bOda && Oda.bKutu)
	{
		float Gorus = 2200.f;
		if (const IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("mahzen.Lanet.GorusMesafe"))) { Gorus = V->GetFloat(); }
		if (Gorus > 0.f)
		{
			const FVector Yk(FMath::Clamp(KameraKonum.X, Oda.Mn.X, Oda.Mx.X), FMath::Clamp(KameraKonum.Y, Oda.Mn.Y, Oda.Mx.Y), FMath::Clamp(KameraKonum.Z, Oda.Mn.Z, Oda.Mx.Z));
			const FVector Fark = KameraKonum - Yk;
			if (FVector(Fark.X, Fark.Y, Fark.Z * 3.f).SizeSquared() > Gorus * Gorus)
			{
				if (Sprite->IsVisible()) { Sprite->SetVisibility(false); }
				return;
			}
		}
	}

	// ---- Kapı durumu (oda modu): açıkken duman dışarı taşar, kapalıyken taşmaz ve odanın dışından görünmez ----
	bool bKapiAcik = true;
	bool bKameraIc = true;   // kamera odanın içinde mi (kapı altı sızıntı modunda parçacık başına gizleme için dışarıda da lazım)
	if (bOda && Oda.bKutu)
	{
		FKapiDurum& KD = GKapi.FindOrAdd(this);
		if (!KD.bToplandi)
		{
			KD.bToplandi = true;
			FString OdaAd;
			for (const FName& Tg : Tags) { const FString Ts = Tg.ToString(); if (Ts.StartsWith(TEXT("LanetOda:"))) { OdaAd = Ts.Mid(9); } }
			if (Dunya && !OdaAd.IsEmpty())
			{
				const FString Muhur = OdaAd + TEXT(" mührü");
				for (TActorIterator<AActor> It(Dunya); It; ++It)
				{
					const FStrProperty* Sp = FindFProperty<FStrProperty>(It->GetClass(), TEXT("GerekliMuhurAdi"));
					if (Sp && FindFProperty<FBoolProperty>(It->GetClass(), TEXT("bAcik")) && Sp->GetPropertyValue_InContainer(*It) == Muhur) { KD.Kapilar.Add(*It); }
				}
			}
			UE_LOG(LogTemp, Log, TEXT("YesilDuman: '%s' odasi icin %d kapi bulundu"), *OdaAd, KD.Kapilar.Num());
		}
		KD.Zaman += Dt;
		if (KD.Zaman > 0.3f)
		{
			KD.Zaman = 0.f;
			bool bYeni = false;
			for (const TWeakObjectPtr<AActor>& Kp : KD.Kapilar)
			{
				const AActor* Ka = Kp.Get();
				const FBoolProperty* Bp = Ka ? FindFProperty<FBoolProperty>(Ka->GetClass(), TEXT("bAcik")) : nullptr;
				if (Bp && Bp->GetPropertyValue_InContainer(Ka)) { bYeni = true; break; }
			}
			if (bYeni != KD.bAcik) { UE_LOG(LogTemp, Log, TEXT("YesilDuman: kapi %s"), bYeni ? TEXT("ACIK (duman disari tasabilir)") : TEXT("KAPALI (duman iceride kalir)")); }
			KD.bAcik = bYeni;
		}
		bKapiAcik = KD.bAcik;
		const int32 Zorla = CVarDumanKapiZorla.GetValueOnGameThread();
		if (Zorla >= 0) { bKapiAcik = Zorla > 0; }
		// Kapı kapalıyken oda dışındaki dumanı gizle: kamera kutunun dışındaysa hiç çizme
		bKameraIc = KameraKonum.X > Oda.Mn.X - 30.f && KameraKonum.X < Oda.Mx.X + 30.f
			&& KameraKonum.Y > Oda.Mn.Y - 30.f && KameraKonum.Y < Oda.Mx.Y + 30.f
			&& KameraKonum.Z > Oda.Mn.Z - 60.f && KameraKonum.Z < Oda.Mx.Z + 60.f;
		Sprite->SetVisibility(bKapiAcik || bKameraIc || Oda.bSiz);   // kapı altı sızıntı modunda dışarıdan yalnız eşikteki sızıntı çizilir (parçacık başına, aşağıda)
	}

	// ---- Doğurma: iki ağız (aralarında 10 cm) ----
	const bool bDusukKalite = Scalability::GetQualityLevels().EffectsQuality <= 1;
	const FVector Sag = GetActorRightVector();
	const float GenKuvvet = CVarDumanGenlesme.GetValueOnGameThread();
	TSharedPtr<FAkis> Akis;
	if (bOda)
	{
		if (TSharedPtr<FAkis>* F = GAkis.Find(TWeakObjectPtr<const AYesilDuman>(this))) { Akis = *F; }
	}
	const bool bIzgara = Akis.IsValid();   // kapalıysa basit kuvvet modeli (varsayılan): odanın orta yüksekliğine çekim + merkezden yayılma
	const float OdaOlcek = (bOda && !bIzgara) ? FMath::Clamp(Oda.Yaricap / 350.f, 1.f, 3.f) : 1.f;   // büyük odada daha hızlı yayılma, büyük ve uzun ömürlü bulutlar
	auto Dogur = [&](FPuf& P)
	{
		const float Taraf = FMath::RandBool() ? 1.f : -1.f;
		const float YatayHiz = S < 2.f ? 10.f : (bOda ? 70.f : 34.f);   // sütun evresi dar, sonra dağınık
		P.bDis = false;
		P.bDuvar = false;
		bool bBuhAkis = false;
		if (bOda && Oda.bSiz)
		{
			// Kapı altı sızıntı: eşik boyunca (kapı genişliğinde) dar bir şerit; yerde başlar, odanın içine doğru alçaktan kayar.
			const FVector Yan(-Oda.SizYon.Y, Oda.SizYon.X, 0.f);
			const float Zar = FMath::FRand();
			const float Jet = 1.f + 0.9f * FMath::Exp(-S / 2.5f);   // ilk saniyelerde basınçla fışkırır
			if (Oda.bBuh && Zar < 0.14f)
			{
				// buhurdanın alevinden PÜSKÜREN duman: geniş koni, hızlı; kapı yüzü boyunca aşağı çarpıp eşikte kapı altından odaya girer
				P.bDis = true;
				bBuhAkis = true;
				P.Konum = Oda.BuhKonum + FVector(FMath::FRandRange(-3.f, 3.f), FMath::FRandRange(-3.f, 3.f), FMath::FRandRange(-2.f, 4.f));
				P.Hiz = -Oda.SizYon * FMath::FRandRange(6.f, 30.f) + Yan * FMath::FRandRange(-12.f, 12.f) + FVector(0.f, 0.f, FMath::FRandRange(-110.f, -50.f) * Jet);   // 16.12: fışkırma değil ağır, yavaş akış
			}
			else if (Zar < 0.14f + 0.10f)
			{
				// Duvarları kaplayan sis (15.12): kapının dış yüzünde, kapının iki yanına yayılan ve yukarı tırmanan büyük bulutlar;
				// kapı çevresindeki duvarlar neredeyse tavana kadar sisle kaplanır (yan duvarlar dahil), kısa süre sonra söner.
				P.bDis = true;
				P.bDuvar = true;
				P.Konum = Orijin - Oda.SizYon * Oda.SizDis + Yan * FMath::FRandRange(-60.f, 60.f) + FVector(0.f, 0.f, FMath::FRandRange(2.f, 60.f));
				P.Hiz = -Oda.SizYon * FMath::FRandRange(8.f, 40.f) * Jet + Yan * FMath::FRandRange(-34.f, 34.f) + FVector(0.f, 0.f, FMath::FRandRange(18.f, 55.f));
			}
			else if (Zar < 0.14f + 0.10f + 0.13f)
			{
				// kapının dış yüzünde, zeminde biriken sızıntı (kısa ömürlü; koridor dolmasın)
				P.bDis = true;
				P.Konum = Orijin - Oda.SizYon * Oda.SizDis + Yan * FMath::FRandRange(-38.f, 38.f) + FVector(0.f, 0.f, FMath::FRandRange(0.f, 4.f));
				P.Hiz = -Oda.SizYon * FMath::FRandRange(12.f, 46.f) * Jet + Yan * FMath::FRandRange(-16.f, 16.f) + FVector(0.f, 0.f, FMath::FRandRange(1.f, 8.f));
			}
			else
			{
				P.Konum = Orijin + Yan * FMath::FRandRange(-42.f, 42.f) + FVector(0.f, 0.f, FMath::FRandRange(0.f, 5.f));
				P.Hiz = Oda.SizYon * FMath::FRandRange(70.f, 170.f) * Jet + Yan * FMath::FRandRange(-30.f, 30.f) + FVector(0.f, 0.f, FMath::FRandRange(6.f, 34.f));
			}
		}
		else
		{
			P.Konum = Orijin + Sag * (5.f * Taraf * Bz) + FVector(FMath::FRandRange(-5.f, 5.f), FMath::FRandRange(-5.f, 5.f), FMath::FRandRange(0.f, 8.f)) * Bz;
			float Yukari = FMath::FRandRange(80.f, 120.f) * Bz;
			if (S < 1.f) { Yukari *= 1.5f; }
			const float Aci = FMath::FRandRange(0.f, 2.f * PI);
			const float Yr = FMath::Sqrt(FMath::FRand()) * YatayHiz * Bz;
			P.Hiz = FVector(FMath::Cos(Aci) * Yr, FMath::Sin(Aci) * Yr, Yukari);
		}
		P.Yas = 0.f;
		P.Omur = (bOda ? (bIzgara ? FMath::FRandRange(26.f, 34.f) : FMath::FRandRange(12.f, 16.f) * (1.f + 0.4f * (OdaOlcek - 1.f))) : FMath::FRandRange(6.f, 10.f)) * K;
		P.R0 = FMath::FRandRange(18.f, 26.f) * Bz * (bOda ? 1.4f * (1.f + 0.5f * (OdaOlcek - 1.f)) : 1.f);
		P.Buyume = FMath::FRandRange(2.5f, 4.f);
		P.Roll = FMath::FRandRange(0.f, 360.f);
		P.Donme = FMath::FRandRange(-14.f, 14.f);
		P.Tohum = FMath::FRandRange(0.f, 100.f);
			if (bOda && Oda.bSiz)
			{
				// 16.12: gerçek bulut hissi — daha büyük, daha seyrek, yavaş dönen ve düşük opaklıkta bulutlar; üst üste binerek yoğunlaşır
				P.Donme = FMath::FRandRange(-5.f, 5.f);
				if (!P.bDis) { P.R0 *= 1.7f; P.Buyume = FMath::FRandRange(1.6f, 2.6f); }   // 16.12: daha buyuk, ust uste binen bulutlar: baloncuk degil surekli akan sis
			}
		if (P.bDis)
		{
			P.Omur = (bBuhAkis ? FMath::FRandRange(3.2f, 4.2f) : FMath::FRandRange(2.5f, 4.5f)) * K;   // dışarıda kısa ömürlü, küçük: buhurdandan süzülen ince akış + eşikte alçak sızıntı
			P.R0 = (bBuhAkis ? FMath::FRandRange(8.f, 14.f) : FMath::FRandRange(10.f, 17.f)) * Bz;
			P.Buyume = FMath::FRandRange(1.8f, 2.6f);
			if (P.bDuvar)
			{
				P.Omur = FMath::FRandRange(3.f, 5.f) * K;      // duvara tırmanıp kalan sis: daha uzun ömürlü ve büyük
				P.R0 = FMath::FRandRange(16.f, 26.f) * Bz;
				P.Buyume = FMath::FRandRange(1.5f, 2.2f);
			}
		}
	};

	float DogHiz = bOda ? (S < 1.f ? 95.f : (S < 2.f ? 75.f : (bIzgara ? (S < 8.f ? 62.f : 28.f) : (S < 6.f ? 46.f : 34.f) * FMath::Pow(OdaOlcek, 0.8f)))) : DogumHizi(S);   // oda modunda kesilmez
	if (bOda && Oda.bSiz)
	{
		// 16.12: darbeli "pof pof" fışkırma kalktı (osuruk gibi duruyordu). Yavaş nefes alan, ağır ve sürekli akış: ~4 sn'de bir kabarıp azalır.
		const float Nefes = 0.5f + 0.5f * FMath::Sin(Zaman * 1.5f);
		const float Patlama = 1.f + 1.2f * FMath::Exp(-S / 2.5f);
		DogHiz *= 1.0f * Patlama * (0.7f + 0.6f * Nefes);
	}
	Birikim += Dt * DogHiz / K * (bDusukKalite ? 0.5f : 1.f);
	int32 Dogacak = 0;
	while (Birikim >= 1.f) { Birikim -= 1.f; ++Dogacak; }
	if (SonKalan < 1.f) { Dogacak = 0; Birikim = 0.f; }   // lanet alındı: yeni duman yok
	for (FPuf& P : Puflar)
	{
		if (Dogacak <= 0) { break; }
		if (P.Omur <= 0.f) { Dogur(P); --Dogacak; }
	}

	// ---- Akışkan ızgarası adımı (oda modu): parçacıklar bu akışla taşınır ----
	if (Akis.IsValid())
	{
		TArray<FVector> Pz;
		Pz.Reserve(Puflar.Num());
		for (const FPuf& Pf : Puflar) { if (Pf.Omur > 0.f) { Pz.Add(Pf.Konum); } }
		const float Aci = Zaman * 1.3f;
		const FVector JetYon = FVector(FMath::Cos(Aci), FMath::Sin(Aci), -0.25f).GetSafeNormal();
		const float JetGuc = S < 6.f ? 520.f + 160.f * FMath::Sin(Zaman * 3.f) : 140.f;   // ilk püskürme güçlü, sonra sabit
		bool bOyuncu = false; FVector OKonum = FVector::ZeroVector, OHiz = FVector::ZeroVector;
		if (const APlayerController* PCc = Dunya ? Dunya->GetFirstPlayerController() : nullptr)
		{
			if (const APawn* Pw = PCc->GetPawn())
			{
				OHiz = Pw->GetVelocity();
				bOyuncu = OHiz.SizeSquared() > 400.f;   // yalnız hareket ederken iter
				OKonum = Pw->GetActorLocation();
			}
		}
		Akis->KapiZaman += Dt;
		if (Oda.bKapi && Akis->KapiZaman > 0.4f) { Akis->KapiZaman = 0.f; Akis->KapiGuncelle(Dunya, Oda.Kapi, 230.f, this); }
		Akis->Adim(Dt, Pz, Orijin, JetYon, JetGuc, bOyuncu, OKonum, OHiz);
	}

	// Lanet sisi rengi + nefes (16.12): oda modunda her karede malzeme parametreleri güncellenir (mahzen.Lanet.SisRenk canlı değişir)
	if (bOda)
	{
		if (UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Sprite->GetMaterial(0)))
		{
			MID->SetVectorParameterValue(TEXT("RenkKoyu"), LanetSisRengi(0));
			MID->SetVectorParameterValue(TEXT("RenkOrta"), LanetSisRengi(1));
			MID->SetVectorParameterValue(TEXT("RenkAcik"), LanetSisRengi(2));
			MID->SetScalarParameterValue(TEXT("Nefes"), LanetNefes());
			// 23.12: kamera dumana yaklastikca seyrelir ve soner (ekran kaplanmasin).
			float YakinSeyrelt = 1.f;
			if (const APlayerController* KPC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
			{
				FVector KGoz; FRotator KBak; KPC->GetPlayerViewPoint(KGoz, KBak);
				YakinSeyrelt = FMath::Lerp(0.3f, 1.f, FMath::SmoothStep(120.f, 500.f, static_cast<float>(FVector::Dist(KGoz, GetActorLocation()))));
			}
			MID->SetScalarParameterValue(TEXT("Yogunluk"), (Oda.bSiz ? 0.75f : 1.f) * CVarOdaDumanOpak.GetValueOnGameThread() * FMath::Clamp(SonKalan, 0.f, 1.f) * YakinSeyrelt);
			MID->SetScalarParameterValue(TEXT("Parlama"), Parlama * ParlamaCarpan() * YakinSeyrelt);   // mahzen.Lanet.DumanParlamaCarpan ile canlı ölçeklenir
		}
	}

	// ---- Simülasyon ----
	FCollisionObjectQueryParams Nesneler;
	Nesneler.AddObjectTypesToQuery(ECC_WorldStatic);
	Nesneler.AddObjectTypesToQuery(ECC_WorldDynamic);
	FCollisionQueryParams Sorgu(SCENE_QUERY_STAT(YesilDuman), false, this);

	FVector RuzgarYatay = RuzgarYonu; RuzgarYatay.Z = 0.f;
	RuzgarYatay = RuzgarYatay.GetSafeNormal();
	const float RuzgarGuc = bOda ? 5.f : (16.f + 10.f * FMath::Sin(Zaman * 0.9f) + FMath::Max(0.f, (S - 18.f) / 6.f) * 60.f);
	const float Yayilma = (bOda && Oda.bSiz) ? YumusakAdim(0.5f, 5.f, S) : YumusakAdim(2.f, 10.f, S);   // sızıntı modunda duman daha çabuk yayılır

	int32 Canli = 0;
	// Tanı (yalnız oda modu, ~3 sn'de bir): canlı parçacıkların oda kutusunda 4x4 dağılımı (X satır, Y sütun)
	const bool bTani = bOda && Oda.bKutu && FMath::FloorToInt(Zaman / 3.f) != FMath::FloorToInt((Zaman - Dt) / 3.f);
	int32 TaniIzgara[16] = {};
	const int32 Son = Puflar.Num() - 1;
	for (int32 i = 0; i < Puflar.Num(); ++i)
	{
		FPuf& P = Puflar[i];
		const bool bSon = (i == Son);   // render durumunu yalnız son örnekte işaretle (her örnekte yeniden oluşturma = titreme)
		if (P.Omur <= 0.f)
		{
			Sprite->UpdateInstanceTransform(i, FTransform(FRotator::ZeroRotator, Orijin, FVector(0.001f)), true, bSon, true);
			continue;
		}
		P.Yas += Dt;
		if (P.Yas >= P.Omur)
		{
			P.Omur = 0.f;
			Sprite->UpdateInstanceTransform(i, FTransform(FRotator::ZeroRotator, Orijin, FVector(0.001f)), true, bSon, true);
			continue;
		}
		++Canli;
		if (bTani)
		{
			const FVector Gb = (P.Konum - Oda.Mn) / (Oda.Mx - Oda.Mn).ComponentMax(FVector(1.f));
			if (Gb.X >= 0.f && Gb.X < 1.f && Gb.Y >= 0.f && Gb.Y < 1.f) { ++TaniIzgara[FMath::Clamp((int32)(Gb.X * 4.f), 0, 3) * 4 + FMath::Clamp((int32)(Gb.Y * 4.f), 0, 3)]; }
		}

		// Kuvvetler: yükseldikçe zayıflayan kaldırma + türbülans + hafif rüzgar + yanlara yayılma
		const float Yuk = P.Konum.Z - Orijin.Z;
		const float Kal = FMath::Clamp(1.f - Yuk / (380.f * Bz), 0.f, 1.f);
		// Oda modunda dikey: odanın orta yüksekliğine doğru yumuşak çekim (tavan ve zemin arası dolsun).
		const float OrtaCekim = (bOda && Oda.bSiz) ? YumusakAdim(1.f, 8.f, S) : 1.f;   // sızıntıda önce yerde kayar, sonra yükselir
		FVector Ivme = bOda ? (bIzgara ? FVector::ZeroVector : FVector(0.f, 0.f, ((Oda.Zemin + Oda.Tavan) * 0.5f - P.Konum.Z) * 0.35f * OrtaCekim)) : FVector(0.f, 0.f, 95.f * Bz * Kal);
		const FVector Q = P.Konum * 0.012f + FVector(P.Tohum, Zaman * 0.22f, Zaman * 0.17f);
		Ivme.X += FMath::PerlinNoise3D(Q) * 170.f * Bz;
		Ivme.Y += FMath::PerlinNoise3D(Q + FVector(31.7f, 12.3f, 7.1f)) * 170.f * Bz;
		Ivme.Z += FMath::PerlinNoise3D(Q + FVector(5.3f, 44.1f, 19.9f)) * 60.f * Bz;
		if (bOda && Oda.bSiz)
		{
			// 16.12: kıvrılan akış. Yüksek frekanslı titreşim azalır; yerine yavaş, kıvrımlı akıntı alanı gelir (aynı yerdeki parçacıklar aynı yöne sürüklenir).
			Ivme.X *= 0.55f; Ivme.Y *= 0.55f;
			const float Aci2 = FMath::PerlinNoise3D(P.Konum * 0.0045f + FVector(0.f, 0.f, Zaman * 0.07f)) * 6.2832f * 1.6f;
			Ivme.X += FMath::Cos(Aci2) * 110.f;   // akiskan: surekli kivrilan akinti (telaslanmadan)
			Ivme.Y += FMath::Sin(Aci2) * 110.f;
		}
		Ivme += RuzgarYatay * RuzgarGuc;
		if (bIzgara) { Ivme *= 0.45f; }   // ızgara modunda ana hareket akışkan ızgarasından gelir; türbülans yalnız ince detay
		if (P.bDis) { Ivme *= 0.12f; }    // dış sızıntı: neredeyse hareketsiz, yerde yavaşça yayılır
		if (P.bDuvar)
		{
			// duvara tırmanan sis: yavaşça yukarı (~230 cm'ye kadar, tavan 290), sonra askıda kalıp solar; yanlara hafif yayılır
			Ivme.Z += (Yuk < 230.f) ? 20.f : -12.f;
		}
		const FVector2D Eksen(P.Konum.X - Orijin.X, P.Konum.Y - Orijin.Y);
		const float EksenUz = Eksen.Size();
		if (EksenUz > 1.f && !P.bDis)
		{
			float Sinir = bOda ? Oda.Yaricap : 290.f * Bz;   // ~5-6 m genişlik / oda yarıçapı
			if (bOda && !bIzgara)
			{
				// Her parçacığın kendi hedef mesafesi: kaynaktan oda kutusunun kenarına kadar olan mesafe içinde alan-düzgün rastgele.
				// Parçacık oraya varınca itme sıfırlanır → dağılım düzgün olur, duvarda yığılma olmaz.
				const float Dx = Eksen.X / EksenUz, Dy = Eksen.Y / EksenUz;
				float Tmax = Oda.Yaricap;
				if (Oda.bKutu)
				{
					const float Pay = -130.f;   // kutu harita hücre ızgarasından geldiği için kenarları bir hücre kadar eksik kesebilir (çekmeceli masalar kutunun ~90 cm dışında); duvarlar parçacığı zaten durdurur
					const float TX = FMath::Abs(Dx) > 1e-3f ? ((Dx > 0.f ? Oda.Mx.X - Pay - Orijin.X : Orijin.X - (Oda.Mn.X + Pay)) / FMath::Abs(Dx)) : 1e9f;
					const float TY = FMath::Abs(Dy) > 1e-3f ? ((Dy > 0.f ? Oda.Mx.Y - Pay - Orijin.Y : Orijin.Y - (Oda.Mn.Y + Pay)) / FMath::Abs(Dy)) : 1e9f;
					Tmax = FMath::Max(80.f, FMath::Min(TX, TY));
				}
				Sinir = Tmax * FMath::Sqrt(FMath::Frac(P.Tohum * 7.31f + 0.37f)) + 40.f;
			}
			Ivme += FVector(Eksen.X / EksenUz, Eksen.Y / EksenUz, 0.f) * (bOda ? (bIzgara ? 0.f : 95.f * OdaOlcek) : 38.f * Bz) * Yayilma * FMath::Clamp(1.f - EksenUz / Sinir, 0.f, 1.f);
		}
		P.Hiz += Ivme * Dt;
		if (Akis.IsValid()) { P.Hiz += (Akis->Hiz(P.Konum) + Akis->Gen(P.Konum, GenKuvvet, 320.f) - P.Hiz) * FMath::Clamp(2.5f * Dt, 0.f, 1.f); }   // parçacık akışı + genleşmeyi izler
		const float SurtYatay = FMath::Exp(-0.55f * Dt);
		const float SurtDikey = FMath::Exp(-0.8f * Dt);
		P.Hiz.X *= SurtYatay; P.Hiz.Y *= SurtYatay; P.Hiz.Z *= SurtDikey;
		if (bOda ? (P.Konum.Z > Oda.Tavan - 25.f) : (Yuk > 400.f * Bz)) { P.Hiz.Z = FMath::Min(P.Hiz.Z, 0.f) * 0.2f; }   // tavanda tutulur

		// Engel: duvar/zemin/tavandan geçmez, yana kayar
		const float U = P.Yas / P.Omur;
		const float R = P.R0 * FMath::Lerp(1.f, P.Buyume, YumusakAdim(0.f, 1.f, FMath::Min(1.f, U * 1.3f)));
		FVector Yeni = P.Konum + P.Hiz * Dt;
		const FVector Yon = (Yeni - P.Konum);
		if (Dunya && !Yon.IsNearlyZero() && (!bOda || (((uint32)i + (GKare & 1u)) & 1u) == 0u))   // oda modunda her karede yarısı taranır
		{
			const float Pay = FMath::Min(R * 0.45f, 40.f);
			FHitResult Vurus;
			if (Dunya->LineTraceSingleByObjectType(Vurus, P.Konum, Yeni + Yon.GetSafeNormal() * Pay, Nesneler, Sorgu) && !Vurus.bStartPenetrating)
			{
				Yeni = Vurus.Location + Vurus.ImpactNormal * Pay * 0.5f;
				P.Hiz -= FVector::DotProduct(P.Hiz, Vurus.ImpactNormal) * Vurus.ImpactNormal * 1.05f;
				if (Vurus.ImpactNormal.Z < -0.5f)   // tavan: tavanın altında yana yayılır
				{
					const float A2 = FMath::FRandRange(0.f, 2.f * PI);
					P.Hiz += FVector(FMath::Cos(A2), FMath::Sin(A2), 0.f) * 45.f * Bz;
				}
			}
		}
		P.Konum = Yeni;
		P.Roll += P.Donme * Dt;
		if (bOda && Oda.bKutu && !bKapiAcik)
		{
			// Kapı kapalı: odanın (130 cm paylı) kutusunun dışına çıkan duman hızla erir → dışarı taşma yok
			const float Dis = 140.f;
			if (P.Konum.X < Oda.Mn.X - Dis || P.Konum.X > Oda.Mx.X + Dis || P.Konum.Y < Oda.Mn.Y - Dis || P.Konum.Y > Oda.Mx.Y + Dis)
			{
				P.Omur = FMath::Min(P.Omur, P.Yas + 1.0f);
			}
		}

		// Doğma 0,3 sn'de, ömrün son %40'ında kaybolma
		const float Gir = FMath::Clamp(P.Yas / 0.3f, 0.f, 1.f);
		const float Cik = FMath::Clamp((P.Omur - P.Yas) / (0.4f * P.Omur), 0.f, 1.f);
		const float Alfa = Gir * YumusakAdim(0.f, 1.f, Cik);

		// Sprite: kameraya döner (düzlemin yüzey normali +Z)
		const FVector KameraYon = (KameraKonum - P.Konum).GetSafeNormal();
		const FQuat Don = FRotationMatrix::MakeFromZ(KameraYon).ToQuat() * FQuat(FVector(0.f, 0.f, 1.f), FMath::DegreesToRadians(P.Roll));
		float Olcek = R * 2.8f * FMath::Pow(Alfa, 0.5f) / 100.f;
		// Kapı altı sızıntı modu: kapı kapalıyken ve kamera odanın dışındayken yalnız kapının dış yüzündeki sızıntı çizilir.
		if (bOda && Oda.bSiz && !bKapiAcik && !bKameraIc && !P.bDis) { Olcek = 0.001f; }
		Sprite->UpdateInstanceTransform(i, FTransform(Don, P.Konum, FVector(Olcek, Olcek, 1.f)), true, bSon, true);
	}

	Sprite->UpdateBounds();
	Sprite->MarkRenderTransformDirty();

	// Efekt bitince kendini temizler (parçacık/obje kalmaz)
	if (bTani)
	{
		UE_LOG(LogTemp, Log, TEXT("YesilDuman tani t=%.0f canli=%d kaynak=(%.0f,%.0f) kutu X[%.0f..%.0f] Y[%.0f..%.0f] | satir X: [%d %d %d %d] [%d %d %d %d] [%d %d %d %d] [%d %d %d %d]"),
			S, Canli, Orijin.X, Orijin.Y, Oda.Mn.X, Oda.Mx.X, Oda.Mn.Y, Oda.Mx.Y,
			TaniIzgara[0], TaniIzgara[1], TaniIzgara[2], TaniIzgara[3], TaniIzgara[4], TaniIzgara[5], TaniIzgara[6], TaniIzgara[7],
			TaniIzgara[8], TaniIzgara[9], TaniIzgara[10], TaniIzgara[11], TaniIzgara[12], TaniIzgara[13], TaniIzgara[14], TaniIzgara[15]);
	}
	if (!bOda && ((S > 24.f && Canli == 0) || Zaman > Sure * 2.f + 12.f))
	{
		GOda.Remove(this);
		Destroy();
	}
}

static void YesilDumanBaslat(const TArray<FString>& Args, UWorld* Dunya)
{
	if (!Dunya) { return; }
	APlayerController* PC = Dunya->GetFirstPlayerController();
	if (!PC) { UE_LOG(LogTemp, Warning, TEXT("mahzen.YesilDuman: oyuncu yok.")); return; }

	FVector Goz; FRotator Bakis;
	PC->GetPlayerViewPoint(Goz, Bakis);
	FVector Hedef = Goz + Bakis.Vector() * 200.f;   // bakış yönünün 2 m önü

	FCollisionObjectQueryParams Nesneler;
	Nesneler.AddObjectTypesToQuery(ECC_WorldStatic);
	Nesneler.AddObjectTypesToQuery(ECC_WorldDynamic);
	FHitResult Zemin;
	if (Dunya->LineTraceSingleByObjectType(Zemin, Hedef, Hedef - FVector(0.f, 0.f, 400.f), Nesneler))
	{
		Hedef = Zemin.Location + FVector(0.f, 0.f, 4.f);   // sütunlar zeminden çıksın
	}

	AYesilDuman* Duman = Dunya->SpawnActorDeferred<AYesilDuman>(AYesilDuman::StaticClass(), FTransform(FRotator(0.f, Bakis.Yaw, 0.f), Hedef));
	if (!Duman) { return; }
	if (Args.Num() > 0) { Duman->Boyut = FCString::Atof(*Args[0]); }
	if (Args.Num() > 1) { Duman->Sure = FCString::Atof(*Args[1]); }
	Duman->FinishSpawning(FTransform(FRotator(0.f, Bakis.Yaw, 0.f), Hedef));
	UE_LOG(LogTemp, Log, TEXT("mahzen.YesilDuman: baslatildi (Boyut %.2f, Sure %.1f)."), Duman->Boyut, Duman->Sure);
}

static FAutoConsoleCommandWithWorldAndArgs GYesilDumanKomutu(
	TEXT("mahzen.YesilDuman"),
	TEXT("Bakis yonunun 2 m onunde yesil duman baslatir. Kullanim: mahzen.YesilDuman [Boyut] [Sure]"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&YesilDumanBaslat));
