#include "OyunDestek.h"
#include "KasetIzleyici.h"
#include "Engine/GameInstance.h"
#include "Components/SlateWrapperTypes.h"
#include "AudioFunctionLibrary.h"
#include "Sound/SoundClass.h"
#include "EtkilesimSunucu.h"
#include "EtkilesimIpucuHUD.h"
#include "OyunSonu.h"

#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "UObject/UnrealType.h"
#include "GameFramework/PlayerController.h"
#include "GirisSekansi.h"
#include "Kismet/GameplayStatics.h"
#include "MyCharacter.h"
#include "MahzenHarita.h"
#include "OyunDurumu.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

static void TelsizGuncelle(UWorld* W, const APawn* P);
static TAutoConsoleVariable<int32> CVarGerilim(TEXT("mahzen.Gerilim"), 1, TEXT("1: kiz yaklasinca kalp atisi + mod vurusu."));
static TAutoConsoleVariable<int32> CVarSaklan(TEXT("mahzen.Saklan"), 1, TEXT("1: [V] ile dolapta saklanma."));
static TAutoConsoleVariable<int32> CVarOtoKayit(TEXT("mahzen.OtoKayit"), 1, TEXT("1: oda muhurlenince otomatik kayit."));
static TAutoConsoleVariable<float> CVarNefes(TEXT("mahzen.SaklanNefes"), 20.f, TEXT("Dolapta en fazla kalma suresi (sn)."));
static TAutoConsoleVariable<int32> CVarYorgunNefes(TEXT("mahzen.YorgunNefes"), 1, TEXT("1: uzun yurumede nefes nefese kalma sesi, 0: kapali."));
static TAutoConsoleVariable<float> CVarYorgunSure(TEXT("mahzen.YorgunSure"), 7.f, TEXT("Kesintisiz yurume bu kadar saniyeyi asinca nefes nefese kalma sesi baslar."));

TWeakObjectPtr<const AActor> UMahzenDestek::GSaklanan;
TSet<TWeakObjectPtr<const AActor>> UMahzenDestek::GUzakSaklananlar;

// ---------------------------------------------------------------- Slate ekranı
class SSaklanmaEkrani : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SSaklanmaEkrani) {}
	SLATE_END_ARGS()
	void Construct(const FArguments&) {}

	int32 Mod = 0;               // 0 yok, 1 ipucu, 2 saklanıyor
	FString Metin;
	float Nefes = 1.f;           // 0..1
	float Titre = 0.f;           // 0..1 (kız yakın)
	FString Toast;
	float ToastA = 0.f;
	FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Regular", 22);

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(10, 10); }

	virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 L,
		const FWidgetStyle&, bool) const override
	{
		const FVector2f S = G.GetLocalSize();
		const FSlateBrush* B = FCoreStyle::Get().GetBrush("WhiteBrush");
		auto Kutu = [&](const FVector2f& P, const FVector2f& Z, const FLinearColor& C)
		{
			if (Z.X > 0.f && Z.Y > 0.f && C.A > 0.003f)
			{
				FSlateDrawElement::MakeBox(Out, L++, G.ToPaintGeometry(Z, FSlateLayoutTransform(P)), B, ESlateDrawEffect::None, C);
			}
		};
		auto Yazi = [&](const FString& T, const FVector2f& Merkez, const FLinearColor& C)
		{
			const TSharedRef<FSlateFontMeasure> M = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
			const FVector2f Boy = FVector2f(M->Measure(T, Font));
			// gölge + yazı
			FSlateDrawElement::MakeText(Out, L++, G.ToPaintGeometry(Boy, FSlateLayoutTransform(Merkez - Boy * 0.5f + FVector2f(2, 2))), T, Font, ESlateDrawEffect::None, FLinearColor(0, 0, 0, C.A));
			FSlateDrawElement::MakeText(Out, L++, G.ToPaintGeometry(Boy, FSlateLayoutTransform(Merkez - Boy * 0.5f)), T, Font, ESlateDrawEffect::None, C);
		};

		if (Mod == 2)
		{
			const double T = FPlatformTime::Seconds();
			const float Sal = Titre * 5.f * FMath::Sin(T * 23.0) + Titre * 3.f * FMath::Sin(T * 9.1);
			const float Cy = S.Y * 0.5f + Sal;
			const float Aralik = S.Y * (0.075f + 0.02f * (1.f - Titre));
			const float Ust = Cy - Aralik * 0.5f;
			const float Alt = Cy + Aralik * 0.5f;
			Kutu(FVector2f(0, 0), FVector2f(S.X, FMath::Max(0.f, Ust)), FLinearColor(0.f, 0.f, 0.f, 0.985f));
			Kutu(FVector2f(0, Alt), FVector2f(S.X, FMath::Max(0.f, S.Y - Alt)), FLinearColor(0.f, 0.f, 0.f, 0.985f));
			// yumuşak kenar
			for (int32 i = 1; i <= 4; ++i)
			{
				const float A = 0.55f / i;
				Kutu(FVector2f(0, Ust), FVector2f(S.X, S.Y * 0.006f * i), FLinearColor(0, 0, 0, A));
				Kutu(FVector2f(0, Alt - S.Y * 0.006f * i), FVector2f(S.X, S.Y * 0.006f * i), FLinearColor(0, 0, 0, A));
			}
			Kutu(FVector2f(0, Ust), FVector2f(S.X, Alt - Ust), FLinearColor(0.f, 0.f, 0.f, 0.32f));   // içerisi loş
			// nefes çubuğu
			const float W = 240.f;
			const FVector2f P0(S.X * 0.5f - W * 0.5f, S.Y * 0.86f);
			Kutu(P0, FVector2f(W, 4.f), FLinearColor(0.15f, 0.15f, 0.15f, 0.8f));
			const FLinearColor Dolu = FMath::Lerp(FLinearColor(0.8f, 0.1f, 0.08f, 0.95f), FLinearColor(0.75f, 0.72f, 0.66f, 0.9f), FMath::Clamp(Nefes * 1.4f, 0.f, 1.f));
			Kutu(P0, FVector2f(W * FMath::Clamp(Nefes, 0.f, 1.f), 4.f), Dolu);
			Yazi(Metin, FVector2f(S.X * 0.5f, S.Y * 0.86f + 28.f), FLinearColor(0.78f, 0.74f, 0.68f, 0.85f));
		}
		else if (Mod == 1 && !EtkilesimIpucuYardim::MenuAcik(GWorld))
		{
			{
				const TSharedRef<FSlateFontMeasure> M = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
				const FVector2f Boy = FVector2f(M->Measure(Metin, Font));
				const FVector2f Orta(S.X * 0.5f, S.Y * 0.62f);
				Kutu(Orta - Boy * 0.5f - FVector2f(22.f, 10.f), Boy + FVector2f(44.f, 20.f), FLinearColor(0.f, 0.f, 0.f, 0.55f));   // okunur zemin
				Yazi(Metin, Orta, FLinearColor(0.92f, 0.89f, 0.80f, 0.95f));
			}
		}
		if (ToastA > 0.01f)
		{
			Yazi(Toast, FVector2f(S.X * 0.5f, S.Y * 0.08f), FLinearColor(0.85f, 0.82f, 0.74f, FMath::Clamp(ToastA, 0.f, 1.f)));
		}
		return L;
	}
};

class FSaklanmaGirdi : public IInputProcessor
{
public:
	bool bV = false;
	virtual void Tick(const float, FSlateApplication&, TSharedRef<ICursor>) override {}
	virtual bool HandleKeyDownEvent(FSlateApplication&, const FKeyEvent& E) override
	{
		if (!E.IsRepeat() && E.GetKey() == EKeys::V)
		{
			bV = true;
		}
		return false;
	}
	virtual const TCHAR* GetDebugName() const override { return TEXT("SaklanmaGirdi"); }
};

// ---------------------------------------------------------------- alt sistem
bool UMahzenDestek::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* W = Cast<UWorld>(Outer);
	return W && (W->IsGameWorld()) && W->GetNetMode() != NM_DedicatedServer && Super::ShouldCreateSubsystem(Outer);
}

TStatId UMahzenDestek::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(UMahzenDestek, STATGROUP_Tickables); }

void UMahzenDestek::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	GSaklanan.Reset();
	GUzakSaklananlar.Reset();
}

void UMahzenDestek::EkraniKur()
{
	if (Ekran.IsValid() || !GEngine || !GEngine->GameViewport || !FSlateApplication::IsInitialized())
	{
		return;
	}
	Ekran = SNew(SSaklanmaEkrani);
	Ekran->SetVisibility(EVisibility::HitTestInvisible);
	if (UFont* F = LoadObject<UFont>(nullptr, TEXT("/Game/Mahzen/UI/F_Mahzen.F_Mahzen")))
	{
		FontObj = F;
		Ekran->Font = FSlateFontInfo(F, 22);
	}
	GEngine->GameViewport->AddViewportWidgetContent(Ekran.ToSharedRef(), 850);
	Girdi = MakeShared<FSaklanmaGirdi>();
	FSlateApplication::Get().RegisterInputPreProcessor(Girdi);
	// 30.11: gerçek kalp atışından kesilmiş tek vuruş (freesound CC0); yoksa eski sentez vuruşa düşer.
	NabizSes = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Uretilen/Nabiz_Tek.Nabiz_Tek"));
	if (!NabizSes)
	{
		NabizSes = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Uretilen/AnaMenu_Nabiz.AnaMenu_Nabiz"));
	}
	DurumSes = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Jumpscare/JS_Sub.JS_Sub"));
}

void UMahzenDestek::Deinitialize()
{
	if (bSaklaniyor)
	{
		if (APawn* P = Saklanan.Get())
		{
			Cik(P, true);
		}
	}
	GSaklanan.Reset();
	if (Girdi.IsValid() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(Girdi);
	}
	Girdi.Reset();
	if (Ekran.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(Ekran.ToSharedRef());
	}
	Ekran.Reset();
	Super::Deinitialize();
}

bool UMahzenDestek::SaklanmisMi(const AActor* Pawn)
{
	return Pawn && (GSaklanan.Get() == Pawn || GUzakSaklananlar.Contains(TWeakObjectPtr<const AActor>(Pawn)));
}

void UMahzenDestek::SunucuSaklan(APawn* Pawn, bool bGir, const FVector& Konum)
{
	ACharacter* Ch = Cast<ACharacter>(Pawn);
	if (!Ch || !Ch->HasAuthority() || Ch->IsLocallyControlled() || Ch->IsHidden())
	{
		return;
	}
	// Dolap menzili 260 cm: uzak bir konum kabul edilmez.
	if (FVector::Dist(Ch->GetActorLocation(), Konum) > 500.f)
	{
		UE_LOG(LogTemp, Log, TEXT("Saklanma: %s istegi reddedildi (uzak)"), *Ch->GetName());
		return;
	}
	const TWeakObjectPtr<const AActor> Z(Ch);
	if (bGir == GUzakSaklananlar.Contains(Z)) { return; }
	UCharacterMovementComponent* Hareket = Ch->GetCharacterMovement();
	Hareket->StopMovementImmediately();
	if (bGir)
	{
		GUzakSaklananlar.Add(Z);
		Ch->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Hareket->DisableMovement();
		Ch->SetActorLocation(Konum, false, nullptr, ETeleportType::TeleportPhysics);
	}
	else
	{
		GUzakSaklananlar.Remove(Z);
		Ch->SetActorLocation(Konum, false, nullptr, ETeleportType::TeleportPhysics);
		Ch->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Hareket->SetMovementMode(MOVE_Walking);
	}
	UE_LOG(LogTemp, Log, TEXT("Saklanma: uzak oyuncu %s %s"), *Ch->GetName(), bGir ? TEXT("girdi") : TEXT("cikti"));
}

void UMahzenDestek::SunucuSaklanUnut(const APawn* Pawn)
{
	if (GUzakSaklananlar.Remove(TWeakObjectPtr<const AActor>(Pawn)) > 0)
	{
		if (const ACharacter* Ch = Cast<ACharacter>(Pawn)) { Ch->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); }
	}
}

void UMahzenDestek::SaklanmayiIptalEt()
{
	if (!bSaklaniyor) { return; }
	if (const ACharacter* Ch = Cast<ACharacter>(Saklanan.Get()))
	{
		Ch->GetCapsuleComponent()->SetCollisionEnabled(EskiCarpisma);
		if (APlayerController* PC = Cast<APlayerController>(Ch->GetController())) { PC->ResetIgnoreMoveInput(); }
	}
	bSaklaniyor = false;
	Saklanan.Reset();
	GSaklanan.Reset();
	if (Ekran.IsValid()) { Ekran->Mod = 0; }
}

AMyCharacter* UMahzenDestek::KizBul(const APawn* Oyuncu)
{
	UWorld* W = GetWorld();
	AMyCharacter* En = nullptr;
	float EnUzak = 0.f;
	for (TActorIterator<AMyCharacter> It(W); It; ++It)
	{
		AMyCharacter* C = *It;
		// İstemcide yapay zekâ kontrolcüsü yoktur: orada kontrolcü aranırsa kız hiç bulunmaz (kalp atışı ve "seni görüyor" çalışmıyordu).
		if (C == Oyuncu || (C->HasAuthority() && C->GetController() == nullptr) || C->IsPlayerControlled())
		{
			continue;
		}
		if (!FindFProperty<FStrProperty>(C->GetClass(), TEXT("GuncelModAdi")))
		{
			continue;
		}
		const float D = Oyuncu ? FVector::Dist(C->GetActorLocation(), Oyuncu->GetActorLocation()) : 0.f;
		if (!En || D < EnUzak)
		{
			En = C;
			EnUzak = D;
		}
	}
	return En;
}

void UMahzenDestek::Tick(float Dt)
{
	UWorld* W = GetWorld();
	if (!W || !UOyunDurumu::OynanisKipindeMi() || Dt <= 0.f || Dt > 1.f)
	{
		return;
	}
	if (const UGirisSekansi* GS = W->GetSubsystem<UGirisSekansi>())
	{
		if (GS->SekansAktifMi())
		{
			return;
		}
	}
	APlayerController* PC = W->GetFirstPlayerController();
	APawn* P = PC ? PC->GetPawn() : nullptr;
	if (!P || !PC->IsLocalController())
	{
		if (bSaklaniyor)
		{
			bSaklaniyor = false;
			GSaklanan.Reset();
		}
		return;
	}
	EkraniKur();
	if (Ekran.IsValid())
	{
		Ekran->ToastA = FMath::Max(0.f, Ekran->ToastA - Dt * 0.45f);
	}
	GerilimGuncelle(Dt, P);
	FonGuncelle(Dt);
	TelsizGuncelle(W, P);
	SaklanmaGuncelle(Dt, P);
	OtoKayitGuncelle(Dt);
	YorgunNefesGuncelle(Dt, P);
}

// ---------------------------------------------------------------- yorgunluk nefesi
void UMahzenDestek::YorgunNefesGuncelle(float Dt, APawn* P)
{
	const bool bAcik = CVarYorgunNefes.GetValueOnGameThread() != 0 && !bSaklaniyor;
	const float Hiz = P ? P->GetVelocity().Size2D() : 0.f;
	// 03.12: nefes yalnız ARALIKSIZ 15 sn koşunca başlar. Eşikten önce 0.4 sn'den uzun duraklama sayacı sıfırlar.
	const float Esik = FMath::Max(15.f, CVarYorgunSure.GetValueOnGameThread());
	static float DurmaSuresi = 0.f;
	if (bAcik && Hiz > 250.f)
	{
		DurmaSuresi = 0.f;
		YurumeSuresi = FMath::Min(YurumeSuresi + Dt, Esik + 8.f);
	}
	else
	{
		DurmaSuresi += Dt;
		if (YurumeSuresi < Esik)
		{
			if (DurmaSuresi > 0.4f || !bAcik) { YurumeSuresi = 0.f; }
		}
		else
		{
			// Yorulduktan sonra dinlenme: ~4 sn'de nefes biter.
			YurumeSuresi = FMath::Max(0.f, YurumeSuresi - Dt * 4.f);
			if (YurumeSuresi < Esik * 0.4f) { YurumeSuresi = 0.f; }
		}
	}

	UAudioComponent* B = YorgunNefesBilesen.Get();
	if (B && bNefesSoniyor && !B->IsPlaying())
	{
		bNefesSoniyor = false;
	}
	const bool bCaliyor = B && B->IsPlaying() && !bNefesSoniyor;

	if (bAcik && YurumeSuresi >= Esik && !bCaliyor)
	{
		if (B)
		{
			B->Stop();   // sönmekte olan nefes: yeni yürüyüşte baştan başlasın
		}
		if (!YorgunNefesSes)
		{
			YorgunNefesSes = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Uretilen/Nefes_Yorgun.Nefes_Yorgun"));
		}
		if (YorgunNefesSes)
		{
			UAudioComponent* Yeni = UGameplayStatics::CreateSound2D(this, YorgunNefesSes, 0.3f, 1.f, 0.f, nullptr, false, false);
			if (Yeni)
			{
				Yeni->FadeIn(1.8f, 0.3f);
				YorgunNefesBilesen = Yeni;
				bNefesSoniyor = false;
			}
		}
	}
	else if (B && bCaliyor)
	{
		if (!bAcik || YurumeSuresi < Esik)
		{
			B->FadeOut(2.0f, 0.f);
			bNefesSoniyor = true;
		}
		else
		{
			// Yürüyüş uzadıkça nefes güçlenir (7 sn eşiğinden sonra ~10 sn'de tepe).
			const float Yuk = FMath::Clamp((YurumeSuresi - Esik) / 10.f, 0.f, 1.f);
			B->SetVolumeMultiplier(FMath::Lerp(0.3f, 0.5f, Yuk));
		}
	}
}

// ---------------------------------------------------------------- gerilim
static TAutoConsoleVariable<int32> CVarKendiAdim(TEXT("mahzen.KendiAdim"), 1, TEXT("1: oyuncunun kendi adim sesi duyulur, 0: sessiz."));
static TAutoConsoleVariable<float> CVarFonSeviye(TEXT("mahzen.FonSeviye"), 0.5f, TEXT("Harita fon sesi, 0 kapali."));
static TAutoConsoleVariable<float> CVarFonGerilim(TEXT("mahzen.FonGerilim"), 0.55f, TEXT("Kiz yaklastikca yukselen gerilim sesi, 0 kapali."));

// ---------------------------------------------------------------- telsiz açılışı (31.12)
// Karakol: oyun avluda başlayınca telsizden tek cümle. Gerçek ses /Game/Audio/Harita/Kar_TelsizSes olunca kendiliğinden çalar, süresi altyazıya uyar.
static TAutoConsoleVariable<int32> CVarTelsiz(TEXT("mahzen.Telsiz"), 1, TEXT("1: Karakol acilisindaki telsiz cumlesi, 0: kapali."));
static int32 GTelsizTest = 0;
#if !UE_BUILD_SHIPPING
static FAutoConsoleCommand GTelsizTestKomutu(TEXT("mahzen.TelsizTest"), TEXT("Karakol telsiz cumlesini yeniden calar."), FConsoleCommandDelegate::CreateLambda([]() { GTelsizTest = 1; }));
#endif

static void TelsizGuncelle(UWorld* W, const APawn* P)
{
	struct FTelsiz
	{
		TWeakObjectPtr<UWorld> Dunya;
		int32 Asama = 0;          // 0 bekliyor, 1 cızırtı, 2 konuşma, 3 bitti
		double Bas = 0.0;
		float Sure = 9.f;
		TWeakObjectPtr<UAudioComponent> Cizirti;
		TSharedPtr<STextBlock> Yazi;
		TSharedPtr<SWidget> Kok;
	};
	static FTelsiz T;
	UGameViewportClient* V = GEngine ? GEngine->GameViewport.Get() : nullptr;
	auto Kapat = [V]()
	{
		if (T.Kok.IsValid() && V) { V->RemoveViewportWidgetContent(T.Kok.ToSharedRef()); }
		T.Kok.Reset();
		T.Yazi.Reset();
		if (UAudioComponent* C = T.Cizirti.Get()) { C->FadeOut(0.6f, 0.f); }
		T.Cizirti = nullptr;
	};
	if (T.Dunya.Get() != W) { Kapat(); T = FTelsiz(); T.Dunya = W; }
	if (GTelsizTest) { GTelsizTest = 0; Kapat(); T.Asama = 0; T.Bas = -1.0; }
	if (T.Asama == 3 || !V) { return; }
	const double Simdi = W->GetTimeSeconds();
	if (T.Asama == 0)
	{
		if (T.Bas >= 0.0)
		{
			// Yalnız avluda başlayan yeni oyunda; içeride süren kayıtta susar.
			if (CVarTelsiz.GetValueOnGameThread() == 0 || UAudioFunctionLibrary::HaritaNo(W) != 1) { T.Asama = 3; return; }
			const UMahzenHaritaAltSistemi* H = W->GetSubsystem<UMahzenHaritaAltSistemi>();
			if (!H || !H->Hazir() || UOyunDurumu::BeklemedeMi() || Simdi < 4.0 || KasetAcikMi()) { return; }
			const int32 B = H->BolgeNo(P->GetActorLocation());
			if (B == INDEX_NONE || !H->BolgeAdi(B).StartsWith(TEXT("Dış avlu"))) { if (B != INDEX_NONE || Simdi > 20.0) { T.Asama = 3; } return; }
		}
		if (USoundBase* S = UAudioFunctionLibrary::HaritaSesi(TEXT("Kar_Telsiz"))) { T.Cizirti = UGameplayStatics::SpawnSound2D(W, S, 0.55f); }
		T.Bas = Simdi;
		T.Asama = 1;
		UE_LOG(LogTemp, Log, TEXT("Telsiz: basladi, gercek ses %d"), UAudioFunctionLibrary::HaritaSesi(TEXT("Kar_TelsizSes")) ? 1 : 0);
		return;
	}
	const float Gecen = static_cast<float>(Simdi - T.Bas);
	if (T.Asama == 1)
	{
		if (Gecen < 1.4f) { return; }
		T.Sure = 9.f;
		if (USoundBase* S = UAudioFunctionLibrary::HaritaSesi(TEXT("Kar_TelsizSes")))
		{
			UGameplayStatics::PlaySound2D(W, S, 1.f);
			T.Sure = FMath::Clamp(S->GetDuration(), 4.f, 20.f);
		}
		if (UAudioComponent* C = T.Cizirti.Get()) { C->AdjustVolume(0.3f, 0.4f); }   // konuşurken cızırtı geri çekilir
		FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Regular", 20);
		if (UFont* F = LoadObject<UFont>(nullptr, TEXT("/Game/Mahzen/UI/F_Mahzen.F_Mahzen"))) { Font = FSlateFontInfo(F, 20); }
		SAssignNew(T.Kok, SOverlay).Visibility(EVisibility::HitTestInvisible)
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(40.f, 0.f, 40.f, 90.f)
			[
				SAssignNew(T.Yazi, STextBlock).Font(Font).Justification(ETextJustify::Center)
				.ColorAndOpacity(FLinearColor(0.82f, 0.82f, 0.78f, 1.f)).ShadowOffset(FVector2D(1.5f, 1.5f)).ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.9f))
			];
		V->AddViewportWidgetContent(T.Kok.ToSharedRef(), 840);
		T.Asama = 2;
		T.Bas = Simdi;
		return;
	}
	const float Oran = Gecen / T.Sure;
	if (Oran > 1.12f) { Kapat(); T.Asama = 3; return; }
	if (T.Yazi.IsValid())
	{
		T.Yazi->SetText(FText::FromString(Oran < 0.34f ? TEXT("Kayıp kız dosyası hâlâ içeride...") : Oran < 0.68f ? TEXT("Kızın sakladığı beş notu bulun...") : TEXT("...ve sakın o çocuğa yaklaşmayın.")));
	}
}

void MahzenAdimGuncelle(UWorld* W);   // AudioFunctionLibrary.cpp
bool MahzenAnomaliSurer(const UWorld* W);   // KorkuIsikSistemi.cpp

void UMahzenDestek::FonGuncelle(float Dt)
{
	UWorld* W = GetWorld();
	if (!W) { return; }
	if (!bFonDenendi)
	{
		bFonDenendi = true;
		static const TCHAR* Fonlar[] = { TEXT("Fo_Ev"), TEXT("Fo_Karakol"), TEXT("Fo_Mezbaha"), TEXT("Fo_Okul"), TEXT("Fo_Otel") };
		USoundClass* Sinif = LoadObject<USoundClass>(nullptr, TEXT("/Game/Mahzen/Audio/SC_Muzik.SC_Muzik"));
		auto Kur = [W, Sinif](const TCHAR* Ad) -> UAudioComponent*
		{
			USoundBase* Ses = UAudioFunctionLibrary::HaritaSesi(Ad);
			UAudioComponent* B = Ses ? UGameplayStatics::CreateSound2D(W, Ses, 0.001f, 1.f, 0.f, nullptr, false, false) : nullptr;
			if (B)
			{
				B->bIsUISound = false;   // duraklatınca sussun
				B->SoundClassOverride = Sinif;
				B->Play();
			}
			return B;
		};
		FonBilesen = Kur(Fonlar[UAudioFunctionLibrary::HaritaNo(this)]);
		GerilimBilesen = Kur(TEXT("Ort_Gerilim"));
	}
	// 30.12: oyuncunun adım sesi Blueprint'te KendiAyakSesiAcik ile kapalıydı; co-op'ta öteki oyuncular için de açılır.
	for (TActorIterator<APawn> It(W); It; ++It)
	{
		if (const FBoolProperty* Oz = FindFProperty<FBoolProperty>(It->GetClass(), TEXT("KendiAyakSesiAcik")))
		{
			Oz->SetPropertyValue_InContainer(*It, CVarKendiAdim.GetValueOnGameThread() != 0);
		}
	}
	MahzenAdimGuncelle(CVarKendiAdim.GetValueOnGameThread() != 0 ? W : nullptr);
	const bool bBitti = UOyunSonu::Aktif();
	const bool bKovalama = KovalamaKalan > 0.f;
	// Kovalama müziği girince fon ve gerilim geri çekilir.
	// 31.12: sessizlik anı. Sürekli çalan fon kulağa alışıyor; 50-110 sn'de bir 8 sn tamamen çekilir, oyuncu kendi adımıyla kalır.
	static TAutoConsoleVariable<int32> CVarSessizlik(TEXT("mahzen.SessizlikAni"), 1, TEXT("1: fon sesi arada tamamen susar."));
	static TWeakObjectPtr<UWorld> SSesDunya;
	static double SSessizBas = 0.0;
	const double SesSimdi = W->GetTimeSeconds();
	if (SSesDunya.Get() != W || SesSimdi > SSessizBas + 8.0) { SSesDunya = W; SSessizBas = SesSimdi + FMath::FRandRange(50.0, 110.0); }
	const bool bSessiz = (CVarSessizlik.GetValueOnGameThread() != 0 && SesSimdi >= SSessizBas) || MahzenAnomaliSurer(W);
	const float FonHedef = (bBitti || bSessiz) ? 0.f : CVarFonSeviye.GetValueOnGameThread() * (bKovalama ? 0.4f : 1.f);
	// 22 m'de başlar, 6 m'de tam. Kız görünmese de duyulur: yaklaştığının tek işareti.
	const float Yakin = Kiz.IsValid() ? FMath::Clamp((2200.f - KizMesafe) / 1600.f, 0.f, 1.f) : 0.f;
	const float GerHedef = (bBitti || bKovalama) ? 0.f : CVarFonGerilim.GetValueOnGameThread() * Yakin * Yakin;
	FonDuzey = FMath::FInterpConstantTo(FonDuzey, FonHedef, Dt, bSessiz ? 0.35f : 0.12f);
	GerilimDuzey = FMath::FInterpConstantTo(GerilimDuzey, GerHedef, Dt, 0.15f);
	if (FonBilesen) { FonBilesen->SetVolumeMultiplier(FMath::Max(0.001f, FonDuzey)); }
	if (GerilimBilesen) { GerilimBilesen->SetVolumeMultiplier(FMath::Max(0.001f, GerilimDuzey)); }
}

void UMahzenDestek::GerilimGuncelle(float Dt, APawn* P)
{
	if (CVarGerilim.GetValueOnGameThread() == 0)
	{
		return;
	}
	UWorld* W = GetWorld();
	KizAramaSayaci -= Dt;
	if (KizAramaSayaci <= 0.f || !Kiz.IsValid())
	{
		Kiz = KizBul(P);
		KizAramaSayaci = 2.f;
	}
	AMyCharacter* K = Kiz.Get();
	if (!K)
	{
		KizMesafe = 99999.f;
		bKizAcik = false;
		bKizGorunuyor = false;
		return;
	}
	KizMesafe = FVector::Dist(K->GetActorLocation(), P->GetActorLocation());

	GorusSayaci -= Dt;
	if (GorusSayaci <= 0.f)
	{
		GorusSayaci = 0.25f;
		APlayerController* PC = Cast<APlayerController>(P->GetController());
		FVector Cam = P->GetActorLocation();
		FRotator Rot = P->GetControlRotation();
		if (PC)
		{
			PC->GetPlayerViewPoint(Cam, Rot);
		}
		const FVector Hedef = K->GetActorLocation() + FVector(0, 0, 60);
		const FVector Yon = (Hedef - Cam).GetSafeNormal();
		FCollisionQueryParams Q(SCENE_QUERY_STAT(MahzenGerilimGor), false, P);
		Q.AddIgnoredActor(K);
		FHitResult H;
		const bool bAcik = !W->LineTraceSingleByChannel(H, Cam, Hedef, ECC_Visibility, Q);
		// Kız seni "görüyor": 600 cm içinde, açık görüş, solmuş/hayalet değil ve sırtı dönük değil.
		const FVector KizeYon = (Cam - K->GetActorLocation()).GetSafeNormal();
		const bool bKizBakiyor = FVector::DotProduct(K->GetActorForwardVector(), KizeYon) > -0.2f;
		bKizAcik = bAcik && KizMesafe < 600.f && K->HayaletGorunurluk >= 0.5f && bKizBakiyor;
		bKizGorunuyor = bAcik && KizMesafe < 3500.f && (FVector::DotProduct(Rot.Vector(), Yon) > 0.3f || bSaklaniyor);

		if (const FStrProperty* MP = FindFProperty<FStrProperty>(K->GetClass(), TEXT("GuncelModAdi")))
		{
			const FString Mod = MP->GetPropertyValue_InContainer(K);
			if (!SonMod.IsEmpty() && Mod != SonMod && DurumSes)
			{
				UGameplayStatics::PlaySound2D(W, DurumSes, Mod.Contains(TEXT("gresif")) ? 0.7f : 0.4f, 0.9f);
			}
			SonMod = Mod;
		}
	}

	// Kovalama müziği: kız açık görüşte 14 m içindeyken girer, iz kaybolduktan 6 sn sonra söner. Ev haritasına dokunmaz.
	if (UAudioFunctionLibrary::HaritaNo(this) > 0)
	{
		KovalamaKalan = (bKizGorunuyor && KizMesafe < 1400.f && !UOyunSonu::Aktif()) ? 6.f : KovalamaKalan - Dt;
		UAudioComponent* B = KovalamaBilesen;
		if (KovalamaKalan > 0.f && !B)
		{
			if (USoundBase* Ses = UAudioFunctionLibrary::HaritaSesi(TEXT("Ort_Kovalama")))
			{
				B = UGameplayStatics::CreateSound2D(W, Ses, 1.f, 1.f, 0.f, nullptr, false, false);
				if (B)
				{
					B->bIsUISound = false;
					B->SoundClassOverride = LoadObject<USoundClass>(nullptr, TEXT("/Game/Mahzen/Audio/SC_Muzik.SC_Muzik"));
					B->FadeIn(0.5f, 0.55f);
					KovalamaBilesen = B;
				}
			}
		}
		else if (KovalamaKalan <= 0.f && B)
		{
			B->FadeOut(3.f, 0.f);
			KovalamaBilesen = nullptr;
		}
	}

	// 05.12: kalp atisi cok sik duyuluyordu (24 m): menzil 14 m'ye, ses seviyesi daha kisik.
	float I = FMath::Clamp(1.f - (KizMesafe - 250.f) / (1300.f - 250.f), 0.f, 1.f);
	if (bKizGorunuyor)
	{
		I = FMath::Min(1.f, I * 1.25f + 0.15f);
	}
	if (bSaklaniyor)
	{
		I = FMath::Max(I, 0.3f);
	}
	if (KizMesafe > 1400.f && !bSaklaniyor)
	{
		VurusSayaci = 0.f;
		return;
	}
	if (!NabizSes)
	{
		return;
	}
	const float Aralik = FMath::Lerp(2.6f, 0.9f, I);   // 05.12: 1.3..0.4 sn cok sikti
	VurusSayaci += Dt;
	if (VurusSayaci >= Aralik)
	{
		VurusSayaci = 0.f;
		IkinciSes = 0.08f + 0.60f * I;
		UGameplayStatics::PlaySound2D(W, NabizSes, IkinciSes, 0.9f + 0.25f * I);
		IkinciVurus = Aralik * 0.18f;
	}
	if (IkinciVurus >= 0.f)
	{
		IkinciVurus -= Dt;
		if (IkinciVurus < 0.f)
		{
			UGameplayStatics::PlaySound2D(W, NabizSes, IkinciSes * 0.6f, 0.85f);
			IkinciVurus = -1.f;
		}
	}
}

// ---------------------------------------------------------------- saklanma
bool UMahzenDestek::DolapBul(APawn* Oyuncu, FVector& Merkez, float& TabanZ, FVector& Ic) const
{
	UWorld* W = GetWorld();
	APlayerController* PC = Cast<APlayerController>(Oyuncu->GetController());
	if (!W || !PC)
	{
		return false;
	}
	FVector Cam;
	FRotator Rot;
	PC->GetPlayerViewPoint(Cam, Rot);
	FCollisionQueryParams Q(SCENE_QUERY_STAT(MahzenSaklanDolap), false, Oyuncu);
	FHitResult H;
	if (!W->LineTraceSingleByChannel(H, Cam, Cam + Rot.Vector() * 260.f, ECC_Visibility, Q))
	{
		return false;
	}

	// 23.12: isin dolabin (ya da kapaginin) kendisine degmeli; yakinindaki duvarda "[V] Saklan" cikmasin.
	{
		const AStaticMeshActor* V = Cast<AStaticMeshActor>(H.GetActor());
		const UStaticMeshComponent* VC = V ? V->GetStaticMeshComponent() : nullptr;
		const FString VAd = VC && VC->GetStaticMesh() ? VC->GetStaticMesh()->GetName().ToLower() : FString();
		if (!VAd.Contains(TEXT("cabinet"))) { return false; }
	}

	AStaticMeshActor* En = nullptr;
	float EnD = 1e9f;
	FBox EnKutu(ForceInit);
	for (TActorIterator<AStaticMeshActor> It(W); It; ++It)
	{
		AStaticMeshActor* A = *It;
		UStaticMeshComponent* C = A->GetStaticMeshComponent();
		if (!C || !C->GetStaticMesh())
		{
			continue;
		}
		const FString Ad = C->GetStaticMesh()->GetName().ToLower();
		// Yalnız tapınak (GothicCabinet) ve salon (vintage_cabinet) dolapları; ofis dosya dolabı saklanma noktası DEĞİL.
		if (!(Ad.Contains(TEXT("gothiccabinet")) || Ad.Contains(TEXT("vintage_cabinet")))
			|| Ad.Contains(TEXT("_door")) || Ad.Contains(TEXT("_drawer")))
		{
			continue;
		}
		const FBox K = A->GetComponentsBoundingBox();
		const FVector Boy = K.GetSize();
		// Boy sığacak kadar uzun, derinlik/genişlik oyuncuya yeter, dev değil.
		if (Boy.Z < 150.0 || FMath::Min(Boy.X, Boy.Y) < 45.0 || FMath::Max(Boy.X, Boy.Y) > 260.0)
		{
			continue;
		}
		if (!K.ExpandBy(25.0).IsInside(H.ImpactPoint))
		{
			continue;
		}
		const float D = FVector::Dist(K.GetCenter(), H.ImpactPoint);
		if (D < EnD)
		{
			EnD = D;
			En = A;
			EnKutu = K;
		}
	}
	if (!En)
	{
		return false;
	}
	Merkez = EnKutu.GetCenter();
	TabanZ = EnKutu.Min.Z;
	Ic = EnKutu.GetExtent();
	return true;
}

void UMahzenDestek::Gir(APawn* Oyuncu, const FVector& Merkez, float TabanZ)
{
	ACharacter* Ch = Cast<ACharacter>(Oyuncu);
	APlayerController* PC = Cast<APlayerController>(Oyuncu->GetController());
	if (!Ch || !PC)
	{
		return;
	}
	GirisKonum = Oyuncu->GetActorLocation();
	GirisBakis = PC->GetControlRotation();
	UCapsuleComponent* Kap = Ch->GetCapsuleComponent();
	EskiCarpisma = Kap->GetCollisionEnabled();
	Kap->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Ch->GetCharacterMovement()->StopMovementImmediately();
	Ch->GetCharacterMovement()->DisableMovement();
	PC->SetIgnoreMoveInput(true);
	Oyuncu->SetActorLocation(FVector(Merkez.X, Merkez.Y, TabanZ + Kap->GetScaledCapsuleHalfHeight() + 2.f), false, nullptr, ETeleportType::TeleportPhysics);
	const FVector Dis = GirisKonum - Merkez;
	PC->SetControlRotation(FRotator(0.f, Dis.Rotation().Yaw, 0.f));
	if (!Oyuncu->HasAuthority())
	{
		if (UEtkilesimSunucu* Es = Oyuncu->FindComponentByClass<UEtkilesimSunucu>()) { Es->ServerSaklan(true, Oyuncu->GetActorLocation()); }
	}
	bSaklaniyor = true;
	Saklanan = Oyuncu;
	GSaklanan = Oyuncu;
	NefesKalan = CVarNefes.GetValueOnGameThread();
	NefesToplam = NefesKalan;
	Bekleme = 0.6f;
	UE_LOG(LogTemp, Log, TEXT("Saklanma: girildi (merkez %.0f,%.0f,%.0f)"), Merkez.X, Merkez.Y, Merkez.Z);
}

void UMahzenDestek::Cik(APawn* Oyuncu, bool bZorla)
{
	if (ACharacter* Ch = Cast<ACharacter>(Oyuncu))
	{
		Ch->GetCapsuleComponent()->SetCollisionEnabled(EskiCarpisma);
		Oyuncu->SetActorLocation(GirisKonum + FVector(0, 0, 4), false, nullptr, ETeleportType::TeleportPhysics);
		Ch->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		if (APlayerController* PC = Cast<APlayerController>(Oyuncu->GetController()))
		{
			PC->ResetIgnoreMoveInput();
			UEtkilesimSunucu* Es = Oyuncu->HasAuthority() ? nullptr : Oyuncu->FindComponentByClass<UEtkilesimSunucu>();
			if (Es) { Es->ServerSaklan(false, Oyuncu->GetActorLocation()); }
		}
	}
	bSaklaniyor = false;
	Saklanan.Reset();
	GSaklanan.Reset();
	Bekleme = bZorla ? 4.f : 2.5f;
	if (Ekran.IsValid())
	{
		Ekran->Mod = 0;
		if (bZorla)
		{
			Ekran->Toast = TEXT("Nefesin tükendi");
			Ekran->ToastA = 1.f;
		}
	}
	UE_LOG(LogTemp, Log, TEXT("Saklanma: cikildi (zorla=%d)"), bZorla ? 1 : 0);
}

void UMahzenDestek::SaklanDegistir()
{
	UWorld* W = GetWorld();
	APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
	APawn* P = PC ? PC->GetPawn() : nullptr;
	if (!P || CVarSaklan.GetValueOnGameThread() == 0)
	{
		return;
	}
	if (bSaklaniyor)
	{
		Cik(P, false);
		return;
	}
	if (Bekleme > 0.f)
	{
		return;
	}
	FVector Merkez, Ic;
	float Z;
	if (!DolapBul(P, Merkez, Z, Ic))
	{
		return;
	}
	if (bKizAcik)
	{
		UE_LOG(LogTemp, Log, TEXT("Saklanma: reddedildi, kiz=%s mesafe=%.0f"), Kiz.IsValid() ? *Kiz->GetName() : TEXT("?"), KizMesafe);
		if (Ekran.IsValid())
		{
			Ekran->Toast = TEXT("Seni görüyor!");
			Ekran->ToastA = 1.f;
		}
		Bekleme = 1.f;
		return;
	}
	Gir(P, Merkez, Z);
}

void UMahzenDestek::SaklanmaGuncelle(float Dt, APawn* P)
{
	if (CVarSaklan.GetValueOnGameThread() == 0 || !Ekran.IsValid())
	{
		return;
	}
	Bekleme = FMath::Max(0.f, Bekleme - Dt);
	if (Girdi.IsValid() && Girdi->bV)
	{
		Girdi->bV = false;
		SaklanDegistir();
	}
	if (bSaklaniyor)
	{
		if (!P || P != Saklanan.Get())
		{
			bSaklaniyor = false;
			GSaklanan.Reset();
			Ekran->Mod = 0;
			return;
		}
		NefesKalan -= Dt * (KizMesafe < 500.f ? 1.6f : 1.f);
		Ekran->Mod = 2;
		Ekran->Nefes = NefesKalan / FMath::Max(1.f, NefesToplam);
		Ekran->Titre = FMath::Clamp(1.f - (KizMesafe - 200.f) / 1200.f, 0.f, 1.f);
		Ekran->Metin = TEXT("[V] dışarı çık");
		if (NefesKalan <= 0.f)
		{
			Cik(P, true);
		}
		return;
	}
	IpucuSayaci -= Dt;
	if (IpucuSayaci <= 0.f)
	{
		IpucuSayaci = 0.12f;
		FVector M, Ic;
		float Z;
		if (Bekleme <= 0.f && DolapBul(P, M, Z, Ic))
		{
			Ekran->Mod = 1;
			Ekran->Metin = bKizAcik ? TEXT("Seni görüyor — saklanamazsın!") : TEXT("[V] Saklan");
		}
		else
		{
			Ekran->Mod = 0;
		}
	}
}

// ---------------------------------------------------------------- otomatik kayıt
void UMahzenDestek::OtoKayitGuncelle(float Dt)
{
	if (CVarOtoKayit.GetValueOnGameThread() == 0)
	{
		return;
	}
	KayitSayaci -= Dt;
	if (KayitSayaci > 0.f)
	{
		return;
	}
	KayitSayaci = 2.f;
	UWorld* W = GetWorld();
	if (!W || !W->GetGameInstance() || W->GetNetMode() == NM_Client)
	{
		return;
	}
	const FIntProperty* IP = FindFProperty<FIntProperty>(W->GetGameInstance()->GetClass(), TEXT("MuhurlenmisOdaSayisi"));
	if (!IP)
	{
		return;
	}
	const int32 Simdi = IP->GetPropertyValue_InContainer(W->GetGameInstance());
	// 06.12: oyun sonu (kilitlenme/çıkmaz/zafer/ölüm) ekranı açıkken KAYDETME: bitirilemez bir durum kaydedilmesin.
	if (SonMuhurSayisi >= 0 && Simdi > SonMuhurSayisi && !bSaklaniyor && !UOyunSonu::Aktif())
	{
		const bool bTamam = UOyunDurumu::Kaydet(W);
		UE_LOG(LogTemp, Log, TEXT("OtoKayit: muhur %d -> %d, kayit=%d"), SonMuhurSayisi, Simdi, bTamam ? 1 : 0);
		if (bTamam && Ekran.IsValid())
		{
			Ekran->Toast = TEXT("KAYDEDİLDİ");
			Ekran->ToastA = 1.4f;
		}
	}
	SonMuhurSayisi = Simdi;
}

static FAutoConsoleCommandWithWorld CmdSaklanTest(TEXT("mahzen.SaklanTest"), TEXT("En yakin dolaba saklan / cik."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* W)
	{
		if (W)
		{
			if (UMahzenDestek* S = W->GetSubsystem<UMahzenDestek>())
			{
				S->SaklanDegistir();
			}
		}
	}));
