#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "GameFramework/Info.h"
#include "EsyaEsitleyici.generated.h"

/** Haritadaki bir eşyanın (anahtar, kolye) sunucudaki durumu. */
USTRUCT()
struct FEsyaDurumu
{
	GENERATED_BODY()

	UPROPERTY() FName Ad;                      // aktör adı: harita aktörlerinde iki makinede aynı
	UPROPERTY() FVector_NetQuantize10 Konum;   // sunucudaki gerçek konum
	UPROPERTY() bool bVar = true;              // false = sunucuda yok oldu (toplandı)
};

/** Oyun sırasında doğan bir eşyanın (bırakılan anahtar, sarf eşyası) adı: aktör kendi çoğaltılır ama adı çoğaltılmıyordu. */
USTRUCT()
struct FEsyaIsim
{
	GENERATED_BODY()

	UPROPERTY() TObjectPtr<AActor> Aktor = nullptr;
	UPROPERTY() FString Isim;
};

/**
 * Anahtar / eşya konumlarını SUNUCUYA göre eşitler (co-op "anahtar bende var, arkadaşta yok" düzeltmesi).
 *
 * Sorun: anahtar dağıtımı (AAnahtarDagitici: FMath::Rand) ve bm_key'in kendi ışınlanması her
 * makinede AYRI rastgele yapılıyordu; anahtarlar host ve istemcide farklı odalarda duruyordu.
 * İstemci başka yerde gördüğü anahtarı alınca sunucu "çok uzak" diye reddediyordu.
 *
 * Çözüm: oyun başında sunucuda tek bir aktör doğar. Başlangıçtaki eşyaları izler, her saniye
 * (gerçek zamanlı) konum/varlık listesini istemcilere yayar. İstemci eşyaları ada göre bulup
 * sunucunun konumuna taşır, sunucuda yok olanları (toplananları) gizler.
 * Sonradan doğan eşyalar (bırakılan anahtarlar) zaten kendi replikasyonuyla gelir.
 */
UCLASS()
class MYPROJECT2_API AEsyaEsitleyici : public AInfo
{
	GENERATED_BODY()

public:
	AEsyaEsitleyici();

	/** Listen server'da, oyun kipinde, bir kez. */
	static void Baslat(UWorld* Dunya);

	/** Dünyadaki eşitleyici (tek oyunculuda yoktur). */
	static AEsyaEsitleyici* Bul(const UWorld* Dunya);

	/** Sunucu: kapının askısına buhurdan asıldı / alındı. */
	void AskiYaz(AActor* Kapi, bool bAsili);
	bool AskiAsiliMi(const AActor* Kapi) const { return AsiliKapilar.Contains(Kapi); }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Neden) override;

private:
	UPROPERTY(ReplicatedUsing = OnRep_Esyalar)
	TArray<FEsyaDurumu> Esyalar;

	UFUNCTION()
	void OnRep_Esyalar();

	/** Sonradan doğan eşyaların adları. */
	UPROPERTY(ReplicatedUsing = OnRep_Isimler)
	TArray<FEsyaIsim> Isimler;

	UFUNCTION()
	void OnRep_Isimler();

	/** Oyuncunun buhurdan astığı kapılar (yanınca da kalır, lanet alınınca çıkar). */
	UPROPERTY(Replicated)
	TArray<TObjectPtr<AActor>> AsiliKapilar;

	void SunucuIsimler();

	// Sunucu: başlangıçtaki eşyalar. İstemci: ada göre bulunan yerel kopyalar.
	TArray<TWeakObjectPtr<AActor>> Izlenenler;
	TMap<FName, TWeakObjectPtr<AActor>> YerelKopyalar;
	double SonYerelAramaZamani = -100.0;

	FTSTicker::FDelegateHandle TikTutamaci;
	bool Tikla(float DeltaTime);

	void SunucuGuncelle();
	void IstemciUygula();
};
