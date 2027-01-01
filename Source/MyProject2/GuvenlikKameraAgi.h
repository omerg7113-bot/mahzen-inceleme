#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GuvenlikKameraAgi.generated.h"

class UTextureRenderTarget2D;
class USceneCaptureComponent2D;
class USpotLightComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class UFont;
class ACharacter;

/** Tek bir kamera + onu gosteren ekran. */
USTRUCT()
struct FGuvenlikKanal
{
	GENERATED_BODY()

	UPROPERTY() TObjectPtr<AActor> Kamera = nullptr;
	UPROPERTY() TObjectPtr<AActor> EkranAktoru = nullptr;
	UPROPERTY() TObjectPtr<USceneCaptureComponent2D> Yakalayici = nullptr;
	UPROPERTY() TObjectPtr<USpotLightComponent> IRIsik = nullptr;
	UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Hedef = nullptr;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Mid = nullptr;

	float FOV = 90.0f;
	bool bAktif = false;
	bool bHicYakalanmadi = true;
	float GorusKaybiSn = 0.0f;     // hedef tam gorunmez olali beri
	float KapaliSn = 0.0f;         // sondukten beri (parazit yukselsin)
	float SenkronKalan = 0.0f;
};

/**
 * Guvenlik odasi kamera agi.
 *
 * - 'GVN_CAM_xx' etiketli CameraActor'lar kanal, 'GVN_EKRAN_xx' etiketli aktorler
 *   (UV'si 0-1 plane, materyali MI_CctvCrt) onlarin ekranidir; xx ayni olan eslesir.
 * - Bir kanal YALNIZCA hedef (kiz) kameranin goruntusunde TAMAMEN gorunuyorsa ve
 *   mesafe esik icindeyse yakalama yapar. Digerlerinde render YOK, ekran parazit.
 * - Mesafe histerezisli: AcmaMesafesi icinde acilir, KapanmaMesafesi disinda kapanir.
 * - Ayni anda en fazla MaksAktif kanal yakalar (en yakin olanlar).
 */
UCLASS()
class MYPROJECT2_API AGuvenlikKameraAgi : public AActor
{
	GENERATED_BODY()

public:
	AGuvenlikKameraAgi();

	virtual void Tick(float DeltaTime) override;

	// --- eslesme ---
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guvenlik|Eslesme")
	FName KameraEtiketOneki = TEXT("GVN_CAM_");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guvenlik|Eslesme")
	FName EkranEtiketOneki = TEXT("GVN_EKRAN_");

	// --- hedef ---
	/** Hedef karakterin sinif adinda gecen parca (kiz Blueprint'i: 'yurume'). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guvenlik|Hedef")
	FString HedefSinifParcasi = TEXT("yurume");

	/** Kiz bulunamazsa/gizliyse oyuncuyu hedef al (kamera testi icin). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guvenlik|Hedef")
	bool bKizYoksaOyuncuyuHedefAl = true;

	/** Her zaman oyuncuyu hedef al (yalniz test). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guvenlik|Hedef")
	bool bHerZamanOyuncuyuHedefAl = false;

	// --- acilma kurallari ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guvenlik|Kurallar")
	float AcmaMesafesi = 1500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guvenlik|Kurallar")
	float KapanmaMesafesi = 1900.0f;

	/** Hedef tam gorunmez olunca kanal bu kadar sn sonra kapanir (titremeyi onler). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guvenlik|Kurallar")
	float KapanmaGecikmesiSn = 0.6f;

	/** Gorus konisinin kenarindan pay: 0.9 = kenara %10 kala 'tam gorunur' sayilir. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guvenlik|Kurallar", meta = (ClampMin = "0.5", ClampMax = "1.0"))
	float KoniPayi = 0.9f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guvenlik|Kurallar", meta = (ClampMin = "1", ClampMax = "10"))
	int32 MaksAktif = 2;

	/** Algilama saniyede kac kez (yakalamadan bagimsiz, ucuz hesap). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guvenlik|Kurallar", meta = (ClampMin = "2.0", ClampMax = "30.0"))
	float AlgilamaHzi = 10.0f;

	// --- yakalama ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guvenlik|Yakalama", meta = (ClampMin = "1.0", ClampMax = "30.0"))
	float YakalamaFps = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guvenlik|Yakalama", meta = (ClampMin = "64", ClampMax = "1280"))
	int32 CozunurlukX = 640;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guvenlik|Yakalama", meta = (ClampMin = "64", ClampMax = "720"))
	int32 CozunurlukY = 360;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guvenlik|Yakalama")
	float UzakKirpma = 3500.0f;

	// --- IR ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guvenlik|IR")
	bool bIRIsigi = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guvenlik|IR")
	float IRSiddeti = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guvenlik|IR")
	float IRMenzili = 2400.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guvenlik|IR")
	float IRAcisi = 80.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guvenlik|IR")
	FLinearColor IRRengi = FLinearColor(0.75f, 0.85f, 1.0f, 1.0f);

	// --- ekran efekti ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guvenlik|Ekran")
	float TabanParazit = 0.06f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guvenlik|Ekran")
	float SenkronSuresiSn = 0.35f;

	/** Kanal sonunca goruntu bu surede paraziti yukseltip sonuyor. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guvenlik|Ekran")
	float SonmeSuresiSn = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guvenlik|Ekran")
	bool bKanalYazisi = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guvenlik|Ekran")
	FString KanalYazisiOneki = TEXT("CAM ");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guvenlik|Ekran")
	float KanalYazisiOlcegi = 2.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guvenlik|Ekran")
	FName ParamGoruntu = TEXT("Goruntu");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guvenlik|Ekran")
	FName ParamParazit = TEXT("Parazit");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guvenlik|Ekran")
	FName ParamSenkron = TEXT("Senkron");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guvenlik|Ekran")
	FName ParamKanal = TEXT("Kanal");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guvenlik|Ekran")
	FName ParamAcik = TEXT("Acik");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guvenlik|Hata Ayiklama")
	bool bLogla = true;

	/** Su an yakalayan kanal sayisi (profil/hata ayiklama icin). */
	UFUNCTION(BlueprintPure, Category = "Guvenlik")
	int32 AktifKanalSayisi() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Sebep) override;

private:
	UPROPERTY() TArray<FGuvenlikKanal> Kanallar;
	UPROPERTY() TObjectPtr<UFont> OsdFontu = nullptr;

	TWeakObjectPtr<ACharacter> Hedef;
	float HedefAramaZamani = 0.0f;
	float AlgilamaBirikimi = 0.0f;
	float YakalamaBirikimi = 0.0f;
	int32 SiradakiKanal = -1;   // sıralı (round-robin) yakalama

	void KanallariKur();
	void YakalayiciyiKur(FGuvenlikKanal& K);
	ACharacter* HedefiBul();
	void Algila(float Dt);
	bool HedefTamGorunuyor(const FGuvenlikKanal& K, const ACharacter* H, float& OutMesafe) const;
	void Yakala(FGuvenlikKanal& K, int32 Indeks);
	void EkranParametreleri(FGuvenlikKanal& K, int32 Indeks, float Dt);

public:
	/** Sürpriz (güvenlik): rastgele bir kanal birkaç saniye parazitlenip yanıp söner (kamerada bir şey var hissi). */
	void SurprizBaslat(float Sure = 3.0f);
private:
	float SurprizKalan = 0.f;
	int32 SurprizKanal = 0;
	void KanalAktifle(FGuvenlikKanal& K, int32 Indeks, bool bAc);
};
