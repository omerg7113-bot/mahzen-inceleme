#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AmbiyansTesadufi.generated.h"

class USoundBase;
class USoundAttenuation;

/**
 * Tesadüfi, tek seferlik, 3B konumlu ambiyans sesleri (uzak kapı gıcırtısı, adım, fısıltı...).
 *
 * Haritaya BİR tane yerleştirilir (konumu önemsiz). Her yerel oyuncunun kendi makinesinde bağımsız çalışır;
 * replikasyon, RPC ve sunucu mantığı YOKTUR (yalnız yerel ses). Dedicated sunucuda hiçbir şey yapmaz.
 *
 * Her tetiklemede: [MinAralik, MaxAralik] sn rastgele bekler, sonra oyuncunun çevresinde [MinMesafe, MaxMesafe] cm
 * halkasında rastgele bir nokta seçer (mümkünse navmesh üzerinde, yani binanın içinde), listeden art arda aynı
 * olmayan bir ses çalar. Sesler Blueprint'te / editörde atanır (kodda sabit varlık yolu yok).
 *
 * Konsol: `mahzen.AmbiyansTesadufi` (0 = kapalı), `mahzen.AmbiyansSeviye` (genel çarpan),
 * `mahzen.AmbiyansTetikle` (test: hemen bir ses çal, yalnız non-shipping).
 */
UCLASS()
class MYPROJECT2_API AAmbiyansTesadufi : public AActor
{
	GENERATED_BODY()

public:
	AAmbiyansTesadufi();

	/** Çalınabilecek sesler. Boşsa hiçbir şey çalmaz. Her sesin Sound Class'ını (Ambiyans) kendi varlığında ata. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambiyans")
	TArray<TObjectPtr<USoundBase>> Sesler;

	/** Mesafe sönümü (Att_...). Boşsa ses varlığının kendi ayarı kullanılır. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambiyans")
	TObjectPtr<USoundAttenuation> Sonum;

	/** Ardışık sesler arası en az / en çok bekleme (sn). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambiyans", meta = (ClampMin = "1.0"))
	float MinAralik = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambiyans", meta = (ClampMin = "1.0"))
	float MaxAralik = 70.0f;

	/** Sesin çıkacağı konumun oyuncuya uzaklığı (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambiyans", meta = (ClampMin = "100.0"))
	float MinMesafe = 600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambiyans", meta = (ClampMin = "200.0"))
	float MaxMesafe = 2200.0f;

	/** Ses seviyesi çarpanı (0-1) ve perde aralığı. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambiyans", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Seviye = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambiyans", meta = (ClampMin = "0.5", ClampMax = "2.0"))
	float PerdeMin = 0.92f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambiyans", meta = (ClampMin = "0.5", ClampMax = "2.0"))
	float PerdeMax = 1.08f;

	/** Konumu navmesh üzerine oturtmayı dene (ses duvarın ardına/dışarıya düşmesin). Başarısız olursa ham nokta. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambiyans")
	bool bNavmeshUzerinde = true;

	/** Her çalınan sesi Output Log'a yazar (konum, mesafe, seviye). Oyuncunun pawn'ı yoksa (ölü/izleyici) ses çalmaz. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambiyans")
	bool bLogla = false;

	/** Takipçi modunda her tetiklemenin gerçekten ses çalma olasılığı (0-1). Hayalet: hiç, Agresif: her seferinde. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambiyans|Mod", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float TakipciOlasilik = 0.35f;

	/** Kız oyuncuya bu kadar yakınken (cm) ambiyans çalmaz: kahkaha/adım ile üst üste binmesin. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambiyans|Mod", meta = (ClampMin = "0.0"))
	float KizYakinSessizYaricap = 900.0f;

	/** Bir sesi şimdi çalar (test ve Blueprint için). Başarılıysa true. Yalnız yerel ekranda duyulur. */
	UFUNCTION(BlueprintCallable, Category = "Ambiyans")
	bool HemenCal();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Neden) override;

private:
	void Zamanla();
	void Tetiklendi();
	bool KonumSec(const FVector& Merkez, FVector& Cikti) const;
	/** Mod (Hayalet/Takipçi/Agresif) ve diğer seslerle çakışma kurallarına göre şimdi çalınabilir mi. */
	bool CalmaIzniVar() const;
	mutable float ModSeviyeCarpani = 1.0f;   // Hayalet'te kısık (CalmaIzniVar günceller)

	FTimerHandle Zamanlayici;
	int32 SonSes = INDEX_NONE;
};
