#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HalusinasyonBileseni.generated.h"

class AHalusinasyonKiz;
class USoundBase;
class USkeletalMesh;
class UAnimationAsset;
class UMaterialInterface;

/**
 * Halüsinasyon sistemi (oyuncu tarafı): sunucudaki `UHalusinasyonYonetici` bu oyuncuyu seçtiğinde bir istek gelir;
 * bileşen "doğru anı" bekler ve o an oyuncunun 1 m önünde, bir anda glitch deseniyle SAHTE bir kız belirtir.
 * Belirdiği an yüksek bir uğultu girer, yavaşça azalarak söner.
 *
 * DOĞRU AN (hepsi birden):
 *  - Oyuncu KORİDORDA: harita taramasının bölgesi "N. kat koridoru" (oda değil) ve iki yanında yakın duvar var.
 *  - Oyuncu KARŞIYA bakıyor: bakış eğimi küçük (yere/tavana değil) ve önü açık (duvara değil).
 *  - 1 m ilerisi de koridor, zemin aynı kat, boş, görüş açık.
 *  Uygun an gelmezse `ZamanAsimiSn` sonunda sunucuya "olmadı" denir; sunucu başka (rastgele) bir oyuncuyu dener.
 *
 * KURALLAR
 *  - Tamamen YEREL: görüntü ve ses yalnız bu oyuncuda; sahte kız hiçbir yere çoğaltılmaz.
 *  - Sahte kız (`AHalusinasyonKiz`) hareket etmez, öldürmez, çarpışmaz; gerçek kızı etkilemez.
 *  - Ne zaman/kime geleceğini bu bileşen DEĞİL sunucudaki yönetici belirler (200 sn'de 3 kez, rastgele oyuncu).
 *
 * Kurulum: `BP_FirstPersonCharacter`a ekle (bileşen çoğaltılır: Client/Server RPC için).
 * Test: konsol `mahzen.test.halusinasyon` (koşulsuz, hemen), `... uzun` (8 sn kalır),
 *       `mahzen.test.halusinasyon istek` (sunucu yöneticisinden gerçek istek akışı).
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent, DisplayName = "Halusinasyon"))
class MYPROJECT2_API UHalusinasyonBileseni : public UActorComponent
{
	GENERATED_BODY()

public:
	UHalusinasyonBileseni();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** SUNUCU -> bu oyuncunun makinesi: doğru anı bekle ve sahte kızı göster. */
	UFUNCTION(Client, Reliable)
	void ClientIste(int32 IstekNo);

	/** SUNUCU -> bu oyuncunun makinesi: kapıya vurma sesi (yalnız bu oyuncu duyar). */
	UFUNCTION(Client, Unreliable)
	void ClientKapiVurmaSesi(int32 Varyant, float Siddet);

	/** Oyuncunun makinesi -> SUNUCU: istek sonucu (gösterildi mi). */
	UFUNCTION(Server, Reliable)
	void ServerSonuc(int32 IstekNo, bool bBasarili);

	/** Şartları atlayarak hemen dener (yalnız zemin/boşluk). Yer bulunursa true. bUzun: 8 sn kalır. */
	bool ZorlaTetikle(bool bUzun = false);

	/** Kapatılırsa bu oyuncuda hiç halüsinasyon gösterilmez (ileride ayarlara bağlanabilir). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Halusinasyon")
	bool bEtkin = true;

	/** İstek gelince doğru an için en çok bu kadar beklenir (sn); sonra sunucuya "olmadı" denir. */
	UPROPERTY(EditAnywhere, Category = "Halusinasyon|Zamanlama", meta = (ClampMin = "1"))
	float ZamanAsimiSn = 25.f;

	/** Sahte kız oyuncunun bu kadar önünde belirir (cm). */
	UPROPERTY(EditAnywhere, Category = "Halusinasyon|Yer", meta = (ClampMin = "60"))
	float OnundeMesafeCm = 100.f;

	/**
	 * Ek dar-yer şartı: iki yanda da bu mesafe içinde duvar olmalı. 0 = kapalı (varsayılan): koridor/oda ayrımı
	 * harita taramasının bölgesiyle yapılır (oda bölgeleri her zaman elenir); geniş koridorlar da koridordur.
	 */
	UPROPERTY(EditAnywhere, Category = "Halusinasyon|Yer", meta = (ClampMin = "0"))
	float KoridorYanMesafeCm = 0.f;

	/** "Karşıya bakıyor": bakış eğimi en çok bu kadar derece (yere/tavana değil). */
	UPROPERTY(EditAnywhere, Category = "Halusinasyon|Yer", meta = (ClampMin = "1", ClampMax = "80"))
	float MaxEgimDerece = 22.f;

	/** "Karşıya bakıyor": oyuncunun önü en az bu kadar açık olmalı (duvara bakmasın), cm. */
	UPROPERTY(EditAnywhere, Category = "Halusinasyon|Yer", meta = (ClampMin = "100"))
	float MinIleriAcikCm = 500.f;

	/** Gerçek kız sahte kızın yerinden en az bu kadar uzakta olmalı (karışmasın). */
	UPROPERTY(EditAnywhere, Category = "Halusinasyon|Yer", meta = (ClampMin = "0"))
	float GercekKizUzaklikCm = 700.f;

	/** Tam görünür kalma süresi aralığı (sn), giriş/çıkış glitch'i hariç. */
	UPROPERTY(EditAnywhere, Category = "Halusinasyon|Gorunum", meta = (ClampMin = "0.1"))
	float KalmaMinSn = 0.8f;
	UPROPERTY(EditAnywhere, Category = "Halusinasyon|Gorunum", meta = (ClampMin = "0.1"))
	float KalmaMaxSn = 1.3f;
	UPROPERTY(EditAnywhere, Category = "Halusinasyon|Gorunum", meta = (ClampMin = "0.03"))
	float GirisSn = 0.12f;
	UPROPERTY(EditAnywhere, Category = "Halusinasyon|Gorunum", meta = (ClampMin = "0.03"))
	float CikisSn = 0.22f;

	/** Oyuncu doğrudan bu kadar süre bakarsa sahte kız erken söner (sn). 0 = kapalı. */
	UPROPERTY(EditAnywhere, Category = "Halusinasyon|Gorunum", meta = (ClampMin = "0"))
	float BakinceKaybolSn = 0.f;

	/** Uğultu ses şiddeti (1 = dosyanın kendi seviyesi). */
	UPROPERTY(EditAnywhere, Category = "Halusinasyon|Ses", meta = (ClampMin = "0"))
	float SesSeviyesi = 1.f;

	UPROPERTY(EditAnywhere, Category = "Halusinasyon|Varlik")
	TSoftObjectPtr<USoundBase> Ses;
	UPROPERTY(EditAnywhere, Category = "Halusinasyon|Varlik")
	TSoftObjectPtr<UMaterialInterface> Materyal;
	UPROPERTY(EditAnywhere, Category = "Halusinasyon|Varlik")
	TSoftObjectPtr<USkeletalMesh> KizMesh;
	UPROPERTY(EditAnywhere, Category = "Halusinasyon|Varlik")
	TSoftObjectPtr<UAnimationAsset> KizAnim;

	/** Bu oyuncu şu an bir sahte kızı gösteriyor ya da istek bekliyor mu (yönetici aynı anda tek isteğe izin verir). */
	bool Mesgul() const { return BekleyenIstek != 0 || Aktif.IsValid(); }

	/** Yerel oyuncu mu (görüntü/ses yalnız burada). */
	bool YerelMi() const;

private:
	/** bZorla: koridor/bakış/zemin-yükseklik şartlarını atlar (test). */
	bool NoktaBul(bool bZorla, FVector& OutZemin, FVector& OutGoz) const;
	void Uret(const FVector& Zemin, const FVector& Goz, bool bUzun = false);
	void SonucBildir(bool bBasarili);

	int32 BekleyenIstek = 0;
	double BekleSonu = 0.0;
	TWeakObjectPtr<AHalusinasyonKiz> Aktif;
};
