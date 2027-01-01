#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "OyunDurumu.generated.h"

/**
 * Haritanın hangi kipte açıldığı. Menü ayrı bir haritada değil, oyun
 * haritasının İÇİNDE çalışıyor: FirstPersonMap menü kipinde açıldığında
 * MenuAcici devreye girer (widget + menü kamerası + ambiyans + oyun duraklı),
 * oynanış kipinde MenuAcici hiçbir şey yapmaz.
 */
UENUM(BlueprintType)
enum class EOyunModu : uint8
{
	Menu     UMETA(DisplayName = "Ana menü"),
	Oynanis  UMETA(DisplayName = "Oynanış")
};

/** Bir kapının kayıtlı hali (aktör adıyla eşleşir). */
USTRUCT()
struct FKayitliKapi
{
	GENERATED_BODY()

	UPROPERTY() FString Ad;
	UPROPERTY() bool bKilidiAcildi = false;
	UPROPERTY() bool bMuhurlenmis = false;
	UPROPERTY() bool bAcik = false;
};

/** Bir kasanın kayıtlı hali. */
USTRUCT()
struct FKayitliKasa
{
	GENERATED_BODY()

	UPROPERTY() FString Ad;
	UPROPERTY() bool bAcildiMi = false;
};

/**
 * Bir eşyanın (anahtar / mühür taşı) kayıtlı hali.
 * Konum da saklanıyor: anahtarlar her oyun başında AnahtarDagitici tarafından
 * yeniden dağıtılıyor, kayıt yüklenirken o rastgele dağıtımın üzerine
 * kaydedilen yerleşim yazılmalı — yoksa envanterdeki anahtarlarla kapıların
 * istediği anahtarlar birbirini tutmaz.
 */
USTRUCT()
struct FKayitliEsya
{
	GENERATED_BODY()

	UPROPERTY() FString Ad;         // aktör adı
	UPROPERTY() FString Isim;       // anahtarısmı
	UPROPERTY() FVector Konum = FVector::ZeroVector;
	UPROPERTY() bool bVar = true;   // false ise toplanmış (yüklenince yok edilir)
	UPROPERTY() FString Sinif;      // sınıf yolu: oyunda doğan eşya (bırakılan anahtar, sarf) yüklemede yeniden doğurulur
};

/** P ile duraklatıp ana menüye dönüldüğünde alınan oyun anlık görüntüsü. */
UCLASS()
class MYPROJECT2_API UOyunDurumKayit : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY() FString Harita;
	UPROPERTY() FDateTime Zaman;

	// --- oyuncu
	UPROPERTY() FVector OyuncuKonum = FVector::ZeroVector;
	UPROPERTY() FRotator OyuncuBakis = FRotator::ZeroRotator;
	UPROPERTY() TArray<FString> Canta;

	// --- kız
	UPROPERTY() FVector KizKonum = FVector::ZeroVector;
	UPROPERTY() FString KizMod;
	UPROPERTY() int32 KizKalanSure = 0;
	UPROPERTY() int32 Zorluk = -1;

	// --- dünya
	UPROPERTY() TArray<FKayitliKapi> Kapilar;
	UPROPERTY() TArray<FKayitliKasa> Kasalar;
	UPROPERTY() TArray<FKayitliEsya> Esyalar;
	UPROPERTY() int32 MuhurlenmisOdaSayisi = 0;

	// --- co-op: kayıt çok oyunculu bir oyundan alındıysa "DEVAM ET" odayı yeniden (host olarak) kurar.
	UPROPERTY() bool bCoop = false;
};

/**
 * Oyunu bıraktığı yerden sürdürme.
 *
 * Akış: P -> duraklatma menüsü -> "ANA MENÜYE DÖN" anlık görüntüyü kaydeder ve
 * menüye döner. Ana menüdeki "DEVAM ET" haritayı açar; harita açılışında
 * (UMahzenHaritaAltSistemi::BaslangicKurulumu, BeginPlay + 1 sn — anahtar
 * dağıtımı bittikten SONRA) kayıt dünyaya uygulanır. "YENİ OYUN" kaydı siler.
 */
UCLASS()
class MYPROJECT2_API UOyunDurumu : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Kayıtlı oyun var mı (ana menüde DEVAM ET'i göstermek için). */
	UFUNCTION(BlueprintPure, Category = "Mahzen|Kayit")
	static bool VarMi();

	/** Kayıtlı oyun çok oyunculu bir oturumdan mı alınmış. */
	static bool KayitCoopMu();

	/** Dünyanın o anki halini yuvaya yazar. */
	UFUNCTION(BlueprintCallable, Category = "Mahzen|Kayit", meta = (WorldContext = "DunyaBaglami"))
	static bool Kaydet(const UObject* DunyaBaglami);

	/** Kayıtlı haritayı açar ve açılışta kaydın uygulanmasını işaretler. */
	UFUNCTION(BlueprintCallable, Category = "Mahzen|Kayit", meta = (WorldContext = "DunyaBaglami"))
	static void DevamEt(const UObject* DunyaBaglami);

	/** Yeni oyun: kaydı siler. */
	UFUNCTION(BlueprintCallable, Category = "Mahzen|Kayit")
	static void Temizle();

	/** Harita açılışında kayıt uygulanacak mı. */
	static bool BeklemedeMi();

	/** Sonraki harita açılışının kipi (seviye değişimini aşar). */
	UFUNCTION(BlueprintCallable, Category = "Mahzen|Kayit")
	static void ModAyarla(EOyunModu Yeni);

	/**
	 * Oyun haritasını açarken kullanılacak seçenekler ("listen" = co-op sunucusu kur).
	 * Boş = tek oyunculu. Seviye değişimini aşar; menüden ayarlanır.
	 */
	UFUNCTION(BlueprintCallable, Category = "Mahzen|Kayit")
	static void AcilisSecenegiAyarla(const FString& Secenek);

	UFUNCTION(BlueprintPure, Category = "Mahzen|Kayit")
	static FString AcilisSecenegiAl();

	/** Şu anki kip. İlk açılış MENÜ'dür. */
	UFUNCTION(BlueprintPure, Category = "Mahzen|Kayit")
	static EOyunModu Mod();

	/** Harita oynanış kipinde mi açıldı (Level Blueprint zorluk ekranını yalnız o zaman açar). */
	UFUNCTION(BlueprintPure, Category = "Mahzen|Kayit")
	static bool OynanisKipindeMi();

	/** Kaydı dünyaya uygular (harita yüklendikten ~1 sn sonra çağrılır). */
	static void Uygula(UWorld* Dunya);

	/** Bu dünyada sarf eşyaları kayıttan mı kondu (öyleyse yeniden dağıtılmaz). */
	static bool SarfKayittanMi(const UWorld* Dunya);

	/**
	 * Kipi ve açılış seçeneğini ilk haline (ana menü, tek oyunculu) döndürür.
	 * Statik değişkenler editörde PIE oturumları arasında SIFIRLANMAZ; bunu her yeni
	 * oyun oturumu başında UOyunDurumuOturum çağırır (yoksa menü bir sonraki PIE'de görünmez).
	 */
	static void Sifirla();

	/**
	 * Oyun haritasını açar. Co-op sunucusuysa (listen) ve bağlı istemci varsa ServerTravel
	 * kullanır ki istemciler de haritaya taşınsın; aksi hâlde OpenLevel. Açılış seçeneği eklenir.
	 */
	static void HaritayiAc(const UObject* DunyaBaglami, FName Harita);
};

/**
 * Her yeni oyun oturumunda (PIE başlangıcı ya da oyunun açılışı) bir kez çalışır ve
 * `UOyunDurumu` statiklerini sıfırlar. Harita değişiminde GameInstance korunduğu için
 * menüden oyuna geçişte kip (Oynanış) bozulmaz.
 */
UCLASS()
class MYPROJECT2_API UOyunDurumuOturum : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
};
