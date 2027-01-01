#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "JumpscareOnizleme.generated.h"

class UCameraComponent;
class USkeletalMeshComponent;
class USceneComponent;
class UDirectionalLightComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UCurveVector;
class UCurveFloat;

/**
 * Jumpscare ÖNİZLEME aktörü (29.11): sahneyi editörde GÖREREK ve ELLE ayarlamak için.
 *
 * Kullanım: Place Actors > "Jumpscare Onizleme" ile haritaya at. Aktörün kamerası = yakalanan oyuncunun gözü, hemşire kameranın önünde durur.
 *  - "Onizleme Zamani" kaydırıcısıyla sahneyi saniye saniye gez (0..GelisSn+Supurme). Kız kameraya atılır, sonra kafa eğrilere göre hareket eder.
 *  - Eğriler: DonusEgrisi (X=yaw°, Y=roll°, Z=pitch°; + yaw = yüz izleyicinin soluna döner), KonumEgrisi (X=yan cm, Y=dikey cm, Z=mesafe oranı),
 *    CeneEgrisi (0-1 çene). Eğri asset'ine çift tıklayıp Curve Editor'da tuş ekle/sürükle; önizleme anında güncellenir.
 *    Zaman ekseni = geliş bittikten sonraki saniye (0 = kız kameraya vardığı an).
 *  - Aynı eğriler oyunda (Config: bEgrilerKullan) kullanılır: ayarladığın hareket aynen oynar.
 *  - Kamerayı yüz yüze görmek için: aktörü seç, viewport'ta sağ tık > "Pilot 'JumpscareOnizleme'" ya da kamera bileşenini seçip viewport sol üst menüsünden bak.
 * Blueprint'e türetebilirsin (Blueprintable).
 */
UCLASS(Blueprintable, meta = (DisplayName = "Jumpscare Onizleme"))
class MYPROJECT2_API AJumpscareOnizleme : public AActor
{
	GENERATED_BODY()

public:
	AJumpscareOnizleme();

	virtual void Tick(float DeltaSeconds) override;
	virtual bool ShouldTickIfViewportsOnly() const override { return true; }
	virtual void OnConstruction(const FTransform& Transform) override;
#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& Olay) override;
#endif

	UPROPERTY(VisibleAnywhere, Category = "Onizleme")
	TObjectPtr<USceneComponent> Kok;

	/** Yakalanan oyuncunun gözü: yüz bu kameranın önünde durur. FOV ayardaki SahneFov ile aynı olur. */
	UPROPERTY(VisibleAnywhere, Category = "Onizleme")
	TObjectPtr<UCameraComponent> OyuncuKamerasi;

	/** Oyundaki yüz ışığının aynısı: kameraya bağlı yönlü ışık, yalnız kıza (ışık kanalı 1) vurur. */
	UPROPERTY(VisibleAnywhere, Category = "Onizleme")
	TObjectPtr<UDirectionalLightComponent> YuzIsigi;

	/** Oyundaki siyah arka plan küresi (içten siyah, unlit): kameradan bakınca yüzün dışında hiçbir şey görünmez. */
	UPROPERTY(VisibleAnywhere, Category = "Onizleme")
	TObjectPtr<UStaticMeshComponent> KaranlikKure;

	/** Kırmızı iris diskleri (oyundaki ile aynı hesap). */
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> IrisSol;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> IrisSag;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> KureMID;

	/** Önizleme hemşiresi (oyundaki kızla aynı mesh/ölçek). */
	UPROPERTY(VisibleAnywhere, Category = "Onizleme")
	TObjectPtr<USkeletalMeshComponent> Kiz;

	/** Sahne zamanı (sn): 0 = kız uzakta, GelisSn'de kameraya varır, sonra eğriler oynar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Onizleme", meta = (ClampMin = "0.0", ClampMax = "8.0", UIMin = "0.0", UIMax = "4.0"))
	float OnizlemeZamani = 1.0f;

	/** KAMERADAKİ GÖRÜNÜM: açıkken oyundaki gibi görünür (siyah arka plan küresi, soluk gri yüz ışığı, vinyet + renk kayması). Kapalıyken yalnız kız ve normal sahne ışığı. Küre haritayı dışarıdan kaplar: dışarıdan çalışırken kapat, kameradan (Pilot) bakarken aç. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Onizleme")
	bool bOyunGorunumu = true;

	/** Açıkken önizleme kendiliğinden oynar ve döner (editör içinde). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Onizleme")
	bool bOynat = false;

	/** Eğrilerin boş olanları Config'teki (MahzenJumpscareAyar) asset yollarından otomatik yüklensin. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Egriler")
	bool bEgrileriAyardanYukle = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Egriler")
	TObjectPtr<UCurveVector> DonusEgrisi;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Egriler")
	TObjectPtr<UCurveVector> KonumEgrisi;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Egriler")
	TObjectPtr<UCurveFloat> CeneEgrisi;

	// ---------------- POZ POZ ANİMASYON (kapı animasyonu gibi: pozu ayarla, anahtar olarak kaydet) ----------------
	/** Açıkken önizleme eğriler yerine AŞAĞIDAKİ elle ayar değerlerini gösterir. Kapalıyken eğrileri gösterir. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElleAnimasyon")
	bool bElleModu = false;
	/** Yaw (derece): + yüz izleyicinin soluna döner, - sağa. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElleAnimasyon", meta = (ClampMin = "-180.0", ClampMax = "180.0", UIMin = "-120.0", UIMax = "120.0"))
	float ElleYaw = 0.0f;
	/** Roll (derece): + saat yönü (sağ göz aşağıda). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElleAnimasyon", meta = (ClampMin = "-180.0", ClampMax = "180.0", UIMin = "-90.0", UIMax = "90.0"))
	float ElleRoll = 0.0f;
	/** Pitch (derece): + yüz aşağı bakar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElleAnimasyon", meta = (ClampMin = "-90.0", ClampMax = "90.0", UIMin = "-45.0", UIMax = "45.0"))
	float EllePitch = 0.0f;
	/** Yan kayma (cm): + sağ. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElleAnimasyon", meta = (ClampMin = "-60.0", ClampMax = "60.0", UIMin = "-20.0", UIMax = "20.0"))
	float ElleYan = 0.0f;
	/** Dikey kayma (cm): + yukarı. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElleAnimasyon", meta = (ClampMin = "-60.0", ClampMax = "60.0", UIMin = "-20.0", UIMax = "20.0"))
	float ElleDikey = 0.0f;
	/** Mesafe oranı: 0 = ayardaki mesafe, 0.2 = %20 uzak, -0.2 = %20 yakın. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElleAnimasyon", meta = (ClampMin = "-0.7", ClampMax = "2.0", UIMin = "-0.5", UIMax = "1.0"))
	float ElleMesafe = 0.0f;
	/** Çene açıklığı 0-1. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElleAnimasyon", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ElleCene = 0.95f;

	/** ADIM: Onizleme Zamani'nı seç, yukarıdaki değerleri ayarla (Elle Modu açık), bu düğmeyle O ANA anahtar olarak kaydet. Tüm eğrilere (yaw/roll/pitch, yan/dikey/mesafe, çene) tuş eklenir. Sonra Ctrl+Shift+S (Save All). */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "ElleAnimasyon")
	void PozuAnahtarOlarakEkle();

	/** Onizleme Zamani'ndaki anahtarı (en yakın 0.05 sn içindeki) tüm eğrilerden siler. */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "ElleAnimasyon")
	void AnahtariSil();

	/** Eğrilerin Onizleme Zamani'ndaki değerlerini elle ayar değerlerine kopyalar (varolan hareketi düzenlemeye başlamak için). */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "ElleAnimasyon")
	void EgridenPozuOku();

	/** Config'teki eğri yollarını yükler. */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Egriler")
	void EgrileriAyardanYukle();

	/** Eğrilerin içindeki tuşları varsayılan harekete (yavaş sağdan sola 150° dönüş) sıfırlar. Dikkat: elle yaptığın tuşlar silinir. */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Egriler")
	void VarsayilanAnahtarlariYaz();

	/** Verilen sahne zamanındaki pozu uygular (önizleme). */
	UFUNCTION(BlueprintCallable, Category = "Onizleme")
	void PozuUygula(float Zaman);
};
