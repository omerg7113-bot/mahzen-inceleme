#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "IsikButcesi.generated.h"

class ULightComponent;

/**
 * Işık maliyetini sınırlar (kasma önlemi). İki katman:
 *
 * 1) ODA ELEME ("1 adım"): harita bölgelere (odalara) ayrılmış durumda
 *    (UMahzenHaritaAltSistemi). Oyuncunun bulunduğu bölge ve ona kapı / merdivenle
 *    bağlı komşu bölgeler dışındaki hareketli ışıklar tamamen KAPATILIR
 *    (SetVisibility). Komşu odalar açık kaldığı için kapı açılınca oda
 *    aydınlıktır. Bölge bilinmiyorsa (ızgara hazır değil / oyuncu ızgara dışı)
 *    eleme yapılmaz.
 * 2) GÖLGE BÜTÇESİ: açık kalanlar arasında kameraya en yakın `Maks` ışık ve
 *    `Menzil` içindekiler gölge atmaya devam eder.
 *
 * Asla bir ışığı özgün durumundan FAZLA açmaz: yalnız kendi kapattığını geri açar.
 * Oyuncuya bağlı ışıklar (el feneri) ve statik ışıklar atlanır.
 *
 * Konsol: `mahzen.IsikButcesi` (0 = kapalı), `.Maks`, `.Menzil`,
 * `mahzen.OdaEleme` (0 = oda elemesi kapalı), `mahzen.OdaEleme.Atlama` (kaç kapı ötesi).
 */
UCLASS()
class MYPROJECT2_API UIsikButcesi : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

private:
	struct FKayit
	{
		TWeakObjectPtr<ULightComponent> Isik;
		bool bOzgunGolge = false;
		bool bGolgeAcik = false;      // şu an bizim verdiğimiz gölge durumu
		// Golge acma/kapama gecisi: kisa bir siddet cokmesiyle (dip) golge degisimi maskelenir (pop-in olmasin).
		bool bFadeSurer = false;
		bool bFadeHedefGolge = false;
		bool bFadeGolgeUygulandi = false;
		float FadeZaman = 0.f;
		float FadeBaz = 0.f;          // gecis baslarkenki siddet (gecis sonunda aynen geri verilir)
		float SonDegisim = -100.f;    // son gecisin baslama zamani (dunya saniyesi): en az TutmaSuresi bekler
		bool bBiziKapattik = false;   // ışığı oda elemesi yüzünden biz kapattık
		int32 Bolge = INDEX_NONE;     // ışığın bulunduğu oda (bilinmiyorsa INDEX_NONE)
	};

	void IsiklariTara();
	void HepsiniEskiHaleGetir();
	void FadeIsle(float DeltaTime);

	TArray<FKayit> Kayitlar;
	float TaramaKalan = 0.f;
	float KararKalan = 0.f;
};
