#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/ActorComponent.h"
#include "Radyo.generated.h"

class UStaticMeshComponent;
class UVOIPTalker;
class USoundAttenuation;
class APlayerState;

/**
 * Telsiz eşyası (20.12). Telsiz odasında 4 tane durur; yakından Q ile alınır (çantaya değil, oyuncunun telsiz bileşenine).
 * Konum: haritada "TelsizNoktasi" etiketli ATargetPoint'ler (URadyoBileseni::DunyaKur yerden/masadan ışınla oturtur).
 */
UCLASS()
class MYPROJECT2_API ARadyo : public AActor
{
	GENERATED_BODY()

public:
	ARadyo();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Govde;
};

/**
 * Oyuncu pawn'ındaki telsiz + ses sistemi (20.12). Sunucu bileşeni her pawn'a ekler (UCanBileseni gibi).
 *
 * Ses kuralı (her istemcide yerel uygulanır; VOIP paketleri zaten herkese gider):
 *  - Normal konuşma: yalnız yakındakiler duyar (mesafe sönümlemeli, 3B).
 *  - Telsiz: konuşan da dinleyen de telsiz taşıyorsa ve konuşan T tuşunu basılı tutuyorsa ses haritanın her yerinden, 2B gelir.
 *  - Telsizsiz oyuncu telsiz konuşmasını yalnız yakından duyar.
 *
 * Ayar (CVar): mahzen.Radyo.Mesafe (iç mesafe cm), mahzen.Radyo.Dusus (sönüm uzunluğu cm).
 */
UCLASS()
class MYPROJECT2_API URadyoBileseni : public UActorComponent
{
	GENERATED_BODY()

public:
	URadyoBileseni();

	/** Sunucu: pawn'da bileşen yoksa oluşturur. */
	static URadyoBileseni* Sagla(APawn* Pawn);

	/** Sunucu: dünyada bir kez, "TelsizNoktasi" etiketli noktalara telsiz yerleştirir. */
	static void DunyaKur(UWorld* Dunya);

	UPROPERTY(Replicated)
	bool bRadyoVar = false;

	/** Telsiz tuşu basılı (yalnız telsiz varken anlamlı). */
	UPROPERTY(Replicated)
	bool bTelsizBasili = false;

	virtual void TickComponent(float Dt, ELevelTick Tur, FActorComponentTickFunction* Fonk) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION(Server, Reliable)
	void ServerRadyoAl(ARadyo* Radyo);

	UFUNCTION(Server, Reliable)
	void ServerTelsizBasili(bool bBasili);

	void YerelGirdi();
	void SesGuncelle();
	void YakinRadyoIpucu();

	bool bGonderilen = false;
	bool bQBasiliOnce = false;
	float SesSayac = 0.f;

	UPROPERTY()
	TMap<TObjectPtr<APlayerState>, TObjectPtr<UVOIPTalker>> Konusmacilar;

	UPROPERTY()
	TObjectPtr<USoundAttenuation> Sonum;
};
