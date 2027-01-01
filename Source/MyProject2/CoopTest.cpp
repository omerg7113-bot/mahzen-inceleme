// İki süreçli co-op testi (24.12). Aynı bilgisayarda iki ayrı oyun açılır (kuran + katılan), aralarında gerçek ağ trafiği olur.
//
// Yalnız `-MahzenCoopTest=<rol>` komut satırıyla çalışır; normal oyunda hiçbir şey yapmaz, Shipping'e derlenmez.
// Süreç `-MahzenCoopDizin=<klasör>` içindeki `<rol>.txt` dosyasını izler ve eklenen her satırı konsol komutu gibi çalıştırır.
// Komutlar betik kapsamı DIŞINDA (çekirdek ticker) çalıştığı için Server RPC'leri gerçekten ağdan gider.
// Çalıştırma betiği: Tools/coop_test.py

#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING

#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SViewport.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EtkilesimSunucu.h"
#include "Asansor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "InputKeyEventArgs.h"
#include "LobiDurumu.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "OyunDurumu.h"
#include "CanSistemi.h"
#include "EnvanterEkrani.h"
#include "FenerPili.h"
#include "Framework/Application/SlateApplication.h"
#include "HaritaEkrani.h"
#include "MahzenArayuz.h"
#include "OyunDestek.h"
#include "OyunSonu.h"
#include "Radyo.h"

namespace CoopTest
{
	FString Rol;
	FString Dosya;
	int32 Islenen = 0;

	UWorld* OyunDunyasi()
	{
		if (!GEngine) { return nullptr; }
		for (const FWorldContext& C : GEngine->GetWorldContexts())
		{
			if (C.World() && C.World()->IsGameWorld()) { return C.World(); }
		}
		return nullptr;
	}

	APlayerController* YerelPC(UWorld* W)
	{
		return W && GEngine ? GEngine->GetFirstLocalPlayerController(W) : nullptr;
	}

	UEtkilesimSunucu* YerelBilesen(UWorld* W)
	{
		const APlayerController* PC = YerelPC(W);
		return PC && PC->GetPawn() ? PC->GetPawn()->FindComponentByClass<UEtkilesimSunucu>() : nullptr;
	}

	/** Yerel oyuncunun kamerasını dünya noktasına çevirir (fareyle bakmanın karşılığı). */
	bool Bak(UWorld* W, const FVector& Nokta)
	{
		APlayerController* PC = YerelPC(W);
		if (!PC) { return false; }
		FVector Goz; FRotator Eski;
		PC->GetPlayerViewPoint(Goz, Eski);
		PC->SetControlRotation((Nokta - Goz).Rotation());
		return true;
	}

	bool Tikla(float)
	{
		FString Metin;
		if (!FPaths::FileExists(Dosya) || !FFileHelper::LoadFileToString(Metin, *Dosya, FFileHelper::EHashOptions::None, FILEREAD_AllowWrite))
		{
			return true;
		}
		TArray<FString> Satirlar;
		Metin.ParseIntoArrayLines(Satirlar, true);
		if (Islenen < Satirlar.Num())
		{
			// Tik başına tek satır: ardışık komutların arasında en az bir kare geçsin.
			const FString Komut = Satirlar[Islenen++];
			UWorld* W = OyunDunyasi();
			UE_LOG(LogTemp, Display, TEXT("CTEST[%s] #%d > %s"), *Rol, Islenen, *Komut);
			if (W && GEngine && !GEngine->Exec(W, *Komut))
			{
				UE_LOG(LogTemp, Warning, TEXT("CTEST[%s] #%d TANINMADI: %s"), *Rol, Islenen, *Komut);
			}
		}
		return true;
	}

	void Baslat()
	{
		if (!FParse::Value(FCommandLine::Get(), TEXT("-MahzenCoopTest="), Rol) || Rol.IsEmpty()) { return; }
		FString Dizin;
		if (!FParse::Value(FCommandLine::Get(), TEXT("-MahzenCoopDizin="), Dizin))
		{
			Dizin = FPaths::ProjectDir() / TEXT("Saved/CoopTest");
		}
		Dosya = Dizin / (Rol + TEXT(".txt"));
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Tikla), 0.05f);
		UE_LOG(LogTemp, Display, TEXT("CTEST[%s] HAZIR, komut dosyasi: %s"), *Rol, *Dosya);
	}

	struct FKayit
	{
		FKayit() { FCoreDelegates::OnFEngineLoopInitComplete.AddStatic(&Baslat); }
	};
	FKayit GKayit;
}

static FAutoConsoleCommandWithWorldAndArgs GCtKatil(TEXT("ct.katil"), TEXT("ct.katil <adres>: Steam'siz katilma (UMahzenOturum::OnKatilmaBitti ile ayni adimlar)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
	{
		if (APlayerController* PC = CoopTest::YerelPC(W))
		{
			UOyunDurumu::AcilisSecenegiAyarla(FString());
			UOyunDurumu::ModAyarla(EOyunModu::Oynanis);
			PC->ClientTravel(A.Num() > 0 ? A[0] : FString(TEXT("127.0.0.1")), TRAVEL_Absolute);
		}
	}));

static FAutoConsoleCommandWithWorld GCtTamam(TEXT("ct.tamam"), TEXT("On salondaki TAMAM dugmesi (kuran oyuncu)."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* W)
	{
		int32 Adet = 0;
		for (TActorIterator<ALobiDurumu> It(W); It; ++It) { It->TamamBasildi(); ++Adet; }
		UE_LOG(LogTemp, Display, TEXT("CTEST tamam: %d lobi"), Adet);
	}));

static FAutoConsoleCommandWithWorldAndArgs GCtTus(TEXT("ct.tus"), TEXT("ct.tus <Tus> [sn]: yerel oyuncuda gercek tus basma/birakma."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
	{
		APlayerController* PC = CoopTest::YerelPC(W);
		if (!PC || A.Num() < 1) { return; }
		const FKey Tus(*A[0]);
		if (!Tus.IsValid()) { UE_LOG(LogTemp, Warning, TEXT("CTEST tus gecersiz: %s"), *A[0]); return; }
		const float Sure = A.Num() > 1 ? FCString::Atof(*A[1]) : 0.12f;
		PC->InputKey(FInputKeyEventArgs(nullptr, INPUTDEVICEID_NONE, Tus, IE_Pressed, 1.f, false, FPlatformTime::Cycles64()));
		TWeakObjectPtr<APlayerController> Zayif(PC);
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Zayif, Tus](float)
		{
			if (Zayif.IsValid())
			{
				Zayif->InputKey(FInputKeyEventArgs(nullptr, INPUTDEVICEID_NONE, Tus, IE_Released, 0.f, false, FPlatformTime::Cycles64()));
			}
			return false;
		}), Sure);
	}));

static FAutoConsoleCommandWithWorldAndArgs GCtBak(TEXT("ct.bak"), TEXT("ct.bak <x> <y> <z>: yerel oyuncu bu noktaya bakar."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
	{
		if (A.Num() >= 3) { CoopTest::Bak(W, FVector(FCString::Atod(*A[0]), FCString::Atod(*A[1]), FCString::Atod(*A[2]))); }
	}));

static FAutoConsoleCommandWithWorldAndArgs GCtBakAd(TEXT("ct.bakad"), TEXT("ct.bakad <aktorAdi>: yerel oyuncu bu ada sahip aktorun merkezine bakar."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
	{
		if (!W || A.Num() < 1) { return; }
		for (TActorIterator<AActor> It(W); It; ++It)
		{
			if (It->GetName() == A[0])
			{
				FVector Orta, Yari;
				It->GetActorBounds(false, Orta, Yari);
				CoopTest::Bak(W, Orta);
				return;
			}
		}
		UE_LOG(LogTemp, Warning, TEXT("CTEST bakad: aktor yok %s"), *A[0]);
	}));

static FAutoConsoleCommandWithWorldAndArgs GCtKullan(TEXT("ct.kullan"), TEXT("ct.kullan <esya adi>: envanterden kullan (E/F ile ayni yol)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
	{
		if (UEtkilesimSunucu* B = CoopTest::YerelBilesen(W)) { B->EsyaKullan(FString::Join(A, TEXT(" "))); }
	}));

static FAutoConsoleCommandWithWorldAndArgs GCtBirak(TEXT("ct.birak"), TEXT("ct.birak <esya adi>: envanterden firlat (G ile ayni yol)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
	{
		if (UEtkilesimSunucu* B = CoopTest::YerelBilesen(W)) { B->EsyaBirak(FString::Join(A, TEXT(" "))); }
	}));

static FAutoConsoleCommandWithWorldAndArgs GCtMobilya(TEXT("ct.mobilya"), TEXT("ct.mobilya <indeks>: cekmece/kapak ac-kapa."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
	{
		if (UEtkilesimSunucu* B = CoopTest::YerelBilesen(W)) { B->MobilyaDegistir(A.Num() > 0 ? FCString::Atoi(*A[0]) : 0); }
	}));

static FAutoConsoleCommandWithWorldAndArgs GCtAsansor(TEXT("ct.asansor"), TEXT("ct.asansor <0 kabin|1 alt|2 ust>: asansor kolu."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
	{
		if (UEtkilesimSunucu* B = CoopTest::YerelBilesen(W)) { B->AsansorKullan(AAsansor::Bul(W), A.Num() > 0 ? FCString::Atoi(*A[0]) : 0); }
	}));

/** Kapıya (ada göre) doğrudan eylem: nişan/geometri değil, yetki ve kural denetimi sınanır. */
static FAutoConsoleCommandWithWorldAndArgs GCtKapi(TEXT("ct.kapi"), TEXT("ct.kapi <kullan|muhur|al|kasa> <aktorAdi>"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
	{
		UEtkilesimSunucu* B = CoopTest::YerelBilesen(W);
		if (!B || A.Num() < 2) { return; }
		for (TActorIterator<AActor> It(W); It; ++It)
		{
			if (It->GetName() != A[1]) { continue; }
			if (A[0] == TEXT("muhur")) { B->OdayiMuhurle(*It); }
			else if (A[0] == TEXT("al")) { B->EsyayiAl(*It); }
			else if (A[0] == TEXT("kasa")) { B->KasayiAc(*It); }
			else { B->KapiyiKullan(*It); }
			return;
		}
		UE_LOG(LogTemp, Warning, TEXT("CTEST kapi: aktor yok %s"), *A[1]);
	}));

static FAutoConsoleCommandWithWorldAndArgs GCtVTus(TEXT("ct.vtus"), TEXT("ct.vtus <Tus>: Slate uzerinden gercek klavye olayi (V saklan, menu tuslari)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld*)
	{
		if (A.Num() < 1 || !FSlateApplication::IsInitialized()) { return; }
		const FKey Tus(*A[0]);
		const FKeyEvent E(Tus, FModifierKeysState(), 0, false, 0, 0);
		FSlateApplication::Get().ProcessKeyDownEvent(E);
		FSlateApplication::Get().ProcessKeyUpEvent(E);
	}));

static FAutoConsoleCommandWithWorldAndArgs GCtTikla(TEXT("ct.tikla"), TEXT("ct.tikla <x 0-1> <y 0-1> [yalniz]: oyun penceresinin bu noktasina fareyi goturur ve sol tiklar (yalniz=1: tiklamaz)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
	{
		const TSharedPtr<SViewport> V = W && W->GetGameViewport() ? W->GetGameViewport()->GetGameViewportWidget() : nullptr;
		if (!V.IsValid() || A.Num() < 2) { return; }
		const FGeometry& G = V->GetCachedGeometry();
		const FVector2D P = G.LocalToAbsolute(G.GetLocalSize() * FVector2D(FCString::Atod(*A[0]), FCString::Atod(*A[1])));
		FSlateApplication& S = FSlateApplication::Get();
		if (FParse::Param(FCommandLine::Get(), TEXT("RenderOffscreen"))) { S.SetCursorPos(P); }   // yalniz sanal imlec: kullanicinin faresine dokunma
		const FPointerEvent Git(0, P, P - FVector2D(2, 2), TSet<FKey>(), EKeys::Invalid, 0, FModifierKeysState());
		S.ProcessMouseMoveEvent(Git);
		if (A.Num() > 2) { return; }
		const TSet<FKey> Basili = { EKeys::LeftMouseButton };
		S.ProcessMouseButtonDownEvent(nullptr, FPointerEvent(0, P, P, Basili, EKeys::LeftMouseButton, 0, FModifierKeysState()));
		S.ProcessMouseButtonUpEvent(FPointerEvent(0, P, P, TSet<FKey>(), EKeys::LeftMouseButton, 0, FModifierKeysState()));
	}));

/** Bu makinenin gordugu ekran + her oyuncunun fener/pil/can/telsiz durumu (tek satirlik kayitlar; hicbir sey degistirmez). */
static FAutoConsoleCommandWithWorld GCtDurum(TEXT("ct.durum"), TEXT("ct.durum: ekran ve oyuncu durumunu loga yazar."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* W)
	{
		if (!W) { return; }
		UE_LOG(LogTemp, Display, TEXT("CTEKRAN envanter={%s} duraklat=%d son=%d fare=%d harita=%d saklan=%d"), *UEnvanterEkrani::SatirDokumu(),
			UMahzenArayuz::DuraklatmaAcikMi() ? 1 : 0, UOyunSonu::Aktif() ? 1 : 0, CoopTest::YerelPC(W) && CoopTest::YerelPC(W)->bShowMouseCursor ? 1 : 0,
			W->GetSubsystem<UHaritaEkraniAltSistemi>() && W->GetSubsystem<UHaritaEkraniAltSistemi>()->Acik() ? 1 : 0,
			CoopTest::YerelPC(W) && UMahzenDestek::SaklanmisMi(CoopTest::YerelPC(W)->GetPawn()) ? 1 : 0);
		for (TActorIterator<APawn> It(W); It; ++It)
		{
			const UFenerPili* F = It->FindComponentByClass<UFenerPili>();
			if (!F) { continue; }
			const UCanBileseni* C = It->FindComponentByClass<UCanBileseni>();
			const URadyoBileseni* R = It->FindComponentByClass<URadyoBileseni>();
			UE_LOG(LogTemp, Display, TEXT("CTOYUNCU yerel=%d fener=%d pil=%.3f can=%.1f telsiz=%d basili=%d"), It->IsLocallyControlled() ? 1 : 0,
				F->FenerAcikMi() ? 1 : 0, F->KalanYuzde(), C ? C->Can : -1.f, R && R->bRadyoVar ? 1 : 0, R && R->bTelsizBasili ? 1 : 0);
		}
	}));

#endif // !UE_BUILD_SHIPPING
