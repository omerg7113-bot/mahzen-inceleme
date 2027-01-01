// Çok oyunculu PIE test sürücüsü (yalnız geliştirme: konsol komutları).
//
// Neden var: editörün Python'u Server RPC'leri YEREL çalıştırıyor (betik kapsamı), bu yüzden
// istemci eylemleri Python'dan test edilemiyor. Bu komutlar eylemi bir zamanlayıcıyla BİRKAÇ
// ONDA BİR SANİYE SONRA, betik kapsamının dışında yapar; böylece gerçek RPC yolu çalışır.
// Her komut hangi dünyada (sunucu / istemci) çalıştırıldıysa onun yerel oyuncusunu kullanır.
// Çıktı: LogTemp, "MZTEST[<ağ kipi>]" öneki.

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Blueprint/UserWidget.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EnvanterEkrani.h"
#include "EtkilesimSunucu.h"
#include "FenerPili.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "KizHedefSecici.h"
#include "MyCharacter.h"
#include "OyunDurumu.h"
#include "UObject/UnrealType.h"
#include "Engine/Engine.h"
#include "GameFramework/WorldSettings.h"

namespace MzTest
{
	static const TCHAR* AgKipi(const UWorld* W)
	{
		switch (W->GetNetMode())
		{
		case NM_Standalone:      return TEXT("tek");
		case NM_ListenServer:    return TEXT("SUNUCU");
		case NM_Client:          return TEXT("ISTEMCI");
		case NM_DedicatedServer: return TEXT("DEDICATED");
		default:                 return TEXT("?");
		}
	}

	static bool BoolOz(const UObject* O, const TCHAR* Ad)
	{
		if (const FBoolProperty* P = CastField<FBoolProperty>(O->GetClass()->FindPropertyByName(Ad)))
		{
			return P->GetPropertyValue_InContainer(O);
		}
		return false;
	}

	static FString StrOz(const UObject* O, const TCHAR* Ad)
	{
		if (const FStrProperty* P = CastField<FStrProperty>(O->GetClass()->FindPropertyByName(Ad)))
		{
			return P->GetPropertyValue_InContainer(O);
		}
		return FString();
	}

	static int32 IntOz(const UObject* O, const TCHAR* Ad)
	{
		if (const FIntProperty* P = CastField<FIntProperty>(O->GetClass()->FindPropertyByName(Ad)))
		{
			return P->GetPropertyValue_InContainer(O);
		}
		return -1;
	}

	static TArray<FString> DiziOku(const UObject* O, const TCHAR* Ad)
	{
		TArray<FString> Sonuc;
		const FArrayProperty* Dizi = CastField<FArrayProperty>(O->GetClass()->FindPropertyByName(Ad));
		const FStrProperty* Ic = Dizi ? CastField<FStrProperty>(Dizi->Inner) : nullptr;
		if (Dizi && Ic)
		{
			FScriptArrayHelper Y(Dizi, Dizi->ContainerPtrToValuePtr<void>(O));
			for (int32 i = 0; i < Y.Num(); ++i)
			{
				Sonuc.Add(Ic->GetPropertyValue(Y.GetRawPtr(i)));
			}
		}
		return Sonuc;
	}

	static void DiziEkleSil(UObject* O, const TCHAR* Ad, const FString& Deger, bool bEkle)
	{
		FArrayProperty* Dizi = CastField<FArrayProperty>(O->GetClass()->FindPropertyByName(Ad));
		FStrProperty* Ic = Dizi ? CastField<FStrProperty>(Dizi->Inner) : nullptr;
		if (!Dizi || !Ic)
		{
			return;
		}
		FScriptArrayHelper Y(Dizi, Dizi->ContainerPtrToValuePtr<void>(O));
		if (bEkle)
		{
			const int32 I = Y.AddValue();
			Ic->SetPropertyValue(Y.GetRawPtr(I), Deger);
			return;
		}
		for (int32 i = Y.Num() - 1; i >= 0; --i)
		{
			if (Ic->GetPropertyValue(Y.GetRawPtr(i)) == Deger)
			{
				Y.RemoveValues(i, 1);
				return;
			}
		}
	}

	static bool KapiMi(const AActor* A) { return A && A->GetClass()->GetName().StartsWith(TEXT("bp_kap")); }
	static bool EsyaMi(const AActor* A)
	{
		if (!A) { return false; }
		const FString Ad = A->GetClass()->GetName();
		return Ad.StartsWith(TEXT("bm_key")) || Ad.StartsWith(TEXT("neckale")) || Ad.StartsWith(TEXT("kasaanahtar"));
	}
	static bool KasaMi(const AActor* A) { return A && A->GetClass()->GetName().StartsWith(TEXT("Bp_Kasa")); }

	static FString Kisa(const AActor* A)
	{
		if (!A) { return TEXT("-"); }
		const FString Ad = A->GetName();
		int32 Yer = INDEX_NONE;
		return Ad.FindLastChar(TEXT('_'), Yer) ? Ad.Mid(Yer + 1) : Ad;
	}

	static APawn* OyuncuPawn(UWorld* W, int32 No)
	{
		int32 i = 0;
		for (FConstPlayerControllerIterator It = W->GetPlayerControllerIterator(); It; ++It, ++i)
		{
			if (i == No)
			{
				return It->Get() ? It->Get()->GetPawn() : nullptr;
			}
		}
		return nullptr;
	}

	static APawn* YerelPawn(UWorld* W)
	{
		for (FConstPlayerControllerIterator It = W->GetPlayerControllerIterator(); It; ++It)
		{
			if (It->Get() && It->Get()->IsLocalController())
			{
				return It->Get()->GetPawn();
			}
		}
		return nullptr;
	}

	template <typename F>
	static AActor* EnYakin(UWorld* W, const FVector& Nokta, F Filtre, float& OutMesafe)
	{
		AActor* En = nullptr;
		OutMesafe = TNumericLimits<float>::Max();
		for (TActorIterator<AActor> It(W); It; ++It)
		{
			if (Filtre(*It))
			{
				const float D = FVector::Dist(It->GetActorLocation(), Nokta);
				if (D < OutMesafe)
				{
					OutMesafe = D;
					En = *It;
				}
			}
		}
		return En;
	}

	static void Durum(UWorld* W)
	{
		const TCHAR* Ag = AgKipi(W);
		UE_LOG(LogTemp, Display, TEXT("MZTEST[%s] === DURUM t=%.1f"), Ag, W->GetTimeSeconds());

		int32 No = 0;
		for (FConstPlayerControllerIterator It = W->GetPlayerControllerIterator(); It; ++It, ++No)
		{
			const APlayerController* PC = It->Get();
			const APawn* P = PC ? PC->GetPawn() : nullptr;
			if (!P)
			{
				UE_LOG(LogTemp, Display, TEXT("MZTEST[%s] oyuncu%d: pawn YOK"), Ag, No);
				continue;
			}
			const UFenerPili* Pil = P->FindComponentByClass<UFenerPili>();
			const TArray<FString> Env = DiziOku(P, TEXT("anahtarcantası"));
			UE_LOG(LogTemp, Display,
				TEXT("MZTEST[%s] oyuncu%d %s yerel=%d gizli=%d konum=(%.0f,%.0f,%.0f) fener=%d pil=%.2f muhurSayisi=%d envanter[%d]=%s"),
				Ag, No, *P->GetName(), PC->IsLocalController() ? 1 : 0, P->IsHidden() ? 1 : 0,
				P->GetActorLocation().X, P->GetActorLocation().Y, P->GetActorLocation().Z,
				Pil && Pil->FenerAcikMi() ? 1 : 0, Pil ? Pil->KalanYuzde() : -1.f,
				IntOz(P, TEXT("ToplananMuhurSayisi")), Env.Num(), *FString::Join(Env, TEXT("|")));
		}

		// Bu dünyadaki TÜM oyuncu pawn'ları (uzaktakiler dahil): envanter başka makinede görünüyor mu?
		for (TActorIterator<APawn> It(W); It; ++It)
		{
			if (!It->GetClass()->GetName().StartsWith(TEXT("BP_FirstPerson")))
			{
				continue;
			}
			const TArray<FString> Env = DiziOku(*It, TEXT("anahtarcantası"));
			UE_LOG(LogTemp, Display, TEXT("MZTEST[%s] pawn %s rol=%d konum=(%.0f,%.0f,%.0f) gizli=%d envanter[%d]=%s"),
				Ag, *It->GetName(), static_cast<int32>(It->GetLocalRole()),
				It->GetActorLocation().X, It->GetActorLocation().Y, It->GetActorLocation().Z,
				It->IsHidden() ? 1 : 0, Env.Num(), *FString::Join(Env, TEXT("|")));
		}

		int32 Kapi = 0, Acik = 0, Muhurlu = 0, Kilitsiz = 0, Esya = 0;
		FString AcikListe;
		for (TActorIterator<AActor> It(W); It; ++It)
		{
			if (KapiMi(*It))
			{
				++Kapi;
				const bool bA = BoolOz(*It, TEXT("bAcik"));
				const bool bM = BoolOz(*It, TEXT("bMuhurlenmis"));
				Acik += bA; Muhurlu += bM; Kilitsiz += BoolOz(*It, TEXT("bKilidiAcildi"));
				if (bA || bM)
				{
					AcikListe += FString::Printf(TEXT(" k%s[%s%s]"), *Kisa(*It), bA ? TEXT("A") : TEXT(""), bM ? TEXT("M") : TEXT(""));
				}
			}
			else if (EsyaMi(*It))
			{
				++Esya;
			}
		}
		UE_LOG(LogTemp, Display, TEXT("MZTEST[%s] kapi=%d acik=%d muhurlu=%d kilitsiz=%d esya=%d |%s"),
			Ag, Kapi, Acik, Muhurlu, Kilitsiz, Esya, *AcikListe);

		for (TActorIterator<AMyCharacter> It(W); It; ++It)
		{
			UE_LOG(LogTemp, Display, TEXT("MZTEST[%s] kiz konum=(%.0f,%.0f,%.0f) gizli=%d mod=%s oyunBitti=%d"),
				Ag, It->GetActorLocation().X, It->GetActorLocation().Y, It->GetActorLocation().Z,
				It->IsHidden() ? 1 : 0, *StrOz(*It, TEXT("GuncelModAdi")), BoolOz(*It, TEXT("OyunBittiMi")) ? 1 : 0);
		}
	}

	/** yanina <oyuncuNo> <kapi|kilitli|esya|kasa|kiz> : sunucuda oyuncuyu hedefe ışınlar. */
	static void Yanina(UWorld* W, const TArray<FString>& A)
	{
		const TCHAR* Ag = AgKipi(W);
		const int32 No = A.Num() > 0 ? FCString::Atoi(*A[0]) : 0;
		const FString Hedef = A.Num() > 1 ? A[1] : TEXT("kapi");
		APawn* P = OyuncuPawn(W, No);
		if (!P || !P->HasAuthority())
		{
			UE_LOG(LogTemp, Display, TEXT("MZTEST[%s] yanina: oyuncu%d yok ya da bu dunya sunucu degil"), Ag, No);
			return;
		}

		AActor* Bulunan = nullptr;
		float Mesafe = 0.f;
		if (Hedef == TEXT("kilitli"))
		{
			Bulunan = EnYakin(W, P->GetActorLocation(), [](AActor* X)
			{
				return KapiMi(X) && !BoolOz(X, TEXT("bKilidiAcildi")) && !StrOz(X, TEXT("gerekenanahtar")).IsEmpty()
					&& !BoolOz(X, TEXT("bMuhurlenmis"));
			}, Mesafe);
		}
		else if (Hedef == TEXT("esya"))
		{
			Bulunan = EnYakin(W, P->GetActorLocation(), [](AActor* X) { return EsyaMi(X); }, Mesafe);
		}
		else if (Hedef == TEXT("kasa"))
		{
			Bulunan = EnYakin(W, P->GetActorLocation(), [](AActor* X) { return KasaMi(X); }, Mesafe);
		}
		else if (Hedef == TEXT("kiz"))
		{
			Bulunan = EnYakin(W, P->GetActorLocation(), [](AActor* X) { return Cast<AMyCharacter>(X) != nullptr; }, Mesafe);
		}
		else
		{
			Bulunan = EnYakin(W, P->GetActorLocation(), [](AActor* X) { return KapiMi(X); }, Mesafe);
		}

		if (!Bulunan)
		{
			UE_LOG(LogTemp, Display, TEXT("MZTEST[%s] yanina: %s bulunamadi"), Ag, *Hedef);
			return;
		}

		P->SetActorLocation(Bulunan->GetActorLocation() + FVector(120.f, 0.f, 90.f), false, nullptr, ETeleportType::TeleportPhysics);
		UE_LOG(LogTemp, Display, TEXT("MZTEST[%s] yanina: oyuncu%d -> %s %s (eski mesafe %.0f) gerekenanahtar='%s' kilitsiz=%d"),
			Ag, No, *Hedef, *Kisa(Bulunan), Mesafe, *StrOz(Bulunan, TEXT("gerekenanahtar")),
			BoolOz(Bulunan, TEXT("bKilidiAcildi")) ? 1 : 0);
	}

	/** envanter <oyuncuNo> <ekle|sil> <metin> : sunucuda envanteri değiştirir (test için anahtar verir). */
	static void Envanter(UWorld* W, const TArray<FString>& A)
	{
		const TCHAR* Ag = AgKipi(W);
		if (A.Num() < 3)
		{
			UE_LOG(LogTemp, Display, TEXT("MZTEST[%s] envanter <no> <ekle|sil> <metin>"), Ag);
			return;
		}
		APawn* P = OyuncuPawn(W, FCString::Atoi(*A[0]));
		if (!P || !P->HasAuthority())
		{
			UE_LOG(LogTemp, Display, TEXT("MZTEST[%s] envanter: pawn yok ya da sunucu degil"), Ag);
			return;
		}
		FString Metin = A[2];
		for (int32 i = 3; i < A.Num(); ++i) { Metin += TEXT(" ") + A[i]; }
		DiziEkleSil(P, TEXT("anahtarcantası"), Metin, A[1] == TEXT("ekle"));
		UE_LOG(LogTemp, Display, TEXT("MZTEST[%s] envanter oyuncu%s %s '%s' -> [%s]"), Ag, *A[0], *A[1], *Metin,
			*FString::Join(DiziOku(P, TEXT("anahtarcantası")), TEXT("|")));
	}

	/** yakala <oyuncuNo> : sunucuda kızı oyuncunun yanına, ona dönük koyar ve 1 sn sonra yakalatır. */
	static void Yakala(UWorld* W, const TArray<FString>& A)
	{
		const TCHAR* Ag = AgKipi(W);
		const int32 No = A.Num() > 0 ? FCString::Atoi(*A[0]) : 0;
		APawn* P = OyuncuPawn(W, No);
		AMyCharacter* Kiz = nullptr;
		for (TActorIterator<AMyCharacter> It(W); It && !Kiz; ++It) { Kiz = *It; }
		if (!P || !Kiz || !P->HasAuthority())
		{
			UE_LOG(LogTemp, Display, TEXT("MZTEST[%s] yakala: oyuncu%d/kiz yok ya da sunucu degil"), Ag, No);
			return;
		}

		const FVector Yon = FVector(1.f, 0.f, 0.f);
		Kiz->SetActorLocation(P->GetActorLocation() + Yon * 110.f, false, nullptr, ETeleportType::TeleportPhysics);
		Kiz->SetActorRotation((P->GetActorLocation() - Kiz->GetActorLocation()).Rotation());
		UE_LOG(LogTemp, Display, TEXT("MZTEST[%s] yakala: kiz oyuncu%d'in yanina kondu, 1 sn sonra JumpscareBaslat"), Ag, No);

		TWeakObjectPtr<AMyCharacter> Zayif = Kiz;
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Zayif, Ag, No](float)
		{
			if (AMyCharacter* K = Zayif.Get())
			{
				UE_LOG(LogTemp, Display, TEXT("MZTEST[%s] yakala: JumpscareBaslat cagriliyor (hedef oyuncu%d beklenir)"), Ag, No);
				K->JumpscareBaslat();
			}
			return false;
		}), 1.0f);
	}

	/** baslat : menüdeki CO-OP KUR akışının aynısı (kayıt temizle, oynanış kipi, listen, ServerTravel). */
	static void Baslat(UWorld* W)
	{
		UOyunDurumu::Temizle();
		UOyunDurumu::ModAyarla(EOyunModu::Oynanis);
		UOyunDurumu::AcilisSecenegiAyarla(TEXT("listen"));
		UE_LOG(LogTemp, Display, TEXT("MZTEST[%s] baslat: HaritayiAc(FirstPersonMap)"), AgKipi(W));
		UOyunDurumu::HaritayiAc(W, FName(TEXT("FirstPersonMap")));
	}

	/** yap <kapi|muhur|al|birak|kasa> : bu dünyanın YEREL oyuncusuyla, betik kapsamı dışında eylem yapar. */
	static void Yap(UWorld* W, const TArray<FString>& A)
	{
		const TCHAR* Ag = AgKipi(W);
		const FString Eylem = A.Num() > 0 ? A[0] : TEXT("kapi");
		TWeakObjectPtr<UWorld> Dunya = W;

		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Dunya, Eylem, Ag](float)
		{
			UWorld* Dn = Dunya.Get();
			APawn* P = Dn ? YerelPawn(Dn) : nullptr;
			UEtkilesimSunucu* Bil = P ? P->FindComponentByClass<UEtkilesimSunucu>() : nullptr;
			if (!Bil)
			{
				UE_LOG(LogTemp, Display, TEXT("MZTEST[%s] yap %s: yerel pawn/bilesen yok"), Ag, *Eylem);
				return false;
			}

			float Mesafe = 0.f;
			const FVector Konum = P->GetActorLocation();
			if (Eylem == TEXT("birak"))
			{
				UE_LOG(LogTemp, Display, TEXT("MZTEST[%s] yap birak (pawn %s)"), Ag, *P->GetName());
				Bil->AnahtarBirakSunucuda();
				return false;
			}

			AActor* Hedef = nullptr;
			if (Eylem == TEXT("al"))
			{
				Hedef = EnYakin(Dn, Konum, [](AActor* X) { return EsyaMi(X); }, Mesafe);
			}
			else if (Eylem == TEXT("kasa"))
			{
				Hedef = EnYakin(Dn, Konum, [](AActor* X) { return KasaMi(X); }, Mesafe);
			}
			else
			{
				Hedef = EnYakin(Dn, Konum, [](AActor* X) { return KapiMi(X); }, Mesafe);
			}

			if (!Hedef)
			{
				UE_LOG(LogTemp, Display, TEXT("MZTEST[%s] yap %s: hedef yok"), Ag, *Eylem);
				return false;
			}

			UE_LOG(LogTemp, Display, TEXT("MZTEST[%s] yap %s -> %s %s mesafe=%.0f (pawn %s)"),
				Ag, *Eylem, *Hedef->GetClass()->GetName(), *Kisa(Hedef), Mesafe, *P->GetName());

			if (Eylem == TEXT("al")) { Bil->EsyayiAl(Hedef); }
			else if (Eylem == TEXT("muhur")) { Bil->OdayiMuhurle(Hedef); }
			else if (Eylem == TEXT("kasa")) { Bil->KasayiAc(Hedef); }
			else { Bil->KapiyiKullan(Hedef); }
			return false;   // tek seferlik
		}), 0.5f);

		UE_LOG(LogTemp, Display, TEXT("MZTEST[%s] yap %s planlandi (0.5 sn sonra)"), Ag, *Eylem);
	}

	/** envekran : envanter ekranini acar, listeyi/tuslari/firlatmayi adim adim dener (sunucu/tek oyuncu). */
	static void EnvEkran(UWorld* W)
	{
		const TCHAR* Ag = AgKipi(W);
		APlayerController* PC = W->GetFirstPlayerController();
		APawn* P = PC ? PC->GetPawn() : nullptr;
		if (!P || !P->HasAuthority())
		{
			UE_LOG(LogTemp, Display, TEXT("MZTEST[%s] envekran: pawn yok ya da sunucu degil"), Ag);
			return;
		}
		const TCHAR* Esyalar[] = { TEXT("2. Kat depo anahtarı"), TEXT("1. Kat depo anahtarı"), TEXT("koridor anahtarı"),
			TEXT("1. Kat Depo Kasa Anahtarı"), TEXT("2. Kat Salon mührü"), TEXT("1. Kat Depo mührü") };
		for (const TCHAR* E : Esyalar)
		{
			DiziEkleSil(P, TEXT("anahtarcantası"), E, true);
		}

		UClass* Sinif = LoadClass<UUserWidget>(nullptr, TEXT("/Game/blueprint/WBP_MyInventory.WBP_MyInventory_C"));
		UUserWidget* Ekran = Sinif ? CreateWidget<UUserWidget>(PC, Sinif) : nullptr;
		UE_LOG(LogTemp, Display, TEXT("MZTEST[%s] envekran: sinif=%s ekran=%s cdoEnvanterEkrani=%d"), Ag,
			Sinif ? *Sinif->GetName() : TEXT("YOK"), Ekran ? *Ekran->GetName() : TEXT("YOK"),
			Ekran && Ekran->IsA<UEnvanterEkrani>() ? 1 : 0);
		if (!Ekran)
		{
			return;
		}
		Ekran->AddToViewport();

		struct FAdim { float Sure; TFunction<void()> Is; const TCHAR* Ad; };
		TSharedRef<TArray<FAdim>> Adimlar = MakeShared<TArray<FAdim>>();
		TWeakObjectPtr<APawn> Pw = P;
		auto Say = [Pw]() -> FString
		{
			int32 Neckale = 0, Anahtar = 0;
			if (const APawn* Pawn = Pw.Get())
			{
				for (TActorIterator<AActor> It(Pawn->GetWorld()); It; ++It)
				{
					const FString Ad = It->GetClass()->GetName();
					if (Ad.StartsWith(TEXT("neckale")) && It->GetOwner() == Pawn) { ++Neckale; }
					if (Ad.StartsWith(TEXT("bm_key")) && It->GetOwner() == Pawn) { ++Anahtar; }
				}
				return FString::Printf(TEXT("canta=[%s] atilanMuhur=%d atilanAnahtar=%d"),
					*FString::Join(DiziOku(Pawn, TEXT("anahtarcantası")), TEXT("|")), Neckale, Anahtar);
			}
			return TEXT("pawn yok");
		};
		auto Log = [Ag](const FString& Baslik) { UE_LOG(LogTemp, Display, TEXT("MZTEST[%s] envekran %s: %s"), Ag, *Baslik, *UEnvanterEkrani::SatirDokumu()); };

		Adimlar->Add({ 0.6f, [Log]() { Log(TEXT("acilis")); }, TEXT("") });
		Adimlar->Add({ 0.3f, [Log]() { UEnvanterEkrani::TusGirdi(EEnvanterTusu::Sag); for (int32 i = 0; i < 2; ++i) { UEnvanterEkrani::TusGirdi(EEnvanterTusu::Asagi); } Log(TEXT("canta, iki asagi (ilk anahtar secili)")); }, TEXT("") });
		Adimlar->Add({ 0.3f, [Log, Pw]() { UEnvanterEkrani::SecileniBirak(Pw.Get()); Log(TEXT("anahtar firlatildi")); }, TEXT("") });
		Adimlar->Add({ 1.0f, [Log, Say]() { Log(TEXT("anahtar sonrasi")); UE_LOG(LogTemp, Display, TEXT("MZTEST envekran %s"), *Say()); }, TEXT("") });
		Adimlar->Add({ 0.2f, [Log]() { UEnvanterEkrani::TusGirdi(EEnvanterTusu::Yukari); Log(TEXT("lanet satiri")); }, TEXT("") });
		Adimlar->Add({ 0.3f, [Log, Pw]() { UEnvanterEkrani::SecileniBirak(Pw.Get()); Log(TEXT("muhur firlatildi")); }, TEXT("") });
		Adimlar->Add({ 1.0f, [Log, Say]() { Log(TEXT("muhur sonrasi")); UE_LOG(LogTemp, Display, TEXT("MZTEST envekran %s"), *Say()); }, TEXT("") });

		// Ekran olmasa da (nullrhi) çalışan doğrudan fırlatma yolu: mühür neckale, anahtar bm_key olmalı.
		Adimlar->Add({ 0.3f, [Pw]()
		{
			if (APawn* Pawn = Pw.Get())
			{
				if (UEtkilesimSunucu* Es = Pawn->FindComponentByClass<UEtkilesimSunucu>())
				{
					Es->EsyaBirak(TEXT("2. Kat Salon mührü"), 0.15f);
					Es->EsyaBirak(TEXT("1. Kat depo anahtarı"), 0.15f);
				}
			}
		}, TEXT("") });
		Adimlar->Add({ 1.5f, [Say]() { UE_LOG(LogTemp, Display, TEXT("MZTEST envekran dogrudan atis sonrasi %s"), *Say()); }, TEXT("") });

		TSharedRef<int32> Sira = MakeShared<int32>(0);
		TSharedRef<float> Gecen = MakeShared<float>(0.f);
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Adimlar, Sira, Gecen, EkranZayif = TWeakObjectPtr<UUserWidget>(Ekran)](float Dt) -> bool
		{
			*Gecen += Dt;
			if (UUserWidget* Ek = EkranZayif.Get())
			{
				if (!Ek->IsInViewport())
				{
					Ek->AddToViewport();   // oyun açılışı ekranı kaldırmış olabilir
				}
			}
			while (*Sira < Adimlar->Num() && *Gecen >= (*Adimlar)[*Sira].Sure)
			{
				*Gecen -= (*Adimlar)[*Sira].Sure;
				(*Adimlar)[*Sira].Is();
				++(*Sira);
			}
			return *Sira < Adimlar->Num();
		}), 0.05f);
	}
}

/** cantest : 1. yakalanma -> aynı yerde yeniden doğuş (kontroller) -> 2. yakalanma -> tam ölüm. */
static void MzCanTest(UWorld* W)
{
	const TCHAR* Ag = MzTest::AgKipi(W);
	APawn* P0 = MzTest::OyuncuPawn(W, 0);
	if (!P0 || !P0->HasAuthority())
	{
		UE_LOG(LogTemp, Display, TEXT("MZTEST[%s] cantest: oyuncu yok ya da sunucu degil"), Ag);
		return;
	}
	const FVector Once = P0->GetActorLocation();
	TWeakObjectPtr<UWorld> Dunya = W;
	TWeakObjectPtr<APawn> Pw = P0;

	auto Rapor = [Dunya, Pw, Once, Ag](const TCHAR* Baslik)
	{
		UWorld* Dw = Dunya.Get();
		APawn* P = Pw.Get();
		if (!Dw || !P) { UE_LOG(LogTemp, Display, TEXT("MZTEST[%s] cantest %s: dunya/pawn yok"), Ag, Baslik); return; }
		AMyCharacter* Kiz = nullptr;
		for (TActorIterator<AMyCharacter> It(Dw); It && !Kiz; ++It) { Kiz = *It; }
		const ACharacter* Ch = Cast<ACharacter>(P);
		const UCameraComponent* Kam = P->FindComponentByClass<UCameraComponent>();
		const APlayerController* PC = Cast<APlayerController>(P->GetController());
		UE_LOG(LogTemp, Display,
			TEXT("MZTEST[%s] cantest %s: sapma=%.0fcm hareketModu=%d kameraKontrolcu=%d kameraZ=%.1f girdiKilitli=%d kizMesafe=%.0f kizGizli=%d yasayan=%d"),
			Ag, Baslik, FVector::Dist(P->GetActorLocation(), Once),
			Ch && Ch->GetCharacterMovement() ? (int32)Ch->GetCharacterMovement()->MovementMode : -1,
			Kam ? (Kam->bUsePawnControlRotation ? 1 : 0) : -1,
			Kam ? Kam->GetRelativeLocation().Z : 0.f,
			PC ? (PC->IsMoveInputIgnored() ? 1 : 0) : -1,
			Kiz ? FVector::Dist(Kiz->GetActorLocation(), P->GetActorLocation()) : -1.f,
			Kiz ? (Kiz->IsHidden() ? 1 : 0) : -1,
			UEtkilesimSunucu::YasayanOyuncular(Dw).Num());
	};

	Rapor(TEXT("baslangic"));
	MzTest::Yakala(W, { TEXT("0") });

	auto Zamanla = [](float Sn, TFunction<void()> Is)
	{
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Is](float) -> bool { Is(); return false; }), Sn);
	};
	Zamanla(22.f, [Rapor]() { Rapor(TEXT("1. olus sonrasi")); });
	Zamanla(24.f, [Dunya]() { if (UWorld* Dw = Dunya.Get()) { MzTest::Yakala(Dw, { TEXT("0") }); } });
	Zamanla(48.f, [Rapor]() { Rapor(TEXT("2. olus sonrasi")); });
}

/** olumtest : kızı Takipçi modunda 80 cm önüne koyar; BP'nin kendi ölüm kontrolü öldürüyor mu ölçer (JumpscareBaslat'ı elle çağırmaz). */
static void MzOlumTest(UWorld* W, bool bDogal = false)
{
	const TCHAR* Ag = MzTest::AgKipi(W);
	APawn* P = MzTest::OyuncuPawn(W, 0);
	AMyCharacter* Kiz = nullptr;
	for (TActorIterator<AMyCharacter> It(W); It && !Kiz; ++It) { Kiz = *It; }
	if (!P || !Kiz || !P->HasAuthority())
	{
		UE_LOG(LogTemp, Display, TEXT("MZTEST[%s] olumtest: oyuncu/kiz yok ya da sunucu degil"), Ag);
		return;
	}
	if (!bDogal)
	if (FStrProperty* Mod = CastField<FStrProperty>(Kiz->GetClass()->FindPropertyByName(TEXT("GuncelModAdi"))))
	{
		Mod->SetPropertyValue_InContainer(Kiz, FString(TEXT("Takipçi")));
	}
	const FVector Ileri = P->GetControlRotation().Vector().GetSafeNormal2D();
	if (!bDogal)
	{
		Kiz->SetActorLocation(P->GetActorLocation() + Ileri * 80.f, false, nullptr, ETeleportType::TeleportPhysics);
		Kiz->SetActorRotation((-Ileri).Rotation());
	}
	UE_LOG(LogTemp, Display, TEXT("MZTEST[%s] olumtest: kiz 80 cm onde, mod Takipci, bekleniyor"), Ag);

	TWeakObjectPtr<AMyCharacter> Zayif = Kiz;
	TWeakObjectPtr<APawn> Pw = P;
	TSharedRef<float> Gecen = MakeShared<float>(0.f);
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Zayif, Pw, Ag, Gecen, bDogal](float Dt)
	{
		AMyCharacter* K = Zayif.Get();
		APawn* Pp = Pw.Get();
		if (!K || !Pp) { return false; }
		if (bDogal && K->GetWorld()->GetNumPlayerControllers() < 2) { return true; }   // ikinci oyuncu bağlanana kadar bekle
		*Gecen += Dt;
		if (bDogal)
		{
			FString M; if (const FStrProperty* S = CastField<FStrProperty>(K->GetClass()->FindPropertyByName(TEXT("GuncelModAdi")))) { M = S->GetPropertyValue_InContainer(K); }
			if ((M == TEXT("Takipçi") || M == TEXT("Agresif")) && !K->IsHidden())
			{
				const FVector Il = Pp->GetControlRotation().Vector().GetSafeNormal2D();
				K->SetActorLocation(Pp->GetActorLocation() + Il * 80.f, false, nullptr, ETeleportType::TeleportPhysics);
			}
		}
		auto Bool = [K](const TCHAR* Ad) { const FBoolProperty* B = CastField<FBoolProperty>(K->GetClass()->FindPropertyByName(Ad)); return B ? (int32)B->GetPropertyValue_InContainer(K) : -1; };
		FString Mod; if (const FStrProperty* S = CastField<FStrProperty>(K->GetClass()->FindPropertyByName(TEXT("GuncelModAdi")))) { Mod = S->GetPropertyValue_InContainer(K); }
		double OM = -1; if (const FNumericProperty* N = CastField<FNumericProperty>(K->GetClass()->FindPropertyByName(TEXT("OlumMesafesiBP")))) { OM = N->GetFloatingPointPropertyValue(N->ContainerPtrToValuePtr<void>(K)); }
		const FVector Yon = (K->GetActorLocation() + FVector(0, 0, 60) - Pp->GetPawnViewLocation()).GetSafeNormal();
		UE_LOG(LogTemp, Display, TEXT("MZTEST[%s] olumtest t=%.1f mesafe=%.0f mod=%s olumMesafesi=%.0f oyunBitti=%d konide=%.2f yasayan=%d gizli=%d hedef=%s hedefMesafe=%.0f"),
			Ag, *Gecen, FVector::Dist(K->GetActorLocation(), Pp->GetActorLocation()), *Mod, OM, Bool(TEXT("OyunBittiMi")),
			FVector::DotProduct(Pp->GetViewRotation().Vector(), Yon), UEtkilesimSunucu::YasayanOyuncular(Pp).Num(), K->IsHidden() ? 1 : 0,
			K->FindComponentByClass<UKizHedefSecici>() && K->FindComponentByClass<UKizHedefSecici>()->HedefOyuncu() ? *K->FindComponentByClass<UKizHedefSecici>()->HedefOyuncu()->GetName() : TEXT("yok"),
			K->FindComponentByClass<UKizHedefSecici>() && K->FindComponentByClass<UKizHedefSecici>()->HedefOyuncu() ? FVector::Dist(K->GetActorLocation(), K->FindComponentByClass<UKizHedefSecici>()->HedefOyuncu()->GetActorLocation()) : -1.f);
		return *Gecen < (bDogal ? 150.f : 6.f);
	}), 1.0f);
}

static FAutoConsoleCommandWithWorld GMzOlumTest(
	TEXT("mahzen.test.olumtest"), TEXT("Kiz Takipci modunda onunde: BP kendi basina oldurur mu."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* W) { if (W) { MzOlumTest(W); } }));

static FAutoConsoleCommandWithWorld GMzOlumTest2(
	TEXT("mahzen.test.olumtest2"), TEXT("Dogal mod gecisini bekler; Takipci/Agresif iken kizi onune koyar."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* W) { if (W) { MzOlumTest(W, true); } }));

static FAutoConsoleCommandWithWorld GMzCanTest(
	TEXT("mahzen.test.cantest"), TEXT("Iki canli olum akisini dener: 1. yakalanma -> ayni yerde dogus -> 2. yakalanma -> tam olum."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* W) { if (W) { MzCanTest(W); } }));

static FAutoConsoleCommandWithWorld GMzDurum(
	TEXT("mahzen.test.durum"), TEXT("Bu dunyanin oyuncu/kapi/esya/kiz anlik goruntusunu loga yazar."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* W) { if (W) { MzTest::Durum(W); } }));

static FAutoConsoleCommandWithWorldAndArgs GMzYanina(
	TEXT("mahzen.test.yanina"), TEXT("<oyuncuNo> <kapi|kilitli|esya|kasa|kiz> : sunucuda oyuncuyu hedefe isinlar."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W) { if (W) { MzTest::Yanina(W, A); } }));

static FAutoConsoleCommandWithWorldAndArgs GMzEnvanter(
	TEXT("mahzen.test.envanter"), TEXT("<oyuncuNo> <ekle|sil> <metin> : sunucuda envanteri degistirir."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W) { if (W) { MzTest::Envanter(W, A); } }));

static FAutoConsoleCommandWithWorldAndArgs GMzYakala(
	TEXT("mahzen.test.yakala"), TEXT("<oyuncuNo> : kizi oyuncunun yanina koyup yakalatir (sunucu)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W) { if (W) { MzTest::Yakala(W, A); } }));

static FAutoConsoleCommandWithWorld GMzEnvEkran(
	TEXT("mahzen.test.envekran"), TEXT("Envanter ekranini acip liste/tus/firlatma akisini dener."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* W) { if (W) { MzTest::EnvEkran(W); } }));

static FAutoConsoleCommandWithWorld GMzBaslat(
	TEXT("mahzen.test.baslat"), TEXT("Menudeki CO-OP KUR akisini calistirir."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* W) { if (W) { MzTest::Baslat(W); } }));

static FAutoConsoleCommandWithWorldAndArgs GMzYap(
	TEXT("mahzen.test.yap"), TEXT("<kapi|muhur|al|birak|kasa> : yerel oyuncuyla eylem (betik kapsami disinda)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W) { if (W) { MzTest::Yap(W, A); } }));

// FPS ölçümü (paketli oyunda konsol açmadan): mahzen.test.fpsolc <bekleSn=60> <sureSn=30> <cik=0|1>
// Dünya değişse de çalışsın diye çekirdek ticker kullanır. Sonuç LogTemp "FPSOLC:" satırlarında.
static FAutoConsoleCommand GMzFpsOlc(
	TEXT("mahzen.test.fpsolc"), TEXT("<bekleSn> <sureSn> <cik>: beklemeden sonra sureSn boyunca kare surelerini olcup loga yazar."),
	FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A)
{
	const double Bekle = A.Num() > 0 ? FCString::Atod(*A[0]) : 60.0;
	const double Sure = A.Num() > 1 ? FCString::Atod(*A[1]) : 30.0;
	const bool bCik = A.Num() > 2 && FCString::Atoi(*A[2]) != 0;
	struct FDurum { double Basla = 0.0; double Onceki = 0.0; TArray<float> Kare; };
	TSharedPtr<FDurum> D = MakeShared<FDurum>();
	D->Basla = FPlatformTime::Seconds();
	UE_LOG(LogTemp, Display, TEXT("FPSOLC: baslatildi bekle=%.0f sure=%.0f"), Bekle, Sure);
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([D, Bekle, Sure, bCik](float) -> bool
	{
		const double Simdi = FPlatformTime::Seconds();
		const double Gecen = Simdi - D->Basla;
		if (Gecen < Bekle) { return true; }
		if (D->Onceki > 0.0)
		{
			D->Kare.Add(float((Simdi - D->Onceki) * 1000.0));
		}
		D->Onceki = Simdi;
		if (Gecen < Bekle + Sure) { return true; }

		TArray<float> K = D->Kare;
		K.Sort();
		const int32 N = K.Num();
		if (N < 5) { UE_LOG(LogTemp, Display, TEXT("FPSOLC: yetersiz ornek (%d)"), N); return false; }
		double Top = 0.0; int32 Yavas = 0, Yavas33 = 0;
		for (float F : K) { Top += F; if (F > 16.67f) { ++Yavas; } if (F > 33.4f) { ++Yavas33; } }
		const float Ort = float(Top / N);
		UE_LOG(LogTemp, Display, TEXT("FPSOLC: ornek=%d ortKare=%.2f ms ortFPS=%.1f p50=%.2f p95=%.2f p99=%.2f max=%.2f ms | >16.7ms: %%%.0f  >33ms: %%%.0f"),
			N, Ort, 1000.f / Ort, K[N / 2], K[int32(N * 0.95)], K[int32(N * 0.99)], K.Last(), 100.0 * Yavas / N, 100.0 * Yavas33 / N);
		float Dil = -1.f;
		if (GEngine)
		{
			for (const FWorldContext& C : GEngine->GetWorldContexts())
			{
				if (C.World() && C.World()->IsGameWorld()) { Dil = C.World()->GetWorldSettings()->GetEffectiveTimeDilation(); break; }
			}
		}
		UE_LOG(LogTemp, Display, TEXT("FPSOLC: zamanGenislemesi=%.3f (1 degilse oyun donuk, olcum gecersiz)"), Dil);
		UE_LOG(LogTemp, Display, TEXT("FPSOLC: BITTI"));
		if (bCik) { FPlatformMisc::RequestExit(false); }
		return false;
	}), 0.0f);
}));




