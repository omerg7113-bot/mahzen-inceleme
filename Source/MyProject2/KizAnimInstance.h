#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "KizAnimInstance.generated.h"

class UAnimSequence;
class AMyCharacter;
struct FKizAnimProxy;
struct FKizAnimKare;

/**
 * Kızın animasyon sistemi (tek düğümlü döngü yerine): hiçbir AnimBP grafiği gerekmez, her şey kodda.
 *
 * KATMANLAR
 *  1) Hareket: bekleme / yürüme / koşma; ağırlıklar hıza göre yumuşakça karışır. Yürüme-koşma oynatma hızı gerçek
 *     hıza bağlıdır (ayak yerde kaymaz): faz = gidilen yol / döngünün gerçek yol uzunluğu.
 *  2) Olay animasyonları (eğilip alma, fırlatma, kapıya vurma...): `OlayAyarla` ile istenir, iki slotla
 *     çapraz geçişlidir (şak diye geçmez).
 *  3) Bakış: boyun/baş, hareket yönüne önceden döner (köşeyi dönmeden önce yeni yöne bakar), yanından/yakınından geçen
 *     ya da beliren oyuncuya döner, sonra yumuşakça normale döner.
 *
 * Kurulum: `kızyurume` mesh'inin AnimMode'u AnimBlueprint, AnimClass = KizAnimInstance (Python ile ayarlanır).
 */
UCLASS(Transient)
class MYPROJECT2_API UKizAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;

	/** Olay animasyonu iste: Anim = null -> olay biter (çapraz geçişle hareket animasyonuna dönülür). Zaman: dizi içi saniye. */
	void OlayAyarla(UAnimSequence* Anim, float Zaman);

	/** Bakışı zorla (test). bAktif=false -> normal. Derece: Yaw + = kızın sağı, Pitch + = yukarı. */
	void BakisiZorla(bool bAktif, float Yaw, float Pitch);

	/** Jumpscare (29.11): YALNIZ omurga üstü/boyun/baş doğrudan döner (gövde sabit). Derece, mesh uzayında: Yaw + = yüz kızın sağına (izleyicinin soluna) döner, Roll + = saat yönü, Pitch + = yüz aşağı. Aktifken bakış sistemi bastırılır. */
	void JsBasAyarla(bool bAktif, float Yaw, float Pitch, float Roll);

	/** Jumpscare (29.11): verilen animasyondan omurga üstü/boyun/baş kemik dönüşlerini okur (Seq = null: kapalı). Zaman saniye. */
	void JsAnimAyarla(const class UAnimSequence* Seq, float Zaman);

	/** Olay katmanı şu an ne kadar baskın (0..1). */
	float OlayAgirligi() const { return FMath::Max(OlayAg[0], OlayAg[1]); }

	/** Debug. */
	float HizDegeri() const { return HizPuruzsuz; }
	float BakisYawDegeri() const { return BakisYaw; }
	float BakisPitchDegeri() const { return BakisPitch; }
	FString DurumOzeti() const;

	/** Olay animasyonuna giriş / çıkış çapraz geçiş süresi (sn). */
	UPROPERTY(EditAnywhere, Category = "Kiz")
	float OlayGirisSn = 0.22f;
	UPROPERTY(EditAnywhere, Category = "Kiz")
	float OlayCikisSn = 0.30f;

	/** Bakış açısı sınırları (derece). */
	UPROPERTY(EditAnywhere, Category = "Kiz|Bakis")
	float MaksBakisYaw = 80.f;
	UPROPERTY(EditAnywhere, Category = "Kiz|Bakis")
	float MaksBakisPitch = 35.f;

	/** Oyuncuya bu mesafeden yakınken kafa onu izler (cm). */
	UPROPERTY(EditAnywhere, Category = "Kiz|Bakis")
	float OyuncuBakisMesafesi = 900.f;

	/** Dönülecek köşeye bu mesafeye yaklaşınca baş yeni yöne döner (cm). */
	UPROPERTY(EditAnywhere, Category = "Kiz|Bakis")
	float KoseOnBakisMesafesi = 350.f;

private:
	friend struct FKizAnimProxy;
	void KareyiHazirla(FKizAnimKare& Out) const;
	void BakisiGuncelle(float Dt, const FVector& Konum, float Hiz);
	void OlaylariIsle(float Dt);

	UPROPERTY()
	TObjectPtr<UAnimSequence> BekleAnim;
	UPROPERTY()
	TObjectPtr<UAnimSequence> YuruAnim;
	UPROPERTY()
	TObjectPtr<UAnimSequence> KosAnim;
	UPROPERTY()
	TObjectPtr<UAnimSequence> OlayAnimlar[2];

	// Hareket
	bool bIlkKare = true;
	FVector OncekiKonum = FVector::ZeroVector;
	float HizPuruzsuz = 0.f;
	float Faz = 0.f;
	float BekleZaman = 0.f;
	float BekleAg = 1.f, YuruAg = 0.f, KosAg = 0.f;

	// Olay katmanı
	float OlayZaman[2] = {0.f, 0.f};
	float OlayAg[2] = {0.f, 0.f};
	float OlayHedef[2] = {0.f, 0.f};
	int32 AktifSlot = 0;

	// Bakış
	float BakisYaw = 0.f, BakisPitch = 0.f;
	float HedefYaw = 0.f, HedefPitch = 0.f;
	float BakisHizi = 6.f;
	double GlanceSon = -100.0;
	float GlanceYaw = 0.f, GlancePitch = 0.f;
	bool bGlanceYakin = false;
	double SonOyuncuTarama = -100.0;
	TMap<TWeakObjectPtr<APawn>, float> OncekiMesafe;
	bool bBakisZorla = false;
	bool bJsBas = false;
	TWeakObjectPtr<const class UAnimSequence> JsSeq;
	float JsSeqZaman = 0.f;
	float JsBasYaw = 0.f, JsBasPitch = 0.f, JsBasRoll = 0.f;
	float ZorlaYaw = 0.f, ZorlaPitch = 0.f;
	float ToplamZaman = 0.f;
};
