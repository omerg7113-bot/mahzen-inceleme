#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "YesilSis.generated.h"

class UInstancedStaticMeshComponent;

/**
 * YEŞİL SİS (16.12): yukarıdan sarkan yoğun limon yeşili sis, seyrelip zeminde KALICI duran ince sis.
 * Yalnız görüntü: replikasyon yok, RPC yok, kayıt sistemine ve oyun mantığına dokunmaz; her makinede yerelde çizilir.
 *
 * Zaman akışı (Geliş Süresi 16 sn iken; süre değişirse orantılı ölçeklenir):
 *   0-2 sn  : neredeyse hiçbir şey, çok hafif kıpırtı
 *   2-4 sn  : tavandan ilk kalın kütle sarkar
 *   4-8 sn  : en yoğun ve en parlak an
 *   8-12 sn : sis aşağı çöker, ipliksi ve kıvrımlı olur
 *   12-16 sn: yoğunluk hızla düşer, zemine yakın çöker
 *   16 sn + : KALICI HAL, zirvenin ~%15'i, bel hizasına kadar ince sönük sis; kendiliğinden ASLA bitmez.
 * Kalkması: yalnız `mahzen.SisTemizle` (3-5 sn'de şeffaflaşıp kapanır). Parçacık havuzu sabittir, bellek şişmez.
 * Materyal: /Game/Lanet/M_YesilDuman (ortak, prosedürel ipliksi duman); renkler burada limon yeşili olarak verilir.
 * Test komutları: mahzen.SisBaslat, mahzen.SisTemizle, mahzen.SisDurum.
 */
UCLASS(Blueprintable)
class MYPROJECT2_API AYesilSis : public AActor
{
	GENERATED_BODY()

public:
	AYesilSis();

	/** Sis kutusunun boyutu (yarıçap/yükseklik çarpanı). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Yesil Sis", meta = (ClampMin = "0.2", ClampMax = "5.0"))
	float Boyut = 1.f;

	/** Genel yoğunluk çarpanı (opaklık). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Yesil Sis", meta = (ClampMin = "0.0", ClampMax = "3.0"))
	float Yogunluk = 1.f;

	/** Kendi kendine ışık verme (karanlıkta parlaması). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Yesil Sis", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float Parlama = 0.5f;

	/** Açıksa oyun başlar başlamaz efekt doğrudan kalıcı hâlde (16. saniyedeki hâl) başlar, giriş animasyonu oynamaz. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Yesil Sis")
	bool bBaslangictaAcik = true;

	/** Giriş animasyonunun toplam süresi (sn). Varsayılan 16: 0-2 hiç, 2-4 sarkma, 4-8 zirve, 8-12 çökme, 12-16 seyrelme. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Yesil Sis", meta = (ClampMin = "4.0", ClampMax = "120.0"))
	float GelisSuresi = 16.f;

	/** Giriş animasyonuyla (bGiris) ya da doğrudan kalıcı hâlden başlatır. */
	void SisiBaslat(bool bGiris);

	/** Sisi yumuşakça (Sure sn) şeffaflaştırıp kapatır. */
	void SisiTemizle(float Sure = 4.f);

	/** Konsol komutuyla üretildiyse kapanınca kendini siler; sahneye yerleştirilmişse yalnız durur. */
	bool bKomutlaUretildi = false;

	bool SisAcikMi() const { return bAktif; }
	bool KalicidaMi() const { return bAktif && !bSonlaniyor && GecenSure >= GelisSuresi; }
	int32 AktifSayisi() const;
	int32 HavuzBoyutu() const { return Puflar.Num(); }
	float GecenSaniye() const { return GecenSure; }
	float SuAnkiYogunluk() const { return Yog; }

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	struct FPuf
	{
		FVector Konum = FVector::ZeroVector;
		FVector Hiz = FVector::ZeroVector;
		float Yas = 0.f;
		float Omur = 0.f;   // 0 = ölü
		float R0 = 80.f;
		float Roll = 0.f;
		float Donme = 0.f;
		float Tohum = 0.f;
	};

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UInstancedStaticMeshComponent> Sprite;

	TArray<FPuf> Puflar;
	float Zaman = 0.f;       // gürültü/hareket zamanı (hiç sıfırlanmaz)
	float GecenSure = 0.f;   // giriş zaman çizelgesi saati
	float Yog = 0.f;         // 0..1 anlık yoğunluk (zirve = 1)
	float SonlanmaT = 0.f;
	float SonlanmaSure = 4.f;
	float DogumBirikimi = 0.f;
	int32 NZirve = 450;
	int32 NKalici = 130;
	bool bAktif = false;
	bool bSonlaniyor = false;

	void PuflariTohumla();
	void HepsiniGizle();
	void Kapat();
	void YeniPuf(FPuf& P, float Tn, bool bRastgeleYas);
};
