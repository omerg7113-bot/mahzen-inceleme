#include "FenerPili.h"
#include "AudioFunctionLibrary.h"
#include "EnvanterEkrani.h"

#include "Blueprint/UserWidget.h"
#include "OyunDurumu.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "CollisionQueryParams.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "MyCharacter.h"
#include "MahzenFenerAyar.h"
#include "FenerProfilHacmi.h"
#include "MahzenHarita.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/SkinnedMeshComponent.h"
#include "Components/MeshComponent.h"
#include "FenerPiliWidget.h"
#include "DevourHud.h"
#include "GorevSistemi.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/InputComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Net/UnrealNetwork.h"
#include "UObject/UnrealType.h"
bool SelimSahnesi(const UWorld* W);   // SelimGiris.cpp

namespace
{
	// 1: fener pili hiç bitmez (şarj sabit kalır), 0: normal tükenme. Konsoldan değişir.
	// 15.12: pil tam doludan boşalmaya kadar süre (sn). >0 ise bileşenin ToplamSureSaniye değerini ezer. 0 = bileşenin kendi değeri (120).
	TAutoConsoleVariable<float> CVarFenerSure(TEXT("mahzen.Fener.Sure"), 260.f,
		TEXT("Fener pilinin dolu halden bosalmasi icin gecen sure (sn). 0 = bilesenin kendi degeri."));
	TAutoConsoleVariable<int32> CVarFenerPilSonsuz(
		TEXT("mahzen.FenerPilSonsuz"), 0,
		TEXT("1: fener pili bitmez, 0: pil normal tukenir."));

	TAutoConsoleVariable<int32> CVarFenerModeliGizle(
		TEXT("mahzen.FenerModeliGizle"), 1,
		TEXT("1: el feneri modeli kadrajdan gizli (isik calisir), 0: gorunur. GECICI (25.11)."));

	// Fener yakınlık kısması: oyun içinde konsoldan ayarlanır (yeniden derleme gerekmez).
	TAutoConsoleVariable<float> CVarFenerRef(
		TEXT("mahzen.FenerRef"), -1.f,
		TEXT("Fener kisma referans mesafesi (cm). <=0: bilesendeki deger. Buyuk = yakinda daha cok kisilir."));
	TAutoConsoleVariable<float> CVarFenerUs(
		TEXT("mahzen.FenerUs"), -1.f,
		TEXT("Kisma ussu. 2 = her mesafede ayni aydinlik, 1 = yakin yuzey daha parlak (hafif kisma), 0 = kisma yok."));
	TAutoConsoleVariable<float> CVarFenerCarpan(
		TEXT("mahzen.FenerCarpan"), 1.f,
		TEXT("Fener taban siddetine ek carpan (ornek 0.5 = yari parlaklik)."));
	// 31.12: yeni haritalarda lambalar var; tam guc fener onlari ve golgeleri siliyordu. Evde fener tek isik, orada degismez.
	TAutoConsoleVariable<float> CVarFenerHarita(TEXT("mahzen.FenerHaritaCarpan"), 0.25f, TEXT("Karakol/Mezbaha/Okul/Otel fener parlaklik carpani (1 = evdeki gibi)."));
	TAutoConsoleVariable<float> CVarFenerBodrum(TEXT("mahzen.FenerBodrumCarpan"), 0.6f, TEXT("Karakol ve Otel bodrumunda fener parlaklik carpani."));
	float FenerGenelCarpan(const UObject* O)
	{
		const int32 No = UAudioFunctionLibrary::HaritaNo(O);
		if (No <= 0) { return CVarFenerCarpan.GetValueOnGameThread(); }
		float K = CVarFenerHarita.GetValueOnGameThread();
		// Bodrumda (Karakol, Otel) lamba çok az: merdivenden indikçe fener yavaşça güçlenir.
		const UActorComponent* B = Cast<UActorComponent>(O);
		const AActor* S = B ? B->GetOwner() : nullptr;
		const UMahzenHaritaAltSistemi* H = S && S->GetWorld() ? S->GetWorld()->GetSubsystem<UMahzenHaritaAltSistemi>() : nullptr;
		if ((No == 1 || No == 4) && H && H->Hazir() && H->GetKatZ().Num() > 1)
		{
			const float Inis = FMath::Clamp((H->GetKatZ()[1] + 60.f - static_cast<float>(S->GetActorLocation().Z)) / 200.f, 0.f, 1.f);
			K = FMath::Lerp(K, FMath::Max(K, CVarFenerBodrum.GetValueOnGameThread()), Inis);
		}
		return CVarFenerCarpan.GetValueOnGameThread() * K;
	}
	TAutoConsoleVariable<float> CVarFenerMin(
		TEXT("mahzen.FenerMin"), -1.f,
		TEXT("Kismanin en dusuk orani. <0: bilesendeki deger."));
		TAutoConsoleVariable<int32> CVarFenerGeceGorusu(
			TEXT("mahzen.FenerGeceGorusu"), 1,
			TEXT("1: fener kiz yakinken sonerken kisa gece gorusu patlamasi (yesil kamera, parlayan gozler), 0: yok."));
		TAutoConsoleVariable<int32> CVarFenerKizTitreme(
			TEXT("mahzen.FenerKizTitreme"), 1,
			TEXT("1: kiz cok yakinken fener titrer, 0: titreme yok."));
	TAutoConsoleVariable<int32> CVarFenerPilTitreme(
		TEXT("mahzen.FenerPilTitreme"), 1,
		TEXT("1: pil azalinca fener titrer (esik/oran bilesende), 0: pil titremesi yok."));
	TAutoConsoleVariable<int32> CVarFenerSabit(
		TEXT("mahzen.FenerSabit"), 1,
		TEXT("1: fener HER durumda ayni (sabit parlaklik ve koni; Agresif kisma/daralma ve yere bakinca genisleme yok), 0: eski degisken davranis."));
	TAutoConsoleVariable<int32> CVarFenerYereBakis(
		TEXT("mahzen.FenerYereBakis"), 1,
		TEXT("1: yere bakinca fener alani genisler (genis dolgu isigi), 0: kapali."));
	TAutoConsoleVariable<float> CVarFenerYereOran(
		TEXT("mahzen.FenerYereOran"), 1.0f,
		TEXT("Yere bakis dolgu isigi carpani (bilesendeki orana ek). 0 = yok, 2 = iki kat."));

	TAutoConsoleVariable<int32> CVarIsikTakimi(
		TEXT("mahzen.IsikTakimi"), 1,
		TEXT("1: fener isik takimi (kamera alti dolgu + ortam tabani + sahte sekme) acik, 0: yalniz ana fener + yer dolgusu."));
	TAutoConsoleVariable<float> CVarAltDolgu(
		TEXT("mahzen.AltDolguCarpan"), 1.0f, TEXT("Kamera alti dolgu isigi carpani (ayardaki yuzdeye ek)."));
	TAutoConsoleVariable<float> CVarOrtam(
		TEXT("mahzen.OrtamCarpan"), 1.0f, TEXT("Ortam tabani isigi carpani (ayardaki yuzdeye ek). 0 = ortam isigi yok."));
	TAutoConsoleVariable<float> CVarSekme(
		TEXT("mahzen.SekmeCarpan"), 1.0f, TEXT("Sahte sekme isigi carpani (ayardaki yuzdeye ek). 0 = yok."));
	TAutoConsoleVariable<float> CVarFenerProfilOlcek(
		TEXT("mahzen.FenerProfilOlcek"), 1.0f,
		TEXT("Mekan profili siddetlerine ek carpan (ayardaki ProfilSiddetOlcegi'ne EK). Hizli parlaklik denemesi: 0.5 / 2."));
	TAutoConsoleVariable<float> CVarFenerDolayli(
		TEXT("mahzen.FenerDolayli"), 0.15f,
		TEXT("Fener isiginin Lumen dolayli (sektirme) payi. 1 = fener tum odayi doldurur, 0.15 = oda karanlik kalir, yalniz bakilan yer aydinlanir, 0 = hic sektirme yok."));
	TAutoConsoleVariable<int32> CVarFenerMekanProfil(
		TEXT("mahzen.FenerMekanProfil"), -1,
		TEXT("Fener mekan profilini ZORLA: -1 = otomatik, 0 = dar koridor, 1 = normal oda, 2 = buyuk salon, 3 = merdiven. Test icin."));
	// Telefon pili mantığı: dolu yeşil, azaldıkça turuncu, kritikte kırmızı.
	const FLinearColor RenkYesil(0.10f, 0.85f, 0.25f, 1.f);
	const FLinearColor RenkTuruncu(1.00f, 0.55f, 0.05f, 1.f);
	const FLinearColor RenkKirmizi(0.92f, 0.12f, 0.10f, 1.f);
}

bool UFenerPili::GeceGorusuAktif = false;

bool UFenerPili::ProfilAktif() const
{
	return GetDefault<UMahzenFenerAyar>()->bMekanProfilleri;
}

UFenerPili::UFenerPili()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UFenerPili::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UFenerPili, bFenerAcikSunucu);
	DOREPLIFETIME_CONDITION(UFenerPili, Yuzde, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UFenerPili, bFenerCalindi, COND_OwnerOnly);
}

void UFenerPili::BeginPlay()
{
	Super::BeginPlay();

	AActor* Sahip = GetOwner();
	if (!Sahip)
	{
		return;
	}

	Fener = Sahip->FindComponentByClass<USpotLightComponent>();
	// Oyuncunun kendi gövdesi/kolları fener ışığına gölge düşürmesin (yere bakınca dış koniyi kesiyordu).
	{
		TArray<USkinnedMeshComponent*> Govdeler;
		Sahip->GetComponents<USkinnedMeshComponent>(Govdeler);
		for (USkinnedMeshComponent* G : Govdeler)
		{
			if (G)
			{
				G->SetCastShadow(false);
			}
		}
	}	if (USpotLightComponent* F = Fener.Get())
	{
		// Project Settings > Mahzen Fener değerlerini fener ışığına uygula (BP editörü açılmadan ayarlanabilsin).
		const UMahzenFenerAyar* Ayar = GetDefault<UMahzenFenerAyar>();
		if (!Ayar->bIesProfili)
		{
			F->SetIESTexture(nullptr);   // halkalar IES profilinden gelir: kaldırınca tek yumuşak disk
		}
		if (Ayar->bMekanProfilleri)
		{
			// Başlangıç: normal oda profili; Tick'te bulunulan mekâna yumuşakça geçilir.
			const FFenerProfilDeger P = Ayar->ProfilDegeri(EFenerMekan::Oda);
			F->SetIntensity(P.Siddet * Ayar->ProfilSiddetOlcegi);
			F->SetAttenuationRadius(P.Menzil);
			F->SetInnerConeAngle(P.IcKoni);
			F->SetOuterConeAngle(FMath::Max(P.DisKoni, P.IcKoni));
		}
		else
		{
			F->SetIntensity(Ayar->bIesProfili ? Ayar->Siddet : Ayar->Siddet * Ayar->DuzIsikKazanci);
			F->SetAttenuationRadius(Ayar->Menzil);
			F->SetInnerConeAngle(Ayar->IcKoni);
			F->SetOuterConeAngle(FMath::Max(Ayar->DisKoni, Ayar->IcKoni));
			if (UAudioFunctionLibrary::HaritaNo(this) > 0) { F->SetInnerConeAngle(7.f); F->SetOuterConeAngle(34.f); }   // yeni haritalar: biraz dar huni
		}
		F->SetSourceRadius(Ayar->KaynakYaricap);
		F->SetIndirectLightingIntensity(FMath::Max(0.f, CVarFenerDolayli.GetValueOnGameThread()));   // 18.12: sektirme payi kisildi; fener tum odayi doldurup fenersiz atmosferi bozmasin
		F->SetUseInverseSquaredFalloff(true);   // gerçekçi ters-kare sönme
		F->SetCastShadows(true);                // gölge atan TEK ışık ana fener; dolgular gölgesiz
		F->SetVolumetricScatteringIntensity(Ayar->SisIsigi);   // sis varsa ışık süzmesi (huzme); 0 = yok
		F->SetSpecularScale(Ayar->YansimaOlcegi);   // ayardan (varsayilan 0.55): yuzeyde hafif parlama; dolgu/alt dolgu/sekme isiklari SPEKULER 0 kalir
		if (Ayar->Sicaklik > 0.f)
		{
			F->SetUseTemperature(true);
			F->SetTemperature(Ayar->Sicaklik);   // beyaz ışık için 6500 K
		}   // küçük kaynak = doğal kontak gölgesi
		// Fener konumu: kamera-yerel ofset (ileri, sag, yukari) ayardan; BP degistirilmeden kodla uygulanir.
		if (UCameraComponent* KamO = Sahip->FindComponentByClass<UCameraComponent>())
		{
			const FTransform KTO = KamO->GetComponentTransform();
			F->SetWorldLocation(KTO.TransformPosition(FVector(Ayar->FenerOfsetIleri, Ayar->FenerOfsetSag, Ayar->FenerOfsetYukari)));
		}
		// Merkezleme (BİR KEZ, sabit): fener kameradan ofsetli olduğu için ışık diski ekranın altına/yanına düşüyordu.
		// Işığı kameranın tam önündeki 400 cm'lik noktaya çevir. Kamera uzayında hesaplanır; bir kez ayarlanır,
		// sonrasında ışık eskisi gibi ebeveyniyle (hareket/sallanma) birlikte gider.
		bool bMerkezlendi = false;
		if (UCameraComponent* Kam = Sahip->FindComponentByClass<UCameraComponent>())
		{
			const FTransform KT = Kam->GetComponentTransform();
			const FVector LambaYerel = KT.InverseTransformPosition(F->GetComponentLocation());
			const FVector HedefYerel(400.f, 0.f, 0.f);
			const FVector YonDunya = KT.TransformVectorNoScale(HedefYerel - LambaYerel);
			if (!YonDunya.IsNearlyZero())
			{
				F->SetWorldRotation(YonDunya.Rotation());
				bMerkezlendi = true;
			}
		}
		if (!bMerkezlendi && !FMath::IsNearlyZero(Ayar->AnaPitch))
		{
			F->AddLocalRotation(FRotator(Ayar->AnaPitch, 0.f, 0.f));
		}
	}

	UE_LOG(LogTemp, Log, TEXT("FenerPili: fener %s, sure %.0f s, yetki %s"),
		Fener.IsValid() ? TEXT("bulundu") : TEXT("YOK"),
		ToplamSureSaniye,
		Sahip->HasAuthority() ? TEXT("evet") : TEXT("hayir"));
}

bool UFenerPili::YerelMi() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	return !Pawn || Pawn->IsLocallyControlled();
}

void UFenerPili::GostergeKur()
{
	if (Gosterge.IsValid() || !GostergeSinifi || !YerelMi())
	{
		return;
	}

	const APawn* Pawn = Cast<APawn>(GetOwner());
	APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : GetWorld()->GetFirstPlayerController();
	if (!PC)
	{
		return;
	}

	if (UFenerPiliWidget* W = CreateWidget<UFenerPiliWidget>(PC, GostergeSinifi))
	{
		W->AddToViewport();
		Gosterge = W;
		W->Guncelle(Yuzde, Renk());
	}
}

void UFenerPili::HalkaKur()
{
	if (Halka.IsValid() || !YerelMi() || !GEngine || !GEngine->GameViewport)
	{
		return;
	}
	Halka = SNew(SDevourFenerHalka);
	GEngine->GameViewport->AddViewportWidgetContent(Halka.ToSharedRef(), 60);
	Halka->Ayarla(Yuzde, FenerIsikAcikMi(), Renk());
}

void UFenerPili::EndPlay(const EEndPlayReason::Type Sebep)
{
	if (Halka.IsValid())
	{
		if (GEngine && GEngine->GameViewport)
		{
			GEngine->GameViewport->RemoveViewportWidgetContent(Halka.ToSharedRef());
		}
		Halka.Reset();
	}
	Super::EndPlay(Sebep);
}

void UFenerPili::GostergeGuncelle()
{
	if (UFenerPiliWidget* W = Gosterge.Get())
	{
		W->Guncelle(Yuzde, Renk());
	}
}

FLinearColor UFenerPili::Renk() const
{
	if (Yuzde < KirmiziEsik)
	{
		return RenkKirmizi;
	}
	if (Yuzde < TuruncuEsik)
	{
		return RenkTuruncu;
	}
	return RenkYesil;
}

void UFenerPili::Doldur(float Miktar)
{
	AActor* Sahip = GetOwner();
	if (!Sahip || !Sahip->HasAuthority())
	{
		return;
	}

	Yuzde = FMath::Clamp(Yuzde + Miktar, 0.f, 1.f);
	GostergeGuncelle();
}

bool UFenerPili::FenerIsikAcikMi() const
{
	const USpotLightComponent* F = Fener.Get();
	return F && F->GetVisibleFlag();
}

bool UFenerPili::FenerAcikMi() const
{
	const AActor* Sahip = GetOwner();
	if (Sahip && Sahip->HasAuthority())
	{
		return bFenerAcikSunucu && Yuzde > 0.f;
	}
	return FenerIsikAcikMi();
}

// Yere bakış dolgusu: ana fenerin altına/üstüne eklenen, gölgesiz GENİŞ spot. Bakış aşağı indikçe yumuşakça açılır.
// Ana fener ışığına, yay koluna (FlashlightLag) ve BP'ye dokunmaz; ışık çalışma anında bir kez oluşturulur ve ana spot'a bağlanır.
void UFenerPili::YerDolguGuncelle(USpotLightComponent* Ana, float AnaSiddet, float DeltaSeconds)
{
	if (!Ana)
	{
		return;
	}
	// Jumpscare durumu KIZIN (AMyCharacter) üzerinde tutulur, oyuncunun değil: dünyadaki herhangi bir kız jumpscare'deyse dolgu kapanır.
	YerJsKontrol -= DeltaSeconds;
	if (YerJsKontrol <= 0.f)
	{
		YerJsKontrol = 0.2f;
		bYerJs = false;
		for (TActorIterator<AMyCharacter> It(GetWorld()); It; ++It)
		{
			if (It->JumpscareAktifMi())
			{
				bYerJs = true;
				break;
			}
		}
	}
	const bool bJs = bYerJs;
	const bool bAcik = bYereBakisGenislet && CVarFenerYereBakis.GetValueOnGameThread() > 0 && CVarFenerSabit.GetValueOnGameThread() <= 0 && Ana->IsVisible() && !bJs;

	// Bakış açısı: fenerin ileri vektörünün Z'sinden (aşağı = pozitif). 0 = düz, 90 = tam aşağı.
	const float Asagi = FMath::Clamp(-Ana->GetForwardVector().Z, 0.f, 1.f);
	const float PitchDerece = FMath::RadiansToDegrees(FMath::Asin(Asagi));
	const float Bas = FMath::Min(YereBakisBaslangic, YereBakisTam - 1.f);
	const float Taban = GetDefault<UMahzenFenerAyar>()->DolguTabani;   // düz bakarken de geniş dolgu hafifçe açık (yerdeki ışık havuzu dar kalmasın)
	const float Hedef = bAcik ? FMath::Max(Taban, FMath::SmoothStep(Bas, YereBakisTam, PitchDerece)) : 0.f;
	YerFaktor = FMath::FInterpTo(YerFaktor, Hedef, DeltaSeconds, 6.f);

	USpotLightComponent* D = YerDolgu.Get();
	if (!D)
	{
		if (YerFaktor < 0.01f || !GetOwner())
		{
			return;   // ihtiyaç olana kadar oluşturma
		}
		D = NewObject<USpotLightComponent>(GetOwner(), NAME_None, RF_Transient);
		D->SetMobility(EComponentMobility::Movable);
		D->SetCastShadows(false);
		D->SetVolumetricScatteringIntensity(0.f);   // hacimsel sis ışını çizmesin
		D->SetSpecularScale(0.f);
		D->SetUseInverseSquaredFalloff(true);
		D->SetIndirectLightingIntensity(0.f);   // dolgu yalnız görünür yeri doldurur, odayı sektirmeyle aydınlatmaz
		D->SetInnerConeAngle(GetDefault<UMahzenFenerAyar>()->DolguIcKoni);
		D->SetOuterConeAngle(FMath::Min(GetDefault<UMahzenFenerAyar>()->DolguDisKoni, 80.f));
		D->SetAttenuationRadius(GetDefault<UMahzenFenerAyar>()->DolguMenzil);
		D->SetUseTemperature(Ana->bUseTemperature);
		D->SetTemperature(Ana->Temperature);
		D->SetLightColor(Ana->GetLightColor());
		D->LightingChannels = Ana->LightingChannels;
		D->RegisterComponent();
		D->AttachToComponent(Ana, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		D->SetIntensity(0.f);
		D->SetVisibility(false);
		YerDolgu = D;
	}

	// Ayarlar canlı değişebilsin (editörden bileşen değerleri).
	D->SetInnerConeAngle(GetDefault<UMahzenFenerAyar>()->DolguIcKoni);
	D->SetOuterConeAngle(FMath::Min(GetDefault<UMahzenFenerAyar>()->DolguDisKoni, 80.f));
	D->SetAttenuationRadius(GetDefault<UMahzenFenerAyar>()->DolguMenzil);
	D->LightingChannels = Ana->LightingChannels;
	const UMahzenFenerAyar* DAyar = GetDefault<UMahzenFenerAyar>();
	// Dolgu, ana fenerin (mesafe dengelemesi dahil) şiddetini oranlar: mesafe hesabı yok, halkalara kadar her yerde aynı oranda yanar.
	const float Siddet = AnaSiddet * DAyar->DolguOrani * FMath::Max(0.f, CVarFenerYereOran.GetValueOnGameThread()) * YerFaktor;
	D->SetVisibility(YerFaktor > 0.01f && bAcik);
	D->SetIntensity(Siddet);
}

UPointLightComponent* UFenerPili::NoktaIsigiYap(USceneComponent* Ebeveyn, const FVector& Goreli)
{
	UPointLightComponent* P = NewObject<UPointLightComponent>(GetOwner(), NAME_None, RF_Transient);
	P->SetMobility(EComponentMobility::Movable);
	P->SetCastShadows(false);                    // gölge atan ışık sayısı artmaz
	P->SetVolumetricScatteringIntensity(0.f);    // sis ışını / bulut yok
	P->SetSpecularScale(0.f);
	P->SetUseInverseSquaredFalloff(true);
	P->SetIndirectLightingIntensity(0.f);        // yardımcı noktalar odayı sektirmeyle aydınlatmasın
	P->SetIntensity(0.f);
	P->SetVisibility(false);
	P->RegisterComponent();
	P->AttachToComponent(Ebeveyn, FAttachmentTransformRules::KeepRelativeTransform);
	P->SetRelativeLocation(Goreli);
	return P;
}

// Kol ve fener gövdesi ana fenere 10-40 cm uzaklıkta: ışıkla aydınlanınca ekranın sağ alt köşesinde parlak leke oluyordu.
// Bu meshleri ışık kanalı 1'e taşırız; fener/dolgu/ortam ışıkları kanal 0'dadır, yani bu meshlere ışık düşmez.
void UFenerPili::KanalAyarla(USpotLightComponent* Ana)
{
	bKanalAyarlandi = true;

	// Lens camı (M_Glass_Flashlight) saf emissive: yerel oyuncunun ekranının sağ altında sürekli parlak nokta yapıyordu.
	// Fener meshinin cam malzemesinin "Value" çarpanını ayardaki değere indir (yalnız bu ekran; başkaları kendi ekranında görür).
	if (Ana)
	{
		if (UStaticMeshComponent* FenerMesh = Cast<UStaticMeshComponent>(Ana->GetAttachParent()))
		{
			for (int32 I = 0; I < FenerMesh->GetNumMaterials(); ++I)
			{
				const UMaterialInterface* M = FenerMesh->GetMaterial(I);
				if (M && M->GetName().Contains(TEXT("Glass")))
				{
					if (UMaterialInstanceDynamic* D = FenerMesh->CreateAndSetMaterialInstanceDynamic(I))
					{
						D->SetScalarParameterValue(TEXT("Value"), GetDefault<UMahzenFenerAyar>()->LensParlaklik);
					}
				}
			}
		}
	}

	if (!GetOwner() || GetDefault<UMahzenFenerAyar>()->bElMeshiAydinlansin)
	{
		return;
	}
	TArray<UMeshComponent*> Meshler;
	GetOwner()->GetComponents<UMeshComponent>(Meshler);
	for (UMeshComponent* M : Meshler)
	{
		if (M && (M->bOnlyOwnerSee || (Ana && Ana->IsAttachedTo(M))))
		{
			M->SetLightingChannels(false, true, false);
		}
	}
}

void UFenerPili::IsikTakimiGuncelle(USpotLightComponent* Ana, float AnaSiddet, bool bVurdu, const FVector& VNokta, const FVector& VNormal, float DeltaSeconds)
{
	AActor* Sahip = GetOwner();
	if (!Ana || !Sahip || TemelSiddet <= 0.f)
	{
		return;
	}
	const UMahzenFenerAyar* A = GetDefault<UMahzenFenerAyar>();
	UCameraComponent* Kam = Sahip->FindComponentByClass<UCameraComponent>();
	USceneComponent* Ebeveyn = Kam ? static_cast<USceneComponent*>(Kam) : Sahip->GetRootComponent();
	if (!Ebeveyn)
	{
		return;
	}
	const bool bTakim = CVarIsikTakimi.GetValueOnGameThread() > 0 && !bYerJs;
	const bool bFenerAcik = Ana->IsVisible();

	// Ana fenerin tepe şiddeti (IES çekirdeği ~30x düz spot). Yüzdeler bunun üzerinden: 1% = TepeYuzde.
	// IES kapalıyken (varsayılan) çekirdek düz spot kadardır: yüzde doğrudan ana şiddetin yüzdesi.
	const float IesKazanc = A->bIesProfili ? 30.f : 1.f;
	const float TepeYuzde = TemelSiddet * FenerGenelCarpan(this) * A->ParlaklikCarpani * IesKazanc * 0.01f;
	// Yakın yüzey kısması + titreme + pil: ana fenerin gerçekte uygulanan oranı (0-1). Dolgular aynı kurala uyar.
	const float Oran = FMath::Clamp(AnaSiddet / FMath::Max(1.f, TemelSiddet * FenerGenelCarpan(this) * A->ParlaklikCarpani), 0.f, 1.f);

	// --- Kamera altı minik dolgu: yakın zemini tamamen siyah bırakmaz ---
	if (bTakim && A->AltDolguYuzde > 0.f && !AltDolgu.IsValid())
	{
		AltDolgu = NoktaIsigiYap(Ebeveyn, FVector(25.f, 0.f, -35.f));
	}
	if (UPointLightComponent* D = AltDolgu.Get())
	{
		D->SetAttenuationRadius(A->AltDolguMenzil);
		D->LightingChannels = Ana->LightingChannels;
		D->SetUseTemperature(Ana->bUseTemperature);
		D->SetTemperature(Ana->Temperature);
		D->SetLightColor(Ana->GetLightColor());
		const bool bAc = bTakim && bFenerAcik && A->AltDolguYuzde > 0.f;
		D->SetIntensity(bAc ? A->AltDolguYuzde * TepeYuzde * FMath::Max(0.f, CVarAltDolgu.GetValueOnGameThread()) * Oran : 0.f);
		D->SetVisibility(bAc);
	}

	// --- Ortam tabanı: fener KAPALIYKEN de siluetleri seçtirir (GI kapalı olduğu için sahnede ortam ışığı yok) ---
	if (bTakim && A->OrtamYuzde > 0.f && !OrtamIsigi.IsValid())
	{
		OrtamIsigi = NoktaIsigiYap(Ebeveyn, FVector::ZeroVector);
	}
	if (UPointLightComponent* O = OrtamIsigi.Get())
	{
		O->SetAttenuationRadius(A->OrtamMenzil);
		O->LightingChannels = Ana->LightingChannels;
		O->SetUseTemperature(false);
		O->SetLightColor(A->OrtamRenk);
		const bool bAc = bTakim && A->OrtamYuzde > 0.f;
		// Çok yakın duvarda kamera ışığı patlamasın diye yakın kısma oranı (en az %25) uygulanır.
		O->SetIntensity(bAc ? A->OrtamYuzde * TepeYuzde * FMath::Max(0.f, CVarOrtam.GetValueOnGameThread()) * FMath::Clamp(YakinOran, 0.25f, 1.f) : 0.f);
		O->SetVisibility(bAc);
	}

	// --- Sahte sekme: GI kapalı; ışığın çarptığı noktada, yüzeyden 35 cm içeride zayıf gölgesiz dolgu ---
	const bool bSekmeAc = bTakim && A->SekmeYuzde > 0.f && bFenerAcik && bVurdu;
	SekmeFaktor = FMath::FInterpTo(SekmeFaktor, bSekmeAc ? 1.f : 0.f, DeltaSeconds, 6.f);
	if (SekmeFaktor > 0.01f && !Sekme.IsValid())
	{
		Sekme = NoktaIsigiYap(Ebeveyn, FVector::ZeroVector);
	}
	if (UPointLightComponent* S = Sekme.Get())
	{
		if (bSekmeAc)
		{
			const FVector Hedef = VNokta + VNormal * 35.f;
			const FVector Simdi = S->GetComponentLocation();
			S->SetWorldLocation(FVector(FMath::VInterpTo(Simdi, Hedef, DeltaSeconds, 14.f)));
		}
		S->SetAttenuationRadius(A->SekmeMenzil);
		S->LightingChannels = Ana->LightingChannels;
		S->SetUseTemperature(false);
		S->SetLightColor(A->SekmeRenk);
		S->SetIntensity(A->SekmeYuzde * TepeYuzde * FMath::Max(0.f, CVarSekme.GetValueOnGameThread()) * Oran * SekmeFaktor);
		S->SetVisibility(SekmeFaktor > 0.01f);
	}
}
void UFenerPili::FeneriKapat()
{
	if (USpotLightComponent* F = Fener.Get())
	{
		F->SetVisibility(false);
	}

	// Blueprint'teki `FenerAcik` adının tersine "sıradaki basış ışığı yakar mı" demek (ölçüldü 24.12: ışık açıkken false,
	// kapalıyken true). Işığı koddan kapatınca true olmalı, yoksa ilk K boşa gider.
	if (AActor* Sahip = GetOwner())
	{
		if (FBoolProperty* P = FindFProperty<FBoolProperty>(Sahip->GetClass(), TEXT("FenerAcik")))
		{
			P->SetPropertyValue_InContainer(Sahip, true);
		}
	}
}

void UFenerPili::OlduKapat()
{
	const AActor* Sahip = GetOwner();
	if (!Sahip || !Sahip->HasAuthority())
	{
		return;
	}

	Yuzde = 0.f;
	bFenerAcikSunucu = false;
	if (USpotLightComponent* F = Fener.Get())
	{
		F->SetVisibility(false);
	}

	// Sunucuda OnRep çağrılmaz; ev sahibi öldüyse yerel göstergeyi/ışığı elle güncelle.
	if (YerelMi())
	{
		OnRep_Yuzde();
	}
}

void UFenerPili::FenerCal()
{
	const AActor* Sahip = GetOwner();
	if (!Sahip || !Sahip->HasAuthority() || bFenerCalindi)
	{
		return;
	}
	bFenerCalindi = true;
	bFenerAcikSunucu = false;
	ElFeneriGorunur(false);
	if (YerelMi())
	{
		OnRep_FenerCalindi();   // sunucuda OnRep cagrilmaz: sahip yerel ise elle
	}
	else if (USpotLightComponent* F = Fener.Get())
	{
		F->SetVisibility(false);
	}
}

void UFenerPili::ElFeneriGorunur(bool bGorunur)
{
	if (!YerelMi()) return;
	if (USpotLightComponent* F = Fener.Get())
	{
		if (USceneComponent* Model = F->GetAttachParent())
		{
			Model->SetVisibility(bGorunur, false);      // ısık (çocuk) kendi görünürlüğünü korur
		}
	}
}

void UFenerPili::FenerGeriVer()
{
	const AActor* Sahip = GetOwner();
	if (!Sahip || !Sahip->HasAuthority())
	{
		return;
	}
	bFenerCalindi = false;
	ElFeneriGorunur(true);
	if (YerelMi())
	{
		OnRep_FenerCalindi();   // sunucuda OnRep cagrilmaz: ayni esitleme (isik kapali + BP bayragi) elle; ilk K tusu feneri acar
	}
}

void UFenerPili::OnRep_FenerCalindi()
{
	ElFeneriGorunur(!bFenerCalindi);
	// Fener calindi / geri verildi: sahip istemcide isigi sondur VE BP'nin FenerAcik bayragini isikla esitle. Isik zaten kapali olsa
	// bile bayrak True kalabiliyordu (bayat): geri verilince ilk K "kapat" sayilip isik yanmiyordu. Geri verilince oyuncu tusla acar.
	if (YerelMi())
	{
		FeneriKapat();
	}
}

void UFenerPili::ServerFenerDurumu_Implementation(bool bAcik)
{
	// Pili bitmiş oyuncunun feneri açık sayılmaz.
	bFenerAcikSunucu = bAcik && Yuzde > 0.f && !bFenerCalindi;

	// Sunucudaki kopyada ışık da yansın: kızın koni ve görüş hesabı bu ışığı kullanır.
	if (USpotLightComponent* F = Fener.Get())
	{
		F->SetVisibility(bFenerAcikSunucu);
	}
}

void UFenerPili::OnRep_Yuzde()
{
	GostergeGuncelle();

	// Sahip istemcide: pil sunucuda bitti, ışığı söndür.
	if (YerelMi() && Engelli() && FenerIsikAcikMi())
	{
		FeneriKapat();
	}
}

void UFenerPili::OnRep_FenerAcik()
{
	// Başkasının pawn'ında ışığı sunucunun gerçeğine göre aç/kapa. Yerel oyuncu kendi ışığını kendi yönetir.
	if (YerelMi())
	{
		return;
	}
	if (USpotLightComponent* F = Fener.Get())
	{
		F->SetVisibility(bFenerAcikSunucu);
	}
}

float UFenerPili::EnYakinKizMesafesi()
{
	const AActor* Sahip = GetOwner();
	UWorld* Dunya = GetWorld();
	EnYakinKiz = nullptr;
	if (!Sahip || !Dunya)
	{
		return -1.f;
	}
	float En = -1.f;
	for (TActorIterator<AMyCharacter> It(Dunya); It; ++It)
	{
		AMyCharacter* Kiz = *It;
		if (!Kiz || Kiz->IsHidden())   // jumpscare/halüsinasyon sırasında gizli kız sayılmaz
		{
			continue;
		}
		const float D = FVector::Dist(Kiz->GetActorLocation(), Sahip->GetActorLocation());
		if (En < 0.f || D < En)
		{
			En = D;
			EnYakinKiz = Kiz;
		}
	}
	return En;
}

void UFenerPili::GeceGorusuUygula(UCameraComponent* Kam, bool bAc)
{
	if (!Kam)
	{
		return;
	}
	FPostProcessSettings& PP = Kam->PostProcessSettings;
	GeceGorusuAktif = bAc;   // görünüm post-process'i bu sırada grain/tint'e dokunmaz
	if (bAc && !bGGUygulandi)
	{
		bGGUygulandi = true;
		bGGEskiTintVar = PP.bOverride_SceneColorTint;   GGEskiTint = PP.SceneColorTint;
		bGGEskiGrainVar = PP.bOverride_FilmGrainIntensity; GGEskiGrain = PP.FilmGrainIntensity;
		bGGEskiPozVar = PP.bOverride_AutoExposureBias;  GGEskiPoz = PP.AutoExposureBias;
		PP.bOverride_SceneColorTint = true;      PP.SceneColorTint = FLinearColor(0.55f, 1.0f, 0.6f, 1.0f);   // yeşilimsi kamera
		PP.bOverride_FilmGrainIntensity = true;  PP.FilmGrainIntensity = 0.85f;
		PP.bOverride_AutoExposureBias = true;    PP.AutoExposureBias = GGEskiPoz + 1.2f;
	}
	else if (!bAc && bGGUygulandi)
	{
		bGGUygulandi = false;
		PP.bOverride_SceneColorTint = bGGEskiTintVar;      PP.SceneColorTint = GGEskiTint;
		PP.bOverride_FilmGrainIntensity = bGGEskiGrainVar; PP.FilmGrainIntensity = GGEskiGrain;
		PP.bOverride_AutoExposureBias = bGGEskiPozVar;     PP.AutoExposureBias = GGEskiPoz;
	}
}

// Oyuncunun bulunduğu mekânın türü (EFenerMekan). Öncelik: konsol zorlaması > elle yerleştirilmiş hacim >
// harita alt sisteminin bölgesi (adında "merdiven"/"koridor" geçerse o; değilse ızgara alanına göre salon/oda) > normal oda.
int32 UFenerPili::MekanBul()
{
	const int32 Zorla = CVarFenerMekanProfil.GetValueOnGameThread();
	if (Zorla >= 0 && Zorla <= 3)
	{
		return Zorla;
	}
	const AActor* Sahip = GetOwner();
	UWorld* Dunya = GetWorld();
	if (!Sahip || !Dunya)
	{
		return static_cast<int32>(EFenerMekan::Oda);
	}
	const FVector Konum = Sahip->GetActorLocation();

	for (TActorIterator<AFenerProfilHacmi> It(Dunya); It; ++It)
	{
		if (It->Kapsiyor(Konum))
		{
			return static_cast<int32>(It->Mekan);
		}
	}

	if (UMahzenHaritaAltSistemi* Harita = Dunya->GetSubsystem<UMahzenHaritaAltSistemi>())
	{
		if (Harita->Hazir())
		{
			const int32 Bolge = Harita->BolgeNo(Konum);
			if (Bolge != INDEX_NONE)
			{
				if (const int32* Var = BolgeSinifi.Find(Bolge))
				{
					return *Var;
				}
				const FString Ad = Harita->BolgeAdi(Bolge);
				EFenerMekan Sinif = EFenerMekan::Oda;
				if (Ad.Contains(TEXT("merdiven"), ESearchCase::IgnoreCase))
				{
					Sinif = EFenerMekan::Merdiven;
				}
				else if (Ad.Contains(TEXT("koridor"), ESearchCase::IgnoreCase))
				{
					Sinif = EFenerMekan::Koridor;
				}
				else
				{
					// Izgarada bu bölgeye ait hücreleri say (her hücre Adim x Adim cm); büyükse salon.
					int32 Hucre = 0;
					for (const int32 B : Harita->GetHucreler())
					{
						if (B == Bolge)
						{
							++Hucre;
						}
					}
					const float HucreM2 = FMath::Square(Harita->GetAdim() * 0.01f);
					if (Hucre * HucreM2 >= GetDefault<UMahzenFenerAyar>()->BuyukSalonAlani)
					{
						Sinif = EFenerMekan::Salon;
					}
				}
				BolgeSinifi.Add(Bolge, static_cast<int32>(Sinif));
				return static_cast<int32>(Sinif);
			}
		}
	}
	return static_cast<int32>(EFenerMekan::Oda);
}

// Profil değerlerine yumuşak geçiş + düşük pil zayıflatması. TemelSiddet'i (profil şiddeti) ve ana ışığın
// konisini/menzilini yazar. Yalnız yerel ekran; replikasyon yok.
void UFenerPili::MekanProfilGuncelle(float DeltaSeconds, USpotLightComponent* F)
{
	const UMahzenFenerAyar* A = GetDefault<UMahzenFenerAyar>();
	MekanSayac -= DeltaSeconds;
	if (MekanSayac <= 0.f)
	{
		MekanSayac = 0.25f;
		MekanHedef = MekanBul();
	}
	const FFenerProfilDeger Hedef = A->ProfilDegeri(static_cast<EFenerMekan>(FMath::Clamp(MekanHedef, 0, 3)));
	// FInterpTo hızı k ise ~3/k sn'de %95'e varır: geçiş süresine göre.
	const float Hiz = A->ProfilGecisSuresi > 0.05f ? 3.f / A->ProfilGecisSuresi : 1000.f;
	if (ProfSiddet < 0.f)
	{
		ProfSiddet = Hedef.Siddet;
		ProfIc = Hedef.IcKoni;
		ProfDis = Hedef.DisKoni;
		ProfMenzil = Hedef.Menzil;
	}
	else
	{
		ProfSiddet = FMath::FInterpTo(ProfSiddet, Hedef.Siddet, DeltaSeconds, Hiz);
		ProfIc = FMath::FInterpTo(ProfIc, Hedef.IcKoni, DeltaSeconds, Hiz);
		ProfDis = FMath::FInterpTo(ProfDis, Hedef.DisKoni, DeltaSeconds, Hiz);
		ProfMenzil = FMath::FInterpTo(ProfMenzil, Hedef.Menzil, DeltaSeconds, Hiz);
	}

	// Düşük pil: şiddet x0.65, koni %10 dar (yumuşak geçişle). Pil bitince (Yuzde 0) fener zaten kapalı.
	const bool bPilDusuk = Yuzde > 0.f && Yuzde < A->PilDusukEsik;
	PilFaktor = FMath::FInterpTo(PilFaktor, bPilDusuk ? 1.f : 0.f, DeltaSeconds, Hiz);
	const float PilSiddet = FMath::Lerp(1.f, A->PilDusukSiddet, PilFaktor);
	const float PilKoni = FMath::Lerp(1.f, A->PilDusukKoni, PilFaktor);

	TemelSiddet = ProfSiddet * A->ProfilSiddetOlcegi * FMath::Max(0.f, CVarFenerProfilOlcek.GetValueOnGameThread()) * PilSiddet;

	// Koni: profil x pil x mod (ModAtmosferi.KoniCarpan buraya gelir). Motor sınırı 80°.
	const float KoniK = ModKoniCarpani * PilKoni;
	const float Ic = FMath::Clamp(ProfIc * KoniK, 1.f, 80.f);
	const float Dis = FMath::Clamp(FMath::Max(ProfDis * KoniK, Ic), 1.f, 80.f);
	F->SetInnerConeAngle(Ic);
	F->SetOuterConeAngle(Dis);
	F->SetAttenuationRadius(ProfMenzil);
}

void UFenerPili::TickComponent(float DeltaSeconds, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaSeconds, TickType, ThisTickFunction);

	AActor* Sahip = GetOwner();
	if (!Sahip)
	{
		return;
	}

	// Pil göstergesi yalnız oynanışta görünür (ana menü, giriş sekansı, ölüm ekranında HUD sızmasın).
	if (UUserWidget* GW = Gosterge.Get())
	{
		// 29.11: eski sol alt WBP pil göstergesi yerine Devour tarzı sağ üst halka (mahzen.EskiPilGostergesi 1 ile eski de görünür).
		static TAutoConsoleVariable<int32> CVarEskiPil(TEXT("mahzen.EskiPilGostergesi"), 0, TEXT("1: eski sol alt pil gostergesi (WBP_FenerPili) da gorunur, 0: yalniz yeni sag ust halka."));
		const ESlateVisibility Hedef = (UOyunDurumu::Mod() == EOyunModu::Oynanis && CVarEskiPil.GetValueOnGameThread() != 0) ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
		if (GW->GetVisibility() != Hedef) { GW->SetVisibility(Hedef); }
	}
	if (Halka.IsValid())
	{
		Halka->Ayarla(Yuzde, FenerIsikAcikMi(), Renk());
		Halka->SetVisibility(UEnvanterEkrani::Aktif() || SelimSahnesi(GetWorld()) ? EVisibility::Collapsed : EVisibility::HitTestInvisible);   // 23.12
		// Sol üst taşınan eşya simgesi: ortak görev çantasındaki son eşya.
		if (const AGorevYoneticisi* GY = AGorevYoneticisi::Bul(this))
		{
			const TArray<FName>& Canta = GY->EsyalariOku();
			Halka->EsyaAyarla(Canta.Num() > 0 ? Canta.Last().ToString() : FString());
		}
	}

	// Devour tarzı: fener ışığı kameranın arkasından gecikmeli takip eder (yay kolu dönme gecikmesi). Varsayılan 7 -> 4.5: daha belirgin süzülme.
	if (YerelMi())
	{
		static TAutoConsoleVariable<float> CVarFenerLag(TEXT("mahzen.FenerLagHizi"), 4.5f, TEXT("Fener isigi kamera takip gecikmesi (yay kolu rotation lag hizi): dusuk = daha cok gecikme/suzulme, 0 = degistirme."));
		const float Hiz = CVarFenerLag.GetValueOnGameThread();
		if (Hiz > 0.f)
		{
			TInlineComponentArray<USpringArmComponent*> Kollar(Sahip);
			for (USpringArmComponent* Kol : Kollar)
			{
				if (Kol && Kol->GetFName() == TEXT("FlashlightLag") && !FMath::IsNearlyEqual(Kol->CameraRotationLagSpeed, Hiz))
				{
					Kol->bEnableCameraRotationLag = true;
					Kol->CameraRotationLagSpeed = Hiz;
				}
			}
		}
	}

	// Merkezleme (mesafeye göre): lamba kameradan ofsetli (~40 ön, 27 sağ, 14 aşağı) olduğu için ışık diski
	// yakın yüzeylerde ekran ortasından kayıyordu. Işığı kameranın baktığı noktaya çevir; ama yay kolunun
	// (FlashlightLag) gecikmeli sallanması korunur: sallanma farkı (dünya uzayı kuaterniyonu) sonradan eklenir.
	if (YerelMi())
	{
		USpotLightComponent* F = Fener.Get();
		UCameraComponent* Kam = F ? Sahip->FindComponentByClass<UCameraComponent>() : nullptr;
		if (F && Kam)
		{
			static TWeakObjectPtr<const UFenerPili> SRef;
			static FQuat SRel = FQuat::Identity;   // ebeveynin kameraya göre dinlenme duruşu
			static float SMesafe = 400.f;
				static FQuat SERot = FQuat::Identity;
				static FVector SEKonum = FVector::ZeroVector;
				static TAutoConsoleVariable<int32> CVarFenerEski(TEXT("mahzen.FenerEskiSistem"), 1, TEXT("1: eski sistem (24.09 / Slender): fener konumu ve yonu SABIT, yalniz yay kolu gecikmesi + yurume salinimi hareket ettirir; yuzeye gore yeniden nisan/duvar cekme YOK. 0: sonradan eklenen merkezleme + duvar kontrolu."));
			USceneComponent* Ebeveyn = F->GetAttachParent();
			const FQuat KQ = Kam->GetComponentQuat();
			const FQuat PQ = Ebeveyn ? Ebeveyn->GetComponentQuat() : F->GetComponentQuat();
			if (SRef.Get() != this)
			{
				SRef = this;
				SRel = KQ.Inverse() * PQ;
					SERot = F->GetRelativeRotation().Quaternion();   // 06.12 eski sistem: BeginPlay'de kurulan sabit konum/yön
					SEKonum = F->GetRelativeLocation();
				SMesafe = 400.f;
			}
			const FQuat Sallanma = PQ * (KQ * SRel).Inverse();

			const FVector KBas = Kam->GetComponentLocation();
			const FVector KIleri = Kam->GetForwardVector();
			FHitResult KVurus;
			FCollisionQueryParams KPar(SCENE_QUERY_STAT(FenerMerkez), false, Sahip);
			const bool bK = GetWorld()->LineTraceSingleByChannel(KVurus, KBas, KBas + KIleri * 1500.f, ECC_Visibility, KPar);
			const bool bSabitFener = CVarFenerSabit.GetValueOnGameThread() > 0;   // mahzen.FenerSabit: hedef mesafe sabit, ışık yüzeye göre kaymaz
				const float Ham = (bK && !bSabitFener) ? FMath::Clamp(KVurus.Distance, 70.f, 1500.f) : 1500.f;
			SMesafe = FMath::FInterpTo(SMesafe, Ham, DeltaSeconds, 12.f);
			const FVector Hedef = KBas + KIleri * SMesafe;
			const FQuat AimTam = (Hedef - F->GetComponentLocation()).ToOrientationQuat();
						// MerkezlemeOrani: 0 = kameraya paralel, 1 = tam merkezleme. 250 cm ve uzagi tam merkezleme; yakinda (<=100 cm) MerkezlemeOrani'na yumusak gecis.
				const float MerkezOran = FMath::Lerp(FMath::Clamp(GetDefault<UMahzenFenerAyar>()->MerkezlemeOrani, 0.f, 1.f), 1.f, FMath::SmoothStep(100.f, 250.f, SMesafe));
				FQuat Aim = FQuat::Slerp(KQ, AimTam, MerkezOran);
			// Ana pitch (varsayılan −7°): koniyi hafif aşağı eğer, zemin kameraya kadar aydınlık kalır.
			const float AnaPitchDerece = GetDefault<UMahzenFenerAyar>()->AnaPitch;
			if (!FMath::IsNearlyZero(AnaPitchDerece))
			{
				Aim = Aim * FRotator(AnaPitchDerece, 0.f, 0.f).Quaternion();
			}
			FQuat SalinimQ = FQuat::Identity;
			// 06.12 Yürürken hafif fener salınımı (Slender: The Arrival, vVN7-KtC-rI): 3 ayrı 10 sn'lik yürüyüş ölçümünde disk merkezi
			// ~1 Hz'de, ekran yüksekliğinin %3-6'sı (std) kadar salındı (~±2-3 derece). Hıza bağlı genlik; dururken sıfır.
			// Ölçüm sıkıştırılmış videodan ve sahne içeriğiyle karışık: değerler tahmindir, CVar'larla ince ayar yapılır.
			{
				static TAutoConsoleVariable<float> CVarFenerYurume(TEXT("mahzen.FenerYurumeSalinim"), 1.f, TEXT("Yurume fener salinimi carpani (0 = kapali, 1 = Slender olcumu, 2 = iki kat)."));
				static TAutoConsoleVariable<float> CVarFenerYurumeYaw(TEXT("mahzen.FenerYurumeYaw"), 2.2f, TEXT("Yurume salinimi yatay genlik (derece)."));
				static TAutoConsoleVariable<float> CVarFenerYurumePitch(TEXT("mahzen.FenerYurumePitch"), 1.6f, TEXT("Yurume salinimi dikey genlik (derece)."));
				static TAutoConsoleVariable<float> CVarFenerYurumeHz(TEXT("mahzen.FenerYurumeHz"), 1.1f, TEXT("Yurume salinimi temel frekansi (Hz, tam hizda 1.3 kati)."));
				static float YFaz = 0.f;
				static float YGenlik = 0.f;
				const float YCarpan = CVarFenerYurume.GetValueOnGameThread();
				const float Hiz2D = Sahip->GetVelocity().Size2D();
				const float YHedef = YCarpan > 0.f ? FMath::Clamp(Hiz2D / 250.f, 0.f, 1.f) : 0.f;
				YGenlik = FMath::FInterpTo(YGenlik, YHedef, DeltaSeconds, 5.f);
				YFaz += DeltaSeconds * 2.f * PI * CVarFenerYurumeHz.GetValueOnGameThread() * FMath::Lerp(1.f, 1.3f, FMath::Clamp(Hiz2D / 500.f, 0.f, 1.f));
				if (YFaz > 2.f * PI * 1000.f) { YFaz = 0.f; }
				if (YGenlik > 0.001f)
				{
					const float YYaw = YCarpan * YGenlik * CVarFenerYurumeYaw.GetValueOnGameThread() * FMath::Sin(YFaz);
					const float YPitch = YCarpan * YGenlik * CVarFenerYurumePitch.GetValueOnGameThread() * FMath::Sin(YFaz * 2.f + 0.6f);
					SalinimQ = FRotator(YPitch, YYaw, 0.f).Quaternion();
					Aim = Aim * SalinimQ;
				}
			}
			if (CVarFenerEski.GetValueOnGameThread() > 0)
			{
				// ESKİ SİSTEM: ışık BP hiyerarşisinde (kamera -> FlashlightLag yay kolu -> fener -> ışık) sabit durur; yalnız yay kolu
				// dönme gecikmesi ve yürüme salınımı onu oynatır. Yüzeye/mesafeye göre yeniden nişan almak ve duvara çekmek YOK.
				// 06.12b: konum ELDEN bağımsız: kameraya göre SABİT ofset (ayardan), yön kameraya PARALEL (+AnaPitch) => disk her mesafede
				// ekranın aynı yerinde durur, yüzeye yaklaşınca kaymaz. Hareketi yalnız yay kolu gecikmesi (örnek başına saklanan dinlenme
				// duruşuna göre) ve yürüme salınımı verir. (Önceki sürüm ışığı elin/yay kolunun göreli konumunda bırakıyordu: sağda kalıyordu.)
				// Gecikme farkı doğrudan yay kolundan okunur (dinlenme duruşu yakalamaya gerek yok): kolun ucu (soket) gecikmeli döner,
				// kolun kendi dünya dönüşü gecikmesizdir. Fark = gecikme. (Önceki sürüm ilk karede yakalanan duruşa güveniyordu: 60 derece sabit hata.)
				FQuat SallanmaE = FQuat::Identity;
				{
					TInlineComponentArray<USpringArmComponent*> KolE(Sahip);
					for (USpringArmComponent* K3 : KolE)
					{
						if (K3 && K3->GetFName() == TEXT("FlashlightLag"))
						{
							SallanmaE = K3->GetSocketQuaternion(USpringArmComponent::SocketName) * K3->GetComponentQuat().Inverse();
							break;
						}
					}
				}
				// 06.12 Devour tüm video ölçümü (50.907 kare): disk kameranın ~0.11 sn arkasında (kol hızı ~9) ve tam gecikmenin ~%60'ını uyguluyor.
				// Kazanç CVar'ı: 1 = tam gecikme (eski), 0.6 = Devour, 0 = gecikme yok.
				static TAutoConsoleVariable<float> CVarFenerLagKazanc(TEXT("mahzen.FenerLagKazanc"), 0.6f, TEXT("Fener gecikme kazanci: 0 = yok, 0.6 = Devour olcumu, 1 = tam yay kolu gecikmesi."));
				SallanmaE = FQuat::Slerp(FQuat::Identity, SallanmaE, FMath::Clamp(CVarFenerLagKazanc.GetValueOnGameThread(), 0.f, 2.f));
				{
					const UMahzenFenerAyar* EA = GetDefault<UMahzenFenerAyar>();
					const FVector EKonumDunya = Kam->GetComponentTransform().TransformPosition(FVector(EA->FenerOfsetIleri, EA->FenerOfsetSag, EA->FenerOfsetYukari));
					const FQuat EYon = SallanmaE * KQ * FRotator(EA->AnaPitch, 0.f, 0.f).Quaternion() * SalinimQ;
					F->SetWorldLocationAndRotation(EKonumDunya, EYon);
				}
				static double ESonLog = 0.0;
				static float EGecikmeMaks = 0.f;
				float GecikmeAci = FMath::RadiansToDegrees(SallanmaE.GetAngle());
				if (GecikmeAci > 180.f) { GecikmeAci = 360.f - GecikmeAci; }
				EGecikmeMaks = FMath::Max(EGecikmeMaks, GecikmeAci);
				const double ESimdi = FPlatformTime::Seconds();
				if (ESimdi - ESonLog > 2.0)
				{
					ESonLog = ESimdi;
					float KolHiz = -1.f; bool bKolLag = false;
					TInlineComponentArray<USpringArmComponent*> Kollar2(Sahip);
					for (USpringArmComponent* K2 : Kollar2) { if (K2 && K2->GetFName() == TEXT("FlashlightLag")) { KolHiz = K2->CameraRotationLagSpeed; bKolLag = K2->bEnableCameraRotationLag; } }
						(void)KolHiz; (void)bKolLag;   // 06.12: teshis log kaldirildi
					EGecikmeMaks = 0.f;
				}
			}
			else
			{
			F->SetWorldRotation(Sallanma * Aim);

				// 06.12 Duvar kontrolü: kapsül yarıçapı (34 cm) fener ofsetinden (40 cm) küçük; duvara yaslanınca ışık kaynağı
				// duvarın İÇİNDE kalıyordu (ışık duvarı kesiyor, yakın yüzeyde sönük/küçük). Kameradan nominal ışık konumuna ışın atılır;
				// çarparsa ışık çarpma noktasının birkaç cm gerisine çekilir (hızlı geri çekilme, yumuşak dönüş).
				static TAutoConsoleVariable<int32> CVarFenerDuvar(TEXT("mahzen.FenerDuvarKontrol"), 1, TEXT("1: fener isigi duvarin icine girmesin (kameradan isik konumuna isin), 0: kapali."));
				static TWeakObjectPtr<const UFenerPili> DRef;
				static FVector DNominalGoreli = FVector::ZeroVector;
				static float DOlcek = 1.f;
				if (DRef.Get() != this)
				{
					DRef = this;
					DNominalGoreli = F->GetRelativeLocation();
					DOlcek = 1.f;
				}
				if (CVarFenerDuvar.GetValueOnGameThread() > 0)
				{
					// 06.12b: duvara yaklasinca isik kaynagi kamera eksenine (sag/yukari ofseti sifira) ve kameraya dogru cekilir:
					// disk ortalanir (sagdan capraz vurmaz) ve kaynak duvardan uzak kalir (disk kuculmez). 40 cm ve altinda tam eksen, 110 cm ve uzakta nominal.
					static float DYanOlcek = 1.f;
					const float DuvarMesafe = bK ? KVurus.Distance : 1500.f;
					const float YanHedef = FMath::SmoothStep(40.f, 110.f, DuvarMesafe);
					DYanOlcek = FMath::FInterpTo(DYanOlcek, YanHedef, DeltaSeconds, YanHedef < DYanOlcek ? 30.f : 8.f);
					const FVector NominalTam = Ebeveyn ? Ebeveyn->GetComponentTransform().TransformPosition(DNominalGoreli) : F->GetComponentLocation();
					const FVector NominalYerel = Kam->GetComponentTransform().InverseTransformPosition(NominalTam);
					const FVector Nominal = Kam->GetComponentTransform().TransformPosition(FVector(NominalYerel.X * DYanOlcek, NominalYerel.Y * DYanOlcek, NominalYerel.Z * DYanOlcek));
					const FVector Dogrultu = Nominal - KBas;
					const float NominalUzaklik = Dogrultu.Size();
					float DHedef = 1.f;
					if (NominalUzaklik > 1.f)
					{
						FHitResult DVurus;
						FCollisionQueryParams DPar(SCENE_QUERY_STAT(FenerDuvar), false, Sahip);
						if (GetWorld()->LineTraceSingleByChannel(DVurus, KBas, Nominal + Dogrultu.GetSafeNormal() * 4.f, ECC_Visibility, DPar))
						{
							DHedef = FMath::Clamp((DVurus.Distance - 4.f) / NominalUzaklik, 0.f, 1.f);
						}
					}
					DOlcek = FMath::FInterpTo(DOlcek, DHedef, DeltaSeconds, DHedef < DOlcek ? 30.f : 8.f);
					if (DOlcek < 0.999f || DHedef < 0.999f || DYanOlcek < 0.999f)
					{
						F->SetWorldLocation(KBas + Dogrultu * DOlcek);
					}
					else if (DOlcek != 1.f || !F->GetComponentLocation().Equals(Nominal, 0.5f))
					{
						DOlcek = 1.f;
						F->SetWorldLocation(Nominal);
					}
				}
			}   // eski sistem kapaliysa (mahzen.FenerEskiSistem 0) biter
		}
	}

	// GEÇİCİ (25.11): fener MODELİ kadrajdan gizli (ışık çalışır). Geri getirmek için `mahzen.FenerModeliGizle 0`.
	if (YerelMi() && CVarFenerModeliGizle.GetValueOnGameThread() > 0)
	{
		ElFeneriGorunur(false);
	}

	// Yakın yüzey: şiddeti mesafenin karesiyle kıs, geçişi yumuşat (yalnız yerel oyuncunun ekranı).
		if (bYakinlikAzalt && YerelMi())
		{
			if (USpotLightComponent* F = Fener.Get())
			{
				if (TemelSiddet < 0.f)
				{
					TemelSiddet = F->Intensity;
				}
				// Mekân profili: şiddet/koni/menzil bulunulan yere (ve düşük pile) göre yumuşakça değişir.
				// TemelSiddet bu kareki profil şiddetidir; yakın yüzey kısması, titreme ve mod çarpanı AYNEN üstüne biner.
				if (GetDefault<UMahzenFenerAyar>()->bMekanProfilleri)
				{
					MekanProfilGuncelle(DeltaSeconds, F);
				}
				float Hedef = 1.f;
				bool bVurdu = false; FVector VNokta = FVector::ZeroVector; FVector VNormal = FVector::UpVector;
				if (!bKanalAyarlandi) { KanalAyarla(F); }
				if (F->IsVisible())
				{
					FHitResult Vurus;
					FCollisionQueryParams Parametre(SCENE_QUERY_STAT(FenerYakin), false, Sahip);
					const FVector Baslangic = F->GetComponentLocation();
					const UMahzenFenerAyar* FAyar = GetDefault<UMahzenFenerAyar>();
						const FVector Bitis = Baslangic + F->GetForwardVector() * FAyar->OlcumMesafesi;
						const bool bIsabet = GetWorld()->LineTraceSingleByChannel(Vurus, Baslangic, Bitis, ECC_Visibility, Parametre);
						const float Mesafe = bIsabet ? Vurus.Distance : FAyar->OlcumMesafesi;
						bVurdu = bIsabet; if (bIsabet) { VNokta = FVector(Vurus.ImpactPoint); VNormal = FVector(Vurus.ImpactNormal); }
					{
						// (FAyar yukarida tanimli)
							const float Ref = CVarFenerRef.GetValueOnGameThread() > 0.f ? CVarFenerRef.GetValueOnGameThread() : FAyar->ReferansMesafe;
						const float Min = CVarFenerMin.GetValueOnGameThread() >= 0.f ? CVarFenerMin.GetValueOnGameThread() : FAyar->MinSiddetOrani;
						Hedef = FMath::Clamp(FMath::Pow(Mesafe / Ref, CVarFenerUs.GetValueOnGameThread() >= 0.f ? CVarFenerUs.GetValueOnGameThread() : FAyar->KismaUssu), Min, FMath::Max(1.f, FAyar->MaxGuclenme));
					}
				}
				// Sabit modda uzakta şiddet değişmez (Hedef zaten 1'e kenetli); yalnız ReferansMesafe'den YAKIN duvarda hafif kısma kalır
					// (aksi halde ters-kare yüzünden yakın duvar beyaza kırpılıp deseni siliniyor). Tam sabit için ini: MinSiddetOrani=1.
					YakinOran = FMath::FInterpTo(YakinOran, Hedef, DeltaSeconds, FMath::Max(YakinYumusatma, GetDefault<UMahzenFenerAyar>()->YumusatmaHizi));   // gecikme yok: ışık mesafeye anında uyar
				// Kız çok yakınken titreme: Perlin gürültüsü (yavaş-orta hız) eşiği aşınca fener kısa süre söner.
					// Kız yaklaştıkça eşik düşer (daha sık) ve hız artar. Strobe değil: en fazla ~5 Hz.
					float Titreme = 1.f;
					if (bKizYakinTitreme && CVarFenerKizTitreme.GetValueOnGameThread() > 0 && F->IsVisible() && !AMyCharacter::FlasAzaltMi())
					{
						KizAramaSayac -= DeltaSeconds;
						if (KizAramaSayac <= 0.f)
						{
							KizAramaSayac = 0.2f;
							KizMesafe = EnYakinKizMesafesi();
						}
						if (KizMesafe > 0.f && KizMesafe < TitremeMesafe)
						{
							TitremeZaman += DeltaSeconds;
							const float Yak = 1.f - KizMesafe / TitremeMesafe;   // 0 = eşikte, 1 = yanında
							const float N = FMath::PerlinNoise1D(TitremeZaman * (1.6f + 3.4f * Yak) + 17.3f);   // -1..1
							const float Esik = FMath::Lerp(0.6f, -0.2f, Yak);
							if (N > Esik)
							{
								const float D = FMath::Clamp((N - Esik) / 0.25f, 0.f, 1.f);
								Titreme = FMath::Lerp(1.f, TitremeMinOran, D * D * (3.f - 2.f * D));
							}
						}
					}
					// Pil titremesi: aynı Perlin yöntemi, ayrı zaman sayacı ve ayrı çarpan. `Titreme` (kız) gece görüşünü
						// tetiklediği için ona karıştırılmaz; ikisi birlikte olursa daha karanlık olan geçerli.
						float PilTitreme = 1.f;
						if (bPilTitreme && CVarFenerPilTitreme.GetValueOnGameThread() > 0 && F->IsVisible()
							&& !AMyCharacter::FlasAzaltMi() && Yuzde > 0.f && Yuzde < PilTitremeEsigi)
						{
							const float PilYak = 1.f - Yuzde / PilTitremeEsigi;   // 0 = eşikte, 1 = pil bitmek üzere
							PilTitremeZaman += DeltaSeconds * PilTitremeHizi;
							const float PilN = FMath::PerlinNoise1D(PilTitremeZaman * (1.2f + 2.8f * PilYak) + 41.7f);   // -1..1
							const float PilEsik = FMath::Lerp(0.7f, 0.f, PilYak);
							if (PilN > PilEsik)
							{
								const float PilD = FMath::Clamp((PilN - PilEsik) / 0.3f, 0.f, 1.f);
								PilTitreme = FMath::Lerp(1.f, PilTitremeMinOran, PilD * PilD * (3.f - 2.f * PilD));
							}
						}
						float ZorlaTitreme = 1.f;   // ceset jumpscare'i: kısa süre düzensiz titreme (FlasAzalt açıksa yok)
						if (ZorlaTitremeBitis > FPlatformTime::Seconds() && !AMyCharacter::FlasAzaltMi())
						{
							ZorlaTitreme = FMath::PerlinNoise1D(static_cast<float>(FPlatformTime::Seconds()) * 23.f) > -0.15f ? 1.f : 0.06f;
						}
						const float AnaSiddet = TemelSiddet * FenerGenelCarpan(this) * GetDefault<UMahzenFenerAyar>()->ParlaklikCarpani * YakinOran * ModParlaklikCarpani * FMath::Min(FMath::Min(Titreme, PilTitreme), ZorlaTitreme) * (ZorlaFenerCarpanBitis > FPlatformTime::Seconds() ? ZorlaFenerCarpan : 1.f);
						// 23.12: cok yakin yuzey bembeyaz patlamasin. Yalniz ~2 m'den yakinda kisar; uzak ayar (06.12 kilitli) ayni. 0 cm'de oran = mahzen.FenerYakinKis (1 = kapali).
						static TAutoConsoleVariable<float> CVarYakinKis(TEXT("mahzen.FenerYakinKis"), 0.3f, TEXT("Yakin yuzeyde fener siddeti orani (1 = kisma yok)."));
						static float YakinKis = 1.f;
						const float KisMesafe = bVurdu ? static_cast<float>(FVector::Dist(F->GetComponentLocation(), VNokta)) : 1000.f;
						const float KisHedef = FMath::Lerp(FMath::Clamp(CVarYakinKis.GetValueOnGameThread(), 0.05f, 1.f), 1.f, FMath::SmoothStep(50.f, 220.f, KisMesafe));
						YakinKis = FMath::FInterpTo(YakinKis, KisHedef, DeltaSeconds, 8.f);
						F->SetIntensity(AnaSiddet * YakinKis);
						{
							const float Dolayli = FMath::Max(0.f, CVarFenerDolayli.GetValueOnGameThread());   // konsoldan canlı ayar
							if (!FMath::IsNearlyEqual(F->IndirectLightingIntensity, Dolayli))
							{
								F->SetIndirectLightingIntensity(Dolayli);
							}
						}
						YerDolguGuncelle(F, AnaSiddet, DeltaSeconds);   // yere bakınca genişleyen dolgu (titreme ve kısma ana fenerle aynı)
						IsikTakimiGuncelle(F, AnaSiddet, bVurdu, VNokta, VNormal, DeltaSeconds);   // alt dolgu + ortam tabanı + sahte sekme (gölgesiz)

					// Gece görüşü patlaması: fener söndüğü anın başında kısa süre yeşilimsi kamera + parlayan gözler.
					UCameraComponent* GGKam = Sahip->FindComponentByClass<UCameraComponent>();
					AMyCharacter* GGKiz = EnYakinKiz.Get();
					const bool bDip = Titreme < 0.5f;
					if (bDip && !bOncekiDip && GGKiz && GGKiz->bGeceGorusu && CVarFenerGeceGorusu.GetValueOnGameThread() > 0
						&& !GGKiz->JumpscareAktifMi() && !AMyCharacter::FlasAzaltMi())
					{
						GeceGorusuKalan = GGKiz->GeceGorusuSure;
						GGKiz->GozParlat(GeceGorusuKalan);
					}
					bOncekiDip = bDip;
					if (GeceGorusuKalan > 0.f)
					{
						GeceGorusuKalan -= DeltaSeconds;
						GeceGorusuUygula(GGKam, GeceGorusuKalan > 0.f && !(GGKiz && GGKiz->JumpscareAktifMi()));
					}
					else if (bGGUygulandi)
					{
						GeceGorusuUygula(GGKam, false);
					}

				// Hep açık nokta ışığı da aynı kurala uyar, ama tamamen kararmasın diye alt sınırı yüksek.
				if (!YakinNokta.IsValid())
				{
					TArray<UPointLightComponent*> Noktalar;
					Sahip->GetComponents(Noktalar);
					for (UPointLightComponent* N : Noktalar)
					{
						// SpotLight da PointLight'ın alt sınıfı: feneri değil, dolgu ışığını seç.
						if (N && !N->IsA<USpotLightComponent>())
						{
							YakinNokta = N;
							break;
						}
					}
				}
				if (UPointLightComponent* P = YakinNokta.Get())
				{
					if (TemelNoktaSiddet < 0.f)
					{
						TemelNoktaSiddet = P->Intensity;
					}
					P->SetIntensity(TemelNoktaSiddet * FMath::Clamp(YakinOran, 0.2f, 1.f) * GetDefault<UMahzenFenerAyar>()->NoktaIsigiCarpani);   // uzakta güçlenme yalnız ana fenere uygulanır
				}
			}
		}

		// Uzaktaki oyuncunun feneri (yalnız görsel, replikasyon yok): gölge çözünürlüğü ve menzil düşürülür, ışık takımı yok.
		if (!YerelMi() && !bUzakAyarlandi && GetWorld() && GetWorld()->GetTimeSeconds() > 3.f)
		{
			if (USpotLightComponent* UF = Fener.Get())
			{
				const UMahzenFenerAyar* UA = GetDefault<UMahzenFenerAyar>();
				bUzakAyarlandi = true;
				UF->ShadowResolutionScale = UA->UzakGolgeOlcegi;
				UF->SetAttenuationRadius(FMath::Min(UF->AttenuationRadius, UA->UzakMaksMesafe));
				UF->SetVolumetricScatteringIntensity(0.f);
			}
		}

		const bool bYetki = Sahip->HasAuthority();
	const bool bYerel = YerelMi();

	// 1) Yerel oyuncu: göstergeyi kur, ışığın durumunu sunucuya bildir, pil bitmişse ışığı kapat.
	if (bYerel)
	{
		GostergeKur();
		HalkaKur();

		// Pil biterken ışık titreyip o an sönük olabilir: BP bayrağı eski hâlde kalırsa yeni pilden sonraki ilk K boşa gider.
		const FBoolProperty* BayrakP = Engelli() ? FindFProperty<FBoolProperty>(Sahip->GetClass(), TEXT("FenerAcik")) : nullptr;
		if (Engelli() && (FenerIsikAcikMi() || (BayrakP && !BayrakP->GetPropertyValue_InContainer(Sahip))))
		{
			FeneriKapat();
		}

		const bool bIsikAcik = FenerIsikAcikMi();
		// Oyun fener açıkken başlıyor ama BP bayrağı "sıradaki basış yakar" diyor: ilk K boşa gidiyordu. Doğuşta bir kez eşle.
		if (!bBayrakEslendi)
		{
			bBayrakEslendi = true;
			if (const FBoolProperty* IlkP = FindFProperty<FBoolProperty>(Sahip->GetClass(), TEXT("FenerAcik")))
			{
				IlkP->SetPropertyValue_InContainer(Sahip, !bIsikAcik);
			}
		}
		if (bIsikAcik != bBildirilen)
		{
			bBildirilen = bIsikAcik;
			if (bYetki)
			{
				bFenerAcikSunucu = bIsikAcik && Yuzde > 0.f && !bFenerCalindi;
			}
			else
			{
				ServerFenerDurumu(bIsikAcik);
			}
		}
	}

	// Sonradan katılan: feneri kapalı oyuncu için OnRep hiç gelmez (değer varsayılanla aynı), ışık açık görünüyordu.
	if (!bYerel && !bYetki)
	{
		USpotLightComponent* UF = Fener.Get();
		if (UF && UF->GetVisibleFlag() && !bFenerAcikSunucu) { UF->SetVisibility(false); }
	}

	// 2) Sunucu: pili tüket. Tek gerçek burada; sahibine yayılır.
	if (bYetki)
	{
		const float Onceki = Yuzde;

		if (Engelli())
		{
			if (bFenerAcikSunucu)
			{
				bFenerAcikSunucu = false;
			}
			if (FenerIsikAcikMi())
			{
				FeneriKapat();
			}
		}
		else if (bFenerAcikSunucu && ToplamSureSaniye > KINDA_SMALL_NUMBER
			&& CVarFenerPilSonsuz.GetValueOnGameThread() == 0)
		{
			const float SureCV = CVarFenerSure.GetValueOnGameThread();
			Yuzde = FMath::Max(0.f, Yuzde - DeltaSeconds / (SureCV > 1.f ? SureCV : ToplamSureSaniye));
			if (Yuzde <= 0.f)
			{
				bFenerAcikSunucu = false;
				FeneriKapat();
			}
		}

		// Kapalıyken hiç değişmediği için gösterge de boşuna güncellenmez.
		if (bYerel && !FMath::IsNearlyEqual(Onceki, Yuzde, 1e-5f))
		{
			GostergeGuncelle();
		}
	}
}


#if !UE_BUILD_SHIPPING
// TEST KOMUTU: yerel oyuncunun fener pilini ayarlar (yalnız Development/Test derlemesi).
// RPC / replikasyona dokunmaz: `Yuzde` doğrudan yazılır. Sunucuda (tek oyunculu, PIE, host) kalıcıdır;
// istemcide sunucunun değeri geri yazılır.
static FAutoConsoleCommandWithWorldAndArgs GPilAyarlaKomutu(
	TEXT("mahzen.PilAyarla"),
	TEXT("mahzen.PilAyarla <0-1>: yerel oyuncunun fener pilini ayarlar (test). Ornek: mahzen.PilAyarla 0.1"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* W)
	{
		if (Args.Num() < 1 || !W)
		{
			UE_LOG(LogTemp, Display, TEXT("mahzen.PilAyarla <0-1> bekleniyor"));
			return;
		}
		const float Deger = FMath::Clamp(FCString::Atof(*Args[0]), 0.f, 1.f);
		APlayerController* PC = W->GetFirstPlayerController();
		APawn* P = PC ? PC->GetPawn() : nullptr;
		UFenerPili* Pil = P ? P->FindComponentByClass<UFenerPili>() : nullptr;
		if (!Pil)
		{
			UE_LOG(LogTemp, Display, TEXT("mahzen.PilAyarla: yerel oyuncuda UFenerPili yok"));
			return;
		}
		Pil->Yuzde = Deger;
		UE_LOG(LogTemp, Display, TEXT("mahzen.PilAyarla: pil %.2f"), Deger);
	}));
#endif





