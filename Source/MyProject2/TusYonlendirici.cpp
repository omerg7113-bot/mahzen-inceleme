#include "TusYonlendirici.h"
#include "MahzenAyar.h"
#include "MahzenArayuz.h"
#include "OyunDurumu.h"
#include "EnvanterEkrani.h"
#include "Components/InputComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Controller.h"
#include "HAL/PlatformTime.h"
#include "EtkilesimIpucuHUD.h"
#include "MobilyaYoneticisi.h"
#include "AnahtarDagitici.h"
#include "EngineUtils.h"
#include "Asansor.h"
#include "KarakolDava.h"
#include "GorevSistemi.h"
#include "LanetSistemi.h"
#include "ElBileseni.h"
#include "GameFramework/PlayerController.h"
#include "UObject/UnrealType.h"

bool KasetEsyaTusla(APawn* P);   // KasetIzleyici.cpp: odada bulunan ipuclari
DEFINE_LOG_CATEGORY_STATIC(LogTusYonlendirici, Log, All);

UTusYonlendirici::UTusYonlendirici()
{
	// InputComponent possess olmadan var olmuyor; ilk tiklarda yakalanacak.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.25f;
}

void UTusYonlendirici::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bBagli)
	{
		YenidenBagla();
	}
	else
	{
		// Bağlama kurulduktan sonra tike gerek yok.
		PrimaryComponentTick.SetTickFunctionEnable(false);
	}
}

void UTusYonlendirici::YenidenBagla()
{
	APawn* Sahip = Cast<APawn>(GetOwner());
	if (!Sahip)
	{
		return;
	}

	UInputComponent* IC = Sahip->InputComponent;
	if (!IC)
	{
		return;   // henüz possess edilmemiş
	}

	// Önce bu bileşenin daha önce eklediği bağlamaları sök. Sahibin kendi
	// bağlamaları (Jump, PrimaryAction) BagliTuslar'da olmadığı için korunur.
	for (int32 i = IC->KeyBindings.Num() - 1; i >= 0; --i)
	{
		if (BagliTuslar.Contains(IC->KeyBindings[i].Chord.Key))
		{
			IC->KeyBindings.RemoveAt(i);
		}
	}
	BagliTuslar.Reset();

	int32 Sayi = 0;
	for (const FName Eylem : UMahzenAyar::TusEylemleri())
	{
		const FKey Tus = UMahzenAyar::TusOku(Eylem);
		if (!Tus.IsValid())
		{
			continue;
		}

		FInputKeyBinding Bagla(FInputChord(Tus, false, false, false, false), IE_Pressed);
		// Girdi TÜKETİLMEMELİ: oyuncu aynı harfi birden fazla eyleme atayabilsin
		// (örn. hepsini E yapmak isterse hepsi birden tetiklenir).
		Bagla.bConsumeInput = false;
		Bagla.KeyDelegate.GetDelegateForManualSet().BindLambda(
			[this, Eylem]()
			{
				EylemiCalistir(Eylem, true);
			});
		IC->KeyBindings.Add(Bagla);

		// Bırakma da bağlanıyor: anahtar bırakma gibi basılı tutma mekanikleri
		// `Eylem_<Ad>_Birak` custom event'ini kullanır. Olmayan eylemler için
		// sessizce atlanır.
		FInputKeyBinding Birak(FInputChord(Tus, false, false, false, false), IE_Released);
		Birak.bConsumeInput = false;
		Birak.KeyDelegate.GetDelegateForManualSet().BindLambda(
			[this, Eylem]()
			{
				EylemiCalistir(FName(*(Eylem.ToString() + TEXT("_Birak"))), false);
			});
		IC->KeyBindings.Add(Birak);

		BagliTuslar.AddUnique(Tus);
		++Sayi;
	}

	// --- DURAKLATMA: P ---------------------------------------------------
	// Sabit tuş (ayarlardan değiştirilen listede yok). S olamaz: geri yürüme
	// tuşuyla çakışıp menüyü kendiliğinden açıyordu. `bExecuteWhenPaused`
	// şart: oyun duraklatılmışken de çalışsın ki P ikinci kez basıldığında
	// menü kapanıp oyuna dönülebilsin.
	{
		FInputKeyBinding Duraklat(FInputChord(EKeys::P, false, false, false, false), IE_Pressed);
		// Tüketilir: aksi halde tuş editöre de geçip PIE'de "navigasyonu göster" (P) kısayolunu tetikliyordu.
		Duraklat.bConsumeInput = true;
		Duraklat.bExecuteWhenPaused = true;
		Duraklat.KeyDelegate.GetDelegateForManualSet().BindLambda(
			[this]()
			{
				UMahzenArayuz::DuraklatmaAcKapa(GetOwner());
			});
		IC->KeyBindings.Add(Duraklat);
		BagliTuslar.AddUnique(EKeys::P);
	}

	// --- ENVANTER GEZİNMESİ: sabit tuşlar (yalnız envanter açıkken bir şey yapar) ---
	{
		struct FSabitTus { FKey Tus; EEnvanterTusu Eylem; };
		const FSabitTus Sabitler[] = {
			{ EKeys::Left,      EEnvanterTusu::Sol },
			{ EKeys::Right,     EEnvanterTusu::Sag },
			{ EKeys::Up,        EEnvanterTusu::Yukari },
			{ EKeys::Down,      EEnvanterTusu::Asagi },
			{ EKeys::Tab,   EEnvanterTusu::KatDegis },
			{ EKeys::One,   EEnvanterTusu::Sayi1 }, { EKeys::NumPadOne,   EEnvanterTusu::Sayi1 },
			{ EKeys::Two,   EEnvanterTusu::Sayi2 }, { EKeys::NumPadTwo,   EEnvanterTusu::Sayi2 },
		};
		for (const FSabitTus& S : Sabitler)
		{
			FInputKeyBinding B(FInputChord(S.Tus, false, false, false, false), IE_Pressed);
			B.bConsumeInput = false;
			const EEnvanterTusu Eylem = S.Eylem;
			B.KeyDelegate.GetDelegateForManualSet().BindLambda([Eylem]()
			{
				UEnvanterEkrani::TusGirdi(Eylem);
			});
			IC->KeyBindings.Add(B);
			BagliTuslar.AddUnique(S.Tus);
		}
	}

	bBagli = Sayi > 0;
	UE_LOG(LogTusYonlendirici, Log, TEXT("Tus baglama: %d eylem, %d tus (+P duraklatma)"),
		Sayi, BagliTuslar.Num());
}

namespace
{
	// 17.11: Envanter / fener tuşu bir oyun eylemiyle (al, kapı, kasa, mühür, bırak) aynı tuştaysa ve o an nişan alınan etkileşilebilir
	// bir şey (kasa, anahtar, kapı, çekmece...) varsa oyun eylemi önceliklidir: envanter/fener tetiklenmez.
	bool OyunEylemiOncelikli(FName Eylem, APawn* Pawn)
	{
		const FKey Tus = UMahzenAyar::TusOku(Eylem);
		bool bOrtak = false;
		for (const TCHAR* Ad : { TEXT("Etkilesim"), TEXT("NotKapi"), TEXT("KasaAc"), TEXT("Muhurle"), TEXT("AnahtarBirak") })
		{
			if (UMahzenAyar::TusOku(FName(Ad)) == Tus)
			{
				bOrtak = true;
				break;
			}
		}
		return bOrtak && (AMobilyaYoneticisi::YerelEtkilesimHedefiVar(Pawn) || AGorevYoneticisi::YerelHedefVar(Pawn));
	}
}

void UTusYonlendirici::EylemiCalistir(FName Eylem, bool bZorunlu)
{
	AActor* Sahip = GetOwner();
	if (!Sahip)
	{
		return;
	}

	// Görev nesnelerinde basılı tutma: tuş bırakılınca ilerleme sıfırlanır (NotKapi_Birak / Etkilesim_Birak).
	if (Eylem == TEXT("NotKapi_Birak") || Eylem == TEXT("Etkilesim_Birak"))
	{
		AGorevYoneticisi::YerelBirak(Cast<APawn>(Sahip));
		return;
	}

	// Harita MENÜ kipinde açıldıysa oynanış tuşları (al/kapı/kasa/mühürle/
	// envanter/fener) çalışmasın — menünün arkasında oyun oynanmasın.
	if (UOyunDurumu::Mod() == EOyunModu::Menu)
	{
		return;
	}

	// Eller meşgul (şırınga, gaz, lanet yakma...): hareket bitene kadar yeni iş başlamaz. Fener ve yürüme serbest.
	if (UElBileseni::KullanmaSuruyor(Cast<APawn>(Sahip))
		&& (Eylem == TEXT("Muhurle") || Eylem == TEXT("NotKapi") || Eylem == TEXT("Etkilesim") || Eylem == TEXT("KasaAc") || Eylem == TEXT("AnahtarBirak") || Eylem == TEXT("Envanter")))
	{
		return;
	}

	// Envanter açıkken E (Muhurle) ve F (NotKapi) "kullan" olur (seçili pil / gaz / panzehir); arkadaki oyun eylemi (askılık, kapı, not) çalışmaz.
	if ((Eylem == TEXT("Muhurle") || Eylem == TEXT("NotKapi")) && UEnvanterEkrani::Aktif())
	{
		UEnvanterEkrani::TusGirdi(EEnvanterTusu::Kullan);
		return;
	}

	// E (Muhurle): kapı askılığına buhurdan as / yak / söndür. Askılık hedefteyse eski doğrudan-mühürleme Blueprint yolu çalışmaz.
	if (Eylem == TEXT("Muhurle") && LanetAskilikEtkilesim(Cast<APawn>(Sahip)))
	{
		return;
	}

	// Envanter açıkken G, Blueprint'in "ilk eşyayı at" olayı yerine seçili eşyayı fırlatır.
	if (Eylem == TEXT("AnahtarBirak"))
	{
		bGYutuldu = UEnvanterEkrani::SecileniBirak(Cast<APawn>(Sahip));
		if (bGYutuldu)
		{
			return;
		}
	}
	else if (Eylem == TEXT("AnahtarBirak_Birak") && bGYutuldu)
	{
		bGYutuldu = false;
		return;
	}

	// Envanter aç/kapa. Eskiden envanterin kendi Blueprint'i her karede "E yeni basıldı mı" diye bakıp kendini
	// kapatıyordu: açan basış aynı anda kapatıyor, tuş yeniden atanınca da hiç çalışmıyordu. Artık karar burada.
	if (Eylem == TEXT("Envanter_Birak"))
	{
		bEnvanterBasili = false;
		return;
	}
	if (Eylem == TEXT("Envanter"))
	{
		const double Simdi = FPlatformTime::Seconds();
		if (bEnvanterBasili || Simdi - SonEnvanterZamani < 0.25)
		{
			return;   // tuş basılı / çok hızlı tekrar: yok say
		}
		bEnvanterBasili = true;
		SonEnvanterZamani = Simdi;

		if (UEnvanterEkrani::Kapat())
		{
			return;   // açıktı, kapatıldı
		}

		if (OyunEylemiOncelikli(Eylem, Cast<APawn>(Sahip)))
		{
			return;   // aynı tuşta bir oyun eylemi var ve bir şeye bakılıyor: envanter açılmaz
		}
		// kapalıydı: Blueprint açar; kapalı durumu garantiye al ki açma dalına girsin
		if (const APawn* P = Cast<APawn>(Sahip))
		{
			if (AController* C = P->GetController())
			{
				if (const FBoolProperty* Acik = FindFProperty<FBoolProperty>(C->GetClass(), TEXT("EnvanterAcikMi")))
				{
					Acik->SetPropertyValue_InContainer(C, false);
				}
			}
		}
	}

	if (Eylem == TEXT("Fener") && OyunEylemiOncelikli(Eylem, Cast<APawn>(Sahip)))
	{
		return;
	}

	// Oda görevi nesneleri (kol, kadran, yuva, düğme, eşya...) önce: hem F (NotKapi) hem Q (Etkilesim, "Al / Kullan") ile çalışır.
	if (Eylem == TEXT("NotKapi") || Eylem == TEXT("Etkilesim"))
	{
		if (AGorevYoneticisi::YerelTusla(Cast<APawn>(Sahip)))
		{
			return;
		}
	}

	// Çekmece / dolap kapağı / sandık kapağı: nişan alınan bir parça varsa onu aç-kapa, kapı olayı çalışmasın.
	// Asansör kolları (kabin içi / çağırma): nişanda kol varsa kullanılır.
	if (Eylem == TEXT("NotKapi") || Eylem == TEXT("Etkilesim"))
	{
		if (KasetEsyaTusla(Cast<APawn>(Sahip)) || AKarakolDava::YerelTusla(Cast<APawn>(Sahip)) || AAsansor::YerelTusla(Cast<APawn>(Sahip)))
		{
			return;
		}
	}

	if (Eylem == TEXT("NotKapi"))
	{
		if (AMobilyaYoneticisi::YerelTusla(Cast<APawn>(Sahip)))
		{
			return;
		}
	}

	// El animasyonu: kapı / kasa / anahtar / mühür gibi eski Blueprint hedeflerine de gerçek el uzanır (kapıya itme, eşyaya alma).
	if (Eylem == TEXT("NotKapi") || Eylem == TEXT("Etkilesim") || Eylem == TEXT("KasaAc") || Eylem == TEXT("Muhurle"))
	{
		APawn* ElPawn = Cast<APawn>(Sahip);
		APlayerController* ElPC = ElPawn ? Cast<APlayerController>(ElPawn->GetController()) : nullptr;
		if (AActor* Hedef = ElPC ? EtkilesimIpucuYardim::LazerAktoru(ElPC, ElPawn, 250.f) : nullptr)
		{
			const bool bKapi = Hedef->GetClass()->GetName().ToLower().StartsWith(TEXT("bp_kap"));
			UElBileseni::ElUzatAktor(ElPawn, Hedef, bKapi ? EElPozu::Itme : EElPozu::Al, bKapi ? 0.8f : 0.5f);
		}
	}

	// 03.12: AÇIK çekmece/dolap içindeki anahtar. Blueprint'in kendi hedef seçimi (küre izi + yakınlık) kabın gövdesine takılıp anahtarı
	// hiç seçmiyor; Eylem_Etkilesim ise bileşenin Hedef'ini alır. Burada anahtarı kendimiz bulup Hedef'e yazıyoruz.
	if (Eylem == TEXT("NotKapi") || Eylem == TEXT("Etkilesim"))
	{
		APawn* AP = Cast<APawn>(Sahip);
		APlayerController* APC = AP ? Cast<APlayerController>(AP->GetController()) : nullptr;
		UWorld* AW = AP ? AP->GetWorld() : nullptr;
		if (APC && AW)
		{
			AActor* EnIyi = EtkilesimIpucuYardim::KapAnahtariBul(APC, AP, 250.f);
			if (EnIyi)
			{
				for (UActorComponent* C : AP->GetComponents())
				{
					if (C && C->GetClass()->GetName().Contains(TEXT("EtkilesimVurgu")))
					{
						if (const FObjectProperty* HP = FindFProperty<FObjectProperty>(C->GetClass(), TEXT("Hedef")))
						{
							if (HP->GetObjectPropertyValue_InContainer(C) != EnIyi)
							{
								HP->SetObjectPropertyValue_InContainer(C, EnIyi);
							}
						}
						break;
					}
				}
			}
		}
	}

	// LAZER (17.11): tüm etkileşimler kamera ortasından atılan ince ışının değdiği eşyayla olur. Blueprint'in kendi (koni/yakınlık)
	// seçtiği hedef lazerin değdiği eşya değilse etkileşim çalışmaz.
	if (Eylem == TEXT("NotKapi") || Eylem == TEXT("Etkilesim"))
	{
		if (EtkilesimIpucuYardim::BPHedefiLazerleUyusmuyor(Cast<APawn>(Sahip), 250.f))
		{
			return;
		}
	}

	// Karakter Blueprint'indeki custom event: Eylem_Etkilesim, Eylem_Fener ...
	const FName FnAd(*FString::Printf(TEXT("Eylem_%s"), *Eylem.ToString()));
	if (UFunction* Fn = Sahip->FindFunction(FnAd))
	{
		Sahip->ProcessEvent(Fn, nullptr);
	}
	else if (bZorunlu)
	{
		UE_LOG(LogTusYonlendirici, Warning,
			TEXT("%s custom event'i karakter Blueprint'inde yok, eylem calismadi."),
			*FnAd.ToString());
	}
}


// Test: mahzen.tus <Eylem>  (ör. mahzen.tus NotKapi) yerel oyuncunun tuş yönlendiricisini tetikler.
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
static FAutoConsoleCommandWithWorldAndArgs GKomutTus(TEXT("mahzen.tus"),
	TEXT("mahzen.tus <Eylem>: tusa basilmis gibi calistirir (Etkilesim, NotKapi, KasaAc, Muhurle, Fener, Envanter)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
	{
		APawn* P = (W && W->IsGameWorld() && A.Num() > 0) ? UGameplayStatics::GetPlayerPawn(W, 0) : nullptr;
		if (UTusYonlendirici* T = P ? P->FindComponentByClass<UTusYonlendirici>() : nullptr)
		{
			T->EylemiTetikle(FName(*A[0]));
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("mahzen.tus: pawn ya da TusYonlendirici yok"));
		}
	}));
