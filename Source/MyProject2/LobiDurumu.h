#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/Info.h"
#include "LobiDurumu.generated.h"

class UButton;
class UTextBlock;
class ALobiDurumu;

UENUM()
enum class ELobiFaz : uint8
{
	Bekleme,           // host oda kodunu gösteriyor, oyuncular katılıyor
	ZorlukSeciliyor,   // host TAMAM'a bastı, zorluk ekranı host'ta
	Basladi            // zorluk seçildi, oyun akıyor
};

/**
 * Co-op ön salonu (lobi). Oda kuran (listen server) oyuncunun haritasında
 * oyun başında bir kez doğar ve herkese yansır.
 *
 *  - HOST: "ODA KODUN: XXXXX", "N kişi katıldı", TAMAM. TAMAM'a basınca ön salon
 *    kapanır ve altta bekleyen zorluk ekranı görünür (o ekran zaten yalnız
 *    sunucuda açılıyor ve zorluk seçilene kadar dünyayı donduruyor).
 *  - DİĞERLERİ: "Host'un başlatması bekleniyor", TAMAM'dan sonra "Host modu
 *    seçiyor". Host zorluğu seçip dünya tekrar akmaya başlayınca ekran kalkar.
 *
 * Tek oyunculu oyunda ve kayıttan devamda hiç doğmaz.
 */
UCLASS()
class MYPROJECT2_API ALobiDurumu : public AInfo
{
	GENERATED_BODY()

public:
	ALobiDurumu();

	/** Koşullar uygunsa (listen server, yeni oyun) ön salonu doğurur. Yalnız sunucuda. */
	static void Baslat(UWorld* Dunya);

	/** Host'un TAMAM düğmesi. */
	void TamamBasildi();

	/** Zorluk seçildi, oyun akıyor mu (oyuncu sayısı artık kesin). */
	bool OyunBasladiMi() const { return Faz == ELobiFaz::Basladi; }

	/** Bu makinede ön salon ekranı açık mı (girdi bekçisi imleci ezmesin). */
	static bool EkranAcikMi();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Neden) override;

private:
	UPROPERTY(Replicated)
	ELobiFaz Faz = ELobiFaz::Bekleme;

	UPROPERTY() TObjectPtr<class ULobiWidget> Ekran;

	FTSTicker::FDelegateHandle TikTutamaci;
	bool Tikla(float DeltaTime);

	void EkraniKur();
	void EkraniKapat();
	bool bYerelGirdiDegisti = false;
};

/** Ön salon ekranı; tamamen C++'ta kurulur (editörde widget yok). */
UCLASS()
class MYPROJECT2_API ULobiWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	bool bHost = false;
	TWeakObjectPtr<ALobiDurumu> Sahip;

	void Guncelle(ELobiFaz Faz, const FString& Kod, int32 ToplamOyuncu, bool bKuruluyor = false);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	UPROPERTY() TObjectPtr<UTextBlock> Baslik;
	UPROPERTY() TObjectPtr<UTextBlock> KodYazi;
	UPROPERTY() TObjectPtr<UTextBlock> Ipucu;
	UPROPERTY() TObjectPtr<UTextBlock> Sayi;
	UPROPERTY() TObjectPtr<UButton> BtnTamam;

	UFUNCTION() void TamamTikla();
};
