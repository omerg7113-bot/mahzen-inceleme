#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DisMekanYonetici.generated.h"

class UHierarchicalInstancedStaticMeshComponent;
class UExponentialHeightFogComponent;
class ULocalLightComponent;
class UAudioComponent;
class USoundBase;
class SWidget;
class STextBlock;

/** Dış mekân girişinin aşaması (sunucu yönetir, herkese kopyalanır). */
UENUM()
enum class EDisAsama : uint8
{
	Karar,        // henüz karar verilmedi (menü / açılış)
	AnahtarAra,   // oyuncular bahçede, evin anahtarı aranıyor
	AnahtarVar,   // anahtar alındı, ön kapıya gidilecek
	KapiAcik,     // kapı açık, herkesin girmesi bekleniyor
	Kapandi,      // kapı arkadan çarptı, kız henüz serbest değil
	Bitti         // normal oyun
};

/**
 * Oyunun bahçede başlaması: oyuncuları dışarı alır, anahtar-kapı akışını yürütür, herkes içeri
 * girince kapıyı çarpar ve bir süre sonra kızı serbest bırakır. Haritadaki "DM_*" etiketli
 * aktörleri (kapı kanatları, anahtar, salıncak, penceredeki siluet) her makinede yerel canlandırır.
 */
UCLASS()
class MYPROJECT2_API ADisMekanYonetici : public AActor
{
	GENERATED_BODY()

public:
	ADisMekanYonetici();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Sebep) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Bu dünyada giriş sekansı sürüyor mu (kız, mod, ses ve halüsinasyon sistemleri bekler). */
	static bool Bekliyor(const UWorld* W);

	/** Bu piyon şu an salıncakta mı oturuyor (beden oturma pozu için). */
	static bool SalincaktaMi(const APawn* P);

	/** Sunucu: salıncak komutu (1 = otur, 2 = kalk, 3 = hız ver). Oyuncunun etkileşim bileşeni çağırır. */
	void SalincakKomut(APawn* P, uint8 Komut);
	static ADisMekanYonetici* Bul(const UWorld* W);
	/** 0 karar, 1 anahtar ara, 2 anahtar var, 3 kapı açık, 4 kapı çarptı, 5 bitti. */
	uint8 AsamaNo() const { return static_cast<uint8>(Asama); }
	/** Bu turda anahtarın olduğu yerin sırası (rehber köpek için). */
	int32 AnahtarNo() const { return AnahtarSirasi; }
	/** Bu turda anahtarın dünya konumu. */
	FVector AnahtarYeri() const { return AnahtarNoktalari.IsValidIndex(AnahtarSirasi) ? AnahtarNoktalari[AnahtarSirasi] : FVector::ZeroVector; }
	/** Yerel ekranda kısa bir alt yazı (köpek vb. olayları anlatır). */
	void Soyle(const FString& Yazi, float Sure) { EkYazi = Yazi; EkSure = Sure; }

	/** Editörde: orman, ot, taş ve çit örneklerini yeniden dizer. */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Dis Mekan")
	void Uret();

	UPROPERTY(EditAnywhere, Category = "Dis Mekan") TArray<FVector> BaslangicNoktalari;
	UPROPERTY(EditAnywhere, Category = "Dis Mekan") TArray<FVector> AnahtarNoktalari;
	UPROPERTY(EditAnywhere, Category = "Dis Mekan") float KizBeklemeSn = 45.f;
	UPROPERTY(EditAnywhere, Category = "Dis Mekan") float DisSisYogunlugu = 0.016f;
	UPROPERTY(EditAnywhere, Category = "Dis Mekan") FLinearColor DisSisRengi = FLinearColor(0.006f, 0.011f, 0.024f);

	UPROPERTY(VisibleAnywhere, Category = "Dis Mekan") UHierarchicalInstancedStaticMeshComponent* Cam1;
	UPROPERTY(VisibleAnywhere, Category = "Dis Mekan") UHierarchicalInstancedStaticMeshComponent* Cam2;
	UPROPERTY(VisibleAnywhere, Category = "Dis Mekan") UHierarchicalInstancedStaticMeshComponent* Otlar;
	UPROPERTY(VisibleAnywhere, Category = "Dis Mekan") UHierarchicalInstancedStaticMeshComponent* Taslar;
	UPROPERTY(VisibleAnywhere, Category = "Dis Mekan") UHierarchicalInstancedStaticMeshComponent* Citler;
	UPROPERTY(VisibleAnywhere, Category = "Dis Mekan") UHierarchicalInstancedStaticMeshComponent* Cakillar;

private:
	UPROPERTY(ReplicatedUsing = OnRep_Asama) EDisAsama Asama = EDisAsama::Karar;
	UPROPERTY(Replicated) int32 AnahtarSirasi = 0;
	/** Kapandi aşamasında: herkes mahzenden hole çıktı mı. */
	UPROPERTY(ReplicatedUsing = OnRep_Ustte) bool bUstte = false;
	UFUNCTION() void OnRep_Ustte();

	void KapaklarTick(float Dt);
	void MahzenTick(float Dt, APlayerController* PC);
	float IlkUstSure = -1.f;
	float UstteSure = 0.f;
	float KapakAci = 0.f;
	int32 Istasyon = -1;
	int32 IstasyonSatiri = 0;
	float IstasyonSure = 0.f;
	UPROPERTY(Replicated) APawn* Oturan = nullptr;
	UPROPERTY(Replicated) float SalGenlikAg = 0.f;
	UPROPERTY(Replicated) float SalBaslangic = 0.f;

	void SalincakTick(float Dt, APlayerController* PC);
	void SalincakKonumla(float Dt);
	float SunucuZamani() const;
	TWeakObjectPtr<APawn> YerelOturan;
	float SalGenlikYerel = 3.f;
	float ItmeBekleme = 0.f;
	float SalOnceCos = 1.f;
	FString SalYazi;
	FString EkYazi;
	float EkSure = 0.f;

	UFUNCTION() void OnRep_Asama();
	void AsamaAyarla(EDisAsama Yeni);

	void SunucuTick(float Dt);
	void YerelTick(float Dt);
	void KiziDondur(bool bDondur);
	void Oyuncular(TArray<APawn*>& Out) const;
	AActor* Etiketli(FName Etiket);
	void ArayuzKur();
	void ArayuzSil();
	void ArayuzGuncelle(float Dt);

	UPROPERTY() USoundBase* SesAnahtar = nullptr;
	UPROPERTY() USoundBase* SesGicirti = nullptr;
	UPROPERTY() USoundBase* SesCarpma = nullptr;
	UPROPERTY() USoundBase* SesRuzgar = nullptr;
	UPROPERTY() UAudioComponent* Ruzgar = nullptr;

	TMap<FName, TWeakObjectPtr<AActor>> EtiketOnbellek;
	TSet<TWeakObjectPtr<APlayerController>> Isinlananlar;
	struct FKizKaydi { TWeakObjectPtr<AActor> Kiz; bool bGizliydi = false; };
	TArray<FKizKaydi> Kizlar;

	TWeakObjectPtr<UExponentialHeightFogComponent> Sis;
	float SisAsilYogunluk = 0.f;
	FLinearColor SisAsilRenk = FLinearColor::Black;
	float DisKarisim = 0.f;
	float SisAsilSonum = 1.f;
	FColor SisAsilAlbedo = FColor::White;
	bool bYerelSisKapali = false;

	bool bKayittan = false;
	double Dogus = 0.0;
	float IcerideSure = 0.f;
	float IlkGirisSure = -1.f;
	float KapandiSure = 0.f;
	float KapiAci = 0.f;
	float BahceAci = 0.f;
	float AsamaSuresi = 0.f;
	float SiluetSure = -1.f;
	float Gecen = 0.f;
	float SalincakGenlik = 3.f;
	TWeakObjectPtr<ULocalLightComponent> PencereIsigi;
	float PencereTaban = -1.f;

	TSharedPtr<SWidget> Arayuz;
	TSharedPtr<STextBlock> AltYazi;
	TSharedPtr<STextBlock> Hedef;
};
