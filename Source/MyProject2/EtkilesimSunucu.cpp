#include "EtkilesimSunucu.h"
#include "EtkilesimIpucuHUD.h"
#include "CanSistemi.h"
#include "DisMekanYonetici.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/OutputDeviceNull.h"
#include "HAL/IConsoleManager.h"
#include "Blueprint/UserWidget.h"
#include "Camera/PlayerCameraManager.h"
#include "Camera/CameraComponent.h"
#include "Containers/Ticker.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "TimerManager.h"
#include "UObject/UnrealType.h"
#include "MyCharacter.h"
#include "AnahtarDagitici.h"
#include "MobilyaYoneticisi.h"
#include "Asansor.h"
#include "KarakolDava.h"
#include "GorevSistemi.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "AudioFunctionLibrary.h"
#include "FenerPili.h"
#include "ElBileseni.h"
#include "EnvanterEkrani.h"
#include "LanetSistemi.h"
#include "OyunDestek.h"
#include "EsyaEsitleyici.h"
#include "Engine/GameInstance.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	/** Çakmak şartı: 1 iken buhurdanı yakıp odayı mühürlemek için çantada çakmak gerekir (mühürleme olunca tüketilir).
	 *  Çakmak eşyası haritaya konana kadar 0 kalmalı, yoksa hiçbir oda mühürlenemez. */
	TAutoConsoleVariable<int32> CVarLanetCakmakSart(TEXT("mahzen.Lanet.CakmakSart"), 1,
		TEXT("1: odayi muhurlemek icin cantada cakmak gerekir (yanan buhurdan), 0: gerekmez."), ECVF_Default);

	bool CakmakAdiMi(const FString& Ad)
	{
		// "Çakmak Gazı" çakmak sayılmaz (yakıt eşyası).
	if (Ad.Contains(TEXT("gaz"), ESearchCase::IgnoreCase))
	{
		return false;
	}
	return Ad.Contains(TEXT("akmak"), ESearchCase::IgnoreCase);
	}

	constexpr int32 CAKMAK_YAKIT = 4;   // bir çakmak dolu iken kaç buhurdan yakar

	/** Çakmağın yakıtı adın içinde: "Çakmak" = dolu (4), "Çakmak (3)" = 3, "Çakmak (0)" = boş. */
	int32 CakmakYakiti(const FString& Ad)
	{
		int32 A = INDEX_NONE;
		if (!Ad.FindChar(TEXT('('), A)) { return CAKMAK_YAKIT; }
		return FMath::Clamp(FCString::Atoi(*Ad.Mid(A + 1)), 0, CAKMAK_YAKIT);
	}

	FString CakmakAdiYap(int32 Yakit)
	{
		return Yakit >= CAKMAK_YAKIT ? FString(TEXT("Çakmak")) : FString::Printf(TEXT("Çakmak (%d)"), FMath::Max(0, Yakit));
	}

	/** Yakıtı olan bir çakmak var mı (boş çakmak yakmaya yetmez). */
	bool CantadaCakmakVar(const APawn* Pawn)
	{
		for (const FString& Ad : UEtkilesimSunucu::CantaOku(Pawn))
		{
			if (CakmakAdiMi(Ad) && CakmakYakiti(Ad) > 0) { return true; }
		}
		return false;
	}

	/** Yakıtı olan ilk çakmaktan 1 yakıt düşer (yalnız sunucuda; çakmak çantada kalır, boşalınca "Çakmak (0)"). */
	void CakmakTuket(APawn* Pawn)
	{
		FArrayProperty* Dizi = UEtkilesimSunucu::CantaOzelligi(Pawn);
		if (!Pawn || !Dizi) { return; }
		const FStrProperty* Ic = CastField<FStrProperty>(Dizi->Inner);
		FScriptArrayHelper Y(Dizi, Dizi->ContainerPtrToValuePtr<void>(Pawn));
		for (int32 i = 0; i < Y.Num(); ++i)
		{
			const FString Ad = Ic->GetPropertyValue(Y.GetRawPtr(i));
			if (CakmakAdiMi(Ad) && CakmakYakiti(Ad) > 0)
			{
				const int32 Yeni = CakmakYakiti(Ad) - 1;
				Ic->SetPropertyValue(Y.GetRawPtr(i), CakmakAdiYap(Yeni));
				UE_LOG(LogTemp, Log, TEXT("EtkilesimSunucu: cakmak yakildi (%s) kalan yakit %d"), *Pawn->GetName(), Yeni);
				return;
			}
		}
	}

	/** Çantadaki ilk "Ad" (tam eşleşme) girdisini siler; bulunduysa true. */
	bool CantaIlkiniSil(APawn* Pawn, const FString& Ad)
	{
		FArrayProperty* Dizi = UEtkilesimSunucu::CantaOzelligi(Pawn);
		if (!Pawn || !Dizi) { return false; }
		const FStrProperty* Ic = CastField<FStrProperty>(Dizi->Inner);
		FScriptArrayHelper Y(Dizi, Dizi->ContainerPtrToValuePtr<void>(Pawn));
		for (int32 i = 0; i < Y.Num(); ++i)
		{
			if (Ic->GetPropertyValue(Y.GetRawPtr(i)) == Ad)
			{
				Y.RemoveValues(i);
				return true;
			}
		}
		return false;
	}

	/** Çantadaki en az dolu çakmağın (yakıtı < 4) dizi indeksi ve yakıtı; yoksa INDEX_NONE. */
	int32 EnBosCakmak(APawn* Pawn, int32& YakitSon)
	{
		FArrayProperty* Dizi = UEtkilesimSunucu::CantaOzelligi(Pawn);
		YakitSon = CAKMAK_YAKIT;
		if (!Pawn || !Dizi) { return INDEX_NONE; }
		const FStrProperty* Ic = CastField<FStrProperty>(Dizi->Inner);
		FScriptArrayHelper Y(Dizi, Dizi->ContainerPtrToValuePtr<void>(Pawn));
		int32 En = INDEX_NONE;
		for (int32 i = 0; i < Y.Num(); ++i)
		{
			const FString Ad = Ic->GetPropertyValue(Y.GetRawPtr(i));
			if (CakmakAdiMi(Ad) && CakmakYakiti(Ad) < YakitSon) { En = i; YakitSon = CakmakYakiti(Ad); }
		}
		return En;
	}

	void CantaSatiriYaz(APawn* Pawn, int32 Indeks, const FString& Yeni)
	{
		FArrayProperty* Dizi = UEtkilesimSunucu::CantaOzelligi(Pawn);
		if (!Pawn || !Dizi) { return; }
		const FStrProperty* Ic = CastField<FStrProperty>(Dizi->Inner);
		FScriptArrayHelper Y(Dizi, Dizi->ContainerPtrToValuePtr<void>(Pawn));
		if (Y.IsValidIndex(Indeks)) { Ic->SetPropertyValue(Y.GetRawPtr(Indeks), Yeni); }
	}

	/** Ekranda kalmış "İZLEYİCİ" etiketi (oyun yeniden başlayınca temizlenir). */
	TWeakPtr<SWidget> GIzleyiciEtiketi;

	/** "CAN 1 / 2" göstergesi (ilk can gidince belirir, oyun yeniden başlayınca temizlenir). */
	TWeakPtr<SWidget> GCanEtiketi;

	void EtiketiKaldir(TWeakPtr<SWidget>& Etiket)
	{
		if (TSharedPtr<SWidget> Eski = Etiket.Pin())
		{
			if (GEngine && GEngine->GameViewport)
			{
				GEngine->GameViewport->RemoveViewportWidgetContent(Eski.ToSharedRef());
			}
		}
		Etiket.Reset();
	}

	/** Oyuncunun taşıyıp bırakabildiği eşya aktörü: anahtar (bm_key) ya da mühür (neckale). */
	bool EsyaAktoruMu(const AActor* A)
	{
		if (!A)
		{
			return false;
		}
		const FString Ad = A->GetClass()->GetName();
		return Ad.StartsWith(TEXT("bm_key")) || Ad.StartsWith(TEXT("neckale"));
	}

	/** Blueprint'teki `real` (double ya da float) değişkenini okur. */
	double RealOku(const UObject* Nesne, const TCHAR* Ad, double Varsayilan)
	{
		const FNumericProperty* P = CastField<FNumericProperty>(Nesne->GetClass()->FindPropertyByName(FName(Ad)));
		if (P && P->IsFloatingPoint())
		{
			return P->GetFloatingPointPropertyValue(P->ContainerPtrToValuePtr<void>(Nesne));
		}
		return Varsayilan;
	}

	void RealYaz(UObject* Nesne, const TCHAR* Ad, double Deger)
	{
		const FNumericProperty* P = CastField<FNumericProperty>(Nesne->GetClass()->FindPropertyByName(FName(Ad)));
		if (P && P->IsFloatingPoint())
		{
			P->SetFloatingPointPropertyValue(P->ContainerPtrToValuePtr<void>(Nesne), Deger);
		}
	}
}

bool LanetOyuncuOdada(UWorld* W, const FString& MuhurAdi);            // LanetSistemi.cpp
void LanetAskilikSunucu(APawn* Pawn, AActor* Kapi, uint8 Islem);      // LanetSistemi.cpp
void LanetMesajGoster(const FString& Mesaj, const FColor& Renk);      // LanetSistemi.cpp
void LanetGorselKaldir(UWorld* W, const FString& MuhurAdi);           // LanetSistemi.cpp

namespace
{
	// ---- kapı (bp_kapı) değişkenleri: yansımayla okunur/yazılır ----
	bool KapiMi(const AActor* A) { return A && A->GetClass()->GetName().StartsWith(TEXT("bp_kap")); }

	bool KapiBayrak(const AActor* A, const TCHAR* Ad)
	{
		const FBoolProperty* P = A ? FindFProperty<FBoolProperty>(A->GetClass(), Ad) : nullptr;
		return P && P->GetPropertyValue_InContainer(A);
	}

	void KapiBayrakYaz(AActor* A, const TCHAR* Ad, bool b)
	{
		if (const FBoolProperty* P = A ? FindFProperty<FBoolProperty>(A->GetClass(), Ad) : nullptr) { P->SetPropertyValue_InContainer(A, b); }
	}

	FString KapiMetin(const AActor* A, const TCHAR* Ad)
	{
		const FStrProperty* P = A ? FindFProperty<FStrProperty>(A->GetClass(), Ad) : nullptr;
		return P ? P->GetPropertyValue_InContainer(A) : FString();
	}

	AActor* EslesenKapi(const AActor* A)
	{
		const FObjectProperty* P = A ? FindFProperty<FObjectProperty>(A->GetClass(), TEXT("EslesenKapi")) : nullptr;
		return P ? Cast<AActor>(P->GetObjectPropertyValue_InContainer(A)) : nullptr;
	}

	/** Kapının mühür adı; kendi adı boşsa onu eş sayan kapınınki. */
	FString KapiMuhurAdi(const AActor* Kapi)
	{
		FString Ad = KapiMetin(Kapi, TEXT("GerekliMuhurAdi"));
		if (Ad.IsEmpty() && Kapi && Kapi->GetWorld())
		{
			for (TActorIterator<AActor> It(Kapi->GetWorld()); It; ++It)
			{
				if (KapiMi(*It) && EslesenKapi(*It) == Kapi) { Ad = KapiMetin(*It, TEXT("GerekliMuhurAdi")); break; }
			}
		}
		return Ad;
	}

	bool CantadaVar(const APawn* P, const FString& Ad)
	{
		return UEtkilesimSunucu::CantaOku(P).ContainsByPredicate([&Ad](const FString& X) { return X.Equals(Ad, ESearchCase::IgnoreCase); });
	}

	void CantayaEkle(APawn* P, const FString& Ad)
	{
		FArrayProperty* Dizi = UEtkilesimSunucu::CantaOzelligi(P);
		if (!Dizi) { return; }
		FScriptArrayHelper Y(Dizi, Dizi->ContainerPtrToValuePtr<void>(P));
		const int32 I = Y.AddValue();
		CastField<FStrProperty>(Dizi->Inner)->SetPropertyValue(Y.GetRawPtr(I), Ad);
	}

	void CantadanCikar(APawn* P, const FString& Ad)
	{
		FArrayProperty* Dizi = UEtkilesimSunucu::CantaOzelligi(P);
		if (!Dizi) { return; }
		const FStrProperty* Ic = CastField<FStrProperty>(Dizi->Inner);
		FScriptArrayHelper Y(Dizi, Dizi->ContainerPtrToValuePtr<void>(P));
		for (int32 i = Y.Num() - 1; i >= 0; --i)
		{
			if (Ic->GetPropertyValue(Y.GetRawPtr(i)).Equals(Ad, ESearchCase::IgnoreCase)) { Y.RemoveValues(i); }
		}
	}

	// ---- çıkıp geri giren oyuncunun durumu (yalnız bu dünya boyunca) ----
	TWeakObjectPtr<UWorld> GKimlikDunyasi;
	TSet<FString> GOlenKimlikler;
	TMap<FString, int32> GKimlikCan;

	void KimlikDunyasiSec(UWorld* W)
	{
		if (GKimlikDunyasi.Get() != W)
		{
			GKimlikDunyasi = W;
			GOlenKimlikler.Reset();
			GKimlikCan.Reset();
		}
	}
}

bool UEtkilesimSunucu::MuhurAdiMi(const FString& Ad)
{
	return Ad.Contains(TEXT("mühr"));
}

FArrayProperty* UEtkilesimSunucu::CantaOzelligi(const UObject* Pawn)
{
	if (!Pawn)
	{
		return nullptr;
	}
	for (TFieldIterator<FArrayProperty> It(Pawn->GetClass()); It; ++It)
	{
		if (CastField<FStrProperty>(It->Inner) && It->GetName().StartsWith(TEXT("anahtarcant")))
		{
			return *It;
		}
	}
	return nullptr;
}

TArray<FString> UEtkilesimSunucu::CantaOku(const APawn* Pawn)
{
	TArray<FString> Sonuc;
	FArrayProperty* AP = CantaOzelligi(Pawn);
	if (!AP)
	{
		return Sonuc;
	}
	const FStrProperty* Ic = CastField<FStrProperty>(AP->Inner);
	FScriptArrayHelper Dizi(AP, AP->ContainerPtrToValuePtr<void>(Pawn));
	for (int32 i = 0; i < Dizi.Num(); ++i)
	{
		Sonuc.Add(Ic->GetPropertyValue(Dizi.GetRawPtr(i)));
	}
	return Sonuc;
}

void UEtkilesimSunucu::BeginPlay()
{
	Super::BeginPlay();

	if (const AActor* Sahip = GetOwner())
	{
		IlkDogusKonum = Sahip->GetActorLocation();
		IlkDogusYon = Sahip->GetActorRotation();
		bIlkDogusKayitli = true;
	}

	if (TSharedPtr<SWidget> Eski = GIzleyiciEtiketi.Pin())
	{
		if (GEngine && GEngine->GameViewport)
		{
			GEngine->GameViewport->RemoveViewportWidgetContent(Eski.ToSharedRef());
		}
	}
	GIzleyiciEtiketi.Reset();
	EtiketiKaldir(GCanEtiketi);

	// Etkileşim ipucu pencerelerini yalnız yerel oyuncuya bırak (gerçek zamanlı, 1 sn'de bir).
	if (GetWorld() && GetWorld()->GetNetMode() != NM_DedicatedServer)
	{
		VurguTutacagi = FTSTicker::GetCoreTicker().AddTicker(
			FTickerDelegate::CreateUObject(this, &UEtkilesimSunucu::VurguTikla), 1.0f);
	}

	// Oyuna sonradan giren (ya da çıkıp geri giren) oyuncu: kontrolcü/PlayerState oturduktan sonra bak.
	const AActor* Sahip = GetOwner();
	if (Sahip && Sahip->HasAuthority() && GetWorld() && GetWorld()->GetNetMode() != NM_Client)
	{
		GetWorld()->GetTimerManager().SetTimer(GelenKontrolZamanlayici, this,
			&UEtkilesimSunucu::GelenOyuncuKontrolu, 1.5f, false);
	}
}

bool UEtkilesimSunucu::VurguTikla(float DeltaTime)
{
	if (!IsValid(this) || !GetOwner())
	{
		return false;
	}
	VurguYonet();
	return true;
}

void UEtkilesimSunucu::VurguYonet()
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn)
	{
		return;
	}
	const bool bYerel = Pawn->IsLocallyControlled();

	UActorComponent* Vurgu = nullptr;
	for (UActorComponent* C : Pawn->GetComponents())
	{
		if (C && C->GetClass()->GetName().StartsWith(TEXT("BPC_EtkilesimVurgu")))
		{
			Vurgu = C;
			break;
		}
	}
	if (!Vurgu)
	{
		return;
	}

	// Bileşenin tuttuğu ipucu pencereleri (Blueprint değişkenleri, yansımayla bulunur).
	TArray<UUserWidget*> Pencereler;
	for (TFieldIterator<FObjectProperty> It(Vurgu->GetClass()); It; ++It)
	{
		if (It->PropertyClass && It->PropertyClass->IsChildOf(UUserWidget::StaticClass()))
		{
			if (UUserWidget* W = Cast<UUserWidget>(It->GetObjectPropertyValue_InContainer(Vurgu)))
			{
				Pencereler.AddUnique(W);
			}
		}
	}

	if (bYerel)
	{
		Vurgu->SetComponentTickEnabled(true);
		if (bVurguKaldirildi)
		{
			// Sahiplik biz kontrol etmeden önce yanlışlıkla kaldırılmıştı: geri ekle.
			for (UUserWidget* W : Pencereler)
			{
				if (!W->IsInViewport())
				{
					W->AddToViewport();
				}
			}
			bVurguKaldirildi = false;
		}
	}
	else
	{
		Vurgu->SetComponentTickEnabled(false);
		for (UUserWidget* W : Pencereler)
		{
			if (W->IsInViewport())
			{
				W->RemoveFromParent();
				bVurguKaldirildi = true;
			}
		}
	}
}

void UEtkilesimSunucu::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	FTSTicker::GetCoreTicker().RemoveTicker(VurguTutacagi);
	// Yalnız gerçek ayrılış: pawn yok edildi ve dünya kapanmıyor (harita değişiminde tetiklenmez).
	UWorld* Dunya = GetWorld();
	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (EndPlayReason == EEndPlayReason::Destroyed && Pawn && Dunya && !Dunya->bIsTearingDown
		&& Pawn->HasAuthority() && Dunya->GetNetMode() != NM_Client)
	{
		AyrilanOyuncuTemizligi();
	}
	Super::EndPlay(EndPlayReason);
}

FString UEtkilesimSunucu::KimlikOku() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const APlayerState* PS = Pawn ? Pawn->GetPlayerState() : nullptr;
	if (PS && PS->GetUniqueId().IsValid())
	{
		return PS->GetUniqueId().ToString();
	}
	return FString();
}

void UEtkilesimSunucu::GelenOyuncuKontrolu()
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	UWorld* Dunya = GetWorld();
	if (!Pawn || !Dunya || !Pawn->GetController())
	{
		return;
	}

	KimlikMetni = KimlikOku();
	if (KimlikMetni.IsEmpty())
	{
		return;   // kimliksiz (yerel/IP) oyuncu: izlenemez
	}

	KimlikDunyasiSec(Dunya);
	if (GOlenKimlikler.Contains(KimlikMetni))
	{
		UE_LOG(LogTemp, Log, TEXT("EtkilesimSunucu: %s oyunda olup cikmisti, izleyici olarak basliyor"), *Pawn->GetName());
		KalanCan = 1;   // son canı sayılsın: yeniden doğmasın, izleyici olsun
		ServerOlumTamamlandi_Implementation();
	}
	else if (const int32* Can = GKimlikCan.Find(KimlikMetni))
	{
		KalanCan = *Can;
	}
}

void UEtkilesimSunucu::EnvanteriDagit()
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	UWorld* Dunya = GetWorld();
	if (!Pawn || !Dunya || !Pawn->HasAuthority())
	{
		return;
	}

	const int32 Adet = CantaOku(Pawn).Num();

	// 11.12 (kullanıcı kararı): ölenin eşyaları NE VARSA tam öldüğü yere düşer
	// (eskiden rastgele açık noktalara dağıtılıyordu). Zemin, pawn'ın altına ışınla bulunur;
	// eşyalar ayağın dibinde küçük bir sarmal halinde dizilir, üst üste binmez.
	FVector OlumZemini = Pawn->GetActorLocation();
	{
		FHitResult Zemin;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(OlumZemini), false, Pawn);
		if (Dunya->LineTraceSingleByChannel(Zemin, OlumZemini, OlumZemini - FVector(0.f, 0.f, 400.f), ECC_Visibility, Q))
		{
			OlumZemini = Zemin.ImpactPoint;
		}
		else
		{
			OlumZemini.Z -= 90.f;
		}
	}
	int32 Sira = 0;

	bDagitiyor = true;   // mühür fırlatma itkisiz doğsun, konumu aşağıda taşınıyor
	int32 Dagitilan = 0;
	for (int32 i = 0; i < FMath::Min(Adet, 64); ++i)
	{
		// Mevcut "anahtar bırak" olayı anahtarı (adıyla) pawn'ın yanında doğurur ve envanterden çıkarır;
		// doğan anahtarı kilitli/mühürlü olmayan rastgele bir noktaya taşıyoruz.
		TSet<const AActor*> Onceki;
		for (TActorIterator<AActor> It(Dunya); It; ++It)
		{
			if (EsyaAktoruMu(*It)) { Onceki.Add(*It); }
		}

		SunucudaYurut(Pawn, FName(TEXT("AnahtarBirakSunucu")), EKizOlay::Yok);

		// Başka anahtarın durduğu noktalar dışlanır (üst üste binmesin); yeni doğan anahtar pawn'ın
		// yanında olduğundan Onceki listesindekiler yeterli, yine de hepsinin konumu alınır.
		TArray<FVector> Dolu;
		for (TActorIterator<AActor> It(Dunya); It; ++It)
		{
			if (EsyaAktoruMu(*It)) { Dolu.Add(It->GetActorLocation()); }
		}
		// Ölüm yerinde altın açılı sarmal: ilk eşya ~22 cm, sonrakiler biraz daha dışarıda.
		const float Aci = FMath::DegreesToRadians(137.5f * Sira);
		const float Yaricap = 22.f + 7.f * FMath::Sqrt((float)Sira);
		++Sira;
		// Noktanın 9 cm üstü verilir; aşağıdaki kod zemine (Nokta - 9) oturtuyor.
		const FVector Nokta = OlumZemini + FVector(FMath::Cos(Aci) * Yaricap, FMath::Sin(Aci) * Yaricap, 9.f);
		const bool bNokta = true;
		for (TActorIterator<AActor> It(Dunya); It; ++It)
		{
			if (!EsyaAktoruMu(*It) || Onceki.Contains(*It))
			{
				continue;
			}
			// KESİN KURAL: dağıtılan anahtar kıza ses olayı üretmez. bm_key'in tüm ses/kız tetikleyicileri
			// (OlayBildir, SesBekliyor/SesKonumu posta kutusu, yere düşme sesi) "Olay Hit" altında;
			// çarpma bildirimlerini kapatınca Hit hiç ateşlenmez. (Bu anahtar alınıp tekrar bırakılırsa
			// yeni aktör doğar, normal davranır.)
			TArray<UPrimitiveComponent*> Parcalar;
			It->GetComponents<UPrimitiveComponent>(Parcalar);
			for (UPrimitiveComponent* Parca : Parcalar)
			{
				Parca->SetNotifyRigidBodyCollision(false);
			}

			if (bNokta)
			{
				It->SetActorLocation(Nokta + FVector(0.f, 0.f, 20.f), false, nullptr, ETeleportType::TeleportPhysics);
				if (UPrimitiveComponent* Kok = Cast<UPrimitiveComponent>(It->GetRootComponent()))
				{
					Kok->SetPhysicsLinearVelocity(FVector::ZeroVector);
					Kok->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
				}
			}
			++Dagitilan;
			UE_LOG(LogTemp, Log, TEXT("EtkilesimSunucu: dagitilan anahtar %s -> %s (nokta %s)"),
				*It->GetName(), *It->GetActorLocation().ToCompactString(), bNokta ? *Nokta.ToCompactString() : TEXT("YOK"));

			// "Anahtar bırak" olayı anahtara fırlatma itkisi de veriyor; itki fizik adımında uygulandığı için
			// konumu ayarlamak yetmiyor, anahtar noktadan metrelerce kayıp kilitli odalara/dünya dışına gidiyordu.
			// Geri açınca da itki gecikmeli uygulandığı için kayma sürüyordu (3-4 m): fizik KAPALI kalıyor,
			// anahtar tam seçilen noktada durur (alma etkileşimi çarpışmayla çalıştığı için etkilenmez).
			for (UPrimitiveComponent* Parca : Parcalar)
			{
				if (Parca->IsSimulatingPhysics())
				{
					Parca->SetSimulatePhysics(false);
				}
			}
			if (bNokta)
			{
				// Noktalar zeminin ~9 cm üstünde; fizik kapalı olduğundan zemine oturan yükseklikte dur.
				It->SetActorLocation(Nokta - FVector(0.f, 0.f, 9.f), false, nullptr, ETeleportType::TeleportPhysics);
			}
		}
	}
	bDagitiyor = false;
	UE_LOG(LogTemp, Log, TEXT("EtkilesimSunucu: %s envanteri olum yerine birakildi (%d/%d esya, %s)"), *Pawn->GetName(), Dagitilan, Adet, *OlumZemini.ToCompactString());
}

void UEtkilesimSunucu::AyrilanOyuncuTemizligi()
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	UWorld* Dunya = GetWorld();
	if (!Pawn || !Dunya)
	{
		return;
	}

	const FString Id = KimlikOku();
	if (!Id.IsEmpty())
	{
		KimlikMetni = Id;
	}

	KimlikDunyasiSec(Dunya);
	if (bOldu)
	{
		// Geri girerse ölü başlasın.
		if (!KimlikMetni.IsEmpty())
		{
			GOlenKimlikler.Add(KimlikMetni);
		}
	}
	else
	{
		if (!KimlikMetni.IsEmpty() && KalanCan > 0)
		{
			GKimlikCan.Add(KimlikMetni, KalanCan);   // çıkıp girmek can tazelemesin
		}
		// Canlı çıkan oyuncunun anahtarları onunla yok olmasın (kilit açılamaz hale gelmesin).
		EnvanteriDagit();
	}

	// Onun gözünden izleyen ölüler yaşayan birine geçsin.
	APawn* Yeni = nullptr;
	for (APawn* Aday : YasayanOyuncular(Dunya))
	{
		if (Aday != Pawn)
		{
			Yeni = Aday;
			break;
		}
	}
	if (Yeni)
	{
		for (FConstPlayerControllerIterator It = Dunya->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* Izleyen = It->Get();
			if (Izleyen && Izleyen->GetPawn() != Pawn && Izleyen->GetViewTarget() == Pawn)
			{
				Izleyen->SetViewTargetWithBlend(Yeni, 0.6f);
			}
		}
	}
}

UEtkilesimSunucu::UEtkilesimSunucu()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);

	IzinliOlaylar = {FName(TEXT("KapiyiKullan")), FName(TEXT("OdayiMuhurle")),
		FName(TEXT("EtkilesimeGec")), FName(TEXT("AnahtarBirakSunucu")), FName(TEXT("KasayiAc"))};
	YalnizSunucuOlaylari = {FName(TEXT("EtkilesimeGec")), FName(TEXT("AnahtarBirakSunucu"))};
}

void UEtkilesimSunucu::KapiyiKullan(AActor* Kapi)
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	if (UElBileseni::KullanmaSuruyor(Pawn)) { return; }

	// Kilitli kapıyı anahtarla İLK açış: anahtar kilide girer, döner; kapı o an açılır. Kilidi açılmış kapı eskisi gibi anında çalışır.
	const FString Anahtar = KapiMetin(Kapi, TEXT("gerekenanahtar"));
	const APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (PC && Pawn->IsLocallyControlled() && KapiMi(Kapi) && !Anahtar.IsEmpty() && CantadaVar(Pawn, Anahtar)
		&& !KapiBayrak(Kapi, TEXT("bKilidiAcildi")) && !KapiBayrak(Kapi, TEXT("bAcik")) && !KapiBayrak(Kapi, TEXT("bMuhurlenmis")) && !KapiBayrak(Kapi, TEXT("TestModu_KilitsizAc")))
	{
		FVector Goz;
		FRotator Yon;
		PC->GetPlayerViewPoint(Goz, Yon);
		FHitResult Iz;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(AnahtarKilit), false, Pawn);
		if (GetWorld()->LineTraceSingleByChannel(Iz, Goz, Goz + Yon.Vector() * 250.f, ECC_Visibility, Q) && Iz.GetActor() == Kapi && Kapi->GetRootComponent())
		{
			// Kapı modelinde kol (193..217, 274) yüksekliğinde (ölçüldü 24.12); anahtar deliği hemen altında, bakılan yüzde.
			FVector Kilit = Iz.GetComponent()->GetComponentTransform().InverseTransformPosition(Iz.ImpactPoint);
			const UStaticMeshComponent* Model = Cast<UStaticMeshComponent>(Iz.GetComponent());
			if (Model && Model->GetStaticMesh() && Model->GetStaticMesh()->GetName() == TEXT("Door"))
			{
				Kilit = FVector(212.0, Kilit.Y < 5.0 ? -1.0 : 11.2, 246.0);
			}
			TWeakObjectPtr<UEtkilesimSunucu> Ben(this);
			TWeakObjectPtr<AActor> K(Kapi);
			if (UElBileseni::KullanmaBaslat(Pawn, EKullanma::Kilit,
				[Ben, K]() { if (Ben.IsValid() && K.IsValid()) { Ben->OlayCagir(K.Get(), FName(TEXT("KapiyiKullan")), EKizOlay::Kapi); } },
				Iz.GetComponent(), Kilit))
			{
				return;
			}
		}
	}
	OlayCagir(Kapi, FName(TEXT("KapiyiKullan")), EKizOlay::Kapi);
}

/** Buhurdanı yakma şartı sağlanıyor mu (çakmak şartı kapalıysa hep evet). */
bool LanetYakmaSartiVar(const APawn* Pawn)
{
	return CVarLanetCakmakSart.GetValueOnGameThread() <= 0 || CantadaCakmakVar(Pawn);
}

void UEtkilesimSunucu::OdayiMuhurle(AActor* Kapi)
{
	// Oyuncu odanın içindeyken mühürlenmez: kapı kilitlenip oyuncu içeride kalırdı (soft lock).
	if (Kapi && Kapi->GetWorld())
	{
		const FStrProperty* Sp = FindFProperty<FStrProperty>(Kapi->GetClass(), TEXT("GerekliMuhurAdi"));
		const FString Ad = Sp ? Sp->GetPropertyValue_InContainer(Kapi) : FString();
		if (!Ad.IsEmpty() && LanetOyuncuOdada(Kapi->GetWorld(), Ad))
		{
			UE_LOG(LogTemp, Log, TEXT("EtkilesimSunucu: '%s' odasinda oyuncu var, OdayiMuhurle reddedildi (once odadan cik)."), *Ad);
			UCanBileseni::Bildirim(TEXT("Önce odadan çık, sonra lanetle."), FLinearColor(1.f, 0.47f, 0.35f), 3.f);
			return;
		}
	}
	if (AKarakolDava::Bul(GetWorld())) { return; }   // Karakolda lanet ve mühür yok
	if (CVarLanetCakmakSart.GetValueOnGameThread() > 0 && !CantadaCakmakVar(Cast<APawn>(GetOwner())))
	{
		UCanBileseni::Bildirim(TEXT("Laneti yakmak için gazlı bir çakmak lazım (gazı envanterden çakmağa doldur)."), FLinearColor(1.f, 0.78f, 0.47f), 3.f);
		return;
	}
	OlayCagir(Kapi, FName(TEXT("OdayiMuhurle")), EKizOlay::Muhur);
}

void UEtkilesimSunucu::EsyayiAl(AActor* Esya)
{
	OlayCagir(Esya, FName(TEXT("EtkilesimeGec")), EKizOlay::Yok);
}

void UEtkilesimSunucu::KasayiAc(AActor* Kasa)
{
	OlayCagir(Kasa, FName(TEXT("KasayiAc")), EKizOlay::Yok);
}

void UEtkilesimSunucu::MulticastEsyaSesi_Implementation(FVector Konum)
{
	UAudioFunctionLibrary::PlayGenericPickupSound(this, Konum);
}

void UEtkilesimSunucu::AnahtarBirakSunucuda()
{
	OlayCagir(GetOwner(), FName(TEXT("AnahtarBirakSunucu")), EKizOlay::Yok);
}

void UEtkilesimSunucu::EsyaBirak(const FString& Ad, float GucOrani)
{
	const AActor* Sahip = GetOwner();
	if (!Sahip || Ad.IsEmpty())
	{
		return;
	}
	if (Sahip->HasAuthority())
	{
		EsyaBirakSunucuda(Ad, GucOrani);
	}
	else
	{
		ServerEsyaBirak(Ad, GucOrani);
	}
}

void UEtkilesimSunucu::EsyaKullan(const FString& Ad)
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn || Ad.IsEmpty() || UElBileseni::KullanmaSuruyor(Pawn))
	{
		return;
	}
	auto Gonder = [this, Ad]()
	{
		if (GetOwner()->HasAuthority()) { ServerEsyaKullan_Implementation(Ad); }
		else { ServerEsyaKullan(Ad); }
	};

	// Kullanılamayacak eşyada (can dolu, pil dolu, çakmak yok) el oynamaz; sunucunun açıklaması hemen gelir.
	EKullanma Anim = EKullanma::Yok;
	switch (UEnvanterEkrani::SarfTuru(Ad))
	{
	case 2:
	{
		int32 Yakit = 0;
		if (EnBosCakmak(Pawn, Yakit) != INDEX_NONE) { Anim = EKullanma::Gaz; }
		break;
	}
	case 3:
	{
		const UFenerPili* Pil = Pawn->FindComponentByClass<UFenerPili>();
		if (Pil && Pil->KalanYuzde() <= 0.97f) { Anim = EKullanma::Pil; }
		break;
	}
	case 4:
	{
		const UCanBileseni* C = Pawn->FindComponentByClass<UCanBileseni>();
		const ULanetSistemi* L = GetWorld() ? GetWorld()->GetSubsystem<ULanetSistemi>() : nullptr;
		if (C && (C->Can < UCanBileseni::MaksCan - 0.5f || (L && L->TasmaSiddeti(Pawn->GetActorLocation()) > 0.02f))) { Anim = EKullanma::Panzehir; }
		break;
	}
	default: break;
	}
	TWeakObjectPtr<UEtkilesimSunucu> Ben(this);
	if (Anim != EKullanma::Yok && UElBileseni::KullanmaBaslat(Pawn, Anim, [Ben, Gonder]() { if (Ben.IsValid()) { Gonder(); } })) { return; }
	Gonder();
}

void UEtkilesimSunucu::AskilikAnimli(AActor* Kapi, uint8 Islem, USceneComponent* Hedef, const FVector& HedefYerel)
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn || !Kapi || UElBileseni::KullanmaSuruyor(Pawn)) { return; }
	const FString Anahtar = KapiMetin(Kapi, TEXT("gerekenanahtar"));
	const bool bRet = Islem == 3 && !Anahtar.IsEmpty() && !CantadaVar(Pawn, Anahtar);
	const EKullanma Anim = Islem == 1 ? EKullanma::As : Islem == 2 ? EKullanma::Yak : EKullanma::Al;
	TWeakObjectPtr<UEtkilesimSunucu> Ben(this);
	TWeakObjectPtr<AActor> K(Kapi);
	if (!bRet && UElBileseni::KullanmaBaslat(Pawn, Anim, [Ben, K, Islem]() { if (Ben.IsValid() && K.IsValid()) { Ben->AskilikKullan(K.Get(), Islem); } }, Hedef, HedefYerel)) { return; }
	AskilikKullan(Kapi, Islem);
}

void UEtkilesimSunucu::ServerEsyaKullan_Implementation(const FString& Ad)
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn) { return; }
	const int32 Tur = UEnvanterEkrani::SarfTuru(Ad);   // 1 çakmak (kullanılmaz), 2 gaz, 3 pil, 4 panzehir
	if (Tur < 2 || !UEtkilesimSunucu::CantaOku(Pawn).Contains(Ad)) { return; }

	bool bBasarili = false;
	FString Mesaj;
	switch (Tur)
	{
	case 2:   // çakmak gazı: en boş çakmağı doldurur
	{
		int32 Yakit = CAKMAK_YAKIT;
		const int32 Idx = EnBosCakmak(Pawn, Yakit);
		if (Idx == INDEX_NONE)
		{
			Mesaj = CantaOku(Pawn).ContainsByPredicate([](const FString& A) { return CakmakAdiMi(A); }) ? TEXT("Çakmaklar zaten dolu.") : TEXT("Çantanda çakmak yok.");
			break;
		}
		CantaSatiriYaz(Pawn, Idx, CakmakAdiYap(CAKMAK_YAKIT));
		bBasarili = CantaIlkiniSil(Pawn, Ad);
		Mesaj = FString::Printf(TEXT("Çakmak dolduruldu (%d/%d)."), CAKMAK_YAKIT, CAKMAK_YAKIT);
		break;
	}
	case 3:   // fener pili: pili tamamen doldurur
	{
		UFenerPili* Pil = Pawn->FindComponentByClass<UFenerPili>();
		if (!Pil) { Mesaj = TEXT("Fener yok."); break; }
		if (Pil->KalanYuzde() > 0.97f) { Mesaj = TEXT("Fenerin pili zaten dolu."); break; }
		Pil->Doldur(1.f);
		bBasarili = CantaIlkiniSil(Pawn, Ad);
		Mesaj = TEXT("Fenerin pili değiştirildi.");
		break;
	}
	case 4:   // panzehir: can + kısa bağışıklık
	{
		UCanBileseni* C = UCanBileseni::Sagla(Pawn);
		const ULanetSistemi* L = GetWorld() ? GetWorld()->GetSubsystem<ULanetSistemi>() : nullptr;
		const bool bTasmada = L && L->TasmaSiddeti(Pawn->GetActorLocation()) > 0.02f;
		if (!C) { break; }
		if (C->Can >= UCanBileseni::MaksCan - 0.5f && !bTasmada) { Mesaj = TEXT("Canın zaten dolu."); break; }
		C->Panzehir();
		bBasarili = CantaIlkiniSil(Pawn, Ad);
		Mesaj = TEXT("Panzehiri kullandın. Lanet bir süre işlemez.");
		break;
	}
	default: break;
	}
	ClientKullanSonucu(Tur, bBasarili, Mesaj);
}

void UEtkilesimSunucu::ClientKullanSonucu_Implementation(int32 Tur, bool bBasarili, const FString& Mesaj)
{
	if (!Mesaj.IsEmpty())
	{
		UCanBileseni::Bildirim(Mesaj, bBasarili ? FLinearColor(0.78f, 1.f, 0.82f, 1.f) : FLinearColor(1.f, 0.72f, 0.45f, 1.f), 3.f);
	}
	if (bBasarili)
	{
		// Yer tutucu animasyon: kısa renkli ekran parlaması (asıl kullanma animasyonu sonra eklenecek)
		const FLinearColor Renk = Tur == 4 ? FLinearColor(0.2f, 1.f, 0.4f, 0.18f) : Tur == 3 ? FLinearColor(0.85f, 0.92f, 1.f, 0.07f) : FLinearColor(1.f, 0.72f, 0.25f, 0.07f);
		UCanBileseni::KullanEfekti(Renk, 0.8f);
	}
}

void UEtkilesimSunucu::MobilyaDegistir(int32 Indeks)
{
	const AActor* Sahip = GetOwner();
	if (!Sahip)
	{
		return;
	}
	if (Sahip->HasAuthority())
	{
		ServerMobilyaDegistir_Implementation(Indeks);
	}
	else
	{
		ServerMobilyaDegistir(Indeks);
	}
}

void UEtkilesimSunucu::DavaKullan(AKarakolDava* Dava, int32 No)
{
	const AActor* Sahip = GetOwner();
	if (!Sahip || !Dava) { return; }
	if (Sahip->HasAuthority()) { ServerDavaKullan_Implementation(Dava, No); }
	else { ServerDavaKullan(Dava, No); }
}

void UEtkilesimSunucu::ServerDavaKullan_Implementation(AKarakolDava* Dava, int32 No)
{
	if (Dava && !bOldu) { Dava->SunucuKullan(Cast<APawn>(GetOwner()), No); }
}

void UEtkilesimSunucu::AsansorKullan(AAsansor* Asansor, int32 KolNo)
{
	const AActor* Sahip = GetOwner();
	if (!Sahip || !Asansor)
	{
		return;
	}
	if (Sahip->HasAuthority())
	{
		ServerAsansorKullan_Implementation(Asansor, KolNo);
	}
	else
	{
		ServerAsansorKullan(Asansor, KolNo);
	}
}

void UEtkilesimSunucu::ServerAsansorKullan_Implementation(AAsansor* Asansor, int32 KolNo)
{
	const AActor* Sahip = GetOwner();
	if (!Asansor || !Sahip || FVector::DistSquared(Sahip->GetActorLocation(), Asansor->GetActorLocation()) > FMath::Square(700.0))
	{
		return;   // menzil dışı: istemci keyfi uzaktan çalıştıramaz
	}
	Asansor->SunucuKullan(KolNo);
}

void UEtkilesimSunucu::GorevKullan(AGorevNesnesi* Nesne)
{
	const AActor* Sahip = GetOwner();
	if (!Sahip || !Nesne)
	{
		return;
	}
	if (Sahip->HasAuthority())
	{
		ServerGorevKullan_Implementation(Nesne);
	}
	else
	{
		ServerGorevKullan(Nesne);
	}
}

void UEtkilesimSunucu::GorevKodGir(AGorevNesnesi* Nesne, const FString& Kod)
{
	const AActor* Sahip = GetOwner();
	if (!Sahip || !Nesne)
	{
		return;
	}
	if (Sahip->HasAuthority())
	{
		ServerGorevKodGir_Implementation(Nesne, Kod);
	}
	else
	{
		ServerGorevKodGir(Nesne, Kod);
	}
}

void UEtkilesimSunucu::ServerGorevKodGir_Implementation(AGorevNesnesi* Nesne, const FString& Kod)
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn || !IsValid(Nesne) || Kod.Len() > 12)
	{
		return;
	}
	if (MaksMenzilCm > 0.f && FVector::Dist(Pawn->GetActorLocation(), Nesne->GetActorLocation()) > MaksMenzilCm)
	{
		return;
	}
	Nesne->SunucuKodGir(Pawn, Kod);
}

void UEtkilesimSunucu::ServerGorevKullan_Implementation(AGorevNesnesi* Nesne)
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn || !IsValid(Nesne))
	{
		return;
	}
	// İstemci uzaktan kullanamasın.
	if (MaksMenzilCm > 0.f && FVector::Dist(Pawn->GetActorLocation(), Nesne->GetActorLocation()) > MaksMenzilCm)
	{
		return;
	}
	Nesne->SunucuKullan(Pawn);
}

void UEtkilesimSunucu::ServerMobilyaDegistir_Implementation(int32 Indeks)
{
	AMobilyaYoneticisi* M = AMobilyaYoneticisi::Bul(this);
	if (M && GetOwner())
	{
		if (!M->ParcaMenzilde(Indeks, GetOwner()->GetActorLocation()))
		{
			UE_LOG(LogTemp, Log, TEXT("EtkilesimSunucu: mobilya %d cok uzak, reddedildi (%s)"), Indeks, *GetOwner()->GetName());
			return;
		}
		M->Degistir(Indeks);
	}
}

void UEtkilesimSunucu::ServerEsyaBirak_Implementation(const FString& Ad, float GucOrani)
{
	EsyaBirakSunucuda(Ad, GucOrani);
}

void UEtkilesimSunucu::EsyaBirakSunucuda(const FString& Ad, float GucOrani)
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	FArrayProperty* Dizi = CantaOzelligi(Pawn);
	if (!Pawn || !Dizi)
	{
		return;
	}

	const FStrProperty* Ic = CastField<FStrProperty>(Dizi->Inner);
	FScriptArrayHelper Yardimci(Dizi, Dizi->ContainerPtrToValuePtr<void>(Pawn));
	int32 Sira = INDEX_NONE;
	for (int32 i = 0; i < Yardimci.Num(); ++i)
	{
		if (Ic->GetPropertyValue(Yardimci.GetRawPtr(i)) == Ad)
		{
			Sira = i;
			break;
		}
	}
	if (Sira == INDEX_NONE)
	{
		UE_LOG(LogTemp, Warning, TEXT("EtkilesimSunucu: birakilmak istenen esya envanterde yok: %s"), *Ad);
		return;
	}

	// Blueprint bırakma olayı hep dizinin BAŞINDAKİ eşyayı atar: istenen eşyayı başa al (diğerlerinin sırası korunur).
	if (Sira != 0)
	{
		Yardimci.RemoveValues(Sira);
		Yardimci.InsertValues(0);
		Ic->SetPropertyValue(Yardimci.GetRawPtr(0), Ad);
	}

	// Atış gücü, basılı tutma süresinden hesaplanır (Blueprint de, mühür yolu da aynı değişkeni okur).
	const double MaksSure = RealOku(Pawn, TEXT("GAtmaMaxSure"), 1.2);
	RealYaz(Pawn, TEXT("GBasmaZamani"), GetWorld()->GetTimeSeconds() - FMath::Clamp(GucOrani, 0.f, 1.f) * MaksSure);

	SunucudaYurut(Pawn, FName(TEXT("AnahtarBirakSunucu")), EKizOlay::Yok);
}

void UEtkilesimSunucu::MuhurFirlat(APawn* Pawn)
{
	UWorld* Dunya = GetWorld();
	FArrayProperty* Dizi = CantaOzelligi(Pawn);
	if (!Pawn || !Dunya || !Dizi)
	{
		return;
	}

	const FStrProperty* Ic = CastField<FStrProperty>(Dizi->Inner);
	FScriptArrayHelper Yardimci(Dizi, Dizi->ContainerPtrToValuePtr<void>(Pawn));
	if (Yardimci.Num() == 0)
	{
		return;
	}
	const FString Ad = Ic->GetPropertyValue(Yardimci.GetRawPtr(0));

	UClass* Sinif = LoadClass<AActor>(nullptr, TEXT("/Game/blueprint/neckale.neckale_C"));
	if (!Sinif)
	{
		UE_LOG(LogTemp, Warning, TEXT("EtkilesimSunucu: neckale sinifi yuklenemedi, muhur birakilamadi (%s)"), *Ad);
		return;
	}

	const UCameraComponent* Kamera = Pawn->FindComponentByClass<UCameraComponent>();
	const FVector Kok = Kamera ? Kamera->GetComponentLocation() : Pawn->GetActorLocation();
	const FVector Ileri = Kamera ? Kamera->GetForwardVector() : Pawn->GetActorForwardVector();
	const FVector Sag = Kamera ? Kamera->GetRightVector() : Pawn->GetActorRightVector();
	const FTransform Donusum(FRotator::ZeroRotator, Kok + Ileri * 130.f + Sag * 20.f - FVector(0.f, 0.f, 15.f), FVector::OneVector);

	AActor* Muhur = Dunya->SpawnActorDeferred<AActor>(Sinif, Donusum, Pawn, Pawn,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Muhur)
	{
		return;
	}
	// Mührün adı BeginPlay'den ÖNCE yazılır (üstündeki yazı ve toplanınca envantere giren ad buradan gelir).
	FStrProperty* AdOzelligi = FindFProperty<FStrProperty>(Sinif, TEXT("anahtarısmı"));
	if (!AdOzelligi)
	{
		for (TFieldIterator<FStrProperty> It(Sinif); It; ++It)
		{
			if (It->GetName().StartsWith(TEXT("anahtar")))
			{
				AdOzelligi = *It;
				break;
			}
		}
	}
	if (AdOzelligi)
	{
		AdOzelligi->SetPropertyValue_InContainer(Muhur, Ad);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("EtkilesimSunucu: neckale'de ad degiskeni bulunamadi"));
	}
	Muhur->SetReplicates(true);
	Muhur->SetReplicateMovement(true);
	UGameplayStatics::FinishSpawningActor(Muhur, Donusum);

	// Envanterden çıkar.
	Yardimci.RemoveValues(0);

	if (UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Muhur->GetRootComponent()))
	{
		Mesh->SetSimulatePhysics(true);
		Mesh->SetEnableGravity(true);
		Mesh->SetUseCCD(true);
		Mesh->SetMassOverrideInKg(NAME_None, 100.f, true);
		if (!bDagitiyor)
		{
			const double Gecen = Dunya->GetWorld()->GetTimeSeconds() - RealOku(Pawn, TEXT("GBasmaZamani"), 0.0);
			const double Guc = FMath::GetMappedRangeValueClamped(
				FVector2D(0.0, RealOku(Pawn, TEXT("GAtmaMaxSure"), 1.2)),
				FVector2D(RealOku(Pawn, TEXT("GAtmaMinGuc"), 250.0), RealOku(Pawn, TEXT("GAtmaMaxGuc"), 1500.0)),
				Gecen);
			Mesh->AddImpulse(Ileri * static_cast<float>(Guc), NAME_None, true);
		}
	}
	UE_LOG(LogTemp, Log, TEXT("EtkilesimSunucu: muhur muhur seklinde birakildi: %s (%s)"), *Ad, *Pawn->GetName());
}

void UEtkilesimSunucu::OlayCagir(AActor* Hedef, FName OlayAdi, EKizOlay KizOlayi)
{
	AActor* Sahip = GetOwner();
	if (!Sahip || !Hedef)
	{
		return;
	}

	// Görüş önceliği: oyuncu kameranın baktığı koninin dışındaki hiçbir kapıyı/anahtarı/mührü/kasayı
	// kullanamaz. Yalnız yerel oyuncunun kendi basışında denetlenir (kamera makinesinde bilinir).
	if (const APawn* P = Cast<APawn>(Sahip))
	{
		if (P->IsLocallyControlled() && OlayAdi != FName(TEXT("AnahtarBirakSunucu")))
		{
			if (const APlayerController* PC = Cast<APlayerController>(P->GetController()))
			{
				FVector GozKonum;
				FRotator GozRot;
				PC->GetPlayerViewPoint(GozKonum, GozRot);

				FVector Orta, Yari;
				Hedef->GetActorBounds(false, Orta, Yari);
				// Kapı gibi büyük nesnelerde merkez yerine gözün baktığı yöne en yakın nokta sayılır.
				const FVector Yon = GozRot.Vector();
				const FVector Ucu = GozKonum + Yon * FVector::Dist(GozKonum, Orta);
				const FVector Nokta = FBox(Orta - Yari, Orta + Yari).GetClosestPointTo(Ucu);
				const FVector Hedefe = (Nokta - GozKonum).GetSafeNormal();
				if (FVector::DotProduct(Yon, Hedefe) < FMath::Cos(FMath::DegreesToRadians(GorusKonisiDerece)))
				{
					UE_LOG(LogTemp, Log, TEXT("EtkilesimSunucu: %s gorus konisi disinda, %s yapilmadi"),
						*Hedef->GetName(), *OlayAdi.ToString());
					return;
				}
			}
		}
	}

	if (Sahip->HasAuthority())
	{
		SunucudaYurut(Hedef, OlayAdi, KizOlayi);
	}
	else
	{
		UE_LOG(LogTemp, Log, TEXT("EtkilesimSunucu: istemci -> sunucu RPC %s (%s)"), *OlayAdi.ToString(), *Hedef->GetName());
		ServerOlayCagir(Hedef, OlayAdi, KizOlayi);
	}
}

bool UEtkilesimSunucu::ServerOlayCagir_Validate(AActor* Hedef, FName OlayAdi, EKizOlay KizOlayi)
{
	// Burada ASLA false dönme: Validate başarısızsa motor istemcinin bağlantısını KESER ("oyundan atıldı").
	// Hedef, sunucuda zaten yok olmuş (iki oyuncu aynı anahtarı aldı) ya da çözülememiş olabilir; bu normal bir yarış.
	// Geçersiz hedef / izinsiz olay SunucudaYurut içinde loglanıp sessizce reddediliyor.
	return true;
}

void UEtkilesimSunucu::ServerOlayCagir_Implementation(AActor* Hedef, FName OlayAdi, EKizOlay KizOlayi)
{
	SunucudaYurut(Hedef, OlayAdi, KizOlayi);
}

void UEtkilesimSunucu::SunucudaYurut(AActor* Hedef, FName OlayAdi, EKizOlay KizOlayi)
{
	AActor* Sahip = GetOwner();
	UWorld* Dunya = GetWorld();
	if (!Sahip || !Hedef || !Dunya || !IzinliOlaylar.Contains(OlayAdi))
	{
		UE_LOG(LogTemp, Warning, TEXT("EtkilesimSunucu: %s reddedildi (gecersiz hedef ya da izinli degil)"), *OlayAdi.ToString());
		return;
	}

	if (MaksMenzilCm > 0.f
		&& FVector::Dist(Sahip->GetActorLocation(), Hedef->GetActorLocation()) > MaksMenzilCm)
	{
		UE_LOG(LogTemp, Warning, TEXT("EtkilesimSunucu: %s cok uzak, %s reddedildi."),
			*Hedef->GetName(), *OlayAdi.ToString());
		return;
	}

	const FVector OlayKonumu = Hedef->GetActorLocation();   // olay Hedef'i yok edebilir

	APawn* EdenPawn = Cast<APawn>(Sahip);
	const bool bKapiOlayi = KapiMi(Hedef) && OlayAdi == FName(TEXT("KapiyiKullan"));
	const bool bMuhurleme = KapiMi(Hedef) && OlayAdi == FName(TEXT("OdayiMuhurle"));
	const FString MuhurAdi = (bMuhurleme || (bKapiOlayi && KapiBayrak(Hedef, TEXT("bMuhurlenmis")))) ? KapiMuhurAdi(Hedef) : FString();

	// Sunucu herkesin yerini bilir: odada HERHANGİ bir oyuncu varken oda lanetlenmez (arkadaşını içeri kilitleme).
	if (bMuhurleme && !MuhurAdi.IsEmpty() && LanetOyuncuOdada(Dunya, MuhurAdi))
	{
		UE_LOG(LogTemp, Log, TEXT("EtkilesimSunucu: '%s' odasinda oyuncu var, OdayiMuhurle reddedildi (sunucu)."), *MuhurAdi);
		ClientLanetMesaji(TEXT("Odada hâlâ biri var. Herkes çıkınca yak."), FColor(255, 120, 90));
		return;
	}

	// Lanetli kapı: anahtarı olan laneti alır. Odanın BÜTÜN kapıları çözülür, lanet alanın çantasına girer.
	if (bKapiOlayi && !MuhurAdi.IsEmpty())
	{
		const FString Anahtar = KapiMetin(Hedef, TEXT("gerekenanahtar"));
		if (!Anahtar.IsEmpty() && !CantadaVar(EdenPawn, Anahtar) && !KapiBayrak(Hedef, TEXT("TestModu_KilitsizAc")))
		{
			UE_LOG(LogTemp, Log, TEXT("EtkilesimSunucu: %s laneti alamadi, '%s' yok."), *Sahip->GetName(), *Anahtar);
			ClientLanetMesaji(FString::Printf(TEXT("Laneti almak için %s lazım."), *Anahtar), FColor(255, 200, 120));
			return;
		}
		MulticastMuhurCoz(MuhurAdi);
		if (!CantadaVar(EdenPawn, MuhurAdi)) { CantayaEkle(EdenPawn, MuhurAdi); }
		UE_LOG(LogTemp, Log, TEXT("EtkilesimSunucu: %s laneti aldi (%s)."), *Sahip->GetName(), *MuhurAdi);
		ClientLanetMesaji(TEXT("Lanet askıdan alındı. Duman çekiliyor, kapı açılıyor."), FColor(200, 255, 190));
	}
	const bool bOnceAcik = bKapiOlayi && KapiBayrak(Hedef, TEXT("bAcik"));

	// Anahtar bırakma: bırakılan anahtarın yere çarpması (Hit) bırakma çağrısı bittikten SONRA olur; o an "aktif etkileşen"
	// kalmadığı için kızın duyduğu olayın kaynağı oyuncu 0'a düşüyordu. Bu çağrıda doğan anahtarların sahibini
	// bırakan oyuncu yapıyoruz (bkz. AktifEtkilesen: çağıran aktörün sahibine bakar).
	const bool bBirakma = (OlayAdi == FName(TEXT("AnahtarBirakSunucu")));
	TSet<const AActor*> OncekiAnahtarlar;
	if (bBirakma)
	{
		for (TActorIterator<AActor> It(Dunya); It; ++It)
		{
			if (It->GetClass()->GetName().StartsWith(TEXT("bm_key")))
			{
				OncekiAnahtarlar.Add(*It);
			}
		}
	}

	// Bırakılacak ilk eşya mühürse Blueprint olayı anahtar (bm_key) doğurur; onun yerine mühür şeklinde (neckale) bırak.
	if (bBirakma)
	{
		APawn* BirakanPawn = Cast<APawn>(Sahip);
		const TArray<FString> Canta = CantaOku(BirakanPawn);
		if (Canta.Num() > 0 && MuhurAdiMi(Canta[0]))
		{
			MuhurFirlat(BirakanPawn);
			return;
		}
	}

	// Çakmak şartı (sunucu yetkili denetimi): çakmak yoksa mühür olayı hiç çalışmaz; mühür gerçekten olunca çakmak tüketilir.
	const bool bMuhurOlayi = (OlayAdi == FName(TEXT("OdayiMuhurle"))) && CVarLanetCakmakSart.GetValueOnGameThread() > 0;
	const auto KapiMuhurluMu = [Hedef]()
	{
		const FBoolProperty* P = FindFProperty<FBoolProperty>(Hedef->GetClass(), TEXT("bMuhurlenmis"));
		return P && P->GetPropertyValue_InContainer(Hedef);
	};
	const bool bOnceMuhurluydu = bMuhurOlayi && KapiMuhurluMu();
	if (bMuhurOlayi && !CantadaCakmakVar(Cast<APawn>(Sahip)))
	{
		UE_LOG(LogTemp, Log, TEXT("EtkilesimSunucu: OdayiMuhurle reddedildi, cantada cakmak yok (%s)"), *Sahip->GetName());
		return;
	}

	if (!YerelCagir(Hedef, OlayAdi))
	{
		UE_LOG(LogTemp, Warning, TEXT("EtkilesimSunucu: %s uzerinde %s olayi bulunamadi."),
			*Hedef->GetName(), *OlayAdi.ToString());
		return;
	}

	if (bMuhurOlayi && !bOnceMuhurluydu && KapiMuhurluMu())
	{
		CakmakTuket(Cast<APawn>(Sahip));
	}
	if (bMuhurleme)
	{
		if (!KapiMuhurluMu())
		{
			return;   // mühürlenemedi: istemcilerde de oynatma, kıza haber verme
		}
		CantadanCikar(EdenPawn, MuhurAdi);   // lanet artık kapıda; geri alan kişinin çantasına girer
	}

	// Kapının aç/kapa sırası (FlipFlop) sert kapanmadan sonra bir adım geride kalabiliyor: ilk basış boşa gidiyordu.
	int32 HedefAcik = -1;
	if (bKapiOlayi && KapiBayrak(Hedef, TEXT("bKilidiAcildi")) && !KapiBayrak(Hedef, TEXT("bMuhurlenmis")))
	{
		if (KapiBayrak(Hedef, TEXT("bAcik")) == bOnceAcik) { YerelCagir(Hedef, OlayAdi); }
		HedefAcik = KapiBayrak(Hedef, TEXT("bAcik")) ? 1 : 0;
	}

	if (bBirakma)
	{
		int32 Isaretlenen = 0;
		for (TActorIterator<AActor> It(Dunya); It; ++It)
		{
			if (It->GetClass()->GetName().StartsWith(TEXT("bm_key")) && !OncekiAnahtarlar.Contains(*It))
			{
				It->SetOwner(Sahip);
				++Isaretlenen;
			}
		}
		UE_LOG(LogTemp, Log, TEXT("EtkilesimSunucu: birakilan anahtarin sahibi %s olarak isaretlendi (%d)"), *Sahip->GetName(), Isaretlenen);
	}

	// Eşya alma yalnız sunucuda çalışır; sesi herkes kendi makinesinde (3B, konumda) duysun.
	if (OlayAdi == FName(TEXT("EtkilesimeGec")))
	{
		MulticastEsyaSesi(OlayKonumu);
	}
	UE_LOG(LogTemp, Log, TEXT("EtkilesimSunucu: sunucuda calisti %s (%s) pawn=%s"),
		*OlayAdi.ToString(), *Hedef->GetName(), *Sahip->GetName());

	if (!YalnizSunucuOlaylari.Contains(OlayAdi))
	{
		MulticastOlayCagir(Hedef, OlayAdi, HedefAcik);
	}

	if (KizOlayi != EKizOlay::Yok)
	{
		for (TActorIterator<AActor> It(Dunya); It; ++It)
		{
			if (UKizHedefSecici* Secici = It->FindComponentByClass<UKizHedefSecici>())
			{
				Secici->OlayBildir(KizOlayi, Hedef->GetActorLocation(), Sahip);
			}
		}
	}
}

void UEtkilesimSunucu::MulticastOlayCagir_Implementation(AActor* Hedef, FName OlayAdi, int32 HedefAcik)
{
	// Sunucu olayı zaten çalıştırdı; yalnız istemciler yerelde çalıştırır (ses, animasyon).
	const AActor* Sahip = GetOwner();
	if (!Hedef || (Sahip && Sahip->HasAuthority()) || !IzinliOlaylar.Contains(OlayAdi))
	{
		return;
	}

	// Sunucu mühürledi: bu makinede de kapanma/ses oynasın. Blueprint mührü çantada ararken çanta ağdan çoktan boşalmış olabilir.
	if (KapiMi(Hedef) && OlayAdi == FName(TEXT("OdayiMuhurle")))
	{
		APawn* P = Cast<APawn>(GetOwner());
		const FString Ad = KapiMuhurAdi(Hedef);
		const bool bEkle = P && !Ad.IsEmpty() && !CantadaVar(P, Ad);
		if (bEkle) { CantayaEkle(P, Ad); }
		KapiBayrakYaz(Hedef, TEXT("bMuhurlenmis"), false);
		YerelCagir(Hedef, OlayAdi);
		KapiBayrakYaz(Hedef, TEXT("bMuhurlenmis"), true);
		if (bEkle) { CantadanCikar(P, Ad); }
		return;
	}

	// Sunucu kapıyı açtı/kapattı: anahtar denetimi burada yinelenmez, kapı sunucudaki hâle getirilir.
	if (HedefAcik >= 0 && KapiMi(Hedef))
	{
		const bool bEskiTest = KapiBayrak(Hedef, TEXT("TestModu_KilitsizAc"));
		KapiBayrakYaz(Hedef, TEXT("TestModu_KilitsizAc"), true);
		YerelCagir(Hedef, OlayAdi);
		if (KapiBayrak(Hedef, TEXT("bAcik")) != (HedefAcik == 1)) { YerelCagir(Hedef, OlayAdi); }
		KapiBayrakYaz(Hedef, TEXT("TestModu_KilitsizAc"), bEskiTest);
		return;
	}
	YerelCagir(Hedef, OlayAdi);
}

void UEtkilesimSunucu::MulticastMuhurCoz_Implementation(const FString& MuhurAdi)
{
	UWorld* W = GetWorld();
	if (!W || MuhurAdi.IsEmpty()) { return; }

	TSet<AActor*> Cozulecek;
	for (TActorIterator<AActor> It(W); It; ++It)
	{
		if (!KapiMi(*It) || KapiMetin(*It, TEXT("GerekliMuhurAdi")) != MuhurAdi) { continue; }
		Cozulecek.Add(*It);
		if (AActor* Es = EslesenKapi(*It)) { Cozulecek.Add(Es); }
	}
	for (AActor* K : Cozulecek)
	{
		KapiBayrakYaz(K, TEXT("bMuhurlenmis"), false);
		if (UFunction* Fn = K->FindFunction(TEXT("NavDurumGuncelle"))) { K->ProcessEvent(Fn, nullptr); }
	}
	if (UGameInstance* GI = W->GetGameInstance())
	{
		if (const FIntProperty* P = FindFProperty<FIntProperty>(GI->GetClass(), TEXT("MuhurlenmisOdaSayisi")))
		{
			P->SetPropertyValue_InContainer(GI, FMath::Max(0, P->GetPropertyValue_InContainer(GI) - 1));
		}
	}
	if (AEsyaEsitleyici* E = AEsyaEsitleyici::Bul(W))
	{
		if (E->HasAuthority()) { for (AActor* K : Cozulecek) { E->AskiYaz(K, false); } }
	}
	LanetGorselKaldir(W, MuhurAdi);
	UE_LOG(LogTemp, Log, TEXT("EtkilesimSunucu: %s cozuldu (%d kapi)."), *MuhurAdi, Cozulecek.Num());
}

void UEtkilesimSunucu::AskilikKullan(AActor* Kapi, uint8 Islem)
{
	const AActor* Sahip = GetOwner();
	if (!Sahip || !Kapi) { return; }
	if (Sahip->HasAuthority()) { ServerAskilik_Implementation(Kapi, Islem); }
	else { ServerAskilik(Kapi, Islem); }
}

void UEtkilesimSunucu::ServerAskilik_Implementation(AActor* Kapi, uint8 Islem)
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn || bOldu || !KapiMi(Kapi) || FVector::Dist(Pawn->GetActorLocation(), Kapi->GetActorLocation()) > 500.f)
	{
		return;
	}
	LanetAskilikSunucu(Pawn, Kapi, Islem);
}

void UEtkilesimSunucu::ClientLanetMesaji_Implementation(const FString& Mesaj, FColor Renk)
{
	LanetMesajGoster(Mesaj, Renk);
}

void UEtkilesimSunucu::ServerSaklan_Implementation(bool bGir, FVector Konum)
{
	UMahzenDestek::SunucuSaklan(Cast<APawn>(GetOwner()), bGir, Konum);
}

bool UEtkilesimSunucu::YerelCagir(AActor* Hedef, FName OlayAdi) const
{
	if (!Hedef || !Hedef->FindFunction(OlayAdi))
	{
		return false;
	}

	const TWeakObjectPtr<APawn> Onceki = AktifPawn;
	AktifPawn = Cast<APawn>(GetOwner());

	// Kilidi bir kez açılmış kapı herkese açıktır: Blueprint her kullanımda yeniden anahtar arıyordu.
	const bool bSerbest = OlayAdi == FName(TEXT("KapiyiKullan")) && KapiMi(Hedef)
		&& KapiBayrak(Hedef, TEXT("bKilidiAcildi")) && !KapiBayrak(Hedef, TEXT("bMuhurlenmis"));
	const bool bEskiTest = bSerbest && KapiBayrak(Hedef, TEXT("TestModu_KilitsizAc"));
	if (bSerbest) { KapiBayrakYaz(Hedef, TEXT("TestModu_KilitsizAc"), true); }

	FOutputDeviceNull Cikti;
	const bool bTamam = Hedef->CallFunctionByNameWithArguments(*OlayAdi.ToString(), Cikti, nullptr, true);

	if (bSerbest) { KapiBayrakYaz(Hedef, TEXT("TestModu_KilitsizAc"), bEskiTest); }
	AktifPawn = Onceki;
	return bTamam;
}

TWeakObjectPtr<APawn> UEtkilesimSunucu::AktifPawn;

APawn* UEtkilesimSunucu::AktifEtkilesen(const UObject* DunyaBaglami)
{
	if (APawn* Pawn = AktifPawn.Get())
	{
		return Pawn;
	}
	// Etkileşim bitmiş (ör. bırakılan anahtarın yere çarpması): çağıran aktörün sahibi bir oyuncuysa o.
	if (const AActor* Cagiran = Cast<AActor>(DunyaBaglami))
	{
		if (APawn* SahipPawn = Cast<APawn>(Cagiran->GetOwner()))
		{
			return SahipPawn;
		}
	}
	return UGameplayStatics::GetPlayerPawn(DunyaBaglami, 0);
}

// ===================== ÖLÜM / İZLEYİCİ / OYUN SONU =====================

TArray<APawn*> UEtkilesimSunucu::YasayanOyuncular(const UObject* DunyaBaglami)
{
	TArray<APawn*> Sonuc;
	UWorld* Dunya = DunyaBaglami ? DunyaBaglami->GetWorld() : nullptr;
	if (!Dunya)
	{
		return Sonuc;
	}

	const UKizHedefSecici* Secici = nullptr;
	for (TActorIterator<AActor> It(Dunya); It && !Secici; ++It)
	{
		Secici = It->FindComponentByClass<UKizHedefSecici>();
	}

	for (FConstPlayerControllerIterator It = Dunya->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		const UEtkilesimSunucu* Es = Pawn ? Pawn->FindComponentByClass<UEtkilesimSunucu>() : nullptr;
		if (Pawn && !(Es && Es->bOldu) && !(Secici && Secici->OyuncuOlduMu(Pawn)))
		{
			Sonuc.Add(Pawn);
		}
	}
	return Sonuc;
}

void UEtkilesimSunucu::HerkeseOyunSonu(const UObject* DunyaBaglami, EOyunSonuTuru Tur, const FString& Sebep)
{
	UWorld* Dunya = DunyaBaglami ? DunyaBaglami->GetWorld() : nullptr;
	if (!Dunya)
	{
		return;
	}

	bool bGonderildi = false;
	for (FConstPlayerControllerIterator It = Dunya->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		if (UEtkilesimSunucu* Bilesen = Pawn ? Pawn->FindComponentByClass<UEtkilesimSunucu>() : nullptr)
		{
			Bilesen->ClientOyunSonu(Tur, Sebep);
			bGonderildi = true;
		}
	}

	if (!bGonderildi)
	{
		UOyunSonu::Goster(Dunya, Tur, Sebep);
	}
}

void UEtkilesimSunucu::OlumTamamlandi()
{
	const AActor* Sahip = GetOwner();
	if (Sahip && Sahip->HasAuthority())
	{
		ServerOlumTamamlandi_Implementation();
	}
	else
	{
		ServerOlumTamamlandi();
	}
}

void UEtkilesimSunucu::ServerOlumTamamlandi_Implementation()
{
	APawn* Olen = Cast<APawn>(GetOwner());
	UWorld* Dunya = GetWorld();
	if (!Olen || !Dunya)
	{
		return;
	}

	// Can: ilk ölüşte aynı yerden yeniden doğ, son canda tam öl.
	if (KalanCan < 0)
	{
		KalanCan = FMath::Max(1, BaslangicCan);
	}
	if (bOldu)
	{
		return;   // zaten izleyici
	}
	--KalanCan;
	if (KalanCan > 0)
	{
		YenidenDog(KalanCan);
		return;
	}
	bOldu = true;

	UKizHedefSecici* Secici = nullptr;
	for (TActorIterator<AActor> It(Dunya); It && !Secici; ++It)
	{
		Secici = It->FindComponentByClass<UKizHedefSecici>();
	}
	if (Secici)
	{
		Secici->OyuncuOlduIsaretle(Olen, true);
	}

	// Ölenin eşyaları onunla kalmasın: kilitli/mühürlü olmayan yerlere rastgele dağıtılır.
	EnvanteriDagit();

	const TArray<APawn*> Yasayanlar = YasayanOyuncular(Dunya);
	if (Yasayanlar.Num() == 0)
	{
		if (Secici)
		{
			Secici->bOyunSonuGonderildi = true;
		}
		HerkeseOyunSonu(Dunya, EOyunSonuTuru::Jumpscare, FString());
		return;
	}

	// Başkaları hayatta: bu oyuncu izleyici olur, ekranı yaşayan bir oyuncunun gözünden izler.
	if (UFenerPili* Pil = Olen->FindComponentByClass<UFenerPili>())
	{
		Pil->OlduKapat();   // ölünün feneri herkes için söner, kızı artık çekmez
	}
	Olen->SetActorHiddenInGame(true);
	Olen->SetActorEnableCollision(false);
	if (const ACharacter* Karakter = Cast<ACharacter>(Olen))
	{
		if (UCharacterMovementComponent* Hareket = Karakter->GetCharacterMovement())
		{
			Hareket->StopMovementImmediately();
			Hareket->DisableMovement();
		}
	}
	// Bu oyuncunun gözünden izleyen ölü oyuncular varsa onlar da hayattakine geçsin
	// (3-4 oyunculu oturumda izlenen kişi ölünce görüş ölünün cesedinde kalıyordu).
	for (FConstPlayerControllerIterator It = Dunya->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* Izleyen = It->Get();
		if (Izleyen && Izleyen != Olen->GetController() && Izleyen->GetViewTarget() == Olen
			&& Izleyen->GetPawn() && !Yasayanlar.Contains(Izleyen->GetPawn()))
		{
			Izleyen->SetViewTargetWithBlend(Yasayanlar[0], 0.6f);
		}
	}
	if (APlayerController* PC = Cast<APlayerController>(Olen->GetController()))
	{
		PC->SetViewTargetWithBlend(Yasayanlar[0], 0.6f);
	}
	ClientIzleyiciOl();

	// Kız bu oyuncuyu aldı, geri kalanlar için avına devam eder.
	for (TActorIterator<AMyCharacter> It(Dunya); It; ++It)
	{
		It->KizDevamEt();
	}
}

void UEtkilesimSunucu::ClientIzleyiciOl_Implementation()
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	UWorld* Dunya = GetWorld();
	if (!Pawn || !Dunya)
	{
		return;
	}

	if (APlayerController* PC = Cast<APlayerController>(Pawn->GetController()))
	{
		if (PC->PlayerCameraManager)
		{
			PC->PlayerCameraManager->StartCameraFade(1.0f, 0.0f, 1.0f, FLinearColor::Black, false, false);
		}
		PC->SetIgnoreMoveInput(true);
		PC->SetIgnoreLookInput(true);

		// İzlenen pawn'ın kamerası kendi makinesinde kontrolcü rotasyonuyla sürülür (bUsePawnControlRotation);
		// bizde o pawn'ın kontrolcüsü yok, bu yüzden kamera bileşeni ham (ofsetli, pitch'siz) dönüşte
		// kalıyordu. Her karede kamerayı mutlak dönüşe alıp ağdan gelen bakış yönüne kilitliyoruz.
		TWeakObjectPtr<APlayerController> IzleyenPC(PC);
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([IzleyenPC](float) -> bool
		{
			const APlayerController* P = IzleyenPC.Get();
			if (!P || !P->GetWorld())
			{
				return false;   // oturum bitti
			}
			APawn* Hedef = Cast<APawn>(P->GetViewTarget());
			if (!Hedef || Hedef == P->GetPawn() || Hedef->IsLocallyControlled())
			{
				return true;
			}
			if (UCameraComponent* Kamera = Hedef->FindComponentByClass<UCameraComponent>())
			{
				if (!Kamera->IsUsingAbsoluteRotation())
				{
					Kamera->SetUsingAbsoluteRotation(true);
				}
				Kamera->SetWorldRotation(Hedef->GetBaseAimRotation());
			}
			return true;
		}), 0.0f);
	}

	// Küçük "İZLEYİCİ" etiketi (ekran altında).
	if (GEngine && GEngine->GameViewport && !GIzleyiciEtiketi.IsValid())
	{
		TSharedRef<SWidget> Etiket =
			SNew(SBox)
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Bottom)
			.Padding(FMargin(0.f, 0.f, 0.f, 60.f))
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("İZLEYİCİ — hayatta kalan bir oyuncunun gözünden izliyorsun")))
				.ColorAndOpacity(FLinearColor(0.85f, 0.85f, 0.85f, 0.9f))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 22))
				.ShadowOffset(FVector2D(1.f, 1.f))
			];
		GIzleyiciEtiketi = Etiket;
		GEngine->GameViewport->AddViewportWidgetContent(Etiket, 900);
	}

	// Jumpscare'in bu ekranda bıraktığı kan lekeleri, ışıklar ve görüntü ayarları temizlenir.
	for (TActorIterator<AMyCharacter> It(Dunya); It; ++It)
	{
		It->JumpscareYerelTemizle();
	}
}

void UEtkilesimSunucu::YenidenDog(int32 Kalan)
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	UWorld* Dunya = GetWorld();
	if (!Pawn || !Dunya)
	{
		return;
	}
	UE_LOG(LogTemp, Log, TEXT("EtkilesimSunucu: %s ilk canini yitirdi, ilk dogdugu yerde yeniden dogacak (kalan can %d)"),
		*Pawn->GetName(), Kalan);
	if (UCanBileseni* CanB = Pawn->FindComponentByClass<UCanBileseni>()) { CanB->Yenile(); }   // can çubuğu dolar + kısa bağışıklık

	UMahzenDestek::SunucuSaklanUnut(Pawn);

	// Kızın yakalama zinciri oyuncuyu kilitlemişti (hareket, girdi, çarpışma): hepsini geri aç.
	Pawn->SetActorEnableCollision(true);
	if (const ACharacter* Karakter = Cast<ACharacter>(Pawn))
	{
		if (UCharacterMovementComponent* Hareket = Karakter->GetCharacterMovement())
		{
			Hareket->SetMovementMode(MOVE_Walking);
		}
	}
	if (APlayerController* PC = Cast<APlayerController>(Pawn->GetController()))
	{
		Pawn->EnableInput(PC);
	}

	// Oyuncu oyundaki ilk doğduğu yere döner; kız bulunduğu yerden avına devam eder.
	if (bIlkDogusKayitli)
	{
		if (!Pawn->TeleportTo(IlkDogusKonum, IlkDogusYon))
		{
			Pawn->SetActorLocationAndRotation(IlkDogusKonum, IlkDogusYon, false, nullptr, ETeleportType::TeleportPhysics);
		}
		if (const ACharacter* Karakter = Cast<ACharacter>(Pawn))
		{
			Karakter->GetCharacterMovement()->StopMovementImmediately();
		}
		if (AController* Kontrolcu = Pawn->GetController())
		{
			Kontrolcu->SetControlRotation(IlkDogusYon);
		}
	}
	for (TActorIterator<AMyCharacter> It(Dunya); It; ++It)
	{
		It->KizDevamEt();
	}

	ClientYenidenDog(Kalan, Pawn->GetActorLocation(), bIlkDogusKayitli ? IlkDogusYon : Pawn->GetActorRotation());
}

void UEtkilesimSunucu::ClientYenidenDog_Implementation(int32 Kalan, FVector Konum, FRotator Yon)
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	UWorld* Dunya = GetWorld();
	if (!Pawn || !Dunya)
	{
		return;
	}
	if (UMahzenDestek* Destek = Dunya->GetSubsystem<UMahzenDestek>()) { Destek->SaklanmayiIptalEt(); }

	// Karakterin konumunda istemci yetkili: yalnız sunucuda ışınlamak yetmez, istemci eski yerini geri yazıyordu.
	if (!Pawn->HasAuthority())
	{
		Pawn->SetActorEnableCollision(true);
		Pawn->SetActorLocationAndRotation(Konum, Yon, false, nullptr, ETeleportType::TeleportPhysics);
		if (const ACharacter* Karakter = Cast<ACharacter>(Pawn))
		{
			if (UCharacterMovementComponent* Hareket = Karakter->GetCharacterMovement())
			{
				Hareket->StopMovementImmediately();
				Hareket->SetMovementMode(MOVE_Walking);
			}
		}
		if (AController* Kontrolcu = Pawn->GetController()) { Kontrolcu->SetControlRotation(Yon); }
	}

	for (TActorIterator<AMyCharacter> It(Dunya); It; ++It)
	{
		It->YerelYenidenDog();
	}

	// "CAN 1 / 2" göstergesi + kısa uyarı.
	if (GEngine && GEngine->GameViewport)
	{
		EtiketiKaldir(GCanEtiketi);
		const int32 Toplam = FMath::Max(1, BaslangicCan);
		const FString Metin = FString::Printf(TEXT("CAN  %d / %d"), Kalan, Toplam);

		TSharedRef<SWidget> Etiket =
			SNew(SBox)
			.HAlign(HAlign_Left)
			.VAlign(VAlign_Bottom)
			.Padding(FMargin(36.f, 0.f, 0.f, 36.f))
			[
				SNew(STextBlock)
				.Text(FText::FromString(Metin))
				.ColorAndOpacity(FLinearColor(0.9f, 0.15f, 0.12f, 0.95f))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 26))
				.ShadowOffset(FVector2D(1.f, 1.f))
			];
		GCanEtiketi = Etiket;
		GEngine->GameViewport->AddViewportWidgetContent(Etiket, 900);

		TSharedRef<SWidget> Uyari =
			SNew(SBox)
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(FText::FromString(Kalan == 1 ? TEXT("SON CANIN KALDI") : TEXT("BİR CANINI YİTİRDİN")))
				.ColorAndOpacity(FLinearColor(0.9f, 0.1f, 0.08f, 1.f))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 44))
				.ShadowOffset(FVector2D(2.f, 2.f))
			];
		GEngine->GameViewport->AddViewportWidgetContent(Uyari, 901);

		TWeakPtr<SWidget> UyariZayif = Uyari;
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([UyariZayif](float) -> bool
		{
			if (TSharedPtr<SWidget> W = UyariZayif.Pin())
			{
				if (GEngine && GEngine->GameViewport)
				{
					GEngine->GameViewport->RemoveViewportWidgetContent(W.ToSharedRef());
				}
			}
			return false;   // tek seferlik
		}), 3.5f);
	}
}

void UEtkilesimSunucu::ClientOyunSonu_Implementation(EOyunSonuTuru Tur, const FString& Sebep)
{
	UOyunSonu::Goster(this, Tur, Sebep);
}

bool UEtkilesimSunucu::EtkilesimGorusKonisindeMi(const UObject* DunyaBaglami, AActor* Hedef, float Derece)
{
	if (!Hedef || !DunyaBaglami)
	{
		return false;
	}
	const APlayerController* PC = UGameplayStatics::GetPlayerController(DunyaBaglami, 0);   // yerel oyuncu
	if (!PC)
	{
		return false;
	}
	FVector GozKonum;
	FRotator GozRot;
	PC->GetPlayerViewPoint(GozKonum, GozRot);

	FVector Orta, Yari;
	Hedef->GetActorBounds(false, Orta, Yari);
	// OlayCagir ile aynı: büyük nesnelerde (kapı) merkez yerine gözün baktığı yöne en yakın sınır-kutusu noktası.
	const FVector Yon = GozRot.Vector();
	const FVector Ucu = GozKonum + Yon * FVector::Dist(GozKonum, Orta);
	const FVector Nokta = FBox(Orta - Yari, Orta + Yari).GetClosestPointTo(Ucu);
	const FVector Hedefe = (Nokta - GozKonum).GetSafeNormal();
	return FVector::DotProduct(Yon, Hedefe) >= FMath::Cos(FMath::DegreesToRadians(FMath::Clamp(Derece, 1.f, 180.f)));
}

void UEtkilesimSunucu::MulticastKilitliSes_Implementation(FVector Konum)
{
	UAudioFunctionLibrary::PlayDoorLockedSound(this, Konum);
}

void UEtkilesimSunucu::ServerSalincak_Implementation(uint8 Komut)
{
	if (ADisMekanYonetici* Y = ADisMekanYonetici::Bul(GetWorld()))
	{
		Y->SalincakKomut(Cast<APawn>(GetOwner()), Komut);
	}
}
