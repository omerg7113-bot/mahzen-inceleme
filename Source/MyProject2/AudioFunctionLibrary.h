// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "AudioFunctionLibrary.generated.h"

UCLASS()
class MYPROJECT2_API UAudioFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Yeni haritalar (30.12): 0 ev/diğer, 1 Karakol, 2 Mezbaha, 3 YatiliOkul, 4 Otel. */
	static int32 HaritaNo(const UObject* WorldContextObject);
	/** /Game/Audio/Harita/<Ad>; yoksa nullptr. */
	static class USoundBase* HaritaSesi(const TCHAR* Ad);
	UFUNCTION(BlueprintCallable, Category = "Audio", meta = (WorldContext = "WorldContextObject"))
	static void PlayFootstepSound(UObject* WorldContextObject, FVector Location);

	UFUNCTION(BlueprintCallable, Category = "Audio", meta = (WorldContext = "WorldContextObject"))
	static void PlayDoorOpenSound(UObject* WorldContextObject, FVector Location);

	UFUNCTION(BlueprintCallable, Category = "Audio", meta = (WorldContext = "WorldContextObject"))
	static void PlayDoorCloseSound(UObject* WorldContextObject, FVector Location);

	UFUNCTION(BlueprintCallable, Category = "Audio", meta = (WorldContext = "WorldContextObject"))
	static void PlayKeyPickupSound(UObject* WorldContextObject, FVector Location);

	UFUNCTION(BlueprintCallable, Category = "Audio", meta = (WorldContext = "WorldContextObject"))
	static void PlayKeyDropSound(UObject* WorldContextObject, FVector Location);

	UFUNCTION(BlueprintCallable, Category = "Audio", meta = (WorldContext = "WorldContextObject"))
	static void PlayGenericPickupSound(UObject* WorldContextObject, FVector Location);

	// --- Aşağıdaki sesler konum pini istemez: WorldContext (çağıran Actor) kendisi
	// konum kaynağıdır, böylece Blueprint'te tek pinsiz düğüm olarak durur. ---

	// Kasa açılması: ağır kilit dili + gıcırdayan kapak (iki katman, gecikmeli).
	UFUNCTION(BlueprintCallable, Category = "Audio", meta = (WorldContext = "WorldContextObject"))
	static void PlayKasaAcilmaSesi(UObject* WorldContextObject);

	// Oda mühürlenmesi: kilit çevirme + ağır sürgü.
	UFUNCTION(BlueprintCallable, Category = "Audio", meta = (WorldContext = "WorldContextObject"))
	static void PlayMuhurlemeSesi(UObject* WorldContextObject);

	/** Kilitli kapıyı açmayı denerken çalan kapı kolu tıkırtısı. */
	UFUNCTION(BlueprintCallable, Category = "Audio", meta = (WorldContext = "WorldContextObject"))
	static void PlayDoorLockedSound(UObject* WorldContextObject, FVector Konum);

	// Envanter açılışı / kapanışı (2D arayüz sesi).
	UFUNCTION(BlueprintCallable, Category = "Audio", meta = (WorldContext = "WorldContextObject"))
	static void PlayEnvanterAcilmaSesi(UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable, Category = "Audio", meta = (WorldContext = "WorldContextObject"))
	static void PlayEnvanterKapanmaSesi(UObject* WorldContextObject);

	// Fener düğmesi. bAcik=true açılış tıkı, false kapanış tıkı (daha boğuk).
	UFUNCTION(BlueprintCallable, Category = "Audio", meta = (WorldContext = "WorldContextObject"))
	static void PlayFenerSesi(UObject* WorldContextObject, bool bAcik);

	/**
	 * YÖNLÜ (3B / binaural) ses: sesi oyuncunun KAMERASINA göre bir açıda çalar. Kulaklıkta "dışarıdan geliyor" hissi için.
	 *
	 * AciDerece: 0 = tam önde, 90 = sağda, 180 = tam arkada, -90 (=270) = solda. Örnek "sağ kulakta, arkadan": 140-160.
	 * Mesafe (cm): kulaklıkta yakın = fısıltı gibi (100-200), uzak = oda içinde bir yerden (400-900).
	 * Yukseklik (derece): 0 = kulak hizası, + yukarı, - aşağı.
	 * bBinaural: HRTF algoritmasını ister. Proje ayarlarında bir uzamsal ses eklentisi (Resonance Audio) seçiliyse gerçek HRTF çalışır;
	 *   seçili değilse motor normal panlamaya düşer (yön yine duyulur, ama ön/arka ayrımı zayıf).
	 * bArkadanBoguklastir: arkadan gelen seslere hafif tiz kısma ekler (kafa gölgesi/kulak kepçesi taklidi; eklentiden bağımsız ön/arka ipucu).
	 * Yalnız yerel oyuncunun makinesinde duyulur (replikasyon yok). Dedicated sunucuda hiçbir şey yapmaz.
	 */
	UFUNCTION(BlueprintCallable, Category = "Audio", meta = (WorldContext = "WorldContextObject", AdvancedDisplay = "Yukseklik,Perde,bBinaural,bArkadanBoguklastir"))
	static class UAudioComponent* PlayDirectionalSound(UObject* WorldContextObject, USoundBase* Ses, float AciDerece = 150.0f, float Mesafe = 150.0f, float Seviye = 0.8f, float Yukseklik = 0.0f, float Perde = 1.0f, bool bBinaural = true, bool bArkadanBoguklastir = true);

	/**
	 * Bir DÜNYA konumundaki kaynağın yönünü, oyuncunun (kameranın) kulağına taşır: kaynak sağda/solda/arkada/yukarıda/aşağıda ise
	 * ses kulaklıkta o yönden gelir. Mesafe sıkıştırılır (kulağa yakın, "sert" hissi), seviye gerçek mesafeye göre azalır.
	 * Örnek: kızın kapıya yumruğu her oyuncuda, o oyuncuya göre kızın yönünden duyulur.
	 *
	 * KaynakKonum: dünya konumu. Seviye: temel ses seviyesi. MinMesafe/MaxMesafe (cm): sesin kulaktan çalındığı sıkıştırılmış mesafe aralığı;
	 * gerçek uzaklık UzaklikOlcegi ile çarpılıp MinMesafe'ye eklenir. UzaklikSonumu (cm): bu gerçek uzaklıkta seviye yarıya iner (0 = sönüm yok).
	 */
	UFUNCTION(BlueprintCallable, Category = "Audio", meta = (WorldContext = "WorldContextObject", AdvancedDisplay = "MinMesafe,MaxMesafe,UzaklikOlcegi,UzaklikSonumu,Perde,bBinaural,bArkadanBoguklastir"))
	static class UAudioComponent* PlaySoundFromWorldDirection(UObject* WorldContextObject, USoundBase* Ses, FVector KaynakKonum, float Seviye = 1.0f, float MinMesafe = 110.0f, float MaxMesafe = 320.0f, float UzaklikOlcegi = 0.05f, float UzaklikSonumu = 2500.0f, float Perde = 1.0f, bool bBinaural = true, bool bArkadanBoguklastir = true);

private:
	static void PlayRandomFromPool(UObject* WorldContextObject, const TArray<FString>& AssetPaths, FVector Location, float PitchMin, float PitchMax, float Volume);

	// Tek varlık yolunu 3B (konumlu) ya da 2B olarak çalar.
	static void Cal(UObject* WorldContextObject, const FString& AssetPath, float Volume, float Pitch, bool b2D, FVector Location);

	// Aynısını Gecikme saniye sonra çalar; katmanlı sesler için.
	static void GecikmeliCal(UObject* WorldContextObject, const FString& AssetPath, float Gecikme, float Volume, float Pitch, bool b2D, FVector Location);

	// WorldContext bir Actor ise konumu, değilse sıfır vektör.
	static FVector BaglamKonumu(UObject* WorldContextObject);
};
