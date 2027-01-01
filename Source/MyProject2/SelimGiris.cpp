// Memur Selim (yaka 417): Karakol'un açılışındaki yüz yüze konuşma, sonra masasında çalışması.
// Her makine kendi kopyasını gösterir; sunucu yalnız oyuncuları masanın karşısına taşır.
// KATİL OLDUĞU HİÇBİR YERDE BELLİ EDİLMEZ (finale kadar).
#include "AudioFunctionLibrary.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/GameViewportClient.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "EtkilesimSunucu.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

#include "GirisSekansi.h"
#include "HAL/IConsoleManager.h"
#include "KarakolDava.h"
#include "Kismet/GameplayStatics.h"
#include "MahzenAyar.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "OyunDurumu.h"
#include "OyunSonu.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Styling/CoreStyle.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SLeafWidget.h"

static TAutoConsoleVariable<int32> CVarSelimGiris(TEXT("mahzen.SelimGiris"), 1, TEXT("Karakol açılışında Selim'le konuşma: 1 açık, 0 kapalı."));
static TAutoConsoleVariable<float> CVarSelimIsik(TEXT("mahzen.SelimIsik"), 1.f, TEXT("Konuşma sırasındaki masa ışığının çarpanı."));

namespace SelimNS
{
	const FVector GYer(2922.f, 168.f, 648.f);          // sandalyesi; yüzü +Y'ye (masaya) bakar
	const FVector GKamera(2922.f, 306.f, 781.f), GYuz(2922.f, 176.f, 773.f);
	const FVector GBaslangic(1350.f, -700.f, 754.f);   // haritadaki PlayerStart
	constexpr float GYon = 0.f;                        // modelin +Y'ye bakması için gereken dönüş
	constexpr int32 O_MEMUR = 3;

	struct FCumle { const TCHAR* Yazi; float Bas, Son; };   // Bas-Son: mırıldanma kaydında çalınacak parça (sn)
	const FCumle GCumle[] = {
		{ TEXT("Geç kaldınız."), 6.75f, 7.85f },
		{ TEXT("Dün gece iki kız çocuğu kaçtı buradan."), 27.75f, 30.15f },
		{ TEXT("Biri daha bebek."), 2.05f, 3.5f },
		{ TEXT("Büyü var diyorlar üzerlerinde. Lanetliymişler."), 10.2f, 12.5f },
		{ TEXT("Ben karışmam."), 24.05f, 25.75f },
		{ TEXT("Arayacaksanız arayın."), 18.35f, 19.35f },
		{ TEXT("Ama bulduğunuz her şeyi önce bana gösterin."), 19.5f, 21.45f } };
	constexpr int32 GAdet = UE_ARRAY_COUNT(GCumle);
	// Kaydın ses şiddeti, saniyede 20 değer (0-9): ağız buna göre açılır.
	const char* const GZarf = "00101000110113110111100001100100000001011135557776899999868878877566563220000001000000000000000000000000000000699998531100000000000000000000159999867878876421000000100000110000000000000000000001000010210000000000000001999999776567853565357779874566667532233269984695632211000000000000000000000000000000000000000000000000014999961111011113310000000000000000000000000000000899877544544321000000000499986668989974499874312269510000000000011000000000001110001111000102210000000000010100000000000000000000000245699954345666769963233211000000000000000000000000000000000000000599865422465787776766565455775323455643455323210000000000000000000";

	float CumleSuresi(int32 i) { return FMath::Max(GCumle[i].Son - GCumle[i].Bas + .7f, 1.f + .055f * FCString::Strlen(GCumle[i].Yazi)); }

	/** Üstte ve altta siyah şerit, altta söylenen söz. */
	class SSelimYazi : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SSelimYazi) {} SLATE_END_ARGS()
		void Construct(const FArguments&) { SetCanTick(false); Font.Reset(LoadObject<UFont>(nullptr, TEXT("/Game/Mahzen/UI/F_Mahzen.F_Mahzen"))); }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(100, 100); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& O, int32 L, const FWidgetStyle&, bool) const override
		{
			const FVector2f B = FVector2f(G.GetLocalSize()); const float Ol = B.Y / 1080.f, H = 118 * Ol * Serit;
			const FSlateBrush* Bz = FCoreStyle::Get().GetBrush("WhiteBrush");
			auto Dol = [&](FVector2f Y, FVector2f S, FLinearColor C) { FSlateDrawElement::MakeBox(O, ++L, G.ToPaintGeometry(S, FSlateLayoutTransform(Y)), Bz, ESlateDrawEffect::None, C); };
			if (Karanlik > .003f) { Dol(FVector2f::ZeroVector, B, FLinearColor(0, 0, 0, Karanlik)); }
			Dol(FVector2f::ZeroVector, FVector2f(B.X, H), FLinearColor::Black); Dol(FVector2f(0, B.Y - H), FVector2f(B.X, H), FLinearColor::Black);
			const TSharedRef<FSlateFontMeasure> M = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
			auto Yaz = [&](const FString& S, int32 Boy, float Y, FLinearColor C)
			{
				const int32 Pt = FMath::Max(8, FMath::RoundToInt(Boy * Ol)); const FSlateFontInfo F = Font ? FSlateFontInfo(Font.Get(), Pt) : FCoreStyle::GetDefaultFontStyle("Regular", Pt);
				const float X = (B.X - float(M->Measure(S, F).X)) * .5f; FLinearColor G2(0, 0, 0, C.A * .8f);
				FSlateDrawElement::MakeText(O, ++L, G.ToPaintGeometry(B, FSlateLayoutTransform(FVector2f(X + 2 * Ol, Y + 2 * Ol))), S, F, ESlateDrawEffect::None, G2);
				FSlateDrawElement::MakeText(O, ++L, G.ToPaintGeometry(B, FSlateLayoutTransform(FVector2f(X, Y))), S, F, ESlateDrawEffect::None, C);
			};
			if (!Metin.IsEmpty()) { Yaz(Metin, 27, B.Y - 92 * Ol, FLinearColor(.86f, .82f, .72f, Parlak)); }
			if (Serit > .95f) { Yaz(Ipucu, 12, B.Y - 30 * Ol, FLinearColor(.45f, .42f, .36f, .8f)); }
			return L;
		}
		FString Metin, Ipucu; float Parlak = 0, Serit = 0, Karanlik = 1; TStrongObjectPtr<UFont> Font;
	};

	enum class EDurum : uint8 { Bekle, Konus, Calis, Gitti };
	struct FSelim
	{
		TWeakObjectPtr<AKarakolDava> Dava; TWeakObjectPtr<USkeletalMeshComponent> Govde; TWeakObjectPtr<UBoxComponent> Engel; TWeakObjectPtr<UPointLightComponent> Isik;
		TWeakObjectPtr<UAudioComponent> Ses; TWeakObjectPtr<ACameraActor> Kamera; TWeakObjectPtr<APlayerController> PC; TSharedPtr<SSelimYazi> Ekran;
		TArray<TWeakObjectPtr<APawn>> Yerlesen;
		EDurum Durum = EDurum::Bekle; int32 Cumle = -1; float T = 0, CT = 0, Yas = 0, Kirp = 2, Bak = 0, BakBekle = 0;
		TMap<FName, float> M;
	};
	TArray<TSharedPtr<FSelim>> Hepsi;
	FSelim* Bul(const AKarakolDava* A) { for (const TSharedPtr<FSelim>& S : Hepsi) { if (S->Dava.Get() == A) { return S.Get(); } } return nullptr; }
	FSelim* Bul(const UWorld* W) { for (const TSharedPtr<FSelim>& S : Hepsi) { if (S->Dava.IsValid() && S->Dava->GetWorld() == W) { return S.Get(); } } return nullptr; }

	void Mimik(FSelim& S, const TCHAR* Ad, float Hedef, float Hiz, float Dt)
	{
		float& V = S.M.FindOrAdd(FName(Ad)); V = FMath::FInterpTo(V, Hedef, Dt, Hiz); if (S.Govde.IsValid()) { S.Govde->SetMorphTarget(FName(Ad), V); }
	}

	void SahneKapat(FSelim& S)
	{
		if (S.Ekran.IsValid() && GEngine && GEngine->GameViewport) { GEngine->GameViewport->RemoveViewportWidgetContent(S.Ekran.ToSharedRef()); }
		S.Ekran.Reset();
		if (S.Ses.IsValid()) { S.Ses->FadeOut(.3f, 0.f); }
		if (S.PC.IsValid())
		{
			S.PC->SetIgnoreMoveInput(false); S.PC->SetIgnoreLookInput(false);
			if (S.Kamera.IsValid() && S.PC->GetViewTarget() == S.Kamera.Get() && S.PC->GetPawn()) { S.PC->SetViewTargetWithBlend(S.PC->GetPawn(), .9f, VTBlend_EaseInOut, 2.f); }
		}
		if (S.Kamera.IsValid()) { S.Kamera->SetLifeSpan(1.5f); }
		S.PC.Reset();
	}

	void CumleBaslat(FSelim& S, int32 i)
	{
		S.Cumle = i; S.CT = 0;
		if (i >= GAdet) { SahneKapat(S); S.Durum = EDurum::Calis; UE_LOG(LogTemp, Log, TEXT("SelimGiris: konusma bitti (%.1f sn)"), S.T); return; }
		if (S.Ses.IsValid()) { S.Ses->SetVolumeMultiplier(.75f); S.Ses->Play(GCumle[i].Bas); }
	}

	void SahneBaslat(FSelim& S, APlayerController* PC)
	{
		S.Durum = EDurum::Konus; S.T = 0; S.Cumle = -1; S.CT = 0; S.PC = PC;
		PC->SetIgnoreMoveInput(true); PC->SetIgnoreLookInput(true);
		if (APawn* P = PC->GetPawn()) { PC->SetControlRotation((GYuz - (P->GetActorLocation() + FVector(0, 0, 60))).Rotation()); }
		FActorSpawnParameters Sp; Sp.ObjectFlags |= RF_Transient; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ACameraActor* K = PC->GetWorld()->SpawnActor<ACameraActor>(GKamera, (GYuz - GKamera).Rotation(), Sp))
		{
			K->GetCameraComponent()->SetFieldOfView(48.f); K->GetCameraComponent()->bConstrainAspectRatio = false; S.Kamera = K; PC->SetViewTarget(K);
		}
		if (GEngine && GEngine->GameViewport)
		{
			S.Ekran = SNew(SSelimYazi).Visibility(EVisibility::HitTestInvisible); S.Ekran->Ipucu = UMahzenAyar::TusHarfi(TEXT("NotKapi")) + TEXT(": geç");
			GEngine->GameViewport->AddViewportWidgetContent(S.Ekran.ToSharedRef(), 74);
		}
		UE_LOG(LogTemp, Log, TEXT("SelimGiris: konusma basladi"));
	}

	/** Sunucu: haritanın girişinde doğan oyuncu Selim'in masasının karşısında başlar. */
	void Yerlestir(FSelim& S)
	{
		for (APawn* P : UEtkilesimSunucu::YasayanOyuncular(S.Dava.Get()))
		{
			if (!P || S.Yerlesen.Contains(P)) { continue; }
			const int32 n = S.Yerlesen.Add(P);
			if (FVector::Dist2D(P->GetActorLocation(), GBaslangic) > 700) { continue; }   // kayıttan dönen ya da zaten içerideki oyuncu
			const float Kay[4] = { 0.f, -75.f, 75.f, -150.f };
			P->TeleportTo(FVector(GYer.X + Kay[n % 4], 372.f, GYer.Z + 98.f), FRotator(0, -90, 0), false, true);
			UE_LOG(LogTemp, Log, TEXT("SelimGiris: %s masaya alindi %s"), *P->GetName(), *P->GetActorLocation().ToCompactString());
		}
	}

	// ------------------------------------------------------------ sigara (yalnız görsel)
	// Sigaranın yanan ucunun Selim'e göre yeri (cm); memur_oyun.py "UC" satırlarından.
	const FVector GUcMasa(-26.5f, 46.8f, 88.5f), GUcOrta(-12.1f, 39.7f, 105.9f), GUcAgiz(-.8f, 16.4f, 126.3f), GUcPaket(10.5f, 4.6f, 0.f), GAgiz(0.f, 12.f, 126.5f);
	constexpr float GNefesBas[3] = { 14.f, 24.f, 34.f }, GSigaraSon = 46.f;
	struct FPuf { TWeakObjectPtr<UStaticMeshComponent> C; TWeakObjectPtr<UMaterialInstanceDynamic> M; FVector Yer = FVector::ZeroVector, Hiz = FVector::ZeroVector; float Yas = 99, Omur = 1, Boy = 1, Koyu = 0, Don = 0; };
	struct FSigara
	{
		float T = -1, Bekle = 6, Agizda = 0, Uretim = 0, Ufle = 0; int32 Ses = 0; bool bIlk = true;
		TArray<FPuf> Puf; TWeakObjectPtr<UPointLightComponent> Alev; TWeakObjectPtr<UMaterialInstanceDynamic> Kor; TWeakObjectPtr<AActor> Tek; TMap<FName, bool> Acik;
	};
	TMap<const AKarakolDava*, TSharedPtr<FSigara>> GSigara;

	void Bolum(FSelim& S, FSigara& G, const TCHAR* Ad, bool b)
	{
		if (const bool* E = G.Acik.Find(FName(Ad))) { if (*E == b) { return; } } G.Acik.Add(FName(Ad), b);
		const int32 i = S.Govde->GetMaterialIndex(FName(*(FString(TEXT("M_")) + Ad))); if (i != INDEX_NONE) { S.Govde->ShowMaterialSection(i, i, b, 0); }
	}

	void SigaraKur(FSelim& S, AActor* IA)
	{
		TSharedPtr<FSigara> G = MakeShared<FSigara>(); GSigara.Add(S.Dava.Get(), G);
		for (const TCHAR* Ad : { TEXT("Sigara"), TEXT("Kor"), TEXT("Cakmak"), TEXT("Alev") }) { Bolum(S, *G, Ad, false); }
		const int32 k = S.Govde->GetMaterialIndex(TEXT("M_Kor")); if (k != INDEX_NONE) { G->Kor = S.Govde->CreateDynamicMaterialInstance(k); }
		const int32 a = S.Govde->GetMaterialIndex(TEXT("M_Alev")); if (a != INDEX_NONE) { if (UMaterialInstanceDynamic* M = S.Govde->CreateDynamicMaterialInstance(a)) { M->SetScalarParameterValue(TEXT("Parlak"), 60000.f); } }
		UPointLightComponent* I = NewObject<UPointLightComponent>(IA); I->SetMobility(EComponentMobility::Movable); I->SetupAttachment(IA->GetRootComponent()); I->bUseInverseSquaredFalloff = false; I->LightFalloffExponent = 2.f; I->SetAttenuationRadius(95); I->SetCastShadows(false); I->SetLightColor(FLinearColor(1.f, .55f, .2f)); I->SetIntensity(0); I->RegisterComponent(); G->Alev = I;
		UStaticMesh* Dz = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")); UMaterialInterface* Mt = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Mahzen/Selim/M_Selim_Duman.M_Selim_Duman"));
		for (int32 i = 0; i < 46 && Dz && Mt; ++i)
		{
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(IA); C->SetStaticMesh(Dz); C->SetMobility(EComponentMobility::Movable); C->SetUsingAbsoluteLocation(true); C->SetUsingAbsoluteRotation(true); C->SetUsingAbsoluteScale(true); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false); C->SetCanEverAffectNavigation(false); C->SetVisibility(false); C->SetupAttachment(IA->GetRootComponent()); C->RegisterComponent();
			FPuf P; P.C = C; P.M = C->CreateDynamicMaterialInstance(0, Mt); G->Puf.Add(P);
		}
		// Masadaki paket elinin yetişeceği yere gelsin (yalnız bu oyunda, harita değişmez).
		for (TActorIterator<AStaticMeshActor> It(IA->GetWorld()); It; ++It)
		{
			UStaticMeshComponent* C = It->GetStaticMeshComponent(); if (!C || !C->GetStaticMesh() || !C->GetStaticMesh()->GetName().StartsWith(TEXT("cigarette_pack")) || FVector::Dist2D(C->Bounds.Origin, FVector(2907, 260, 0)) > 12) { continue; }
			C->SetMobility(EComponentMobility::Movable); It->AddActorWorldOffset(FVector(-1, -34, 0)); if (C->GetStaticMesh()->GetName() == TEXT("cigarette_pack_cigarette")) { G->Tek = *It; }
		}
	}

	void DumanVer(FSigara& G, const FVector& K, const FVector& Hiz, float Omur, float Boy, float Koyu)
	{
		for (FPuf& P : G.Puf) { if (P.Yas >= P.Omur) { P.Yas = 0; P.Omur = Omur; P.Yer = K; P.Hiz = Hiz; P.Boy = Boy; P.Koyu = Koyu; P.Don = FMath::FRandRange(0.f, 360.f); return; } }
	}

	/** Sıradaki sigara anını uygular; dönen değer: sigara ağza ne kadar yakın (0-1). */
	void SigaraTik(FSelim& S, FSigara& G, float Dt, bool bOlur, const APlayerController* PC)
	{
		auto Ara = [](float a, float b, float x) { return FMath::SmoothStep(a, b, x); };
		if (!bOlur) { if (G.T >= 0) { G.T = -1; G.Bekle = 8; } }
		else if (G.T < 0) { G.Bekle -= Dt; if (G.Bekle <= 0) { G.T = 0; G.Ses = 0; } }
		else { G.T += Dt; if (G.T > GSigaraSon) { G.T = -1; G.Bekle = FMath::FRandRange(40.f, 75.f); } }
		const float T = G.T; const bool bVar = T >= 0;
		float Pk = 0, Ag = 0, At = 0, Cek = 0; G.Ufle = 0;
		if (bVar)
		{
			Pk = Ara(.1f, 1.f, T) * (1 - Ara(1.3f, 2.2f, T)) + .6f * Ara(43.2f, 44.1f, T) * (1 - Ara(44.7f, 45.8f, T));
			Ag = Ara(1.4f, 2.8f, T) * (1 - Ara(6.9f, 8.3f, T)); At = Ara(2.5f, 3.8f, T) * (1 - Ara(5.6f, 6.9f, T)); Cek = Ara(4.9f, 5.4f, T) * (1 - Ara(6.5f, 7.f, T)); if (T > 7.9f && T < 9.9f) { G.Ufle = 1; }
			for (float B : GNefesBas) { Ag += Ara(B, B + 1.4f, T) * (1 - Ara(B + 3.2f, B + 4.6f, T)); Cek += Ara(B + 1.5f, B + 1.9f, T) * (1 - Ara(B + 2.9f, B + 3.3f, T)); if (T > B + 4.1f && T < B + 6.2f) { G.Ufle = 1; } }
		}
		G.Agizda = Ag;
		const float AgO = Ag < .5f ? 2 * Ag : 2 - 2 * Ag, AgA = FMath::Max(0.f, 2 * Ag - 1), AtO = At < .5f ? 2 * At : 2 - 2 * At, AtA = FMath::Max(0.f, 2 * At - 1);
		S.Govde->SetMorphTarget(TEXT("SigPaket"), Pk); S.Govde->SetMorphTarget(TEXT("SigOrta"), AgO); S.Govde->SetMorphTarget(TEXT("SigAgiz"), AgA); S.Govde->SetMorphTarget(TEXT("AtesOrta"), AtO); S.Govde->SetMorphTarget(TEXT("AtesAgiz"), AtA);
		const bool bSig = T > 1.05f && T < 44.3f, bAlev = T > 4.35f && T < 5.5f, bKor = T > 4.8f && T < 44.3f;
		Bolum(S, G, TEXT("Sigara"), bSig); Bolum(S, G, TEXT("Kor"), bSig); Bolum(S, G, TEXT("Cakmak"), At > .3f); Bolum(S, G, TEXT("Alev"), bAlev);
		if (G.Kor.IsValid() && bSig) { G.Kor->SetScalarParameterValue(TEXT("Parlak"), bKor ? 260.f + 1500.f * Cek + 60.f * FMath::Sin(T * 7.f) : 0.f); }
		if (bSig && G.bIlk) { G.bIlk = false; if (G.Tek.IsValid()) { G.Tek->SetActorHiddenInGame(true); } }   // ilk sigara paketten çıkık duran
		const FVector Uc = GYer + GUcMasa + GUcPaket * Pk + (GUcOrta - GUcMasa) * AgO + (GUcAgiz - GUcMasa) * AgA;
		if (G.Alev.IsValid()) { const float H = (bAlev ? 14000.f + 3000.f * FMath::Sin(T * 31.f) * FMath::Sin(T * 17.f)   : bKor ? 2200.f * Cek : 0.f) * CVarSelimIsik.GetValueOnGameThread(); if (G.Alev->Intensity != H) { G.Alev->SetIntensity(H); G.Alev->SetWorldLocation(Uc + FVector(0, 5, 3)); } }
		auto Cal = [&](int32 n, float An, const TCHAR* Yol, float Sd) { if (T > An && G.Ses == n) { ++G.Ses; if (USoundBase* X = LoadObject<USoundBase>(nullptr, Yol)) { UGameplayStatics::SpawnSoundAtLocation(S.Dava.Get(), X, Uc, FRotator::ZeroRotator, Sd, 1.f, 0.f, LoadObject<USoundAttenuation>(nullptr, TEXT("/Engine/EngineSounds/DefaultAttenuation.DefaultAttenuation"), nullptr, LOAD_NoWarn | LOAD_Quiet)); } } };
		if (bVar && PC && PC->GetPawn() && FVector::Dist(PC->GetPawn()->GetActorLocation(), GYer) < 700) { Cal(0, 4.1f, TEXT("/Game/Audio/Eylem/Cakmak_Cak.Cakmak_Cak"), .45f); Cal(1, 4.35f, TEXT("/Game/Audio/Eylem/Cakmak_Yan.Cakmak_Yan"), .4f); }

		G.Uretim -= Dt;
		if (G.Uretim <= 0 && bVar)
		{
			if (G.Ufle > 0) { G.Uretim = .16f; DumanVer(G, GYer + GAgiz + FVector(0, 3, 0), FVector(FMath::FRandRange(-5.f, 5.f), FMath::FRandRange(24.f, 36.f), FMath::FRandRange(-1.f, 6.f)), FMath::FRandRange(2.4f, 3.6f), 23.f, .46f); }
			else if (bKor) { G.Uretim = .13f; DumanVer(G, Uc, FVector(FMath::FRandRange(-1.5f, 1.5f), FMath::FRandRange(-1.f, 1.f), FMath::FRandRange(9.f, 13.f)), 2.6f, 5.5f, .36f); }
		}
		FVector Kam = GYer + FVector(0, 200, 130); if (PC) { FRotator R; PC->GetPlayerViewPoint(Kam, R); }
		// Duman kendi ışımaz: masa ışığı ve üstüne tutulan fener kadar görünür.
		float Aydin = S.Isik.IsValid() ? 15.f + S.Isik->Intensity * .12f : 15.f; if (bAlev) { Aydin += 500; }
		if (const APawn* Oy = PC ? PC->GetPawn() : nullptr)
		{
			TArray<USpotLightComponent*> Fn; Oy->GetComponents(Fn); const FVector Yon = GYer + GAgiz - Oy->GetActorLocation() - FVector(0, 0, 40);
			for (const USpotLightComponent* F : Fn) { if (F->GetVisibleFlag() && F->Intensity > 1000.f) { Aydin += 560.f * FMath::SmoothStep(.80f, .97f, float(F->GetForwardVector() | Yon.GetSafeNormal())) * FMath::Clamp(1.4f - float(Yon.Size()) / 700.f, 0.f, 1.f); break; } }
		}
		for (FPuf& P : G.Puf)
		{
			if (!P.C.IsValid()) { continue; } const bool b = P.Yas < P.Omur; if (P.C->IsVisible() != b) { P.C->SetVisibility(b); } if (!b) { continue; }
			P.Yas += Dt; const float a = FMath::Clamp(P.Yas / P.Omur, 0.f, 1.f); P.Hiz *= FMath::Exp(-.9f * Dt); P.Hiz.Z += 3.5f * Dt; P.Yer += P.Hiz * Dt + FVector(FMath::Sin(P.Yas * 2.2f + P.Don) * 1.6f * Dt, 0, 0);
			P.C->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZX(Kam - P.Yer, FVector(FMath::Cos(P.Don), 0, FMath::Sin(P.Don))).ToQuat(), P.Yer, FVector(P.Boy * (.3f + 1.5f * a) / 100.f)));
			if (P.M.IsValid()) { P.M->SetScalarParameterValue(TEXT("Aydin"), Aydin); P.M->SetScalarParameterValue(TEXT("Koyu"), P.Koyu * FMath::Min(1.f, a * 7.f) * FMath::Square(1 - a)); }
		}
	}

	bool Hazir(const UWorld* W)
	{
		const UGirisSekansi* G = W->GetSubsystem<UGirisSekansi>();
		return UOyunDurumu::Mod() == EOyunModu::Oynanis && !UOyunDurumu::BeklemedeMi() && !UOyunSonu::Aktif() && !W->IsPaused() && UGameplayStatics::GetGlobalTimeDilation(W) > .5f && !(G && G->SekansAktifMi());
	}
}

/** Karakol kurulunca (her makinede) Selim'i sandalyesine oturtur. */
void SelimKur(AKarakolDava* A)
{
	using namespace SelimNS;
	if (!A || Bul(A)) { return; }
	USkeletalMesh* Sk = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Mahzen/Selim/SK_MemurSelim2.SK_MemurSelim2"));
	if (!Sk) { UE_LOG(LogTemp, Error, TEXT("SelimGiris: model yok")); return; }
	TSharedPtr<FSelim> S = MakeShared<FSelim>(); S->Dava = A;
	auto Hazirla = [A](USceneComponent* C, const FVector& K, const FRotator& R) { C->SetUsingAbsoluteLocation(true); C->SetUsingAbsoluteRotation(true); C->SetUsingAbsoluteScale(true); C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(A->GetRootComponent()); C->RegisterComponent(); C->SetWorldLocationAndRotation(K, R); };
	USkeletalMeshComponent* G = NewObject<USkeletalMeshComponent>(A); G->SetSkeletalMesh(Sk); G->SetCollisionEnabled(ECollisionEnabled::NoCollision); G->SetCanEverAffectNavigation(false); G->SetBoundsScale(1.3f); Hazirla(G, GYer, FRotator(0, GYon, 0)); S->Govde = G;
	UBoxComponent* E = NewObject<UBoxComponent>(A); E->SetBoxExtent(FVector(34, 34, 75)); E->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); E->SetCollisionResponseToAllChannels(ECR_Ignore); E->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block); E->SetCanEverAffectNavigation(false); Hazirla(E, GYer + FVector(0, -6, 75), FRotator::ZeroRotator); S->Engel = E;
	// Işık ayrı ve bağlı bir aktörde: IsikButcesi kendi başına duran aktörlerin ışığını ilk gördüğü değere (0) sabitliyor.
	FActorSpawnParameters Sp; Sp.ObjectFlags |= RF_Transient; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AActor* IA = A->GetWorld()->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Sp))
	{
		UPointLightComponent* I = NewObject<UPointLightComponent>(IA); I->SetMobility(EComponentMobility::Movable); IA->SetRootComponent(I); I->bUseInverseSquaredFalloff = false; I->LightFalloffExponent = 2.5f;
		I->SetAttenuationRadius(260); I->SetCastShadows(false); I->SetLightColor(FLinearColor(1.f, .78f, .52f)); I->SetIntensity(0); I->RegisterComponent();
		IA->AttachToActor(A, FAttachmentTransformRules::KeepWorldTransform); IA->SetActorLocation(GYer + FVector(-48, 112, 152)); S->Isik = I; SigaraKur(*S, IA);
	}
	if (USoundBase* Ss = UAudioFunctionLibrary::HaritaSesi(TEXT("Kar_SelimMiril"))) { UAudioComponent* C = NewObject<UAudioComponent>(A); C->bAutoActivate = false; C->bAutoDestroy = false; C->bIsUISound = false; C->SetSound(Ss); C->bAllowSpatialization = false; Hazirla(C, GYuz, FRotator::ZeroRotator); S->Ses = C; }
	else { UE_LOG(LogTemp, Warning, TEXT("SelimGiris: mirildanma sesi yok, sessiz surer")); }
	// Sandalye haritada yan dönük: sırtlığı Selim'in arkasına gelsin (yalnız bu oyunda, harita değişmez).
	for (TActorIterator<AStaticMeshActor> It(A->GetWorld()); It; ++It)
	{
		UStaticMeshComponent* C = It->GetStaticMeshComponent(); if (!C || !C->GetStaticMesh() || C->GetStaticMesh()->GetName() != TEXT("office_chair") || FVector::Dist2D(C->Bounds.Origin, GYer) > 45) { continue; }
		C->SetMobility(EComponentMobility::Movable); const FVector O = C->Bounds.Origin; It->AddActorWorldRotation(FRotator(0, 90, 0)); It->AddActorWorldOffset(FVector(GYer.X - C->Bounds.Origin.X, GYer.Y - 16 - C->Bounds.Origin.Y, O.Z - C->Bounds.Origin.Z)); break;
	}
	Hepsi.RemoveAll([](const TSharedPtr<FSelim>& X) { return !X->Dava.IsValid(); }); Hepsi.Add(S);
}

void SelimTik(AKarakolDava* A, float Dt)
{
	using namespace SelimNS;
	FSelim* S = Bul(A); if (!S || !S->Govde.IsValid()) { return; }
	UWorld* W = A->GetWorld(); S->Yas += Dt;
	if (A->HasAuthority() && S->Yas > .3f) { Yerlestir(*S); }
	APlayerController* PC = W->GetFirstPlayerController(); APawn* P = PC && PC->IsLocalController() ? PC->GetPawn() : nullptr;
	const double U = P ? FVector::Dist2D(P->GetActorLocation(), GYer) : 1e9;

	if (S->Durum == EDurum::Bekle)
	{
		bool bIs = false; for (int32 i = 0; i < A->Dagitim().N.Num(); ++i) { bIs |= A->Alindi(i); }
		if (CVarSelimGiris.GetValueOnGameThread() == 0 || bIs) { S->Durum = EDurum::Calis; }   // oyun çoktan başlamış: konuşma yok
		else if (P && U < 420 && S->Yas > .6f && Hazir(W)) { SahneBaslat(*S, PC); }
		else if (P && S->Yas > 20.f && U >= 420 && Hazir(W)) { S->Durum = EDurum::Calis; }
	}
	float Agiz = 0, Kas = 0; bool bSahne = S->Durum == EDurum::Konus;
	if (bSahne)
	{
		if (!S->PC.IsValid() || !P || UOyunSonu::Aktif()) { SahneKapat(*S); S->Durum = EDurum::Calis; return; }
		S->T += Dt; S->CT += Dt;
		if (S->Cumle < 0) { if (S->CT > 1.5f) { CumleBaslat(*S, 0); } }
		else if (S->CT > CumleSuresi(S->Cumle)) { CumleBaslat(*S, S->Cumle + 1); }
		bSahne = S->Durum == EDurum::Konus;
		if (bSahne && S->Cumle >= 0)
		{
			const FCumle& C = GCumle[S->Cumle]; const float Z = C.Bas + S->CT;
			if (Z < C.Son) { const float f = Z * 20.f; const int32 i = FMath::Clamp(FMath::FloorToInt(f), 0, 630); Agiz = FMath::Lerp(float(GZarf[i] - '0'), float(GZarf[i + 1] - '0'), f - i) / 9.f; Kas = Agiz * .45f; }
			else if (S->Ses.IsValid() && S->Ses->IsPlaying() && S->Ses->VolumeMultiplier > .5f) { S->Ses->SetVolumeMultiplier(.49f); S->Ses->FadeOut(.15f, 0.f); }
		}
		if (bSahne && S->Ekran.IsValid())
		{
			SSelimYazi& E = *S->Ekran; E.Serit = FMath::InterpEaseOut(0.f, 1.f, FMath::Clamp(S->T / .8f, 0.f, 1.f), 2.f); E.Karanlik = 1.f - FMath::Clamp((S->T - .15f) / 1.1f, 0.f, 1.f);
			E.Metin = S->Cumle >= 0 ? FString(GCumle[S->Cumle].Yazi) : FString(); E.Parlak = S->Cumle >= 0 ? FMath::Clamp(FMath::Min(S->CT / .2f, (CumleSuresi(S->Cumle) - S->CT) / .2f), 0.f, 1.f) : 0.f; E.Invalidate(EInvalidateWidgetReason::Paint);
		}
		if (S->Kamera.IsValid()) { S->Kamera->SetActorLocation(GKamera + (GYuz - GKamera) * FMath::Min(.13f, S->T * .006f) + FVector(FMath::Sin(S->T * .7f) * .35f, 0, FMath::Sin(S->T * 1.1f) * .25f)); }
	}
	if (S->Isik.IsValid()) { const float H = (bSahne ? 3000.f : S->Durum == EDurum::Gitti ? 0.f : 450.f) * CVarSelimIsik.GetValueOnGameThread(); if (!FMath::IsNearlyEqual(S->Isik->Intensity, H, 1.f)) { S->Isik->SetIntensity(FMath::FInterpTo(S->Isik->Intensity, H, Dt, 2.5f)); } }

	// Beş not bulununca kimse bakmazken kalkar: sandalye boş, masada araba anahtarı.
	if (S->Durum == EDurum::Calis && A->Sayi(EKarTur::Not) == 5)
	{
		FVector Goz(0); FRotator R(0); if (PC) { PC->GetPlayerViewPoint(Goz, R); }
		const bool bOda = P && FKarDagitim::OdaNo(P->GetActorLocation()) == O_MEMUR, bBakiyor = (R.Vector() | (GYuz - Goz).GetSafeNormal()) > .35;
		if (!bOda || !bBakiyor) { S->Durum = EDurum::Gitti; S->Govde->SetVisibility(false); if (S->Engel.IsValid()) { S->Engel->SetCollisionEnabled(ECollisionEnabled::NoCollision); } UE_LOG(LogTemp, Log, TEXT("SelimGiris: Selim masasindan kalkti")); }
	}
	FSigara* Sg = nullptr; if (const TSharedPtr<FSigara>* X = GSigara.Find(A)) { Sg = X->Get(); }
	if (Sg) { SigaraTik(*S, *Sg, Dt, S->Durum == EDurum::Calis && U < 1500, PC); }   // gidince dumanı da dağılsın
	if (S->Durum == EDurum::Gitti || U > 1500) { return; }
	const float Ag = Sg ? Sg->Agizda : 0.f; const bool bSigara = Sg && Sg->T >= 0, bUfle = Sg && Sg->Ufle > 0;

	// Masasında başı önde çalışır; yaklaşana bir an bakıp işine döner.
	const float Yas = S->Yas; S->BakBekle -= Dt; S->Bak -= Dt;
	if (S->Durum == EDurum::Calis && U < 260 && S->BakBekle <= 0) { S->Bak = 2.6f; S->BakBekle = FMath::FRandRange(14.f, 24.f); }
	const bool bBak = S->Bak > 0 && P && Ag < .05f, bIsBasinda = S->Durum == EDurum::Calis && !bBak;
	float Yan = 0; if (bBak) { const FVector D = P->GetActorLocation() - GYer; Yan = FMath::Clamp(static_cast<float>(FMath::Atan2(D.X, D.Y)) / .30f, -1.f, 1.f); }
	else if (bSahne) { Yan = FMath::Sin(Yas * .55f) * .10f; }
	S->Kirp -= Dt; if (S->Kirp < -.13f) { S->Kirp = FMath::FRandRange(2.2f, 5.5f); }
	Mimik(*S, TEXT("Agiz"), Agiz * .75f, 22, Dt); Mimik(*S, TEXT("Dudak"), bUfle || Ag > .8f ? .8f : Agiz > .1f ? .25f + .25f * FMath::Sin(Yas * 9.f) : 0.f, 12, Dt); Mimik(*S, TEXT("Kas"), Kas, 7, Dt);
	Mimik(*S, TEXT("Goz"), S->Kirp < 0 ? 1.f : Ag > .9f ? .35f : bIsBasinda ? .28f : .08f, 30, Dt); Mimik(*S, TEXT("BakAsagi"), bIsBasinda ? 1.f : 0.f, 6, Dt);
	Mimik(*S, TEXT("Egil"), Ag > .02f || bUfle ? .0f : bIsBasinda ? .9f + .05f * FMath::Sin(Yas * .4f) : bBak ? .12f : .05f + Agiz * .10f, Ag > .02f ? 5.f : bIsBasinda ? 2.2f : 4.5f, Dt);
	Mimik(*S, TEXT("Sol"), FMath::Max(0.f, Yan), 4, Dt); Mimik(*S, TEXT("Sag"), FMath::Max(0.f, -Yan), 4, Dt);
	Mimik(*S, TEXT("Yaz"), bIsBasinda && !bSigara ? .5f + .5f * FMath::Sin(Yas * 5.3f) * FMath::Sin(Yas * 1.3f) : 0.f, 8, Dt); Mimik(*S, TEXT("Nefes"), .5f + .5f * FMath::Sin(Yas * 1.5f), 10, Dt);
}

void SelimBitir(AKarakolDava* A) { using namespace SelimNS; GSigara.Remove(A); if (FSelim* S = Bul(A)) { if (S->Durum == EDurum::Konus) { SahneKapat(*S); } if (S->Isik.IsValid() && S->Isik->GetOwner()) { S->Isik->GetOwner()->Destroy(); } } Hepsi.RemoveAll([A](const TSharedPtr<FSelim>& X) { return !X->Dava.IsValid() || X->Dava.Get() == A; }); }

/** Konuşma sürüyor mu: bu sırada eşya yazısı, oda tarama ve benzeri kapalı kalır. */
bool SelimSahnesi(const UWorld* W) { using namespace SelimNS; const FSelim* S = Bul(W); return S && S->Durum == EDurum::Konus; }

/** F: söylenen sözü geçer. Konuşma sürerken tuşu hep yutar. */
bool SelimTusla(const UWorld* W)
{
	using namespace SelimNS;
	FSelim* S = Bul(W); if (!S || S->Durum != EDurum::Konus) { return false; }
	if (S->Cumle >= 0 && S->CT > .25f) { CumleBaslat(*S, S->Cumle + 1); }
	return true;
}

static FAutoConsoleCommandWithWorld GSelimBaslat(TEXT("mahzen.SelimBaslat"), TEXT("Selim'in konusmasini bastan oynatir."), FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* W)
{
	using namespace SelimNS;
	FSelim* S = SelimNS::Bul(W); APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr; if (!S || !PC || !PC->GetPawn()) { UE_LOG(LogTemp, Warning, TEXT("SelimBaslat: once Karakolda oyunu baslat")); return; }
	if (S->Durum == EDurum::Konus) { SahneKapat(*S); } if (S->Govde.IsValid()) { S->Govde->SetVisibility(true); }
	PC->GetPawn()->TeleportTo(FVector(GYer.X, 372.f, GYer.Z + 98.f), FRotator(0, -90, 0), false, true); SahneBaslat(*S, PC);
}));

static FAutoConsoleCommandWithWorld GSelimSigara(TEXT("mahzen.SelimSigara"), TEXT("Selim hemen bir sigara yakar."), FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* W)
{
	using namespace SelimNS;
	FSelim* S = SelimNS::Bul(W); const TSharedPtr<FSigara>* G = S ? GSigara.Find(S->Dava.Get()) : nullptr; if (G) { (*G)->T = -1; (*G)->Bekle = 0; }
}));
