#include "MahzenOturum.h"
#include "MahzenAyar.h"
#include "OyunDurumu.h"
#include "OnlineSubsystem.h"
#include "OnlineSessionSettings.h"
#include "Online/OnlineSessionNames.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	const FName ANAHTAR_OYUN(TEXT("MAHZEN_OYUN"));
	const FName ANAHTAR_KOD(TEXT("MAHZEN_KOD"));

	/** 5 haneli oda kodu; karışan harf/rakamlar (0/O, 1/I) yok. */
	FString KodUret()
	{
		static const TCHAR Harfler[] = TEXT("ABCDEFGHJKLMNPQRSTUVWXYZ23456789");
		const int32 Adet = UE_ARRAY_COUNT(Harfler) - 1;
		FString Kod;
		for (int32 i = 0; i < 5; ++i)
		{
			Kod.AppendChar(Harfler[FMath::RandRange(0, Adet - 1)]);
		}
		return Kod;
	}
	const TCHAR* SURUM = TEXT("v1");
	constexpr int32 MAKS_OYUNCU = 4;
}

void UMahzenOturum::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (GIsEditor || IsRunningDedicatedServer())
	{
		return;   // PIE: eski 127.0.0.1 akışı
	}

	if (GEngine)
	{
		AgHatasiTutacak = GEngine->OnNetworkFailure().AddUObject(this, &UMahzenOturum::OnAgHatasi);
	}

	if (IOnlineSubsystem* OSS = AltSistem())
	{
		UE_LOG(LogTemp, Log, TEXT("MahzenOturum: alt sistem %s"), *OSS->GetSubsystemName().ToString());
		IOnlineSessionPtr S = OSS->GetSessionInterface();
		if (S.IsValid())
		{
			KurulduTutacak = S->AddOnCreateSessionCompleteDelegate_Handle(FOnCreateSessionCompleteDelegate::CreateUObject(this, &UMahzenOturum::OnOturumKuruldu));
			YikildiTutacak = S->AddOnDestroySessionCompleteDelegate_Handle(FOnDestroySessionCompleteDelegate::CreateUObject(this, &UMahzenOturum::OnOturumYikildi));
			AramaTutacak = S->AddOnFindSessionsCompleteDelegate_Handle(FOnFindSessionsCompleteDelegate::CreateUObject(this, &UMahzenOturum::OnAramaBitti));
			KatilmaTutacak = S->AddOnJoinSessionCompleteDelegate_Handle(FOnJoinSessionCompleteDelegate::CreateUObject(this, &UMahzenOturum::OnKatilmaBitti));
			DavetTutacak = S->AddOnSessionUserInviteAcceptedDelegate_Handle(FOnSessionUserInviteAcceptedDelegate::CreateUObject(this, &UMahzenOturum::OnDavetKabul));
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("MahzenOturum: cevrimici alt sistem yok (Steam kapali?)"));
	}
}

void UMahzenOturum::OnAgHatasi(UWorld* Dunya, UNetDriver* Surucu, ENetworkFailure::Type Tur, const FString& Mesaj)
{
	// Motor kopmada zaten varsayılan haritaya (ana menü) döner. Menünün açılabilmesi için kip
	// MENU'ye alınır (yoksa MenuAcici sessiz kalır) ve sebep menüde gösterilir.
	UE_LOG(LogTemp, Warning, TEXT("MahzenOturum: ag hatasi %s: %s"), ENetworkFailure::ToString(Tur), *Mesaj);
	UOyunDurumu::ModAyarla(EOyunModu::Menu);
	KurulanKod.Empty();

	// Yarım kalmış işlemler yüzünden "tekrar girilemiyor" olmasın: bayrakları sıfırla, Steam odasından çık.
	bKatilmaSuruyor = false;
	bKurulumBekliyor = false;
	bYikimBekliyor = false;
	BekleyenKatilma.Reset();
	KurBitti = nullptr;
	OturumuKapat();

	BekleyenMesaj = (Tur == ENetworkFailure::ConnectionLost || Tur == ENetworkFailure::ConnectionTimeout)
		? TEXT("Oyun ile baglanti koptu (host cikti ya da Steam baglantisi dustu).")
		: TEXT("Baglanti kurulamadi.");
}

FString UMahzenOturum::BekleyenMesajiAl()
{
	FString M = MoveTemp(BekleyenMesaj);
	BekleyenMesaj.Empty();
	return M;
}

void UMahzenOturum::Deinitialize()
{
	if (GEngine)
	{
		GEngine->OnNetworkFailure().Remove(AgHatasiTutacak);
	}
	if (IOnlineSubsystem* OSS = AltSistem())
	{
		IOnlineSessionPtr S = OSS->GetSessionInterface();
		if (S.IsValid())
		{
			S->ClearOnCreateSessionCompleteDelegate_Handle(KurulduTutacak);
			S->ClearOnDestroySessionCompleteDelegate_Handle(YikildiTutacak);
			S->ClearOnFindSessionsCompleteDelegate_Handle(AramaTutacak);
			S->ClearOnJoinSessionCompleteDelegate_Handle(KatilmaTutacak);
			S->ClearOnSessionUserInviteAcceptedDelegate_Handle(DavetTutacak);
			if (S->GetNamedSession(NAME_GameSession))
			{
				S->DestroySession(NAME_GameSession);
			}
		}
	}
	Super::Deinitialize();
}

UMahzenOturum* UMahzenOturum::Al(const UObject* DunyaBaglami)
{
	const UWorld* W = GEngine ? GEngine->GetWorldFromContextObject(DunyaBaglami, EGetWorldErrorMode::ReturnNull) : nullptr;
	UGameInstance* GI = W ? W->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UMahzenOturum>() : nullptr;
}

IOnlineSubsystem* UMahzenOturum::AltSistem() const
{
	if (GIsEditor)
	{
		return nullptr;
	}
	// Öncelik Steam; yoksa varsayılan (NULL/LAN). Paketli oyunda Steam kapalıysa LAN'a düşer.
	IOnlineSubsystem* OSS = IOnlineSubsystem::Get(FName(TEXT("Steam")));
	if (!OSS)
	{
		OSS = IOnlineSubsystem::Get();
	}
	return OSS;
}

IOnlineSessionPtr UMahzenOturum::Oturumlar() const
{
	IOnlineSubsystem* OSS = AltSistem();
	return OSS ? OSS->GetSessionInterface() : nullptr;
}

bool UMahzenOturum::SteamAktifMi() const
{
	const IOnlineSubsystem* OSS = AltSistem();
	return OSS && OSS->GetSubsystemName() == FName(TEXT("Steam"));
}

void UMahzenOturum::Bildir(const FString& Metin)
{
	UE_LOG(LogTemp, Log, TEXT("MahzenOturum: %s"), *Metin);
	OnDurum.Broadcast(Metin);
}

// ─── KURMA ───────────────────────────────────────────────────────────────────

void UMahzenOturum::OturumKur(TFunction<void(bool)> Bitti)
{
	IOnlineSessionPtr S = Oturumlar();
	if (!S.IsValid())
	{
		if (Bitti) { Bitti(true); }   // editör / çevrimiçi yok: yerel listen yine açılır
		return;
	}

	KurBitti = MoveTemp(Bitti);
	bKurulumBekliyor = true;
	Bildir(TEXT("Oturum kuruluyor..."));

	if (S->GetNamedSession(NAME_GameSession))
	{
		bYikimBekliyor = true;
		S->DestroySession(NAME_GameSession);   // OnOturumYikildi kurulumu sürdürür
		return;
	}
	OturumuKurIc();
}

void UMahzenOturum::OturumuKurIc()
{
	IOnlineSessionPtr S = Oturumlar();
	const bool bLan = AltSistem() && AltSistem()->GetSubsystemName() == FName(TEXT("NULL"));

	FOnlineSessionSettings Ayar;
	Ayar.bIsLANMatch = bLan;
	Ayar.NumPublicConnections = MAKS_OYUNCU;
	Ayar.NumPrivateConnections = 0;
	Ayar.bShouldAdvertise = true;
	Ayar.bAllowJoinInProgress = true;
	Ayar.bAllowJoinViaPresence = true;
	Ayar.bAllowInvites = true;
	Ayar.bUsesPresence = !bLan;
	Ayar.bUseLobbiesIfAvailable = !bLan;
	Ayar.bUseLobbiesVoiceChatIfAvailable = false;
	Ayar.Set(ANAHTAR_OYUN, FString(SURUM), EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
	KurulanKod = KodUret();
	Ayar.Set(ANAHTAR_KOD, KurulanKod, EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);

	if (!S->CreateSession(0, NAME_GameSession, Ayar))
	{
		OnOturumKuruldu(NAME_GameSession, false);
	}
}

void UMahzenOturum::OnOturumKuruldu(FName Ad, bool bBasarili)
{
	if (!bKurulumBekliyor)
	{
		return;
	}
	bKurulumBekliyor = false;
	if (!bBasarili)
	{
		KurulanKod.Empty();
	}
	Bildir(bBasarili ? FString::Printf(TEXT("ODA KODU: %s"), *KurulanKod)
	                 : FString(TEXT("Oturum kurulamadi; yerel oyun aciliyor (arkadaslar katilamaz).")));
	TFunction<void(bool)> Cb = MoveTemp(KurBitti);
	KurBitti = nullptr;
	if (Cb) { Cb(bBasarili); }
}

void UMahzenOturum::OnOturumYikildi(FName Ad, bool bBasarili)
{
	if (bYikimBekliyor)
	{
		bYikimBekliyor = false;
		if (bKurulumBekliyor)
		{
			OturumuKurIc();
			return;
		}
		if (BekleyenKatilma.IsSet())
		{
			const FOnlineSessionSearchResult Sonuc = BekleyenKatilma.GetValue();
			BekleyenKatilma.Reset();
			SonucaKatil(Sonuc);
		}
	}
}

void UMahzenOturum::OturumuKapat()
{
	IOnlineSessionPtr S = Oturumlar();
	KurulanKod.Empty();
	if (S.IsValid() && S->GetNamedSession(NAME_GameSession))
	{
		S->DestroySession(NAME_GameSession);
	}
}

// ─── ARAMA + KATILMA ─────────────────────────────────────────────────────────

void UMahzenOturum::OturumAraVeKatil(const FString& OdaKodu)
{
	AranilanKod = OdaKodu.TrimStartAndEnd().ToUpper();
	IOnlineSessionPtr S = Oturumlar();
	if (!S.IsValid())
	{
		Bildir(TEXT("Cevrimici hizmet yok. Steam acik mi?"));
		return;
	}
	if (bKatilmaSuruyor)
	{
		// Önceki deneme geri dönmediyse (arama/katılma takıldı) 20 sn sonra yeniden denemeye izin ver.
		if (FPlatformTime::Seconds() - KatilmaBaslangici < 20.0)
		{
			return;
		}
		UE_LOG(LogTemp, Warning, TEXT("MahzenOturum: onceki katilma denemesi takilmisti, sifirlandi"));
		BekleyenKatilma.Reset();
		bYikimBekliyor = false;
	}
	bKatilmaSuruyor = true;
	KatilmaBaslangici = FPlatformTime::Seconds();
	Bildir(TEXT("Oyun araniyor..."));

	const bool bLan = AltSistem()->GetSubsystemName() == FName(TEXT("NULL"));
	Arama = MakeShared<FOnlineSessionSearch>();
	Arama->bIsLanQuery = bLan;
	Arama->MaxSearchResults = 50;
	Arama->QuerySettings.Set(SEARCH_PRESENCE, true, EOnlineComparisonOp::Equals);
	Arama->QuerySettings.Set(SEARCH_LOBBIES, true, EOnlineComparisonOp::Equals);
	Arama->QuerySettings.Set(ANAHTAR_OYUN, FString(SURUM), EOnlineComparisonOp::Equals);
	if (!AranilanKod.IsEmpty())
	{
		Arama->QuerySettings.Set(ANAHTAR_KOD, AranilanKod, EOnlineComparisonOp::Equals);
	}

	if (!S->FindSessions(0, Arama.ToSharedRef()))
	{
		bKatilmaSuruyor = false;
		Bildir(TEXT("Arama baslatilamadi."));
	}
}

void UMahzenOturum::OnAramaBitti(bool bBasarili)
{
	if (!bKatilmaSuruyor)
	{
		return;
	}
	if (!bBasarili || !Arama.IsValid())
	{
		bKatilmaSuruyor = false;
		Bildir(TEXT("Arama basarisiz."));
		return;
	}

	for (const FOnlineSessionSearchResult& Sonuc : Arama->SearchResults)
	{
		FString Anahtar;
		const bool bBizim = Sonuc.Session.SessionSettings.Get(ANAHTAR_OYUN, Anahtar) && Anahtar == SURUM;
		const bool bYerVar = Sonuc.Session.NumOpenPublicConnections > 0;
		FString Kod;
		const bool bKodUyar = AranilanKod.IsEmpty()
			|| (Sonuc.Session.SessionSettings.Get(ANAHTAR_KOD, Kod) && Kod.Equals(AranilanKod, ESearchCase::IgnoreCase));
		if (bBizim && bYerVar && bKodUyar && Sonuc.IsValid())
		{
			Bildir(TEXT("Oyun bulundu, katiliniyor..."));
			SonucaKatil(Sonuc);
			return;
		}
	}
	bKatilmaSuruyor = false;
	Bildir(AranilanKod.IsEmpty() ? TEXT("Acik oyun bulunamadi. Oda kodu iste ya da bir oyun kur.")
	                             : TEXT("Bu kodla acik oyun bulunamadi (oda dolu ya da kod yanlis)."));
}

void UMahzenOturum::OnDavetKabul(bool bBasarili, int32 DenetciId, FUniqueNetIdPtr Kullanici, const FOnlineSessionSearchResult& Sonuc)
{
	if (!bBasarili || !Sonuc.IsValid())
	{
		Bildir(TEXT("Davet gecersiz."));
		return;
	}
	bKatilmaSuruyor = true;
	Bildir(TEXT("Davet kabul edildi, katiliniyor..."));
	SonucaKatil(Sonuc);
}

void UMahzenOturum::SonucaKatil(const FOnlineSessionSearchResult& Sonuc)
{
	IOnlineSessionPtr S = Oturumlar();
	if (!S.IsValid())
	{
		bKatilmaSuruyor = false;
		return;
	}
	if (S->GetNamedSession(NAME_GameSession))
	{
		// Önceki (ör. kendi kurduğumuz) oturum yıkılmadan yenisine katılınamaz.
		BekleyenKatilma = Sonuc;
		bYikimBekliyor = true;
		S->DestroySession(NAME_GameSession);
		return;
	}
	if (!S->JoinSession(0, NAME_GameSession, Sonuc))
	{
		bKatilmaSuruyor = false;
		Bildir(TEXT("Katilma baslatilamadi."));
	}
}

void UMahzenOturum::OnKatilmaBitti(FName Ad, EOnJoinSessionCompleteResult::Type Sonuc)
{
	bKatilmaSuruyor = false;
	if (Sonuc != EOnJoinSessionCompleteResult::Success)
	{
		Bildir(Sonuc == EOnJoinSessionCompleteResult::SessionIsFull ? TEXT("Oyun dolu.") : TEXT("Katilma basarisiz."));
		return;
	}

	IOnlineSessionPtr S = Oturumlar();
	FString Adres;
	if (!S.IsValid() || !S->GetResolvedConnectString(Ad, Adres))
	{
		Bildir(TEXT("Baglanti adresi alinamadi."));
		return;
	}

	APlayerController* PC = GetGameInstance() ? GetGameInstance()->GetFirstLocalPlayerController() : nullptr;
	if (!PC)
	{
		return;
	}

	// Katılan harita menü kipinde değil, oynanışta açılsın (bkz. UMahzenArayuz::CoopKatil).
	UMahzenAyar::OyunBaslatildiIsaretle();
	UOyunDurumu::AcilisSecenegiAyarla(FString());
	UOyunDurumu::ModAyarla(EOyunModu::Oynanis);
	UGameplayStatics::SetGamePaused(PC, false);

	Bildir(TEXT("Baglaniliyor..."));
	PC->ClientTravel(Adres, ETravelType::TRAVEL_Absolute);
}
