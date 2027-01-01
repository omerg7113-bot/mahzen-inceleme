#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "LanetSistemi.generated.h"

class ALocalFogVolume;
class APointLight;
class APawn;

/** E tuşu: oyuncunun baktığı kapı askılığıyla etkileşim (buhurdanı as / yak / söndür). true = tuş tüketildi. */
MYPROJECT2_API bool LanetAskilikEtkilesim(APawn* Pawn);

/** Lanetin hapsedildiği (mühürlenen) bir oda. */
struct FLanetOda
{
	FString Ad;                 // "1. Kat Mutfak"
	FString MuhurAdi;           // "1. Kat Mutfak mührü"
	FBox Kutu = FBox(ForceInit);
	bool bLanetli = false;      // kapısı mühürlendi
	bool bZorla = false;        // mahzen.LanetTest ile elle açıldı
	float Oran = 0.f;           // 0 = temiz, 1 = sis tamamen doldu
	TWeakObjectPtr<ALocalFogVolume> Sis;
	TWeakObjectPtr<APointLight> Isik;

	// --- 15.12 taşma bölgesi: lanet duvarlardan koridora sızar, değdikçe can azalır ---
	int32 Kat = 0;                         // oda hangi katta (ızgara kat indeksi)
	TArray<FIntVector> Hucreler;           // odanın ızgara hücreleri (I, J, K)
	TArray<FVector> TasmaNokta;            // taşma duman noktaları (koridor hücre merkezi, zemin seviyesi)
	TArray<float> TasmaAgirlik;            // aynı sırayla şiddet (0..1)
	float TasmaOran = 0.f;                 // taşmanın yükselme durumu (0 = yok, 1 = tam)
	float SonTasmaD = -1.f;                // noktalar hangi CVar değerleriyle hesaplandı
	float SonTasmaPay = -1.f;
	float SonTasmaPlato = -1.f;
	TWeakObjectPtr<class ALanetTasmaDumani> TasmaDuman;
};

/**
 * Lanet görselleri (11.12 prototipi).
 *
 * Bir oda mühürlendiğinde içine hapsedilen lanet görünür hâle gelir:
 * oda soluk yeşil, yerden yükselen bir sisle dolar ve hafif yeşil bir
 * dolgu ışığı yanar. Mantık mühür sistemine DOKUNMAZ; yalnız kapıların
 * `bMuhurlenmis` + `GerekliMuhurAdi` durumunu okur. Odaların sınırları
 * UMahzenHaritaAltSistemi'nin bölge ızgarasından gelir.
 *
 * Ayarlar canlı: mahzen.Lanet.* CVar'ları. Test: mahzen.LanetTest <oda|hepsi|temizle>.
 */
UCLASS()
class MYPROJECT2_API ULanetSistemi : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Adında Parca geçen odaları elle lanetler/temizler. "hepsi" / "temizle" özel. Etkilenen oda sayısı. */
	int32 Zorla(const FString& Parca);

	void Dok() const;

	/**
	 * Konumun (koridorda) lanet taşma şiddeti: 0 = temiz, 1 = tam. Birden çok lanetli oda toplanır (en çok 1.5):
	 * koridorun iki yanında da lanetli oda varsa koridor baştan sona kaplanır, tek yanda yarısı.
	 */
	float TasmaSiddeti(const FVector& Konum) const;

	/** Tanı: konumun bölgesi, koridor mu, şiddet, lanetli oda sayısı (mahzen.Can.Tani). */
	FString TasmaTani(const FVector& Konum) const;

private:
	/** Lanetli odanın koridora taşma noktalarını (duman için) hesaplar; CVar değişince yeniden. */
	void TasmaNoktalariHesapla(FLanetOda& O);
	/** Taşma dumanını odanın durumuna göre kurar/besler/kaldırır (yalnız yerel görüntü). */
	void TasmaGuncelle(FLanetOda& O, float Dt);

	// Izgara kopyası (şiddet sorgusu için; Kur'da doldurulur)
	float GridAdim = 0.f;
	FVector2D GridKose = FVector2D::ZeroVector;
	int32 GridNX = 0;
	int32 GridNY = 0;
	TArray<float> GridKatZ;
	TSet<int32> KoridorBolgeler;

	void Kur();
	void Adim();
	void SalinimAdim();
	void KapilariOku();
	void Uygula(FLanetOda& O, bool bIlk);
	void Kaldir(FLanetOda& O);

	bool bKuruldu = false;
	int32 AdimSayaci = 0;
	TArray<FLanetOda> Odalar;
	TArray<TWeakObjectPtr<AActor>> Kapilar;
	FTimerHandle Zamanlayici;
};
