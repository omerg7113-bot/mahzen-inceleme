#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CanSistemi.generated.h"

class SWidget;
class SBox;
class SBorder;
class STextBlock;

/**
 * Can çubuğu (15.12). Lanetli bir odanın koridora TAŞAN lanetine değdikçe can yavaş yavaş azalır (ULanetSistemi::TasmaSiddeti).
 * Sunucu hasarı hesaplar, `Can` çoğaltılır; yerel oyuncuda sol altta bir çubuk görünür (hasar alırken ya da can eksikken).
 * Can bitince mevcut ölüm akışı çalışır (UEtkilesimSunucu::OlumTamamlandi: ilk can aynı yerde yeniden doğar, son can ölüm).
 * Bileşeni ULanetSistemi sunucuda her oyuncu pawn'ına ekler (UCanBileseni::Sagla), blueprint'e dokunulmaz.
 *
 * Ayar (CVar, canlı): mahzen.Can.Hasar (sn başına, tam şiddette), mahzen.Can.Yenilenme, mahzen.Can.YenilenmeGecikme,
 * mahzen.Can.Bagisiklik (yeniden doğma sonrası, sn), mahzen.Can.Tani (konum/bölge/şiddet yazdırır).
 */
UCLASS()
class MYPROJECT2_API UCanBileseni : public UActorComponent
{
	GENERATED_BODY()

public:
	UCanBileseni();

	/** Sunucu: pawn'da can bileşeni yoksa oluşturur. */
	static UCanBileseni* Sagla(APawn* Pawn);

	static constexpr float MaksCan = 100.f;

	UPROPERTY(Replicated)
	float Can = MaksCan;

	/** Sunucu: canı doldurur ve kısa bağışıklık verir (yeniden doğma). */
	void Yenile();

	/** Sunucu: iyileştirme (panzehir vb.). */
	void Iyilestir(float Miktar);

	/** Sunucu: panzehir — can +60 ve 12 sn lanet taşmasına bağışıklık (taşmada içerken iyileşip hemen düşmesin). */
	void Panzehir();

	/** Yerel ekranda kısa, alt-orta bir bildirim yazısı (Sure sn sonra kalkar). */
	static void Bildirim(const FString& Metin, const FLinearColor& Renk, float Sure);

	/** Yerel ekranda kısa tam ekran renk parlaması (kullanma efekti, Sure sn'de söner). Yer tutucu: asıl animasyon sonra. */
	static void KullanEfekti(const FLinearColor& Renk, float Sure);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type Neden) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	void SunucuAdimi(float Dt);
	void YerelCubuk(float Dt);
	void CubukKur();
	void CubukKaldir();

	float TasmadaSure = 0.f;      // tasmada olmadan geçen süre (yenilenme gecikmesi)
	float Bagisiklik = 0.f;
	float SonSiddet = 0.f;        // yerel görsel için yumuşatılmış şiddet
	float GosterSayac = 0.f;

	TSharedPtr<SWidget> Kok;
	TSharedPtr<SBox> DolguKutu;
	TSharedPtr<SBorder> DolguRenk;
	TSharedPtr<SBorder> Sis;
	TSharedPtr<STextBlock> Etiket;
	TSharedPtr<SWidget> CubukKutu;
};
