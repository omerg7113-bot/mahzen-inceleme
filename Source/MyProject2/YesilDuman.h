#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "YesilDuman.generated.h"

class UInstancedStaticMeshComponent;

/**
 * "Yeşil Duman": duman tüpü patlayınca çıkan yoğun, nane yeşili duman. SADECE GÖRÜNTÜ efekti.
 * Ağ eşitlemesi yok (RPC/replikasyon yok): her makinede yerelde görünür, oyun işleyişine dokunmaz.
 *
 * Yapı: kameraya dönük yumuşak sprite'lar (UInstancedStaticMeshComponent, düzlem mesh), CPU'da simüle edilir.
 * Zaman akışı ~27 sn'lik referans süreye göre kurulu; "Sure" ayarı bunu ölçekler.
 * Materyal: /Game/Lanet/M_YesilDuman (Tools/YesilDuman/materyal_kur.py ile üretilir).
 *
 * Test: `mahzen.YesilDuman [Boyut] [Sure]` — bakış yönünün 2 m önünde dumanı başlatır.
 */
UCLASS()
class MYPROJECT2_API AYesilDuman : public AActor
{
	GENERATED_BODY()

public:
	AYesilDuman();

	/** Toplam süre (sn). Zaman akışı bu süreye göre ölçeklenir. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "YesilDuman", meta = (ClampMin = "6.0"))
	float Sure = 27.f;

	/** Boyut çarpanı (1.0 = ~5-6 m bulut). Küçük odalar için 0.6-0.7. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "YesilDuman", meta = (ClampMin = "0.2", ClampMax = "3.0"))
	float Boyut = 1.f;

	/** Kendi kendine parlama (0 = yalnız ışıkla görünür). Varsayılan düşük. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "YesilDuman", meta = (ClampMin = "0.0", ClampMax = "3.0"))
	float Parlama = 0.3f;

	/** Rüzgar yönü (yatay). Sonda bulut bu yöne dağılır. Varsayılan: sağa. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "YesilDuman")
	FVector RuzgarYonu = FVector(0.f, 1.f, 0.f);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	struct FPuf
	{
		FVector Konum = FVector::ZeroVector;
		FVector Hiz = FVector::ZeroVector;
		float Yas = 0.f;
		float Omur = 0.f;      // 0 = ölü
		float R0 = 22.f;       // doğarkenki yarıçap
		float Buyume = 3.f;    // ömür boyu büyüme çarpanı (2.5-4)
		float Roll = 0.f;
		float Donme = 0.f;     // roll hızı (derece/sn)
		float Tohum = 0.f;     // türbülans için bulut başına kayma
		bool bDis = false;     // kapının DIŞ yüzünde, eşikte biriken alçak sızıntı (kapı altı sızıntı modu)
		bool bDuvar = false;   // dış yüzde duvarlara tırmanan sis: kapının iki yanındaki duvarları (neredeyse tavana kadar) kaplar
	};

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Sprite;

	TArray<FPuf> Puflar;
	float Zaman = 0.f;
	float Birikim = 0.f;
	int32 Havuz = 520;
	bool bHazir = false;
	FVector Orijin = FVector::ZeroVector;
};
