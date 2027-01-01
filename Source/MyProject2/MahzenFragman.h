#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Blueprint/UserWidget.h"
#include "Containers/Ticker.h"
#include "MahzenFragman.generated.h"

/** `mahzen.FragmanModu 1` açıkken true. Shipping'de HER ZAMAN false (komut bile yok). Diğer sistemler (ModAtmosferi) bunu okur. */
MYPROJECT2_API bool MahzenFragmanAktif();

/**
 * Fragman / ekran görüntüsü modu (yalnız non-shipping; Shipping'de alt sistem hiç yaratılmaz).
 *
 * `mahzen.FragmanModu 1`:
 *  - HUD gizli: pil göstergesi, "Q Aç: ..." ipucu (UZorlukHudGizleyici kalıbı), mod başlığı (ModAtmosferi bu bayrağı okur).
 *  - Pozlama sabit (`mahzen.Pozlama 1`).
 *  - Titreme/sarsıntı kapalı: `mahzen.JsSarsintiCarpani 0`, `mahzen.FenerPilTitreme 0`, `mahzen.FenerKizTitreme 0`,
 *    ModAtmosferi kamera titremesi (bayrak). Jumpscare FLAŞLARI (`FlasAzalt`) bilerek AÇIK KALIR.
 *  - Mikrofon algılama, jumpscare döngüsü, debug yazıları kapalı.
 * `mahzen.FragmanModu 0`: tüm CVar'lar kaydedilen değerlere döner, HUD geri gelir.
 *
 * Yalnız yerel; replikasyon/RPC yok. Not: açarken/kapatırken CVar'lar konsol önceliğiyle yazılır; bu oturumda ayarlar menüsünden
 * değişiklik gerekiyorsa oyunu yeniden başlat (test aracı).
 */
UCLASS()
class MYPROJECT2_API UMahzenFragman : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	bool Guncelle(float DeltaTime);
	void Ac();
	void Kapat();
	void HudTara();
	void HudGeri();

	FTSTicker::FDelegateHandle TickerTutamaci;
	TMap<FString, FString> EskiDegerler;
	TMap<TWeakObjectPtr<UUserWidget>, ESlateVisibility> Gizlenen;
	double SonTaramaZamani = 0.0;
	bool bAcik = false;
};
