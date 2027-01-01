// Fill out your copyright notice in the Description page of Project Settings.

#include "AudioFunctionLibrary.h"
#include "Components/TimelineComponent.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Math/UnrealMathUtility.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Sound/SoundAttenuation.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogAudioFunctionLibrary, Log, All);

int32 UAudioFunctionLibrary::HaritaNo(const UObject* WorldContextObject)
{
	const UWorld* W = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	if (!W) { return 0; }
	const FString Ad = W->GetMapName();   // PIE öneki taşıyabilir
	static const TCHAR* Adlar[] = { TEXT("Karakol"), TEXT("Mezbaha"), TEXT("YatiliOkul"), TEXT("Otel") };
	for (int32 i = 0; i < 4; ++i) { if (Ad.EndsWith(Adlar[i])) { return i + 1; } }
	return 0;
}

USoundBase* UAudioFunctionLibrary::HaritaSesi(const TCHAR* Ad)
{
	return LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Audio/Harita/%s.%s"), Ad, Ad), nullptr, LOAD_NoWarn | LOAD_Quiet);
}

void UAudioFunctionLibrary::PlayRandomFromPool(UObject* WorldContextObject, const TArray<FString>& AssetPaths, FVector Location, float PitchMin, float PitchMax, float Volume)
{
	if (AssetPaths.Num() == 0)
	{
		return;
	}

	const int32 Index = FMath::RandRange(0, AssetPaths.Num() - 1);
	USoundBase* Sound = LoadObject<USoundBase>(nullptr, *AssetPaths[Index]);
	if (!Sound)
	{
		UE_LOG(LogAudioFunctionLibrary, Warning, TEXT("Ses bulunamadi (havuz): %s"), *AssetPaths[Index]);   // pakette eksik varlik teshisi
		return;
	}
	UE_LOG(LogAudioFunctionLibrary, Verbose, TEXT("Ses cal: %s"), *Sound->GetName());

	const float Pitch = FMath::RandRange(PitchMin, PitchMax);
	UGameplayStatics::PlaySoundAtLocation(WorldContextObject, Sound, Location, Volume, Pitch);
}

// 31.12: adımlar yola bağlı. Blueprint oyuncuda her 0,38 sn'de, kızda uzaklığa göre (yakında 0,25 sn'de) çalıyordu: yürürken koşu temposu.
static TAutoConsoleVariable<float> CVarAdimSeviye(TEXT("mahzen.AdimSeviye"), 0.6f, TEXT("Oyuncu ve kiz adim sesi carpani."));
static TAutoConsoleVariable<float> CVarAdimBoyu(TEXT("mahzen.AdimBoyu"), 1.f, TEXT("Adim araligi carpani: buyudukce adimlar seyrekler."));
static bool GAdimIzin = false;   // yalnız aşağıdaki sürücü çalar, Blueprint çağrıları susar

void MahzenAdimGuncelle(UWorld* W)
{
	if (!W) { return; }
	struct FAdimYol { FVector Son = FVector::ZeroVector; double Yol = 0.0; };
	static TMap<TWeakObjectPtr<const ACharacter>, FAdimYol> SYollar;
	for (auto It = SYollar.CreateIterator(); It; ++It) { if (!It.Key().IsValid()) { It.RemoveCurrent(); } }
	for (TActorIterator<ACharacter> It(W); It; ++It)
	{
		ACharacter* K = *It;
		const FString Ad = K->GetClass()->GetName();
		const bool bKiz = Ad.Contains(TEXT("yurume"));
		if (!bKiz && !Ad.Contains(TEXT("FirstPersonCharacter"))) { continue; }
		const FVector Yer = K->GetActorLocation();
		FAdimYol& Y = SYollar.FindOrAdd(K, { Yer, 0.0 });
		const double D = FVector::Dist2D(Yer, Y.Son);
		Y.Son = Yer;
		const float Hiz = K->GetVelocity().Size2D();
		if (D > 150.0 || K->IsHidden() || Hiz < 40.f || (K->GetCharacterMovement() && K->GetCharacterMovement()->IsFalling())) { Y.Yol = FMath::Min(Y.Yol, 60.0); continue; }
		Y.Yol += D;
		// 200 cm/sn: 0,64 sn; 300: 0,55; 600: 0,37. Kızın adımı biraz daha kısa ve ağır.
		const double Boy = FMath::GetMappedRangeValueClamped(FVector2D(100.0, 600.0), FVector2D(92.0, 220.0), static_cast<double>(Hiz)) * (bKiz ? 1.05 : 1.12) * CVarAdimBoyu.GetValueOnGameThread();
		if (Y.Yol < Boy) { continue; }
		Y.Yol = 0.0;
		GAdimIzin = true;
		UAudioFunctionLibrary::PlayFootstepSound(K, Yer - FVector(0.0, 0.0, K->GetSimpleCollisionHalfHeight()));
		GAdimIzin = false;
	}
}

void UAudioFunctionLibrary::PlayFootstepSound(UObject* WorldContextObject, FVector Location)
{
	if (!GAdimIzin) { return; }
	// Zemin: karakol ve mezbaha beton, okul karo, ev ve otel ahşap. Kız yalınayak. 10'ar örnek, art arda aynısı çalmaz.
	const APawn* P = Cast<APawn>(WorldContextObject);
	const bool bKiz = P && P->GetClass()->GetName().Contains(TEXT("yurume"));
	const int32 Harita = HaritaNo(WorldContextObject);
	const TCHAR* Tur = bKiz ? TEXT("Ad_Kiz") : (Harita == 1 || Harita == 2) ? TEXT("Ad_Beton") : Harita == 3 ? TEXT("Ad_Karo") : TEXT("Ad_Ahsap");
	static int32 Son = 0;
	Son = (Son + FMath::RandRange(1, 9)) % 10;
	if (USoundBase* Ses = HaritaSesi(*FString::Printf(TEXT("%s_%d"), Tur, Son)))
	{
		// Hız arttıkça adım sertleşir: çömelme kısık, koşu dolgun.
		const float Hiz = P ? P->GetVelocity().Size2D() : 300.f;
		const float Seviye = bKiz ? 0.6f : FMath::GetMappedRangeValueClamped(FVector2f(120.f, 600.f), FVector2f(0.22f, 0.55f), Hiz);
		UE_LOG(LogAudioFunctionLibrary, Verbose, TEXT("Adim %s hiz %.0f"), bKiz ? TEXT("kiz") : TEXT("oyuncu"), Hiz);
		UGameplayStatics::PlaySoundAtLocation(WorldContextObject, Ses, Location, Seviye * CVarAdimSeviye.GetValueOnGameThread() * FMath::RandRange(0.8f, 1.f), FMath::RandRange(0.94f, 1.05f));
		return;
	}
	const TArray<FString> Pool = {
		TEXT("/Game/Audio/SFX/footstep_wood_000.footstep_wood_000"),
		TEXT("/Game/Audio/SFX/footstep_wood_001.footstep_wood_001"),
		TEXT("/Game/Audio/SFX/footstep_wood_002.footstep_wood_002"),
		TEXT("/Game/Audio/SFX/footstep_wood_003.footstep_wood_003"),
		TEXT("/Game/Audio/SFX/footstep_wood_004.footstep_wood_004"),
	};
	PlayRandomFromPool(WorldContextObject, Pool, Location, 0.92f, 1.08f, 0.4f);   // 07.12: 0.85 -> 0.4 (tak tak sesleri cok belirgindi)
}

// 31.12: kısa ve net. Açılışta kol sesi hemen, kapanışta tek çarpma kapı çerçeveye değdiği anda çalar. Karakol ve mezbaha metal,
// ötekiler ahşap. Üçer çeşit, art arda aynısı çalmaz. Uzaklıkla sönme ses varlığının kendisinde.
static bool KapiSesiCal(UObject* Baglam, const FVector& Konum, bool bAcilis, bool bMetal)
{
	static int32 Son[2] = { 0, 0 };
	int32& S = Son[bAcilis ? 0 : 1];
	S = (S + FMath::RandRange(1, 2)) % 3;
	const FString Ad = FString::Printf(TEXT("Ka_%s_%s_%d"), bMetal ? TEXT("Metal") : TEXT("Ahsap"), bAcilis ? TEXT("Ac") : TEXT("Kapat"), S);
	USoundBase* Ses = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Audio/Harita/%s.%s"), *Ad, *Ad), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Ses) { return false; }

	const float Seviye = bAcilis ? 0.7f : 0.85f;
	const float Perde = FMath::RandRange(0.97f, 1.03f);
	const AActor* Kapi = Cast<AActor>(Baglam);
	UTimelineComponent* Cizelge = Kapi ? Kapi->FindComponentByClass<UTimelineComponent>() : nullptr;
	// Dönüş eğrisi 0,85 sn'de bitiyor, çizelge 1,5 sn: geri sararken kapı ilk 0,65 sn kıpırdamıyordu. O boşluğu atla.
	if (!bAcilis && Cizelge && Cizelge->IsReversing() && Cizelge->GetPlaybackPosition() > 0.86f)
	{
		Cizelge->SetPlaybackPosition(0.86f, false);
	}
	const float Kalan = (!bAcilis && Cizelge && Cizelge->IsPlaying()) ? Cizelge->GetPlaybackPosition() / FMath::Max(0.1f, Cizelge->GetPlayRate()) : 0.f;
	if (Kalan < 0.03f)
	{
		UGameplayStatics::PlaySoundAtLocation(Baglam, Ses, Konum, Seviye, Perde);
		return true;
	}
	// Çizelge geri sarıp sıfıra varınca kapı çerçevede. Bu arada yeniden açıldıysa çarpma da olmaz.
	FTimerHandle T;
	Kapi->GetWorldTimerManager().SetTimer(T, FTimerDelegate::CreateWeakLambda(Baglam, [Baglam, Ses = TStrongObjectPtr<USoundBase>(Ses), Konum, Seviye, Perde, Cizelge = TWeakObjectPtr<const UTimelineComponent>(Cizelge)]()
	{
		if (Cizelge.IsValid() && Cizelge->GetPlaybackPosition() < 0.2f)
		{
			UGameplayStatics::PlaySoundAtLocation(Baglam, Ses.Get(), Konum, Seviye, Perde);
		}
	}), FMath::Max(0.01f, Kalan - 0.02f), false);
	return true;
}

void UAudioFunctionLibrary::PlayDoorOpenSound(UObject* WorldContextObject, FVector Location)
{
	const int32 Harita = HaritaNo(WorldContextObject);
	if (KapiSesiCal(WorldContextObject, Location, true, Harita == 1 || Harita == 2)) { return; }
	const TArray<FString> Pool = {
		TEXT("/Game/Audio/SFX/doorOpen_1.doorOpen_1"),
		TEXT("/Game/Audio/SFX/doorOpen_2.doorOpen_2"),
	};
	PlayRandomFromPool(WorldContextObject, Pool, Location, 0.97f, 1.03f, 0.45f);
}

void UAudioFunctionLibrary::PlayDoorCloseSound(UObject* WorldContextObject, FVector Location)
{
	const int32 Harita = HaritaNo(WorldContextObject);
	if (KapiSesiCal(WorldContextObject, Location, false, Harita == 1 || Harita == 2)) { return; }
	const TArray<FString> Pool = {
		TEXT("/Game/Audio/SFX/doorClose_1.doorClose_1"),
		TEXT("/Game/Audio/SFX/doorClose_2.doorClose_2"),
	};
	PlayRandomFromPool(WorldContextObject, Pool, Location, 0.97f, 1.03f, 0.45f);
}

void UAudioFunctionLibrary::PlayKeyPickupSound(UObject* WorldContextObject, FVector Location)
{
	const TArray<FString> Pool = {
		TEXT("/Game/Audio/SFX/metalClick.metalClick"),
		TEXT("/Game/Audio/SFX/handleCoins.handleCoins"),
		TEXT("/Game/Audio/SFX/handleCoins2.handleCoins2"),
	};
	PlayRandomFromPool(WorldContextObject, Pool, Location, 0.95f, 1.05f, 1.0f);
}

void UAudioFunctionLibrary::PlayKeyDropSound(UObject* WorldContextObject, FVector Location)
{
	const TArray<FString> Pool = {
		TEXT("/Game/Audio/SFX/impactMetal_light_000.impactMetal_light_000"),
		TEXT("/Game/Audio/SFX/impactMetal_light_001.impactMetal_light_001"),
		TEXT("/Game/Audio/SFX/impactMetal_medium_000.impactMetal_medium_000"),
		TEXT("/Game/Audio/SFX/impactMetal_medium_001.impactMetal_medium_001"),
	};
	PlayRandomFromPool(WorldContextObject, Pool, Location, 0.95f, 1.05f, 1.0f);
}

void UAudioFunctionLibrary::PlayGenericPickupSound(UObject* WorldContextObject, FVector Location)
{
	const TArray<FString> Pool = {
		TEXT("/Game/Audio/SFX/AnahtarTopla.AnahtarTopla"),
	};

	if (Pool.Num() == 0)
	{
		return;
	}

	const int32 Index = FMath::RandRange(0, Pool.Num() - 1);
	USoundBase* Sound = LoadObject<USoundBase>(nullptr, *Pool[Index]);
	if (!Sound)
	{
		return;
	}

	// Played as a 2D UI-style cue (not 3D-attenuated) so it's always clearly audible, regardless of distance.
	UGameplayStatics::PlaySound2D(WorldContextObject, Sound, 1.3f, 1.0f);
}

// ─── Tek varlık / katmanlı çalma yardımcıları ────────────────────────────────

FVector UAudioFunctionLibrary::BaglamKonumu(UObject* WorldContextObject)
{
	if (const AActor* Sahip = Cast<AActor>(WorldContextObject))
	{
		return Sahip->GetActorLocation();
	}
	return FVector::ZeroVector;
}

void UAudioFunctionLibrary::Cal(UObject* WorldContextObject, const FString& AssetPath, float Volume, float Pitch, bool b2D, FVector Location)
{
	USoundBase* Sound = LoadObject<USoundBase>(nullptr, *AssetPath);
	if (!Sound)
	{
		UE_LOG(LogAudioFunctionLibrary, Warning, TEXT("Ses bulunamadi: %s"), *AssetPath);
		return;
	}

	if (b2D)
	{
		UGameplayStatics::PlaySound2D(WorldContextObject, Sound, Volume, Pitch);
	}
	else
	{
		UGameplayStatics::PlaySoundAtLocation(WorldContextObject, Sound, Location, Volume, Pitch);
	}
}

void UAudioFunctionLibrary::GecikmeliCal(UObject* WorldContextObject, const FString& AssetPath, float Gecikme, float Volume, float Pitch, bool b2D, FVector Location)
{
	UWorld* Dunya = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	if (!Dunya || Gecikme <= 0.0f)
	{
		// Zamanlayıcı kurulamıyorsa ses hiç kaybolmasın, hemen çalsın.
		Cal(WorldContextObject, AssetPath, Volume, Pitch, b2D, Location);
		return;
	}

	// Handle yerel olabilir; zamanlayıcı yine kurulur (handle yalnızca iptal içindir).
	FTimerHandle Handle;
	Dunya->GetTimerManager().SetTimer(Handle,
		FTimerDelegate::CreateWeakLambda(WorldContextObject,
			[WorldContextObject, AssetPath, Volume, Pitch, b2D, Location]()
			{
				Cal(WorldContextObject, AssetPath, Volume, Pitch, b2D, Location);
			}),
		Gecikme, false);
}

// ─── Oyun olaylarının sesleri ────────────────────────────────────────────────

void UAudioFunctionLibrary::PlayKasaAcilmaSesi(UObject* WorldContextObject)
{
	const FVector Konum = BaglamKonumu(WorldContextObject);
	// 1) ağır kilit dili, 2) biraz sonra gıcırdayarak açılan kapak
	Cal(WorldContextObject, TEXT("/Game/Audio/SFX/metalLatch.metalLatch"), 1.0f, 0.78f, false, Konum);
	GecikmeliCal(WorldContextObject, TEXT("/Game/Audio/SFX/doorOpen_2.doorOpen_2"), 0.22f, 0.8f, 0.80f, false, Konum);
}

void UAudioFunctionLibrary::PlayMuhurlemeSesi(UObject* WorldContextObject)
{
	const FVector Konum = BaglamKonumu(WorldContextObject);
	// 1) kilidin çevrilmesi, 2) üstüne oturan ağır sürgü
	Cal(WorldContextObject, TEXT("/Game/ResidentHorrorV1/Audio/WavFiles/WAV_door-lock-43124.WAV_door-lock-43124"), 1.1f, 0.92f, false, Konum);
	GecikmeliCal(WorldContextObject, TEXT("/Game/Audio/SFX/metalLatch.metalLatch"), 0.30f, 0.9f, 0.72f, false, Konum);
}

void UAudioFunctionLibrary::PlayEnvanterAcilmaSesi(UObject* WorldContextObject)
{
	const TArray<FString> Havuz = {
		TEXT("/Game/assetler/Notlar/Sesler/bookFlip1.bookFlip1"),
		TEXT("/Game/assetler/Notlar/Sesler/bookFlip2.bookFlip2"),
	};
	const int32 Index = FMath::RandRange(0, Havuz.Num() - 1);
	Cal(WorldContextObject, Havuz[Index], 0.8f, FMath::RandRange(0.96f, 1.04f), true, FVector::ZeroVector);
}

void UAudioFunctionLibrary::PlayEnvanterKapanmaSesi(UObject* WorldContextObject)
{
	Cal(WorldContextObject, TEXT("/Game/assetler/Notlar/Sesler/bookFlip3.bookFlip3"), 0.8f, 0.90f, true, FVector::ZeroVector);
}

void UAudioFunctionLibrary::PlayFenerSesi(UObject* WorldContextObject, bool bAcik)
{
	// 30.11: gerçek el feneri tıkları (freesound CC0): açma ve kapama ayrı kayıt. Elimizde olduğu için 2D.
	// Kayıtlar yüklenemezse eski metal tıka düşer.
	const TCHAR* Yol = bAcik ? TEXT("/Game/Audio/SFX/Fener_Ac.Fener_Ac") : TEXT("/Game/Audio/SFX/Fener_Kapat.Fener_Kapat");
	if (LoadObject<USoundBase>(nullptr, Yol))
	{
		Cal(WorldContextObject, Yol, 0.85f, 1.0f, true, FVector::ZeroVector);
		return;
	}
	Cal(WorldContextObject, TEXT("/Game/Audio/SFX/metalClick.metalClick"),
		bAcik ? 0.7f : 0.6f, bAcik ? 1.15f : 0.85f, true, FVector::ZeroVector);
}


// ===== Yönlü (3B / binaural) ses =====

UAudioComponent* UAudioFunctionLibrary::PlayDirectionalSound(UObject* WorldContextObject, USoundBase* Ses, float AciDerece, float Mesafe, float Seviye, float Yukseklik, float Perde, bool bBinaural, bool bArkadanBoguklastir)
{
	UWorld* Dunya = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	if (!Dunya || !Ses || Dunya->GetNetMode() == NM_DedicatedServer)
	{
		return nullptr;
	}
	APlayerController* PC = Dunya->GetFirstPlayerController();
	if (!PC)
	{
		return nullptr;
	}

	// Dinleyici = kamera (oyuncunun kulakları). Açı kameranın yönüne göre ölçülür: 0 ön, +90 sağ, 180 arka.
	FVector KamKonum = FVector::ZeroVector;
	FRotator KamRot = FRotator::ZeroRotator;
	if (PC->PlayerCameraManager)
	{
		KamKonum = PC->PlayerCameraManager->GetCameraLocation();
		KamRot = PC->PlayerCameraManager->GetCameraRotation();
	}
	else
	{
		PC->GetPlayerViewPoint(KamKonum, KamRot);
	}
	const float Uzaklik = FMath::Max(30.0f, Mesafe);
	const float YukRad = FMath::DegreesToRadians(FMath::Clamp(Yukseklik, -80.0f, 80.0f));
	const FVector YatayYon = FRotator(0.0f, KamRot.Yaw + AciDerece, 0.0f).Vector();
	const FVector Konum = KamKonum + YatayYon * (Uzaklik * FMath::Cos(YukRad)) + FVector(0.0f, 0.0f, Uzaklik * FMath::Sin(YukRad));

	// Sönüm: ses yakınken (Mesafe * 1.5'a kadar) kısılmaz, sonra yumuşakça söner; uzamsallaştırma açık.
	USoundAttenuation* Sonum = NewObject<USoundAttenuation>(GetTransientPackage(), NAME_None, RF_Transient);
	FSoundAttenuationSettings& A = Sonum->Attenuation;
	A.bAttenuate = true;
	A.bSpatialize = true;
	A.AttenuationShape = EAttenuationShape::Sphere;
	A.AttenuationShapeExtents = FVector(FMath::Max(Uzaklik * 1.5f, 200.0f), 0.0f, 0.0f);
	A.FalloffDistance = 800.0f;
	A.SpatializationAlgorithm = bBinaural ? ESoundSpatializationAlgorithm::SPATIALIZATION_HRTF : ESoundSpatializationAlgorithm::SPATIALIZATION_Default;

	UAudioComponent* Bilesen = UGameplayStatics::SpawnSoundAtLocation(Dunya, Ses, Konum, FRotator::ZeroRotator, Seviye, Perde, 0.0f, Sonum, nullptr, true);
	if (Bilesen && bArkadanBoguklastir)
	{
		// Arka = 1 (180 derece), yan = 0, ön = 0: arkadan geldikçe tizler kısılır (6.5 kHz'e kadar).
		const float Arkada = FMath::Clamp(-FMath::Cos(FMath::DegreesToRadians(AciDerece)), 0.0f, 1.0f);
		if (Arkada > 0.05f)
		{
			Bilesen->SetLowPassFilterEnabled(true);
			Bilesen->SetLowPassFilterFrequency(FMath::Lerp(20000.0f, 6500.0f, Arkada));
		}
	}
	return Bilesen;
}

// Dünya konumundaki kaynağın yönünü kulağa taşır (kameraya göre): sağ/sol/arka/yukarı/aşağı korunur, mesafe sıkıştırılır.
UAudioComponent* UAudioFunctionLibrary::PlaySoundFromWorldDirection(UObject* WorldContextObject, USoundBase* Ses, FVector KaynakKonum, float Seviye, float MinMesafe, float MaxMesafe, float UzaklikOlcegi, float UzaklikSonumu, float Perde, bool bBinaural, bool bArkadanBoguklastir)
{
	UWorld* Dunya = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	if (!Dunya || !Ses || Dunya->GetNetMode() == NM_DedicatedServer)
	{
		return nullptr;
	}
	APlayerController* PC = Dunya->GetFirstPlayerController();
	if (!PC)
	{
		return nullptr;
	}
	FVector KamKonum = FVector::ZeroVector;
	FRotator KamRot = FRotator::ZeroRotator;
	if (PC->PlayerCameraManager)
	{
		KamKonum = PC->PlayerCameraManager->GetCameraLocation();
		KamRot = PC->PlayerCameraManager->GetCameraRotation();
	}
	else
	{
		PC->GetPlayerViewPoint(KamKonum, KamRot);
	}

	FVector Yon = KaynakKonum - KamKonum;
	const float Gercek = Yon.Size();
	if (Gercek < 1.0f)
	{
		Yon = KamRot.Vector();   // tam üstümüzde: yön belirsiz, öne koy
	}
	else
	{
		Yon /= Gercek;
	}
	const float Uzaklik = FMath::Clamp(MinMesafe + Gercek * UzaklikOlcegi, FMath::Min(MinMesafe, MaxMesafe), FMath::Max(MinMesafe, MaxMesafe));
	const FVector Konum = KamKonum + Yon * Uzaklik;

	// Gerçek uzaklığa göre seviye: UzaklikSonumu'nda yarıya iner (0 = sönüm yok).
	const float Sonum = UzaklikSonumu > 1.0f ? 1.0f / (1.0f + Gercek / UzaklikSonumu) : 1.0f;

	USoundAttenuation* At = NewObject<USoundAttenuation>(GetTransientPackage(), NAME_None, RF_Transient);
	FSoundAttenuationSettings& A = At->Attenuation;
	A.bAttenuate = true;
	A.bSpatialize = true;
	A.AttenuationShape = EAttenuationShape::Sphere;
	A.AttenuationShapeExtents = FVector(FMath::Max(Uzaklik * 1.5f, 200.0f), 0.0f, 0.0f);
	A.FalloffDistance = 800.0f;
	A.SpatializationAlgorithm = bBinaural ? ESoundSpatializationAlgorithm::SPATIALIZATION_HRTF : ESoundSpatializationAlgorithm::SPATIALIZATION_Default;

	UAudioComponent* Bilesen = UGameplayStatics::SpawnSoundAtLocation(Dunya, Ses, Konum, FRotator::ZeroRotator, Seviye * Sonum, Perde, 0.0f, At, nullptr, true);
	if (Bilesen && bArkadanBoguklastir)
	{
		// Arkada = kameranın ileri yönüyle kaynak yönü zıt: tizler kısılır (6.5 kHz'e kadar).
		const float Arkada = FMath::Clamp(-FVector::DotProduct(KamRot.Vector(), Yon), 0.0f, 1.0f);
		if (Arkada > 0.05f)
		{
			Bilesen->SetLowPassFilterEnabled(true);
			Bilesen->SetLowPassFilterFrequency(FMath::Lerp(20000.0f, 6500.0f, Arkada));
		}
	}
	return Bilesen;
}

#if !UE_BUILD_SHIPPING
// TEST KOMUTU: mahzen.YonluSes <aci> [mesafe] [yukseklik] [ses varlik yolu]
// Örnek: mahzen.YonluSes 150 150  (sağ-arkadan, 1.5 m). Varsayılan ses: AnaMenu_Gicirti1. Yalnız non-shipping.
static FAutoConsoleCommandWithWorldAndArgs GYonluSesKomutu(
	TEXT("mahzen.YonluSes"),
	TEXT("mahzen.YonluSes <aci> [mesafe] [yukseklik] [varlik yolu]: sesi kameraya gore aciyla calar (0 on, 90 sag, 180 arka, -90 sol)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* W)
	{
		const float Aci = Args.Num() > 0 ? FCString::Atof(*Args[0]) : 150.0f;
		const float Mesafe = Args.Num() > 1 ? FCString::Atof(*Args[1]) : 150.0f;
		const float Yukseklik = Args.Num() > 2 ? FCString::Atof(*Args[2]) : 0.0f;
		const FString Yol = Args.Num() > 3 ? Args[3] : FString(TEXT("/Game/Audio/Uretilen/AnaMenu_Gicirti1.AnaMenu_Gicirti1"));
		USoundBase* Ses = LoadObject<USoundBase>(nullptr, *Yol);
		if (!Ses)
		{
			UE_LOG(LogTemp, Display, TEXT("mahzen.YonluSes: ses yuklenemedi: %s"), *Yol);
			return;
		}
		UAudioComponent* B = UAudioFunctionLibrary::PlayDirectionalSound(W, Ses, Aci, Mesafe, 0.9f, Yukseklik);
		UE_LOG(LogTemp, Display, TEXT("mahzen.YonluSes: aci=%.0f mesafe=%.0f yukseklik=%.0f ses=%s -> %s"), Aci, Mesafe, Yukseklik, *Ses->GetName(), B ? TEXT("calindi") : TEXT("calinmadi"));
	}));
#endif
void UAudioFunctionLibrary::PlayDoorLockedSound(UObject* WorldContextObject, FVector Konum)
{
	{
		if (USoundBase* Ses = HaritaSesi(FMath::RandBool() ? TEXT("Ka_Kilitli_0") : TEXT("Ka_Kilitli_1"))) { UGameplayStatics::PlaySoundAtLocation(WorldContextObject, Ses, Konum, 0.8f, FMath::RandRange(0.95f, 1.05f)); return; }
	}
	// kilitli kapı: iki kısa metal tıkırtısı
	Cal(WorldContextObject, TEXT("/Game/Audio/SFX/metalClick.metalClick"), 0.9f, 0.85f, false, Konum);
	GecikmeliCal(WorldContextObject, TEXT("/Game/Audio/SFX/metalClick.metalClick"), 0.16f, 0.8f, 0.78f, false, Konum);
}
