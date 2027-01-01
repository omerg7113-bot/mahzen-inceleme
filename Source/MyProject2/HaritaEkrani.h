#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Components/Widget.h"
#include "HaritaEkrani.generated.h"

class SWidget;
class UMahzenHaritaAltSistemi;

/**
 * Kat planı haritası. M tuşu açar/kapatır; oyuncunun bulunduğu katın planını
 * gerçek oyun ölçüsüyle (1 ızgara hücresi = 50 cm) çizer, oyuncuyu mavi nokta ile gösterir.
 *
 * Plan, `UMahzenHaritaAltSistemi`'nin oyun başında taradığı ızgaradan çıkar: duvar/eşya
 * hücreleri dolu, geçilebilir hücreler boş; zemini olmayan hücreler (bina dışı) çizilmez.
 * Yön: haritanın ÜSTÜ dünya X'in küçük tarafı, SAĞI dünya Y'nin küçük tarafı.
 * Yani sağ-alt Lavabo, sol-alt Çocuk Odası, sağ-üst Depo, sol-üst Mutfak.
 */
UCLASS()
class MYPROJECT2_API UHaritaEkraniAltSistemi : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UHaritaEkraniAltSistemi, STATGROUP_Tickables); }

	/** Haritayı açar/kapatır. */
	void Degistir();
	bool Acik() const { return Pencere.IsValid(); }

private:
	void Kapat();

	TSharedPtr<SWidget> Pencere;

	// Duvar taraması ağır (onbinlerce çarpışma sorgusu): oyun başında bir kez, önbelleğe alınır.
	bool bIsitildi = false;
	float OynanisSuresi = 0.f;
};

/** Bir odanın oyuncu açısından durumu. Liste, plan ve lejant aynı rengi ve simgeyi kullanır. */
enum class EPlanDurum : uint8 { Kilitli, Acik, Yapilacak, Lanetli };

/** Kodla çizilen çizgi simgeler (doku gerekmez, her çözünürlükte keskin). */
enum class EEnvanterSimge : uint8 { Kilit, Kapi, Alev, Anahtar, Unlem, Tik, Bos, Cakmak, Gaz, Pil, Siringa, Kalp };

struct FPlanOda
{
	FString Kimlik;                          // UKatPlaniWidget::OdaKimligi
	FString Ad;                              // "Mutfak"
	FString Kisa;                            // oda adının altındaki tek iki sözcük: "kilitli"
	EPlanDurum Durum = EPlanDurum::Kilitli;
};

FLinearColor PlanRengi(EPlanDurum D);
FLinearColor PlanZemini(EPlanDurum D);
EEnvanterSimge PlanSimgesi(EPlanDurum D);
void EnvanterSimgeCiz(class FSlateWindowElementList& Liste, int32 Katman, const struct FGeometry& Geo, const FVector2D& Merkez, float Boyut, EEnvanterSimge Simge, const FLinearColor& Renk);

/** Envanter ekranına gömülen kat planı: odalar durum rengine boyanır, seçili oda çerçevelenir, odaya tıklanabilir. */
UCLASS()
class MYPROJECT2_API UKatPlaniWidget : public UWidget
{
	GENERATED_BODY()

public:
	/** Kat 1 tabanlı; SeciliKimlik boşsa hiçbir oda işaretlenmez. */
	void Ayarla(int32 Kat, const FString& SeciliKimlik, const TArray<FPlanOda>& Odalar);
	void UzerindeAyarla(const FString& Kimlik);

	/** Ekran noktasındaki odanın kimliği; oda yoksa boş. */
	FString OdaBul(const FVector2D& EkranNoktasi) const;

	/** "1. Kat Çocuk Odası mührü" ve "1. Kat çocuk odası anahtarı" -> "1. kat çocuk odası" (Türkçe harfler dahil küçük harf). */
	static FString OdaKimligi(const FString& Ad);

	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	TSharedPtr<SWidget> Panel;
};
