#include "KarakolDava.h"
#include "AudioFunctionLibrary.h"
#include "Camera/PlayerCameraManager.h"
#include "CanSistemi.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Containers/Ticker.h"
#include "ElBileseni.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "EtkilesimIpucuHUD.h"
#include "EtkilesimSunucu.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "KasetIzleyici.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "KizHedefSecici.h"
#include "MahzenAyar.h"
#include "MobilyaYoneticisi.h"
#include "Net/UnrealNetwork.h"
#include "OyunDurumu.h"
#include "OyunSonu.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Sound/SoundBase.h"
#include "Styling/CoreStyle.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include "Widgets/SLeafWidget.h"

float GKizDavaCarpani = 1.f;
/** Dava ekranda kendi "Al" yazısını gösterirken mobilya ve kapı yazısı çıkmasın (MobilyaYoneticisi okur). */
bool GKarIpucuVar = false;
struct FKarCekmece { TWeakObjectPtr<UStaticMeshComponent> B; FVector Yerel = FVector::ZeroVector, Yer = FVector::ZeroVector; int32 Oda = -1; };   // KarakolDagitim.cpp ile aynı
const TArray<FKarCekmece>& KarCekmeceler(const UWorld* W);
static const FKarCekmece* KarCekmece(const UWorld* W, const FVector& Yer) { return KarCekmeceler(W).FindByPredicate([&Yer](const FKarCekmece& C) { return C.Yer.Equals(Yer, .1) && C.B.IsValid(); }); }
static bool KarCekmeceAcik(const UWorld* W, const FKarCekmece& C) { const AMobilyaYoneticisi* M = AMobilyaYoneticisi::Bul(W); return M && M->AktorAcikMi(C.B->GetOwner()); }
extern int32 GKameraAcikSinir;   // GuvenlikKameraAgi.cpp
// SelimGiris.cpp
void SelimKur(AKarakolDava* A); void SelimTik(AKarakolDava* A, float Dt); void SelimBitir(AKarakolDava* A); bool SelimSahnesi(const UWorld* W); bool SelimTusla(const UWorld* W);

namespace
{
	constexpr float GMotorSn = 4.f;       // herkes bindikten sonra kaçış süresi
	constexpr int32 O_GARAJ = 14;
	const FVector GEkranYeri(2951.f, 1285.f, 738.f);   // Kamera odasındaki tüplü televizyon
	const FVector GBavulYeri(965.f, 648.f, 656.f);

	const TCHAR* const GEsyaAd[4] = { TEXT("Cep saati"), TEXT("Plastik ördek"), TEXT("Aile fotoğrafı"), TEXT("Battaniye") };
	// Kızın sakladığı notlar: katili tanıyor ama adını bilmiyor.
	const TCHAR* const GNot[5] = {
		TEXT("O gece eve geldi.\nBabam ona çok kızdı."), TEXT("Ayakkabıları\nçok parlaktı."), TEXT("Babamın saati\nyere düştü.\nBen sakladım."),
		TEXT("Bana parmağıyla\nsus yaptı."), TEXT("Burada da aynı\nayak sesi var.") };
	// Yırtık kâğıdın dört parçası
	const TCHAR* const GKagit[4] = { TEXT("Bebeğim korkma.\nSabah olmadan"), TEXT("buradan çıkacağız.\nKimsesizler"), TEXT("Yurdu'na gideceğiz.\nOrada yatak varmış."), TEXT("Kimse bizi\nayırmayacak.") };

	FVector PanoYeri(int32 i) { return i < 5 ? FVector(3.f, -78.f + (i % 2) * 44.f, 42.f - (i / 2) * 38.f) : FVector(3.f, 32.f + ((i - 5) % 2) * 44.f, 20.f - ((i - 5) / 2) * 36.f); }
	int32 BitSay(int64 V) { return FMath::CountBits(static_cast<uint64>(V)); }

	void OzYaz(AActor* A, const TCHAR* Ad, bool b) { if (const FBoolProperty* P = FindFProperty<FBoolProperty>(A->GetClass(), Ad)) { P->SetPropertyValue_InContainer(A, b); } }
	bool OzOku(const AActor* A, const TCHAR* Ad) { const FBoolProperty* P = FindFProperty<FBoolProperty>(A->GetClass(), Ad); return P && P->GetPropertyValue_InContainer(A); }

	void CantayaKoy(APawn* P, const FString& Ad)
	{
		FArrayProperty* Dizi = UEtkilesimSunucu::CantaOzelligi(P);
		if (!Dizi) { return; }
		FScriptArrayHelper Y(Dizi, Dizi->ContainerPtrToValuePtr<void>(P));
		const int32 i = Y.AddValue();
		CastField<FStrProperty>(Dizi->Inner)->SetPropertyValue(Y.GetRawPtr(i), Ad);
	}

	// ------------------------------------------------------------ bulunan yazıyı okuma ekranı
	class SKarOku : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SKarOku) {} SLATE_END_ARGS()
		void Construct(const FArguments&) { SetCanTick(false); Font.Reset(LoadObject<UFont>(nullptr, TEXT("/Game/assetler/Notlar/Fontlar/F_Caveat.F_Caveat"))); }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(100, 100); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& O, int32 L, const FWidgetStyle&, bool) const override
		{
			const FVector2f B = FVector2f(G.GetLocalSize()); const float Ol = B.Y / 1080.f, A = FMath::Clamp(static_cast<float>(FPlatformTime::Seconds() - Bas) / .35f, 0.f, 1.f);
			const TSharedRef<FSlateFontMeasure> M = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
			const FSlateFontInfo Fn = Font ? FSlateFontInfo(Font.Get(), FMath::Max(8, FMath::RoundToInt((Satir.Num() > 7 ? 26 : 36) * Ol))) : FCoreStyle::GetDefaultFontStyle("Regular", 20);
			const FSlateFontInfo Kc = FCoreStyle::GetDefaultFontStyle("Regular", FMath::Max(8, FMath::RoundToInt(13 * Ol)));
			const float Sy = M->GetMaxCharacterHeight(Fn) * 1.06f; float En = 380 * Ol; for (const FString& S : Satir) { En = FMath::Max(En, float(M->Measure(S, Fn).X)); }
			const FVector2f Bo(En + 110 * Ol, Sy * Satir.Num() + 110 * Ol), P((B - Bo) * .5f); const FSlateBrush* Bz = FCoreStyle::Get().GetBrush("WhiteBrush");
			auto Dol = [&](FVector2f Y, FVector2f S, FLinearColor C) { C.A *= A; FSlateDrawElement::MakeBox(O, ++L, G.ToPaintGeometry(S, FSlateLayoutTransform(Y)), Bz, ESlateDrawEffect::None, C); };
			Dol(FVector2f::ZeroVector, B, FLinearColor(0, 0, 0, .45f)); Dol(P + FVector2f(7, 9) * Ol, Bo, FLinearColor(0, 0, 0, .55f)); Dol(P, Bo, FLinearColor(.52f, .47f, .34f, 1)); Dol(P + FVector2f(5, 5) * Ol, Bo - FVector2f(10, 10) * Ol, FLinearColor(.63f, .58f, .43f, 1));
			for (int32 i = 0; i < Satir.Num(); ++i) { FSlateDrawElement::MakeText(O, ++L, G.ToPaintGeometry(B, FSlateLayoutTransform(P + FVector2f(55 * Ol, 55 * Ol + Sy * i))), Satir[i], Fn, ESlateDrawEffect::None, FLinearColor(.035f, .03f, .05f, A)); }
			const FString Al = TEXT("F: kapat"); FSlateDrawElement::MakeText(O, ++L, G.ToPaintGeometry(B, FSlateLayoutTransform(FVector2f((B.X - M->Measure(Al, Kc).X) * .5f, P.Y + Bo.Y + 16 * Ol))), Al, Kc, ESlateDrawEffect::None, FLinearColor(.7f, .66f, .55f, A));
			return L;
		}
		TArray<FString> Satir; double Bas = 0; TStrongObjectPtr<UFont> Font;
	};
	TSharedPtr<SKarOku> GOku;
	void OkuKapat() { if (GOku && GEngine && GEngine->GameViewport) { GEngine->GameViewport->RemoveViewportWidgetContent(GOku.ToSharedRef()); } GOku.Reset(); }
	void Oku(const FString& Metin)
	{
		OkuKapat(); if (!GEngine || !GEngine->GameViewport || Metin.IsEmpty()) { return; }
		SAssignNew(GOku, SKarOku).Visibility(EVisibility::HitTestInvisible); Metin.ParseIntoArray(GOku->Satir, TEXT("\n"), false); GOku->Bas = FPlatformTime::Seconds(); GEngine->GameViewport->AddViewportWidgetContent(GOku.ToSharedRef(), 72);
	}
	FString KagitMetni(int64 Maske)   // bulunan parçalar sırasıyla; eksik yer boş çizgi
	{
		FString S; for (int32 i = 0; i < 4; ++i) { S += (i ? TEXT("\n") : TEXT("")); S += ((Maske >> i) & 1) ? GKagit[i] : TEXT(". . . . . . . ."); } return S;
	}
}

// ---------------------------------------------------------------- kurulum
AKarakolDava::AKarakolDava()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	Kok = CreateDefaultSubobject<USceneComponent>(TEXT("Kok"));
	RootComponent = Kok;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Kup(TEXT("/Engine/BasicShapes/Cube.Cube"));
	auto Kutu = [this](const TCHAR* Ad, const FVector& Yari, const FVector& Y) -> UBoxComponent*
	{
		UBoxComponent* B = CreateDefaultSubobject<UBoxComponent>(Ad);
		B->SetupAttachment(Kok);
		B->SetBoxExtent(Yari);
		B->SetRelativeLocation(Y);
		B->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		B->SetCollisionResponseToAllChannels(ECR_Ignore);
		B->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		B->SetCanEverAffectNavigation(false);
		return B;
	};
	PanoHedef = Kutu(TEXT("PanoHedef"), FVector(4.f, 105.f, 72.f), FVector(-4.f, 0.f, 0.f));
	ArabaHedef = Kutu(TEXT("ArabaHedef"), FVector(100.f), FVector::ZeroVector);
	for (int32 i = 0; i < 9; ++i)
	{
		Kagit[i] = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Kagit%d"), i));
		Kagit[i]->SetupAttachment(Kok);
		Kagit[i]->SetStaticMesh(Kup.Object);
		Kagit[i]->SetRelativeLocation(PanoYeri(i));
		Kagit[i]->SetRelativeScale3D(FVector(0.006f, 0.41f, 0.33f));
		Kagit[i]->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Kagit[i]->SetCanEverAffectNavigation(false);
		Kagit[i]->SetVisibility(false);
		Yazi[i] = CreateDefaultSubobject<UTextRenderComponent>(*FString::Printf(TEXT("Yazi%d"), i));
		Yazi[i]->SetupAttachment(Kok);
		Yazi[i]->SetRelativeLocation(PanoYeri(i) + FVector(0.8f, 0.f, 0.f));
		Yazi[i]->SetHorizontalAlignment(EHTA_Center);
		Yazi[i]->SetVerticalAlignment(EVRTA_TextCenter);
		Yazi[i]->SetWorldSize(4.3f);
		Yazi[i]->SetTextRenderColor(FColor(6, 5, 4));
		Yazi[i]->SetVisibility(false);
	}
}

void AKarakolDava::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AKarakolDava, Tohum);
	DOREPLIFETIME(AKarakolDava, Alinan);
	DOREPLIFETIME(AKarakolDava, AcikGoz);
	DOREPLIFETIME(AKarakolDava, Kondu);
	DOREPLIFETIME(AKarakolDava, Asilan);
	DOREPLIFETIME(AKarakolDava, bBavulKapali);
	DOREPLIFETIME(AKarakolDava, bHazir);
	DOREPLIFETIME(AKarakolDava, Binenler);
}

void AKarakolDava::BeginPlay()
{
	Super::BeginPlay();
	GKizDavaCarpani = 1.f;
	GAreScreenMessagesEnabled = false;   // motorun İngilizce geliştirici uyarıları duraklatma ekranına düşmesin
	ArabaHedef->SetUsingAbsoluteLocation(true);
	ArabaHedef->SetUsingAbsoluteRotation(true);
	ArabaHedef->SetWorldLocationAndRotation(ArabaYeri, FRotator::ZeroRotator);
	ArabaHedef->SetBoxExtent(ArabaYari + FVector(6.f));
	for (int32 i = 0; i < 9; ++i)
	{
		if (YaziTipi) { Yazi[i]->SetFont(YaziTipi); }
		Yazi[i]->SetText(FText::FromString(i < 5 ? GNot[i] : GKagit[i - 5]));
	}
	if (HasAuthority())
	{
		const IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(TEXT("mahzen.KasetTohum"));
		Tohum = C && C->GetInt() >= 0 ? C->GetInt() : FMath::Rand();
		bHazir = true;
	}
}

void AKarakolDava::EndPlay(const EEndPlayReason::Type Sebep)
{
	GKizDavaCarpani = 1.f;
	GKameraAcikSinir = -1;
	GKarIpucuVar = false;
	GAreScreenMessagesEnabled = true;
	OkuKapat();
	SelimBitir(this);
	if (Ipucu.IsValid() && GEngine && GEngine->GameViewport) { GEngine->GameViewport->RemoveViewportWidgetContent(Ipucu.ToSharedRef()); }
	Ipucu.Reset();
	Super::EndPlay(Sebep);
}

AKarakolDava* AKarakolDava::Bul(const UWorld* W) { for (TActorIterator<AKarakolDava> It(W); It; ++It) { return *It; } return nullptr; }

/** Tohum belli olunca her makine kendi kopyasını kurar. */
void AKarakolDava::YerelKur()
{
	UWorld* W = GetWorld();
	if (!Dag.Kur(W, Tohum)) { UE_LOG(LogTemp, Error, TEXT("KarakolDava: dagitim kurulamadi (tohum %d)"), Tohum); bHazir = false; return; }

	// Haritadaki eski anahtarlar kullanılmıyor.
	int32 n = 0;
	for (TActorIterator<AActor> It(W); It; ++It)
	{
		if (!It->GetClass()->GetName().StartsWith(TEXT("bm_key"))) { continue; }
		TArray<UPrimitiveComponent*> C; It->GetComponents(C); for (UPrimitiveComponent* X : C) { X->SetSimulatePhysics(false); }
		It->SetActorHiddenInGame(true); It->SetActorEnableCollision(false); It->SetActorLocation(FVector(0, 0, -3000 - 60 * n++), false, nullptr, ETeleportType::TeleportPhysics);
	}

	for (TActorIterator<AActor> It(W); It; ++It)
	{
		if (!It->GetClass()->GetName().StartsWith(TEXT("bp_kap"))) { continue; }
		const FVector O = It->GetActorLocation() + It->GetActorForwardVector() * 52 + FVector(0, 0, 60), S = It->GetActorRightVector() * 70;
		FKarKapi K; K.Aktor = *It; K.A = FKarDagitim::OdaNo(O + S); K.B = FKarDagitim::OdaNo(O - S); Kapilar.Add(K);
	}

	const TCHAR* const Yol[7] = { TEXT(""), TEXT("/Game/PolyHaven/Ev/cassette_player/cassette_player_1k/StaticMeshes/cassette_player_tape.cassette_player_tape"), TEXT("/Game/ResidentHorrorV1/Blueprints/BP_Door/Key/SM_Key_02.SM_Key_02"),
		TEXT("/Game/PolyHaven/Ev/office_notepads/office_notepads_1k/StaticMeshes/office_notepads_yellow_sheet.office_notepads_yellow_sheet"), TEXT("/Game/PolyHaven/Ev/office_notepads/office_notepads_1k/StaticMeshes/office_notepads_a4_a.office_notepads_a4_a"),
		TEXT("/Game/Fab/Realistic_Battery/realistic_battery/StaticMeshes/realistic_battery.realistic_battery"), TEXT("/Game/ResidentHorrorV1/Blueprints/BP_Door/Key/SM_Key_02.SM_Key_02") };
	Govde.SetNum(Dag.N.Num());
	for (int32 i = 0; i < Dag.N.Num(); ++i)
	{
		const int32 T = static_cast<int32>(Dag.N[i].Tur); if (T == 0) { continue; }   // dört eşyayı kaset sistemi gösterir
		UStaticMeshComponent* S = NewObject<UStaticMeshComponent>(this);
		S->SetUsingAbsoluteLocation(true); S->SetUsingAbsoluteRotation(true); S->SetUsingAbsoluteScale(true);
		S->SetupAttachment(Kok); S->SetMobility(EComponentMobility::Movable);
		S->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, Yol[T])); if (!S->GetStaticMesh()) { UE_LOG(LogTemp, Error, TEXT("KarakolDava: model yok %s"), Yol[T]); }
		S->SetCollisionEnabled(ECollisionEnabled::NoCollision); S->SetCanEverAffectNavigation(false); S->SetVisibility(false);
		if (Dag.N[i].Tur == EKarTur::Not || Dag.N[i].Tur == EKarTur::Kagit) { if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Mahzen/Karakol/MI_KK_G_Kagit.MI_KK_G_Kagit"))) { S->SetMaterial(0, M); } }
		Govde[i] = S; S->RegisterComponent(); S->SetWorldTransform(NesneDurus(i));
	}
	KapilariUygula();
	if (GetNetMode() != NM_DedicatedServer) { SelimKur(this); }

	auto Ad = [](int32 o) { return FKarDagitim::OdaAdi(o); };
	for (int32 k = 0; k < 4; ++k) { UE_LOG(LogTemp, Log, TEXT("KarakolDava: kaset %d = %s (ipucu) + %s"), k + 1, Ad(Dag.IpucuOda[k]), Ad(Dag.UzucuOda[k])); }
	for (const FKarNesne& X : Dag.N) { UE_LOG(LogTemp, Log, TEXT("KarakolDava: tur %d no %d -> %s%s%s"), static_cast<int32>(X.Tur), X.Alt, Ad(X.Oda), X.Tur == EKarTur::Anahtar ? TEXT(" acar: ") : TEXT(""), X.Tur == EKarTur::Anahtar ? Ad(Dag.AnahtarOda(X.Alt)) : TEXT("")); }
	UE_LOG(LogTemp, Log, TEXT("KarakolDava: kuruldu, tohum %d, kilitli oda %d, kapi %d"), Tohum, BitSay(Dag.Kilitli), Kapilar.Num());
}

FTransform AKarakolDava::NesneDurus(int32 i) const
{
	const FKarNesne& X = Dag.N[i];
	if (X.Tur == EKarTur::Anahtar && X.Alt < FKarDagitim::GOZ) { return KasetAnahtarYeri(X.Alt); }
	FQuat Q = FRotator(0, X.Yon, 0).Quaternion(); FVector O(1);
	switch (X.Tur)
	{
	case EKarTur::Kaset: Q = Q * FQuat(FVector(1, 0, 0), UE_HALF_PI); O = FVector(1.85, 3.4, 1.6); break;
	case EKarTur::Pil: Q = Q * FQuat(FVector(0, 1, 0), UE_HALF_PI); O = FVector(2.1); break;
	case EKarTur::Not: O = FVector(.72); break;
	case EKarTur::Kagit: O = FVector(.72, .5, 1); break;
	default: O = FVector(.45); break;
	}
	FTransform T(Q, FVector::ZeroVector, O);
	const UStaticMesh* M = Govde.IsValidIndex(i) && Govde[i] ? Govde[i]->GetStaticMesh() : nullptr;
	if (M)
	{
		const FBox B = M->GetBoundingBox().TransformBy(T);
		if (const FKarCekmece* C = KarCekmece(GetWorld(), X.Yer))
		{
			T.SetLocation(C->B->GetComponentTransform().TransformPosition(C->Yerel) + FVector(0, 0, .3) - FVector(B.GetCenter().X, B.GetCenter().Y, B.Min.Z)); return T;
		}
		// Haritadaki noktalar yüzeyin birkaç cm üstünde: gerçek yüzeyi bul, eşyanın dört köşesi de ona bassın; kenardan taşıyorsa en yakın uygun yere kaydır.
		FVector En = X.Yer; const FVector E = B.GetExtent() * .85; FCollisionQueryParams Srg(SCENE_QUERY_STAT(KarOturt), true); int32 EnIyi = -1; const double Dip = 14;
		auto Yuzey = [&](const FVector& Ko, double& Z) { FHitResult V; if (!GetWorld()->LineTraceSingleByChannel(V, Ko + FVector(0, 0, 6), Ko - FVector(0, 0, Dip), ECC_Visibility, Srg) || V.bStartPenetrating) { return false; } Z = V.ImpactPoint.Z; return true; };
		for (int32 k = 0; k < 81 && EnIyi < 5; ++k)
		{
			const double a = k * PI / 4, u = k ? 4. * ((k - 1) / 8 + 1) : 0.; const FVector P = X.Yer + FVector(FMath::Cos(a) * u, FMath::Sin(a) * u, 0); double Z0 = 0; if (!Yuzey(P, Z0)) { continue; } int32 n = 1; double Ust = Z0;
			for (const FVector2D& Ks : { FVector2D(1, 1), FVector2D(1, -1), FVector2D(-1, 1), FVector2D(-1, -1) }) { double Z = 0; if (Yuzey(P + FVector(Ks.X * E.X, Ks.Y * E.Y, 0), Z) && FMath::Abs(Z - Z0) < 1.5) { ++n; Ust = FMath::Max(Ust, Z); } }
			if (n > EnIyi) { EnIyi = n; En = FVector(P.X, P.Y, Ust); }
		}
		if (EnIyi < 5) { UE_LOG(LogTemp, Log, TEXT("KarakolDava: %s odasinda tur %d tam oturmadi (%d/5)"), FKarDagitim::OdaAdi(X.Oda), static_cast<int32>(X.Tur), EnIyi); }
		T.SetLocation(En + FVector(0, 0, .1) - FVector(B.GetCenter().X, B.GetCenter().Y, B.Min.Z));
	}
	else { T.SetLocation(X.Yer); }
	return T;
}

// ---------------------------------------------------------------- durum
int32 AKarakolDava::NesneNo(EKarTur T, int32 Alt) const { return Dag.N.IndexOfByPredicate([T, Alt](const FKarNesne& X) { return X.Tur == T && X.Alt == Alt; }); }
bool AKarakolDava::Alindi(EKarTur T, int32 Alt) const { const int32 i = NesneNo(T, Alt); return i >= 0 && Alindi(i); }
int32 AKarakolDava::Sayi(EKarTur T) const { int32 n = 0; for (int32 i = 0; i < Dag.N.Num(); ++i) { n += Dag.N[i].Tur == T && Alindi(i); } return n; }
bool AKarakolDava::ArabaHazir() const { return bBavulKapali && Alindi(EKarTur::ArabaAnahtari, 0) && Sayi(EKarTur::Kagit) == 4; }
int32 AKarakolDava::Panolu() const { int32 M = 0; for (int32 i = 0; i < Dag.N.Num(); ++i) { const FKarNesne& X = Dag.N[i]; if (Alindi(i) && X.Tur == EKarTur::Not) { M |= 1 << X.Alt; } if (Alindi(i) && X.Tur == EKarTur::Kagit) { M |= 32 << X.Alt; } } return M; }

bool AKarakolDava::OdaAcik(int32 Oda) const
{
	if (Oda < 0) { return true; }
	if (Oda == O_GARAJ) { return bBavulKapali; }
	if (!((Dag.Kilitli >> Oda) & 1)) { return true; }
	for (int32 i = 0; i < Dag.N.Num(); ++i) { if (Dag.N[i].Tur == EKarTur::Anahtar && Alindi(i) && Dag.AnahtarOda(Dag.N[i].Alt) == Oda) { return true; } }
	return false;
}

/** İki kilitli oda arasındaki kapı ancak ikisinin anahtarı da bulununca açılır; yoksa bir anahtar iki odayı açardı. */
void AKarakolDava::KapilariUygula()
{
	KapiAlinan = Alinan; bKapiGaraj = bBavulKapali;
	for (const FKarKapi& K : Kapilar)
	{
		AActor* A = K.Aktor.Get(); if (!A) { continue; }
		const int32 Eksik = !OdaAcik(K.A) ? K.A : !OdaAcik(K.B) ? K.B : -1;
		OzYaz(A, TEXT("bKilidiAcildi"), Eksik < 0); OzYaz(A, TEXT("TestModu_KilitsizAc"), Eksik < 0);
		if (Eksik >= 0) { if (FStrProperty* P = FindFProperty<FStrProperty>(A->GetClass(), TEXT("gerekenanahtar"))) { P->SetPropertyValue_InContainer(A, FString(FKarDagitim::OdaAdi(Eksik)) + TEXT(" anahtarı")); } }
	}
}

uint32 AKarakolDava::Girilebilen(bool bCanli) const
{
	uint32 M = 1u << 31;
	auto Var = [&M](int32 o) { return (M >> (o < 0 ? 31 : o)) & 1; };
	for (bool b = true; b;)
	{
		b = false;
		for (const FKarKapi& K : Kapilar)
		{
			if (Var(K.A) == Var(K.B)) { continue; }
			const AActor* A = K.Aktor.Get();
			if (bCanli ? !(A && OzOku(A, TEXT("bKilidiAcildi"))) : !(OdaAcik(K.A) && OdaAcik(K.B))) { continue; }
			M |= 1u << (Var(K.A) ? (K.B < 0 ? 31 : K.B) : (K.A < 0 ? 31 : K.A)); b = true;
		}
	}
	return M;
}

// ---------------------------------------------------------------- sunucu
void AKarakolDava::KizaBildir(const FVector& Konum, AActor* Kaynak) const
{
	for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
	{
		if (UKizHedefSecici* K = It->FindComponentByClass<UKizHedefSecici>()) { K->OlayBildir(EKizOlay::Esya, Konum, Kaynak); }
	}
}

void AKarakolDava::MulticastMesaj_Implementation(const FString& Metin, FLinearColor Renk) { UCanBileseni::Bildirim(Metin, Renk, 5.f); }

void AKarakolDava::SunucuKullan(APawn* Pawn, int32 No)
{
	const FLinearColor Sari(1.f, .78f, .47f), Yesil(.7f, 1.f, .7f);
	if (!HasAuthority() || !Hazir() || !Pawn || !UEtkilesimSunucu::YasayanOyuncular(this).Contains(Pawn)) { return; }
	auto Uzak = [Pawn](const FVector& K, float M) { return FVector::Dist(Pawn->GetActorLocation(), K) > M; };
	if (No >= 100 && No < 100 + Dag.N.Num())
	{
		const int32 i = No - 100; const FKarNesne& X = Dag.N[i];
		if (Alindi(i) || Uzak(X.Yer, 400.f)) { return; }
		if (X.Tur == EKarTur::Anahtar && X.Alt < FKarDagitim::GOZ && !GozAcik(X.Alt)) { return; }
		if (X.Tur == EKarTur::ArabaAnahtari && Sayi(EKarTur::Not) < 5) { return; }
		Alinan |= int64(1) << i;
		FString S;
		switch (X.Tur)
		{
		case EKarTur::Esya: S = FString::Printf(TEXT("%s bulundu (%d / 4). Girişteki bavula koy."), GEsyaAd[X.Alt], Sayi(EKarTur::Esya)); break;
		case EKarTur::Kaset: S = FString::Printf(TEXT("Kaset bulundu (%d / 4). Kamera odasında izle."), Sayi(EKarTur::Kaset)); break;
		case EKarTur::Anahtar: S = FString::Printf(TEXT("%s anahtarı bulundu."), FKarDagitim::OdaAdi(Dag.AnahtarOda(X.Alt))); break;
		case EKarTur::Not: S = Sayi(EKarTur::Not) == 5 ? TEXT("Bütün notlar bulundu. Selim'in masasında bir anahtar duruyor.") : FString::Printf(TEXT("Kızın sakladığı not (%d / 5)"), Sayi(EKarTur::Not)); break;
		case EKarTur::Kagit: S = Sayi(EKarTur::Kagit) == 4 ? TEXT("Kâğıt tamamlandı: Kimsesizler Yurdu'na gitmişler.") : FString::Printf(TEXT("Yırtık kâğıt parçası (%d / 4)"), Sayi(EKarTur::Kagit)); break;
		case EKarTur::Pil: CantayaKoy(Pawn, TEXT("Fener Pili")); S = TEXT("Fener pili çantaya kondu."); break;
		default: S = TEXT("Araba anahtarı bulundu."); break;
		}
		MulticastMesaj(S, Sayi(EKarTur::Not) == 5 && X.Tur == EKarTur::Not ? Yesil : Sari);
	}
	else if (No >= 200 && No < 200 + FKarDagitim::GOZ) { if (!Uzak(KasetAnahtarYeri(No - 200).GetLocation(), 400.f)) { AcikGoz |= 1 << (No - 200); } }
	else if (No == 300)
	{
		if (bBavulKapali || Uzak(GBavulYeri, 400.f)) { return; }
		int32 Yeni = 0;
		for (int32 i = 0; i < 4; ++i) { if (Alindi(EKarTur::Esya, i) && !BavuldaMi(i)) { Kondu |= 1 << i; ++Yeni; } }
		if (Yeni > 0) { MulticastMesaj(Kondu == 15 ? FString(TEXT("Dört eşya da bavulda. Bavulu kapat.")) : FString::Printf(TEXT("Bavulda %d / 4 eşya"), BitSay(Kondu)), Sari); }
		else if (Kondu == 15) { bBavulKapali = true; MulticastMesaj(TEXT("Bavulun cebinden garaj anahtarı çıktı."), Yesil); }
	}
	else if (No == 320) { KizaBildir(KasetAnahtarYeri(0).GetLocation(), Pawn); }
	else if (No == 10) { if (!Uzak(GetActorLocation(), 450.f)) { Asilan |= Panolu(); } }
	else if (No == 30)
	{
		if (Binenler.Remove(Pawn) == 0 && ArabaHazir() && !Uzak(ArabaYeri, 480.f))
		{
			Binenler.Add(Pawn);
			const int32 Y = UEtkilesimSunucu::YasayanOyuncular(this).Num();
			if (Binenler.Num() < Y) { MulticastMesaj(FString::Printf(TEXT("Arabada %d / %d kişi. Herkes binmeden çalışmaz."), Binenler.Num(), Y), Sari); }
		}
	}
}

void AKarakolDava::SunucuAdim(float Dt)
{
	const TArray<APawn*> Canli = UEtkilesimSunucu::YasayanOyuncular(this);
	GKizDavaCarpani = 1.f + 0.02f * (Sayi(EKarTur::Not) + Sayi(EKarTur::Esya));
	Binenler.RemoveAll([&Canli](const TObjectPtr<APawn>& P) { return !P || !Canli.Contains(P.Get()); });
	if (Canli.Num() == 0 || Binenler.Num() != Canli.Num()) { Motor = -1.f; return; }
	if (Motor < 0.f)
	{
		Motor = GMotorSn;
		KizaBildir(ArabaYeri, Binenler[0]);
		MulticastMesaj(TEXT("Herkes bindi. Motor çalışıyor..."), FLinearColor(.7f, 1.f, .7f));
	}
	Motor -= Dt;
	if (Motor <= 0.f && !UOyunSonu::Aktif())
	{
		bHazir = false;
		UEtkilesimSunucu::HerkeseOyunSonu(this, EOyunSonuTuru::Kacis, TEXT("Bavul arabada. Kızların izi Kimsesizler Yurdu'na çıkıyor."));
	}
}

// ---------------------------------------------------------------- her makine
void AKarakolDava::Sesler()
{
	auto Cal = [this](const TCHAR* Ad, const FVector& K, float Seviye, float Perde = 1.f) { if (USoundBase* S = UAudioFunctionLibrary::HaritaSesi(Ad)) { UGameplayStatics::PlaySoundAtLocation(this, S, K, Seviye, Perde); } };
	auto Cal2 = [this](const TCHAR* Ad, float Seviye) { if (USoundBase* S = UAudioFunctionLibrary::HaritaSesi(Ad)) { UGameplayStatics::PlaySound2D(this, S, Seviye); } };
	const bool bMotor = Binenler.Num() > 0 && Binenler.Num() >= UEtkilesimSunucu::YasayanOyuncular(this).Num();
	if (bSesBasladi)   // sonradan katılan oyuncu geçmiş olayların sesini duymasın
	{
		for (int32 i = 0; i < Dag.N.Num(); ++i) { if (Alindi(i) && !((SesAlinan >> i) & 1)) { Cal(TEXT("Kar_KanitAl"), Dag.N[i].Yer, .8f); } }
		for (int32 g = 0; g < FKarDagitim::GOZ; ++g) { if (GozAcik(g) && !((SesGoz >> g) & 1)) { Cal(TEXT("Ort_MetalKapiAc"), KasetAnahtarYeri(g).GetLocation(), .55f, 1.35f); } }
		if (Kondu != SesKondu) { Cal(TEXT("Oku_SiraSurt"), GBavulYeri, .5f); }
		if (bBavulKapali && !bSesKapali) { Cal(TEXT("Ort_MetalKapiKapat"), GBavulYeri, .5f, 1.5f); Cal(TEXT("Kar_GarajKapi"), ArabaYeri, 1.f); }
		if (Asilan != SesAsilan) { Cal(TEXT("Kar_KanitAs"), GetActorLocation(), 1.f); }
		if (BitSay(Alinan) > BitSay(SesAlinan) && Sayi(EKarTur::Not) == 5 && !Alindi(EKarTur::ArabaAnahtari, 0)) { Cal2(TEXT("Kar_KameraSon"), .35f); }
		if (Binenler.Num() != SesBinen) { Cal(TEXT("Kar_ArabaKapi"), ArabaYeri, .9f); }
		if (bMotor && !bSesMotor) { Cal(TEXT("Kar_ArabaMars"), ArabaYeri, 1.f); }
		if (bMotor != bSesMotor)   // binince ekran kararır, motor sesi kalır; biri inerse görüntü geri gelir
		{
			if (APlayerController* Pc = UGameplayStatics::GetPlayerController(this, 0)) { if (Pc->PlayerCameraManager) { if (bMotor) { Pc->PlayerCameraManager->StartCameraFade(0.f, 1.f, 1.6f, FLinearColor::Black, false, true); } else { Pc->PlayerCameraManager->StopCameraFade(); } } }
		}
	}
	SesAlinan = Alinan; SesGoz = AcikGoz; SesKondu = Kondu; SesAsilan = Asilan; SesBinen = Binenler.Num(); bSesKapali = bBavulKapali; bSesMotor = bMotor;
	bSesBasladi = Hazir() || bSesBasladi;
}

void AKarakolDava::Tick(float Dt)
{
	Super::Tick(Dt);
	if (bHazir && Dag.N.Num() == 0) { YerelKur(); }
	if (GetNetMode() != NM_DedicatedServer) { KasetTik(GetWorld(), Dt); }
	if (Dag.N.Num() == 0) { return; }
	GKameraAcikSinir = FMath::Max(0, 6 - Sayi(EKarTur::Not));   // her not bir kamerayı söndürür, sonuncusu kalır
	if (HasAuthority() && bHazir) { SunucuAdim(Dt); }
	KapiSayac -= Dt;
	if (KapiAlinan != Alinan || bKapiGaraj != bBavulKapali || KapiSayac <= 0.f) { KapiSayac = 2.f; KapilariUygula(); }

	// Arabadaki oyuncu görünmez ve hareket edemez; inince eski hâline döner. Her makine kendi kopyasına uygular.
	for (int32 i = YerelBinen.Num() - 1; i >= 0; --i)
	{
		APawn* P = YerelBinen[i];
		if (P && Binenler.Contains(P)) { continue; }
		if (P && UEtkilesimSunucu::YasayanOyuncular(this).Contains(P))
		{
			P->SetActorHiddenInGame(false);
			if (ACharacter* K = Cast<ACharacter>(P)) { K->GetCharacterMovement()->SetMovementMode(MOVE_Walking); }
		}
		YerelBinen.RemoveAt(i);
	}
	for (APawn* P : Binenler)
	{
		if (!P || YerelBinen.Contains(P)) { continue; }
		YerelBinen.Add(P);
		P->SetActorHiddenInGame(true);
		if (ACharacter* K = Cast<ACharacter>(P)) { K->GetCharacterMovement()->StopMovementImmediately(); K->GetCharacterMovement()->DisableMovement(); }
	}
	if (GetNetMode() != NM_DedicatedServer) { Goster(Dt); Sesler(); SelimTik(this, Dt); }
}

int32 AKarakolDava::Tara(APlayerController* PC, APawn* Pawn, UPrimitiveComponent*& B, FVector& Hedef) const
{
	B = nullptr;
	if (!PC || !Pawn || !Hazir() || KasetAcikMi() || SelimSahnesi(GetWorld())) { return -1; }
	Hedef = ArabaYeri;
	if (Binenler.Contains(Pawn)) { B = ArabaHedef; return 30; }   // içerideyken nereye bakarsa baksın inebilir
	FVector Goz; FRotator Bakis;
	PC->GetPlayerViewPoint(Goz, Bakis);
	const FVector On = Bakis.Vector();
	FCollisionQueryParams QP(SCENE_QUERY_STAT(KarakolDava), false, Pawn);
	int32 En = -1, Mob = -1; double EnP = 1e9;
	for (int32 i = 0; i < Govde.Num(); ++i)
	{
		const UStaticMeshComponent* S = Govde[i]; if (!S || !S->IsVisible()) { continue; }
		const FVector P = S->Bounds.Origin; const double u = FVector::Dist(Goz, P), l = FMath::PointDistToLine(P, On, Goz);
		// Küçük eşyayı tam ortalamak gerekmez; bakılan başka bir çekmece ya da kapak varsa dar alan geçerli.
		if (u > 235 || ((P - Goz) | On) < 0 || l > 36 || l + u * .02 > EnP) { continue; }
		if (l > 16) { if (Mob < 0) { const AMobilyaYoneticisi* My = AMobilyaYoneticisi::Bul(GetWorld()); Mob = My && My->NisanIndeksi(Goz, On, Pawn) >= 0; } if (Mob) { continue; } }
		if (const FKarCekmece* C = KarCekmece(GetWorld(), Dag.N[i].Yer)) { if (!KarCekmeceAcik(GetWorld(), *C)) { continue; } QP.AddIgnoredActor(C->B->GetOwner()); }
		FHitResult V; if (GetWorld()->LineTraceSingleByChannel(V, Goz, P, ECC_Visibility, QP) && FVector::Dist(V.ImpactPoint, P) > 24) { continue; }
		En = i; EnP = l + u * .02;
	}
	if (En >= 0) { B = Govde[En]; Hedef = B->Bounds.Origin; return 100 + En; }
	if (FVector::Dist(Goz, GEkranYeri) < 230 && ((GEkranYeri - Goz) | On) > 0 && FMath::PointDistToLine(GEkranYeri, On, Goz) < 34) { B = PanoHedef; Hedef = GEkranYeri; return 400; }
	FHitResult V;
	if (!GetWorld()->LineTraceSingleByChannel(V, Goz, Goz + On * 260.f, ECC_Visibility, QP)) { return -1; }
	B = V.GetComponent(); Hedef = V.ImpactPoint;
	if (B == PanoHedef) { return 10; }
	if (B == ArabaHedef) { return 30; }
	B = nullptr;
	return -1;
}

FString AKarakolDava::EylemMetni(int32 No, const APawn* Pawn, FString& Isim) const
{
	if (No >= 100 && No < 200)
	{
		const FKarNesne& X = Dag.N[No - 100];
		switch (X.Tur)
		{
		case EKarTur::Kaset: Isim = FString::Printf(TEXT("Kaset %d"), X.Alt + 1); break;
		case EKarTur::Anahtar: Isim = FString(FKarDagitim::OdaAdi(Dag.AnahtarOda(X.Alt))) + TEXT(" anahtarı"); break;
		case EKarTur::Not: Isim = TEXT("El yazısı not"); break;
		case EKarTur::Kagit: Isim = TEXT("Yırtık kâğıt"); break;
		case EKarTur::Pil: Isim = TEXT("Fener pili"); break;
		default: Isim = TEXT("Araba anahtarı"); break;
		}
		return TEXT("Al");
	}
	if (No == 400) { Isim = TEXT("Kaset oynatıcı"); const int32 n = Sayi(EKarTur::Kaset); return n == 0 ? FString(TEXT("Önce kaset bul")) : FString::Printf(TEXT("Kasetleri izle (%d / 4)"), n); }
	if (No == 10)
	{
		Isim = TEXT("Kanıt panosu"); const int32 P = Panolu();
		return (P & ~Asilan) ? FString(TEXT("Bulduklarını as")) : P == 0 ? FString(TEXT("Henüz kanıt yok")) : FString::Printf(TEXT("Oku (%d / 5 not, %d / 4 kâğıt)"), Sayi(EKarTur::Not), Sayi(EKarTur::Kagit));
	}
	Isim = TEXT("Araba");
	if (Binenler.Contains(Pawn)) { return TEXT("İn"); }
	if (!Alindi(EKarTur::ArabaAnahtari, 0)) { return Sayi(EKarTur::Not) < 5 ? FString::Printf(TEXT("Anahtarı yok. Kızın notları: %d / 5"), Sayi(EKarTur::Not)) : FString(TEXT("Anahtarı Memur odasında")); }
	if (Sayi(EKarTur::Kagit) < 4) { return FString::Printf(TEXT("Nereye gideceğini bilmiyorsun. Yırtık kâğıt: %d / 4"), Sayi(EKarTur::Kagit)); }
	return TEXT("Bin");
}

void AKarakolDava::Goster(float Dt)
{
	const bool bKaset = KasetAcikMi();
	for (int32 i = 0; i < Govde.Num(); ++i)
	{
		UStaticMeshComponent* S = Govde[i]; if (!S) { continue; }
		const FKarNesne& X = Dag.N[i];
		const bool b = !bKaset && !Alindi(i) && (X.Tur != EKarTur::ArabaAnahtari || Sayi(EKarTur::Not) == 5) && (X.Tur != EKarTur::Anahtar || X.Alt >= FKarDagitim::GOZ || GozAcik(X.Alt));
		if (S->IsVisible() != b) { S->SetVisibility(b); }
		if (b) { if (const FKarCekmece* C = KarCekmece(GetWorld(), X.Yer)) { const FVector Kay = C->B->GetComponentTransform().TransformPosition(C->Yerel); const FVector Su = S->Bounds.Origin; if (FVector::Dist2D(Kay, Su) > .05) { S->AddWorldOffset(FVector(Kay.X - Su.X, Kay.Y - Su.Y, 0)); } } }
	}
	for (int32 i = 0; i < 9; ++i) { const bool b = ((Asilan >> i) & 1) != 0; if (Kagit[i]->IsVisible() != b) { Kagit[i]->SetVisibility(b); Yazi[i]->SetVisibility(b); } }
	if (GOku && (bKaset || FPlatformTime::Seconds() - GOku->Bas > 14.0)) { OkuKapat(); }

	if (!GEngine || !GEngine->GameViewport) { return; }
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	UPrimitiveComponent* B = nullptr;
	FVector Hedef(0);
	const int32 No = Pawn && !GOku && UOyunDurumu::Mod() == EOyunModu::Oynanis ? Tara(PC, Pawn, B, Hedef) : -1;
	GKarIpucuVar = No >= 0;
	if (No >= 0 && !Ipucu.IsValid())
	{
		Ipucu = SNew(SEtkilesimIpucu);
		GEngine->GameViewport->AddViewportWidgetContent(Ipucu.ToSharedRef(), 70);
	}
	if (!Ipucu.IsValid()) { return; }
	FString Isim, Eylem;
	FBox2D Kutu(ForceInit);
	bool bKutu = false;
	float Mesafe = 0.f;
	if (No >= 0 && B)
	{
		Eylem = EylemMetni(No, Pawn, Isim);
		bKutu = No >= 100 && No < 200 && EtkilesimIpucuYardim::BilesenKutusu(PC, B, Kutu);
		Mesafe = static_cast<float>(FVector::Dist(Pawn->GetActorLocation(), Hedef));
	}
	int32 VX = 0, VY = 0;
	if (PC) { PC->GetViewportSize(VX, VY); }
	Ipucu->Ayarla(No >= 0, bKutu, Kutu, FVector2D(VX, VY), Isim, Eylem, UMahzenAyar::TusHarfi(TEXT("NotKapi")), Dt, Mesafe);
	if (No < 0 && Ipucu->Sonmus()) { GEngine->GameViewport->RemoveViewportWidgetContent(Ipucu.ToSharedRef()); Ipucu.Reset(); }
}

void AKarakolDava::Gonder(APawn* Pawn, int32 No) { if (UEtkilesimSunucu* ES = Pawn ? Pawn->FindComponentByClass<UEtkilesimSunucu>() : nullptr) { ES->DavaKullan(this, No); } }

bool AKarakolDava::YerelTusla(APawn* Pawn)
{
	APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	AKarakolDava* D = PC ? Bul(Pawn->GetWorld()) : nullptr;
	if (!D) { return false; }
	if (SelimTusla(Pawn->GetWorld())) { return true; }
	if (GOku) { OkuKapat(); return true; }
	UPrimitiveComponent* B = nullptr; FVector H(0);
	const int32 No = D->Tara(PC, Pawn, B, H);
	if (No < 0) { return false; }
	if (No == 400) { KasetIzle(); return true; }
	if (No >= 100 && No < 200)
	{
		UElBileseni::ElUzat(Pawn, B->Bounds.GetBox(), EElPozu::Al, 0.5f);
		const FKarNesne& X = D->Dag.N[No - 100];
		if (X.Tur == EKarTur::Not) { Oku(GNot[X.Alt]); }
		if (X.Tur == EKarTur::Kagit) { Oku(KagitMetni((D->Panolu() >> 5) | (1 << X.Alt))); }
	}
	else if (No == 10)
	{
		const int32 P = D->Panolu();
		if (P && !(P & ~D->Asilan)) { FString S; for (int32 i = 0; i < 5; ++i) { if ((P >> i) & 1) { S += FString(GNot[i]).Replace(TEXT("\n"), TEXT(" ")) + TEXT("\n"); } } if (P >> 5) { S += TEXT("\n") + KagitMetni(P >> 5); } Oku(S.TrimEnd()); return true; }
	}
	D->Gonder(Pawn, No);
	return true;
}

/** Sıradaki iş: önce girilebilen odalardaki eşyalar (yakından uzağa), sonra kaset, dolap, bavul, araba. */
bool AKarakolDava::Siradaki(const APawn* P, FKarAdim& Out) const
{
	if (!Hazir() || !P) { return false; }
	const uint32 Gir = Girilebilen(false);
	if (ArabaHazir()) { Out = { 30, ArabaYeri, TEXT("arabaya bin"), TEXT("Garaja git ve arabaya bin"), TEXT("Garaj kapısı açık olmalı; binince 6 saniye sonra kaçış ekranı gelir.") }; return true; }
	if (Kondu == 15 && !bBavulKapali) { Out = { 300, GBavulYeri, TEXT("bavulu kapat"), TEXT("Giriş: bavulu kapat"), TEXT("Kapak kapanmalı, garaj anahtarı çıkmalı.") }; return true; }
	if (Sayi(EKarTur::Esya) == 4 && Kondu != 15) { Out = { 300, GBavulYeri, TEXT("eşyaları bavula koy"), TEXT("Giriş: dört eşyayı bavula koy"), TEXT("Dört eşya bavulun içinde görünmeli.") }; return true; }
	static TPair<TWeakObjectPtr<const AKarakolDava>, int32> SonHedef(nullptr, -1);
	int32 Sec = -1; double En = 1e12;
	for (int32 i = 0; i < Dag.N.Num(); ++i)
	{
		const FKarNesne& X = Dag.N[i];
		if (Alindi(i) || !((Gir >> X.Oda) & 1) || (X.Tur == EKarTur::ArabaAnahtari && Sayi(EKarTur::Not) < 5) || (X.Tur == EKarTur::Anahtar && X.Alt < FKarDagitim::GOZ && !GozAcik(X.Alt))) { continue; }
		const double U = FVector::Dist2D(X.Yer, P->GetActorLocation()) + (FMath::Abs(X.Yer.Z - P->GetActorLocation().Z) > 200 ? 2500 : 0);
		if (U < En) { En = U; Sec = i; }
		if (SonHedef.Key.Get() == this && SonHedef.Value == i) { Sec = i; En = -1; }   // seçilen hedef alınana kadar değişmez
	}
	SonHedef = { this, Sec };
	if (Sec >= 0)
	{
		const FKarNesne& X = Dag.N[Sec]; FString Ad; if (X.Tur == EKarTur::Esya) { Ad = GEsyaAd[X.Alt]; } else { EylemMetni(100 + Sec, P, Ad); }
		Out = { 100 + Sec, X.Yer, TEXT("al: ") + Ad, FString::Printf(TEXT("%s: %s al"), FKarDagitim::OdaAdi(X.Oda), *Ad), TEXT("Alınca kısa bir ses ve yazı gelmeli.") };
		if (const FKarCekmece* C = KarCekmece(GetWorld(), X.Yer)) { Out.Yer = C->B->GetComponentTransform().TransformPosition(C->Yerel); if (!KarCekmeceAcik(GetWorld(), *C)) { Out.Kisa = TEXT("çekmeceyi aç"); Out.Is += TEXT(" (çekmecenin içinde)"); } }
		return true;
	}
	for (int32 k = 0; k < 4; ++k)
	{
		if (!Alindi(EKarTur::Kaset, k)) { continue; }
		for (const int32 o : { Dag.IpucuOda[k], Dag.UzucuOda[k] })
		{
			int32 g = 0; while (g < FKarDagitim::GOZ && Dag.GozOda[g] != o) { ++g; }
			if (g >= FKarDagitim::GOZ || GozAcik(g)) { continue; }
			if (!KasetIzlendiMi(FKarDagitim::OdaAdi(o))) { Out = { 400, GEkranYeri, TEXT("kaseti izle"), FString::Printf(TEXT("Kamera odası: televizyonda %s kaydını izle, saatini aklında tut"), FKarDagitim::OdaAdi(o)), TEXT("Sol üstteki saat, dolabın şifresi.") }; Out.No = 1000 + g; return true; }
			Out = { 200 + g, KasetAnahtarYeri(g).GetLocation(), TEXT("şifreyi gir"), FString::Printf(TEXT("Anahtar dolabı: %s gözüne kayıttaki saati gir"), FKarDagitim::OdaAdi(o)), TEXT("Göz açılmalı, içinde anahtar olmalı.") }; return true;
		}
	}
	return false;
}

#if !UE_BUILD_SHIPPING
/** Çok sayıda dağıtımı kurallarla baştan sona çözer: oyun hiçbir tohumda kilitlenmemeli. */
static FAutoConsoleCommandWithWorldAndArgs GKarDagitimTest(TEXT("mahzen.KarakolDagitimTest"), TEXT("mahzen.KarakolDagitimTest [adet]: dagitimlari cozer, sonucu loga yazar."), FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Arg, UWorld* W)
{
	if (!W || !W->IsGameWorld()) { UE_LOG(LogTemp, Warning, TEXT("DagitimTest: once oyunu baslat")); return; }
	TArray<FKarKapi> Kp;
	for (TActorIterator<AActor> It(W); It; ++It) { if (It->GetClass()->GetName().StartsWith(TEXT("bp_kap"))) { const FVector O = It->GetActorLocation() + It->GetActorForwardVector() * 52 + FVector(0, 0, 60), S = It->GetActorRightVector() * 70; FKarKapi K; K.A = FKarDagitim::OdaNo(O + S); K.B = FKarDagitim::OdaNo(O - S); Kp.Add(K); } }
	const int32 Ad = Arg.Num() ? FCString::Atoi(*Arg[0]) : 1000; int32 Kurulmaz = 0, Kilit = 0, Sayim = 0, Ust = 0, EnTur = 0; double TopTur = 0; int32 Cift = 0; TMap<int32, int32> Yuk;
	TMap<FString, int32> EsyaSay, NotSay;
	for (int32 t = 0; t < Ad; ++t)
	{
		FKarDagitim D; if (!D.Kur(W, t * 131 + 7)) { ++Kurulmaz; continue; }
		int32 S[7] = {}, Oy[FKarDagitim::ODA] = {}; bool bYanlis = false;
		for (const FKarNesne& X : D.N)
		{
			++S[int32(X.Tur)]; const bool bKl = (D.Kilitli >> X.Oda) & 1; const bool bEs = X.Oda == D.EsyaOda[0] || X.Oda == D.EsyaOda[1] || X.Oda == D.EsyaOda[2] || X.Oda == D.EsyaOda[3];
			if (X.Tur == EKarTur::Kaset && (!bKl || bEs)) { bYanlis = true; } if (X.Tur == EKarTur::Esya && !bKl) { bYanlis = true; } if (X.Yer.IsNearlyZero() || ((X.Tur != EKarTur::Anahtar || X.Alt >= 8) && FKarDagitim::OdaNo(X.Yer + FVector(0, 0, 5)) != X.Oda)) { bYanlis = true; }
			if (!(X.Tur == EKarTur::Anahtar && X.Alt < 8) && X.Tur != EKarTur::ArabaAnahtari) { ++Oy[X.Oda]; } if (X.Tur == EKarTur::Esya) { ++EsyaSay.FindOrAdd(FString::Printf(TEXT("%d %s"), X.Alt, FKarDagitim::OdaAdi(X.Oda))); } if (X.Tur == EKarTur::Not) { ++NotSay.FindOrAdd(FKarDagitim::OdaAdi(X.Oda)); }
		}
		for (int32 i = 0; i < D.N.Num(); ++i) { for (int32 j = i + 1; j < D.N.Num(); ++j) { Cift += FVector::Dist(D.N[i].Yer, D.N[j].Yer) < 18 && D.N[i].Alt >= 0 && !(D.N[i].Tur == EKarTur::Anahtar && D.N[i].Alt < 8); } }
		for (int32 o = 0; o < FKarDagitim::ODA; ++o) { ++Yuk.FindOrAdd(Oy[o]); Ust = FMath::Max(Ust, Oy[o]); }
		if (S[0] != 4 || S[1] != 4 || S[2] != 11 || S[3] != 5 || S[4] != 4 || S[5] != 6 || S[6] != 1 || FMath::CountBits(uint64(D.Kilitli)) != 11 || ((D.Kilitli >> 3) & 1) || bYanlis) { ++Sayim; }
		uint32 Anah = 0, Gir = 1u << 31; TSet<int32> Al; int32 Tur = 0;
		for (bool b = true; b; ++Tur)
		{
			b = false; auto Gec = [&](int32 o) { return o < 0 || (o != O_GARAJ && (!((D.Kilitli >> o) & 1) || ((Anah >> o) & 1))); }; auto Bt = [](int32 o) { return o < 0 ? 31 : o; };
			for (bool c = true; c;) { c = false; for (const FKarKapi& K : Kp) { if (Gec(K.A) && Gec(K.B) && ((Gir >> Bt(K.A)) & 1) != ((Gir >> Bt(K.B)) & 1)) { Gir |= (1u << Bt(K.A)) | (1u << Bt(K.B)); c = true; } } }
			TArray<int32> Yeni; for (int32 i = 0; i < D.N.Num(); ++i) { const FKarNesne& X = D.N[i]; if (Al.Contains(i) || !((Gir >> X.Oda) & 1)) { continue; }
				if (X.Tur == EKarTur::Anahtar && X.Alt < 8) { bool bV = false; for (int32 j : Al) { if (D.N[j].Tur == EKarTur::Kaset) { const int32 k = D.N[j].Alt; bV |= D.GozOda[X.Alt] == D.IpucuOda[k] || D.GozOda[X.Alt] == D.UzucuOda[k]; } } if (!bV) { continue; } } Yeni.Add(i); }
			for (int32 i : Yeni) { Al.Add(i); b = true; if (D.N[i].Tur == EKarTur::Anahtar) { Anah |= 1u << D.AnahtarOda(D.N[i].Alt); } }
		}
		if (Al.Num() != D.N.Num()) { ++Kilit; UE_LOG(LogTemp, Warning, TEXT("DagitimTest: tohum %d COZULMEDI %d/%d"), t * 131 + 7, Al.Num(), D.N.Num()); } TopTur += Tur - 1; EnTur = FMath::Max(EnTur, Tur - 1);
	}
	Yuk.KeySort(TLess<int32>()); FString Ys; for (const auto& Y : Yuk) { Ys += FString::Printf(TEXT(" %d sey:%.1f oda"), Y.Key, double(Y.Value) / FMath::Max(1, Ad)); } EsyaSay.KeySort(TLess<FString>()); FString Es; for (const auto& Y : EsyaSay) { Es += FString::Printf(TEXT(" %s %d,"), *Y.Key, Y.Value); } FString Ns; for (const auto& Y : NotSay) { Ns += FString::Printf(TEXT(" %s %d,"), *Y.Key, Y.Value); }
	UE_LOG(LogTemp, Log, TEXT("DagitimTest: %d oyun | kurulamayan %d | cozulemeyen %d | kural disi %d | ust uste esya %d | asama ort %.1f en cok %d | odada en cok %d"), Ad, Kurulmaz, Kilit, Sayim, Cift, TopTur / FMath::Max(1, Ad - Kurulmaz), EnTur, Ust);
	UE_LOG(LogTemp, Log, TEXT("DagitimTest yuk:%s"), *Ys); UE_LOG(LogTemp, Log, TEXT("DagitimTest esya:%s"), *Es); UE_LOG(LogTemp, Log, TEXT("DagitimTest not:%s"), *Ns);
}));

/** Oyunu gerçek kurallarla baştan sona oynar (sunucu, tek oyuncu): her adımda oyuncu hedefin yanına konur, oda kapısının kilidi gerçekten açık mı bakılır. */
static FAutoConsoleCommandWithWorld GKarakolTest(TEXT("mahzen.KarakolTest"), TEXT("Karakolu bastan sona sinar."), FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* W)
{
	TWeakObjectPtr<UWorld> Dw = W; TSharedRef<FIntVector> S = MakeShared<FIntVector>(0, 0, -1);   // adim, hata, son is
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Dw, S](float) -> bool
	{
		UWorld* V = Dw.Get(); AKarakolDava* A = V ? AKarakolDava::Bul(V) : nullptr; APawn* P = V ? UGameplayStatics::GetPlayerPawn(V, 0) : nullptr; if (!A || !P) { return false; }
		if (A->Bindi(P)) { UE_LOG(LogTemp, Log, TEXT("KarakolTest: arabaya binildi, %d adim, %d hata; oyun sonu bekleniyor"), S->X, S->Y); FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float) { UE_LOG(LogTemp, Log, TEXT("KarakolTest BITTI: oyun sonu ekrani %d"), UOyunSonu::Aktif()); return false; }), 9.f); return false; }
		FKarAdim Ad; if (!A->Siradaki(P, Ad) || ++S->X > 90) { UE_LOG(LogTemp, Error, TEXT("KarakolTest KALDI: adim %d, yapilacak is yok"), S->X); return false; }
		if (Ad.No >= 1000) { Ad.No -= 800; }   // kayıt izleme ekranı ayrı sınanır
		if (int32(GetTypeHash(Ad.Is)) == S->Z) { ++S->Y; UE_LOG(LogTemp, Error, TEXT("KarakolTest: is %d yapilamadi (%s)"), Ad.No, *Ad.Is); return S->Y < 5; } S->Z = int32(GetTypeHash(Ad.Is));
		const int32 o = FKarDagitim::OdaNo(Ad.Yer + FVector(0, 0, 5)); const bool bGir = (A->Girilebilen(true) >> (o < 0 ? 31 : o)) & 1; S->Y += !bGir;
		P->SetActorLocation(Ad.No == 30 ? A->ArabaYeri + FVector(-A->ArabaYari.X - 90.f, 0.f, 40.f) : Ad.Yer + FVector(0, 0, 95), false, nullptr, ETeleportType::TeleportPhysics);
		const uint32 Once = A->Girilebilen(true); A->SunucuKullan(P, Ad.No); UE_LOG(LogTemp, Log, TEXT("KarakolTest %d: %s | kapi %s | girilebilen oda %d"), S->X, *Ad.Is, bGir ? TEXT("acik") : TEXT("KAPALI"), FMath::CountBits(uint64(Once)) - 1); return true;
	}), .3f);
}));
#endif
