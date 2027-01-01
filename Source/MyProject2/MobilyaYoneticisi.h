#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MobilyaYoneticisi.generated.h"

class UStaticMeshComponent;
class SWidget;

/** Hareket biçimi: çekmece kayar, kapak menteşeden döner, kapak (sandık/kasa) arka kenardan yukarı kalkar. */
enum class EMobilyaTuru : uint8
{
	Cekmece,
	Kapak,
	Kapagi,
};

struct FMobilyaParca
{
	TWeakObjectPtr<AActor> Aktor;
	TWeakObjectPtr<UStaticMeshComponent> Bilesen;
	EMobilyaTuru Tur = EMobilyaTuru::Cekmece;

	FVector KapaliKonum = FVector::ZeroVector;
	FQuat KapaliDonus = FQuat::Identity;

	// Çekmece: kayma vektörü. Kapak/kapağı: dönme pivotu, ekseni ve açısı (radyan).
	FVector KaymaVektoru = FVector::ZeroVector;
	FVector Pivot = FVector::ZeroVector;
	FVector Eksen = FVector::UpVector;
	float Aci = 0.f;

	// Dışa (öne) bakan eksenin belirlenmesi: parça-yerel yatay 4 yön (+X,-X,+Y,-Y) için puan; aynı mesh'in
	// bütün örneklerinin puanı toplanıp oy çokluğuyla tek eksen seçilir (yana açılma hatasını önler).
	TWeakObjectPtr<AActor> Govde;
	FString MeshAdi;
	float EksenPuani[4] = { 0.f, 0.f, 0.f, 0.f };
	int32 OyEksen = -1;

	FBox DunyaKutusu = FBox(ForceInit);   // kapalıyken parçanın dünya sınırı (nişan alma için)
	float Oran = 0.f;                     // 0 kapalı .. 1 açık (anlık)
	bool bHedefAcik = false;
	bool bGecerli = false;
};

/**
 * Odalardaki çekmece, dolap kapağı ve sandık kapaklarını açılıp kapanır yapar.
 *
 * Haritadaki mobilyalar parça parça ayrı StaticMeshActor'dür (gövde + `_drawer_NN` / `_door_NN` / `_lid`).
 * Bu aktör çalışma anında parçaları ada göre bulur, gövdeyi (çakışan en büyük gövde) bulup dışa bakan yönü
 * hesaplar ve parçayı hareket ettirir: Blueprint ya da harita düzenlemesi gerekmez.
 *
 * Çok oyunculu: durum sunucuda tutulur ve `Durum` dizisiyle yayılır (sonradan katılan da doğru durumu görür).
 * İstemci tuşa basınca `UEtkilesimSunucu::MobilyaDegistir` RPC'si sunucuya gider.
 */
UCLASS()
class MYPROJECT2_API AMobilyaYoneticisi : public AActor
{
	GENERATED_BODY()

public:
	AMobilyaYoneticisi();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Sebep) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Haritada bu aktörü oluşturur (yalnız sunucu/yerel). Zaten varsa mevcut olanı döner. */
	static AMobilyaYoneticisi* Kur(UWorld* Dunya);
	static AMobilyaYoneticisi* Bul(const UObject* DunyaBaglami);

	/** Bu aktör anahtar yerleştirmede "hareketli parça" sayılır mı (üstüne anahtar konmaz). */
	static bool HareketliParcaMi(const AActor* A);

	/** Parça türüne göre açma/kapama sesi (/Game/Audio/Mobilya/Mob_*). */
	USoundBase* TurSesi(const struct FMobilyaParca& P, bool bAcilma) const;

	/** Yerel oyuncunun baktığı parçayı açar/kapatır; bir parça bulunduysa true. Tuş (F) buradan çağrılır. */
	UFUNCTION(BlueprintCallable, Category = "Mobilya")
	static bool YerelTusla(APawn* Pawn);

	/** O an nişan alınan etkileşilebilir bir şey (mobilya parçası ya da lazerle eşleşen BP hedefi) var mı. */
	static bool YerelEtkilesimHedefiVar(APawn* Pawn);

	/** Yerel oyuncunun eli parçaya uzanıp kulpu tutar; parça açılırken eli de götürür (ElBileseni). */
	void ElAnimasyonuBaslat(APawn* Pawn, int32 Indeks) const;

	/** Sunucuda: parçayı çevirir. */
	void Degistir(int32 Indeks);

	/** Parçanın görev kilidi (varsa) ve şu an kilitli mi: yatak odası tuvalet masası çekmeceleri `yatak.tamam`a kadar kilitli. */
	static FName KilitBayragiOku(const FMobilyaParca& P);
	bool KilitliMi(int32 Indeks) const;

	/** Sürpriz (mutfak): sunucuda, kutunun içindeki tüm KAPAK parçalarını bir anda açar. */
	void BolgedekiKapaklariAc(const FBox& Kutu);

	/** Sunucu: oyuncu parçaya elinin yetişeceği kadar yakın mı (kapalı kutusuna uzaklık + açılma payı). */
	bool ParcaMenzilde(int32 Indeks, const FVector& Konum) const
	{
		return Parcalar.IsValidIndex(Indeks)
			&& Parcalar[Indeks].DunyaKutusu.ComputeSquaredDistanceToPoint(Konum) <= FMath::Square(EtkilesimMenzili + 150.f);
	}

	/** İstemci: parça indeksini yerel nişandan bulur (-1 yoksa). */
	int32 NisanAlinan(const APawn* Pawn) const;

	/** Nişan çekirdeği: verilen göz/yön için parça indeksi (-1 yok). Test ve Python doğrulaması için dışa açık. */
	UFUNCTION(BlueprintCallable, Category = "Mobilya")
	int32 NisanIndeksi(FVector Goz, FVector Yon, APawn* YoksayPawn) const;

	/** Parçayı indeksle aç/kapa (sunucuda; test için). */
	UFUNCTION(BlueprintCallable, Category = "Mobilya")
	void DegistirTest(int32 Indeks) { Degistir(Indeks); }

	UFUNCTION(BlueprintCallable, Category = "Mobilya")
	bool ParcaAcikMi(int32 Indeks) const { return Parcalar.IsValidIndex(Indeks) && Parcalar[Indeks].bHedefAcik; }

	/** Bu aktör (çekmece / dolap kapağı) şu an açık mı (hedef durumu). Yönetilen bir parça değilse false. */
	bool AktorAcikMi(const AActor* Parca) const
	{
		for (const FMobilyaParca& P : Parcalar)
		{
			if (P.bGecerli && P.Aktor.Get() == Parca)
			{
				return P.bHedefAcik;
			}
		}
		return false;
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mobilya")
	float AcilmaSuresiSn = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mobilya")
	float EtkilesimMenzili = 250.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mobilya")
	float KapakAcisiDerece = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mobilya")
	float KapagiAcisiDerece = 105.f;

	/** Dolap/kasa sesi (isteğe bağlı). Boşsa ses çalmaz. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mobilya")
	TSoftObjectPtr<USoundBase> AcmaSesi;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mobilya")
	TSoftObjectPtr<USoundBase> KapamaSesi;

	int32 ParcaSayisi() const { return Parcalar.Num(); }

private:
	void ParcalariBul();
	AActor* GovdeBul(const FMobilyaParca& P, const TArray<AActor*>& Govdeler) const;
	void EksenPuanla(FMobilyaParca& P, const TArray<AActor*>& ParcaAktorleri) const;
	bool GeometriKur(FMobilyaParca& P);
	void DurumuUygula(bool bAnimasyonlu);
	void Konumla(FMobilyaParca& P) const;
	void IpucuGuncelle();
	void IpucuCiz(float DeltaSn);
	void IpucuGizle();

	UFUNCTION()
	void OnRep_Durum();

	UPROPERTY(ReplicatedUsing = OnRep_Durum)
	TArray<uint8> Durum;

	TArray<FMobilyaParca> Parcalar;
	bool bBulundu = false;
	float IpucuBirikim = 0.f;
	int32 SonIpucuIndeksi = -2;

	TSharedPtr<class SEtkilesimIpucu> IpucuWidget;
	int32 IpucuMod = 0;   // 0 yok, 1 mobilya parçası, 2 eski Blueprint hedefi
	TWeakObjectPtr<AActor> IpucuBPAktor;
	FString IpucuIsim, IpucuEylem, IpucuTus;
};
