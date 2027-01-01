#include "KasetIzleyici.h"
#include "KarakolDava.h"
#include "KizHedefSecici.h"
#include "MahzenHarita.h"

#include "Animation/AnimSequence.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Engine/Font.h"
#include "EtkilesimIpucuHUD.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "ImageUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SkeletalMeshLODRenderData.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Rendering/SlateRenderer.h"
#include "Sound/SoundWaveProcedural.h"
#include "Styling/CoreStyle.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SLeafWidget.h"

void GorunurIsikGozu(const FVector& Yer);   // IsikButcesi.cpp

static TAutoConsoleVariable<int32> CVarKasetAcilis(TEXT("mahzen.KasetAcilis"), 0, TEXT("Karakol acilinca 21 kaydin hepsi kendiliginden gelsin (1/0, yalniz inceleme icin)."));

static TAutoConsoleVariable<float> CVarSaatIsik(TEXT("mahzen.SaatIsik"), 60.f, TEXT("Eldeki cep saatini aydinlatan kucuk isik."));

namespace KasetNS
{
	// --- durus: butun alanlar tek sayi dizisi, boylece iki durus arasi gecis tek dongudur. Olculer cm (oyundaki boyda).
	enum EAlan { KX, KY, KZ, KEgim, KDon, KYan, Bel, BelYan, BelDon, Bas, BasDon, BasYan, LX, LY, LZ, RX, RY, RZ, FLX, FLY, FLZ, FRX, FRY, FRZ,
		BX, BY, BZ, BebYat, Devril, Titre, Hickir, Sallan, SallanHz, BSalla, BSallaHz, Vur, VurHz, Dirsek, Diz, DizYuk, Isaret, IsX, IsY, IsZ, BebAyak, AlanSayisi };
	struct FPoz { float A[AlanSayisi]; int32 LU = 0, RU = 0, BU = 1; int32 Tm[2] = { 0, 0 }; };   // Tm: sol/sag elin temasi: 1 bebek 2 yuz 3 kulak 4 yumruk-kapi 5 avuc-duvar 6 parmak ucu 7 yere avuc 8 cizer 9 acik el
	struct FAnahtar { float T = 0, D = .8f; FPoz P; FVector2D Yer = FVector2D::ZeroVector; float Yon = 0; float Yol = 0; };
	struct FSes { float T = 0; FString Ad; float Siddet = 1, Bas = 0, Sure = 0; bool bCaldi = false; };
	struct FIsik { FVector Yer; float Guc = 0; FLinearColor Renk; float Titre = 0; };
	struct FEsya { FString Yol; FVector A, B, Olcek; FRotator RA, RB; float T0 = 0, T1 = 0, G0 = -1, G1 = 999; FLinearColor Renk; bool bRenk = false; int32 El = 0; float H0 = 0, H1 = 0; FVector O = FVector::ZeroVector; };
	struct FYakin { float T0, T1; FVector Yer; float Fov; };   // kamera bu noktaya doner ve yaklasir
	struct FFigur { FVector Yer = FVector::ZeroVector; FVector Yer2 = FVector::ZeroVector; float Yon = 0, T0 = 0, T1 = 0; bool bVar = false; };
	/** Ipuclu kaset: kritik esyanin odadaki yeri ve ona bakilan/gosterilen anlar. Kim: 1 kiz bakar 2 kiz eliyle gosterir 3 bebek gosterir */
	struct FIpucu { FVector Yer = FVector::ZeroVector; float Yon = 0; int32 Kim = 0; TArray<FVector2D> An; };
	struct FKaset
	{
		FIpucu Ipucu;
		FString Oda, Saat; float Sure = 18, Fov = 62, Ir = 60; FVector Zemin, Kam, Bak;
		TArray<FAnahtar> Anahtar; TArray<FSes> Ses; TArray<FIsik> Isik; TArray<FEsya> Esya; TArray<FVector2D> Karart; TArray<TPair<FVector2D, FString>> Yazi; FFigur Golge, Adam; TArray<FYakin> Yakin;
		float KucukT = 6; bool bBebek = true;
	};

	struct FRig
	{
		TWeakObjectPtr<UPoseableMeshComponent> M; TArray<FTransform> Ref, L, C; TArray<int32> Ata;
		int32 Pelvis = -1, Boyun = -1, Kafa = -1, Bel[5], Omuz[2], Kol[2], El[2], But[2], Baldir[2], Ayak[2]; float PelvisZ = 0;
	};

	enum class EMod : uint8 { Kapali, Liste, Oynat };

	class SKasetEkran;
	class SSaatYazi;
	class SDolapEkran;

	struct FKritik { FString Oda; FVector Yer = FVector::ZeroVector; FTransform Durus; TWeakObjectPtr<AActor> A, Kopya, Bavulda; bool bAlindi = false, bKondu = false; };
	struct FGosterim { float W = 0; int32 Kim = 0; FVector P = FVector::ZeroVector; };

	struct FDurum
	{
		FKritik Es[4]; TSet<FString> Izlenen; TArray<FString> Secili; bool bSecildi = false, bHepsi = false; int32 Elde = -1, Gorulen = -1; float EldeT = 0; TWeakObjectPtr<UPointLightComponent> EldeIsik; TSharedPtr<SEtkilesimIpucu> EsyaIpucu; TSharedPtr<SSaatYazi> SaatYazi;
		TMap<FString, FString> Saatler; TWeakObjectPtr<AActor> Dolap; TWeakObjectPtr<USceneComponent> GozMentese[8]; TWeakObjectPtr<UStaticMeshComponent> GozKapak[8]; TWeakObjectPtr<UTextRenderComponent> GozYazi[8]; TWeakObjectPtr<UPointLightComponent> DolapIsik;
		bool bDolapKuruldu = false, bGirDogru = false, bBavulKapandi = false; float GozAci[8] = {}, GirBekle = 0; int32 GozSecili = -1, GozBakilan = -1, Yanlis = 0; FString Girilen; TSharedPtr<SDolapEkran> DolapEkran; TSharedPtr<SEtkilesimIpucu> DolapIpucu;
		TWeakObjectPtr<AActor> Bavul; bool bBavulGorulur = false; TSharedPtr<SEtkilesimIpucu> BavulIpucu; FGosterim Gos;
		TWeakObjectPtr<UWorld> W; TWeakObjectPtr<AKarakolDava> Dv; TWeakObjectPtr<AActor> Sahip;
		TArray<FKaset> K; EMod Mod = EMod::Kapali; int32 Sec = 0; float T = 0; float Acik = 0; bool bOtoAcildi = false; float Bekle = 0;
		FRig Kiz, Golge; FRig Adam; TArray<FVector> YuzB, BebB; FString TemasYazi;
		FRig Bebek; TArray<TWeakObjectPtr<UStaticMeshComponent>> Esyalar;
		TWeakObjectPtr<USceneCaptureComponent2D> Goz; TWeakObjectPtr<USpotLightComponent> Ir; TWeakObjectPtr<UPointLightComponent> Lamba[3];
		TStrongObjectPtr<UTextureRenderTarget2D> Buyuk; TArray<TStrongObjectPtr<UTextureRenderTarget2D>> Kucuk; TArray<bool> KucukHazir;
		TStrongObjectPtr<UTexture2D> Kar, Cizgi; TArray<TWeakObjectPtr<UAudioComponent>> Calan;
		TStrongObjectPtr<UFont> Daktilo; TSharedPtr<SKasetEkran> Ekran; float KareBirikim = 0; int32 Kurulu = -1; TArray<FIntPoint> KareSira; int32 KareBekle = 0;
	};
	static FDurum* D = nullptr;

	static const FVector F(0, 1, 0), R(-1, 0, 0), U(0, 0, 1);   // modelin onu +Y, solu +X
	static FQuat One(float Dr) { return FQuat(R, FMath::DegreesToRadians(Dr)); }
	static FQuat Saga(float Dr) { return FQuat(-F, FMath::DegreesToRadians(Dr)); }
	static FQuat Don(float Dr) { return FQuat(U, FMath::DegreesToRadians(Dr)); }

	// --- kucuk json okuyucu (Json modulu bagli degil; eklemek tam derleme isterdi)
	struct FJsonValue; 
	struct FJsonObject
	{
		TMap<FString, TSharedPtr<FJsonValue>> Values;
		bool HasField(const TCHAR* A) const { return Values.Contains(A); }
		bool TryGetNumberField(const TCHAR* A, double& X) const; bool TryGetArrayField(const TCHAR* A, const TArray<TSharedPtr<FJsonValue>>*& X) const; bool TryGetObjectField(const TCHAR* A, const TSharedPtr<FJsonObject>*& X) const;
		FString GetStringField(const TCHAR* A) const; const TArray<TSharedPtr<FJsonValue>>& GetArrayField(const TCHAR* A) const; TSharedPtr<FJsonObject> GetObjectField(const TCHAR* A) const;
	};
	struct FJsonValue
	{
		int32 Tur = 0; double N = 0; FString S; TArray<TSharedPtr<FJsonValue>> Dz; TSharedPtr<FJsonObject> O;   // 1 sayi 2 yazi 3 dizi 4 nesne
		double AsNumber() const { return N; } const FString& AsString() const { return S; } const TArray<TSharedPtr<FJsonValue>>& AsArray() const { return Dz; } const TSharedPtr<FJsonObject>& AsObject() const { return O; }
	};
	bool FJsonObject::TryGetNumberField(const TCHAR* A, double& X) const { const TSharedPtr<FJsonValue>* V = Values.Find(A); if (!V || (*V)->Tur != 1) { return false; } X = (*V)->N; return true; }
	bool FJsonObject::TryGetArrayField(const TCHAR* A, const TArray<TSharedPtr<FJsonValue>>*& X) const { const TSharedPtr<FJsonValue>* V = Values.Find(A); if (!V || (*V)->Tur != 3) { return false; } X = &(*V)->Dz; return true; }
	bool FJsonObject::TryGetObjectField(const TCHAR* A, const TSharedPtr<FJsonObject>*& X) const { const TSharedPtr<FJsonValue>* V = Values.Find(A); if (!V || (*V)->Tur != 4) { return false; } X = &(*V)->O; return true; }
	FString FJsonObject::GetStringField(const TCHAR* A) const { const TSharedPtr<FJsonValue>* V = Values.Find(A); return V ? (*V)->S : FString(); }
	const TArray<TSharedPtr<FJsonValue>>& FJsonObject::GetArrayField(const TCHAR* A) const { static const TArray<TSharedPtr<FJsonValue>> Bos; const TSharedPtr<FJsonValue>* V = Values.Find(A); return V ? (*V)->Dz : Bos; }
	TSharedPtr<FJsonObject> FJsonObject::GetObjectField(const TCHAR* A) const { const TSharedPtr<FJsonValue>* V = Values.Find(A); return V && (*V)->O ? (*V)->O : MakeShared<FJsonObject>(); }
	static TSharedPtr<FJsonValue> JsonOku(const TCHAR*& P)
	{
		auto Atla = [&P] { while (*P && (FChar::IsWhitespace(*P) || *P == ',' || *P == ':')) { ++P; } };
		auto Yazi = [&P] { FString S; ++P; while (*P && *P != '"') { if (*P == '\\' && P[1]) { ++P; } S.AppendChar(*P++); } if (*P) { ++P; } return S; };
		Atla(); if (!*P) { return nullptr; } TSharedPtr<FJsonValue> V = MakeShared<FJsonValue>();
		if (*P == '"') { V->Tur = 2; V->S = Yazi(); }
		else if (*P == '[') { V->Tur = 3; ++P; for (Atla(); *P && *P != ']'; Atla()) { TSharedPtr<FJsonValue> X = JsonOku(P); if (!X) { return nullptr; } V->Dz.Add(X); } if (*P) { ++P; } }
		else if (*P == '{') { V->Tur = 4; V->O = MakeShared<FJsonObject>(); ++P; for (Atla(); *P == '"'; Atla()) { const FString A = Yazi(); TSharedPtr<FJsonValue> X = JsonOku(P); if (!X) { return nullptr; } V->O->Values.Add(A, X); } if (*P != '}') { return nullptr; } ++P; }
		else { FString X; while (*P && (FChar::IsDigit(*P) || *P == '-' || *P == '+' || *P == '.' || *P == 'e' || *P == 'E')) { X.AppendChar(*P++); } if (X.IsEmpty()) { return nullptr; } V->Tur = 1; V->N = FCString::Atod(*X); }
		return V;
	}

	static FVector Vek(const TSharedPtr<FJsonObject>& O, const TCHAR* Ad, const FVector& V = FVector::ZeroVector)
	{
		const TArray<TSharedPtr<FJsonValue>>* A; if (!O->TryGetArrayField(Ad, A) || A->Num() < 3) { return V; }
		return FVector((*A)[0]->AsNumber(), (*A)[1]->AsNumber(), (*A)[2]->AsNumber());
	}
	static double Say(const TSharedPtr<FJsonObject>& O, const TCHAR* Ad, double V) { double X; return O->TryGetNumberField(Ad, X) ? X : V; }
	static void Koy(const TSharedPtr<FJsonObject>& O, const TCHAR* Ad, FPoz& P, int32 I, int32 N)
	{
		const TArray<TSharedPtr<FJsonValue>>* A; double X;
		if (O->TryGetArrayField(Ad, A)) { for (int32 k = 0; k < FMath::Min(N, A->Num()); ++k) { P.A[I + k] = (*A)[k]->AsNumber(); } }
		else if (O->TryGetNumberField(Ad, X)) { P.A[I] = X; }
	}
	static void PozOku(const TSharedPtr<FJsonObject>& O, FPoz& P)
	{
		Koy(O, TEXT("k"), P, KX, 3); Koy(O, TEXT("ke"), P, KEgim, 3); Koy(O, TEXT("b"), P, Bel, 3); Koy(O, TEXT("h"), P, Bas, 3);
		Koy(O, TEXT("l"), P, LX, 3); Koy(O, TEXT("r"), P, RX, 3); Koy(O, TEXT("fl"), P, FLX, 3); Koy(O, TEXT("fr"), P, FRX, 3);
		Koy(O, TEXT("bb"), P, BX, 3); Koy(O, TEXT("by"), P, BebYat, 1); Koy(O, TEXT("dev"), P, Devril, 1); Koy(O, TEXT("titre"), P, Titre, 1); Koy(O, TEXT("hic"), P, Hickir, 1);
		Koy(O, TEXT("sal"), P, Sallan, 2); Koy(O, TEXT("bsal"), P, BSalla, 2); Koy(O, TEXT("vur"), P, Vur, 2); Koy(O, TEXT("dir"), P, Dirsek, 1); Koy(O, TEXT("diz"), P, Diz, 2); Koy(O, TEXT("is"), P, Isaret, 4); Koy(O, TEXT("ay"), P, BebAyak, 1);
		{ const TArray<TSharedPtr<FJsonValue>>* X; if (O->TryGetArrayField(TEXT("t"), X) && X->Num() == 2) { P.Tm[0] = (*X)[0]->AsNumber(); P.Tm[1] = (*X)[1]->AsNumber(); } }
		P.LU = Say(O, TEXT("lu"), P.LU); P.RU = Say(O, TEXT("ru"), P.RU); P.BU = Say(O, TEXT("bu"), P.BU);
	}
	static FFigur FigurOku(const TSharedPtr<FJsonObject>& O, const TCHAR* Ad)
	{
		FFigur G; const TSharedPtr<FJsonObject>* X;
		if (O->TryGetObjectField(Ad, X)) { G.bVar = true; G.Yer = Vek(*X, TEXT("yer")); G.Yer2 = Vek(*X, TEXT("yer2"), G.Yer); G.Yon = Say(*X, TEXT("yon"), 0); G.T0 = Say(*X, TEXT("t0"), 0); G.T1 = Say(*X, TEXT("t1"), 99); }
		return G;
	}
	static bool KokOku(const FString& S, TSharedPtr<FJsonObject>& J) { const TCHAR* P = *S; const TSharedPtr<FJsonValue> V = JsonOku(P); J = V ? V->O : nullptr; return J.IsValid(); }
	static bool Oku(TArray<FKaset>& Out)
	{
		FString S; TSharedPtr<FJsonObject> J;
		if (!FFileHelper::LoadFileToString(S, *(FPaths::ProjectContentDir() / TEXT("Kaset/kasetler.json"))) || !KokOku(S, J))
		{ UE_LOG(LogTemp, Warning, TEXT("Kaset: kasetler.json okunamadi")); return false; }
		TMap<FString, FPoz> Pz; FPoz Temel; FMemory::Memzero(Temel.A, sizeof(Temel.A)); Temel.A[KZ] = -1; Temel.A[FLY] = -9; Temel.A[FRY] = 9; Temel.A[SallanHz] = .35f; Temel.A[BSallaHz] = .9f; Temel.A[VurHz] = 1.4f;
		const TSharedPtr<FJsonObject> PO = J->GetObjectField(TEXT("pozlar"));
		if (PO->HasField(TEXT("TEMEL"))) { PozOku(PO->GetObjectField(TEXT("TEMEL")), Temel); }
		for (const auto& E : PO->Values) { FPoz P = Temel; PozOku(E.Value->AsObject(), P); Pz.Add(FString(E.Key), P); }
		Out.Reset();
		for (const TSharedPtr<FJsonValue>& V : J->GetArrayField(TEXT("kasetler")))
		{
			const TSharedPtr<FJsonObject> O = V->AsObject(); FKaset K; const TArray<TSharedPtr<FJsonValue>>* A;
			K.Oda = O->GetStringField(TEXT("oda")); K.Saat = O->GetStringField(TEXT("saat")); K.Sure = Say(O, TEXT("sure"), 18); K.Fov = Say(O, TEXT("fov"), 62); K.Ir = Say(O, TEXT("ir"), 60); K.KucukT = Say(O, TEXT("kucuk"), 6);
			K.Zemin = Vek(O, TEXT("zemin")); K.Kam = Vek(O, TEXT("kam")); K.Bak = Vek(O, TEXT("bak")); K.bBebek = Say(O, TEXT("bebek"), 1) > .5;
			K.Golge = FigurOku(O, TEXT("golge")); K.Adam = FigurOku(O, TEXT("adam"));
			for (const TSharedPtr<FJsonValue>& X : O->GetArrayField(TEXT("anahtar")))
			{
				const TSharedPtr<FJsonObject> Q = X->AsObject(); FAnahtar N; FString Ad = Q->GetStringField(TEXT("p"));
				if (const FPoz* P = Pz.Find(Ad)) { N.P = *P; } else { N.P = Temel; UE_LOG(LogTemp, Warning, TEXT("Kaset: durus yok: %s"), *Ad); }
				PozOku(Q, N.P); N.T = Say(Q, TEXT("t"), 0); N.D = FMath::Max(.05, Say(Q, TEXT("d"), .8)); const FAnahtar* O2 = K.Anahtar.Num() ? &K.Anahtar.Last() : nullptr;
				N.Yer.X = Say(Q, TEXT("x"), O2 ? O2->Yer.X : 0); N.Yer.Y = Say(Q, TEXT("y"), O2 ? O2->Yer.Y : 0); N.Yon = Say(Q, TEXT("yon"), O2 ? O2->Yon : 0);
				if (O2) { N.Yol = O2->Yol + (N.Yer - O2->Yer).Size(); N.Yon = O2->Yon + FMath::FindDeltaAngleDegrees(O2->Yon, N.Yon); }
				K.Anahtar.Add(N);
			}
			if (O->TryGetArrayField(TEXT("ses"), A)) { for (const auto& X : *A) { const auto& Q = X->AsArray(); FSes N; N.T = Q[0]->AsNumber(); N.Ad = Q[1]->AsString(); if (Q.Num() > 2) { N.Siddet = Q[2]->AsNumber(); } if (Q.Num() > 3) { N.Bas = Q[3]->AsNumber(); } if (Q.Num() > 4) { N.Sure = Q[4]->AsNumber(); } K.Ses.Add(N); } }
			if (O->TryGetArrayField(TEXT("isik"), A)) { for (const auto& X : *A) { const auto& Q = X->AsArray(); FIsik N; N.Yer = FVector(Q[0]->AsNumber(), Q[1]->AsNumber(), Q[2]->AsNumber()); N.Guc = Q[3]->AsNumber(); N.Renk = FLinearColor(Q[4]->AsNumber(), Q[5]->AsNumber(), Q[6]->AsNumber()); N.Titre = Q.Num() > 7 ? Q[7]->AsNumber() : 0; K.Isik.Add(N); } }
			if (O->TryGetArrayField(TEXT("yakin"), A)) { for (const auto& X : *A) { const auto& Q = X->AsArray(); K.Yakin.Add({ (float)Q[0]->AsNumber(), (float)Q[1]->AsNumber(), FVector(Q[2]->AsNumber(), Q[3]->AsNumber(), Q[4]->AsNumber()), (float)Q[5]->AsNumber() }); } }
			if (O->TryGetArrayField(TEXT("karart"), A)) { for (const auto& X : *A) { K.Karart.Add(FVector2D(X->AsArray()[0]->AsNumber(), X->AsArray()[1]->AsNumber())); } }
			if (O->TryGetArrayField(TEXT("yazi"), A)) { for (const auto& X : *A) { K.Yazi.Add({ FVector2D(X->AsArray()[0]->AsNumber(), X->AsArray()[1]->AsNumber()), X->AsArray()[2]->AsString() }); } }
			if (O->TryGetArrayField(TEXT("esya"), A)) { for (const auto& X : *A)
			{
				const TSharedPtr<FJsonObject> Q = X->AsObject(); FEsya N; N.Yol = Q->GetStringField(TEXT("m")); N.A = Vek(Q, TEXT("a")); N.B = Vek(Q, TEXT("b"), N.A); N.Olcek = Vek(Q, TEXT("s"), FVector::OneVector);
				const FVector Ra = Vek(Q, TEXT("ra")), Rb = Vek(Q, TEXT("rb"), Ra), Rn = Vek(Q, TEXT("renk"), FVector(-1)); N.RA = FRotator(Ra.X, Ra.Y, Ra.Z); N.RB = FRotator(Rb.X, Rb.Y, Rb.Z); N.T0 = Say(Q, TEXT("t0"), 0); N.T1 = Say(Q, TEXT("t1"), N.T0); N.G0 = Say(Q, TEXT("g0"), -1); N.G1 = Say(Q, TEXT("g1"), 999); N.El = Say(Q, TEXT("el"), 0); N.H0 = Say(Q, TEXT("h0"), 0); N.H1 = Say(Q, TEXT("h1"), 999); N.O = Vek(Q, TEXT("o"));
				N.bRenk = Rn.X >= 0; N.Renk = FLinearColor(Rn.X, Rn.Y, Rn.Z); K.Esya.Add(N);
			} }
			const TSharedPtr<FJsonObject>* Ip; if (O->TryGetObjectField(TEXT("ipucu"), Ip))
			{
				K.Ipucu.Yer = Vek(*Ip, TEXT("yer")); K.Ipucu.Yon = Say(*Ip, TEXT("yon"), 0); K.Ipucu.Kim = Say(*Ip, TEXT("kim"), 1);
				for (const TSharedPtr<FJsonValue>& Vi : (*Ip)->GetArrayField(TEXT("an"))) { const TArray<TSharedPtr<FJsonValue>>& X = Vi->AsArray(); if (X.Num() > 1) { K.Ipucu.An.Add(FVector2D(X[0]->AsNumber(), X[1]->AsNumber())); } }
			}
			if (K.Anahtar.Num()) { Out.Add(K); }
		}
		return Out.Num() > 0;
	}

	// ---------------------------------------------------------------- iskelet
	static void Hesapla(FRig& G, int32 Bas0 = 0) { for (int32 i = Bas0; i < G.L.Num(); ++i) { G.C[i] = G.Ata[i] >= 0 ? G.L[i] * G.C[G.Ata[i]] : G.L[i]; } }
	static void Cevir(FRig& G, int32 B, const FQuat& Q) { if (B < 0) { return; } const FQuat P = G.Ata[B] >= 0 ? G.C[G.Ata[B]].GetRotation() : FQuat::Identity; G.L[B].SetRotation((P.Inverse() * Q * G.C[B].GetRotation()).GetNormalized()); Hesapla(G, B); }
	static void Yonelt(FRig& G, int32 B, int32 Cocuk, const FVector& Hedef) { const FVector A = G.C[Cocuk].GetLocation() - G.C[B].GetLocation(), H = Hedef - G.C[B].GetLocation(); if (!A.IsNearlyZero() && !H.IsNearlyZero()) { Cevir(G, B, FQuat::FindBetweenVectors(A, H)); } }
	static void IkiKemik(FRig& G, int32 A, int32 B, int32 Cc, const FVector& Hedef, const FVector& Kutup)
	{
		if (A < 0 || B < 0 || Cc < 0) { return; }
		const FVector S = G.C[A].GetLocation(); const double a = (G.C[B].GetLocation() - S).Size(), b = (G.C[Cc].GetLocation() - G.C[B].GetLocation()).Size();
		FVector Y = Hedef - S; double m = Y.Size(); if (m < 1e-3) { return; } Y /= m; m = FMath::Clamp(m, FMath::Abs(a - b) + .5, (a + b) * .998);
		const double c = FMath::Clamp((a * a + m * m - b * b) / (2 * a * m), -1., 1.); FVector P = (Kutup - Y * (Kutup | Y)).GetSafeNormal(); if (P.IsZero()) { P = FVector::CrossProduct(Y, R).GetSafeNormal(); }
		Yonelt(G, A, B, S + Y * (a * c) + P * (a * FMath::Sqrt(FMath::Max(0., 1 - c * c)))); Yonelt(G, B, Cc, S + Y * m);
	}
	static bool RigKur(FRig& G, UPoseableMeshComponent* M, USkeletalMesh* Ms)
	{
		G.M = M; const FReferenceSkeleton& RS = Ms->GetRefSkeleton(); G.Ref = RS.GetRefBonePose(); G.L = G.Ref; G.C.SetNum(G.Ref.Num()); G.Ata.SetNum(G.Ref.Num());
		for (int32 i = 0; i < G.Ref.Num(); ++i) { G.Ata[i] = RS.GetParentIndex(i); }
		auto B = [&RS](const TCHAR* N) { return RS.FindBoneIndex(FName(N)); };
		G.Pelvis = B(TEXT("pelvis")); G.Boyun = B(TEXT("neck_01")); G.Kafa = B(TEXT("head"));
		for (int32 i = 0; i < 5; ++i) { G.Bel[i] = B(*FString::Printf(TEXT("spine_0%d"), i + 1)); }
		for (int32 i = 0; i < 2; ++i) { const TCHAR* E = i ? TEXT("_r") : TEXT("_l"); auto X = [&](const TCHAR* N) { return B(*(FString(N) + E)); }; G.Omuz[i] = X(TEXT("clavicle")); G.Kol[i] = X(TEXT("upperarm")); G.El[i] = X(TEXT("hand")); G.But[i] = X(TEXT("thigh")); G.Baldir[i] = X(TEXT("calf")); G.Ayak[i] = X(TEXT("foot")); }
		if (G.Pelvis < 0)
		{
			G.Pelvis = B(TEXT("Hips")); G.Boyun = B(TEXT("neck")); G.Kafa = B(TEXT("Head")); const TCHAR* Bl[5] = { TEXT("Spine02"), TEXT("Spine01"), TEXT("Spine"), TEXT("-"), TEXT("-") }; for (int32 i = 0; i < 5; ++i) { G.Bel[i] = B(Bl[i]); }
			for (int32 i = 0; i < 2; ++i) { const TCHAR* E = i ? TEXT("Right") : TEXT("Left"); auto X = [&](const TCHAR* N) { return B(*(FString(E) + N)); }; G.Omuz[i] = X(TEXT("Shoulder")); G.Kol[i] = X(TEXT("Arm")); G.El[i] = X(TEXT("Hand")); G.But[i] = X(TEXT("UpLeg")); G.Baldir[i] = X(TEXT("Leg")); G.Ayak[i] = X(TEXT("Foot")); }
		}
		Hesapla(G); G.PelvisZ = G.Pelvis >= 0 ? G.C[G.Pelvis].GetLocation().Z : 0;
		return G.Pelvis >= 0 && G.Kafa >= 0 && G.Ayak[0] >= 0 && G.El[0] >= 0;
	}
	static int32 OnKol(const FRig& G, int32 i) { return G.Ata[G.El[i]]; }

	static FVector UzayNokta(const FRig& G, int32 Uzay, const FVector& P, const TArray<FTransform>& Rc, float K)
	{
		const FVector V = (F * P.X + R * P.Y + U * P.Z) * K; const int32 B = Uzay == 2 ? G.Kafa : G.Bel[4] >= 0 ? G.Bel[4] : G.Bel[2];
		if (Uzay == 0) { return V; }
		return G.C[B].GetLocation() + (G.C[B].GetRotation() * Rc[B].GetRotation().Inverse()).RotateVector(V);
	}
	/** Avucu Hedefe cevirir (bilek ekseninde) ve parmaklari kivirir; W 0..1. */
	static void Kavra(FRig& G, int32 i, const FVector& Hedef, float W, float Kivrim)
	{
		const USkinnedMeshComponent* M = G.M.Get(); if (!M || W < .01f) { return; } const TCHAR* E = i ? TEXT("_r") : TEXT("_l"); auto B = [&](const FString& N) { return M->GetBoneIndex(FName(*(N + E))); };
		const int32 H = G.El[i], Is = B(TEXT("index_01")), Sr = B(TEXT("pinky_01")), Or = B(TEXT("middle_01")); if (H < 0 || Is < 0 || Sr < 0 || Or < 0) { return; }
		auto Avuc = [&]() { const FVector O = G.C[H].GetLocation(); return (FVector::CrossProduct(G.C[Is].GetLocation() - O, G.C[Sr].GetLocation() - O) * (i ? -1. : 1.)).GetSafeNormal(); };
		const FVector Ek = (G.C[Or].GetLocation() - G.C[H].GetLocation()).GetSafeNormal(), N0 = FVector::VectorPlaneProject(Avuc(), Ek).GetSafeNormal(), N1 = FVector::VectorPlaneProject(Hedef - G.C[Or].GetLocation(), Ek).GetSafeNormal();
		if (!N0.IsZero() && !N1.IsZero()) { double Ac = FMath::Atan2(FVector::CrossProduct(N0, N1) | Ek, N0 | N1); if (FMath::Abs(Ac) > 1.5) { Ac = FMath::Sign(Ac) * 1.5 * (PI - FMath::Abs(Ac)) / (PI - 1.5); } Cevir(G, H, FQuat(Ek, Ac * W)); }
		const FVector N = Avuc(), Km = FVector::CrossProduct((G.C[Or].GetLocation() - G.C[H].GetLocation()).GetSafeNormal(), N).GetSafeNormal();
		for (const TCHAR* Pr : { TEXT("index"), TEXT("middle"), TEXT("ring"), TEXT("pinky") }) { for (int32 k = 1; k <= 3; ++k) { Cevir(G, B(FString::Printf(TEXT("%s_0%d"), Pr, k)), FQuat(Km, FMath::DegreesToRadians(Kivrim * W))); } }
	}
	// --- temas: avuc gercek yuzeye oturur, parmaklar degdigi yerde durur
	static void BulutAl(USkinnedMeshComponent* M, TArray<FVector>& Out, double Aralik, int32 Malzeme, TFunctionRef<bool(const FVector&)> Sec)
	{
		Out.Reset(); FSkeletalMeshRenderData* RD = M->GetSkeletalMeshRenderData(); FSkinWeightVertexBuffer* Ag = M->GetSkinWeightBuffer(0); if (!RD || !RD->LODRenderData.Num() || !Ag) { return; }
		const FSkeletalMeshLODRenderData& L = RD->LODRenderData[0]; TArray<FMatrix44f> Rl; TArray<FVector3f> Ps; M->CacheRefToLocalMatrices(Rl); USkinnedMeshComponent::ComputeSkinnedPositions(M, Ps, Rl, L, *Ag);
		TSet<FIntVector> Var; for (const FSkelMeshRenderSection& Bl : L.RenderSections) { if (Malzeme >= 0 && Bl.MaterialIndex != Malzeme) { continue; } for (uint32 k = Bl.BaseVertexIndex; k < Bl.BaseVertexIndex + Bl.NumVertices && k < uint32(Ps.Num()); ++k) { const FVector P(Ps[k]); bool bV = false; if (!Sec(P)) { continue; } Var.Add(FIntVector(FMath::FloorToInt(P.X / Aralik), FMath::FloorToInt(P.Y / Aralik), FMath::FloorToInt(P.Z / Aralik)), &bV); if (!bV) { Out.Add(P); } } }
	}
	/** Isinin bulutla ilk karsilastigi uzaklik; yoksa 1e9. */
	static double Isin(const TArray<FVector>& B, const FTransform& X, const FVector& O, const FVector& Yn, double Yc)
	{
		const double Ol = X.GetScale3D().X; const FVector o = X.InverseTransformPosition(O), y = X.InverseTransformVectorNoScale(Yn); const double c = FMath::Square(Yc / Ol); double En = 1e9;
		for (const FVector& P : B) { const FVector v = P - o; const double t = v | y; if (t > 0 && t * Ol < En && (v - y * t).SizeSquared() < c) { En = t * Ol; } } return En;
	}
	static bool Yakin(const TArray<FVector>& B, const FTransform& X, const FVector& O, double Yc) { const FVector o = X.InverseTransformPosition(O); const double c = FMath::Square(Yc / X.GetScale3D().X); for (const FVector& P : B) { if (FVector::DistSquared(P, o) < c) { return true; } } return false; }
	struct FElKemik { int32 H = -1, Is = -1, Sr = -1, Or = -1; };
	static int32 KemikBul(const FRig& G, const FString& N) { return G.M.Get()->GetBoneIndex(FName(*N)); }
	static FElKemik ElKemik(const FRig& G, int32 i) { const TCHAR* E = i ? TEXT("_r") : TEXT("_l"); return { G.El[i], KemikBul(G, FString(TEXT("index_01")) + E), KemikBul(G, FString(TEXT("pinky_01")) + E), KemikBul(G, FString(TEXT("middle_01")) + E) }; }
	static FVector AvucYon(const FRig& G, const FElKemik& E, int32 i) { const FVector O = G.C[E.H].GetLocation(); return (FVector::CrossProduct(G.C[E.Is].GetLocation() - O, G.C[E.Sr].GetLocation() - O) * (i ? -1. : 1.)).GetSafeNormal(); }
	/** Bilegi yerine goturur, eli verilen yone cevirir; burulmayi on kola dagitir. */
	static void ElKoy(FRig& G, int32 i, const FVector& Bilek, const FQuat& Donus, const FVector& Dirsek_)
	{
		IkiKemik(G, G.Kol[i], OnKol(G, i), G.El[i], Bilek, Dirsek_); const FQuat Dq = (Donus * G.C[G.El[i]].GetRotation().Inverse()).GetNormalized(); const int32 On = OnKol(G, i); const FVector Ek = (G.C[G.El[i]].GetLocation() - G.C[On].GetLocation()).GetSafeNormal();
		FQuat Sw, Tw; Dq.ToSwingTwist(Ek, Sw, Tw); const float Bu = FMath::UnwindRadians(Tw.GetTwistAngle(Ek)); const TCHAR* E = i ? TEXT("_r") : TEXT("_l");
		Cevir(G, KemikBul(G, FString(TEXT("lowerarm_twist_01")) + E), FQuat(Ek, Bu * .65f)); Cevir(G, KemikBul(G, FString(TEXT("lowerarm_twist_02")) + E), FQuat(Ek, Bu * .3f)); Cevir(G, G.El[i], Dq);
	}
	static FQuat ElDonus(const FRig& G, const FElKemik& E, int32 i, const FVector& Parmak, const FVector& Avuc)
	{
		const FVector Ek = (G.C[E.Or].GetLocation() - G.C[E.H].GetLocation()).GetSafeNormal(); return FRotationMatrix::MakeFromXZ(Parmak, Avuc).ToQuat() * FRotationMatrix::MakeFromXZ(Ek, AvucYon(G, E, i)).ToQuat().Inverse() * G.C[E.H].GetRotation();
	}
	/** Parmaklari kivirir; Dokun verilirse her bogum degdigi yerde durur. */
	static void Parmaklar(FRig& G, const FElKemik& E, int32 i, float Dr, TFunctionRef<bool(const FVector&)> Dokun, float W, bool bIsaretDe = true)
	{
		const FVector N = AvucYon(G, E, i), Km = FVector::CrossProduct((G.C[E.Or].GetLocation() - G.C[E.H].GetLocation()).GetSafeNormal(), N).GetSafeNormal(); const TCHAR* Ek = i ? TEXT("_r") : TEXT("_l");
		for (const TCHAR* Pr : { TEXT("index"), TEXT("middle"), TEXT("ring"), TEXT("pinky") })
		{
			if (!bIsaretDe && FCString::Strcmp(Pr, TEXT("index")) == 0) { continue; }
			int32 B[3]; for (int32 k = 0; k < 3; ++k) { B[k] = KemikBul(G, FString::Printf(TEXT("%s_0%d%s"), Pr, k + 1, Ek)); } if (B[0] < 0 || B[1] < 0 || B[2] < 0) { continue; }
			for (int32 k = 0; k < 3; ++k)
			{
				const int32 Ad = 8; for (int32 n = 0; n < Ad; ++n)
				{
					const FVector P = G.C[B[k]].GetLocation(), Uc = k < 2 ? G.C[B[k + 1]].GetLocation() : P + (P - G.C[B[1]].GetLocation()) * .9; if (Dokun(Uc) || Dokun((P + Uc) * .5)) { break; } Cevir(G, B[k], FQuat(Km, FMath::DegreesToRadians(Dr * W / Ad)));
				}
			}
		}
	}
	static void Temas(FRig& G, int32 i, int32 Tur, float W, const TArray<FTransform>& Rc, float K, const FTransform* Beb, const FTransform* Ct, float Geri, const FVector& Dir)
	{
		if (Tur == 0 || W < .01f || !G.M.IsValid()) { return; } const FElKemik E = ElKemik(G, i); if (E.H < 0 || E.Is < 0 || E.Sr < 0 || E.Or < 0) { return; }
		const float Yn = i ? 1.f : -1.f; const FVector H0 = G.C[E.H].GetLocation(); const double Ub = (G.C[E.Or].GetLocation() - H0).Size(), Kl = 1.3 * K; const FQuat Q0 = G.C[E.H].GetRotation(); auto Hic = [](const FVector&) { return false; };
		auto Git = [&](const FVector& Bl, const FQuat& Q) { ElKoy(G, i, FMath::Lerp(H0, Bl, (double)W), FQuat::Slerp(Q0, Q, W), Dir); };
		if (Tur == 1 && Beb)
		{
			const FVector Hd = Beb->GetLocation() + (i ? FVector::ZeroVector : U * 4 * K); Kavra(G, i, Hd, W, 0); if (!D->BebB.Num()) { Kavra(G, i, Hd, W, 17); return; }
			const FQuat Q = G.C[E.H].GetRotation(); const FVector N = AvucYon(G, E, i), C = FMath::Lerp(G.C[E.H].GetLocation(), G.C[E.Or].GetLocation(), .75); const double t = Isin(D->BebB, *Beb, C - N * 14 * K, N, 2.4 * K) - 14 * K;
			if (t < 30) { ElKoy(G, i, G.C[E.H].GetLocation() + N * FMath::Clamp(t - Kl, -10. * K, 10. * K) * W, Q, Dir); }
			Parmaklar(G, E, i, 34, [&](const FVector& P) { return Yakin(D->BebB, *Beb, P, 1.1 * K); }, W); return;
		}
		if (Tur == 2 || Tur == 3)
		{
			const FQuat Hq = G.C[G.Kafa].GetRotation() * Rc[G.Kafa].GetRotation().Inverse(); const FTransform X(Hq, G.C[G.Kafa].GetLocation()); const FVector Rk = Rc[G.Kafa].GetLocation(); auto Yr = [&](double One_, double Yan, double Z) { return X.TransformPosition(F * One_ + R * Yan + U * (Z - Rk.Z) - F * (Rk | F)); };
			FVector N, Fd, C; if (Tur == 2) { N = Hq.RotateVector(-F * .93 - R * (Yn * .36)); Fd = Hq.RotateVector(U * .93 - R * (Yn * .3) - F * .12); C = Yr(16, Yn * 5.2, 163.5); } else { N = Hq.RotateVector(-R * Yn); Fd = Hq.RotateVector(U * .86 - F * .5); C = Yr(3.5, Yn * 8, 166); }
			N = N.GetSafeNormal(); Fd = (Fd - N * (Fd | N)).GetSafeNormal(); const double t = D->YuzB.Num() ? Isin(D->YuzB, X, C - N * 16, N, 2.2) - 16 : 0; if (t < 20) { C += N * t; } C -= N * Kl;
			Git(C - Fd * Ub * .75, ElDonus(G, E, i, Fd, N)); Parmaklar(G, E, i, Tur == 2 ? 24 : 20, [&](const FVector& P) { return Yakin(D->YuzB, X, P, 1.15); }, W); return;
		}
		if (Tur == 9) { Git(H0, ElDonus(G, E, i, (U * 1. + R * (Yn * .15)).GetSafeNormal(), F)); Parmaklar(G, E, i, 6, Hic, W); return; }
		if (Tur == 7 || Tur == 8)
		{
			const bool bC = Tur == 8; const FVector Yo = (F * .9 - R * (Yn * .35)).GetSafeNormal(), Fd = bC ? (Yo - U * .75).GetSafeNormal() : Yo, N = (-U - Fd * (-U | Fd)).GetSafeNormal(); FVector Bl = H0; Bl.Z = bC ? 12.5 * K : 2.6 * K; Git(Bl, ElDonus(G, E, i, Fd, N)); Parmaklar(G, E, i, bC ? 30 : 5, bC ? TFunctionRef<bool(const FVector&)>([](const FVector& P) { return P.Z < .9; }) : TFunctionRef<bool(const FVector&)>(Hic), W); return;
		}
		// onundeki gercek yuzey
		const FVector Om = G.C[G.Kol[i]].GetLocation(); FVector S = H0; S.Y = FMath::Min(Om.Y, H0.Y - 5); FVector Yz = H0, Nr = -F; bool bV = false;
		if (Ct && D->W.IsValid())
		{
			FCollisionQueryParams Q(SCENE_QUERY_STAT(KasetTemas), true, D->Sahip.Get()); if (const APawn* P = UGameplayStatics::GetPlayerPawn(D->W.Get(), 0)) { Q.AddIgnoredActor(P); } FHitResult V;
			if (D->W->LineTraceSingleByChannel(V, Ct->TransformPosition(S), Ct->TransformPosition(S + F * 95 * K), ECC_Visibility, Q)) { Yz = Ct->InverseTransformPosition(V.ImpactPoint); Nr = Ct->InverseTransformVectorNoScale(V.ImpactNormal).GetSafeNormal(); bV = (Yz - Om).Size() < 74 * K && (Nr | F) < -.35; }
		}
		if (Tur == 6 || !bV)
		{
			FVector Fd = (H0 - Om).GetSafeNormal(); Fd = (Fd + F * .5 + U * .08).GetSafeNormal(); const FVector N0 = (-U * .75 - R * (Yn * .65)).GetSafeNormal(), N = (N0 - Fd * (N0 | Fd)).GetSafeNormal(); FVector Bl = H0;
			if (bV) { const double Uz = 16.5 * K * FMath::Max(.3, Fd | F), On = Yz.Y - Uz; if (On < H0.Y + 14 * K) { Bl.Y = On; } } Git(Bl, ElDonus(G, E, i, Fd, N)); Parmaklar(G, E, i, 11, Hic, W); if (i == 1 || Tur != 1) { D->TemasYazi += FString::Printf(TEXT(" el%d uzan yuzey=%d"), i, bV); } return;
		}
		const bool bYum = Tur == 4; const FVector N = -Nr, Fd0 = U * .95 - R * (Yn * .22), Fd = (Fd0 - N * (Fd0 | N)).GetSafeNormal(); FVector P = Yz - N * (bYum ? 3.6 * K : Kl); P += (Nr * 1. + U * .5) * Geri * K;
		Git(P - Fd * Ub * .75, ElDonus(G, E, i, Fd, N)); Parmaklar(G, E, i, bYum ? 78 : 3, Hic, W);
		if (bYum) { const TCHAR* Ek = i ? TEXT("_r") : TEXT("_l"); const FVector Eks = (G.C[E.Or].GetLocation() - G.C[E.H].GetLocation()).GetSafeNormal(); Cevir(G, KemikBul(G, FString(TEXT("thumb_02")) + Ek), FQuat(Eks, FMath::DegreesToRadians(-Yn * 35 * W))); }
		D->TemasYazi += FString::Printf(TEXT(" el%d duvar artik=%.1f"), i, (G.C[E.H].GetLocation() - (P - Fd * Ub * .75)).Size() / K);
	}
	/** Duzensiz bakinma: her aralikta yeni bir yone hizla doner ve bekler; bazen huysuzca iki yana sallar. -1..1 */
	static float Bakinma(float T, float Tohum, float Aralik)
	{
		auto H = [Tohum](int32 k) { const float X = FMath::Sin(k * 12.9898f + Tohum * 78.233f) * 43758.547f; return X - FMath::FloorToFloat(X); };
		auto Hd = [&H](int32 k) { const float X = H(k); return X < .3f ? 0.f : (X - .65f) / .35f; };
		const float U0 = T / Aralik + Tohum; const int32 k = FMath::FloorToInt(U0); const float Gc = (U0 - k) * Aralik;
		float V = FMath::Lerp(Hd(k - 1), Hd(k), FMath::SmoothStep(0.f, .42f, Gc));
		if (H(k + 500) > .68f) { const float Z = FMath::Clamp((Gc - .5f) / 1.3f, 0.f, 1.f); V += .55f * FMath::Sin(Z * PI) * FMath::Sin(Z * 6 * PI); }
		return FMath::Clamp(V, -1.2f, 1.2f);
	}
	static float Puruz(float T, float S) { return FMath::PerlinNoise1D(T + S * 17.3f); }

	/** Durusu iskelete uygular; Beb: kundagin bilesen uzayindaki yeri. A ve B duruslari arasinda S oraniyla gecer. */
	static void Uygula(FRig& G, const FPoz& PA, const FPoz& PB, float S, float T, float Olcek, float Hiz, float Yol, FTransform* Beb, const FTransform* Ct = nullptr)
	{
		UPoseableMeshComponent* M = G.M.Get(); if (!M) { return; }
		const float K = 1.f / Olcek; float V[AlanSayisi]; const float Boy = G.PelvisZ / K;
		for (int32 i = 0; i < AlanSayisi; ++i) { const float X = i == KZ && PA.A[i] < 0 ? Boy : PA.A[i], Y = i == KZ && PB.A[i] < 0 ? Boy : PB.A[i]; V[i] = FMath::Lerp(X, Y, S); }
		TArray<FTransform> Rc; G.L = G.Ref; Hesapla(G); Rc = G.C;
		const float Nefes = FMath::Sin(T * 2.1f), Ti = V[Titre], Hk = V[Hickir] * FMath::Pow(FMath::Max(0.f, FMath::Sin(T * 5.2f + 1.4f * FMath::Sin(T * .9f))), 3.f);
		const float Sl = FMath::Lerp(PA.A[Sallan] * FMath::Sin(2 * PI * PA.A[SallanHz] * T), PB.A[Sallan] * FMath::Sin(2 * PI * PB.A[SallanHz] * T), S), Yr = FMath::Clamp(Hiz / 55.f, 0.f, 1.f), Adim = FMath::Lerp(58.f, 120.f, FMath::Clamp((Hiz - 80) / 160.f, 0.f, 1.f)), Fz = Yol / Adim * PI;
		// govde
		G.L[G.Pelvis].SetLocation(G.Ata[G.Pelvis] >= 0 ? G.C[G.Ata[G.Pelvis]].InverseTransformPosition((F * (V[KX] + Sl * .25f) + R * V[KY] + U * (V[KZ] + Yr * 2.f * FMath::Cos(2 * Fz) - Yr * 2.5f)) * K) : (F * V[KX] + R * V[KY] + U * V[KZ]) * K); Hesapla(G);
		Cevir(G, G.Pelvis, Don(V[KDon] + Yr * 6 * FMath::Sin(Fz)) * Saga(V[KYan]) * One(V[KEgim] + Sl * .5f + Yr * FMath::Clamp(Hiz / 22.f, 0.f, 13.f)));
		for (int32 i = 0; i < 5; ++i) { Cevir(G, G.Bel[i], Don(V[BelDon] / 5 - Yr * 1.6f * FMath::Sin(Fz)) * Saga((V[BelYan] + Ti * .3f * Puruz(T * 1.5f, i)) / 5) * One((V[Bel] + Nefes * 1.2f + Hk * 2.5f + Sl * .5f) / 5)); }
		auto Serbest = [](const FPoz& P) { return P.LU == 2 || P.RU == 2 || P.A[BSalla] > 0 ? 0.f : FMath::Clamp(P.A[Titre] / .25f, 0.f, 1.f); };   // DONUK (titre 0) kimildamaz
		const float Sb = Beb ? FMath::Lerp(Serbest(PA), Serbest(PB), S) : 0.f, Tm = 1.7f;
		const float Bd = 32 * Sb * Bakinma(T, Tm, 2.6f) + V[BasDon] + FMath::Lerp(PA.A[BSalla] * FMath::Sin(2 * PI * PA.A[BSallaHz] * T), PB.A[BSalla] * FMath::Sin(2 * PI * PB.A[BSallaHz] * T), S) + 2.5f * Puruz(T * .7f, 3) + Ti * .8f * Puruz(T * 3, 5);
		for (const int32 B : { G.Boyun, G.Kafa }) { Cevir(G, B, Don(Bd / 2) * Saga(V[BasYan] / 2) * One((V[Bas] + Hk * 6 + 2 * Puruz(T * .6f, 9)) / 2)); }
		if (Beb && Ct && D->Gos.W > .01f)
		{
			const FVector P = Ct->InverseTransformPosition(D->Gos.P); const float Pay[2] = { .45f, 1.f }; const int32 Kb[2] = { G.Boyun, G.Kafa };
			for (int32 i = 0; i < 2; ++i)
			{
				const FVector On = (G.C[G.Kafa].GetRotation() * Rc[G.Kafa].GetRotation().Inverse()).RotateVector(F), Hd = (P - G.C[G.Kafa].GetLocation() - U * 4).GetSafeNormal(); const FQuat Q = FQuat::FindBetweenVectors(On, Hd); const float Ac = FMath::RadiansToDegrees(Q.GetAngle());
				Cevir(G, Kb[i], FQuat::Slerp(FQuat::Identity, Q, D->Gos.W * Pay[i] * FMath::Min(1.f, 70.f / FMath::Max(1.f, Ac))));
			}
		}
		// bacaklar
		for (int32 i = 0; i < 2; ++i)
		{
			const int32 I = i ? FRX : FLX; const float Yn = i ? 1.f : -1.f, Fa = Fz + (i ? PI : 0); FVector P(V[I], V[I + 1], V[I + 2]);
			if (Yr > 0) { P.X = FMath::Lerp(P.X, FMath::Sin(Fa) * Adim * .42f, Yr); P.Y = FMath::Lerp(P.Y, Yn * 8.f, Yr); P.Z = FMath::Lerp(P.Z, FMath::Max(0.f, FMath::Cos(Fa)) * (7 + Hiz * .06f), Yr); }
			const float Bilek = Rc[G.Ayak[i]].GetLocation().Z; const FVector H = (F * P.X + R * P.Y + U * P.Z) * K + U * Bilek + F * (Rc[G.Ayak[i]].GetLocation() | F);
			const FVector Kt = F + U * V[DizYuk] + R * (Yn * (.12f + V[Diz]));
			IkiKemik(G, G.But[i], G.Baldir[i], G.Ayak[i], H, Kt);
			const FQuat Ay = One(Yr * 22 * -FMath::Sin(Fa)) * Don(Yn * V[Diz] * 20); Cevir(G, G.Ayak[i], Ay * Rc[G.Ayak[i]].GetRotation() * G.C[G.Ayak[i]].GetRotation().Inverse());
		}
		// kollar
		const FQuat Gog = G.C[G.Bel[4] >= 0 ? G.Bel[4] : G.Bel[2]].GetRotation() * Rc[G.Bel[4] >= 0 ? G.Bel[4] : G.Bel[2]].GetRotation().Inverse();
		for (int32 i = 0; i < 2; ++i)
		{
			const int32 I = i ? RX : LX; const float Yn = i ? 1.f : -1.f; auto Nokta = [&](const FPoz& P) { return UzayNokta(G, i ? P.RU : P.LU, FVector(P.A[I], P.A[I + 1], P.A[I + 2]), Rc, K); };
			FVector H = FMath::Lerp(Nokta(PA), Nokta(PB), (double)S);
			if (V[Vur] > .01f) { const float Fa = T * (PB.A[Vur] > .01f ? PB : PA).A[VurHz] + (i ? 0.f : .5f), Fr = FMath::Frac(Fa); const float G2 = Fr < .72f ? FMath::Sin(Fr / .72f * PI * .5f) : FMath::Max(0.f, 1 - (Fr - .72f) / .1f); if (i == 1 || V[Vur] > 20.f) { const float Bu = FMath::Fmod(V[Vur], 20.f); H += (-F * Bu + U * Bu * .7f) * G2 * K; } }
			if (V[Vur] < .01f && Yr > .05f && V[BebYat] < -5) { H += F * FMath::Sin(Fz + (i ? 0 : PI)) * 18 * Yr * K; }
			IkiKemik(G, G.Kol[i], OnKol(G, i), G.El[i], H, Gog.RotateVector(-U * .9f + R * (Yn * (.45f + V[Dirsek])) - F * .25f));
		}
		if (Beb)
		{
			auto Yer = [&](const FPoz& P) { return UzayNokta(G, P.BU ? 1 : 0, FVector(P.A[BX], P.A[BY], P.A[BZ]), Rc, K); };
			auto Dn = [&](const FPoz& P) { return P.BU == 0 && P.A[BebYat] < -100 ? Don(P.A[BebYat] + 200) : P.BU == 2 ? Gog * Don(180) * One(P.A[BebYat]) : P.BU == 0 ? Don(P.A[BebYat]) * One(90) : Gog * Saga(P.A[BebYat]); };   // 0: dik, -80: basi sol kolda yatik; yerde: sirtustu; yerde -200+aci: oturur
			*Beb = FTransform(FQuat::Slerp(Dn(PA), Dn(PB), S), FMath::Lerp(Yer(PA), Yer(PB), (double)S), FVector(K));
			// eller bebegin yakinindaysa avuc ona doner, parmaklar kavrar
			auto Tutar = [](const FPoz& P, int32 i) { const int32 I = i ? RX : LX, Us = i ? P.RU : P.LU; return Us == (P.BU ? 1 : 0) && FVector(P.A[I] - P.A[BX], P.A[I + 1] - P.A[BY], P.A[I + 2] - P.A[BZ]).Size() < 26 ? 1.f : 0.f; };
			D->TemasYazi.Reset();
			for (int32 i = 0; i < 2; ++i)
			{
				auto Tr = [&](const FPoz& P) { return P.Tm[i] ? P.Tm[i] : Tutar(P, i) > 0 ? 1 : 0; }; const int32 Ta = Tr(PA), Tb = Tr(PB), Tu = S < .5f ? Ta : Tb; const float W = Ta == Tb ? 1.f : FMath::SmoothStep(0.f, 1.f, FMath::Abs(2 * S - 1));
				float Gr = 0; if (V[Vur] > .01f && (i == 1 || V[Vur] > 20.f)) { const float Fr = FMath::Frac(T * (PB.A[Vur] > .01f ? PB : PA).A[VurHz] + (i ? 0.f : .5f)); Gr = FMath::Fmod(V[Vur], 20.f) * (Fr < .72f ? FMath::Sin(Fr / .72f * PI * .5f) : FMath::Max(0.f, 1 - (Fr - .72f) / .1f)); }
				Temas(G, i, Tu, W, Rc, K, Beb, Ct, Gr, Gog.RotateVector(-U * .9f + R * ((i ? 1.f : -1.f) * (.45f + V[Dirsek])) - F * .25f));
			}
		}
		if (Beb && Ct && D->Gos.W > .01f && D->Gos.Kim == 2)
		{
			const FElKemik E = ElKemik(G, 1); const FVector P = Ct->InverseTransformPosition(D->Gos.P), S0 = G.C[G.Kol[1]].GetLocation(), Yo = (P - S0).GetSafeNormal(), N0 = -U * .6 + R * -.8, N = (N0 - Yo * (N0 | Yo)).GetSafeNormal(); const double Uz = (P - S0).Size();
			if (E.H >= 0 && E.Or >= 0 && E.Is >= 0 && E.Sr >= 0)
			{
				const FVector H = G.C[E.H].GetLocation(), Bl = S0 + Yo * FMath::Clamp(Uz - 21 * K, 24. * K, 53. * K); const FQuat Q0 = G.C[E.H].GetRotation(); const float W = D->Gos.W;
				ElKoy(G, 1, FMath::Lerp(H, Bl, (double)W), FQuat::Slerp(Q0, ElDonus(G, E, 1, Yo, N), W), -U + R * .5 - F * .2); Parmaklar(G, E, 1, 58, [](const FVector&) { return false; }, W, false);
			}
		}
		if (M->BoneSpaceTransforms.Num() == G.L.Num()) { M->BoneSpaceTransforms = G.L; M->MarkRefreshTransformDirty(); M->RefreshBoneTransforms(); }
	}

	static float KareSaat(const FKaset& K, float T, FAnahtar& Out, FPoz& A, FPoz& B, float& S, float& Yol)
	{
		int32 i = 0; while (i + 1 < K.Anahtar.Num() && K.Anahtar[i + 1].T <= T) { ++i; }
		const FAnahtar& N = K.Anahtar[i]; const FAnahtar& O = K.Anahtar[FMath::Max(0, i - 1)]; const float X = i == 0 ? 1.f : FMath::Clamp((T - N.T) / N.D, 0.f, 1.f), Uz = N.Yol - O.Yol;
		const float Y = Uz > 40 ? X : FMath::SmoothStep(0.f, 1.f, X); Out.Yer = FMath::Lerp(O.Yer, N.Yer, (double)Y); Out.Yon = FMath::Lerp(O.Yon, N.Yon, FMath::SmoothStep(0.f, 1.f, FMath::Clamp((T - N.T) / FMath::Min(N.D, .9f), 0.f, 1.f) * (i ? 1.f : 0.f) + (i ? 0.f : 1.f)));
		Yol = O.Yol + Uz * Y; A = O.P; B = N.P; S = i == 0 ? 1.f : FMath::SmoothStep(0.f, 1.f, FMath::Clamp((T - N.T) / FMath::Min(N.D, 1.1f), 0.f, 1.f));
		return i > 0 && X < 1 && Uz > 12 ? Uz / N.D * FMath::Clamp(FMath::Min((T - N.T) / .25f, (N.D - (T - N.T)) / .25f), 0.f, 1.f) : 0.f;
	}

	/** bu=3: bebegin yeri oda olcusunde ve yonu (by) dunyaya gore verilir; kiz donse de bebek yerinde kalir, iki bu=3 arasinda yurur. Adim: yurunen yol (cm). */
	static void BebekYer(const FKaset& K, float T, const FAnahtar& N, FPoz& A, FPoz& B, float& Adim)
	{
		Adim = 0; int32 i = 0; while (i + 1 < K.Anahtar.Num() && K.Anahtar[i + 1].T <= T) { ++i; }
		if (A.BU == 3 && B.BU == 3)
		{
			const float q = FMath::Clamp((T - K.Anahtar[i].T) / K.Anahtar[i].D, 0.f, 1.f), e = FMath::SmoothStep(0.f, 1.f, q), Uz = FVector2D(B.A[BX] - A.A[BX], B.A[BY] - A.A[BY]).Size(), Yo = A.A[BebYat] + FMath::FindDeltaAngleDegrees(A.A[BebYat], B.A[BebYat]) * FMath::Clamp(e * 2.5f, 0.f, 1.f);
			if (Uz > 6 && q > 0 && q < 1) { Adim = Uz * e; }
			for (const int32 X : { BX, BY, BZ }) { const float V = FMath::Lerp(A.A[X], B.A[X], e); A.A[X] = B.A[X] = V; } A.A[BebYat] = B.A[BebYat] = Yo;
		}
		for (FPoz* P : { &A, &B })
		{
			if (P->BU != 3) { continue; }
			const FVector L = FRotator(0, N.Yon - 90, 0).Quaternion().UnrotateVector(FVector(P->A[BX] - N.Yer.X, P->A[BY] - N.Yer.Y, P->A[BZ])); P->A[BX] = L | F; P->A[BY] = L | R; P->A[BZ] = L.Z;
			float Y = FMath::UnwindDegrees(P->A[BebYat] - N.Yon); if (Y > 95) { Y -= 360; } P->A[BebYat] = Y - 200; P->BU = 0;
		}
	}

	static UMaterialInstanceDynamic* Renkli(const FLinearColor& C)
	{
		UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Kaset/M_KasetRenk.M_KasetRenk")); UMaterialInstanceDynamic* X = M ? UMaterialInstanceDynamic::Create(M, D->Sahip.Get()) : nullptr;
		if (X) { X->SetVectorParameterValue(TEXT("Renk"), C); } return X;
	}
	template<class T> static T* Bilesen(AActor* A) { T* X = NewObject<T>(A); X->SetupAttachment(A->GetRootComponent()); X->SetMobility(EComponentMobility::Movable); X->RegisterComponent(); A->AddInstanceComponent(X); return X; }
	static void Kayitlik(UPrimitiveComponent* P) { P->SetCollisionEnabled(ECollisionEnabled::NoCollision); P->SetVisibleInSceneCaptureOnly(true); P->SetCanEverAffectNavigation(false); P->SetVisibility(false); }

	static bool SahneKur()
	{
		UWorld* W = D->W.Get(); if (D->Sahip.IsValid()) { return true; }
		UClass* KS = LoadClass<ACharacter>(nullptr, TEXT("/Game/blueprint/kızyurume.kızyurume_C")); const ACharacter* KC = KS ? KS->GetDefaultObject<ACharacter>() : nullptr;
		USkeletalMesh* Ms = KC ? KC->GetMesh()->GetSkeletalMeshAsset() : nullptr; if (!Ms) { UE_LOG(LogTemp, Warning, TEXT("Kaset: kizin modeli bulunamadi")); return false; }
		AActor* A = W->SpawnActor<AActor>(); USceneComponent* Kok = NewObject<USceneComponent>(A); A->SetRootComponent(Kok); Kok->SetMobility(EComponentMobility::Movable); Kok->RegisterComponent(); D->Sahip = A;
		for (int32 n = 0; n < 2; ++n)
		{
			UPoseableMeshComponent* P = Bilesen<UPoseableMeshComponent>(A); P->SetSkinnedAssetAndUpdate(Ms); P->SetForcedLOD(1); P->bUseAttachParentBound = false; P->SetBoundsScale(3); Kayitlik(P);
			UMaterialInterface* Kara = n ? Renkli(FLinearColor(.002f, .002f, .003f)) : nullptr;
			for (int32 i = 0; i < KC->GetMesh()->GetNumMaterials(); ++i) { P->SetMaterial(i, n ? Kara : Ms->GetMaterials().IsValidIndex(i) ? Ms->GetMaterials()[i].MaterialInterface.Get() : KC->GetMesh()->GetMaterial(i)); }   // Blueprint'te kafada eski modelin dokusu kalmis; modelin kendi malzemesi kullanilir
			if (!RigKur(n ? D->Golge : D->Kiz, P, Ms)) { UE_LOG(LogTemp, Warning, TEXT("Kaset: iskelet eksik")); return false; }
			if (!n) { P->BoneSpaceTransforms = D->Kiz.Ref; P->MarkRefreshTransformDirty(); P->RefreshBoneTransforms(); BulutAl(P, D->YuzB, .8, 0, [](const FVector& X) { return X.Z > 154 && X.Z < 184 && FMath::Abs(X.X) < 11; }); const FVector Kf = D->Kiz.C[D->Kiz.Kafa].GetLocation(); FBox Kt(D->YuzB); for (FVector& X : D->YuzB) { X -= Kf; } UE_LOG(LogTemp, Log, TEXT("Kaset: yuz yuzeyi %d nokta %s"), D->YuzB.Num(), *Kt.ToString()); }
			UE_LOG(LogTemp, Log, TEXT("Kaset: iskelet %d kemik, dizi %d, kalca %.0f, kafa %.0f"), Ms->GetRefSkeleton().GetNum(), P->BoneSpaceTransforms.Num(), D->Kiz.PelvisZ, D->Kiz.C[D->Kiz.Kafa].GetLocation().Z);
		}
		if (USkeletalMesh* AM = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Oyuncu/Beyefendi/SK_Beyefendi.SK_Beyefendi")))
		{
			UPoseableMeshComponent* P = Bilesen<UPoseableMeshComponent>(A); P->SetSkinnedAssetAndUpdate(AM); for (int32 i = 0; i < FMath::Max(1, P->GetNumMaterials()); ++i) { P->SetMaterial(i, Renkli(FLinearColor(.018f, .02f, .028f))); } P->SetBoundsScale(3); Kayitlik(P); const bool bOk = RigKur(D->Adam, P, AM);
			UE_LOG(LogTemp, Log, TEXT("Kaset: adam %d, kalca %.1f, kafa %.1f"), bOk, D->Adam.PelvisZ, D->Adam.Kafa >= 0 ? D->Adam.C[D->Adam.Kafa].GetLocation().Z : -1.); if (!bOk) { D->Adam.M.Reset(); }
		}
		// kucaktaki bebek: Mahzen'de feneri kapan bebegin ayni modeli
		if (USkeletalMesh* BM = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/BebekAnim/Cursed/SKM_CursedDoll.SKM_CursedDoll")))
		{
			UPoseableMeshComponent* P = Bilesen<UPoseableMeshComponent>(A); P->SetSkinnedAssetAndUpdate(BM); P->SetBoundsScale(3); Kayitlik(P); const bool bOk = RigKur(D->Bebek, P, BM);
			UE_LOG(LogTemp, Log, TEXT("Kaset: bebek %d, kalca %.1f, kafa kemigi %d"), bOk, D->Bebek.PelvisZ, D->Bebek.Kafa);
		}
		for (int32 i = 0; i < 3; ++i) { UPointLightComponent* L = Bilesen<UPointLightComponent>(A); L->bUseInverseSquaredFalloff = false; L->LightFalloffExponent = 2.2f; L->SetAttenuationRadius(900); L->SetSourceRadius(6); L->SetCastShadows(i == 0); L->SetVisibility(false); D->Lamba[i] = L; }
		USceneCaptureComponent2D* Y = Bilesen<USceneCaptureComponent2D>(A); D->Goz = Y;
		Y->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR; Y->bCaptureEveryFrame = false; Y->bCaptureOnMovement = false; Y->bAlwaysPersistRenderingState = true; Y->MaxViewDistanceOverride = 3500;
		Y->ShowFlags.SetAntiAliasing(true); Y->ShowFlags.SetTemporalAA(false); Y->ShowFlags.SetMotionBlur(false); Y->ShowFlags.SetBloom(false); Y->ShowFlags.SetScreenSpaceReflections(false); Y->ShowFlags.SetAmbientOcclusion(true);
		Y->ShowFlags.SetGlobalIllumination(false); Y->ShowFlags.SetLensFlares(false); Y->ShowFlags.SetVolumetricFog(false); Y->ShowFlags.SetDepthOfField(false);
		FPostProcessSettings& PP = Y->PostProcessSettings; PP.bOverride_DynamicGlobalIlluminationMethod = true; PP.DynamicGlobalIlluminationMethod = EDynamicGlobalIlluminationMethod::None; PP.bOverride_ReflectionMethod = true; PP.ReflectionMethod = EReflectionMethod::None;
		PP.bOverride_BloomIntensity = true; PP.BloomIntensity = 0; PP.bOverride_MotionBlurAmount = true; PP.MotionBlurAmount = 0; PP.bOverride_VignetteIntensity = true; PP.VignetteIntensity = .5f; PP.bOverride_AutoExposureMethod = true; PP.AutoExposureMethod = EAutoExposureMethod::AEM_Manual;
		PP.bOverride_ColorSaturation = true; PP.ColorSaturation = FVector4(.22, .22, .22, 1); PP.bOverride_ColorContrast = true; PP.ColorContrast = FVector4(1.08, 1.08, 1.08, 1);
		USpotLightComponent* I = Bilesen<USpotLightComponent>(A); I->SetCastShadows(false); I->bUseInverseSquaredFalloff = false; I->LightFalloffExponent = 1.4f; I->SetAttenuationRadius(1500); I->SetOuterConeAngle(70); I->SetInnerConeAngle(8); I->SetLightColor(FLinearColor(.8f, .88f, 1)); I->SetVisibility(false); D->Ir = I;
		return true;
	}

	static int32 KritikNo(const FKaset& K, int32 n) { if (!K.Ipucu.Kim) { return -1; } for (int32 i = 0; i < 4; ++i) { if (D->Es[i].Oda == K.Oda) { return i; } } return !D->bHepsi ? -1 : K.Oda == TEXT("Nezarethane") ? 3 : n % 4; }
	static FTransform KritikDurus(int32 i, const FVector& Yer, float Yon);
	static float KritikYon(int32 i, const FKaset& K) { return i == 2 ? float((K.Kam - K.Ipucu.Yer).Rotation().Yaw) + 15 : K.Ipucu.Yon; }   // fotografin onu kayda donuk
	static AActor* KritikGovde(int32 i);
	static void GosKur(const FKaset& K, int32 n, float T)
	{
		D->Gos = FGosterim(); if (KritikNo(K, n) < 0) { return; } D->Gos.Kim = K.Ipucu.Kim; D->Gos.P = K.Zemin + K.Ipucu.Yer + FVector(0, 0, 5);
		for (const FVector2D& X : K.Ipucu.An) { D->Gos.W = FMath::Max(D->Gos.W, FMath::SmoothStep(0.f, 1.f, FMath::Clamp(float(T - X.X) / .7f, 0.f, 1.f)) * (1 - FMath::SmoothStep(0.f, 1.f, FMath::Clamp(float(T - X.Y) / .7f, 0.f, 1.f)))); }
	}
	static bool& KareVideo() { static bool b = false; return b; }
	static bool Karanlik(const FKaset& K, float T) { for (const FVector2D& X : K.Karart) { if (T >= X.X && T < X.Y) { return true; } } return false; }

	/** n numarali kasetin T anini hedefe ceker. */
	static void Cek(int32 n, float T, UTextureRenderTarget2D* Hedef)
	{
		if (!D->K.IsValidIndex(n) || !SahneKur() || !D->Goz.IsValid()) { return; }
		const FKaset& K = D->K[n]; const float Olcek = .9f; UPoseableMeshComponent* M = D->Kiz.M.Get(); if (!M) { return; }
		if (D->Kurulu != n)
		{
			D->Kurulu = n; for (auto& E : D->Esyalar) { if (E.IsValid()) { E->DestroyComponent(); } } D->Esyalar.Reset();
			for (const FEsya& E : K.Esya) { UStaticMeshComponent* S = Bilesen<UStaticMeshComponent>(D->Sahip.Get()); S->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *E.Yol)); if (E.bRenk) { S->SetMaterial(0, Renkli(E.Renk)); } Kayitlik(S); D->Esyalar.Add(S); }
		}
		FAnahtar N; FPoz A, B; float S = 0, Yol = 0; const float Hiz = KareSaat(K, T, N, A, B, S, Yol); float BebAdim = 0; BebekYer(K, T, N, A, B, BebAdim); FTransform Beb;
		const float Dv = FMath::Lerp(A.A[Devril], B.A[Devril], S); const FQuat Yn = FRotator(0, N.Yon - 90, 0).Quaternion(); const FQuat Q = Yn * Saga(Dv);
		const FTransform Ct(Q, K.Zemin + FVector(N.Yer.X, N.Yer.Y, 19.5 * FMath::Sin(FMath::DegreesToRadians(FMath::Abs(Dv)))), FVector(Olcek)); GosKur(K, n, T); Uygula(D->Kiz, A, B, S, T, Olcek, Hiz, Yol, &Beb, &Ct);
		{ const int32 Kn = KritikNo(K, n); for (int32 i = 0; i < 4; ++i) { AActor* X = D->Es[i].Kopya.Get(); if (!X && i == Kn) { X = KritikGovde(i); D->Es[i].Kopya = X; TArray<UStaticMeshComponent*> C; X->GetComponents(C); for (UStaticMeshComponent* Y : C) { Y->SetVisibleInSceneCaptureOnly(true); } } if (X) { X->SetActorHiddenInGame(i != Kn); if (i == Kn) { X->SetActorTransform(KritikDurus(i, K.Zemin + K.Ipucu.Yer, KritikYon(i, K))); } } } } M->SetWorldTransform(Ct); M->SetVisibility(true);
		if (UPoseableMeshComponent* X = D->Bebek.M.Get())
		{
			X->SetVisibility(K.bBebek); FRig& G = D->Bebek; G.L = G.Ref; Hesapla(G);
			const bool bGb = D->Gos.Kim == 3 && D->Gos.W > .001f; const float Bk0 = .135f, Is = bGb ? D->Gos.W : FMath::Lerp(A.A[Isaret], B.A[Isaret], S), Ay = FMath::Lerp(A.A[BebAyak], B.A[BebAyak], S), Fb = BebAdim / 7.f * PI, Yb = BebAdim > 0 ? 1.f : 0.f;
			const FTransform BT = FTransform(Saga(8 * Yb * FMath::Sin(Fb)), FVector(0, 0, (-134.f + 13 * Ay + 5 * Yb * FMath::Abs(FMath::Sin(Fb))) * Bk0), FVector(Bk0)) * Beb * Ct;
			if (Ay > .01f) { for (int32 i = 0; i < 2; ++i) { const float Yv = i ? 1.f : -1.f; IkiKemik(G, G.But[i], G.Baldir[i], G.Ayak[i], FMath::Lerp(G.C[G.Ayak[i]].GetLocation(), R * Yv * 20 + U * 9 + F * (8 + 16 * Yb * Yv * FMath::Sin(Fb)), (double)Ay), F + R * Yv * .3); } }
			const float Sr = FMath::Lerp(A.BU == 2 ? 1.f : 0.f, B.BU == 2 ? 1.f : 0.f, S);   // sarilma: kollar boynuna, bacaklar beline, yanak omuza
			if (Sr > .01f)
			{
				for (int32 i = 0; i < 2; ++i)
				{
					const float Yv = i ? 1.f : -1.f;
					IkiKemik(G, G.Kol[i], OnKol(G, i), G.El[i], FMath::Lerp(G.C[G.El[i]].GetLocation(), F * 48 + R * Yv * 34 + U * 132, (double)Sr), R * Yv - U * .5);
					IkiKemik(G, G.But[i], G.Baldir[i], G.Ayak[i], FMath::Lerp(G.C[G.Ayak[i]].GetLocation(), F * 42 + R * Yv * 52 + U * 42, (double)Sr), R * Yv + F * .6);
				}
				Cevir(G, G.Kafa, FQuat::Slerp(FQuat::Identity, Don(-58) * One(8), Sr * (1 - Is)));
			}
			{ const float Bs = 1 - .85f * Is; Cevir(G, G.Kafa, Don(40 * Bs * Bakinma(T, 4.3f + n * .37f, 2.1f)) * One(8 * Bs + 9 * Bs * Bakinma(T, 9.1f + n * .37f, 2.9f))); }
			if (Is > .01f)
			{
				const FPoz& H = B.A[Isaret] > .01f ? B : A; const FVector P = BT.InverseTransformPosition(bGb ? D->Gos.P : K.Zemin + FVector(H.A[IsX], H.A[IsY], H.A[IsZ])); const int32 i = P.X < 0 ? 1 : 0; const FVector S0 = G.C[G.Kol[i]].GetLocation(), Yo = (P - S0).GetSafeNormal();
				IkiKemik(G, G.Kol[i], OnKol(G, i), G.El[i], FMath::Lerp(G.C[G.El[i]].GetLocation(), S0 + Yo * (64 + 3 * FMath::Sin(T * 7)), (double)Is), -U);
				Cevir(G, G.Kafa, Don(FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(-P.X, P.Y)), -75.0, 75.0) * Is));
			}
			if (X->BoneSpaceTransforms.Num() == G.L.Num()) { X->BoneSpaceTransforms = G.L; X->MarkRefreshTransformDirty(); X->RefreshBoneTransforms(); }
			if (Sr > .99f && Is < .01f && !D->BebB.Num()) { BulutAl(X, D->BebB, 7, -1, [](const FVector&) { return true; }); const FTransform Yl(FQuat::Identity, FVector(0, 0, -134.f * Bk0), FVector(Bk0)); for (FVector& P : D->BebB) { P = Yl.TransformPosition(P); } UE_LOG(LogTemp, Log, TEXT("Kaset: bebek yuzeyi %d nokta"), D->BebB.Num()); }
			X->SetWorldTransform(BT);
		}
		for (int32 i = 0; i < K.Esya.Num(); ++i) { const FEsya& E = K.Esya[i]; if (UStaticMeshComponent* X = D->Esyalar[i].Get()) { const float a = E.T1 > E.T0 ? FMath::Clamp((T - E.T0) / (E.T1 - E.T0), 0.f, 1.f) : 0.f; X->SetVisibility(T >= E.G0 && T < E.G1); FVector P = K.Zemin + FMath::Lerp(E.A, E.B, (double)a); if (E.El && T >= E.H0 && T < E.H1) { P = Ct.TransformPosition(D->Kiz.C[D->Kiz.El[E.El == 1 ? 1 : 0]].GetLocation()) + E.O; } X->SetWorldTransform(FTransform(FQuat::Slerp(E.RA.Quaternion(), E.RB.Quaternion(), a), P, E.Olcek)); } }
		if (UPoseableMeshComponent* G = D->Golge.M.Get())
		{
			const bool bG = K.Golge.bVar && T >= K.Golge.T0 && T < K.Golge.T1; G->SetVisibility(bG);
			if (bG) { FPoz P; FMemory::Memzero(P.A, sizeof(P.A)); P.A[KZ] = -1; P.A[FLY] = -9; P.A[FRY] = 9; P.A[Bas] = 28; P.A[Bel] = 10; P.A[LX] = 6; P.A[LY] = -24; P.A[LZ] = 62; P.A[RX] = 6; P.A[RY] = 24; P.A[RZ] = 62; Uygula(D->Golge, P, P, 1, T, 1.12f, 0, 0, nullptr);
				const float a = FMath::Clamp((T - K.Golge.T0) / FMath::Max(.1f, K.Golge.T1 - K.Golge.T0), 0.f, 1.f); G->SetWorldTransform(FTransform(FRotator(0, K.Golge.Yon - 90, 0), K.Zemin + FMath::Lerp(K.Golge.Yer, K.Golge.Yer2, (double)a), FVector(1.12f))); }
		}
		if (UPoseableMeshComponent* G = D->Adam.M.Get())
		{
			const bool bG = K.Adam.bVar && T >= K.Adam.T0 && T < K.Adam.T1; G->SetVisibility(bG);
			if (bG)
			{
				FPoz P; FMemory::Memzero(P.A, sizeof(P.A)); P.A[KZ] = -1; P.A[FLY] = -11; P.A[FRY] = 11; P.A[Bas] = 12; P.A[LX] = -6; P.A[LY] = -24; P.A[LZ] = -52; P.A[RX] = 24; P.A[RY] = 12; P.A[RZ] = -30; P.LU = P.RU = 1; P.A[SallanHz] = .2f; P.A[BasDon] = 14 * FMath::Sin(T * .5f);
				const float Uz = (K.Adam.Yer2 - K.Adam.Yer).Size(), Sr = Uz > 20 ? FMath::Min(Uz / 85.f, FMath::Max(.2f, K.Adam.T1 - K.Adam.T0)) : 1.f, a = FMath::Clamp((T - K.Adam.T0) / Sr, 0.f, 1.f);
				Uygula(D->Adam, P, P, 1, T, 1, a < 1 && Uz > 20 ? Uz / Sr : 0, Uz * a, nullptr); G->SetWorldTransform(FTransform(FRotator(0, K.Adam.Yon - 90, 0), K.Zemin + FMath::Lerp(K.Adam.Yer, K.Adam.Yer2, (double)a)));
			}
		}
		const bool bKara = Karanlik(K, T); const FVector Goz = K.Zemin + K.Kam; FQuat Bq = (K.Bak - K.Kam).ToOrientationQuat(); float Fv = K.Fov;
		for (const FYakin& Z : K.Yakin) { const float w = FMath::SmoothStep(0.f, 1.f, FMath::Clamp((T - Z.T0) / 1.5f, 0.f, 1.f)) * (1 - FMath::SmoothStep(0.f, 1.f, FMath::Clamp((T - Z.T1) / 1.5f, 0.f, 1.f))); if (w > 0) { Bq = FQuat::Slerp(Bq, (Z.Yer - K.Kam).ToOrientationQuat(), w); Fv = FMath::Lerp(Fv, Z.Fov, w); } }
		FRotator Bk = Bq.Rotator(); Bk.Roll = 0;
		for (int32 i = 0; i < 3; ++i) { if (UPointLightComponent* L = D->Lamba[i].Get()) { const bool bV = K.Isik.IsValidIndex(i) && !bKara; if (bV) { const FIsik& X = K.Isik[i]; float G = X.Guc; if (X.Titre > 0) { G *= 1 - X.Titre * FMath::Clamp(.5f + 1.6f * Puruz(T * 9, 40 + i), 0.f, 1.f); } L->SetWorldLocation(K.Zemin + X.Yer); L->SetLightColor(X.Renk); L->SetIntensity(G); } L->SetVisibility(bV); } }
		USpotLightComponent* I = D->Ir.Get(); if (I) { I->SetWorldLocationAndRotation(Goz, Bk); I->SetIntensity(K.Ir * (bKara ? .3f : 1.f)); I->SetVisibility(true); }
		USceneCaptureComponent2D* Y = D->Goz.Get(); Y->FOVAngle = Fv; Y->TextureTarget = Hedef; Y->SetWorldLocationAndRotation(Goz, Bk); GorunurIsikGozu(Goz); Y->CaptureScene();
		if (I) { I->SetVisibility(false); } for (auto& L : D->Lamba) { if (L.IsValid()) { L->SetVisibility(false); } }
	}

	// ---------------------------------------------------------------- ses
	static void SesKes() { for (auto& C : D->Calan) { if (C.IsValid()) { C->Stop(); } } D->Calan.Reset(); }
	static void SesCal(const FSes& S)
	{
		UWorld* W = D->W.Get(); if (!W) { return; }
		if (S.Ad.StartsWith(TEXT("/"))) { if (USoundBase* X = LoadObject<USoundBase>(nullptr, *S.Ad)) { D->Calan.Add(UGameplayStatics::SpawnSound2D(W, X, S.Siddet, 1, 0, nullptr, false, true)); } return; }
		TArray<uint8> V; if (!FFileHelper::LoadFileToArray(V, *(FPaths::ProjectContentDir() / TEXT("Kaset") / S.Ad + TEXT(".wav"))) || V.Num() < 100) { UE_LOG(LogTemp, Warning, TEXT("Kaset: ses yok %s"), *S.Ad); return; }
		int32 i = 12; while (i + 8 < V.Num() && FMemory::Memcmp(&V[i], "data", 4) != 0) { i += 8 + *reinterpret_cast<const int32*>(&V[i + 4]); } i += 8;
		const int32 Hz = 22050, B0 = i + FMath::RoundToInt(S.Bas * Hz) * 2; int32 N = V.Num() - B0; if (S.Sure > 0) { N = FMath::Min(N, FMath::RoundToInt(S.Sure * Hz) * 2); } if (N < 4) { return; }
		int16* O = reinterpret_cast<int16*>(&V[B0]); const int32 Adt = N / 2, Yu = FMath::Min(Adt / 4, 2600), Yc = FMath::Min(Adt / 3, 15000); for (int32 k = 0; k < Yu; ++k) { O[k] = O[k] * k / Yu; } for (int32 k = 0; k < Yc; ++k) { O[Adt - 1 - k] = int16(O[Adt - 1 - k] * float(k) / Yc); }
		USoundWaveProcedural* P = NewObject<USoundWaveProcedural>(); P->SetSampleRate(Hz); P->NumChannels = 1; P->Duration = Adt / float(Hz); P->SoundGroup = SOUNDGROUP_Default; P->bLooping = false; P->QueueAudio(&V[B0], Adt * 2);
		D->Calan.Add(UGameplayStatics::SpawnSound2D(W, P, S.Siddet, 1, 0, nullptr, false, true));
	}

	/** Kayıttaki saat, sahnenin önemli anı görülünce okunur. İşaret eden kayıtlarda ilk işaretin sonu, üzücülerde yarısı. */
	static float SaatAni(const FKaset& K) { return K.Ipucu.An.Num() ? FMath::Max(6.f, float(K.Ipucu.An[0].Y)) : K.Sure * .5f; }
	static void Baslat(int32 n) { if (!D || !D->K.Num()) { return; } SesKes(); D->Sec = (n + D->K.Num()) % D->K.Num(); D->Mod = EMod::Oynat; D->T = 0; D->KareBirikim = 1; for (FSes& S : D->K[D->Sec].Ses) { S.bCaldi = false; } FSes H; H.Ad = TEXT("takil"); H.Siddet = .25f; SesCal(H); UE_LOG(LogTemp, Log, TEXT("Kaset: %d %s"), D->Sec + 1, *D->K[D->Sec].Oda); }
	static void Listeye() { if (D) { SesKes(); D->Mod = EMod::Liste; } }
	static void Kapat();

	// ---------------------------------------------------------------- ekran
	class SKasetEkran : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SKasetEkran) {} SLATE_END_ARGS()
		void Construct(const FArguments&) { SetCanTick(false); }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(100, 100); }
		virtual bool SupportsKeyboardFocus() const override { return true; }
		virtual FCursorReply OnCursorQuery(const FGeometry&, const FPointerEvent&) const override { return FCursorReply::Cursor(EMouseCursor::Default); }
		static int32 Sutun() { return D && D->K.Num() <= 4 ? 2 : D && D->K.Num() <= 8 ? 4 : 7; }
		static void Kutu(const FVector2D& B, int32 i, FVector2D& P, FVector2D& S) { const int32 Su = Sutun(); const double G = Su == 2 ? FMath::Min(B.X * .34, B.Y * .66) : B.X * .92 / Su, H = G * .5625, X0 = Su == 2 ? B.X * .5 - G : B.X * .04; S = FVector2D(G - 12, H - 7); P = FVector2D(X0 + (i % Su) * G + 6, B.Y * .145 + (i / Su) * (H + 34)); }
		int32 Altinda(const FGeometry& G, const FPointerEvent& E) const { const FVector2D X = G.AbsoluteToLocal(E.GetScreenSpacePosition()); for (int32 i = 0; D && i < D->K.Num(); ++i) { FVector2D P, S; Kutu(G.GetLocalSize(), i, P, S); if (X.X >= P.X && X.X <= P.X + S.X && X.Y >= P.Y && X.Y <= P.Y + S.Y) { return i; } } return -1; }
		virtual FReply OnMouseMove(const FGeometry& G, const FPointerEvent& E) override { if (D && D->Mod == EMod::Liste) { const int32 i = Altinda(G, E); if (i >= 0) { D->Sec = i; } } return FReply::Handled(); }
		virtual FReply OnMouseButtonDown(const FGeometry& G, const FPointerEvent& E) override
		{
			if (D && E.GetEffectingButton() == EKeys::RightMouseButton) { Listeye(); }
			else if (D && D->Mod == EMod::Liste) { const int32 i = Altinda(G, E); if (i >= 0) { Baslat(i); } }
			return FReply::Handled().SetUserFocus(AsShared());
		}
		virtual FReply OnKeyDown(const FGeometry&, const FKeyEvent& E) override
		{
			const FKey K = E.GetKey(); if (!D) { return FReply::Unhandled(); }
			if (K == EKeys::End || (K == EKeys::F && D && D->Mod == EMod::Liste && !E.IsRepeat())) { Kapat(); return FReply::Handled(); }
			if (D->Mod == EMod::Liste)
			{
				const int32 N = D->K.Num(); int32 Y = K == EKeys::Right ? 1 : K == EKeys::Left ? -1 : K == EKeys::Down ? Sutun() : K == EKeys::Up ? -Sutun() : 0;
				if (Y) { D->Sec = FMath::Clamp(D->Sec + Y, 0, N - 1); return FReply::Handled(); } if (K == EKeys::Enter || K == EKeys::SpaceBar) { Baslat(D->Sec); return FReply::Handled(); }
			}
			else if (K == EKeys::SpaceBar || K == EKeys::Right) { Baslat(D->Sec + 1); return FReply::Handled(); }
			else if (K == EKeys::Left) { Baslat(D->Sec - 1); return FReply::Handled(); }
			else if (K == EKeys::R) { Baslat(D->Sec); return FReply::Handled(); }
			else if (K == EKeys::BackSpace) { Listeye(); return FReply::Handled(); }
			return K == EKeys::Escape || K.IsModifierKey() || K == EKeys::F8 || K == EKeys::Tilde ? FReply::Unhandled() : FReply::Handled();
		}
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& O, int32 L, const FWidgetStyle&, bool) const override
		{
			if (!D || D->Mod == EMod::Kapali) { return L; }
			const FVector2D B = G.GetLocalSize(); const FSlateBrush* Bz = FCoreStyle::Get().GetBrush("WhiteBrush"); const float Zm = FPlatformTime::Seconds() - GStartTime; const float Ol = B.Y / 1080.f;
			auto Dol = [&](FVector2D P, FVector2D S, FLinearColor C) { FSlateDrawElement::MakeBox(O, ++L, G.ToPaintGeometry(FVector2f(S), FSlateLayoutTransform(FVector2f(P))), Bz, ESlateDrawEffect::None, C); };
			auto Res = [&](UObject* T, FVector2D P, FVector2D S, FLinearColor C, FBox2f Uv, bool bAlfasiz) { FSlateBrush X; X.SetResourceObject(T); X.ImageSize = FVector2f(256, 256); X.SetUVRegion(Uv); FSlateDrawElement::MakeBox(O, ++L, G.ToPaintGeometry(FVector2f(S), FSlateLayoutTransform(FVector2f(P))), &X, bAlfasiz ? ESlateDrawEffect::IgnoreTextureAlpha : ESlateDrawEffect::None, C); };
			auto Yz = [&](const FString& S, FVector2D P, int32 Bo, FLinearColor C, const TCHAR* Tip = TEXT("Bold"), int32 Orta = 0)
			{
				const bool bOsd = FCString::Strcmp(Tip, TEXT("Mono")) == 0; const int32 Pt = FMath::Max(7, FMath::RoundToInt(Bo * Ol));
				const FSlateFontInfo Fn = !bOsd && D->Daktilo ? FSlateFontInfo(D->Daktilo.Get(), Pt) : FCoreStyle::GetDefaultFontStyle(Tip, Pt); if (Orta) { P.X -= FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(S, Fn).X * (Orta == 1 ? .5 : 1.); }
				auto Bas1 = [&](FVector2D Q, FLinearColor R1) { FSlateDrawElement::MakeText(O, ++L, G.ToPaintGeometry(FVector2f(B), FSlateLayoutTransform(FVector2f(Q))), S, Fn, ESlateDrawEffect::None, R1); };
				Bas1(P + FVector2D(2, 2) * Ol, FLinearColor(0, 0, 0, .8f * C.A));
				if (bOsd)
				{
					// eski kaset yazisi: renk kaymasi, satir titremesi, ara sira soluklasma
					const float N1 = FMath::PerlinNoise1D(Zm * 5.3f + P.Y * .1f), Ky = (1.6f + 5.f * FMath::Max(0.f, N1 - .35f)) * Ol; P.X += (FMath::FRand() > .965f ? 7.f : N1 * .8f) * Ol; C.A *= .82f + .18f * FMath::PerlinNoise1D(Zm * 9.f);
					Bas1(P - FVector2D(Ky, 0), FLinearColor(1, .12f, .1f, .5f * C.A)); Bas1(P + FVector2D(Ky, .6 * Ol), FLinearColor(.1f, .55f, 1, .45f * C.A)); Bas1(P + FVector2D(0, 1.4 * Ol), C.CopyWithNewOpacity(.3f * C.A));
				}
				Bas1(P, C);
			};
			const FBox2f Tam(FVector2f(0, 0), FVector2f(1, 1)); auto Karli = [&](FVector2D P, FVector2D S, float A, float Boyut) { const FVector2f Kay(FMath::FRand(), FMath::FRand()); Res(D->Kar.Get(), P, S, FLinearColor(1, 1, 1, A), FBox2f(Kay, Kay + FVector2f(S.X / Boyut, S.Y / Boyut)), false); };
			const FLinearColor Beyaz(.86f, .9f, .86f, 1), Soluk(.5f, .54f, .52f, 1);
			Dol(FVector2D(0, 0), B, FLinearColor(0, 0, 0, 1));
			if (D->Mod == EMod::Liste)
			{
				Karli(FVector2D(0, 0), B, .035f, 700 * Ol);
				Yz(TEXT("KAYIP ÇOCUKLAR DOSYASI"), FVector2D(B.X * .04 + 6, B.Y * .026), 34, FLinearColor(.72f, .66f, .54f, 1)); Yz(TEXT("12 Kasım 1994 gecesi.  Karakoldan kalan son kayıtlar."), FVector2D(B.X * .04 + 6, B.Y * .083), 16, FLinearColor(.42f, .39f, .33f, 1));
				Yz(TEXT("Seç: fare ya da oklar      İzle: Enter      Kapat: F"), FVector2D(B.X * .96 - 6, B.Y * .087), 13, FLinearColor(.3f, .28f, .24f, 1), TEXT("Regular"), 2);
				for (int32 i = 0; i < D->K.Num(); ++i)
				{
					FVector2D P, S; Kutu(B, i, P, S); const bool bS = i == D->Sec; if (bS) { Dol(P - FVector2D(4, 4), S + FVector2D(8, 8), FLinearColor(.42f, .05f, .035f, 1)); }
					if (D->KucukHazir.IsValidIndex(i) && D->KucukHazir[i]) { Res(D->Kucuk[i].Get(), P, S, FLinearColor::White, Tam, true); Karli(P, S, .10f, 256); } else { Dol(P, S, FLinearColor(.03f, .03f, .03f, 1)); Karli(P, S, .5f, 256); }
					Yz(FString::Printf(TEXT("%02d  %s"), i + 1, *D->K[i].Oda), P + FVector2D(2, S.Y + 5), 13, bS ? FLinearColor(.95f, .87f, .7f, 1) : FLinearColor(.5f, .46f, .39f, 1)); Yz(D->Izlenen.Contains(D->K[i].Oda) ? D->K[i].Saat : FString(TEXT("--:--")), P + FVector2D(S.X - 2, S.Y + 5), 13, bS ? FLinearColor(.8f, .16f, .1f, 1) : FLinearColor(.34f, .31f, .27f, 1), TEXT("Regular"), 2);
				}
				return L;
			}
			const FKaset& K = D->K[D->Sec]; const float T = D->T; FVector2D S(B.X, B.X * .5625); if (S.Y > B.Y) { S = FVector2D(B.Y / .5625, B.Y); } const FVector2D P = (B - S) * .5; const bool bBitti = T >= K.Sure;
			// kare ici titreme, izleme hatasi ve ara sira kayma
			const float Bz2 = FMath::PerlinNoise1D(Zm * 1.7f); const bool bKay = T < .45f || (FMath::PerlinNoise1D(T * 2.3f + D->Sec * 9.1f) > .62f) || Karanlik(K, T + .12f) != Karanlik(K, T);
			if (!bBitti)
			{
				if (bKay) { for (int32 i = 0; i < 27; ++i) { const float y0 = i / 27.f, y1 = (i + 1) / 27.f, kx = (FMath::PerlinNoise1D(i * .8f + Zm * 11) * .05f + (FMath::FRand() > .9f ? .06f : 0.f)); Res(D->Buyuk.Get(), P + FVector2D(kx * S.X, y0 * S.Y), FVector2D(S.X, S.Y / 27 + 1), FLinearColor(.95f, .97f, .95f, 1), FBox2f(FVector2f(0, y0), FVector2f(1, y1)), true); } }
				else { const FVector2D Kx(Bz2 * 2.2f, FMath::FRand() > .97f ? 5 : 0); Res(D->Buyuk.Get(), P + Kx, S, FLinearColor(.93f, .97f, .93f, 1), Tam, true); Res(D->Buyuk.Get(), P + Kx + FVector2D(5, 1) * Ol, S, FLinearColor(1, .8f, .75f, .22f), Tam, true); }
			}
			Karli(P, S, bBitti ? .85f : bKay ? .3f : .11f + .05f * FMath::Abs(Bz2), 620 * Ol);
			const float Bant = FMath::Frac(Zm * .07f); Karli(P + FVector2D(0, Bant * S.Y), FVector2D(S.X, S.Y * .035), .28f, 420 * Ol); Karli(P + FVector2D(0, S.Y * .972), FVector2D(S.X, S.Y * .028), .55f, 260 * Ol);
			Res(D->Cizgi.Get(), P, S, FLinearColor(1, 1, 1, .32f), FBox2f(FVector2f(0, 0), FVector2f(1, S.Y / (4 * Ol))), false);
			// sol ust: tarih, saat, oda
			const TArray<FString> Pr = [&] { TArray<FString> X; K.Saat.ParseIntoArray(X, TEXT(":")); return X; }(); const int32 Sn = Pr.Num() == 2 ? FCString::Atoi(*Pr[0]) * 3600 + FCString::Atoi(*Pr[1]) * 60 + FMath::FloorToInt(FMath::Min(T, K.Sure)) : 0;
			const FVector2D Kose = P + FVector2D(S.X * .035, S.Y * .05); const FLinearColor Osd(.88f, .95f, .9f, bKay ? .6f : .95f);
			if (T >= SaatAni(K)) { D->Izlenen.Add(K.Oda); }
			const bool bSaat = D->Izlenen.Contains(K.Oda); const float Bz3 = bSaat ? 0.f : FMath::PerlinNoise1D(Zm * 9.f) * 5.f * Ol;
			Yz(bSaat ? FString::Printf(TEXT("12.11.1994  %02d:%02d:%02d"), Sn / 3600 % 24, Sn / 60 % 60, Sn % 60) : FString(TEXT("12.11.1994  --:--:--")), Kose + FVector2D(Bz3, 0), 27, bSaat ? Osd : Osd * FLinearColor(1, 1, 1, .55f + .3f * FMath::PerlinNoise1D(Zm * 13.f)), TEXT("Mono")); FString Bh = K.Oda; for (TCHAR& C : Bh.GetCharArray()) { const TCHAR* const Kc = TEXT("iışğüöç"); const TCHAR* const By = TEXT("İIŞĞÜÖÇ"); bool bB = false; for (int32 i = 0; i < 7; ++i) { if (C == Kc[i]) { C = By[i]; bB = true; break; } } if (!bB) { C = FChar::ToUpper(C); } }
			Yz(Bh, Kose + FVector2D(0, 42 * Ol), 27, Osd, TEXT("Mono"));
			if (!bBitti && FMath::Frac(Zm) < .6f) { Yz(TEXT("● KAYIT"), P + FVector2D(S.X * .965, S.Y * .05), 24, FLinearColor(.95f, .16f, .12f, .95f), TEXT("Mono"), 2); }
			if (bBitti) { Yz(TEXT("KASET BİTTİ"), B * .5 - FVector2D(0, 30 * Ol), 34, Beyaz, TEXT("Mono"), 1); }
			for (const auto& X : K.Yazi) { if (T >= X.Key.X && T < X.Key.Y) { Yz(X.Value, FVector2D(B.X * .5, P.Y + S.Y * .83), 27, FLinearColor(.86f, .82f, .72f, 1), TEXT("Regular"), 1); } }
			Dol(FVector2D(0, B.Y - 5 * Ol), FVector2D(B.X * FMath::Clamp(T / K.Sure, 0.f, 1.f), 5 * Ol), FLinearColor(.8f, .2f, .15f, .9f));
			{ const float Gr = FMath::Clamp((5.f - T) / 1.5f, 0.f, 1.f), Ga = bBitti ? 1.f : FMath::Max(Gr, .0f); if (Ga > .01f) { Yz(FString::Printf(TEXT("%d / %d      Boşluk: sonraki      Sol ok: önceki      R: baştan      Backspace: liste"), D->Sec + 1, D->K.Num()), FVector2D(B.X * .5, B.Y - 40 * Ol), 14, FLinearColor(.5f, .47f, .4f, .8f * Ga), TEXT("Regular"), 1); } }
			return L;
		}
	};

	static void Giris(bool bAc)
	{
		APlayerController* PC = D && D->W.IsValid() ? D->W->GetFirstPlayerController() : nullptr; if (!PC) { return; }
		PC->SetIgnoreMoveInput(bAc); PC->SetIgnoreLookInput(bAc); PC->bShowMouseCursor = bAc;
		if (bAc) { FInputModeUIOnly M; M.SetWidgetToFocus(D->Ekran); PC->SetInputMode(M); } else { PC->SetInputMode(FInputModeGameOnly()); }
	}
	static void Ac()
	{
		if (!D || D->Mod != EMod::Kapali || !GEngine || !GEngine->GameViewport) { return; }
		if (!Oku(D->K) || !SahneKur()) { return; } if (!D->bHepsi && D->bSecildi) { D->K.RemoveAll([](const FKaset& X) { return !D->Secili.Contains(X.Oda); }); } for (FKaset& X : D->K) { if (const FString* Sa = D->Saatler.Find(X.Oda)) { X.Saat = *Sa; } }
		D->Daktilo.Reset(LoadObject<UFont>(nullptr, TEXT("/Game/Mahzen/UI/F_Mahzen.F_Mahzen"))); D->Kurulu = -1; D->Mod = EMod::Liste; D->Sec = 0; D->KucukHazir.Init(false, D->K.Num()); D->Bekle = .6f;
		auto Rt = [](int32 X, int32 Y) { UTextureRenderTarget2D* H = NewObject<UTextureRenderTarget2D>(GetTransientPackage()); H->RenderTargetFormat = RTF_RGBA8; H->ClearColor = FLinearColor::Black; H->InitAutoFormat(X, Y); H->UpdateResourceImmediate(true); return H; };
		if (!D->Buyuk) { D->Buyuk.Reset(Rt(1536, 864)); } while (D->Kucuk.Num() < D->K.Num()) { D->Kucuk.Add(TStrongObjectPtr<UTextureRenderTarget2D>(Rt(384, 216))); }
		if (!D->Kar)
		{
			auto Doku = [](int32 X, int32 Y, TFunctionRef<FColor(int32, int32)> Fn) { UTexture2D* T = UTexture2D::CreateTransient(X, Y, PF_B8G8R8A8); T->AddressX = TA_Wrap; T->AddressY = TA_Wrap; T->Filter = TF_Bilinear; T->SRGB = true; FColor* V = static_cast<FColor*>(T->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE)); for (int32 y = 0; y < Y; ++y) { for (int32 x = 0; x < X; ++x) { V[y * X + x] = Fn(x, y); } } T->GetPlatformData()->Mips[0].BulkData.Unlock(); T->UpdateResource(); return T; };
			D->Kar.Reset(Doku(256, 256, [](int32, int32) { const uint8 G = FMath::RandRange(20, 235); return FColor(G, G, G, 255); })); D->Cizgi.Reset(Doku(4, 4, [](int32, int32 y) { return FColor(0, 0, 0, y < 2 ? 0 : 200); }));
		}
		SAssignNew(D->Ekran, SKasetEkran).Visibility(EVisibility::Visible); GEngine->GameViewport->AddViewportWidgetContent(D->Ekran.ToSharedRef(), 90); Giris(true); UE_LOG(LogTemp, Log, TEXT("Kaset: %d kayit acildi"), D->K.Num()); for (const FKaset& X : D->K) { UE_LOG(LogTemp, Log, TEXT("Kaset saati: %s %s ipucu %d"), *X.Oda, *X.Saat, X.Ipucu.Kim); }
	}
	static void Kapat()
	{
		if (!D || D->Mod == EMod::Kapali) { return; } SesKes(); D->Mod = EMod::Kapali; if (D->Ekran && GEngine && GEngine->GameViewport) { GEngine->GameViewport->RemoveViewportWidgetContent(D->Ekran.ToSharedRef()); }
		Giris(false); D->Ekran.Reset(); if (D->Sahip.IsValid()) { D->Sahip->Destroy(); } D->Sahip.Reset(); D->Esyalar.Reset(); D->Kurulu = -1; for (FKritik& E : D->Es) { if (AActor* X = E.Kopya.Get()) { X->Destroy(); } E.Kopya.Reset(); }
	}
	static void Birak(UWorld* W, bool, bool) { if (D && D->W.Get() == W) { FDurum* X = D; D = nullptr; delete X; } }

#if !UE_BUILD_SHIPPING
	/** Durus otururken (gecis bitmis) ellerin ve bebegin kareden kareye titremesi: 24 kare/sn, dunya cm ve derece. */
	static void TitremeOlc()
	{
		if (!SahneKur()) { return; }
		for (int32 n = 0; n < D->K.Num(); ++n)
		{
			const FKaset& K = D->K[n]; FVector P[3][3]; FQuat Q[3]; double Mx[3] = {}, Dn[3] = {}, Zm[3] = {}, Dz[3] = {}; int32 Ad[3] = {}, Say2 = 0; const double Bas = FPlatformTime::Seconds(); int32 Kr = 0;
			for (float T = 0; T < K.Sure; T += 1 / 24.f, ++Kr)
			{
				FAnahtar N; FPoz A, B; float S = 0, Yol = 0; const float Hiz = KareSaat(K, T, N, A, B, S, Yol); float BebAdim = 0; BebekYer(K, T, N, A, B, BebAdim); FTransform Beb; const FTransform Ct(FRotator(0, N.Yon - 90, 0).Quaternion(), K.Zemin + FVector(N.Yer.X, N.Yer.Y, 0), FVector(.9));
				GosKur(K, n, T); Uygula(D->Kiz, A, B, S, T, .9f, Hiz, Yol, &Beb, &Ct); const FRig& G = D->Kiz; const FVector X[3] = { Beb.GetLocation(), G.C[G.El[0]].GetLocation(), G.C[G.El[1]].GetLocation() }; const FQuat Y[3] = { Beb.GetRotation(), G.C[G.El[0]].GetRotation(), G.C[G.El[1]].GetRotation() };
				Say2 = S >= .999f && Hiz < 1 && (D->Gos.W < .001f || D->Gos.W > .999f) ? Say2 + 1 : 0;
				for (int32 i = 0; i < 3; ++i)
				{
					P[i][0] = P[i][1]; P[i][1] = P[i][2]; P[i][2] = X[i]; const double Dc = FMath::RadiansToDegrees(Q[i].AngularDistance(Y[i])); Q[i] = Y[i]; const bool bVr = i > 0 && B.A[Vur] > .01f && (i == 2 || B.A[Vur] > 20);
					if (Say2 > 2 && !bVr) { const double V = (P[i][2] - 2 * P[i][1] + P[i][0]).Size() * .9; if (V > Mx[i]) { Mx[i] = V; Zm[i] = T; } if (Dc > Dn[i]) { Dn[i] = Dc; Dz[i] = T; } Ad[i] += V > .5 || Dc > 3; }
				}
			}
			UE_LOG(LogTemp, Log, TEXT("TITREME %d %s | bebek %.2f cm %.1f dr (%d) | sol %.2f cm t%.1f, %.1f dr t%.1f (%d) | sag %.2f cm t%.1f, %.1f dr t%.1f (%d) | kare %.2f ms"), n + 1, *K.Oda, Mx[0], Dn[0], Ad[0], Mx[1], Zm[1], Dn[1], Dz[1], Ad[1], Mx[2], Zm[2], Dn[2], Dz[2], Ad[2], (FPlatformTime::Seconds() - Bas) * 1000 / FMath::Max(1, Kr));
		}
	}
	static FAutoConsoleCommand GKaset(TEXT("mahzen.Kaset"), TEXT("mahzen.Kaset [no]: kaset listesini acar ya da o kaseti oynatir; 0 listeye doner."), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { if (!D) { return; } Ac(); const int32 n = A.Num() ? FCString::Atoi(*A[0]) : 0; if (n > 0) { Baslat(n - 1); } else { Listeye(); } }));
	static FAutoConsoleCommand GKasetKare(TEXT("mahzen.KasetKare"), TEXT("mahzen.KasetKare [no|0] [adet]: kasetten esit aralikli kareleri Saved/Karakol/kaset altina yazar."), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A)
	{
		if (!D) { return; } D->bHepsi = true; Kapat(); Ac(); const int32 n = A.Num() ? FCString::Atoi(*A[0]) : 0, Ad = A.Num() > 1 ? FCString::Atoi(*A[1]) : 6; if (n < 0) { TitremeOlc(); return; }
		for (int32 i = 0; i < D->K.Num(); ++i) { if (n == 0 || n == i + 1) { for (int32 k = 0; k < Ad; ++k) { D->KareSira.Add(FIntPoint(i, FMath::RoundToInt((k + .5f) / Ad * D->K[i].Sure * 100))); } } }
	}));
	static FAutoConsoleCommand GKasetOlc(TEXT("mahzen.KasetOlc"), TEXT("Butun kasetlerde bebek ve ellerin kareden kareye ani sicramasini olcer."), FConsoleCommandDelegate::CreateLambda([]()
	{
		if (!D || !D->Kiz.M.IsValid()) { return; }
		for (int32 n = 0; n < D->K.Num(); ++n)
		{
			const FKaset& K = D->K[n]; FVector P[3][3]; FQuat Q[3]; double Mx[3] = {}, Zm[3] = {}, Ac[3] = {}; int32 Say2[3] = {}; int32 Kr = 0;
			for (float T = 0; T < K.Sure; T += 1 / 15.f, ++Kr)
			{
				FAnahtar N; FPoz A, B; float S = 0, Yol = 0; const float Hiz = KareSaat(K, T, N, A, B, S, Yol); float BebAdim = 0; BebekYer(K, T, N, A, B, BebAdim); FTransform Beb; Uygula(D->Kiz, A, B, S, T, .9f, Hiz, Yol, &Beb); const FRig& G = D->Kiz;
				const FVector X[3] = { Beb.GetLocation(), G.C[G.El[0]].GetLocation(), G.C[G.El[1]].GetLocation() }; const FQuat Y[3] = { Beb.GetRotation(), G.C[G.El[0]].GetRotation(), G.C[G.El[1]].GetRotation() };
				for (int32 i = 0; i < 3; ++i)
				{
					P[i][0] = P[i][1]; P[i][1] = P[i][2]; P[i][2] = X[i]; if (Kr > 0) { Ac[i] = FMath::Max(Ac[i], FMath::RadiansToDegrees(Q[i].AngularDistance(Y[i]))); } Q[i] = Y[i];
					if (Kr > 1 && S >= .999f && !(i == 2 && B.A[Vur] > .01f) && !(i == 1 && B.A[Vur] > 20)) { const double V = (P[i][2] - 2 * P[i][1] + P[i][0]).Size() * .9; if (V > Mx[i]) { Mx[i] = V; Zm[i] = T; } Say2[i] += V > .5; }
				}
			}
			UE_LOG(LogTemp, Log, TEXT("KasetOlc %d %s | bebek %.2f cm (%d) t%.1f | sol %.2f (%d) t%.1f | sag %.2f (%d) t%.1f | en cok donus %.0f/%.0f/%.0f"), n + 1, *K.Oda, Mx[0], Say2[0], Zm[0], Mx[1], Say2[1], Zm[1], Mx[2], Say2[2], Zm[2], Ac[0], Ac[1], Ac[2]);
		}
	}));
#endif
}

bool KasetIzlendiMi(const FString& Oda) { return KasetNS::D && KasetNS::D->Izlenen.Contains(Oda); }
bool KasetAcikMi() { return KasetNS::D && (KasetNS::D->Mod != KasetNS::EMod::Kapali || KasetNS::D->GozSecili >= 0); }

// ---------------------------------------------------------------- her oyunda 4 kaset: 2 ipuclu (kritik esyalarin yeri) + 2 yalniz uzucu
static TAutoConsoleVariable<int32> CVarKasetTohum(TEXT("mahzen.KasetTohum"), -1, TEXT("Kaset secimini sabitler (deneme icin); -1: her oyunda farkli."));
namespace KasetNS
{
	struct FKritikTanim { const TCHAR* Ad; const TCHAR* Eksik; float Boy; float Uzak; };
	static const FKritikTanim& Tanim(int32 i) { static const FKritikTanim T[4] = { { TEXT("Cep saati"), TEXT("cep saati"), 11, 24 }, { TEXT("Plastik ördek"), TEXT("plastik ördek"), 15, 36 }, { TEXT("Aile fotoğrafı"), TEXT("aile fotoğrafı"), 23, 46 }, { TEXT("Battaniye"), TEXT("battaniye"), 32, 66 } }; return T[i]; }
	static AActor* BosAktor(UWorld* W) { AActor* A = W->SpawnActor<AActor>(); USceneComponent* Kok = NewObject<USceneComponent>(A); A->SetRootComponent(Kok); Kok->SetMobility(EComponentMobility::Movable); Kok->RegisterComponent(); return A; }
	static UStaticMesh* KritikMesh(int32 i)
	{
		static const TCHAR* const Y[4] = { TEXT("/Game/PolyHaven/Harita/vintage_pocket_watch/vintage_pocket_watch/StaticMeshes/vintage_pocket_watch.vintage_pocket_watch"), TEXT("/Game/PolyHaven/Ev/rubber_duck_toy/rubber_duck_toy_2k/StaticMeshes/rubber_duck_toy_2k.rubber_duck_toy_2k"),
			TEXT("/Game/PolyHaven/Harita/standing_picture_frame_02/standing_picture_frame_02/StaticMeshes/standing_picture_frame_02.standing_picture_frame_02"), TEXT("/Game/Fab/Towels_Reality_scan_test/towels_reality_scan_test/StaticMeshes/towels_reality_scan_test.towels_reality_scan_test") };
		return LoadObject<UStaticMesh>(nullptr, Y[i]);
	}
	static double KritikOlcek(int32 i) { const UStaticMesh* M = KritikMesh(i); return M ? Tanim(i).Boy / FMath::Max(.001, M->GetBounds().BoxExtent.GetMax() * 2) : 1; }
	/** Cercevedeki solmus aile resmi: anne, baba, kiz, bebek. Annenin yuzu kazinmis. */
	static UTexture2D* AileResmi()
	{
		const int32 X = 256, Y = 336; UTexture2D* T = UTexture2D::CreateTransient(X, Y, PF_B8G8R8A8); T->SRGB = true; T->Filter = TF_Bilinear; FRandomStream Rs(41); TArray<float> L; L.Init(0, X * Y);
		struct FKisi { float Cx, Cy, Ba, Om, Ton; }; const FKisi Ks[4] = { { .66f, .25f, .085f, .2f, .13f }, { .33f, .31f, .078f, .17f, .42f }, { .40f, .56f, .066f, .12f, .55f }, { .58f, .62f, .05f, .085f, .7f } };
		auto Yum = [](float V, float G) { return FMath::SmoothStep(-G, G, V); };
		for (int32 y = 0; y < Y; ++y)
		{
			for (int32 x = 0; x < X; ++x)
			{
				const float u = (x + .5f) / X, v = (y + .5f) / X; float C = .56f - .25f * FMath::Square(u - .5f) - .1f * v;
				for (const FKisi& K : Ks)
				{
					const float Om = K.Cy + K.Ba * 1.5f, Gn = K.Om * FMath::Clamp(.45f + (v - Om) * 5, 0.f, 1.f) * (1 + .25f * FMath::Max(0.f, v - Om)); C = FMath::Lerp(C, K.Ton, Yum(FMath::Min(Gn - FMath::Abs(u - K.Cx), v - Om + .02f), .012f));
					const float Ds = FMath::Sqrt(FMath::Square((u - K.Cx) / .95f) + FMath::Square((v - K.Cy + .012f))); C = FMath::Lerp(C, .1f, Yum(K.Ba * 1.18f - Ds, .01f)); const float Dy = FMath::Sqrt(FMath::Square((u - K.Cx) / .82f) + FMath::Square(v - K.Cy - .012f)); C = FMath::Lerp(C, .68f, Yum(K.Ba * .95f - Dy, .012f));
					for (float g : { -1.f, 1.f }) { C = FMath::Lerp(C, .25f, Yum(K.Ba * .13f - FMath::Sqrt(FMath::Square(u - K.Cx - g * K.Ba * .32f) + FMath::Square(v - K.Cy)), .008f)); } C = FMath::Lerp(C, .38f, Yum(FMath::Min(K.Ba * .28f - FMath::Abs(u - K.Cx), .004f - FMath::Abs(v - K.Cy - K.Ba * .5f)), .006f));
				}
				L[y * X + x] = C;
			}
		}
		for (int32 k = 0; k < 26; ++k)   // kazima
		{
			const float a = Rs.FRandRange(-1.1f, 1.1f) + (k % 2 ? 1.2f : 0.f), Uz = Rs.FRandRange(.05f, .12f); const FVector2D O(.33 + Rs.FRandRange(-.04f, .04f), .315 + Rs.FRandRange(-.05f, .05f));
			for (float t = -Uz; t < Uz; t += .002f) { const int32 x = (O.X + FMath::Cos(a) * t) * X, y = (O.Y + FMath::Sin(a) * t) * X; if (x > 0 && x < X - 1 && y >= 0 && y < Y) { L[y * X + x] = L[y * X + x + 1] = .93f; } }
		}
		FColor* V = static_cast<FColor*>(T->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE)); for (int32 i = 0; i < X * Y; ++i) { const float C = FMath::Clamp(.1f + .78f * L[i] + Rs.FRandRange(-.025f, .025f), 0.f, 1.f); V[i] = FLinearColor(C, C * .86f, C * .66f).ToFColor(false); } T->GetPlatformData()->Mips[0].BulkData.Unlock(); T->UpdateResource(); return T;
	}
	/** Battaniyenin kendi malzemesi isik almiyor (karanlikta simsiyah), fotografin ici bos geliyor: ikisine de isik alan malzeme. */
	static void KritikBoya(int32 i, UStaticMeshComponent* S)
	{
		if (i != 2 && i != 3) { return; } UMaterialInterface* Ana = LoadObject<UMaterialInterface>(nullptr, TEXT("/InterchangeAssets/gltf/MaterialInstances/MI_Default_Opaque_DS.MI_Default_Opaque_DS")); if (!Ana) { UE_LOG(LogTemp, Warning, TEXT("Kaset: isik alan malzeme yok")); return; }
		static TStrongObjectPtr<UTexture2D> Resim; if (i == 2 && !Resim) { Resim.Reset(AileResmi()); } UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Ana, S); UTexture* Dk = i == 2 ? static_cast<UTexture*>(Resim.Get()) : LoadObject<UTexture>(nullptr, TEXT("/Game/Fab/Towels_Reality_scan_test/towels_reality_scan_test/Textures/towels_reality_scan_test_texture_0.towels_reality_scan_test_texture_0"));
		M->SetTextureParameterValue(TEXT("BaseColorTexture"), Dk); M->SetScalarParameterValue(TEXT("MetallicFactor"), 0); M->SetScalarParameterValue(TEXT("RoughnessFactor"), .9f); M->SetVectorParameterValue(TEXT("BaseColorFactor"), i == 2 ? FLinearColor(.7f, .7f, .7f, 1) : FLinearColor(.62f, .3f, .3f, 1)); S->SetMaterial(0, M);
		if (i == 2) { if (UMaterialInterface* Cam = LoadObject<UMaterialInterface>(nullptr, TEXT("/InterchangeAssets/gltf/MaterialInstances/MI_Default_Mask_DS.MI_Default_Mask_DS"))) { UMaterialInstanceDynamic* C = UMaterialInstanceDynamic::Create(Cam, S); C->SetVectorParameterValue(TEXT("BaseColorFactor"), FLinearColor(0, 0, 0, 0)); C->SetScalarParameterValue(TEXT("AlphaCutoff"), .5f); S->SetMaterial(2, C); } }   // cam gorunmesin: resmin onunu kapatiyordu
	}
	static AActor* KritikGovde(int32 i)
	{
		AActor* A = BosAktor(D->W.Get()); const FString Y = TEXT("/Game/PolyHaven/Harita/vintage_pocket_watch/vintage_pocket_watch/StaticMeshes/vintage_pocket_watch");
		auto Ekle = [A](UStaticMesh* M) { if (!M) { UE_LOG(LogTemp, Warning, TEXT("Kaset: kritik esya modeli yok")); return; } UStaticMeshComponent* S = Bilesen<UStaticMeshComponent>(A); S->SetStaticMesh(M); S->SetCollisionEnabled(ECollisionEnabled::NoCollision); S->SetCanEverAffectNavigation(false); S->SetCastShadow(true); };
		Ekle(KritikMesh(i)); { TArray<UStaticMeshComponent*> C; A->GetComponents(C); if (C.Num()) { KritikBoya(i, C[0]); } } if (i == 0) { for (const TCHAR* Ek : { TEXT("_hour_hand"), TEXT("_minute_hand"), TEXT("_second_hand") }) { Ekle(LoadObject<UStaticMesh>(nullptr, *(Y + Ek + TEXT(".vintage_pocket_watch") + Ek))); } } return A;
	}
	/** Esyayi verilen yuzeye tam oturtur: saat sirtustu, ordek ayakta. */
	static FTransform KritikDurus(int32 i, const FVector& Yer, float Yon)
	{
		const FQuat Q = FRotator(0, Yon, 0).Quaternion() * (i ? FQuat::Identity : FQuat::FindBetweenNormals(FVector(0, 1, 0), FVector(0, 0, 1))); FTransform T(Q, FVector::ZeroVector, FVector(KritikOlcek(i)));
		if (const UStaticMesh* M = KritikMesh(i)) { const FBox K = M->GetBoundingBox().TransformBy(T); T.SetLocation(Yer - FVector(K.GetCenter().X, K.GetCenter().Y, K.Min.Z)); } return T;
	}
	static void SaatKur(uint32 Tohum, const TArray<FKaset>& Hp, const TArray<FString>& Odalar);
	static void DolapRakam(int32 r); static void DolapKapat();
	/** Kimin nerede oldugu AKarakolDava'nin dagitimindan gelir; burada yalniz gorunen kismi kurulur. */
	static bool SecimYap(UWorld* W)
	{
		AKarakolDava* Dv = AKarakolDava::Bul(W); if (!Dv || !Dv->Hazir()) { return false; } D->Dv = Dv;
		TArray<FKaset> Hp; if (!Oku(Hp)) { D->bSecildi = true; return true; } const FKarDagitim& G = Dv->Dagitim();
		for (const FKarNesne& X : G.N) { if (X.Tur == EKarTur::Esya) { FKritik& E = D->Es[X.Alt]; E.Oda = FKarDagitim::OdaAdi(X.Oda); E.Yer = X.Yer; const FKaset* Ky = Hp.FindByPredicate([&E](const FKaset& Q) { return Q.Oda == E.Oda; }); E.Durus = KritikDurus(X.Alt, E.Yer, Ky ? KritikYon(X.Alt, *Ky) : X.Yon); E.Yer.Z += 4; } }
		TArray<FString> Od; for (int32 k = 0; k < 4; ++k) { Od.Add(FKarDagitim::OdaAdi(G.IpucuOda[k])); Od.Add(FKarDagitim::OdaAdi(G.UzucuOda[k])); } SaatKur(Dv->AktifTohum(), Hp, Od); D->bSecildi = true; return true;
	}

	/** Saat eldeyken arkasindaki yazi. */
	class SSaatYazi : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SSaatYazi) {} SLATE_END_ARGS()
		void Construct(const FArguments&) { SetCanTick(false); }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(100, 100); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& O, int32 L, const FWidgetStyle&, bool) const override
		{
			if (!D || D->Elde != 0) { return L; }
			const FVector2D B = G.GetLocalSize(); const float Ol = B.Y / 1080.f, T = D->EldeT;
			auto Yz = [&](const TCHAR* S, double Y, float Bo, FLinearColor C, float Bas)
			{
				C.A *= FMath::Clamp((T - Bas) / .9f, 0.f, 1.f); if (C.A < .01f) { return; } const int32 Pt = FMath::Max(8, FMath::RoundToInt(Bo * Ol)); const FSlateFontInfo Fn = D->Daktilo ? FSlateFontInfo(D->Daktilo.Get(), Pt) : FCoreStyle::GetDefaultFontStyle("Regular", Pt);
				const FVector2D P((B.X - FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(S, Fn).X) * .5, B.Y * Y);
				for (int32 i = 0; i < 2; ++i) { FSlateDrawElement::MakeText(O, ++L, G.ToPaintGeometry(FVector2f(B), FSlateLayoutTransform(FVector2f(P + FVector2D(2, 2) * Ol * (1 - i)))), FString(S), Fn, ESlateDrawEffect::None, i ? C : FLinearColor(0, 0, 0, .85f * C.A)); }
			};
			Yz(TEXT("Saat durmuş."), .8, 22, FLinearColor(.62f, .58f, .5f, T < 2.6f ? 1.f : FMath::Clamp(3.2f - T, 0.f, 1.f)), .4f);
			Yz(TEXT("\"Kızlarıma. Beni bekleyin, döneceğim.  Babanız\""), .8, 27, FLinearColor(.88f, .82f, .68f, 1), 3.8f);
			return L;
		}
	};
	static void SaatYaziSil() { if (D->SaatYazi && GEngine && GEngine->GameViewport) { GEngine->GameViewport->RemoveViewportWidgetContent(D->SaatYazi.ToSharedRef()); } D->SaatYazi.Reset(); }

	static void BavulaYerlestir(int32 i);
	static void KritikTik(APlayerController* PC, float Dt)
	{
		if (!GEngine || !GEngine->GameViewport) { return; }
		for (int32 i = 0; i < 4; ++i) { FKritik& E = D->Es[i]; if (E.Oda.IsEmpty()) { continue; } if (D->Dv.IsValid()) { if (D->Elde != i && !E.bAlindi && D->Dv->Alindi(EKarTur::Esya, i)) { E.bAlindi = true; if (AActor* A = E.A.Get()) { A->Destroy(); } E.A.Reset(); } if (!E.bKondu && D->Dv->BavuldaMi(i)) { BavulaYerlestir(i); } } if (!E.A.IsValid() && !E.bAlindi) { E.A = KritikGovde(i); E.A->SetActorTransform(E.Durus); } if (AActor* A = E.A.Get()) { A->SetActorHiddenInGame(D->Mod != EMod::Kapali); } if (AActor* A = E.Bavulda.Get()) { A->SetActorHiddenInGame(D->Mod != EMod::Kapali || D->bBavulKapandi); } }
		if (D->Mod != EMod::Kapali) { return; }
		FVector Goz; FRotator Bk; PC->GetPlayerViewPoint(Goz, Bk); const FVector On = Bk.Vector(); D->Gorulen = -1; double Uz = 1e9;
		if (D->Elde >= 0)
		{
			const int32 i = D->Elde; D->EldeT += Dt; const float T = D->EldeT, Gel = FMath::SmoothStep(0.f, 1.f, FMath::Clamp(T / .6f, 0.f, 1.f)), Ar = i ? .35f * FMath::Sin(T * .9f) : FMath::SmoothStep(0.f, 1.f, FMath::Clamp((T - 2.6f) / 1.1f, 0.f, 1.f));
			if (AActor* A = D->Es[i].A.Get())
			{
				const FQuat Qe = Bk.Quaternion() * FQuat(FVector::UpVector, FMath::DegreesToRadians(90 + 180 * Ar + 4 * FMath::Sin(T * 1.3f))); FTransform X(Qe, FVector::ZeroVector, D->Es[i].Durus.GetScale3D() * (i ? 1 : .84)); const UStaticMesh* M = KritikMesh(i);
				const FVector Hd = Goz + On * Tanim(i).Uzak * (i ? 1.3 : 1.) - Bk.Quaternion().GetRightVector() * (i ? Tanim(i).Uzak * .42 : 0.) - Bk.Quaternion().GetUpVector() * 1.5 - (M ? X.TransformVector(M->GetBounds().Origin) : FVector::ZeroVector); A->SetActorTransform(FTransform(FQuat::Slerp(D->Es[i].Durus.GetRotation(), Qe, Gel), FMath::Lerp(D->Es[i].Durus.GetLocation(), Hd, (double)Gel), X.GetScale3D()));
				if (!D->EldeIsik.IsValid()) { UPointLightComponent* I = Bilesen<UPointLightComponent>(A); I->bUseInverseSquaredFalloff = false; I->LightFalloffExponent = 2; I->SetAttenuationRadius(60); I->SetCastShadows(false); I->SetLightColor(FLinearColor(1, .88f, .7f)); D->EldeIsik = I; if (i) { I->SetLightingChannels(false, true, false); TArray<UStaticMeshComponent*> C; A->GetComponents(C); for (UStaticMeshComponent* Y : C) { Y->SetLightingChannels(false, true, false); } } } D->EldeIsik->SetWorldLocation(Goz + On * 6 + FVector(0, 0, 9)); D->EldeIsik->SetIntensity(CVarSaatIsik.GetValueOnGameThread() * (i == 2 ? 60.f : i ? 30.f : 1.f));
			}
		}
		else
		{
			for (int32 i = 0; i < 4; ++i)
			{
				const FKritik& E = D->Es[i]; if (!E.A.IsValid() || E.bAlindi) { continue; } const double u = FVector::Dist(Goz, E.Yer); if (u > 230 || u > Uz || FMath::PointDistToLine(E.Yer, On, Goz) > 15 || ((E.Yer - Goz) | On) < 0) { continue; }
				FCollisionQueryParams Q(SCENE_QUERY_STAT(KasetEsya), false, PC->GetPawn()); FHitResult V; if (PC->GetWorld()->LineTraceSingleByChannel(V, Goz, E.Yer, ECC_Visibility, Q) && FVector::Dist(V.ImpactPoint, E.Yer) > 24) { continue; } D->Gorulen = i; Uz = u;
			}
		}
		const int32 g = D->Elde >= 0 ? D->Elde : D->Gorulen; if (g >= 0 && !D->EsyaIpucu) { D->EsyaIpucu = SNew(SEtkilesimIpucu); GEngine->GameViewport->AddViewportWidgetContent(D->EsyaIpucu.ToSharedRef(), 70); }
		if (D->EsyaIpucu)
		{
			FBox2D Kt(ForceInit); bool bKt = false; int32 X = 0, Y = 0; PC->GetViewportSize(X, Y); if (AActor* A = g >= 0 ? D->Es[g].A.Get() : nullptr) { TArray<UStaticMeshComponent*> C; A->GetComponents(C); bKt = C.Num() && EtkilesimIpucuYardim::BilesenKutusu(PC, C[0], Kt); }
			if (D->Elde >= 0) { Kt = FBox2D(FVector2D(X * .47, Y * .88), FVector2D(X * .47 + 2, Y * .88 + 2)); bKt = true; }
			D->EsyaIpucu->Ayarla(g >= 0, bKt, Kt, FVector2D(X, Y), g >= 0 ? Tanim(g).Ad : TEXT(""), D->Elde >= 0 ? TEXT("Cebine koy") : TEXT("Al"), TEXT("F"), Dt, D->Elde >= 0 ? 0 : Uz); if (g < 0 && D->EsyaIpucu->Sonmus()) { GEngine->GameViewport->RemoveViewportWidgetContent(D->EsyaIpucu.ToSharedRef()); D->EsyaIpucu.Reset(); }
		}
	}

	// --- Giris'te yere serili bavul: bulunan esyalar buraya konur
	static const FVector BavulYeri(965, 648, 648);
	static void BavulKur()
	{
		UWorld* W = D->W.Get();
		for (TActorIterator<AStaticMeshActor> It(W); It; ++It)   // duvara dayali kapali bavul: yerine acigi gelir
		{
			const UStaticMesh* M = It->GetStaticMeshComponent()->GetStaticMesh();
			if (M && M->GetName().StartsWith(TEXT("vintage_suitcase_02_")) && FVector::Dist2D(It->GetActorLocation(), FVector(854, 700, 0)) < 40) { It->SetActorHiddenInGame(true); It->SetActorEnableCollision(false); }
		}
		AActor* A = BosAktor(W); D->Bavul = A; const FString Y = TEXT("/Game/PolyHaven/Ev/vintage_suitcase/vintage_suitcase_2k/StaticMeshes/vintage_suitcase_02_");
		for (const TCHAR* Ek : { TEXT("bottom"), TEXT("clasp"), TEXT("handle"), TEXT("top") })
		{
			UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *(Y + Ek + TEXT(".vintage_suitcase_02_") + Ek)); if (!M) { UE_LOG(LogTemp, Warning, TEXT("Bavul: model yok %s"), Ek); continue; }
			const bool bUst = FCString::Strcmp(Ek, TEXT("top")) == 0; UStaticMeshComponent* S = Bilesen<UStaticMeshComponent>(A); S->SetStaticMesh(M); S->SetCollisionEnabled(ECollisionEnabled::NoCollision); S->SetCanEverAffectNavigation(false);
			const FQuat Q = FRotationMatrix::MakeFromXY(FVector(1, 0, 0), FVector(0, 0, bUst ? -1 : 1)).ToQuat(); S->SetRelativeLocationAndRotation(FVector(0, 0, bUst ? 10.8 : 13.6) - Q.RotateVector(FVector(-45.65, .5, 0)), Q);
		}
		A->SetActorLocationAndRotation(BavulYeri, FRotator(0, 90, 0));
	}
	static bool Tasinan() { for (const FKritik& E : D->Es) { if (E.bAlindi && !E.bKondu) { return true; } } return false; }
	static bool HepsiKondu() { for (const FKritik& E : D->Es) { if (!E.bKondu) { return false; } } return true; }
	/** Kapak menteseden doner gibi yerine oturur; icindekiler gorunmez olur. */
	static void BavulKapat()
	{
		D->bBavulKapandi = true; AActor* A = D->Bavul.Get(); if (!A) { return; } TArray<UStaticMeshComponent*> C; A->GetComponents(C); const FQuat Q = FRotationMatrix::MakeFromXY(FVector(1, 0, 0), FVector(0, 0, 1)).ToQuat();
		for (UStaticMeshComponent* S : C) { S->SetRelativeLocationAndRotation(FVector(0, 0, 13.6) - Q.RotateVector(FVector(-45.65, .5, 0)), Q); }
	}
	static void BavulTik(APlayerController* PC, float Dt)
	{
		if (!GEngine || !GEngine->GameViewport) { return; } if (!D->Bavul.IsValid()) { BavulKur(); } if (!D->bBavulKapandi && D->Dv.IsValid() && D->Dv->BavulKapali()) { BavulKapat(); } if (D->Mod != EMod::Kapali) { return; }
		AActor* A = D->Bavul.Get(); if (!A) { return; } FVector Goz; FRotator Bk; PC->GetPlayerViewPoint(Goz, Bk); const FVector On = Bk.Vector(), H = BavulYeri + FVector(0, 0, 8); const double Uz = FVector::Dist(Goz, H);
		const bool b = D->Elde < 0 && !D->bBavulKapandi && Uz < 260 && FMath::PointDistToLine(H, On, Goz) < 38 && ((H - Goz) | On) > 0; D->bBavulGorulur = b;
		if (b && !D->BavulIpucu) { D->BavulIpucu = SNew(SEtkilesimIpucu); GEngine->GameViewport->AddViewportWidgetContent(D->BavulIpucu.ToSharedRef(), 70); }
		if (!D->BavulIpucu) { return; }
		FBox2D Kt(ForceInit); TArray<UStaticMeshComponent*> C; A->GetComponents(C); const bool bKt = b && C.Num() && EtkilesimIpucuYardim::BilesenKutusu(PC, C[0], Kt); int32 X = 0, Y = 0; PC->GetViewportSize(X, Y);
		FString Ek; for (int32 i = 0; i < 4; ++i) { if (!D->Es[i].bKondu) { Ek += (Ek.IsEmpty() ? TEXT("") : TEXT(", ")); Ek += Tanim(i).Eksik; } } const bool bT = Tasinan();
		D->BavulIpucu->Ayarla(b, bKt, Kt, FVector2D(X, Y), TEXT("Kızların bavulu"), Ek.IsEmpty() ? FString(TEXT("Bavulu kapat")) : bT ? FString(TEXT("Yerine koy")) : TEXT("Eksik: ") + Ek, bT || Ek.IsEmpty() ? TEXT("F") : TEXT(""), Dt, Uz);
		if (!b && D->BavulIpucu->Sonmus()) { GEngine->GameViewport->RemoveViewportWidgetContent(D->BavulIpucu.ToSharedRef()); D->BavulIpucu.Reset(); }
	}
	/** Bavulun ici: saat ve ordek onde, fotograf yatik, battaniye katli. */
	static void BavulaYerlestir(int32 i)
	{
		static const FVector2D Yr[4] = { { 36, 22 }, { 36, -22 }, { 15, 20 }, { 16, -14 } }; FKritik& E = D->Es[i]; E.bKondu = true; AActor* A = KritikGovde(i); E.Bavulda = A; const UStaticMesh* M = KritikMesh(i);
		FTransform X = KritikDurus(i, FVector::ZeroVector, i == 0 ? 20 : 0); if (i == 1 || i == 2) { X.SetRotation((i == 1 ? FQuat(FVector(1, 0, 0), UE_HALF_PI) : FQuat(FVector(0, 1, 0), -UE_HALF_PI)) * X.GetRotation()); } if (i == 3) { X.SetScale3D(X.GetScale3D() * FVector(1, 1, .6)); }
		X.SetLocation(FVector::ZeroVector); const FBox K = M ? M->GetBoundingBox().TransformBy(X) : FBox(FVector::ZeroVector, FVector::ZeroVector); X.SetLocation(BavulYeri + FVector(Yr[i].X, Yr[i].Y, 3.2) - FVector(K.GetCenter().X, K.GetCenter().Y, K.Min.Z)); A->SetActorTransform(X);
		UE_LOG(LogTemp, Log, TEXT("Bavul: %s kondu"), Tanim(i).Ad); if (HepsiKondu()) { FSes S; S.Ad = TEXT("kiz_agla"); S.Siddet = .4f; S.Bas = 3.3f; S.Sure = 9; SesCal(S); }
	}
	static bool BavulaKoy(APawn* P) { if (!D->bBavulGorulur || !D->Dv.IsValid() || D->bBavulKapandi || (!Tasinan() && !HepsiKondu())) { return false; } D->Dv->Gonder(P, 300); return true; }
}

// ===================== Anahtar dolabi (Kamera odasi) =====================
// Kilitli her odanin bir gozu var; sifre o odanin kaydindaki saat (__.__). Goz acilmadan anahtar alinamaz.
namespace KasetNS
{
	static TAutoConsoleVariable<float> CVarDolapLamba(TEXT("mahzen.DolapLamba"), 60.f, TEXT("Anahtar dolabinin ustundeki lamba."));
	#define DolapYeri FVector(3012, 1445, 792)   // duvar yuzu; dolap -X'e bakar
	static const float GozEn = 24, GozBoy = 28, DolapDer = 11;
	static FString SlotAd(int32 i) { return D->Dv.IsValid() ? FString(FKarDagitim::OdaAdi(D->Dv->Dagitim().GozOda[i])) : FString(); }
	static bool SlotAcik(int32 i) { return D->Dv.IsValid() && D->Dv->GozAcik(i); }
	static FString BuyukHarf(FString S) { const TCHAR* const Kc = TEXT("iışğüöç"); const TCHAR* const By = TEXT("İIŞĞÜÖÇ"); for (TCHAR& C : S.GetCharArray()) { bool b = false; for (int32 i = 0; i < 7; ++i) { if (C == Kc[i]) { C = By[i]; b = true; break; } } if (!b) { C = FChar::ToUpper(C); } } return S; }
	static FString SifreYaz(const FString& G) { FString S; for (int32 i = 0; i < 4; ++i) { if (i == 2) { S += TEXT("."); } S += i < G.Len() ? G.Mid(i, 1) : FString(TEXT("_")); } return S; }
	static FVector GozOrta(int32 i) { return DolapYeri + FVector(-DolapDer, (i % 4 - 1.5) * (GozEn + 1), (i < 4 ? .5 : -.5) * (GozBoy + 1)); }
	static void DolapSes(const TCHAR* Ad, float Sd, float Pt) { if (USoundBase* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Audio/Harita/%s.%s"), Ad, Ad))) { UGameplayStatics::PlaySoundAtLocation(D->W.Get(), S, DolapYeri, Sd, Pt); } }

	/** Secilen odalarin kayit saatleri: her oyunda farkli, kayit sirasina gore artan, birbirinden ayri. */
	static void SaatKur(uint32 Tohum, const TArray<FKaset>& Hp, const TArray<FString>& Odalar)
	{
		FRandomStream Rs(Tohum * 104729 + 71); TArray<int32> Dk; while (Dk.Num() < Odalar.Num()) { Dk.AddUnique(Rs.RandRange(0, 419)); } Dk.Sort(); int32 n = 0; D->Saatler.Reset();
		for (const FKaset& K : Hp) { if (Odalar.Contains(K.Oda)) { const int32 T = 21 * 60 + Dk[n++]; D->Saatler.Add(K.Oda, FString::Printf(TEXT("%02d:%02d"), T / 60 % 24, T % 60)); } }
	}
	static FString Sifre(int32 i) { const FString* S = D->Saatler.Find(SlotAd(i)); return S ? S->Replace(TEXT(":"), TEXT("")) : FString(); }

	static UStaticMeshComponent* DolapKutu(AActor* A, USceneComponent* Ata, const FVector& Yer, const FVector& Boy, const TCHAR* Mt)
	{
		UStaticMeshComponent* S = NewObject<UStaticMeshComponent>(A); S->SetupAttachment(Ata); S->SetMobility(EComponentMobility::Movable); S->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"))); S->SetRelativeLocation(Yer); S->SetRelativeScale3D(Boy / 100);
		if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, Mt)) { S->SetMaterial(0, M); } S->SetCollisionEnabled(ECollisionEnabled::QueryOnly); S->SetCollisionResponseToAllChannels(ECR_Ignore); S->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block); S->SetCanEverAffectNavigation(false); S->SetReceivesDecals(false); S->RegisterComponent(); A->AddInstanceComponent(S); return S;
	}
	static UTextRenderComponent* DolapYazi(AActor* A, USceneComponent* Ata, const FVector& Yer, float Boy, const FString& Metin, FColor C)
	{
		UTextRenderComponent* Y = NewObject<UTextRenderComponent>(A); Y->SetupAttachment(Ata); Y->SetMobility(EComponentMobility::Movable); UFont* Fn = Metin.Contains(TEXT("_")) ? nullptr : LoadObject<UFont>(nullptr, TEXT("/Game/Mahzen/Karakol/F_KK_Tabela.F_KK_Tabela")); if (Fn) { Y->SetFont(Fn); Y->SetTextMaterial(LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/DefaultTextMaterialOpaque.DefaultTextMaterialOpaque"))); }
		Y->SetHorizontalAlignment(EHTA_Center); Y->SetVerticalAlignment(EVRTA_TextCenter); Y->SetRelativeLocationAndRotation(Yer, FRotator(0, 180, 0)); Y->SetTextRenderColor(C); Y->SetText(FText::FromString(Metin)); Y->SetWorldSize(Boy); Y->RegisterComponent(); A->AddInstanceComponent(Y);
		const double En = Y->GetTextLocalSize().Y, Izin = A->ActorHasTag(TEXT("baslik")) ? GozEn * 3 : GozEn - 5; if (En > Izin) { Y->SetWorldSize(Boy * Izin / En); } return Y;
	}
	static void DolapKur()
	{
		UWorld* W = D->W.Get();
		// 3) dolap
		const TCHAR* const Mt = TEXT("/Game/AmbientCG/Metal021/MI_Metal021.MI_Metal021"); const TCHAR* const Ky = TEXT("/Game/Mahzen/Karakol/MI_KK_G_Koyu.MI_KK_G_Koyu"); const TCHAR* const Kg = TEXT("/Game/Mahzen/Karakol/MI_KK_G_Kagit.MI_KK_G_Kagit");
		AActor* A = BosAktor(W); A->SetActorLocation(DolapYeri); D->Dolap = A; USceneComponent* Kok = A->GetRootComponent(); const float En = GozEn * 4 + 7, By = GozBoy * 2 + 5;
		DolapKutu(A, Kok, FVector(-.6, 0, 0), FVector(1.2, En, By), Ky); for (float s : { -1.f, 1.f }) { DolapKutu(A, Kok, FVector(-DolapDer * .5, s * (En * .5 - 1), 0), FVector(DolapDer, 2, By), Mt); DolapKutu(A, Kok, FVector(-DolapDer * .5, 0, s * (By * .5 - 1)), FVector(DolapDer, En, 2), Mt); } for (float y : { -1.f, 0.f, 1.f }) { DolapKutu(A, Kok, FVector(-DolapDer * .5, y * (GozEn + 1), 0), FVector(DolapDer, 1, By - 2), Mt); } DolapKutu(A, Kok, FVector(-DolapDer * .5, 0, 0), FVector(DolapDer, En - 2, 1), Mt); A->Tags.Add(TEXT("baslik"));
		DolapKutu(A, Kok, FVector(-.8, 0, By * .5 + 9), FVector(1.6, En, 13), Ky); DolapYazi(A, Kok, FVector(-1.9, 0, By * .5 + 11), 5.2f, TEXT("ANAHTAR DOLABI"), FColor(225, 214, 185)); DolapYazi(A, Kok, FVector(-1.9, 0, By * .5 + 5.4), 3.1f, TEXT("Şifre: olay kaydının saati"), FColor(200, 186, 150)); A->Tags.Reset();
		for (int32 i = 0; i < 8; ++i)
		{
			const FVector O = GozOrta(i) - DolapYeri; const float s = 1.f;
			DolapKutu(A, Kok, FVector(-3, O.Y, O.Z + 10), FVector(5, 1, 1), Ky);   // anahtar cengeli
			USceneComponent* M = NewObject<USceneComponent>(A); M->SetupAttachment(Kok); M->SetMobility(EComponentMobility::Movable); M->SetRelativeLocation(O + FVector(-.7, s * (GozEn * .5), 0)); M->RegisterComponent(); A->AddInstanceComponent(M); D->GozMentese[i] = M;
			const float Oy = -s * GozEn * .5; D->GozKapak[i] = DolapKutu(A, M, FVector(0, Oy, 0), FVector(1.2, GozEn - .6, GozBoy - .6), Mt);
			DolapKutu(A, M, FVector(-.8, Oy, 7.5), FVector(.5, GozEn - 3, 7), Kg); DolapYazi(A, M, FVector(-1.25, Oy, 7.5), 4.6, BuyukHarf(SlotAd(i)), FColor(22, 18, 14));
			DolapKutu(A, M, FVector(-1.2, Oy, -2.5), FVector(1.6, 18, 7.5), Ky); D->GozYazi[i] = DolapYazi(A, M, FVector(-2.2, Oy, -2.5), 5.4, TEXT("__.__"), FColor(235, 70, 45)); DolapKutu(A, M, FVector(-1.6, Oy - s * 9, -10), FVector(2.2, 1.4, 4), Ky);
		}
		UPointLightComponent* I = Bilesen<UPointLightComponent>(A); I->SetRelativeLocation(FVector(-52, 0, 44)); I->bUseInverseSquaredFalloff = false; I->LightFalloffExponent = 2; I->SetAttenuationRadius(150); I->SetCastShadows(false); I->SetLightColor(FLinearColor(1, .84f, .62f)); D->DolapIsik = I;
		for (int32 i = 0; i < 8; ++i) { UE_LOG(LogTemp, Log, TEXT("Dolap: goz %d %s sifre %s"), i, *SlotAd(i), *Sifre(i)); }
	}

	/** Sifre girisi: buyuk __.__ */
	class SDolapEkran : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SDolapEkran) {} SLATE_END_ARGS()
		void Construct(const FArguments&) { SetCanTick(false); }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(100, 100); }
		virtual bool SupportsKeyboardFocus() const override { return true; }
		virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent& E) override { if (E.GetEffectingButton() == EKeys::RightMouseButton) { DolapKapat(); return FReply::Handled(); } return FReply::Handled().SetUserFocus(AsShared()); }
		virtual FReply OnKeyDown(const FGeometry&, const FKeyEvent& E) override
		{
			static const FKey Ra[20] = { EKeys::Zero, EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine, EKeys::NumPadZero, EKeys::NumPadOne, EKeys::NumPadTwo, EKeys::NumPadThree, EKeys::NumPadFour, EKeys::NumPadFive, EKeys::NumPadSix, EKeys::NumPadSeven, EKeys::NumPadEight, EKeys::NumPadNine };
			const FKey K = E.GetKey(); if (!D || D->GozSecili < 0) { return FReply::Unhandled(); } for (int32 i = 0; i < 20; ++i) { if (K == Ra[i]) { if (!E.IsRepeat()) { DolapRakam(i % 10); } return FReply::Handled(); } }
			if (K == EKeys::BackSpace) { if (D->Girilen.IsEmpty()) { DolapKapat(); } else if (D->GirBekle <= 0) { D->Girilen.LeftChopInline(1); } return FReply::Handled(); }
			if (K == EKeys::F || K == EKeys::End) { if (!E.IsRepeat()) { DolapKapat(); } return FReply::Handled(); }
			return K == EKeys::Escape || K.IsModifierKey() || K == EKeys::F8 || K == EKeys::Tilde ? FReply::Unhandled() : FReply::Handled();
		}
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& O, int32 L, const FWidgetStyle&, bool) const override
		{
			if (!D || D->GozSecili < 0) { return L; } const FVector2D B = G.GetLocalSize(); const float Ol = B.Y / 1080.f; const bool bBek = D->GirBekle > 0, bDog = bBek && D->bGirDogru;
			FSlateDrawElement::MakeBox(O, ++L, G.ToPaintGeometry(FVector2f(B), FSlateLayoutTransform()), FCoreStyle::Get().GetBrush("WhiteBrush"), ESlateDrawEffect::None, FLinearColor(0, 0, 0, .9f));
			auto Yz = [&](const FString& S, double Y, float Bo, FLinearColor C, bool bMono, double Kx = 0)
			{
				const int32 Pt = FMath::Max(8, FMath::RoundToInt(Bo * Ol)); const FSlateFontInfo Fn = !bMono && D->Daktilo ? FSlateFontInfo(D->Daktilo.Get(), Pt) : FCoreStyle::GetDefaultFontStyle(bMono ? "Mono" : "Regular", Pt); const FVector2D P((B.X - FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(S, Fn).X) * .5 + Kx, B.Y * Y);
				for (int32 i = 0; i < 2; ++i) { FSlateDrawElement::MakeText(O, ++L, G.ToPaintGeometry(FVector2f(B), FSlateLayoutTransform(FVector2f(P + FVector2D(3, 3) * Ol * (1 - i)))), S, Fn, ESlateDrawEffect::None, i ? C : FLinearColor(0, 0, 0, .8f)); }
			};
			Yz(BuyukHarf(SlotAd(D->GozSecili)), .33, 40, FLinearColor(.86f, .8f, .66f, 1), false);
			Yz(SifreYaz(D->Girilen), .42, 110, bDog ? FLinearColor(.45f, .9f, .5f, 1) : bBek ? FLinearColor(.95f, .2f, .14f, 1) : FLinearColor(.92f, .9f, .82f, 1), true, bBek && !bDog ? FMath::Sin(D->GirBekle * 60) * 14 * Ol : 0);
			Yz(TEXT("Olay kaydının saatini gir"), .62, 22, FLinearColor(.62f, .58f, .48f, 1), false); Yz(TEXT("0-9: rakam      Backspace: sil      F: vazgeç"), .9, 15, FLinearColor(.5f, .47f, .4f, .9f), false); return L;
		}
	};
	static void DolapAcEkran(int32 i)
	{
		APlayerController* PC = D->W->GetFirstPlayerController(); if (!PC || D->DolapEkran) { return; } if (!D->Daktilo) { D->Daktilo.Reset(LoadObject<UFont>(nullptr, TEXT("/Game/Mahzen/UI/F_Mahzen.F_Mahzen"))); }
		D->GozSecili = i; D->Girilen.Reset(); D->GirBekle = 0; SAssignNew(D->DolapEkran, SDolapEkran).Visibility(EVisibility::Visible); GEngine->GameViewport->AddViewportWidgetContent(D->DolapEkran.ToSharedRef(), 88);
		PC->SetIgnoreMoveInput(true); PC->SetIgnoreLookInput(true); FInputModeUIOnly M; M.SetWidgetToFocus(D->DolapEkran); PC->SetInputMode(M);
	}
	static void DolapKapat()
	{
		if (!D || !D->DolapEkran) { return; } if (GEngine && GEngine->GameViewport) { GEngine->GameViewport->RemoveViewportWidgetContent(StaticCastSharedPtr<SWidget>(D->DolapEkran).ToSharedRef()); } D->DolapEkran.Reset(); D->GozSecili = -1;
		if (APlayerController* PC = D->W.IsValid() ? D->W->GetFirstPlayerController() : nullptr) { PC->SetIgnoreMoveInput(false); PC->SetIgnoreLookInput(false); PC->SetInputMode(FInputModeGameOnly()); }
	}
	static void DolapRakam(int32 r)
	{
		if (D->GirBekle > 0 || D->GozSecili < 0 || D->Girilen.Len() >= 4) { return; } D->Girilen.AppendInt(r); if (D->Girilen.Len() < 4) { return; }
		D->bGirDogru = D->Girilen == Sifre(D->GozSecili); D->GirBekle = D->bGirDogru ? .7f : .8f; UE_LOG(LogTemp, Log, TEXT("Dolap: %s <- %s %s"), *SlotAd(D->GozSecili), *D->Girilen, D->bGirDogru ? TEXT("DOGRU") : TEXT("YANLIS"));
		if (D->bGirDogru) { D->Yanlis = 0; if (D->Dv.IsValid()) { D->Dv->Gonder(D->W->GetFirstPlayerController()->GetPawn(), 200 + D->GozSecili); } return; }
		DolapSes(TEXT("Ort_KapiKilitli"), .6f, 1.2f);
		if (++D->Yanlis % 3 == 0)   // ucuncu yanlis: gurultu kizi buraya ceker
		{
			DolapSes(TEXT("Ort_MetalKapiKapat"), 1, .8f); if (D->Dv.IsValid()) { D->Dv->Gonder(D->W->GetFirstPlayerController()->GetPawn(), 320); } UE_LOG(LogTemp, Log, TEXT("Dolap: uc yanlis"));
		}
	}
	static void DolapTik(APlayerController* PC, float Dt)
	{
		if (!D->Dolap.IsValid()) { if (D->bDolapKuruldu) { return; } D->bDolapKuruldu = true; DolapKur(); }
		if (D->DolapIsik.IsValid()) { D->DolapIsik->SetIntensity(CVarDolapLamba.GetValueOnGameThread()); }
		if (D->GirBekle > 0) { D->GirBekle -= Dt; if (D->GirBekle <= 0) { D->GirBekle = 0; if (D->bGirDogru) { DolapKapat(); } else { D->Girilen.Reset(); } } }
		for (int32 i = 0; i < 8; ++i)
		{
			const bool bAc = SlotAcik(i), bKapakAc = bAc && !D->Dv->Alindi(EKarTur::Anahtar, i);   // anahtar alınınca kapak kapanır, yan gözleri örtmez
			D->GozAci[i] = FMath::FInterpConstantTo(D->GozAci[i], bKapakAc ? 1.f : 0.f, Dt, 1.6f); if (USceneComponent* M = D->GozMentese[i].Get()) { M->SetRelativeRotation(FRotator(0, -98 * FMath::SmoothStep(0.f, 1.f, D->GozAci[i]), 0)); }
			if (UTextRenderComponent* Y = D->GozYazi[i].Get()) { const FString S = SifreYaz(bAc ? Sifre(i) : D->GozSecili == i ? D->Girilen : FString()); if (Y->Text.ToString() != S) { Y->SetText(FText::FromString(S)); Y->SetTextRenderColor(bAc ? FColor(110, 230, 120) : FColor(235, 70, 45)); } }
			if (UStaticMeshComponent* K = D->GozKapak[i].Get()) { if (bAc && K->GetCollisionEnabled() != ECollisionEnabled::NoCollision) { K->SetCollisionEnabled(ECollisionEnabled::NoCollision); } }
		}
		if (!GEngine || !GEngine->GameViewport) { return; } FVector Goz; FRotator Bk; PC->GetPlayerViewPoint(Goz, Bk); const FVector On = Bk.Vector(); int32 g = -1; double Uz = 1e9;
		if (D->Mod == EMod::Kapali && !D->DolapEkran && D->Elde < 0) { for (int32 i = 0; i < 8; ++i) { const FVector P = GozOrta(i); const double u = FVector::Dist(Goz, P); if (SlotAcik(i) || u > 210 || ((P - Goz) | On) < 0 || Goz.X > P.X) { continue; } const double l = FMath::PointDistToLine(P, On, Goz); if (l < 15 && l < Uz) { g = i; Uz = l; } } }
		D->GozBakilan = g; if (g >= 0 && !D->DolapIpucu) { D->DolapIpucu = SNew(SEtkilesimIpucu); GEngine->GameViewport->AddViewportWidgetContent(D->DolapIpucu.ToSharedRef(), 70); }
		if (D->DolapIpucu)
		{
			FBox2D Kt(ForceInit); const bool bKt = g >= 0 && D->GozKapak[g].IsValid() && EtkilesimIpucuYardim::BilesenKutusu(PC, D->GozKapak[g].Get(), Kt); int32 X = 0, Y = 0; PC->GetViewportSize(X, Y);
			D->DolapIpucu->Ayarla(g >= 0, bKt, Kt, FVector2D(X, Y), g >= 0 ? SlotAd(g) + TEXT(" anahtarı") : FString(), TEXT("Şifreyi gir"), TEXT("F"), Dt, g >= 0 ? FVector::Dist(Goz, GozOrta(g)) : 0); if (g < 0 && D->DolapIpucu->Sonmus()) { GEngine->GameViewport->RemoveViewportWidgetContent(D->DolapIpucu.ToSharedRef()); D->DolapIpucu.Reset(); }
		}
	}
}

/** F: kritik esyayi alir; eldeyken cebe koyar; bavulda yerine koyar. Is yaptiysa true. */
bool KasetEsyaTusla(APawn* P)
{
	using namespace KasetNS; if (!P || !D || D->W.Get() != P->GetWorld() || D->Mod != EMod::Kapali) { return false; }
	if (D->GozSecili >= 0) { return true; } if (D->Elde < 0 && D->GozBakilan >= 0) { DolapAcEkran(D->GozBakilan); return true; }
	if (D->Elde >= 0) { if (D->EldeT > 1) { FKritik& E = D->Es[D->Elde]; SaatYaziSil(); UE_LOG(LogTemp, Log, TEXT("Esya: %s cebe kondu"), Tanim(D->Elde).Ad); E.bAlindi = true; D->Elde = -1; if (AActor* A = E.A.Get()) { A->Destroy(); } E.A.Reset(); D->EldeIsik.Reset(); } return true; }
	if (BavulaKoy(P)) { return true; } if (D->Gorulen < 0) { return false; }
	if (!D->Daktilo) { D->Daktilo.Reset(LoadObject<UFont>(nullptr, TEXT("/Game/Mahzen/UI/F_Mahzen.F_Mahzen"))); }
	D->Elde = D->Gorulen; D->EldeT = 0; D->Gorulen = -1; if (D->Elde == 0) { SAssignNew(D->SaatYazi, SSaatYazi).Visibility(EVisibility::HitTestInvisible); GEngine->GameViewport->AddViewportWidgetContent(D->SaatYazi.ToSharedRef(), 71); } UE_LOG(LogTemp, Log, TEXT("Esya: %s alindi"), Tanim(D->Elde).Ad); if (D->Dv.IsValid()) { D->Dv->Gonder(P, 100 + D->Dv->NesneNo(EKarTur::Esya, D->Elde)); } return true;
}

/** Kasetlerin gosterdigi esya yerleri: baska hicbir sey buralara konmaz. */
const TArray<FKasetIpucuYeri>& KasetIpuclari()
{
	static TArray<FKasetIpucuYeri> Y; static double Son = -1e9; const double Sm = FPlatformTime::Seconds(); if (!Y.Num() || Sm - Son > 20) { Son = Sm; Y.Reset(); TArray<KasetNS::FKaset> K; KasetNS::Oku(K); for (const KasetNS::FKaset& X : K) { if (X.Ipucu.Kim) { Y.Add({ X.Oda, X.Zemin + X.Ipucu.Yer, float(X.Ipucu.Yon) }); } } }
	return Y;
}
bool KasetYeriMi(const FVector& P) { return KasetIpuclari().ContainsByPredicate([&P](const FKasetIpucuYeri& V) { return FVector::Dist(V.Yer, P) < 25; }); }
FTransform KasetAnahtarYeri(int32 g) { using namespace KasetNS; return FTransform(FRotationMatrix::MakeFromYZ(FVector(0, 0, 1), FVector(-1, 0, 0)).ToQuat(), GozOrta(g) + FVector(DolapDer - 3.5, 0, -2), FVector(.42)); }
FString KasetSifre(int32 g) { return KasetNS::D ? KasetNS::Sifre(g) : FString(); }
void KasetIzle()
{
	using namespace KasetNS; if (!D || !D->Dv.IsValid() || D->Mod != EMod::Kapali) { return; } const FKarDagitim& G = D->Dv->Dagitim(); D->Secili.Reset(); D->bHepsi = false;
	for (int32 k = 0; k < 4; ++k) { if (D->Dv->Alindi(EKarTur::Kaset, k)) { D->Secili.Add(FKarDagitim::OdaAdi(G.IpucuOda[k])); D->Secili.Add(FKarDagitim::OdaAdi(G.UzucuOda[k])); } }
	if (D->Secili.Num()) { Ac(); }
}

void KasetTik(UWorld* W, float Dt)
{
	using namespace KasetNS;
	if (!W || !W->IsGameWorld() || !W->GetMapName().EndsWith(TEXT("Karakol"))) { return; }
	if (!D || D->W.Get() != W) { static bool bBagli = false; if (!bBagli) { bBagli = true; FWorldDelegates::OnWorldCleanup.AddStatic(&Birak); } delete D; D = new FDurum(); D->W = W; }
	APlayerController* PC = W->GetFirstPlayerController(); if (!PC || !PC->GetPawn()) { return; }
	const float Gd = FMath::Min(FApp::GetDeltaTime(), .1); D->Acik += Gd;
	if (!D->bSecildi) { if (!SecimYap(W)) { return; } } KritikTik(PC, Gd); BavulTik(PC, Gd); DolapTik(PC, Gd);
	if (D->Mod == EMod::Kapali)
	{
		if (!D->bOtoAcildi && D->Acik > 2.5f && CVarKasetAcilis.GetValueOnGameThread() != 0) { D->bOtoAcildi = true; D->bHepsi = true; Ac(); }
		return;
	}
	D->Bekle -= Gd; if (D->Bekle > 0) { return; }
	if (D->KareSira.Num())
	{
		const FIntPoint X = D->KareSira[0]; Cek(X.X, X.Y / 100.f, D->Buyuk.Get());
		const bool bVideo = D->KareSira.Num() > 200 || KareVideo(); KareVideo() = bVideo; if (++D->KareBekle < (bVideo && X.Y > 20 ? 1 : 3)) { return; } D->KareBekle = 0; D->KareSira.RemoveAt(0);
		if (bVideo)   // video cikisi: olcum yok, jpg
		{
			TArray<FColor> C; D->Buyuk->GameThread_GetRenderTargetResource()->ReadPixels(C); for (FColor& Q : C) { Q.A = 255; } TArray64<uint8> Jpg; FImageUtils::CompressImage(Jpg, TEXT("jpg"), FImageView(C.GetData(), D->Buyuk->SizeX, D->Buyuk->SizeY), 95);
			FFileHelper::SaveArrayToFile(Jpg, *(FPaths::ProjectSavedDir() / FString::Printf(TEXT("Karakol/video/kare/k%02d_%04d.jpg"), X.X + 1, X.Y))); if (!D->KareSira.Num()) { KareVideo() = false; UE_LOG(LogTemp, Log, TEXT("KasetVideo BITTI")); } return;
		}
		if (UPoseableMeshComponent* M = D->Kiz.M.Get()) { TArray<FVector> P; BulutAl(M, P, 1, -1, [](const FVector&) { return true; }); const double Zm = D->K[X.X].Zemin.Z; double A0 = 1e9, Kl0 = 1e9; const FVector Kc = M->GetComponentTransform().TransformPosition(D->Kiz.C[D->Kiz.Pelvis].GetLocation()); for (const FVector& V : P) { const FVector G = M->GetComponentTransform().TransformPosition(V); A0 = FMath::Min(A0, G.Z - Zm); if (FVector::Dist2D(G, Kc) < 14 && G.Z < Kc.Z + 5) { Kl0 = FMath::Min(Kl0, G.Z - Zm); } } UE_LOG(LogTemp, Log, TEXT("TEMAS %d %.1f | en alt %.1f | kalca alti %.1f |%s"), X.X + 1, X.Y / 100.f, A0, Kl0, *D->TemasYazi); }
		TArray<FColor> C; D->Buyuk->GameThread_GetRenderTargetResource()->ReadPixels(C); for (FColor& Q : C) { Q.A = 255; } TArray64<uint8> Png; FImageUtils::PNGCompressImageArray(D->Buyuk->SizeX, D->Buyuk->SizeY, C, Png);
		FFileHelper::SaveArrayToFile(Png, *(FPaths::ProjectSavedDir() / FString::Printf(TEXT("Karakol/kaset/k%02d_%04d.png"), X.X + 1, X.Y))); if (!D->KareSira.Num()) { UE_LOG(LogTemp, Log, TEXT("KasetKare BITTI")); } return;
	}
	if (D->Mod == EMod::Liste) { for (int32 i = 0; i < D->K.Num(); ++i) { if (!D->KucukHazir[i]) { Cek(i, D->K[i].KucukT, D->Kucuk[i].Get()); if (++D->KareBekle >= 2) { D->KareBekle = 0; D->KucukHazir[i] = true; } break; } } return; }
	FKaset& K = D->K[D->Sec]; const float Once = D->T; D->T = FMath::Min(D->T + Gd, K.Sure + 1); if (D->T >= K.Sure) { if (Once < K.Sure) { SesKes(); } return; }
	for (FSes& S : K.Ses) { if (!S.bCaldi && D->T >= S.T) { S.bCaldi = true; SesCal(S); } }
	D->KareBirikim += Gd; if (D->KareBirikim >= 1 / 15.f) { D->KareBirikim = FMath::Fmod(D->KareBirikim, 1 / 15.f); Cek(D->Sec, D->T, D->Buyuk.Get()); }
}

#if !UE_BUILD_SHIPPING
static FAutoConsoleCommandWithWorldAndArgs GDolapDene(TEXT("mahzen.DolapDene"), TEXT("Dolap testi: ac N | gir DDDD | kapat | yaz"), FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
{
	using namespace KasetNS; if (!D || !A.Num()) { return; }
	if (A[0] == TEXT("ac") && A.Num() > 1) { DolapAcEkran(FCString::Atoi(*A[1])); } else if (A[0] == TEXT("kapat")) { DolapKapat(); } else if (A[0] == TEXT("kaset")) { Kapat(); }
	else if (A[0] == TEXT("gir") && A.Num() > 1) { for (TCHAR C : A[1]) { DolapRakam(C - '0'); } }
	for (int32 i = 0; i < 8; ++i) { UE_LOG(LogTemp, Log, TEXT("DOLAP %d %s sifre %s acik %d bakilan %d yanlis %d"), i, *SlotAd(i), *Sifre(i), SlotAcik(i), D->GozBakilan, D->Yanlis); }
}));
#endif
