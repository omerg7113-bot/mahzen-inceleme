#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "OyunDestek.generated.h"

class AActor;
class APawn;
class AMyCharacter;
class USoundBase;
class UAudioComponent;
class SSaklanmaEkrani;
class FSaklanmaGirdi;

/**
 * Profesyonel korku oyunlarında (Alien: Isolation, Outlast, Amnesia, Granny) bulunan ama bizde eksik olan üç sistem (18.11):
 *
 * 1) SAKLANMA: uzun boy dolap / gardırobun önünde [V] ile içine girilir, ekranda "kapak aralığı" görünümü, 20 sn nefes ölçeri.
 *    Saklanırken kız oyuncuyu ÖLDÜRMEZ (AMyCharacter::KizYuzuGorunuyorMu false döner). Kız oyuncuyu görüyorsa (700 cm, açık görüş)
 *    saklanmak reddedilir. Nefes bitince oyuncu dışarı atılır.
 * 2) GERİLİM GERİ BİLDİRİMİ: kız yaklaştıkça artan, hızlanan kalp atışı (mesafe + görüş), kız moduna geçiş vuruşu.
 *    Oyuncu "kız ne durumda" sorusunu sesten anlar.
 * 3) OTOMATİK KAYIT: bir oda mühürlendiğinde (GameInstance.MuhurlenmisOdaSayisi artınca) UOyunDurumu::Kaydet çağrılır;
 *    "Devam Et" en son mühürden başlar. Ekranda kısa "KAYDEDİLDİ" bildirimi.
 *
 * Yalnız yerel oyuncu, yalnız Oynanis kipi, yalnız bağımsız/host (istemci saklanamaz: ölüm sunucuda hesaplanır).
 * Konsol: mahzen.Gerilim 0/1, mahzen.Saklan 0/1, mahzen.OtoKayit 0/1, mahzen.SaklanTest (en yakın dolaba saklan/çık).
 */
UCLASS()
class MYPROJECT2_API UMahzenDestek : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Bu pawn şu an dolapta saklanıyor mu (ölüm kontrolü kullanır). */
	static bool SaklanmisMi(const AActor* Pawn);

	/** Sunucu: istemcinin dolaba girişini/çıkışını kendi kopyasına uygular (kız sunucuda karar verir). */
	static void SunucuSaklan(APawn* Pawn, bool bGir, const FVector& Konum);
	static void SunucuSaklanUnut(const APawn* Pawn);

	/** Yerel oyuncu saklanırken can yitirdi: konuma dokunmadan saklanma durumunu bitirir. */
	void SaklanmayiIptalEt();

	/** Test: saklan / çık (V tuşuyla aynı). */
	void SaklanDegistir();

private:
	void GerilimGuncelle(float Dt, APawn* Oyuncu);
	void SaklanmaGuncelle(float Dt, APawn* Oyuncu);
	void OtoKayitGuncelle(float Dt);
	void YorgunNefesGuncelle(float Dt, APawn* Oyuncu);
	AMyCharacter* KizBul(const APawn* Oyuncu);
	bool DolapBul(APawn* Oyuncu, FVector& Merkez, float& TabanZ, FVector& Ic) const;
	void Gir(APawn* Oyuncu, const FVector& Merkez, float TabanZ);
	void Cik(APawn* Oyuncu, bool bZorla);
	void EkraniKur();

	TSharedPtr<SSaklanmaEkrani> Ekran;
	TSharedPtr<FSaklanmaGirdi> Girdi;
	TWeakObjectPtr<AMyCharacter> Kiz;
	TWeakObjectPtr<APawn> Saklanan;

	// gerilim
	float KizAramaSayaci = 0.f;
	float VurusSayaci = 0.f;
	float IkinciVurus = -1.f;
	float IkinciSes = 0.5f;
	float GorusSayaci = 0.f;
	bool bKizGorunuyor = false;
	bool bKizAcik = false;     // 700 cm içinde açık görüşte: saklanmak reddedilir
	float NefesToplam = 20.f;
	float KizMesafe = 99999.f;
	UPROPERTY() TObjectPtr<UObject> FontObj;
	UPROPERTY() TObjectPtr<USoundBase> NabizSes;
	// kovalama müziği (30.12, yalnız yeni haritalar)
	UPROPERTY() TObjectPtr<UAudioComponent> KovalamaBilesen;
	// harita fonu + kız yaklaştıkça yükselen gerilim katmanı (30.12)
	void FonGuncelle(float Dt);
	UPROPERTY() TObjectPtr<UAudioComponent> FonBilesen;
	UPROPERTY() TObjectPtr<UAudioComponent> GerilimBilesen;
	float FonDuzey = 0.f;
	float GerilimDuzey = 0.f;
	bool bFonDenendi = false;
	float KovalamaKalan = 0.f;
	UPROPERTY() TObjectPtr<USoundBase> DurumSes;
	FString SonMod;

	// saklanma
	bool bSaklaniyor = false;
	FVector GirisKonum = FVector::ZeroVector;
	FRotator GirisBakis = FRotator::ZeroRotator;
	TEnumAsByte<ECollisionEnabled::Type> EskiCarpisma = ECollisionEnabled::QueryAndPhysics;
	float NefesKalan = 20.f;
	float Bekleme = 0.f;
	float IpucuSayaci = 0.f;

	// yorgunluk nefesi (30.11): kesintisiz yürüme mahzen.YorgunSure (7 sn) aşınca nefes nefese kalma sesi; durunca solukları normale döner.
	float YurumeSuresi = 0.f;
	bool bNefesSoniyor = false;
	TWeakObjectPtr<UAudioComponent> YorgunNefesBilesen;
	UPROPERTY() TObjectPtr<USoundBase> YorgunNefesSes;

	// kayıt
	int32 SonMuhurSayisi = -1;
	float KayitSayaci = 0.f;

	static TWeakObjectPtr<const AActor> GSaklanan;
	/** Sunucu: dolapta saklanan uzak oyuncular. */
	static TSet<TWeakObjectPtr<const AActor>> GUzakSaklananlar;
};
