#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "TestRehberi.generated.h"

class AKarakolDava;
class APawn;
class APlayerController;
class SRehberEkrani;

/**
 * Yalnız EDİTÖRDE: testçiye sıradaki adımı söyler ("şuraya git, şunu al, şuraya as").
 * Eşyalar her oyunda rastgele dağıldığı için çözüm sırası canlı hesaplanır (elde olan anahtarlar + yerdekiler).
 * Karakol'da davayı baştan sona, görevi olmayan yeni haritalarda oda gezisini anlatır. mahzen.TestRehberi 0 kapatır, Home gizler.
 */
UCLASS()
class MYPROJECT2_API UTestRehberi : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Deinitialize() override;
	virtual void Tick(float Dt) override;
	virtual TStatId GetStatId() const override;

	/** Test: oyuncuyu sıradaki hedefin yanına koyar ve ona baktırır. */
	void HedefeAtla();

private:
	struct FAdim
	{
		FString Is;         // büyük satır
		FString Beklenen;   // olunca ne görülmeli
		FVector Yer = FVector::ZeroVector;
		int32 Bolge = INDEX_NONE;
		bool bHedef = false;
	};
	bool Hesapla(APlayerController* PC, APawn* P, FAdim& Out);
	bool KapiGecilir(int32 KapiNo, const TSet<FString>& Elde) const;
	void Isaretle(APlayerController* PC, APawn* P);
	void Kapat();

	FAdim Adim;
	FString SonIs;
	FString Durak;           // ara durak açıklaması
	FVector Isaret = FVector::ZeroVector;
	float Uzaklik = 0.f;
	int32 BaslangicBolge = INDEX_NONE;
	int32 AdimNo = 0;
	float Sayac = 0.f;
	bool bGizli = false;
	bool bTusBasili = false;
	TSet<FString> Gezilen;
	TSet<FString> Elde;
	TSharedPtr<SRehberEkrani> Ekran;
};
