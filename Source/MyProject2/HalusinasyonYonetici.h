#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "HalusinasyonYonetici.generated.h"

class UHalusinasyonBileseni;

/**
 * Halüsinasyonların ZAMANLAYICISI — yalnız sunucuda (ya da tek oyunculuda) çalışır.
 *
 * Kural: oyuncu sayısından BAĞIMSIZ olarak her 200 sn'lik pencerede en çok 3 halüsinasyon.
 * Pencere başında 3 rastgele zaman seçilir; her zaman geldiğinde yaşayan oyunculardan biri RASTGELE seçilir
 * (aynı oyuncu üst üste 3 kez de seçilebilir) ve ona `ClientIste` gider. Oyuncu bileşeni "doğru anı"
 * (koridorda, karşıya bakarken) bekler ve sonucu `ServerSonuc` ile bildirir:
 *  - gösterildi  -> o hak kullanıldı;
 *  - olmadı (zaman aşımı) -> 1 sn sonra yine rastgele bir oyuncu denenir; pencere bitene kadar sürer.
 * Aynı anda yalnız tek istek açıktır.
 *
 * Ayarlar konsol değişkenleriyle: mahzen.halusinasyon.acik / .pencere / .hak / .ilk_gecikme
 */
UCLASS()
class MYPROJECT2_API UHalusinasyonYonetici : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Oyuncu bileşeninden gelen sonuç (sunucuda). */
	void SonucAl(int32 IstekNo, bool bBasarili);

	/** Test: sırayı beklemeden hemen rastgele bir oyuncuya istek gönderir (hakkı tüketmez). */
	void TestIstegi();

private:
	void YeniPencere(double Simdi);
	void IstekGonder(double Simdi, bool bHakTuketir);
	void AdaylariTopla(TArray<UHalusinasyonBileseni*>& Out) const;

	double Birikim = 0.0;
	bool bBasladi = false;
	double BaslamaZamani = 0.0;   // oyuncular ilk görüldüğünde + ilk gecikme

	bool bPencereVar = false;
	double PencereSonu = 0.0;
	TArray<double> Zamanlar;      // pencere içindeki hak zamanları (sıralı)
	int32 SiradakiHak = 0;

	bool bIstekAcik = false;
	bool bAcikIstekHakTuketir = true;
	int32 IstekSayaci = 0;
	int32 AcikIstekNo = 0;
	double IstekZamani = 0.0;
	double YenidenDenemeZamani = 0.0;
};
