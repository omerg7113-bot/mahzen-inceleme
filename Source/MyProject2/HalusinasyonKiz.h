#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HalusinasyonKiz.generated.h"

class USkeletalMeshComponent;
class USkeletalMesh;
class UAnimationAsset;
class UMaterialInterface;
class UMaterialInstanceDynamic;

/**
 * Halüsinasyon kızı: gerçek kızla AYNI model ve doku, ama yalnız görüntü.
 *
 * - YEREL: asla çoğaltılmaz (bReplicates=false); yalnız onu üreten oyuncunun makinesinde vardır.
 * - Hareket etmez, öldürmez, çarpışması yoktur; `AMyCharacter` olmadığı için kızın hedef seçicisi,
 *   ölüm kontrolü ya da sunucu mantığı onu görmez. Ses/olay üretmez.
 * - Belirme ve kaybolma `M_HalusinasyonKiz` materyalinin `Gorunurluk` ve `Glitch` parametreleriyle
 *   yapılan blok blok "glitch" deseniyle olur.
 *
 * Yaşam döngüsü: giriş (glitch ile belir) -> bekleme (arada glitch sıçramaları) -> çıkış (glitch ile sön) -> yok ol.
 * Oyuncu çok yaklaşırsa ya da doğrudan uzun süre bakarsa erken çıkışa geçer.
 */
UCLASS(NotBlueprintable)
class MYPROJECT2_API AHalusinasyonKiz : public AActor
{
	GENERATED_BODY()

public:
	AHalusinasyonKiz();

	/**
	 * @param Mesh, Anim, Materyal  gerçek kızla aynı varlıklar
	 * @param BakilacakKonum        bu noktaya (oyuncunun gözü) dönük durur
	 * @param KalmaSn               tam görünür kalma süresi (giriş ve çıkış hariç)
	 */
	void Baslat(USkeletalMesh* Mesh, UAnimationAsset* Anim, UMaterialInterface* Materyal,
		const FVector& BakilacakKonum, float KalmaSn, float GirisSn, float CikisSn, float BakinceKaybolSn = 0.f,
		float YakinCikisCm = 0.f);

	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY()
	TObjectPtr<USceneComponent> Kok;

	UPROPERTY()
	TObjectPtr<USkeletalMeshComponent> Govde;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Materyali;

	float Gecen = 0.f;
	float Giris = 0.15f;
	float Kalma = 1.f;
	float Cikis = 0.2f;
	bool bBasladi = false;
	bool bErkenCikis = false;
	float ErkenCikisBasi = 0.f;
	float BakilmaSuresi = 0.f;
	/** Oyuncu doğrudan bu kadar süre bakarsa erken söner. 0 = kapalı (yalnız yakınlık söndürür). */
	float BakinceKaybolSn = 0.f;
	/** Oyuncu bundan yakınsa erken söner. 0 = kapalı (sahte kız 1 m önünde belirdiği için varsayılan kapalı). */
	float YakinCikisCm = 0.f;

	/** Giriş/çıkışta titreyen görünürlük: ilerleme 0..1 (1 = tam görünür). */
	static float Titret(float Ilerleme, float Zaman);

	void ParametreYaz(float Gorunurluk, float Glitch);
};
