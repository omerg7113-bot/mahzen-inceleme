#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "OnlineSessionSettings.h"
#include "Engine/EngineBaseTypes.h"
#include "MahzenOturum.generated.h"

class UNetDriver;
class FOnlineSessionSearch;
class IOnlineSubsystem;

DECLARE_MULTICAST_DELEGATE_OneParam(FMahzenOturumDurumu, const FString& /*Metin*/);

/**
 * Steam (ve LAN/NULL) oturum katmanı: co-op oyunu kurma, arama, katılma, davet.
 *
 * - Paketli oyunda Steam alt sistemi (OnlineSubsystemSteam) kullanılır; oyuncular
 *   Steam arkadaş listesinden davet/katıl ile ya da "CO-OP KATIL" aramasıyla girer.
 * - Editörde (PIE) HİÇBİR oturum kurulmaz: mevcut 127.0.0.1 / ServerTravel akışı
 *   aynen çalışır (otomatik testler buna dayanıyor).
 * - Steam AppID 480 (Spacewar) herkesle paylaşıldığından oturumlar `MAHZEN_OYUN`
 *   anahtarıyla işaretlenir ve aramada bu anahtara göre süzülür.
 */
UCLASS()
class MYPROJECT2_API UMahzenOturum : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	static UMahzenOturum* Al(const UObject* DunyaBaglami);

	/** Gerçek (Steam) çevrimiçi alt sistem var mı. Editörde ve Steam kapalıyken false. */
	bool SteamAktifMi() const;

	/** Oturumu kurar; bitince (başarılı ya da değil) Bitti çağrılır. Editörde anında true. */
	void OturumKur(TFunction<void(bool)> Bitti);

	/**
	 * Açık oturumları arar ve katılır. Kod doluysa yalnız o oda koduna sahip oturuma girer;
	 * boşsa ilk uygun olana. Sonuç durum yazısıyla bildirilir.
	 */
	void OturumAraVeKatil(const FString& OdaKodu = FString());

	/** Kurduğumuz oturumun kodu (host menüde/duraklatmada gösterir); oturum yoksa boş. */
	const FString& OdaKodu() const { return KurulanKod; }

	/** Açık oturumu (kurulmuşsa) kapatır. Ana menüye dönüş / çıkışta çağrılır. */
	void OturumuKapat();

	/** Oturum şu an kuruluyor mu (ön salon "oda kuruluyor" yazısı için). */
	bool KurulumBekliyor() const { return bKurulumBekliyor; }

	/** Bağlantı koptuğunda menüye dönüldü: orada gösterilecek mesajı verir ve siler. */
	FString BekleyenMesajiAl();

	/** Menü durum satırı için (Txt_Durum). */
	FMahzenOturumDurumu OnDurum;

private:
	IOnlineSubsystem* AltSistem() const;
	IOnlineSessionPtr Oturumlar() const;
	void Bildir(const FString& Metin);

	void OturumuKurIc();
	void OnAgHatasi(UWorld* Dunya, UNetDriver* Surucu, ENetworkFailure::Type Tur, const FString& Mesaj);
	void OnOturumKuruldu(FName Ad, bool bBasarili);
	void OnOturumYikildi(FName Ad, bool bBasarili);
	void OnAramaBitti(bool bBasarili);
	void OnKatilmaBitti(FName Ad, EOnJoinSessionCompleteResult::Type Sonuc);
	void OnDavetKabul(bool bBasarili, int32 DenetciId, FUniqueNetIdPtr Kullanici, const FOnlineSessionSearchResult& Sonuc);
	void SonucaKatil(const FOnlineSessionSearchResult& Sonuc);

	TSharedPtr<FOnlineSessionSearch> Arama;
	FString BekleyenMesaj;   // ag hatasi sonrasi menude gosterilecek
	FDelegateHandle AgHatasiTutacak;
	FString KurulanKod;      // bizim oturumumuzun kodu
	FString AranilanKod;     // aramada istenen kod (boş = herhangi biri)
	TFunction<void(bool)> KurBitti;
	TOptional<FOnlineSessionSearchResult> BekleyenKatilma;   // eski oturum yıkılınca katılınacak
	bool bKurulumBekliyor = false;
	bool bYikimBekliyor = false;
	bool bKatilmaSuruyor = false;
	double KatilmaBaslangici = 0.0;   // takılı kalan "katılma sürüyor" bayrağını zaman aşımıyla sıfırlamak için

	FDelegateHandle KurulduTutacak;
	FDelegateHandle YikildiTutacak;
	FDelegateHandle AramaTutacak;
	FDelegateHandle KatilmaTutacak;
	FDelegateHandle DavetTutacak;
};
