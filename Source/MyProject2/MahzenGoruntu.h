#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "MahzenGoruntu.generated.h"

class UCameraComponent;

/**
 * Yerel oyuncunun kamerasına iki görüntü ayarı uygular. Replikasyon yok, yalnız yerel ekran.
 *
 * 1) POZLAMA TESTİ  `mahzen.Pozlama`
 *    0 = mevcut davranış (bu sistem hiçbir şeye dokunmaz)
 *    1 = sabit pozlama (AEM_Manual + `mahzen.Pozlama.Sabit` EV sapması)
 *    2 = otomatik ama dar aralık + yavaş adaptasyon (`.Min`, `.Max`, `.Yukari`, `.Asagi`)
 *    Aynı noktadan üç modu karşılaştırmak için tasarlandı. Karar verilince değerler sabitlenir.
 *    DİKKAT (doğrulanmalı): Manual modda AutoExposureBias etkisi göz uyumu (EyeAdaptation) açık olmayı
 *    gerektirebilir (CctvSistemi'nde bu şekilde ölçülmüştü).
 *
 * 2) IŞIK KALİTESİ  `mahzen.IsikKalitesi`
 *    0 = Standart (Lumen GI kapalı, mevcut proje ayarı), 1 = Yüksek (Lumen GI + Lumen yansıma, kamera PP ile).
 *    Maliyet yüksek: 4 oyunculu co-op'ta FPS ölçülmeli. Ayarlar ekranından seçilir (UMahzenAyar).
 *
 * Başka bir sistemin (ör. jumpscare) AutoExposureBias'ı varken bu sistem onu ezmez.
 */
UCLASS()
class MYPROJECT2_API UMahzenGoruntu : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

private:
	void Uygula(UCameraComponent* Kam);
	/** Yazdığımız tüm override'ları kaldırır (mod 0'a dönüş ya da kamera değişimi). */
	void Temizle(UCameraComponent* Kam);

	TWeakObjectPtr<UCameraComponent> SonKamera;
	bool bPozlamaYazildi = false;
	bool bBiasBizde = false;
	float SonBias = 0.f;
	bool bGIYazildi = false;

	// Görünüm (fener referansı) post-process'i: yazdığımız son değerler ve sahiplik (başka sistem sahiplendiyse dokunma).
	// 0 bloom, 1 bloom eşiği, 2 vinyet, 3 doygunluk, 4 kontrast, 5 grain, 6 kromatik
	static constexpr int32 GorunumAlan = 8;   // 7 = motion blur miktari (0)
	float GSon[GorunumAlan] = {};
	bool GBizde[GorunumAlan] = {};
	bool bGorunumYazildi = false;
	void GorunumUygula(UCameraComponent* Kam);
	void GorunumTemizle(UCameraComponent* Kam);

	// Gece goruntusu renk-donusumu (MI_PP_GeceGorusu): haritadaki PostProcessVolume'da blendable olarak SUREKLI Blend=1.0
	// uygulaniyordu. Oyunda volume'un blendable'i bir dinamik ornekle (MID) degistirilir; Blend yalnizca gece gorusu
	// patlamasi (UFenerPili::GeceGorusuAktif) sirasinda yumusak gecisle 1'e cikar, aksi halde 0 (agirlik 0: gecis hic calismaz).
	void GeceGorusuPPSur(float DeltaTime);
	TWeakObjectPtr<class APostProcessVolume> GGVolume;
	UPROPERTY(Transient)
	TObjectPtr<class UMaterialInstanceDynamic> GGMid = nullptr;
	int32 GGIndeks = INDEX_NONE;
	float GGBlend = 0.f;
	float GGAramaKalan = 0.f;
};
