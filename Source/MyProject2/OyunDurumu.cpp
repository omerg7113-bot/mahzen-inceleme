#include "OyunDurumu.h"

#include "EngineUtils.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "MyCharacter.h"
#include "UObject/UnrealType.h"

namespace
{
	const TCHAR* GYuva = TEXT("OyunDurumu");

	/** Harita açılışında kayıt uygulanacak mı (seviye değişimini aşması gerekiyor). */
	bool GUygulaBekliyor = false;

	/** Harita hangi kipte açılacak. İlk açılış = menü. */
	EOyunModu GMod = EOyunModu::Menu;

	/** Sarf eşyaları kayıttan konan dünya. */
	TWeakObjectPtr<const UWorld> GSarfKayitDunyasi;

	bool OyunKapiMi(const AActor* A)
	{
		// Sınıf adı "bp_kapı_C"; Türkçe harfi aramamak için önekle bak.
		return A && A->GetClass()->GetName().StartsWith(TEXT("bp_kap"));
	}

	bool KasaMi(const AActor* A)
	{
		return A && A->GetClass()->GetName().StartsWith(TEXT("Bp_Kasa"));
	}

	bool OyunEsyaMi(const AActor* A)
	{
		if (!A)
		{
			return false;
		}
		const FString Ad = A->GetClass()->GetName();
		return Ad.StartsWith(TEXT("bm_key")) || Ad.StartsWith(TEXT("neckale"))
			|| Ad.StartsWith(TEXT("kasaanahtar"));
	}

	bool BoolOku(const UObject* O, const TCHAR* Ad, bool bVars = false)
	{
		if (!O)
		{
			return bVars;
		}
		if (const FBoolProperty* P = FindFProperty<FBoolProperty>(O->GetClass(), Ad))
		{
			return P->GetPropertyValue_InContainer(O);
		}
		return bVars;
	}

	void BoolYaz(UObject* O, const TCHAR* Ad, bool bDeger)
	{
		if (!O)
		{
			return;
		}
		if (const FBoolProperty* P = FindFProperty<FBoolProperty>(O->GetClass(), Ad))
		{
			P->SetPropertyValue_InContainer(O, bDeger);
		}
	}

	FString StrOku(const UObject* O, const TCHAR* Ad)
	{
		if (!O)
		{
			return FString();
		}
		if (const FStrProperty* P = FindFProperty<FStrProperty>(O->GetClass(), Ad))
		{
			return P->GetPropertyValue_InContainer(O);
		}
		return FString();
	}

	void StrYaz(UObject* O, const TCHAR* Ad, const FString& Deger)
	{
		if (!O)
		{
			return;
		}
		if (const FStrProperty* P = FindFProperty<FStrProperty>(O->GetClass(), Ad))
		{
			P->SetPropertyValue_InContainer(O, Deger);
		}
	}

	int32 IntOku(const UObject* O, const TCHAR* Ad, int32 Vars = 0)
	{
		if (!O)
		{
			return Vars;
		}
		if (const FIntProperty* P = FindFProperty<FIntProperty>(O->GetClass(), Ad))
		{
			return P->GetPropertyValue_InContainer(O);
		}
		return Vars;
	}

	void IntYaz(UObject* O, const TCHAR* Ad, int32 Deger)
	{
		if (!O)
		{
			return;
		}
		if (const FIntProperty* P = FindFProperty<FIntProperty>(O->GetClass(), Ad))
		{
			P->SetPropertyValue_InContainer(O, Deger);
		}
	}

	/** Oyuncunun `anahtarcantası` dizisini okur/yazar (yansıma ile). */
	TArray<FString> CantaOku(UObject* O)
	{
		TArray<FString> Sonuc;
		if (!O)
		{
			return Sonuc;
		}
		if (const FArrayProperty* Dizi = FindFProperty<FArrayProperty>(O->GetClass(), TEXT("anahtarcantası")))
		{
			if (const FStrProperty* Eleman = CastField<FStrProperty>(Dizi->Inner))
			{
				FScriptArrayHelper Yardim(Dizi, Dizi->ContainerPtrToValuePtr<void>(O));
				for (int32 i = 0; i < Yardim.Num(); ++i)
				{
					Sonuc.Add(Eleman->GetPropertyValue(Yardim.GetRawPtr(i)));
				}
			}
		}
		return Sonuc;
	}

	void CantaYaz(UObject* O, const TArray<FString>& Degerler)
	{
		if (!O)
		{
			return;
		}
		if (const FArrayProperty* Dizi = FindFProperty<FArrayProperty>(O->GetClass(), TEXT("anahtarcantası")))
		{
			if (const FStrProperty* Eleman = CastField<FStrProperty>(Dizi->Inner))
			{
				FScriptArrayHelper Yardim(Dizi, Dizi->ContainerPtrToValuePtr<void>(O));
				Yardim.Resize(Degerler.Num());
				for (int32 i = 0; i < Degerler.Num(); ++i)
				{
					Eleman->SetPropertyValue(Yardim.GetRawPtr(i), Degerler[i]);
				}
			}
		}
	}

	void NavTazele(AActor* Kapi)
	{
		if (!Kapi)
		{
			return;
		}
		if (UFunction* Fn = Kapi->FindFunction(TEXT("NavDurumGuncelle")))
		{
			Kapi->ProcessEvent(Fn, nullptr);
		}
	}
}

TArray<FString> LanetAskidaBekleyenler(UWorld* W);   // LanetSistemi.cpp

bool UOyunDurumu::SarfKayittanMi(const UWorld* Dunya)
{
	return Dunya && GSarfKayitDunyasi.Get() == Dunya;
}

bool UOyunDurumu::VarMi()
{
	return UGameplayStatics::DoesSaveGameExist(GYuva, 0);
}

bool UOyunDurumu::KayitCoopMu()
{
	const UOyunDurumKayit* K = Cast<UOyunDurumKayit>(UGameplayStatics::LoadGameFromSlot(GYuva, 0));
	return K && K->bCoop;
}

void UOyunDurumu::Temizle()
{
	if (UGameplayStatics::DoesSaveGameExist(GYuva, 0))
	{
		UGameplayStatics::DeleteGameInSlot(GYuva, 0);
	}
	GUygulaBekliyor = false;
	UE_LOG(LogTemp, Log, TEXT("OyunDurumu: kayit silindi (yeni oyun)"));
}

bool UOyunDurumu::BeklemedeMi()
{
	return GUygulaBekliyor;
}

static FString GAcilisSecenegi;

void UOyunDurumu::Sifirla()
{
	GMod = EOyunModu::Menu;
	GAcilisSecenegi.Empty();
	GUygulaBekliyor = false;
	UE_LOG(LogTemp, Log, TEXT("OyunDurumu: yeni oturum, kip -> MENU (statikler sifirlandi)"));
}

void UOyunDurumu::HaritayiAc(const UObject* DunyaBaglami, FName Harita)
{
	UWorld* W = GEngine ? GEngine->GetWorldFromContextObject(DunyaBaglami, EGetWorldErrorMode::ReturnNull) : nullptr;
	if (!W)
	{
		return;
	}

	const bool bSunucu = W->GetNetMode() == NM_ListenServer || W->GetNetMode() == NM_DedicatedServer;
	if (bSunucu && W->GetNumPlayerControllers() > 1)
	{
		// Bağlı istemciler var (PIE penceresi ya da bağlanmış oyuncu): onlar da taşınsın.
		FString Yol = Harita.ToString();
		if (!Yol.Contains(TEXT("/")))
		{
			Yol = FString(TEXT("/Game/FirstPerson/Maps/")) + Yol;
		}
		if (!GAcilisSecenegi.IsEmpty())
		{
			Yol += TEXT("?") + GAcilisSecenegi;
		}
		UE_LOG(LogTemp, Log, TEXT("OyunDurumu: ServerTravel %s"), *Yol);
		W->ServerTravel(Yol);
		return;
	}

	UGameplayStatics::OpenLevel(W, Harita, true, GAcilisSecenegi);
}

void UOyunDurumuOturum::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	UOyunDurumu::Sifirla();
}

void UOyunDurumu::AcilisSecenegiAyarla(const FString& Secenek)
{
	GAcilisSecenegi = Secenek;
}

FString UOyunDurumu::AcilisSecenegiAl()
{
	return GAcilisSecenegi;
}

void UOyunDurumu::ModAyarla(EOyunModu Yeni)
{
	GMod = Yeni;
	UE_LOG(LogTemp, Log, TEXT("OyunDurumu: kip -> %s"),
		Yeni == EOyunModu::Menu ? TEXT("MENU") : TEXT("OYNANIS"));
}

EOyunModu UOyunDurumu::Mod()
{
	return GMod;
}

bool UOyunDurumu::OynanisKipindeMi()
{
	return GMod == EOyunModu::Oynanis;
}

bool UOyunDurumu::Kaydet(const UObject* DunyaBaglami)
{
	UWorld* W = GEngine ? GEngine->GetWorldFromContextObject(DunyaBaglami, EGetWorldErrorMode::ReturnNull) : nullptr;
	if (!W)
	{
		return false;
	}

	// 29.12: gezinti haritaları (Karakol, Mezbaha, YatiliOkul, Otel) evdeki kaydın üstüne yazmasın.
	const FString GezintiAdi = UWorld::RemovePIEPrefix(W->GetName());
	if (GezintiAdi == TEXT("Karakol") || GezintiAdi == TEXT("Mezbaha") || GezintiAdi == TEXT("YatiliOkul") || GezintiAdi == TEXT("Otel"))
	{
		return false;
	}

	UOyunDurumKayit* K = Cast<UOyunDurumKayit>(
		UGameplayStatics::CreateSaveGameObject(UOyunDurumKayit::StaticClass()));
	if (!K)
	{
		return false;
	}

	// PIE'de dünya adı "UEDPIE_0_FirstPersonMap" olabiliyor; öneki atıyoruz.
	FString Harita = W->GetName();
	int32 Yer = INDEX_NONE;
	if (Harita.StartsWith(TEXT("UEDPIE")) && Harita.FindChar(TEXT('_'), Yer))
	{
		Harita = Harita.RightChop(Yer + 1);
		if (Harita.FindChar(TEXT('_'), Yer))
		{
			Harita = Harita.RightChop(Yer + 1);
		}
	}
	K->Harita = Harita;
	K->Zaman = FDateTime::Now();

	// --- oyuncu
	if (APawn* P = UGameplayStatics::GetPlayerPawn(W, 0))
	{
		K->OyuncuKonum = P->GetActorLocation();
		if (APlayerController* PC = Cast<APlayerController>(P->GetController()))
		{
			K->OyuncuBakis = PC->GetControlRotation();
		}
		K->Canta = CantaOku(P);
	}

	// Co-op: öbür oyuncuların anahtarları da kaydedilsin (geri dönüşte hepsi host'un çantasında olur;
	// aksi halde onlar çıkınca anahtarlar yok olur ve oyun bitirilemez hale gelir).
	K->bCoop = W->GetNetMode() == NM_ListenServer;
	if (K->bCoop)
	{
		for (FConstPlayerControllerIterator It = W->GetPlayerControllerIterator(); It; ++It)
		{
			const APlayerController* PC = It->Get();
			APawn* Diger = PC ? PC->GetPawn() : nullptr;
			if (!Diger || Diger == UGameplayStatics::GetPlayerPawn(W, 0))
			{
				continue;
			}
			for (const FString& Anahtar : CantaOku(Diger))
			{
				K->Canta.Add(Anahtar);   // aynı adlı sarflar (iki pil gibi) teke inmesin
			}
		}
	}

	// Askıya asılmış ama yakılmamış lanetler hiçbir çantada değildir: kaybolmasınlar.
	for (const FString& Lanet : LanetAskidaBekleyenler(W))
	{
		K->Canta.AddUnique(Lanet);
	}

	// --- kız
	for (TActorIterator<AMyCharacter> It(W); It; ++It)
	{
		K->KizKonum = It->GetActorLocation();
		K->KizMod = StrOku(*It, TEXT("GuncelModAdi"));
		K->KizKalanSure = IntOku(*It, TEXT("kalansure"));
		K->Zorluk = IntOku(*It, TEXT("UygulananZorluk"), -1);
		break;
	}

	// --- dünya
	for (TActorIterator<AActor> It(W); It; ++It)
	{
		AActor* A = *It;
		if (OyunKapiMi(A))
		{
			FKayitliKapi Kayit;
			Kayit.Ad = A->GetName();
			Kayit.bKilidiAcildi = BoolOku(A, TEXT("bKilidiAcildi"));
			Kayit.bMuhurlenmis = BoolOku(A, TEXT("bMuhurlenmis"));
			Kayit.bAcik = BoolOku(A, TEXT("bAcik"));
			K->Kapilar.Add(Kayit);
		}
		else if (KasaMi(A))
		{
			FKayitliKasa Kayit;
			Kayit.Ad = A->GetName();
			Kayit.bAcildiMi = BoolOku(A, TEXT("bAcildiMi"));
			K->Kasalar.Add(Kayit);
		}
		else if (OyunEsyaMi(A))
		{
			FKayitliEsya Kayit;
			Kayit.Ad = A->GetName();
			Kayit.Isim = StrOku(A, TEXT("anahtarısmı"));
			Kayit.Konum = A->GetActorLocation();
			Kayit.bVar = true;
			Kayit.Sinif = A->GetClass()->GetPathName();
			K->Esyalar.Add(Kayit);
		}
	}

	if (UGameInstance* GI = W->GetGameInstance())
	{
		K->MuhurlenmisOdaSayisi = IntOku(GI, TEXT("MuhurlenmisOdaSayisi"));
	}

	const bool bTamam = UGameplayStatics::SaveGameToSlot(K, GYuva, 0);
	UE_LOG(LogTemp, Log,
		TEXT("OyunDurumu: kaydedildi=%d harita=%s kapi=%d kasa=%d esya=%d canta=%d muhur=%d"),
		bTamam ? 1 : 0, *K->Harita, K->Kapilar.Num(), K->Kasalar.Num(),
		K->Esyalar.Num(), K->Canta.Num(), K->MuhurlenmisOdaSayisi);
	return bTamam;
}

void UOyunDurumu::DevamEt(const UObject* DunyaBaglami)
{
	UWorld* W = GEngine ? GEngine->GetWorldFromContextObject(DunyaBaglami, EGetWorldErrorMode::ReturnNull) : nullptr;
	if (!W)
	{
		return;
	}

	UOyunDurumKayit* K = Cast<UOyunDurumKayit>(UGameplayStatics::LoadGameFromSlot(GYuva, 0));
	if (!K)
	{
		UE_LOG(LogTemp, Warning, TEXT("OyunDurumu: kayit yok, devam edilemiyor"));
		return;
	}

	GUygulaBekliyor = true;
	GMod = EOyunModu::Oynanis;   // kayıttan devam = oynanış kipi
	const FName Harita(*(K->Harita.IsEmpty() ? FString(TEXT("FirstPersonMap")) : K->Harita));
	UGameplayStatics::SetGamePaused(W, false);
	// Co-op kaydında çağıran önce AcilisSecenegiAyarla("listen") demiş olur: oda host olarak yeniden kurulur.
	UGameplayStatics::OpenLevel(W, Harita, true, GAcilisSecenegi);
}

void UOyunDurumu::Uygula(UWorld* W)
{
	GUygulaBekliyor = false;
	if (!W)
	{
		return;
	}

	UOyunDurumKayit* K = Cast<UOyunDurumKayit>(UGameplayStatics::LoadGameFromSlot(GYuva, 0));
	if (!K)
	{
		return;
	}

	// --- kapılar
	TMap<FString, const FKayitliKapi*> KapiHarita;
	for (const FKayitliKapi& Kp : K->Kapilar)
	{
		KapiHarita.Add(Kp.Ad, &Kp);
	}
	TMap<FString, const FKayitliKasa*> KasaHarita;
	for (const FKayitliKasa& Ks : K->Kasalar)
	{
		KasaHarita.Add(Ks.Ad, &Ks);
	}
	TMap<FString, const FKayitliEsya*> EsyaHarita;
	for (const FKayitliEsya& Es : K->Esyalar)
	{
		EsyaHarita.Add(Es.Ad, &Es);
	}

	int32 KapiSayi = 0, KasaSayi = 0, EsyaSayi = 0, SilinenEsya = 0;
	TArray<AActor*> Silinecek;
	TSet<FString> Bulunanlar;

	for (TActorIterator<AActor> It(W); It; ++It)
	{
		AActor* A = *It;
		const FString Ad = A->GetName();

		if (OyunKapiMi(A))
		{
			if (const FKayitliKapi** Bulunan = KapiHarita.Find(Ad))
			{
				const FKayitliKapi* Kp = *Bulunan;
				BoolYaz(A, TEXT("bKilidiAcildi"), Kp->bKilidiAcildi);
				BoolYaz(A, TEXT("bMuhurlenmis"), Kp->bMuhurlenmis);
				BoolYaz(A, TEXT("bAcik"), Kp->bAcik);
				NavTazele(A);   // navmesh kapının yeni haline uysun
				++KapiSayi;
			}
		}
		else if (KasaMi(A))
		{
			if (const FKayitliKasa** Bulunan = KasaHarita.Find(Ad))
			{
				BoolYaz(A, TEXT("bAcildiMi"), (*Bulunan)->bAcildiMi);
				++KasaSayi;
			}
		}
		else if (OyunEsyaMi(A))
		{
			if (const FKayitliEsya** Bulunan = EsyaHarita.Find(Ad))
			{
				const FKayitliEsya* Es = *Bulunan;
				// Anahtar dağıtımı yeniden rastgele yaptı; kaydı geri yaz.
				StrYaz(A, TEXT("anahtarısmı"), Es->Isim);
				A->SetActorLocation(Es->Konum, false, nullptr, ETeleportType::TeleportPhysics);
				++EsyaSayi;
				Bulunanlar.Add(Ad);
			}
			else
			{
				// Kayıtta yok = oyuncu toplamıştı.
				Silinecek.Add(A);
			}
		}
	}

	for (AActor* A : Silinecek)
	{
		A->Destroy();
		++SilinenEsya;
	}

	// --- oyunda doğmuş eşyalar (bırakılan anahtarlar, ölenin eşyaları, sarf): haritada karşılığı yok, yeniden doğur
	int32 Dogan = 0;
	for (const FKayitliEsya& Es : K->Esyalar)
	{
		if (Es.Sinif.IsEmpty())
		{
			continue;   // eski kayıt
		}
		GSarfKayitDunyasi = W;
		if (Bulunanlar.Contains(Es.Ad))
		{
			continue;
		}
		UClass* Sinif = LoadClass<AActor>(nullptr, *Es.Sinif);
		const FTransform Tr(FRotator::ZeroRotator, Es.Konum);
		AActor* Yeni = Sinif ? W->SpawnActorDeferred<AActor>(Sinif, Tr, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn) : nullptr;
		if (!Yeni)
		{
			UE_LOG(LogTemp, Warning, TEXT("OyunDurumu: kayitli esya dogurulamadi: %s"), *Es.Isim);
			continue;
		}
		StrYaz(Yeni, TEXT("anahtarısmı"), Es.Isim);
		IntYaz(Yeni, TEXT("KatmanNo"), 0);   // >0 ise BeginPlay eşyayı rastgele bir noktaya ışınlıyor
		Yeni->SetReplicates(true);
		Yeni->SetReplicateMovement(true);
		Yeni->FinishSpawning(Tr);
		StrYaz(Yeni, TEXT("anahtarısmı"), Es.Isim);
		Yeni->SetActorLocation(Es.Konum, false, nullptr, ETeleportType::TeleportPhysics);   // bm_key açılışta kendini ışınlayabiliyor
		++Dogan;
	}
	UE_LOG(LogTemp, Log, TEXT("OyunDurumu: oyunda dogmus %d esya geri kondu"), Dogan);

	// --- oyuncu
	if (APawn* P = UGameplayStatics::GetPlayerPawn(W, 0))
	{
		P->SetActorLocation(K->OyuncuKonum, false, nullptr, ETeleportType::TeleportPhysics);
		if (APlayerController* PC = Cast<APlayerController>(P->GetController()))
		{
			PC->SetControlRotation(K->OyuncuBakis);
		}
		CantaYaz(P, K->Canta);
	}

	// --- kız
	for (TActorIterator<AMyCharacter> It(W); It; ++It)
	{
		It->SetActorLocation(K->KizKonum, false, nullptr, ETeleportType::TeleportPhysics);
		if (!K->KizMod.IsEmpty())
		{
			StrYaz(*It, TEXT("GuncelModAdi"), K->KizMod);
		}
		IntYaz(*It, TEXT("kalansure"), K->KizKalanSure);
		break;
	}

	if (UGameInstance* GI = W->GetGameInstance())
	{
		IntYaz(GI, TEXT("MuhurlenmisOdaSayisi"), K->MuhurlenmisOdaSayisi);
	}

	UE_LOG(LogTemp, Log,
		TEXT("OyunDurumu: kayit uygulandi — kapi=%d kasa=%d esya=%d (silinen %d), canta=%d, muhur=%d"),
		KapiSayi, KasaSayi, EsyaSayi, SilinenEsya, K->Canta.Num(), K->MuhurlenmisOdaSayisi);
}
