#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Engine/HitResult.h"
#include "GorevSurprizleri.generated.h"

class AActor;
class APawn;
class AGorevYoneticisi;

/**
 * Görev sürprizleri (25.11): her oyunda 11 odadan 3-4'ü (tohumla, sunucuda) seçilir; seçilen odanın görevi bitince ya da
 * belirli bir olay olunca kısa bir korku/gerilim anı oynar. Seçim `surpriz.<oda>` bayrağı olarak yayılır, herkes aynı listeyi görür;
 * etkiler her makinede yerel (ses, sarsıntı, ışık, görsel) çalışır; yalnız mutfak dolaplarını açmak sunucuda yürür.
 *
 * Esinlenen kalıplar: Resident Evil (rahatladığın anda şok), P.T. (ceset, bebek), Amnesia (çıkışı kesen, arkandan gelen şeyler),
 * Dead Space (kovuktan çıkan şey), Outlast (kamera/batarya), Silent Hill (telsiz paraziti), Phasmophobia (ışık titremesi).
 *
 * Test: `mahzen.SurprizHepsi 1` (varsayılan GEÇİCİ 1: 11 odanın hepsi seçili), `mahzen.surpriz <oda>` anında oynatır, `mahzen.surpriz liste`.
 * Odalar: depo cocuk salon yatak kutuphane ofis guvenlik lavabo mutfak merdiven tapinak
 */
class UPrimitiveComponent;

UCLASS()
class MYPROJECT2_API UGorevSurprizleri : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Odanın sürprizini hemen oynatır (test / konsol). */
	void Calistir(const FString& Oda);

	/** Ceset jumpscare testi (`mahzen.CesetJumpscare`): görevi yapmadan, odada olma şartı aramadan en yakın oyuncuya saldırtır. Her çağrıda yeniden oynar. */
	void LavaboTestBaslat();

private:
	struct FGecikmeli { double Zaman; TFunction<void()> Is; };
	struct FIsik { TWeakObjectPtr<class ULightComponent> Isik; float Hedef = 0.f; };

	void Secim(AGorevYoneticisi* Y);
	void Tarama(AGorevYoneticisi* Y);
	void Sonra(float Sn, TFunction<void()> Is);

	// ortak etkiler
	void Ses(const TCHAR* Yol, float Seviye, float Perde = 1.f, bool bSiddetli = false, const FVector* Konum = nullptr);
	void Sarsinti(float Siddet, float Sure);
	void Karartma(float Sure);
	AActor* EtiketAktoru(const FString& Onek) const;

	// odaya özel
	void CesetAtilimi();
	void LavaboBaslat();
	void LavaboTick(double T, float Dt);
	void CesetIskeletHazirla();
	void RafDevir();
	void RafDagit();
	void RafSifirla();
	void RafSerbest();
	void RafCarpma();
	UFUNCTION()
	void RafCarpti(UPrimitiveComponent* HitComp, AActor* Other, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);
	void OrumcekFirlat();
	void MumlariSondur();

	bool bSecildi = false;
	bool bIlkTarama = false;
	TSet<FString> Tetiklendi;
	TArray<FGecikmeli> Bekleyenler;

	float SarsintiKalan = 0.f, SarsintiSure = 1.f, SarsintiSiddet = 0.f;

	TArray<FIsik> Karartilanlar;
	double KarartmaBitis = 0.0;

	TWeakObjectPtr<AActor> Ceset;
	FTransform CesetTaban;
	double CesetBaslangic = -100.0;
	// Lavabo sahnesi (26.11): gorev bitince ortulu ceset kimildar, doğrulur, atilir; oyuncu yere duser; 2 anahtar uzatilir; biri alinca ceset solar.
	bool bLavabo = false;
	double LavaboT0 = 0.0;
	bool bLavaboDusme = false, bLavaboAnahtar = false, bLavaboSolma = false;
	double LavaboSolmaT0 = 0.0;
	bool bCesetOrijinalVar = false;
	FTransform CesetOrijinal;
	bool bDusuyor = false;
	double DusmeT0 = 0.0;
	float UygulananDusme = 0.f;
	double LavaboTestBas = -1.0;   // test: oyuncuyu lavaboya koyma saati
	bool bLavaboKon1 = false, bLavaboKon2 = false;
	TWeakObjectPtr<AActor> KuvetPerdesi;   // kuvet perdesi: sahne baslayinca acilir (ceset gorunsun)
	FTransform PerdeOrijinal;
	FVector PerdeMerkez = FVector::ZeroVector, PerdeYari = FVector::ZeroVector;
	bool bPerdeVar = false;
	bool bIskeletli = false, bCesetIskeletHazir = false;
	int32 LavaboAnimAsama = 0;
	// 27.11: sahne kuvete BAKINCA baslar (Faz 0 = bekle, 1 = firlama/yuz yapismasi/kararma/dusme/anahtar)
	int32 LavaboFaz = 0;
	bool bLavaboVurus = false, bLavaboKarardi = false, bLavaboAcildi = false, bLavaboYerlesti = false;
	FVector LavaboYerlesme = FVector::ZeroVector;   // (eski, kullanilmiyor)
	float LavaboYerlesmeYaw = 0.f;
	// 27.11 ceset jumpscare: hedef oyuncu (odadaki en yakin), tek seferlik, sessizlik/ses sifirlama
	TWeakObjectPtr<APawn> LavaboHedef;
	bool bLavaboZorla = false, bLavaboBitti = false, bLavaboSessiz = false;
	void LavaboSesAc();
	void LavaboTemizle();
	double LavaboDusT0 = 0.0;
	float UygulananRoll = 0.f;
	FVector LavaboDonmusKonum = FVector::ZeroVector, LavaboYerAyak = FVector::ZeroVector;
	float LavaboYerYaw = 0.f;
	bool bLavaboFadeAktif = false, bLavaboHareketKilit = false;
	TWeakObjectPtr<class UCameraComponent> LavaboKamera;
	FVector KameraOrj = FVector::ZeroVector;
	TWeakObjectPtr<class UAudioComponent> LavaboNabiz;
	TWeakObjectPtr<AActor> LavaboRimIsik;
	UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> LavaboPPMat;
	TWeakObjectPtr<AActor> LavaboAnahtarAktor[2];
	FVector LavaboGidis = FVector::ZeroVector;   // atilma anindaki oyuncuya dogru yer degistirme

	TWeakObjectPtr<AActor> Raf;
	FVector RafBaslangic = FVector::ZeroVector, RafSon = FVector::ZeroVector;
	FRotator RafSonDonus = FRotator::ZeroRotator;
	FQuat RafTaban = FQuat::Identity;
	FVector RafSonPivot = FVector::ZeroVector;
	double RafZamani = -100.0;
	bool bRafCarpti = false;
	bool bRafEgil = false;
	double RafSonTok = -100.0;
};
