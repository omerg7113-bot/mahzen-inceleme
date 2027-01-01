#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KarakolDava.generated.h"

class UBoxComponent;
class UFont;
class UStaticMesh;
class UStaticMeshComponent;
class UTextRenderComponent;
class SEtkilesimIpucu;

enum class EKarTur : uint8 { Esya, Kaset, Anahtar, Not, Kagit, Pil, ArabaAnahtari };

/** Karakolda toplanan tek bir şey. Dizideki sırası, alınanlar maskesindeki bitidir. */
struct FKarNesne
{
	EKarTur Tur = EKarTur::Pil;
	int32 Alt = 0;      // eşya 0-3, kaset 0-3, anahtar 0-7 dolap gözü / 8-10 ortada, not 0-4, kâğıt 0-3, pil 0-5
	int32 Oda = -1;
	FVector Yer = FVector::ZeroVector;
	float Yon = 0.f;
};

/** Bir oyunun bütün dağıtımı. Yalnız tohumdan hesaplanır; her makinede aynı çıkar. */
struct FKarDagitim
{
	static constexpr int32 ODA = 21, GOZ = 8, SERBEST = 3;
	TArray<FKarNesne> N;
	int32 IpucuOda[4] = { -1, -1, -1, -1 };   // kaset k'nın ipuçlu kaydı
	int32 UzucuOda[4] = { -1, -1, -1, -1 };   // kaset k'nın üzücü kaydı
	int32 EsyaOda[4] = { -1, -1, -1, -1 };
	int32 GozOda[8] = { -1, -1, -1, -1, -1, -1, -1, -1 };
	int32 SerbestOda[3] = { -1, -1, -1 };
	uint32 Kilitli = 0;                       // oda bitleri (garaj ayrı)

	bool Kur(UWorld* W, int32 Tohum);
	static const TCHAR* OdaAdi(int32 i);
	static int32 OdaBul(const FString& Ad);
	static int32 OdaNo(const FVector& K);
	/** Anahtarın açtığı oda. */
	int32 AnahtarOda(int32 Alt) const { return Alt < GOZ ? GozOda[Alt] : SerbestOda[Alt - GOZ]; }
};

struct FKarKapi { TWeakObjectPtr<AActor> Aktor; int32 A = -1; int32 B = -1; };   // -1 koridor

/** Testçiye ve otomatik sınamaya sıradaki iş. */
struct FKarAdim { int32 No = -1; FVector Yer = FVector::ZeroVector; FString Kisa, Is, Beklenen; };

/**
 * Karakol "Kayıp Çocuklar" (01.01.2027). Kızın sakladığı 5 not + 4 eşya + 4 bilgi kâğıdı aranır.
 * Ortadaki anahtarlar ilk iki kasete, kasetlerdeki saatler anahtar dolabının gözlerine, oradaki anahtarlar eşyalara ve kalan kasetlere götürür.
 * 4 eşya bavula girip bavul kapanınca garaj, 5 not bulununca araba anahtarı çıkar; 4 kâğıt nereye gidileceğini söyler.
 * Herkes arabaya binince karakol biter. Kararlar sunucudadır; bulunan her şey ekibin ortak malıdır.
 */
UCLASS()
class MYPROJECT2_API AKarakolDava : public AActor
{
	GENERATED_BODY()

public:
	AKarakolDava();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Sebep) override;
	virtual void Tick(float Dt) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** İş numaraları: 10 pano, 30 araba, 100+n nesneyi al, 200+g dolap gözü açıldı, 300 bavul, 320 üç yanlış şifre, 400 kaset izle (yerel). */
	static bool YerelTusla(APawn* Pawn);
	void SunucuKullan(APawn* Pawn, int32 No);

	UPROPERTY(EditAnywhere, Category = "Dava") TArray<TObjectPtr<UStaticMesh>> KanitMesh;   // eski kanıtlar; haritadaki kayıt bozulmasın diye duruyor
	UPROPERTY(EditAnywhere, Category = "Dava") TObjectPtr<UFont> YaziTipi;
	/** Arabanın ortası (dünya) ve yarı boyu. */
	UPROPERTY(EditAnywhere, Category = "Dava") FVector ArabaYeri = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, Category = "Dava") FVector ArabaYari = FVector(100.f, 230.f, 80.f);
	UPROPERTY(EditAnywhere, Category = "Dava") FString CikisAnahtari = TEXT("Garaj anahtarı");

	static AKarakolDava* Bul(const UWorld* W);
	/** Dağıtım hesaplandı mı (istemcide tohum gelince). */
	bool Hazir() const { return bHazir && Dag.N.Num() > 0; }
	const FKarDagitim& Dagitim() const { return Dag; }
	int32 AktifTohum() const { return Tohum; }
	bool Alindi(int32 i) const { return ((Alinan >> i) & 1) != 0; }
	bool Alindi(EKarTur T, int32 Alt) const;
	int32 Sayi(EKarTur T) const;
	bool GozAcik(int32 g) const { return ((AcikGoz >> g) & 1) != 0; }
	bool BavuldaMi(int32 i) const { return ((Kondu >> i) & 1) != 0; }
	bool BavulKapali() const { return bBavulKapali; }
	bool Bindi(const APawn* P) const { return Binenler.Contains(P); }
	bool Siradaki(const APawn* P, FKarAdim& Out) const;
	/** Yerel oyuncu adına sunucuya iş gönderir. */
	void Gonder(APawn* Pawn, int32 No);
	/** Anahtar durumuna göre girilebilen odalar (bit; 31 = koridor). Canli=true: kapıların gerçek kilitlerinden okur. */
	uint32 Girilebilen(bool bCanli) const;
	int32 NesneNo(EKarTur T, int32 Alt) const;

protected:
	UPROPERTY(Replicated) int32 Tohum = 0;
	UPROPERTY(Replicated) int64 Alinan = 0;
	UPROPERTY(Replicated) int32 AcikGoz = 0;
	UPROPERTY(Replicated) int32 Kondu = 0;
	UPROPERTY(Replicated) int32 Asilan = 0;      // panoda: bit 0-4 not, 5-8 kâğıt
	UPROPERTY(Replicated) bool bBavulKapali = false;
	UPROPERTY(Replicated) bool bHazir = false;
	UPROPERTY(Replicated) TArray<TObjectPtr<APawn>> Binenler;

	UFUNCTION(NetMulticast, Reliable) void MulticastMesaj(const FString& Metin, FLinearColor Renk);

private:
	void YerelKur();
	void KapilariUygula();
	bool OdaAcik(int32 Oda) const;
	bool ArabaHazir() const;
	void SunucuAdim(float Dt);
	void Goster(float Dt);
	void Sesler();
	void KizaBildir(const FVector& Konum, AActor* Kaynak) const;
	int32 Panolu() const;      // bulunan not ve kâğıtların pano bitleri
	FTransform NesneDurus(int32 i) const;
	int32 Tara(APlayerController* PC, APawn* Pawn, UPrimitiveComponent*& B, FVector& Hedef) const;
	FString EylemMetni(int32 No, const APawn* Pawn, FString& Isim) const;

	UPROPERTY() TObjectPtr<USceneComponent> Kok;
	UPROPERTY() TObjectPtr<UBoxComponent> PanoHedef;
	UPROPERTY() TObjectPtr<UBoxComponent> ArabaHedef;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Kagit[9];
	UPROPERTY() TObjectPtr<UTextRenderComponent> Yazi[9];
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Govde;
	UPROPERTY() TArray<TObjectPtr<APawn>> YerelBinen;

	FKarDagitim Dag;
	TArray<FKarKapi> Kapilar;
	int64 KapiAlinan = -1;
	bool bKapiGaraj = false;
	float KapiSayac = 0.f;

	int64 SesAlinan = 0;
	int32 SesGoz = 0, SesKondu = 0, SesAsilan = 0, SesBinen = 0;
	bool bSesKapali = false, bSesMotor = false, bSesBasladi = false;

	float Motor = -1.f;
	TSharedPtr<SEtkilesimIpucu> Ipucu;
};

/** Kızın hızına çarpan (davada ilerledikçe büyür; diğer haritalarda 1). */
extern float GKizDavaCarpani;
