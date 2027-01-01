#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Templates/SharedPointer.h"
#include "UObject/ObjectKey.h"
#include "AudioCaptureCore.h"
#include <atomic>
#include "KizSesSistemi.generated.h"

class AMyCharacter;
class UAudioComponent;
class USoundBase;

/**
 * Kızın yakın sesleri ve "sessiz kal" sistemi. YEREL, replikasyonsuz, RPC'siz: her oyuncunun makinesi yalnız KENDİ durumunu izler.
 *
 * 1) KAHKAHA (yer belirleyici): kız oyuncunun `mahzen.KahkahaYaricap` (varsayılan 300 cm) çapı içindeyken kızın GERÇEK konumundan,
 *    kulaklıkta o yönden (binaural) aralıklı kahkaha duyulur. Yarıçap içinde kim varsa (her oyuncu kendi makinesinde) duyar.
 *
 * 2) SHUT UP (yalnız AGRESİF modda): oyuncu mikrofona 4 sn'den uzun süre konuşursa ya da çok yüksek sesle konuşursa, sağ ya da soldan
 *    ani, sert bir kız bağırışı ("SHUT UP!") ve ardından bir patlama duyar. Mikrofon YALNIZ Agresif modda açılır; ses KAYDEDİLMEZ,
 *    hiçbir yere GÖNDERİLMEZ, yalnız anlık ses şiddeti (dB) ölçülür. Ayarlardan kapatılabilir (`mahzen.MikAlgila`).
 *
 * Mod bilgisi kızın `GuncelModAdi` değişkeninden reflection ile okunur (AModAtmosferi ile aynı yol). İstemcide bu değişken
 * çoğaltılmıyorsa mod boş okunur ve SHUT UP o istemcide çalışmaz (güvenli başarısızlık, log'a yazılır).
 *
 * Ses varlıkları (Content/Audio/Kiz): Kahkaha_1..5, Sus_Bagir, Sus_Patlama. Eksikse sistem sessiz kalır (log'a yazar).
 *
 * Konsol: mahzen.Kahkaha, .KahkahaYaricap, .KahkahaSeviye | mahzen.MikAlgila, .MikHassasiyet, .SusKonusmaSn, .SusBeklemeSn,
 *         .SusSeviye, .SusPatlamaGecikme, .SusHerMod (test) | test: mahzen.KahkahaTest, mahzen.SusTest, mahzen.MikTest [sn].
 */
UCLASS()
class MYPROJECT2_API UKizSesSistemi : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** SHUT UP + patlamayı şimdi çalar (test ve Blueprint için). */
	void SusSesiCal();

	/** Bir kahkaha çalar: kız varsa onun konumundan, yoksa oyuncunun önünde-solunda 150 cm. Test için. */
	void KahkahaCal(bool bZorla);

	/** Kahkaha şu an çalıyor mu (ambiyans gibi diğer sesler üstüne binmesin diye). */
	bool KahkahaCaliyorMu() const;

	/** Mikrofonu `Saniye` boyunca açıp ölçümü log'a yazar (kalibrasyon; yalnız non-shipping komutundan çağrılır). */
	void MikTestBaslat(float Saniye);

	/** Ayarlardan gelen eşik (dBFS). 0..1 hassasiyetten türetilir: 0 = yalnız yüksek ses, 1 = fısıltı bile. */
	static float HassasiyettenEsikDb(float Hassasiyet);

	/** Tanı: sistemin o anki durumunu log'a yazar (mahzen.KizSesDurum, yalnız non-shipping komutundan). */
	void DurumYaz() const;

private:
	// Mikrofondan gelen anlık ses şiddeti; yakalama iş parçacığı yazar, oyun iş parçacığı okur.
	struct FMikOlcum
	{
		std::atomic<float> RmsDb{-100.f};
		std::atomic<int32> CerceveSayisi{0};
	};

	AMyCharacter* KizBul(const APawn* Oyuncu) const;
	bool ModAgresifMi(const AMyCharacter* Kiz) const;
	void KahkahaGuncelle(float Dt, APawn* Oyuncu, AMyCharacter* Kiz);
	void HaritaAmbiyansiGuncelle(float Dt, const AMyCharacter* Kiz);
	float AmbiyansKontrolBekle = 0.f;
	TMap<FObjectKey, float> AmbiyansSeviyeleri;   // bileşen -> son hedef seviye (geçişi yalnız değişince başlat)
	void MikGuncelle(float Dt, bool bAgresif, bool bAskida);
	bool MikAc();
	void MikKapat();
	USoundBase* SesYukle(const TCHAR* Ad) const;
	void SesleriYukle();

	// Sesler (Content/Audio/Kiz): GC tutsun diye UPROPERTY.
	UPROPERTY()
	TArray<TObjectPtr<USoundBase>> KahkahaSesleri;
	UPROPERTY()
	TObjectPtr<USoundBase> SusBagir;
	UPROPERTY()
	TObjectPtr<USoundBase> SusPatlama;
	bool bSeslerYuklendi = false;

	// --- kahkaha durumu ---
	float KahkahaBekle = 0.f;
	int32 SonKahkaha = INDEX_NONE;
	bool bKizYaricapta = false;
	TWeakObjectPtr<UAudioComponent> AktifKahkaha;

	// --- mikrofon / SHUT UP durumu ---
	TUniquePtr<Audio::FAudioCapture> Mik;
	TSharedRef<FMikOlcum, ESPMode::ThreadSafe> Olcum = MakeShared<FMikOlcum, ESPMode::ThreadSafe>();
	bool bModAktif = false;
	float ModGirisZamani = 0.f;
	float KonusmaSure = 0.f;
	float SessizSure = 0.f;
	float YuksekSure = 0.f;
	float SusSogumaKalan = 0.f;
	float MikYenidenDeneme = 0.f;
	float SonDb = -100.f;
	bool bSusSagda = false;
	bool bModUyariVerildi = false;
	float MikTestKalan = 0.f;
	float MikTestLog = 0.f;
	bool bMikTestiAciyor = false;
};
