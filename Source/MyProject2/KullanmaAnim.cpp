// Birinci şahıs kullanma animasyonları (24.12): şırınga, çakmak gazı, fener pili, laneti as / yak / al, anahtarla kilit açma.
// Kol sistemi UElBileseni'nindir (iki kemikli IK + parmak bükme). Eller yalnız bu animasyonlar sürerken görünür.
// Bütün konumlar kamera uzayında cm: X ileri, Y sağ, Z yukarı. Etki (RPC) hareketin temas anında çağrılır; hareket yarıda kesilirse etki de olmaz.
#include "ElBileseni.h"

#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "MyCharacter.h"
#include "Sound/SoundBase.h"

namespace
{
	TAutoConsoleVariable<int32> CVarKullanmaAnim(TEXT("mahzen.KullanmaAnim"), 1, TEXT("1: esya kullanirken el animasyonu oynar, 0: etki aninda olur (animasyon yok)."));
	TAutoConsoleVariable<float> CVarKullanmaIsik(TEXT("mahzen.KullanmaIsik"), 9.f, TEXT("Kullanma animasyonunda elleri aydinlatan zayif isik (candela)."));
	TAutoConsoleVariable<float> CVarKullanmaDondur(TEXT("mahzen.KullanmaDondur"), -1.f, TEXT("Test: >= 0 ise animasyon bu saniyede donar."));

	/** t, a..b arasında 0'dan 1'e yumuşak. */
	double Y(double T, double A, double B)
	{
		T = FMath::Clamp((T - A) / FMath::Max(1e-4, B - A), 0.0, 1.0);
		return T * T * (3.0 - 2.0 * T);
	}
	/** a'da çıkar, b'de iner (0-1-0). */
	double Vurus(double T, double A, double B) { return T <= A || T >= B ? 0.0 : FMath::Sin(PI * (T - A) / (B - A)); }

	UStaticMesh* MeshYukle(const TCHAR* Yol) { return LoadObject<UStaticMesh>(nullptr, Yol); }

	constexpr const TCHAR* GSiringa = TEXT("/Game/Fab/Syringe_Prop/scene/StaticMeshes/scene.scene");
	constexpr const TCHAR* GGaz = TEXT("/Game/Fab/Gas_Bottle/gas_bottle/StaticMeshes/gas_bottle.gas_bottle");
	constexpr const TCHAR* GCakmak = TEXT("/Game/Fab/Vintage_Lighter__British_Petrol_Komet_300/scene/StaticMeshes/scene.scene");
	constexpr const TCHAR* GPil = TEXT("/Game/Fab/Realistic_Battery/realistic_battery/StaticMeshes/realistic_battery.realistic_battery");
	constexpr const TCHAR* GFener = TEXT("/Game/ResidentHorrorV1/Demo/Meshes/SM_SK_Flashlight.SM_SK_Flashlight");
	constexpr const TCHAR* GBuhur = TEXT("/Game/Lanet/SM_Buhurdan.SM_Buhurdan");
	constexpr const TCHAR* GAnahtar = TEXT("/Game/ResidentHorrorV1/Blueprints/BP_Door/Key/SM_Key_02.SM_Key_02");

	const float KIV_KAVRA[5] = { 0.9f, 0.95f, 0.98f, 1.f, 0.95f };
	const float KIV_TUTAM[5] = { 0.62f, 0.68f, 0.75f, 0.8f, 0.85f };   // iki parmak arası
	const float KIV_GEVSEK[5] = { 0.35f, 0.4f, 0.45f, 0.5f, 0.3f };
	const float KIV_YUMRUK[5] = { 0.75f, 0.8f, 0.85f, 0.9f, 1.0f };

	FQuat Eksenden(const FVector& YerelEksen, const FVector& YerelYan, const FVector& Eksen, const FVector& Yan)
	{
		return FRotationMatrix::MakeFromXZ(Eksen, Yan).ToQuat() * FRotationMatrix::MakeFromXZ(YerelEksen, YerelYan).ToQuat().Inverse();
	}
}

bool UElBileseni::KullanmaSuruyor(const APawn* Pawn)
{
	const UElBileseni* E = Bul(Pawn);
	return E && E->KulTur != EKullanma::Yok;
}

bool UElBileseni::KullanmaBaslat(APawn* Pawn, EKullanma Tur, TFunction<void()> Etki, USceneComponent* Hedef, const FVector& HedefYerel)
{
	if (CVarKullanmaAnim.GetValueOnGameThread() == 0 || !Pawn || !Pawn->IsLocallyControlled() || Pawn->IsHidden()) { return false; }
	UElBileseni* E = Garanti(Pawn);
	if (!E || !E->bHazir || E->Sag.Upper == INDEX_NONE || E->KulTur != EKullanma::Yok) { return false; }

	const TCHAR* A = nullptr;
	const TCHAR* B = nullptr;
	switch (Tur)
	{
	case EKullanma::Panzehir: A = GSiringa; break;
	case EKullanma::Gaz:      A = GGaz; B = GCakmak; break;
	case EKullanma::Pil:      A = GPil; B = GFener; break;
	case EKullanma::Yak:      A = GCakmak; break;
	case EKullanma::As:
	case EKullanma::Al:       A = GBuhur; break;
	case EKullanma::Kilit:    A = GAnahtar; break;
	default: return false;
	}
	E->PropKur(0, A);
	E->PropKur(1, B);

	E->KulTur = Tur;
	E->KulZaman = 0.f;
	E->KulKare = 0;
	E->KulSes = 0;
	E->bKulEtki = false;
	E->KulEtki = MoveTemp(Etki);
	E->KulHedef = Hedef;
	E->KulHedefYerel = HedefYerel;
	E->SetComponentTickEnabled(true);
	if (E->bMixamo)
	{
		// Remy'nin kendi malzemesi yakından krom gibi parlıyor: ellere mat ten giydirilir (gövdeye dokunulmaz).
		const int32 Ten = E->Mesh->GetMaterialIndex(TEXT("Bodymat"));
		UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Karakter/M_ElTen.M_ElTen"));
		if (M && Ten != INDEX_NONE) { E->Mesh->SetMaterial(Ten, M); }
	}
	return true;
}

void UElBileseni::PropKur(int32 I, const TCHAR* Yol)
{
	TObjectPtr<UStaticMeshComponent>& P = I == 0 ? Prop0 : Prop1;
	UStaticMesh* M = Yol ? MeshYukle(Yol) : nullptr;
	if (!M)
	{
		if (P) { P->SetVisibility(false); }
		return;
	}
	if (!P)
	{
		P = NewObject<UStaticMeshComponent>(GetOwner(), I == 0 ? TEXT("KullanmaProp0") : TEXT("KullanmaProp1"));
		P->SetMobility(EComponentMobility::Movable);
		P->SetupAttachment(Kamera);
		P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		P->SetGenerateOverlapEvents(false);
		P->SetCastShadow(false);
		P->LightingChannels.bChannel0 = false;   // fener bu kadar yakını beyaza patlatıyor; eller gibi yalnız kanal 1 dolgusuyla aydınlanır
		P->LightingChannels.bChannel1 = true;
		P->RegisterComponent();
	}
	P->SetStaticMesh(M);
	P->SetVisibility(false);
}

void UElBileseni::AlevGoster(bool bAcik, const FVector& Uc)
{
	if (!Alev && bAcik)
	{
		Alev = NewObject<UStaticMeshComponent>(GetOwner(), TEXT("KullanmaAlev"));
		Alev->SetMobility(EComponentMobility::Movable);
		Alev->SetupAttachment(Kamera);
		Alev->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Alev->SetCastShadow(false);
		Alev->SetStaticMesh(MeshYukle(TEXT("/Engine/BasicShapes/Plane.Plane")));
		if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Karakter/M_CakmakAlevi.M_CakmakAlevi"))) { Alev->SetMaterial(0, M); }
		Alev->RegisterComponent();
		AlevIsigi = NewObject<UPointLightComponent>(GetOwner(), TEXT("KullanmaAlevIsigi"));
		AlevIsigi->SetMobility(EComponentMobility::Movable);
		AlevIsigi->SetupAttachment(Kamera);
		AlevIsigi->SetIntensityUnits(ELightUnits::Candelas);
		AlevIsigi->SetLightColor(FLinearColor(1.f, 0.55f, 0.2f));
		AlevIsigi->SetAttenuationRadius(160.f);
		AlevIsigi->SetCastShadows(false);
		AlevIsigi->LightingChannels.bChannel0 = true;
		AlevIsigi->LightingChannels.bChannel1 = true;
		AlevIsigi->RegisterComponent();
	}
	if (!Alev) { return; }
	Alev->SetVisibility(bAcik);
	AlevIsigi->SetVisibility(bAcik);
	if (!bAcik) { return; }
	const float Titre = 1.f + 0.10f * FMath::Sin(KulZaman * 31.f) + 0.07f * FMath::Sin(KulZaman * 53.f);
	const double En = 2.0, Boy = 3.6 * Titre;
	// Düzlem (100 cm, normali +Z) kameraya dönük durur: normal = -X, düzlemin X'i yukarı.
	Alev->SetRelativeRotation(FRotationMatrix::MakeFromZX(FVector(-1, 0, 0), FVector(0, 0, 1)).ToQuat());
	Alev->SetRelativeScale3D(FVector(Boy / 100.0, En / 100.0, 1.0));
	Alev->SetRelativeLocation(Uc + FVector(0, 0, Boy * 0.42));
	AlevIsigi->SetRelativeLocation(Uc + FVector(-2.0, 0, 2.0));
	AlevIsigi->SetIntensity(0.6f * Titre);
}

void UElBileseni::KulSesCal(int32 Sira, const TCHAR* Ad, float Siddet, float Perde)
{
	if (KulSes & (1 << Sira)) { return; }
	KulSes |= 1 << Sira;
	if (USoundBase* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("%s.%s"), Ad, *FPaths::GetBaseFilename(Ad))))
	{
		UGameplayStatics::PlaySound2D(this, S, Siddet, Perde);
	}
}

void UElBileseni::KulCoz(FKol& K, const FVector& Bilek, const FVector& F, const FVector& A, const float Kiv[5], float Dt)
{
	const FTransform T = Kamera->GetComponentTransform();
	KolCoz(K, DunyaKonumdan(T.TransformPositionNoScale(Bilek)), DunyaYondenComp(T.TransformVectorNoScale(F)), DunyaYondenComp(T.TransformVectorNoScale(A)), Kiv, Dt);
}

/** Eksen boyunca duran bir nesneyi yumrukla kavrar. G: nesne ekseni üstünde avucun ortası, Bas: başparmak yönü (nesne ekseni), F: parmakların yönü, R: nesne yarıçapı. */
void UElBileseni::KulKavra(FKol& K, const FVector& G, const FVector& Bas, const FVector& F0, double R, const float Kiv[5], float Dt)
{
	const FVector B = Bas.GetSafeNormal();
	const FVector F = (F0 - B * FVector::DotProduct(F0, B)).GetSafeNormal();
	const FVector A = K.bSag ? FVector::CrossProduct(F, B) : FVector::CrossProduct(B, F);
	KulCoz(K, G - F * (K.OrtaTaban * MeshOlcegi * 0.9) - A * (R + 1.2), F, A, Kiv, Dt);
}

/** Parmak uçlarıyla tutar (pil, anahtar). P: tutulan nokta, F: parmakların yönü, Bas: başparmak tarafı. */
void UElBileseni::KulTutam(FKol& K, const FVector& P, const FVector& F0, const FVector& Bas, float Dt)
{
	const FVector F = F0.GetSafeNormal();
	const FVector B = (Bas - F * FVector::DotProduct(Bas, F)).GetSafeNormal();
	const FVector A = K.bSag ? FVector::CrossProduct(F, B) : FVector::CrossProduct(B, F);
	// İki parmak ucunun ortası gerçekten P'ye otursun: önceki karede hesaplanan uç, elin yeni yönüyle geri çıkarılır.
	FVector Bilek = P - F * (K.IndexUzun * MeshOlcegi * 0.62) - A * (K.IndexUzun * MeshOlcegi * 0.30);
	if (!K.TutamYerel.IsNearlyZero())
	{
		const FQuat Kq = Mesh->GetRelativeRotation().Quaternion();
		const FQuat El = FRotationMatrix::MakeFromXZ(Kq.UnrotateVector(F), Kq.UnrotateVector(A)).ToQuat() * FRotationMatrix::MakeFromXZ(K.Ileri0, K.Avuc0).ToQuat().Inverse() * K.RefRotHand;
		Bilek = P - Kq.RotateVector(El.RotateVector(K.TutamYerel)) * MeshOlcegi;
	}
	KulCoz(K, Bilek, F, A, KIV_TUTAM, Dt);
}

void UElBileseni::KullanmaBitir()
{
	KulTur = EKullanma::Yok;
	KulEtki = nullptr;
	KulHedef.Reset();
	if (Prop0) { Prop0->SetVisibility(false); }
	if (Prop1) { Prop1->SetVisibility(false); }
	AlevGoster(false, FVector::ZeroVector);
	SagKolGizle();
	if (Mesh) { Mesh->SetVisibility(false); }
	if (DolguIsigi) { DolguIsigi->SetIntensity(DolguSiddeti); DolguIsigi->SetVisibility(false); }
}

void UElBileseni::SagKolGizle()
{
	if (bMixamo && Mesh && Sag.Upper != INDEX_NONE)
	{
		Mesh->YerelYaz(Sag.Upper, FTransform(Sag.RefYerelUpper.GetRotation(), Sag.RefYerelUpper.GetTranslation(), FVector(0.001)));
		Mesh->YerelSifirla();
	}
}

void UElBileseni::KullanmaTick(float Dt)
{
	const APawn* P = Cast<APawn>(GetOwner());
	// Yakalanma, ölüm, saklanma: hareket yarıda kesilir, eşya harcanmaz.
	bool bKes = !P || P->IsHidden();
	for (TActorIterator<AMyCharacter> It(GetWorld()); It && !bKes; ++It) { bKes = It->JumpscareAktifMi(); }
	if (bKes) { KullanmaBitir(); return; }

	const float Dondur = CVarKullanmaDondur.GetValueOnGameThread();
	KulZaman += Dt;
	if (Dondur >= 0.f) { KulZaman = FMath::Min(KulZaman, Dondur); }
	const double T = KulZaman;

	double Sure = 2.0, EtkiAni = 1.0;
	switch (KulTur)
	{
	case EKullanma::Panzehir: Sure = 2.75; EtkiAni = 1.70; break;
	case EKullanma::Gaz:      Sure = 2.80; EtkiAni = 2.00; break;
	case EKullanma::Pil:      Sure = 2.50; EtkiAni = 1.50; break;
	case EKullanma::Yak:      Sure = 2.20; EtkiAni = 1.40; break;
	case EKullanma::As:       Sure = 1.45; EtkiAni = 0.85; break;
	case EKullanma::Al:       Sure = 1.45; EtkiAni = 0.55; break;
	case EKullanma::Kilit:    Sure = 1.15; EtkiAni = 0.68; break;
	default: break;
	}
	if (T >= Sure) { KullanmaBitir(); return; }

	// Kollar kameraya kilitli: bakış yönü değişse de duruş bozulmaz.
	MeshOlcegi = bMixamo ? 0.48f : MeshOlcegi;
	OmuzKayma = FVector::ZeroVector;
	YerlesimiUygula();
	const FVector Taban = MeshBaz + FVector(10, 0, 0);   // omuzlar biraz önde: eller yüze yapışmaz, omuz zaten kadraj dışında
	Mesh->SetRelativeLocation(Taban);
	Mesh->SetVisibility(true);
	if (++KulKare == 3) { Mesh->MarkRenderStateDirty(); }
	if (DolguIsigi)
	{
		DolguIsigi->SetVisibility(true);
		DolguIsigi->SetIntensity(CVarKullanmaIsik.GetValueOnGameThread() * FMath::Lerp(0.3, 1.0, Y(KulZaman, 0.0, 0.3)));
		DolguIsigi->SetAttenuationRadius(140.f);
		DolguIsigi->SetRelativeLocation(FVector(-8.0, 10.0, 14.0));   // omuz üstünden: iki el de eşit aydınlanır
	}
	const FTransform KT = Kamera->GetComponentTransform();
	const FTransform Km(Mesh->GetRelativeRotation().Quaternion(), Mesh->GetRelativeLocation(), FVector(MeshOlcegi));
	const FVector HedefK = KulHedef.IsValid() ? KT.InverseTransformPositionNoScale(KulHedef->GetComponentTransform().TransformPosition(KulHedefYerel)) : FVector(45, 6, -4);

	// Hedef (mum, halka, kilit) kadrajın kenarındaysa bakış yumuşakça ona döner: el her zaman görünür yerde çalışır.
	if (KulHedef.IsValid() && T < EtkiAni + 0.1)
	{
		if (APlayerController* PC = Cast<APlayerController>(P->GetController()))
		{
			const double Yan = FMath::RadiansToDegrees(FMath::Atan2(HedefK.Y, FMath::Max(1.0, HedefK.X)));
			const double Dik = FMath::RadiansToDegrees(FMath::Atan2(HedefK.Z, FMath::Max(1.0, HedefK.Size2D())));
			const double DYan = Yan - FMath::Clamp(Yan, -14.0, 14.0), DDik = Dik - FMath::Clamp(Dik, -10.0, 8.0);
			const double Pay = FMath::Min(1.0, Dt * 6.0);
			FRotator R = PC->GetControlRotation();
			R.Yaw += DYan * Pay;
			R.Pitch = FMath::ClampAngle(R.Pitch + DDik * Pay, -80.0, 80.0);
			PC->SetControlRotation(R);
		}
	}

	const FVector SolAlt(20, -24, -46), SagAlt(20, 24, -46);   // kadraj dışı
	const FVector Yuk(0, 0, 1);
	const double Giris = Y(T, 0.0, 0.45), Cikis = Y(T, Sure - 0.5, Sure);
	const double Ic = Giris * (1.0 - Cikis);
	auto PropKoy = [](UStaticMeshComponent* C, const FVector& Konum, const FQuat& Q, double S, bool bGor)
	{
		if (!C) { return; }
		C->SetVisibility(bGor);
		C->SetRelativeScale3D(FVector(S));
		C->SetRelativeLocationAndRotation(Konum, Q);
	};
	auto Menzil = [&](const FVector& El)
	{
		// Hedef kolun boyundan uzaksa omuz öne gelir (omuz kadraj dışında).
		const FVector Omuz = Km.TransformPosition(Sag.Omuz);
		const FVector Ac = El - Omuz;
		const double Fazla = Ac.Size() - (Sag.L1 + Sag.L2) * MeshOlcegi * 0.93;
		const FVector Istenen = Fazla > 0.0 ? Ac.GetSafeNormal() * FMath::Min(Fazla, 60.0) : FVector::ZeroVector;
		Mesh->SetRelativeLocation(Taban + Istenen);
	};

	switch (KulTur)
	{
	case EKullanma::Panzehir:
	{
		// Sol ön kol dik yükselir, iç yüzü sağa/kameraya döner; şırınga sağdan yatay gelir.
		const FVector SB = FMath::Lerp(SolAlt, FVector(43, -9, -4), Ic) + FVector(0, -0.6, 0) * Vurus(T, 1.02, 1.30);
		KulCoz(Sol, SB, FVector(0.30, 0.30, 0.90), FVector(-0.45, 0.88, 0.0), KIV_YUMRUK, Dt);
		const FVector Dirsek = Km.TransformPosition(Sol.Dirsek), Bilek = Km.TransformPosition(Sol.HedefBilek);
		const FVector Kol = (Bilek - Dirsek).GetSafeNormal();
		const FVector N0(-0.45, 0.88, 0.0);
		const FVector N = (N0 - Kol * FVector::DotProduct(N0, Kol)).GetSafeNormal();   // ön kolun iç yüzü
		const FVector Ten = FMath::Lerp(Dirsek, Bilek, 0.62) + N * 2.8;
		const FVector D = (-N * 0.85 - Kol * 0.35).GetSafeNormal();   // iğnenin yönü
		// Uç: uzaktan gelir, tende durur, batar (1,6 cm), piston basılır, çekilir.
		const double Uzaklik = FMath::Lerp(FMath::Lerp(20.0, 1.2, Y(T, 0.30, 0.90)), -1.6, Y(T, 1.02, 1.16)) + 14.0 * Y(T, 1.88, 2.10);
		const double S = 0.085;
		const FVector Uc = Ten - D * Uzaklik;
		const FVector Konum = FMath::Lerp(SagAlt, Uc - D * (100.0 * S), Y(T, 0.1, 0.6) * (1.0 - Cikis));
		PropKoy(Prop0, Konum, Eksenden(FVector(0, 1, 0), FVector(0, 0, 1), D, FVector::CrossProduct(D, Kol).GetSafeNormal()), S, true);
		float Kiv[5]; FMemory::Memcpy(Kiv, KIV_KAVRA, sizeof(Kiv));
		Kiv[4] = FMath::Lerp(0.15f, 1.0f, static_cast<float>(Y(T, 1.22, 1.72)));   // başparmak pistona basar
		KulKavra(Sag, Konum - D * (45.0 * S), -D, FVector(0.62, 0, 0.78), 0.8, Kiv, Dt);
		if (T > 1.04) { KulSesCal(0, TEXT("/Game/Audio/Eylem/Siringa_Batir"), 0.7f, 1.f); }
		if (T > 1.24) { KulSesCal(1, TEXT("/Game/Audio/Eylem/Siringa_Bas"), 0.6f, 1.f); }
		break;
	}
	case EKullanma::Gaz:
	{
		const FVector CakmakM = FMath::Lerp(SolAlt, FVector(42, -3, -10), Ic);
		const FVector CD(0.1, 0.12, 1.0);   // çakmağın yukarısı
		const double CS = 1.5;
		const FVector CU = CD.GetSafeNormal();
		PropKoy(Prop1, CakmakM - CU * (0.9 * CS), Eksenden(FVector(0, 0, 1), FVector(1, 0, 0), CU, FVector(-1, 0.25, 0)), CS, true);
		KulKavra(Sol, CakmakM - CU * 2.1, CU, FVector(0.45, 0.88, 0), 1.0, KIV_GEVSEK, Dt);
		const FVector Agiz = CakmakM + CU * (1.9 * CS);
		const double Bas = Vurus(T, 0.95, 1.25) + Vurus(T, 1.30, 1.60) + Vurus(T, 1.65, 1.95);
		const FVector D = FVector(-0.05, -0.32, -0.95).GetSafeNormal();   // tüpün ucunun yönü
		const double GS = 14.0 / 5104.24;
		const FVector UcYerel(81053.0, 29152.0, 1184.0);
		const FVector Uc = FMath::Lerp(SagAlt, Agiz - D * (FMath::Lerp(9.0, 0.9, Y(T, 0.45, 0.90)) - 0.9 * Bas + 9.0 * Y(T, 2.0, 2.3)), Y(T, 0.05, 0.55) * (1.0 - Cikis));
		const FQuat Q = Eksenden(FVector(0, 0, 1), FVector(1, 0, 0), D, FVector(-1, 0, 0));
		PropKoy(Prop0, Uc - Q.RotateVector(UcYerel * GS), Q, GS, true);
		KulKavra(Sag, Uc - D * 7.0, -D, FVector(0.60, -0.80, 0), 1.8, KIV_KAVRA, Dt);
		if (T > 0.98) { KulSesCal(0, TEXT("/Game/Audio/Eylem/Gaz_Fis"), 0.6f, 1.f); }
		if (T > 1.33) { KulSesCal(1, TEXT("/Game/Audio/Eylem/Gaz_Fis"), 0.6f, 1.06f); }
		if (T > 1.68) { KulSesCal(2, TEXT("/Game/Audio/Eylem/Gaz_Fis"), 0.6f, 1.12f); }
		break;
	}
	case EKullanma::Pil:
	{
		const FVector Bas = FVector(0.42, -0.90, 0.12).GetSafeNormal();   // fenerin başı sola-ileri
		const FVector FM = FMath::Lerp(SolAlt, FVector(42, -6, -10), Ic) - Bas * (0.5 * Vurus(T, 1.42, 1.62));
		const FQuat FQ = Eksenden(FVector(0, 0, 1), FVector(1, 0, 0), Bas, Yuk);
		const double FS = 0.75;
		PropKoy(Prop1, FM, FQ, FS, true);
		KulKavra(Sol, FM + Bas * 1.0, Bas, FVector(0.90, 0.40, 0), 2.2, KIV_KAVRA, Dt);
		const FVector Kuyruk = FM - Bas * (11.28 * FS);
		const double Ara = FMath::Lerp(FMath::Lerp(14.0, 3.6, Y(T, 0.35, 0.90)), -2.8, Y(T, 0.98, 1.35));   // pilin ortası - kuyruk
		const FVector PM = FMath::Lerp(SagAlt, Kuyruk - Bas * Ara, Y(T, 0.05, 0.60) * (1.0 - Cikis));
		PropKoy(Prop0, PM, Eksenden(FVector(0, 0, 1), FVector(1, 0, 0), Bas, Yuk), 1.0, Ara > -2.2 && T < 1.5);
		const FVector Tut = Kuyruk - Bas * FMath::Max(Ara + 1.6, 0.3 - 0.5 * Vurus(T, 1.40, 1.60)) - Bas * (8.0 * Y(T, 1.65, 1.95));
		KulTutam(Sag, FMath::Lerp(SagAlt, Tut, Y(T, 0.05, 0.60) * (1.0 - Cikis)), Bas, FVector(-0.3, 0, 0.95), Dt);
		if (T > 1.10) { KulSesCal(0, TEXT("/Game/Audio/Eylem/Pil_Tak"), 0.7f, 1.f); }
		if (T > 1.46) { KulSesCal(1, TEXT("/Game/Audio/SFX/metalLatch"), 0.5f, 1.1f); }
		break;
	}
	case EKullanma::Yak:
	{
		const double CS = 1.35;
		const FVector Hazir(38, 6, -6);
		const double Git = Y(T, 0.80, 1.25) * (1.0 - Y(T, 1.55, 1.90));
		// Alev mumun yanına, kameradan taraftan yaklaşır.
		const FVector CU = FVector(0.12, -0.10, 1.0).GetSafeNormal();
		const FQuat CQ = Eksenden(FVector(0, 0, 1), FVector(1, 0, 0), CU, FVector(-0.89, -0.45, 0));   // ince yüzü avuca bakar
		// Alev, fenerin tasına girmeden mumun önünde (kameradan yanda) durur.
		const FVector AlevYeri = CU * (1.75 * CS) + CQ.RotateVector(FVector(0, 1.2 * CS, 0));
		const FVector Hdf = HedefK - HedefK.GetSafeNormal() * 10.0 - AlevYeri + FVector(0, 0, 0.5);
		const FVector CM = FMath::Lerp(SagAlt, FMath::Lerp(Hazir, Hdf, Git), Ic);
		PropKoy(Prop0, CM - CU * (0.9 * CS), CQ, CS, true);
		const double Cak = Vurus(T, 0.42, 0.58) + Vurus(T, 0.62, 0.80);
		float Kiv[5]; FMemory::Memcpy(Kiv, KIV_KAVRA, sizeof(Kiv));
		Kiv[4] = 0.10f + 0.6f * static_cast<float>(Cak);
		Menzil(CM - FVector(4, 0, 2));
		KulKavra(Sag, CM - CU * 2.3, CU, FVector(0.45, -0.89, 0), 0.8, Kiv, Dt);
		AlevGoster(T > 0.72 && T < 1.75, CM + AlevYeri);
		if (T > 0.46) { KulSesCal(0, TEXT("/Game/Audio/Eylem/Cakmak_Cak"), 0.7f, 1.f); }
		if (T > 0.66) { KulSesCal(1, TEXT("/Game/Audio/Eylem/Cakmak_Yan"), 0.7f, 1.f); }
		break;
	}
	case EKullanma::As:
	case EKullanma::Al:
	{
		const bool bAs = KulTur == EKullanma::As;
		const FVector Halka = HedefK + FVector(0, 0, 2.0);
		const double Git = bAs ? Y(T, 0.05, 0.80) * (1.0 - Y(T, 0.95, Sure)) : Y(T, 0.0, 0.50) * (1.0 - Y(T, 0.65, Sure));
		const FVector Alt(24, 14, -34);
		FVector El = FMath::Lerp(Alt, Halka, Git) + FVector(-3.0, 0, 3.0) * FMath::Sin(PI * Git);
		Menzil(El);
		const bool bGor = bAs ? T < EtkiAni + 0.10 : T > EtkiAni;
		const double Sallan = FMath::Sin(T * 7.0) * 6.0 * (bAs ? 1.0 - Git : 1.0);
		const FVector Dy = KT.InverseTransformVectorNoScale(FVector(0, 0, 1));   // zincir hep dünya aşağısına sarkar
		const FQuat Q = Eksenden(FVector(0, 0, 1), FVector(1, 0, 0), Dy.RotateAngleAxis(Sallan, FVector(1, 0, 0)), FVector(-1, 0, 0));
		PropKoy(Prop0, El - Dy * 2.0, Q, 1.0, bGor);
		KulKavra(Sag, El, FVector(0.1, -1, 0), FVector(0.95, 0, -0.25), 0.6, bGor ? KIV_KAVRA : KIV_GEVSEK, Dt);
		if (T > (bAs ? 0.10 : 0.50)) { KulSesCal(0, TEXT("/Game/Audio/Eylem/Zincir"), 0.6f, 1.f); }
		break;
	}
	case EKullanma::Kilit:
	{
		const double Git = Y(T, 0.0, 0.38) * (1.0 - Y(T, 0.78, Sure));
		const FVector D = FVector(HedefK.X, HedefK.Y, HedefK.Z).GetSafeNormal();
		const FVector Uc = FMath::Lerp(FVector(22, 18, -36), HedefK + D * (1.6 * Y(T, 0.36, 0.46)), Git);
		const double Don = 80.0 * Y(T, 0.48, 0.68) * (1.0 - Y(T, 0.80, 0.95));
		const FVector Bas = Yuk.RotateAngleAxis(Don, D);
		const double S = 0.24;
		const FQuat Q = Eksenden(FVector(0, -1, 0), FVector(1, 0, 0), D, Bas);
		Menzil(Uc - D * 12.0);
		PropKoy(Prop0, Uc - D * (21.0 * S), Q, S, true);
		KulTutam(Sag, Uc - D * (34.0 * S), D, Bas, Dt);
		if (T > 0.40) { KulSesCal(0, TEXT("/Game/Audio/Eylem/Anahtar_Don"), 0.7f, 1.f); }
		break;
	}
	default: break;
	}

	// Tek elli hareketlerde sol kol kadraj dışında bekler.
	if (KulTur == EKullanma::Yak || KulTur == EKullanma::As || KulTur == EKullanma::Al || KulTur == EKullanma::Kilit)
	{
		KulCoz(Sol, SolAlt, FVector(0.8, 0.2, -0.3), FVector(0, 1, 0), KIV_GEVSEK, Dt);
	}
	Mesh->YerelSifirla();

	if (!bKulEtki && T >= EtkiAni && Dondur < 0.f)
	{
		bKulEtki = true;
		TFunction<void()> F = MoveTemp(KulEtki);
		KulEtki = nullptr;
		if (F) { F(); }
	}
}

// Test: mahzen.KullanmaTest <1 panzehir|2 gaz|3 pil|4 yak|5 as|6 al|7 kilit>  (etkisi yok, yalnız hareket)
static FAutoConsoleCommandWithWorldAndArgs GKullanmaTest(TEXT("mahzen.KullanmaTest"),
	TEXT("mahzen.KullanmaTest <1-7>: kullanma animasyonunu etkisiz oynatir (1 panzehir 2 gaz 3 pil 4 yak 5 as 6 al 7 kilit)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
	{
		APawn* P = W ? UGameplayStatics::GetPlayerPawn(W, 0) : nullptr;
		const int32 N = A.Num() > 0 ? FMath::Clamp(FCString::Atoi(*A[0]), 1, 7) : 1;
		if (UElBileseni* E = UElBileseni::Bul(P)) { E->KullanmaBitir(); }
		const bool b = UElBileseni::KullanmaBaslat(P, static_cast<EKullanma>(N), []() { UE_LOG(LogTemp, Log, TEXT("KullanmaTest: etki ani")); });
		UE_LOG(LogTemp, Log, TEXT("KullanmaTest: %d basladi=%d"), N, b ? 1 : 0);
	}));
