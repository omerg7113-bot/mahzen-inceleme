#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Asansor.generated.h"

class UBoxComponent;
class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UNavModifierComponent;
class UStaticMesh;
class UStaticMeshComponent;
class SEtkilesimIpucu;

/**
 * Eski tip inşaat asansörü (24.11): çelik kafes kule + içinde yukarı-aşağı giden açık kabin, her katta katlanır demir kapı.
 * Mutfak–salon arasındaki koridorun batı çıkmazına oturur (zemin kat z=351 ↔ üst kat z=643). Tüm görünüm temel şekillerden
 * (küp/silindir) çalışma anında kurulur; /Game/GorevKit/MI_GK_Demir tabanlı koyu demir/pas boyaması.
 *
 * Kullanım: kabindeki kol (0) diğer kata gönderir; dışarıdaki çağırma kolları (1: alt kat, 2: üst kat) kabini o kata getirir.
 * Kilit: "merdiven.tamam" görev bayrağı gelene kadar çalışmaz (test için `mahzen.AsansorKilitsiz 1`).
 * Kız: kabinin ve kule içinin navmesh'i NavArea_Null yapıldı, kapılar kapalıyken geçilmez → kız asansöre binemez.
 * Ağ: sunucu KabinYuk/bHareketli yayar; istemci yerelde yumuşatıp gösterir. Etkileşim UEtkilesimSunucu::AsansorKullan RPC'siyle.
 * Aktörün orijini = kabinin zemin katta durduğu zemin merkezi; +X = açık (kapı) taraf.
 */
UCLASS()
class MYPROJECT2_API AAsansor : public AActor
{
	GENERATED_BODY()

public:
	AAsansor();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Sebep) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** İki kat zemini arasındaki fark (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Asansor")
	float KatFarki = 292.f;

	/** Kabin hızı (cm/sn). Eski asansör: yavaş. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Asansor")
	float Hiz = 70.f;

	/** F tuşu: nişanda asansör kolu varsa kullanımını sunucuya gönderir; kolu hedeflediyse true. */
	static bool YerelTusla(APawn* Pawn);

	static AAsansor* Bul(const UObject* DunyaBaglami);

	/** Sunucuda: 0 kabin içi kol, 1 alt kat çağırma, 2 üst kat çağırma. */
	void SunucuKullan(int32 KolNo);

	bool KilitAcikMi() const;

	/** Kabin zemin katta mı (0), üst katta mı (1), ya da yolda (-1). */
	int32 DurduguKat() const;

protected:
	UPROPERTY(Replicated) uint8 HedefKat = 0;
	UPROPERTY(Replicated) float KabinYuk = 0.f;
	UPROPERTY(Replicated) bool bHareketli = false;

private:
	void Kur();
	void GorunumuGuncelle(float Dt);
	void IpucuGuncelle(float Dt);
	int32 KolTara(APlayerController* PC, APawn* Pawn, UPrimitiveComponent*& Bilesen) const;

	// --- bileşenler ---
	UPROPERTY() TObjectPtr<USceneComponent> Kok;
	UPROPERTY() TObjectPtr<USceneComponent> KabinKok;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Kule;       // sabit kafes kule (demir)
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Kabin;      // kabin kafesi (demir)
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> KabinPas;   // taban/tavan saçı (pas)
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Halat;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Makara;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> KolSapi[3];
	UPROPERTY() TObjectPtr<UBoxComponent> KolHedef[3];
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> KanatISM[4];   // 0,1 alt kat (sol,sağ), 2,3 üst kat
	UPROPERTY() TObjectPtr<UBoxComponent> KanatCarpisma[4];
	UPROPERTY() TArray<TObjectPtr<UBoxComponent>> Engeller;
	UPROPERTY() TObjectPtr<UBoxComponent> KizEngeli[2];
	UPROPERTY() TObjectPtr<UNavModifierComponent> NavDegistirici;

	UPROPERTY() TObjectPtr<UMaterialInterface> DemirTaban;
	UPROPERTY() TObjectPtr<UStaticMesh> KupMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> SilindirMesh;

	float GosterYuk = 0.f;          // ekranda gösterilen kabin yüksekliği (istemcide yumuşatılmış)
	float KanatAcik[2] = { 0.f, 0.f };   // 0 kapalı .. 1 açık (alt, üst)
	float KolAci[3] = { 0.f, 0.f, 0.f };
	float KuleYuksekligi = 529.f;

	TSharedPtr<SEtkilesimIpucu> IpucuWidget;
};
