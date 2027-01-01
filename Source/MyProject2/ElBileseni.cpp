#include "ElBileseni.h"
#include "ElKlipVerisi.h"   // UAL/Mixamo kliplerinden çıkarılan parmak kıvrımı (Tools/Klip/el_klip_cikar.py)
#include "HAL/IConsoleManager.h"
#include "MhBeden.h"

#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "OyunDurumu.h"
#include "ReferenceSkeleton.h"

DEFINE_LOG_CATEGORY_STATIC(LogEl, Log, All);

namespace
{
	constexpr const TCHAR* GGovdeYolu = TEXT("/Game/MetaHumans/MH_Kiz/Body/SKM_MH_Kiz_BodyMesh.SKM_MH_Kiz_BodyMesh");
	// MetaHuman bileşen uzayında göz konumu (ref poz): baş kemiği (0,1,158) + göz payı.
	FVector GGozComp(0.0, 10.0, 164.0);   // Kur() Remy için baş kemiğinden yeniden hesaplar
	constexpr const TCHAR* GRemyYolu = TEXT("/Game/Karakter/remy_idle.remy_idle");   // Mixamo Remy: oyuncunun kolu (varsa MetaHuman yerine)

	FQuat TabanQuat(const FVector& Ileri, const FVector& Avuc)
	{
		const FVector X = Ileri.GetSafeNormal();
		FVector Z = (Avuc - X * FVector::DotProduct(Avuc, X)).GetSafeNormal();
		if (Z.IsNearlyZero())
		{
			Z = FVector::UpVector;
		}
		return FRotationMatrix::MakeFromXZ(X, Z).ToQuat();
	}

	float Yumusak(float T)
	{
		T = FMath::Clamp(T, 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}

	TArray<FTransform> GRefComp;   // yalnız Kur sırasında
}

UElBileseni::UElBileseni()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;   // kamera ve fener yayı güncellendikten sonra
}

UElBileseni* UElBileseni::Bul(const APawn* Pawn)
{
	return Pawn ? Pawn->FindComponentByClass<UElBileseni>() : nullptr;
}

bool UElBileseni::FenerAcik(const APawn* Pawn)
{
	const UElBileseni* E = Bul(Pawn);
	return E && E->Isik && E->Isik->IsVisible() && E->Isik->Intensity > 100.f;
}

UElBileseni* UElBileseni::Garanti(APawn* Pawn)
{
	if (!Pawn || !Pawn->IsLocallyControlled() || !Pawn->GetWorld() || Pawn->GetNetMode() == NM_DedicatedServer)
	{
		return nullptr;
	}
	if (UElBileseni* Var = Bul(Pawn))
	{
		return Var;
	}
	UElBileseni* C = NewObject<UElBileseni>(Pawn, TEXT("ElBileseni"));
	C->RegisterComponent();
	return C;
}

void UElBileseni::EndPlay(const EEndPlayReason::Type Sebep)
{
	if (Mesh)
	{
		Mesh->DestroyComponent();
		Mesh = nullptr;
	}
	if (DolguIsigi)
	{
		DolguIsigi->DestroyComponent();
		DolguIsigi = nullptr;
	}
	Super::EndPlay(Sebep);
}

void UElBileseni::BeginPlay()
{
	Super::BeginPlay();
	bHazir = Kur();
	if (!bHazir)
	{
		UE_LOG(LogEl, Warning, TEXT("ElBileseni: kurulamadi (kamera ya da MetaHuman govdesi yok), eller gosterilmeyecek."));
		SetComponentTickEnabled(false);
	}
}

// ---- kurulum ---------------------------------------------------------------------------

bool UElBileseni::Kur()
{
	APawn* P = Cast<APawn>(GetOwner());
	if (!P)
	{
		return false;
	}
	Kamera = P->FindComponentByClass<UCameraComponent>();
	if (!Kamera)
	{
		return false;
	}
	for (UActorComponent* C : P->GetComponents())
	{
		if (UStaticMeshComponent* S = Cast<UStaticMeshComponent>(C))
		{
			if (S->GetName().StartsWith(TEXT("QuantumFlashlight")))
			{
				Fener = S;
			}
		}
		else if (USpotLightComponent* L = Cast<USpotLightComponent>(C))
		{
			if (L->GetName().StartsWith(TEXT("QuantumSpotLight")))
			{
				Isik = L;
			}
		}
	}

	FenerAyariUygula();

	USkeletalMesh* SM = LoadObject<USkeletalMesh>(nullptr, GRemyYolu);
	bMixamo = SM != nullptr;
	if (!SM) { SM = LoadObject<USkeletalMesh>(nullptr, GGovdeYolu); }
	if (!SM)
	{
		return false;
	}
	if (bMixamo)
	{
		// Remy ~374 birim boyunda içe aktarıldı: kol uzunluğu MetaHuman'la eşleşsin diye ölçek. Göz, baş kemiğinin ref konumundan.
		MeshOlcegi = 0.48f;
		DolguSiddeti = 0.f;   // sol kol gövdenin dolgu ışığıyla (MhBeden) aydınlanır; ikinci dolgu yakın mesafede beyaza patlatıyordu
		const FReferenceSkeleton& R0 = SM->GetRefSkeleton();
		const TArray<FTransform>& P0 = R0.GetRefBonePose();
		int32 Bas = R0.FindBoneIndex(FName(TEXT("Head")));
		if (Bas != INDEX_NONE)
		{
			FTransform T = P0[Bas];
			for (int32 e = R0.GetParentIndex(Bas); e != INDEX_NONE; e = R0.GetParentIndex(e)) { T = T * P0[e]; }
			GGozComp = T.GetLocation() + FVector(0.0, 9.0 / MeshOlcegi, 6.0 / MeshOlcegi);
		}
	}

	Mesh = NewObject<UElPoseableMesh>(P, TEXT("ElMesh"));
	Mesh->SetSkinnedAssetAndUpdate(SM);
	Mesh->SetCastShadow(false);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->SetupAttachment(Kamera);
	// Aydınlatma kanalı 1: yalnız ellere ışık veren zayıf dolgu ışığı (karanlık odada eller siyah kalmasın); kanal 0 sahne ışıkları (fener dahil).
	Mesh->LightingChannels.bChannel0 = false;   // fener ışığı elleri patlatıyordu (yakın mesafe): eller yalnız kanal 1 dolgu ışığıyla aydınlanır, parlaklık mahzen.el.dolgu ile ayarlanır
	Mesh->LightingChannels.bChannel1 = true;
	Mesh->RegisterComponent();   // (FirstPersonPrimitiveType denendi: bu projenin kamerasında hiç çizilmedi, kullanılmıyor)
	YerlesimiUygula();

	DolguIsigi = NewObject<UPointLightComponent>(P, TEXT("ElDolguIsigi"));
	DolguIsigi->SetupAttachment(Kamera);
	DolguIsigi->SetMobility(EComponentMobility::Movable);   // Stationary ışığın şiddeti çalışma anında yazılamaz (0 kalıyordu)
	DolguIsigi->SetIntensityUnits(ELightUnits::Candelas);
	DolguIsigi->SetIntensity(DolguSiddeti);
	DolguIsigi->SetAttenuationRadius(110.f);
	DolguIsigi->SetLightColor(FLinearColor(1.f, 0.82f, 0.65f));
	DolguIsigi->SetCastShadows(false);
	DolguIsigi->SetRelativeLocation(FVector(10.0, 0.0, -14.0));
	DolguIsigi->LightingChannels.bChannel0 = false;
	DolguIsigi->LightingChannels.bChannel1 = true;
	DolguIsigi->RegisterComponent();

	// Referans poz: bileşen uzayı dönüşümleri.
	const FReferenceSkeleton& RS = SM->GetRefSkeleton();
	const TArray<FTransform>& Poz = RS.GetRefBonePose();
	GRefComp.SetNum(Poz.Num());
	for (int32 i = 0; i < Poz.Num(); ++i)
	{
		const int32 Ebv = RS.GetParentIndex(i);
		GRefComp[i] = (Ebv == INDEX_NONE) ? Poz[i] : Poz[i] * GRefComp[Ebv];
	}

	// Gövde, bacak ve baş gizlenir; yalnız kollar ve eller görünür.
	// ESKİ YÖNTEM (HideBone) KOLLARI DA GİZLİYORDU: UE'de gizli kemiğin çocukları BVS_HiddenByParent olur (SkinnedMeshComponent.cpp),
	// kollar spine_05'in çocuğu → hiç çizilmiyordu. Yeni yöntem: pelvis'i neredeyse sıfıra ölçekle (altındaki her şey — bacak, gövde, boyun, baş —
	// büzülür), köprücük kemiklerini ise referans konumlarına geri taşı (yerel dönüşümü ebeveynin ölçeğine göre yeniden hesapla).
	{
		const int32 Pelvis = RS.FindBoneIndex(FName(bMixamo ? TEXT("Hips") : TEXT("pelvis")));
		if (Pelvis != INDEX_NONE)
		{
			const double Kucuk = 0.001;
			TArray<FTransform> Yeni;
			Yeni.SetNum(RS.GetNum());
			for (int32 i = 0; i < RS.GetNum(); ++i)
			{
				FTransform Yerel = Poz[i];
				if (i == Pelvis)
				{
					Yerel.SetScale3D(Yerel.GetScale3D() * Kucuk);
					Mesh->YerelYaz(i, Yerel);
				}
				const int32 Ebv = RS.GetParentIndex(i);
				Yeni[i] = (Ebv == INDEX_NONE) ? Yerel : Yerel * Yeni[Ebv];
			}
			// Remy: sağ kol yalnız kullanma animasyonunda çizilir (SagKolGizle); diğer zaman gövdenin kendi kolu (MhBeden).
			const TCHAR* Koprucuklar[2] = { bMixamo ? TEXT("LeftShoulder") : TEXT("clavicle_l"), bMixamo ? TEXT("RightShoulder") : TEXT("clavicle_r") };
			for (const TCHAR* Ad : Koprucuklar)
			{
				const int32 Clav = RS.FindBoneIndex(FName(Ad));
				const int32 Ebv = Clav != INDEX_NONE ? RS.GetParentIndex(Clav) : INDEX_NONE;
				if (Clav != INDEX_NONE && Ebv != INDEX_NONE)
				{
					Mesh->YerelYaz(Clav, GRefComp[Clav].GetRelativeTransform(Yeni[Ebv]));
				}
			}
		}
	}

	KolKur(Sag, true);
	KolKur(Sol, false);
	SagKolGizle();
	GRefComp.Reset();

	UE_LOG(LogEl, Log, TEXT("ElBileseni: kuruldu (sag kol L1=%.1f L2=%.1f, fener=%s)"), Sag.L1, Sag.L2, Fener ? TEXT("var") : TEXT("yok"));
	return (bMixamo || Sag.Upper != INDEX_NONE) && Sol.Upper != INDEX_NONE;
}

void UElBileseni::FenerAyariUygula()
{
	// Fenerin parlama/yansıma şikâyeti: speküler katkıyı kıs (yakın metal/ıslak yüzeyler beyaza boğulmasın).
	if (Isik)
	{
		Isik->SpecularScale = FenerSpekuler;
		Isik->MarkRenderStateDirty();
	}
}

void UElBileseni::DolguUygula()
{
	if (DolguIsigi)
	{
		DolguIsigi->SetIntensity(DolguSiddeti);
	}
}

void UElBileseni::YerlesimiUygula()
{
	if (!Mesh)
	{
		return;
	}
	// Mesh'in yüzü +Y; kamera uzayında +X'e bakması için yaw -90. Göz noktası kameraya oturur.
	Mesh->SetRelativeRotation(FRotator(0.0, -90.0, 0.0));
	Mesh->SetRelativeScale3D(FVector(MeshOlcegi));
	MeshBaz = KameraGoreGeri - FVector(GGozComp.Y * MeshOlcegi, 0.0, GGozComp.Z * MeshOlcegi);
	Mesh->SetRelativeLocation(MeshBaz + (Kamera ? Kamera->GetComponentTransform().InverseTransformVectorNoScale(OmuzKayma) : FVector::ZeroVector));
}

void UElBileseni::KolKur(FKol& K, bool bSag)
{
	K.bSag = bSag;
	USkeletalMesh* SM = Cast<USkeletalMesh>(Mesh->GetSkinnedAsset());
	if (!SM)
	{
		return;
	}
	const FReferenceSkeleton& RS = SM->GetRefSkeleton();
	const TArray<FTransform>& Poz = RS.GetRefBonePose();
	const FString Son = bSag ? TEXT("_r") : TEXT("_l");
	auto Bul = [&](const FString& Ad) -> int32
	{
		if (!bMixamo) { return RS.FindBoneIndex(FName(*(Ad + Son))); }
		// Mixamo adları: RightShoulder/RightArm/RightForeArm/RightHand, parmak: RightHandIndex1..3 (metacarpal yok)
		const FString On = bSag ? TEXT("Right") : TEXT("Left");
		if (Ad == TEXT("clavicle")) { return RS.FindBoneIndex(FName(*(On + TEXT("Shoulder")))); }
		if (Ad == TEXT("upperarm")) { return RS.FindBoneIndex(FName(*(On + TEXT("Arm")))); }
		if (Ad == TEXT("lowerarm")) { return RS.FindBoneIndex(FName(*(On + TEXT("ForeArm")))); }
		if (Ad == TEXT("hand")) { return RS.FindBoneIndex(FName(*(On + TEXT("Hand")))); }
		FString Parca, Sayi;
		if (Ad.Split(TEXT("_"), &Parca, &Sayi) && !Sayi.StartsWith(TEXT("meta")))
		{
			Parca[0] = FChar::ToUpper(Parca[0]);
			return RS.FindBoneIndex(FName(*(On + TEXT("Hand") + Parca + FString::FromInt(FCString::Atoi(*Sayi)))));
		}
		return static_cast<int32>(INDEX_NONE);
	};

	K.Clav = Bul(TEXT("clavicle"));
	K.Upper = Bul(TEXT("upperarm"));
	K.Lower = Bul(TEXT("lowerarm"));
	K.Hand = Bul(TEXT("hand"));
	if (K.Upper == INDEX_NONE || K.Lower == INDEX_NONE || K.Hand == INDEX_NONE || K.Clav == INDEX_NONE)
	{
		UE_LOG(LogEl, Warning, TEXT("ElBileseni: kol kemikleri bulunamadi (%s)"), *Son);
		K.Upper = INDEX_NONE;
		return;
	}

	K.RefClav = GRefComp[K.Clav];
	K.RefYerelUpper = Poz[K.Upper];
	K.RefYerelLower = Poz[K.Lower];
	K.RefYerelHand = Poz[K.Hand];
	K.RefRotUpper = GRefComp[K.Upper].GetRotation();
	K.RefRotLower = GRefComp[K.Lower].GetRotation();
	K.RefRotHand = GRefComp[K.Hand].GetRotation();
	K.Omuz = GRefComp[K.Upper].GetLocation();
	K.DirsekRef = GRefComp[K.Lower].GetLocation();
	K.BilekRef = GRefComp[K.Hand].GetLocation();
	K.L1 = FVector::Dist(K.Omuz, K.DirsekRef);
	K.L2 = FVector::Dist(K.DirsekRef, K.BilekRef);
	K.Pole = FVector(bSag ? -0.6 : 0.6, -0.3, -0.7).GetSafeNormal();

	{
		const int32 I3 = Bul(TEXT("index_03"));
		const int32 M1 = Bul(TEXT("middle_01"));
		if (I3 != INDEX_NONE) { K.IndexUzun = FVector::Dist(GRefComp[I3].GetLocation(), K.BilekRef) + 1.2f; }
		if (M1 != INDEX_NONE) { K.OrtaTaban = FVector::Dist(GRefComp[M1].GetLocation(), K.BilekRef); }
	}

	// Avuç içi: işaret ve serçe taban eklemlerinin düzleminin normali, gövde ortasına (içe) bakan yön.
	const int32 Isaret = Bul(TEXT("index_01"));
	const int32 Serce = Bul(TEXT("pinky_01"));
	const int32 Orta = Bul(TEXT("middle_01"));
	FVector N = FVector::CrossProduct(GRefComp[Isaret].GetLocation() - K.BilekRef, GRefComp[Serce].GetLocation() - K.BilekRef).GetSafeNormal();
	const FVector Ic = bMixamo ? FVector(0.0, 0.0, -1.0) : FVector(bSag ? 1.0 : -1.0, 0.0, 0.0);
	if (FVector::DotProduct(N, Ic) < 0.0)
	{
		N = -N;
	}
	K.Ileri0 = (GRefComp[Orta].GetLocation() - K.BilekRef).GetSafeNormal();
	K.Avuc0 = (N - K.Ileri0 * FVector::DotProduct(N, K.Ileri0)).GetSafeNormal();

	// Parmaklar. Bükülme ekseni: avuç içine doğru en çok hareket ettiren yerel eksen (deneme).
	const FVector Adaylar[6] = { FVector::ForwardVector, FVector::BackwardVector, FVector::RightVector, FVector::LeftVector, FVector::UpVector, FVector::DownVector };
	const TCHAR* Adlar[5] = { TEXT("index"), TEXT("middle"), TEXT("ring"), TEXT("pinky"), TEXT("thumb") };
	for (int32 t = 0; t < 5; ++t)
	{
		FParmak F;
		F.Tur = t;
		F.Idx[0] = (t == 4) ? INDEX_NONE : Bul(FString(Adlar[t]) + TEXT("_metacarpal"));
		for (int32 j = 1; j <= 3; ++j)
		{
			F.Idx[j] = Bul(FString::Printf(TEXT("%s_0%d"), Adlar[t], j));
		}
		if (F.Idx[1] == INDEX_NONE || F.Idx[2] == INDEX_NONE || F.Idx[3] == INDEX_NONE)
		{
			continue;
		}
		for (int32 j = 0; j < 4; ++j)
		{
			if (F.Idx[j] != INDEX_NONE)
			{
				F.RefYerel[j] = Poz[F.Idx[j]];
			}
		}
		for (int32 j = 1; j <= 2; ++j)
		{
			const FVector V = F.RefYerel[j + 1].GetTranslation();
			const FQuat RK = GRefComp[F.Idx[j]].GetRotation();
			double EnIyi = -1e9;
			for (const FVector& A : Adaylar)
			{
				const FVector V2 = FQuat(A, FMath::DegreesToRadians(30.0)).RotateVector(V);
				const double Skor = FVector::DotProduct(RK.RotateVector(V2 - V), N);
				if (Skor > EnIyi)
				{
					EnIyi = Skor;
					F.Eksen[j] = A;
				}
			}
		}
		F.Eksen[3] = F.Eksen[2];
		if (t == 4)
		{
			// Başparmak kök yönlerinden biriyle değil, avuca VE işaret parmağının altına doğru kapanır (nesneyi karşıdan kavrar).
			const FVector Yan = (GRefComp[Isaret].GetLocation() - GRefComp[Serce].GetLocation()).GetSafeNormal();
			const FVector Hdf = (N * 0.85 - Yan * 0.55).GetSafeNormal();
			for (int32 j = 1; j <= 3; ++j)
			{
				const FQuat RK = GRefComp[F.Idx[j]].GetRotation();
				const FVector V = RK.RotateVector(F.RefYerel[FMath::Min(j + 1, 3)].GetTranslation()).GetSafeNormal();
				F.Eksen[j] = RK.UnrotateVector(FVector::CrossProduct(V, Hdf).GetSafeNormal());
			}
		}
		K.Parmaklar.Add(F);
	}
	UE_LOG(LogEl, Log, TEXT("ElBileseni: %s kol hazir, %d parmak, avuc=(%.2f,%.2f,%.2f)"), bSag ? TEXT("sag") : TEXT("sol"), K.Parmaklar.Num(), N.X, N.Y, N.Z);
}

// ---- hesap -----------------------------------------------------------------------------

namespace
{
	// GEÇİCİ (25.11): 1 iken kollar/eller kadrajdan gizli (kullanıcı isteği). Geri getirmek için 0.
	TAutoConsoleVariable<int32> CVarElleriGizle(TEXT("mahzen.ElleriGizle"), 1, TEXT("1: el/kol modeli kadrajdan gizli, 0: gorunur."));
	TAutoConsoleVariable<int32> CVarElKlip(TEXT("mahzen.el.klip"), 1, TEXT("1: etkilesim parmak kivrimlari hazir klip verisinden (UAL/Mixamo), 0: sabit pozlar."));

	TAutoConsoleVariable<int32> CVarElKlipKonum(TEXT("mahzen.el.klipKonum"), 1, TEXT("1: etkilesimde bilek yolu Mixamo klibinden (yay/varis/geri cekilis), 0: sade IK yayi."));

	/** Bilek yolu: klibin f anindaki bilek konumunun temas anina gore farki (cm; ileri, sag, yukari). bAynala: klip sag el, sol el icin sag bileseni cevir. */
	bool KlipBilekFarki(EElPozu P, float F, float& Ileri, float& Sag, float& Yukari, float& TemasOrani, bool& bSagKlip)
	{
		const TCHAR* Ad = P == EElPozu::Al ? TEXT("Al") : P == EElPozu::Bas ? TEXT("Bas") : P == EElPozu::Tut ? TEXT("Tut") : P == EElPozu::Itme ? TEXT("Itme") : nullptr;
		if (!Ad)
		{
			return false;
		}
		for (const FElKlip& K : GElKlipleri)
		{
			if (K.bBilekVar && K.BilekKareler && K.Adet > 1 && FCString::Strcmp(K.Ad, Ad) == 0)
			{
				const float Konum = FMath::Clamp(F, 0.f, 1.f) * (K.Adet - 1);
				const int32 A = FMath::Clamp(FMath::FloorToInt(Konum), 0, K.Adet - 2);
				const float Oran = Konum - A;
				const FElKlipKare& Ref = K.BilekKareler[K.BilekTemas];
				float V[3];
				for (int32 i = 0; i < 3; ++i)
				{
					V[i] = FMath::Lerp(K.BilekKareler[A].Bilek[i], K.BilekKareler[A + 1].Bilek[i], Oran) - Ref.Bilek[i];
				}
				Ileri = V[0]; Sag = V[1]; Yukari = V[2];
				TemasOrani = static_cast<float>(K.BilekTemas) / (K.Adet - 1);
				bSagKlip = K.bBilekSag;
				return true;
			}
		}
		return false;
	}

	/** Klip verisinden f (0..1 klip zamani) anındaki parmak kıvrımları. Poz adı ElKlipVerisi.h'de varsa true. */
	bool KlipKivrim(EElPozu P, float F, float Cikti[5], float& TemasOrani)
	{
		const TCHAR* Ad = P == EElPozu::Al ? TEXT("Al") : P == EElPozu::Bas ? TEXT("Bas") : P == EElPozu::Tut ? TEXT("Tut") : P == EElPozu::Itme ? TEXT("Itme") : nullptr;
		if (!Ad)
		{
			return false;
		}
		for (const FElKlip& K : GElKlipleri)
		{
			if (FCString::Strcmp(K.Ad, Ad) == 0 && K.Adet > 1)
			{
				const float Konum = FMath::Clamp(F, 0.f, 1.f) * (K.Adet - 1);
				const int32 A = FMath::Clamp(FMath::FloorToInt(Konum), 0, K.Adet - 2);
				const float Oran = Konum - A;
				for (int32 i = 0; i < 5; ++i)
				{
					Cikti[i] = FMath::Lerp(K.Kareler[A].Kivrim[i], K.Kareler[A + 1].Kivrim[i], Oran);
				}
				TemasOrani = static_cast<float>(K.Temas) / (K.Adet - 1);
				return true;
			}
		}
		return false;
	}
}

void UElBileseni::PozuAl(EElPozu P, float C[5])
{
	switch (P)
	{
	case EElPozu::Fener: { const float V[5] = { 0.95f, 1.f, 1.f, 1.f, 0.55f }; FMemory::Memcpy(C, V, sizeof(V)); break; }
	case EElPozu::Tut:   { const float V[5] = { 0.95f, 1.f, 1.f, 1.f, 0.7f }; FMemory::Memcpy(C, V, sizeof(V)); break; }
	case EElPozu::Itme:  { const float V[5] = { 0.f, 0.f, 0.f, 0.f, 0.f }; FMemory::Memcpy(C, V, sizeof(V)); break; }
	case EElPozu::Bas:   { const float V[5] = { 0.f, 1.f, 1.f, 1.f, 0.6f }; FMemory::Memcpy(C, V, sizeof(V)); break; }
	case EElPozu::Al:    { const float V[5] = { 0.8f, 0.85f, 0.88f, 0.9f, 0.6f }; FMemory::Memcpy(C, V, sizeof(V)); break; }
	default:             { const float V[5] = { 0.4f, 0.45f, 0.5f, 0.55f, 0.3f }; FMemory::Memcpy(C, V, sizeof(V)); break; }
	}
}

FVector UElBileseni::DunyaKonumdan(const FVector& D) const
{
	return Mesh->GetComponentTransform().InverseTransformPosition(D);
}

FVector UElBileseni::DunyaYondenComp(const FVector& D) const
{
	return Mesh->GetComponentTransform().InverseTransformVectorNoScale(D);
}

FVector UElBileseni::KameraYerel(const FVector& K) const
{
	return Kamera->GetComponentTransform().TransformPositionNoScale(K);
}

FVector UElBileseni::KameraYon(const FVector& K) const
{
	return Kamera->GetComponentTransform().TransformVectorNoScale(K);
}

void UElBileseni::KolCoz(FKol& K, const FVector& BilekComp, const FVector& IleriComp, const FVector& AvucComp, const float Hedef[5], float DeltaTime)
{
	if (K.Upper == INDEX_NONE || !Mesh)
	{
		return;
	}

	// --- iki kemikli IK (bileşen uzayı) ---
	const FVector S = K.Omuz;
	FVector V = BilekComp - S;
	double D = V.Size();
	const FVector Yon = D > KINDA_SMALL_NUMBER ? V / D : FVector::ForwardVector;
	D = FMath::Clamp(D, FMath::Abs(K.L1 - K.L2) + 0.5, K.L1 + K.L2 - 0.05);
	const double A = (K.L1 * K.L1 - K.L2 * K.L2 + D * D) / (2.0 * D);
	const double H = FMath::Sqrt(FMath::Max(0.0, K.L1 * K.L1 - A * A));
	FVector Pd = K.Pole - Yon * FVector::DotProduct(K.Pole, Yon);
	Pd = Pd.GetSafeNormal();
	if (Pd.IsNearlyZero())
	{
		Pd = FVector::DownVector;
	}
	const FVector Dirsek = S + Yon * A + Pd * H;
	const FVector Bilek = S + Yon * D;
	K.HedefBilek = Bilek;
	K.Dirsek = Dirsek;

	const FVector Ref1 = (K.DirsekRef - S).GetSafeNormal();
	const FVector Yeni1 = (Dirsek - S).GetSafeNormal();
	const FQuat Q1 = FQuat::FindBetweenNormals(Ref1, Yeni1);
	const FQuat Qu = Q1 * K.RefRotUpper;

	const FVector Ref2 = (K.BilekRef - K.DirsekRef).GetSafeNormal();
	const FVector Yeni2 = (Bilek - Dirsek).GetSafeNormal();
	const FQuat Q2 = FQuat::FindBetweenNormals(Q1.RotateVector(Ref2), Yeni2);
	const FQuat Ql = Q2 * Q1 * K.RefRotLower;

	// el yönelimi: referans (ileri, avuç) çerçevesinden istenen çerçeveye
	const FQuat Bd = TabanQuat(IleriComp, AvucComp);
	const FQuat B0 = TabanQuat(K.Ileri0, K.Avuc0);
	const FQuat Qh = Bd * B0.Inverse() * K.RefRotHand;

	// --- yerel dönüşümler ---
	const FTransform Tu(Qu, S);
	Mesh->YerelYaz(K.Upper, FTransform(K.RefClav.GetRotation().Inverse() * Qu, K.RefYerelUpper.GetTranslation(), K.RefYerelUpper.GetScale3D()));
	const FTransform Tl(Ql, Tu.TransformPosition(K.RefYerelLower.GetTranslation()));
	Mesh->YerelYaz(K.Lower, FTransform(Qu.Inverse() * Ql, K.RefYerelLower.GetTranslation(), K.RefYerelLower.GetScale3D()));
	const FTransform Th(Qh, Tl.TransformPosition(K.RefYerelHand.GetTranslation()));
	Mesh->YerelYaz(K.Hand, FTransform(Ql.Inverse() * Qh, K.RefYerelHand.GetTranslation(), K.RefYerelHand.GetScale3D()));
	K.HandComp = Th;

	// --- parmaklar ---
	for (int32 i = 0; i < 5; ++i)
	{
		K.Kivrim[i] = FMath::FInterpTo(K.Kivrim[i], Hedef[i], DeltaTime, 12.f);
	}
	static const float Aci[2][3] = { { 70.f, 85.f, 55.f }, { 45.f, 50.f, 45.f } };   // 01, 02, 03 (derece, tam kıvrımda)
	FVector Uclar[5] = { FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector };
	for (const FParmak& F : K.Parmaklar)
	{
		FTransform Ebeveyn = Th;
		for (int32 j = 0; j < 4; ++j)
		{
			if (F.Idx[j] == INDEX_NONE)
			{
				continue;
			}
			FTransform Yerel = F.RefYerel[j];
			if (j >= 1)
			{
				const double Teta = FMath::DegreesToRadians(Aci[F.Tur == 4 ? 1 : 0][j - 1] * K.Kivrim[F.Tur]);
				Yerel.SetRotation(F.RefYerel[j].GetRotation() * FQuat(F.Eksen[j], Teta));
				Mesh->YerelYaz(F.Idx[j], Yerel);
			}
			Ebeveyn = Yerel * Ebeveyn;
		}
		Uclar[F.Tur] = Ebeveyn.TransformPosition(F.RefYerel[3].GetTranslation() * 0.8);   // son boğumun ucu (yaklaşık)
	}
	K.TutamYerel = Th.InverseTransformPosition((Uclar[0] + Uclar[4]) * 0.5);
}

void UElBileseni::FenerHedefi(FVector& Bilek, FVector& Ileri, FVector& Avuc) const
{
	const FVector R = Kamera->GetRightVector();
	const FVector U = Kamera->GetUpVector();
	const FVector Fw = Kamera->GetForwardVector();

	// Parmak yönü: sola (hafif ileri-yukarı); avuç yukarı bakar → sap altından kavranır, parmaklar sapın etrafını sarar.
	Ileri = (-R * 0.95 + Fw * 0.2 + U * 0.1).GetSafeNormal();
	Avuc = (U - Ileri * FVector::DotProduct(U, Ileri)).GetSafeNormal();

	FVector G;
	if (Fener)
	{
		const FVector Eksen = (Isik ? Isik->GetForwardVector() : Fener->GetForwardVector()).GetSafeNormal();
		const FBoxSphereBounds B = Fener->Bounds;
		const double Boy = 2.0 * (FMath::Abs(Eksen.X) * B.BoxExtent.X + FMath::Abs(Eksen.Y) * B.BoxExtent.Y + FMath::Abs(Eksen.Z) * B.BoxExtent.Z);
		G = B.Origin - Eksen * (Boy * 0.18);
	}
	else
	{
		G = KameraYerel(FVector(30.0, 12.0, -14.0));
	}
	const FVector AvucMerkezi = G - Avuc * 3.0;
	Bilek = AvucMerkezi - Ileri * (4.5 * MeshOlcegi);
}

void UElBileseni::SolHedef(float T, FVector& Bilek, FVector& Ileri, FVector& Avuc, float Hedef[5])
{
	// Boşta: kameranın sol-alt önünde, yürürken hafif sallanır, nefesle hafif kıpırdar.
	const double Sallan = HareketOrani;
	// 31 ileri/-16 sol/-11 aşağı: ~20° aşağı, ~27° sol → kol ekranın alt-sol kenarından girer, el görünür (eski 26/-19/-19 ekranın dışında kalıyordu).
	const double Nefes = FMath::Sin(T * 1.45);
	const FVector Yerel(31.0 + FMath::Sin(T * 3.7) * 0.5 * Sallan + Nefes * 0.35,
		-16.0 + FMath::Cos(T * 3.75) * 0.8 * Sallan + FMath::Sin(T * 0.9) * 0.3,
		-11.5 + FMath::Sin(T * 7.5) * 0.9 * Sallan + Nefes * 0.55 + FMath::Sin(T * 11.3) * 0.06);
	FVector IdleBilek = KameraYerel(Yerel);
	FVector IdleIleri = KameraYon(FVector(0.75, 0.25, 0.55)).GetSafeNormal();
	FVector IdleAvuc = KameraYon(FVector(0.1, 0.95, 0.15)).GetSafeNormal();
	PozuAl(EElPozu::Rahat, Hedef);
	Bilek = IdleBilek;
	Ileri = IdleIleri;
	Avuc = IdleAvuc;

	if (Faz == EFaz::Yok || EtkAgirlik <= 0.001f)
	{
		return;
	}

	FVector Nokta = EtkTakip.IsValid() ? EtkTakip->GetComponentTransform().TransformPosition(EtkTakipYerel) : EtkHedefDunya;
	const FVector OmuzDunya = Mesh->GetComponentTransform().TransformPosition(Sol.Omuz);
	FVector Ac = Nokta - OmuzDunya;
	const double Menzil = (Sol.L1 + Sol.L2) * MeshOlcegi * 0.93;
	if (Ac.Size() > Menzil)
	{
		Nokta = OmuzDunya + Ac.GetSafeNormal() * Menzil;
	}

	const FVector AvucDunya = -EtkNormal;
	FVector Parmak = FVector::UpVector - AvucDunya * FVector::DotProduct(FVector::UpVector, AvucDunya);
	if (Parmak.SizeSquared() < 0.05)
	{
		Parmak = Kamera->GetForwardVector();
	}
	Parmak.Normalize();

	// itme: temas süresince yüzeye doğru bastırır
	double Bastir = 0.0;
	if (EtkPozu == EElPozu::Itme && Faz == EFaz::Tut)
	{
		const float Oran = FMath::Clamp(FazZamani / FMath::Max(0.1f, TutmaSuresi), 0.f, 1.f);
		Bastir = 6.0 * FMath::Sin(Oran * PI);
	}
	// Bilek, elin gerçek ölçülerine göre geri çekilir: parmak ucu (bas), avuç ortası (it), boğumlar + nesne yarı kalınlığı (tut/al) yüzeye otursun.
	double Geri;
	switch (EtkPozu)
	{
	case EElPozu::Bas:  Geri = Sol.IndexUzun * MeshOlcegi - 0.4; break;
	case EElPozu::Itme: Geri = Sol.OrtaTaban * MeshOlcegi * 0.55; break;
	default:            Geri = Sol.OrtaTaban * MeshOlcegi * 0.95 + FMath::Clamp<double>(EtkBoyut, 1.5, 14.0) * 0.5; break;
	}
	const FVector Temas = Nokta + EtkNormal * 0.4 - EtkNormal * Bastir - Parmak * Geri;

	const float W = Yumusak(EtkAgirlik);
	// Uzanma: eli düz çizgide değil yay çizerek götür (yukarıdan inip hedefe oturur), hedefi hafif aşıp geri gel (ease-out-back).
	const float Wc = FMath::Clamp(EtkAgirlik, 0.f, 1.f);
	const float WBack = 1.f + 2.2f * FMath::Pow(Wc - 1.f, 3.f) + 1.2f * FMath::Pow(Wc - 1.f, 2.f);
	const float Wb = (Faz == EFaz::Uzan) ? WBack : W;
	FVector YayOfseti = Kamera->GetUpVector() * (5.5f * FMath::Sin(PI * Wc)) - Kamera->GetRightVector() * (2.0f * FMath::Sin(PI * Wc));
	Bilek = FMath::Lerp(IdleBilek, Temas, Wb) + YayOfseti;
	// Mixamo klibinden bilek yolu: temasa gelirken/çekilirken klibin kol hareketinin biçimi (hafifletilmiş) eklenir; temas anında fark sıfır.
	if (CVarElKlipKonum.GetValueOnGameThread() != 0 && (Faz == EFaz::Uzan || Faz == EFaz::Don))
	{
		float Tb = 0.5f, dI = 0.f, dS = 0.f, dY = 0.f;
		bool bSagKlip = true;
		if (KlipBilekFarki(EtkPozu, 0.5f, dI, dS, dY, Tb, bSagKlip))
		{
			float F;
			if (Faz == EFaz::Uzan) { F = Tb * FMath::Clamp(FazZamani / 0.36f, 0.f, 1.f); }
			else                   { F = FMath::Lerp(Tb + (1.f - Tb) * 0.3f, 1.f, FMath::Clamp(FazZamani / 0.42f, 0.f, 1.f)); }
			KlipBilekFarki(EtkPozu, F, dI, dS, dY, Tb, bSagKlip);
			const float Aynala = bSagKlip ? -1.f : 1.f;   // klip sag el: sol el icin yan bileseni cevir
			const FVector Fark = Kamera->GetForwardVector() * dI + Kamera->GetRightVector() * (dS * Aynala) + Kamera->GetUpVector() * dY;
			Bilek += Fark.GetClampedToMaxSize(10.f) * 0.3f;
		}
	}
	Ileri = FMath::Lerp(IdleIleri, Parmak, W).GetSafeNormal();
	Avuc = FMath::Lerp(IdleAvuc, AvucDunya, W).GetSafeNormal();
	// Temas sırasında türüne göre doğal hareket: tutma = bileği çevir (vana/kol), basma = parmak ucuyla hafif bastır, alma = kavrayıp hafif çek.
	if (Faz == EFaz::Tut)
	{
		const float Oran = FMath::Clamp(FazZamani / FMath::Max(0.1f, TutmaSuresi), 0.f, 1.f);
		if (EtkPozu == EElPozu::Tut)
		{
			const float Aci = 28.f * FMath::Sin(Oran * PI * FMath::Max(1.f, TutmaSuresi * 0.9f));
			Avuc = Avuc.RotateAngleAxis(Aci, Parmak).GetSafeNormal();
		}
		else if (EtkPozu == EElPozu::Bas)
		{
			Bilek -= EtkNormal * (2.2f * FMath::Sin(Oran * PI));
		}
		else if (EtkPozu == EElPozu::Al)
		{
			Bilek += EtkNormal * (3.0f * FMath::Sin(FMath::Clamp(Oran * 1.6f - 0.6f, 0.f, 1.f) * PI * 0.5f));
		}
	}

	float Poz[5];
	PozuAl(EtkPozu, Poz);
	float Rahat[5];
	PozuAl(EElPozu::Rahat, Rahat);
	// Hazır klip (UAL/Mixamo) varsa parmaklar o klibin zaman çizgisini izler: uzanırken açık/kıvrık, temasta kavrar/dürter, bırakırken açılır.
	if (CVarElKlip.GetValueOnGameThread() != 0)
	{
		float KlipTemas = 0.5f;
		float Tmp[5];
		if (KlipKivrim(EtkPozu, 0.5f, Tmp, KlipTemas))
		{
			float F;
			if (Faz == EFaz::Uzan)      { F = KlipTemas * FMath::Clamp(FazZamani / 0.36f, 0.f, 1.f); }
			else if (Faz == EFaz::Tut)  { F = KlipTemas + (1.f - KlipTemas) * 0.3f * FMath::Clamp(FazZamani / FMath::Max(0.1f, TutmaSuresi), 0.f, 1.f); }
			else                        { F = FMath::Lerp(KlipTemas + (1.f - KlipTemas) * 0.3f, 1.f, FMath::Clamp(FazZamani / 0.42f, 0.f, 1.f)); }
			KlipKivrim(EtkPozu, F, Poz, KlipTemas);
		}
	}
	for (int32 i = 0; i < 5; ++i)
	{
		float Hedefi = Poz[i];
		if (EtkPozu == EElPozu::Tut || EtkPozu == EElPozu::Al)
		{
			// kalın nesnede parmaklar daha az kapanır, ince nesnede (kulp, kolu, ip) tamamen sarar
			Hedefi *= FMath::GetMappedRangeValueClamped(FVector2D(2.0, 14.0), FVector2D(1.12, 0.55), EtkBoyut);
		}
		Hedef[i] = FMath::Lerp(Rahat[i], FMath::Min(Hedefi, 1.f), W);
	}
}

void UElBileseni::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction)
{
	Super::TickComponent(DeltaTime, TickType, TickFunction);
	if (!bHazir || !Mesh || !Kamera)
	{
		return;
	}
	if (KulTur != EKullanma::Yok)
	{
		KullanmaTick(DeltaTime);
		return;
	}
	const APawn* P = Cast<APawn>(GetOwner());
	const bool bGoster = bElGorunur && UOyunDurumu::Mod() == EOyunModu::Oynanis && CVarElleriGizle.GetValueOnGameThread() == 0;
	Mesh->SetVisibility(bGoster);
	if (DolguIsigi)
	{
		DolguIsigi->SetVisibility(bGoster);
	}
	if (!bGoster || !P)
	{
		return;
	}

	Zaman += DeltaTime;
	if (bMixamo)
	{
		// Remy: sol kol gövdeyle aynı çerçevede çizilir (omuz gövdenin omzu); menzil için kol gövdeden biraz büyük.
		if (UMhBeden* Beden = UMhBeden::Bul(P))
		{
			if (!Beden->GovdeHazir()) { return; }
			if (!bOnKosulVar) { bOnKosulVar = true; AddTickPrerequisiteComponent(Beden); }   // önce gövde yerleşsin, sonra sol kol
			MeshOlcegi = Beden->OlcekAl() * KolOlcekCarpani;
		}
	}
	// Poseable mesh'in render durumu, kemikler gizlenip ilk poz yazıldıktan SONRA yeniden kurulmazsa çizilmiyor (gözlendi).
	if (++KareSayaci == 3)
	{
		Mesh->MarkRenderStateDirty();
	}
	HareketOrani = FMath::FInterpTo(HareketOrani, FMath::Clamp(static_cast<float>(P->GetVelocity().Size2D()) / 350.f, 0.f, 1.f), DeltaTime, 6.f);

	// etkileşim fazı
	if (Faz != EFaz::Yok)
	{
		FazZamani += DeltaTime;
		switch (Faz)
		{
		case EFaz::Uzan:
			EtkAgirlik = FMath::Clamp(FazZamani / 0.36f, 0.f, 1.f);
			if (FazZamani >= 0.36f) { Faz = EFaz::Tut; FazZamani = 0.f; EtkAgirlik = 1.f; }
			break;
		case EFaz::Tut:
			EtkAgirlik = 1.f;
			if (FazZamani >= TutmaSuresi) { Faz = EFaz::Don; FazZamani = 0.f; }
			break;
		case EFaz::Don:
			EtkAgirlik = 1.f - FMath::Clamp(FazZamani / 0.42f, 0.f, 1.f);
			if (FazZamani >= 0.42f) { Faz = EFaz::Yok; EtkAgirlik = 0.f; EtkTakip.Reset(); }
			break;
		default: break;
		}
	}

	// Menzil yetmeyince (masa üstü, yer, duvar yüksekte) omuzlar hedefe doğru eğilir; el nesneye gerçekten ulaşır.
	{
		FVector HedefKayma = FVector::ZeroVector;
		if (Faz != EFaz::Yok && EtkAgirlik > 0.001f)
		{
			const FVector Nk = EtkTakip.IsValid() ? EtkTakip->GetComponentTransform().TransformPosition(EtkTakipYerel) : EtkHedefDunya;
			const FVector Omuz0 = Mesh->GetComponentTransform().TransformPosition(Sol.Omuz) - OmuzKayma;
			const FVector Ac = Nk - Omuz0;
			const double Menzil = (Sol.L1 + Sol.L2) * MeshOlcegi * 0.86;
			const double Fazla = Ac.Size() - Menzil;
			if (Fazla > 0.0)
			{
				HedefKayma = Ac.GetSafeNormal() * FMath::Min(Fazla, bMixamo ? 14.0 : 42.0) * Yumusak(EtkAgirlik);   // Remy: omuz gövdeden fazla kopmasın
			}
		}
		OmuzKayma = FMath::VInterpTo(OmuzKayma, HedefKayma, DeltaTime, 8.f);
		Mesh->SetRelativeLocation(MeshBaz + Kamera->GetComponentTransform().InverseTransformVectorNoScale(OmuzKayma));
		if (bMixamo)
		{
			if (UMhBeden* Beden = UMhBeden::Bul(P))
			{
				const FTransform GT = Beden->GovdeDonusumu();
				Mesh->SetWorldLocationAndRotation(GT.GetLocation() + OmuzKayma, GT.GetRotation());
				Mesh->SetWorldScale3D(FVector(MeshOlcegi));
			}
		}
	}

	// sağ el: fener
	FVector B, F, A;
	FenerHedefi(B, F, A);
	float Fener5[5];
	PozuAl(EElPozu::Fener, Fener5);
	if (!bMixamo) { KolCoz(Sag, DunyaKonumdan(B), DunyaYondenComp(F), DunyaYondenComp(A), Fener5, DeltaTime); }

	// sol el
	float Sol5[5];
	SolHedef(Zaman, B, F, A, Sol5);
	KolCoz(Sol, DunyaKonumdan(B), DunyaYondenComp(F), DunyaYondenComp(A), Sol5, DeltaTime);

	Mesh->YerelSifirla();
}

bool UElBileseni::ElDunyaKonumu(bool bSag, FVector& Bilek) const
{
	if (!bHazir || !Mesh)
	{
		return false;
	}
	const FKol& K = bSag ? Sag : Sol;
	Bilek = Mesh->GetComponentTransform().TransformPosition(K.HandComp.GetLocation());
	return true;
}

// ---- etkileşim -------------------------------------------------------------------------

void UElBileseni::EtkBaslat(const FVector& Hedef, const FVector& Normal, EElPozu Poz, float TutmaSn, USceneComponent* Takip)
{
	EtkHedefDunya = Hedef;
	EtkNormal = Normal.GetSafeNormal();
	EtkPozu = Poz;
	TutmaSuresi = FMath::Max(0.15f, TutmaSn);
	EtkTakip = Takip;
	EtkTakipYerel = Takip ? Takip->GetComponentTransform().InverseTransformPosition(Hedef) : FVector::ZeroVector;
	FazZamani = EtkAgirlik * 0.36f;   // yarıdaysa sıçramasın
	Faz = EFaz::Uzan;
}

void UElBileseni::ElUzat(APawn* Pawn, const FBox& Kutu, EElPozu Poz, float TutmaSn, USceneComponent* Takip)
{
	UMhBeden::Oyna(Pawn, Poz, TutmaSn);   // tam gövde MetaHuman animasyonu (el sistemi kapalıyken de çalışır)
	UElBileseni* E = Bul(Pawn);
	const APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (!E || !E->bHazir || !PC || !Kutu.IsValid)
	{
		return;
	}
	FVector Goz;
	FRotator Rot;
	PC->GetPlayerViewPoint(Goz, Rot);
	const FVector Son = Goz + Rot.Vector() * 500.0;
	FVector Nokta, Normal;
	float Zaman;
	float Boyut = FMath::Max(1.5f, static_cast<float>(FMath::Min3(Kutu.GetSize().X, Kutu.GetSize().Y, Kutu.GetSize().Z)));
	const UStaticMeshComponent* SMB = Cast<UStaticMeshComponent>(Takip);
	bool bYonlu = false;
	if (SMB && SMB->GetStaticMesh())
	{
		// Ölçülmüş yüzey: mesh'in kendi yerel kutusu, bileşen dönüşümüyle (eksenlere hizalı dünya kutusu yerine).
		const FBox Yerel = SMB->GetStaticMesh()->GetBoundingBox();
		const FTransform T = SMB->GetComponentTransform();
		const FVector A0 = T.InverseTransformPosition(Goz);
		const FVector B0 = T.InverseTransformPosition(Son);
		FVector YP, YN;
		float Z0;
		if (FMath::LineExtentBoxIntersection(Yerel, A0, B0, FVector::ZeroVector, YP, YN, Z0))
		{
			Nokta = T.TransformPosition(YP);
			Normal = T.TransformVectorNoScale(YN).GetSafeNormal();
		}
		else
		{
			const FVector C0 = Yerel.GetClosestPointTo(A0);
			Nokta = T.TransformPosition(C0);
			Normal = (Goz - Nokta).GetSafeNormal();
		}
		const FVector Olcu = Yerel.GetSize() * T.GetScale3D().GetAbs();
		Boyut = FMath::Max(1.5f, static_cast<float>(FMath::Min3(Olcu.X, Olcu.Y, Olcu.Z)));
		bYonlu = true;
	}
	if (!bYonlu && !FMath::LineExtentBoxIntersection(Kutu, Goz, Son, FVector::ZeroVector, Nokta, Normal, Zaman))
	{
		Nokta = Kutu.GetClosestPointTo(Goz);
		Normal = (Goz - Nokta).GetSafeNormal();
	}
	if (FMath::Abs(Normal.Z) > 0.8)   // üst/alt yüz: elin yatay yaklaşması için yatay normal
	{
		Normal = FVector(Goz.X - Nokta.X, Goz.Y - Nokta.Y, 0.0).GetSafeNormal();
	}
	if (Normal.IsNearlyZero())
	{
		Normal = -Rot.Vector();
	}
	E->EtkBoyut = Boyut;
	E->EtkBaslat(Nokta, Normal, Poz, TutmaSn, Takip);
}

void UElBileseni::ElUzatAktor(APawn* Pawn, AActor* Aktor, EElPozu Poz, float TutmaSn, USceneComponent* Takip)
{
	if (Aktor)
	{
		ElUzat(Pawn, Aktor->GetComponentsBoundingBox(), Poz, TutmaSn, Takip);
	}
}

// ---- konsol (ayar / test) --------------------------------------------------------------

namespace
{
	UElBileseni* YerelEl(UWorld* W)
	{
		if (!W || !W->IsGameWorld())
		{
			return nullptr;
		}
		return UElBileseni::Bul(UGameplayStatics::GetPlayerPawn(W, 0));
	}

	FAutoConsoleCommandWithWorldAndArgs GElGoster(TEXT("mahzen.el.goster"),
		TEXT("mahzen.el.goster <0|1>: MetaHuman kollarini ac/kapat (varsayilan 0 = kapali)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
		{
			if (UElBileseni* E = YerelEl(W))
			{
				if (A.Num() > 0) { E->bElGorunur = FCString::Atoi(*A[0]) != 0; }
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GElOlcek(TEXT("mahzen.el.olcek"),
		TEXT("mahzen.el.olcek <f>: MetaHuman kollarinin boyutu (varsayilan 1.35)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
		{
			if (UElBileseni* E = YerelEl(W))
			{
				if (A.Num() > 0) { E->MeshOlcegi = FCString::Atof(*A[0]); E->YerlesimiUygula(); }
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GElKolCarpan(TEXT("mahzen.el.kolcarpan"),
		TEXT("mahzen.el.kolcarpan <f>: Remy sol kolunun gövdeye göre büyütme çarpanı (uzanma menzili; varsayılan 1.5)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
		{
			if (UElBileseni* E = YerelEl(W))
			{
				if (A.Num() > 0) { E->KolOlcekCarpani = FCString::Atof(*A[0]); }
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GElDolgu(TEXT("mahzen.el.dolgu"),
		TEXT("mahzen.el.dolgu <candela>: ellerin dolgu isigi siddeti (varsayilan 40)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
		{
			if (UElBileseni* E = YerelEl(W))
			{
				if (A.Num() > 0) { E->DolguSiddeti = FCString::Atof(*A[0]); E->DolguUygula(); }
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GElSpek(TEXT("mahzen.el.spekuler"),
		TEXT("mahzen.el.spekuler <0..1>: fenerin yansima (spekuler) katkisi (varsayilan 0.25)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
		{
			if (UElBileseni* E = YerelEl(W))
			{
				if (A.Num() > 0) { E->FenerSpekuler = FCString::Atof(*A[0]); E->FenerAyariUygula(); }
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GElGeri(TEXT("mahzen.el.kayma"),
		TEXT("mahzen.el.kayma <x> <y> <z>: govdeyi kameraya gore kaydirir."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
		{
			if (UElBileseni* E = YerelEl(W))
			{
				if (A.Num() > 2) { E->KameraGoreGeri = FVector(FCString::Atof(*A[0]), FCString::Atof(*A[1]), FCString::Atof(*A[2])); E->YerlesimiUygula(); }
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GElUzat(TEXT("mahzen.el.uzat"),
		TEXT("mahzen.el.uzat [poz 0-5]: nisan alinan yone (3 m) sol eli uzatir (test)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
		{
			APawn* P = W ? UGameplayStatics::GetPlayerPawn(W, 0) : nullptr;
			const APlayerController* PC = P ? Cast<APlayerController>(P->GetController()) : nullptr;
			if (!P || !PC) { return; }
			FVector Goz; FRotator Rot;
			PC->GetPlayerViewPoint(Goz, Rot);
			const FVector Nokta = Goz + Rot.Vector() * 55.0;
			const EElPozu Poz = static_cast<EElPozu>(A.Num() > 0 ? FMath::Clamp(FCString::Atoi(*A[0]), 0, 5) : 2);
			UElBileseni::ElUzat(P, FBox(Nokta - FVector(10.0), Nokta + FVector(10.0)), Poz, A.Num() > 1 ? FCString::Atof(*A[1]) : 8.f);
		}));

	FAutoConsoleCommandWithWorldAndArgs GElDurum(TEXT("mahzen.el.durum"),
		TEXT("Ellerin dunya konumunu ve kameraya gore yerlesimini loga yazar."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* W)
		{
			APawn* P = W ? UGameplayStatics::GetPlayerPawn(W, 0) : nullptr;
			UElBileseni* E = UElBileseni::Bul(P);
			const UCameraComponent* K = P ? P->FindComponentByClass<UCameraComponent>() : nullptr;
			if (!E || !K || !E->HazirMi())
			{
				UE_LOG(LogEl, Warning, TEXT("EL durum: bilesen hazir degil"));
				return;
			}
			for (int32 s = 0; s < 2; ++s)
			{
				FVector B;
				if (E->ElDunyaKonumu(s == 0, B))
				{
					const FVector Y = K->GetComponentTransform().InverseTransformPositionNoScale(B);
					UE_LOG(LogEl, Log, TEXT("EL durum: %s bilek kameraya gore (ileri %.1f, sag %.1f, yukari %.1f)"), s == 0 ? TEXT("sag") : TEXT("sol"), Y.X, Y.Y, Y.Z);
				}
			}
		}));
}
