#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Blueprint/UserWidget.h"
#include "Containers/Ticker.h"
#include "ZorlukHudGizleyici.generated.h"

/**
 * Zorluk seçim ekranı (`NewWidgetBlueprint`, seviye Blueprint'inden açılır) ekrandayken oyun HUD'ını gizler:
 * pil göstergesi (`UFenerPiliWidget`) ve "Q Aç: ..." etkileşim ipucu (`WBP_EtkilesimIpucu`). Ekran kapanınca
 * HUD eski görünürlüğüne döner.
 *
 * Neden alt sistem + çekirdek ticker: zorluk ekranının mantığı Blueprint grafiğinde (C++ `UMenuWidget` o widget'ın
 * ebeveyni DEĞİL). HUD widget'ları başka Blueprint'ler tarafından sonradan yaratılıp görünürlükleri sürekli yeniden
 * yazılıyor. Zorluk ekranında dünya zamanı donuk / oyun duraklatılmış olabileceği için dünya Tick'ine güvenilmez;
 * gerçek zamanlı çekirdek ticker (FTSTicker) her karede çalışır.
 *
 * Yalnız yerel görünüm; replikasyon/RPC yok. Kapatmak: `mahzen.ZorlukHudGizle 0`.
 */
UCLASS()
class MYPROJECT2_API UZorlukHudGizleyici : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	bool Guncelle(float DeltaTime);
	void Tara(bool& bZorlukEkraniVar);
	void Geri();
	void YasakliEkraniKaldir();   // zorluk seçildikten sonra ekran bir daha çıkarsa söker + zamanı/girdiyi geri verir

	/** Bu dünyada zorluk gerçekten seçildi (ekran kapandığı an zaman akıyordu). Bundan sonra ekran ASLA gösterilmez. */
	bool bSecildi = false;
	/** Ekran, dünya donukken (dilation<0.5) görüldü: seçim bekleniyor. Sonra zaman akarsa seçim yapılmış demektir. */
	bool bGordu = false;

	FTSTicker::FDelegateHandle TickerTutamaci;
	TMap<TWeakObjectPtr<UUserWidget>, ESlateVisibility> Gizlenen;
	double SonTaramaZamani = 0.0;
	bool bEkranVardi = false;
};
