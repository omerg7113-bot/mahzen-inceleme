#include "KizHedefSecici.h"

#include "Components/SpotLightComponent.h"
#include "Engine/World.h"
#include "FenerPili.h"
#include "AIController.h"
#include "EtkilesimSunucu.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/UnrealType.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"

namespace
{
	constexpr int32 EnFazlaAday = 32;

	// Yol bulunamazsa (kapalı kapı, kısmi yol) düz mesafeyi bu katsayıyla büyütüp tahmin ederiz.
	constexpr float YolYokDolambacKatsayisi = 1.5f;

	// Kapı menteşesi gibi navmesh dışı noktaları yola oturtmak için (kapı sesi ortalama 52 cm dışarıda).
	const FVector NavOturtmaGenisligi(200.f, 200.f, 150.f);
}

UKizHedefSecici::UKizHedefSecici()
{
	PrimaryComponentTick.bCanEverTick = true;

	TurAyarlari.SetNum(5);
	auto Ayarla = [this](EKizOlay T, float Carpan, float Menzil, bool bKat, float Omur)
	{
		FKizTurAyari& A = TurAyarlari[static_cast<int32>(T)];
		A.Carpan = Carpan;
		A.Menzil = Menzil;
		A.bKatlarArasi = bKat;
		A.OmurSn = Omur;
	};

	// Çarpanlar ve menziller kullanıcının karşılaştırma panolarından çıkarıldı.
	Ayarla(EKizOlay::Yok, 0.f, 0.f, false, 1.f);
	// Katlar arası duyulma moda bağlı (bModKatlarArasi): Takipçi kendi katı, Agresif iki kat.
	// Menziller (cm, yürüme yolu): pano metresi × 75 cm. Harita ölçümüne göre (220 nokta, iki kat) bu ölçekte
	// Takipçi ≈ %27, Agresif (menzil ×AgresifMenzilCarpani) ≈ %53 kapsama verir. Pano: eşya 18, kapı 25, mühür 32, fener 40 m.
	Ayarla(EKizOlay::Esya, 1.00f, 1350.f, true, 16.f);
	Ayarla(EKizOlay::Kapi, 1.20f, 1875.f, true, 16.f);
	Ayarla(EKizOlay::Muhur, 1.45f, 2400.f, true, 16.f);
	Ayarla(EKizOlay::Fener, 1.55f, 3000.f, false, 4.f);
}

bool UKizHedefSecici::KizBoolOku(const TCHAR* Ad) const
{
	if (const AActor* Kiz = GetOwner())
	{
		if (const FBoolProperty* P = CastField<FBoolProperty>(Kiz->GetClass()->FindPropertyByName(Ad)))
		{
			return P->GetPropertyValue_InContainer(Kiz);
		}
	}
	return false;
}

bool UKizHedefSecici::TetikHedefiOku(FVector& Konum) const
{
	const AActor* Kiz = GetOwner();
	if (!Kiz || !KizBoolOku(TEXT("TetikVar")))
	{
		return false;
	}
	if (const FStructProperty* P = CastField<FStructProperty>(Kiz->GetClass()->FindPropertyByName(TEXT("TetikKonum"))))
	{
		if (P->Struct == TBaseStructure<FVector>::Get())
		{
			Konum = *P->ContainerPtrToValuePtr<FVector>(Kiz);
			return !Konum.IsNearlyZero();
		}
	}
	return false;
}

bool UKizHedefSecici::TetikBeklemede(double Simdi) const
{
	const AActor* Kiz = GetOwner();
	if (!Kiz || !KizBoolOku(TEXT("TetikVar")))
	{
		return false;      // yürümüyor: BP yeni hedefi hemen kabul eder
	}
	auto SayiOku = [Kiz](const TCHAR* Ad, double& Deger) -> bool
	{
		if (const FNumericProperty* P = CastField<FNumericProperty>(Kiz->GetClass()->FindPropertyByName(Ad)))
		{
			if (const void* Ptr = P->ContainerPtrToValuePtr<void>(Kiz))
			{
				Deger = P->IsFloatingPoint() ? P->GetFloatingPointPropertyValue(Ptr) : static_cast<double>(P->GetSignedIntPropertyValue(Ptr));
				return true;
			}
		}
		return false;
	};
	double TetikZamani = 0.0, Bekleme = 0.0;
	if (!SayiOku(TEXT("TetikZamani"), TetikZamani) || !SayiOku(TEXT("TetikBeklemeSuresi"), Bekleme))
	{
		return false;
	}
	return (Simdi - TetikZamani) < (Bekleme + 0.35);
}

bool UKizHedefSecici::GecisAdayiBul(const FVector& KizKonum, float MevcutYol, float Oran, const FKizAday* Haric, FKizAday& Cikti)
{
	if (Oran <= 0.f || MevcutYol <= 0.f)
	{
		return false;
	}

	const int32 KizKat = KatIndeksi(KizKonum.Z);
	UWorld* Dunya = GetWorld();
	const double Simdi = Dunya ? Dunya->GetTimeSeconds() : 0.0;
	const float Sinir = MevcutYol * Oran;

	float EnIyiDeger = TNumericLimits<float>::Max();
	int32 EnIyiIndeks = INDEX_NONE;
	for (int32 i = 0; i < Adaylar.Num(); ++i)
	{
		FKizAday& A = Adaylar[i];
		const FKizTurAyari* Ay = Ayar(A.Tur);
		if (A.Tur == EKizOlay::Fener || !Ay || Ay->Carpan <= 0.f || (Haric && AyniAdayMi(A, *Haric)))
		{
			continue;
		}
		if (!(bModKatlarArasi && Ay->bKatlarArasi) && KatIndeksi(A.OlayKonumu.Z) != KizKat)
		{
			continue;
		}
		const float Menzil = EtkinMenzil(Ay);
		if (FVector::Dist(KizKonum, A.OlayKonumu) >= Sinir)      // yol düz mesafeden kısa olamaz: ucuz eleme
		{
			continue;
		}
		A.YolUzunlugu = YolUzunluguHesapla(KizKonum, A.OlayKonumu);
		if (A.YolUzunlugu >= Sinir || (Menzil > 0.f && A.YolUzunlugu > Menzil))
		{
			continue;
		}
		A.EtkinMesafe = EtkinMesafeHesapla(A, A.YolUzunlugu, GrupCarpani(A) * AlismaCarpani(A, Simdi));
		if (A.EtkinMesafe < EnIyiDeger)
		{
			EnIyiDeger = A.EtkinMesafe;
			EnIyiIndeks = i;
		}
	}

	if (EnIyiIndeks == INDEX_NONE)
	{
		return false;
	}
	Cikti = Adaylar[EnIyiIndeks];
	return true;
}

float UKizHedefSecici::EtkinMenzil(const FKizTurAyari* Ay) const
{
	if (!Ay || Ay->Menzil <= 0.f)
	{
		return 0.f;
	}
	return Ay->Menzil * (bModKatlarArasi ? AgresifMenzilCarpani : 1.f);
}

const FKizTurAyari* UKizHedefSecici::Ayar(EKizOlay Tur) const
{
	const int32 I = static_cast<int32>(Tur);
	return TurAyarlari.IsValidIndex(I) ? &TurAyarlari[I] : nullptr;
}

int32 UKizHedefSecici::KatIndeksi(float Z) const
{
	return FMath::FloorToInt((Z - KatTabanZ) / KatYuksekligi);
}

bool UKizHedefSecici::AyniAdayMi(const FKizAday& A, const FKizAday& B) const
{
	if (A.Tur != B.Tur)
	{
		return false;
	}
	if ((A.Kaynak.IsValid() || B.Kaynak.IsValid()) && A.Kaynak != B.Kaynak)
	{
		return false;
	}
	return FVector::DistSquared(A.OlayKonumu, B.OlayKonumu) < FMath::Square(50.f);
}

float UKizHedefSecici::PilCarpani(float PilOrani) const
{
	const float Bos = 1.f - FMath::Clamp(PilOrani, 0.f, 1.f);
	return 1.f + PilKatsayisi * FMath::Pow(Bos, PilUssu);
}

float UKizHedefSecici::GrupCarpani(const FKizAday& Aday) const
{
	UWorld* Dunya = GetWorld();
	if (!Dunya)
	{
		return 1.f;
	}

	int32 Ek = 0;
	for (FConstPlayerControllerIterator It = Dunya->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		const APawn* Oyuncu = PC ? PC->GetPawn() : nullptr;
		if (!Oyuncu || Oyuncu == Aday.Kaynak.Get())
		{
			continue;
		}
		if (FVector::DistSquared(Oyuncu->GetActorLocation(), Aday.OlayKonumu) <= FMath::Square(GrupYaricapCm))
		{
			++Ek;
		}
	}

	return 1.f + FMath::Min(GrupBonusOyuncuBasina * Ek, GrupBonusEnFazla);
}

float UKizHedefSecici::AlismaCarpani(const FKizAday& Aday, double Simdi) const
{
	if (Aday.Tur == EKizOlay::Fener)
	{
		return 1.f;
	}

	for (const FAlismaKayit& K : AlismaKayitlari)
	{
		if (K.Kaynak == Aday.Kaynak && Simdi - K.Son <= AlismaSifirlamaSn
			&& FVector::DistSquared(K.Konum, Aday.OlayKonumu) <= FMath::Square(AlismaYaricapCm))
		{
			return FMath::Max(AlismaEnAzCarpan, 1.f - AlismaCezasiGidisBasina * K.Sayi);
		}
	}
	return 1.f;
}

float UKizHedefSecici::EtkinMesafeHesapla(const FKizAday& Aday, float YolCm, float GrupC) const
{
	const FKizTurAyari* Ay = Ayar(Aday.Tur);
	const float TurC = Ay ? Ay->Carpan : 1.f;
	const float FenerC = Aday.bFenerAcik ? 1.f : FenerKapaliCarpani;
	const float Payda = FMath::Max(TurC * PilCarpani(Aday.PilOrani) * FenerC * GrupC, KINDA_SMALL_NUMBER);
	return FMath::Max(YolCm, EnAzMesafeCm) / Payda;
}

float UKizHedefSecici::YolUzunluguHesapla(const FVector& Baslangic, const FVector& Hedef) const
{
	const float Duz = FVector::Dist(Baslangic, Hedef);

	UWorld* Dunya = GetWorld();
	UNavigationSystemV1* Nav = Dunya ? FNavigationSystem::GetCurrent<UNavigationSystemV1>(Dunya) : nullptr;
	if (!Nav)
	{
		return Duz * YolYokDolambacKatsayisi;
	}

	FVector Bitis = Hedef;
	FNavLocation Oturtulan;
	if (Nav->ProjectPointToNavigation(Hedef, Oturtulan, NavOturtmaGenisligi))
	{
		Bitis = Oturtulan.Location;
	}

	const UNavigationPath* Yol = UNavigationSystemV1::FindPathToLocationSynchronously(
		Dunya, Baslangic, Bitis, GetOwner());

	// Geçersiz yolda GetPathLength -1 döner; kısmi yol da hedefe varılamayacağı anlamına gelir.
	if (Yol && Yol->IsValid() && !Yol->IsPartial())
	{
		const float Uzunluk = Yol->GetPathLength();
		if (Uzunluk >= 0.f)
		{
			return Uzunluk;
		}
	}

	return Duz * YolYokDolambacKatsayisi;
}

void UKizHedefSecici::PilBilgisiOku(const AActor* Kaynak, float& PilOrani, bool& bFenerAcik) const
{
	PilOrani = 1.f;
	bFenerAcik = true;

	if (!Kaynak)
	{
		return;
	}

	const UFenerPili* Pil = Kaynak->FindComponentByClass<UFenerPili>();
	if (!Pil)
	{
		return;
	}

	PilOrani = Pil->KalanYuzde();
	bFenerAcik = Pil->FenerAcikMi() && PilOrani > 0.f;
}

FVector UKizHedefSecici::FenerAdimHedefi(const FVector& KizKonum, const FVector& KaynakKonum) const
{
	UWorld* Dunya = GetWorld();

	// Önce yürüme yolunda FenerAdimCm kadar ilerle; yol yoksa kaynağa doğru düz çizgide ilerle.
	if (Dunya)
	{
		const UNavigationPath* Yol = UNavigationSystemV1::FindPathToLocationSynchronously(
			Dunya, KizKonum, KaynakKonum, GetOwner());
		if (Yol && Yol->IsValid() && Yol->PathPoints.Num() >= 2)
		{
			float Kalan = FenerAdimCm;
			for (int32 i = 1; i < Yol->PathPoints.Num(); ++i)
			{
				const float Parca = FVector::Dist(Yol->PathPoints[i - 1], Yol->PathPoints[i]);
				if (Parca >= Kalan && Parca > KINDA_SMALL_NUMBER)
				{
					return FMath::Lerp(Yol->PathPoints[i - 1], Yol->PathPoints[i], Kalan / Parca);
				}
				Kalan -= Parca;
			}
			return Yol->PathPoints.Last();
		}
	}

	FVector Hedef = KizKonum + (KaynakKonum - KizKonum).GetSafeNormal2D() * FenerAdimCm;
	UNavigationSystemV1* Nav = Dunya ? FNavigationSystem::GetCurrent<UNavigationSystemV1>(Dunya) : nullptr;
	FNavLocation Oturtulan;
	if (Nav && Nav->ProjectPointToNavigation(Hedef, Oturtulan, NavOturtmaGenisligi))
	{
		Hedef = Oturtulan.Location;
	}
	return Hedef;
}

void UKizHedefSecici::OlayBildir(EKizOlay Tur, FVector Konum, AActor* Kaynak)
{
	AActor* Sahip = GetOwner();
	UWorld* Dunya = GetWorld();
	if (bLogla && Sahip && Dunya && Sahip->HasAuthority())
	{
		UE_LOG(LogTemp, Log, TEXT("KizHedefSecici: OlayBildir tur=%d kaynak=%s konum=(%.0f,%.0f,%.0f) modDinler=%d katlarArasi=%d"),
			static_cast<int32>(Tur), Kaynak ? *Kaynak->GetName() : TEXT("-"), Konum.X, Konum.Y, Konum.Z,
			bModDinler ? 1 : 0, bModKatlarArasi ? 1 : 0);
	}
	if (Sahip && Dunya && Sahip->HasAuthority())
	{
		++OlaySayisi;
		SonOlayZamani = Dunya->GetTimeSeconds();
	}
	if (!Sahip || !Dunya || !Sahip->HasAuthority() || !bModDinler)
	{
		return;
	}

	// Fener içeriden algılanır; Yok olay değildir.
	if (Tur != EKizOlay::Esya && Tur != EKizOlay::Kapi && Tur != EKizOlay::Muhur)
	{
		UE_LOG(LogTemp, Warning, TEXT("KizHedefSecici: OlayBildir yalniz Esya/Kapi/Muhur kabul eder."));
		return;
	}

	if (const APawn* KaynakPawn = Cast<APawn>(Kaynak))
	{
		if (OlenOyuncular.Contains(const_cast<APawn*>(KaynakPawn)))
		{
			return;
		}
	}

	const FKizTurAyari* Ay = Ayar(Tur);
	if (!Ay || Ay->Carpan <= 0.f)
	{
		return;
	}

	FKizAday Yeni;
	Yeni.Tur = Tur;
	Yeni.Konum = Konum;
	Yeni.OlayKonumu = Konum;
	Yeni.Kaynak = Kaynak;
	PilBilgisiOku(Kaynak, Yeni.PilOrani, Yeni.bFenerAcik);
	Yeni.DogusZamani = Dunya->GetTimeSeconds();
	Yeni.OmurSn = Ay->OmurSn;

	for (FKizAday& Var : Adaylar)
	{
		if (AyniAdayMi(Var, Yeni))
		{
			// Seçilmiş ve yürünen hedefin süresini yenilemeyiz; yalnız bekleyen aday tazelenir.
			if (!AyniAdayMi(Var, EnIyi))
			{
				Var = Yeni;
			}
			return;
		}
	}

	if (Adaylar.Num() >= EnFazlaAday)
	{
		Adaylar.RemoveAt(0);
	}
	Adaylar.Add(Yeni);
}

ACharacter* UKizHedefSecici::HedefOyuncu() const
{
	if (ACharacter* H = HedefKarakter.Get())
	{
		return H;
	}
	return UGameplayStatics::GetPlayerCharacter(this, 0);
}

APlayerController* UKizHedefSecici::HedefKontrolcu() const
{
	const ACharacter* H = HedefOyuncu();
	if (H)
	{
		if (APlayerController* PC = Cast<APlayerController>(H->GetController()))
		{
			return PC;
		}
	}
	return UGameplayStatics::GetPlayerController(this, 0);
}

APlayerCameraManager* UKizHedefSecici::HedefKamera() const
{
	const APlayerController* PC = HedefKontrolcu();
	return PC ? PC->PlayerCameraManager : nullptr;
}

void UKizHedefSecici::OyuncuOlduIsaretle(APawn* Oyuncu, bool bOlu)
{
	if (!Oyuncu)
	{
		return;
	}
	if (bOlu)
	{
		OlenOyuncular.Add(Oyuncu);
		if (HedefKarakter.Get() == Oyuncu)
		{
			HedefKarakter.Reset();
		}
		// Ölenin bekleyen olayları artık anlamsız.
		Adaylar.RemoveAll([Oyuncu](const FKizAday& A) { return A.Kaynak.Get() == Oyuncu; });
		if (EnIyi.Kaynak.Get() == Oyuncu)
		{
			SecimiGuncelle(FKizAday());
		}
	}
	else
	{
		OlenOyuncular.Remove(Oyuncu);
	}
}

bool UKizHedefSecici::OyuncuOlduMu(const APawn* Oyuncu) const
{
	return Oyuncu && OlenOyuncular.Contains(const_cast<APawn*>(Oyuncu));
}

void UKizHedefSecici::FenerTepkisiniBaslat(const FKizAday& Fener)
{
	AActor* Kiz = GetOwner();
	if (!Kiz || bTakipte || FenerDonmeSuresiSn <= 0.f || !Fener.Kaynak.IsValid())
	{
		return;
	}

	DonmeKaynak = Fener.Kaynak;
	DonmeKalan = FenerDonmeSuresiSn;

	// Yürüdüğü yolu keser: kızın Blueprint'i boşta sayıp seçilen fener hedefini kendisi alsın.
	if (const APawn* Peyk = Cast<APawn>(Kiz))
	{
		if (AAIController* AI = Cast<AAIController>(Peyk->GetController()))
		{
			AI->StopMovement();
		}
	}
	if (const FBoolProperty* P = CastField<FBoolProperty>(Kiz->GetClass()->FindPropertyByName(TEXT("TetikVar"))))
	{
		P->SetPropertyValue_InContainer(Kiz, false);
	}
}

void UKizHedefSecici::FenerDonusunuYurut(float DeltaSeconds)
{
	if (DonmeKalan <= 0.f)
	{
		return;
	}

	AActor* Kiz = GetOwner();
	const AActor* Kaynak = DonmeKaynak.Get();
	if (!Kiz || !Kaynak || bTakipte)
	{
		DonmeKalan = 0.f;
		return;
	}

	FVector Yon = Kaynak->GetActorLocation() - Kiz->GetActorLocation();
	Yon.Z = 0.f;
	if (!Yon.IsNearlyZero())
	{
		const FRotator Simdiki = Kiz->GetActorRotation();
		const FRotator Hedef(Simdiki.Pitch, Yon.Rotation().Yaw, Simdiki.Roll);
		Kiz->SetActorRotation(FMath::RInterpConstantTo(Simdiki, Hedef, DeltaSeconds, FenerDonmeHiziDerece));
	}

	if (const APawn* Peyk = Cast<APawn>(Kiz))
	{
		if (AAIController* AI = Cast<AAIController>(Peyk->GetController()))
		{
			AI->StopMovement();
		}
	}
	DonmeKalan -= DeltaSeconds;
}

bool UKizHedefSecici::OyuncuGorunuyorMu(const APawn* Oyuncu, FVector& OutGozKonumu) const
{
	const AActor* Kiz = GetOwner();
	UWorld* Dunya = GetWorld();
	if (!Kiz || !Oyuncu || !Dunya)
	{
		return false;
	}

	OutGozKonumu = Oyuncu->GetPawnViewLocation();
	const FVector KizGoz = Kiz->GetActorLocation() + FVector(0.f, 0.f, 60.f);
	const FVector Yon = OutGozKonumu - KizGoz;
	const float Mesafe = Yon.Size();
	if (Mesafe < 1.f || Mesafe > GorusMesafeCm)
	{
		return false;
	}

	const float Kosinus = FVector::DotProduct(Kiz->GetActorForwardVector(), Yon / Mesafe);
	if (Kosinus < FMath::Cos(FMath::DegreesToRadians(GorusYariAciDerece)))
	{
		return false;
	}

	FCollisionQueryParams Parametre(SCENE_QUERY_STAT(KizOyuncuGorus), false);
	Parametre.AddIgnoredActor(Oyuncu);
	Parametre.AddIgnoredActor(Kiz);
	FHitResult Vurus;
	return !Dunya->LineTraceSingleByChannel(Vurus, KizGoz, OutGozKonumu, ECC_Visibility, Parametre);
}

void UKizHedefSecici::HedefOyuncuGuncelle(double Simdi)
{
	UWorld* Dunya = GetWorld();
	const AActor* Kiz = GetOwner();
	if (!Dunya || !Kiz)
	{
		return;
	}

	struct FAdayOyuncu
	{
		ACharacter* Oyuncu;
		float Mesafe;
		float Pil;
		bool bGorunuyor;
	};
	TArray<FAdayOyuncu, TInlineAllocator<4>> Liste;

	for (FConstPlayerControllerIterator It = Dunya->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		ACharacter* Oyuncu = PC ? Cast<ACharacter>(PC->GetPawn()) : nullptr;
		if (!Oyuncu || OlenOyuncular.Contains(Oyuncu))
		{
			continue;
		}

		FAdayOyuncu A;
		A.Oyuncu = Oyuncu;
		A.Mesafe = FVector::Dist(Kiz->GetActorLocation(), Oyuncu->GetActorLocation());
		A.Pil = 1.f;
		bool bAcik = true;
		PilBilgisiOku(Oyuncu, A.Pil, bAcik);
		FVector Goz;
		A.bGorunuyor = OyuncuGorunuyorMu(Oyuncu, Goz);
		Liste.Add(A);
	}

	if (Liste.Num() == 0)
	{
		HedefKarakter.Reset();

		// Yaşayan kalmadı ama oyuncular var: son yaşayan bağlantıyı kopardıysa (ölenler izliyordu)
		// kimse OlumTamamlandi çağırmaz; oyun sonunu burada gönderiyoruz.
		int32 ToplamOyuncu = 0;
		for (FConstPlayerControllerIterator It = Dunya->GetPlayerControllerIterator(); It; ++It)
		{
			if (It->Get() && It->Get()->GetPawn())
			{
				++ToplamOyuncu;
			}
		}
		if (ToplamOyuncu > 0 && !bOyunSonuGonderildi && Dunya->GetNetMode() != NM_Client)
		{
			bOyunSonuGonderildi = true;
			UEtkilesimSunucu::HerkeseOyunSonu(Dunya, EOyunSonuTuru::Jumpscare, FString());
		}
		return;
	}

	// ÖLÜM MENZİLİ ÖNCELİĞİ: kızın Blueprint'indeki ölüm kontrolü (OlumKontrolBP) yalnızca
	// HedefOyuncu() için çalışır. Biri ölüm mesafesine girdiyse hedef ona kilitlenir; yoksa
	// iki oyunculu oturumda hedef diğer oyuncuya kayıp dibine giren kimse ölmüyordu.
	{
		auto KizSayiOku = [Kiz](const TCHAR* Ad, double Varsayilan) -> double
		{
			if (const FNumericProperty* P = CastField<FNumericProperty>(Kiz->GetClass()->FindPropertyByName(Ad)))
			{
				if (const void* Deger = P->ContainerPtrToValuePtr<void>(Kiz))
				{
					return P->GetFloatingPointPropertyValue(Deger);
				}
			}
			return Varsayilan;
		};
		const double OlumMesafe = KizSayiOku(TEXT("OlumMesafesiBP"), 0.0);
		const double KonCos = KizSayiOku(TEXT("OyuncuGorusYariAciCos"), 0.79);

		// TEŞHİS (paketli co-op'ta kızın öldürmemesi): ölüm menzilinin 3 katı içinde biri varsa saniyede bir yaz.
		{
			static double SonTeshis = 0.0;
			const double Su = FPlatformTime::Seconds();
			if (Su - SonTeshis >= 1.0)
			{
				bool bYakin = false;
				for (const FAdayOyuncu& A : Liste) { bYakin |= (A.Mesafe <= FMath::Max(OlumMesafe, 100.0) * 3.0); }
				if (bYakin)
				{
					SonTeshis = Su;
					FString Mod; if (const FStrProperty* S = CastField<FStrProperty>(Kiz->GetClass()->FindPropertyByName(TEXT("GuncelModAdi")))) { Mod = S->GetPropertyValue_InContainer(Kiz); }
					const FBoolProperty* Bitti = CastField<FBoolProperty>(Kiz->GetClass()->FindPropertyByName(TEXT("OyunBittiMi")));
					const int32 OyunBitti = Bitti ? (int32)Bitti->GetPropertyValue_InContainer(Kiz) : -1;
					for (const FAdayOyuncu& A : Liste)
					{
						const FVector Yon = (Kiz->GetActorLocation() + FVector(0.0, 0.0, 60.0) - A.Oyuncu->GetPawnViewLocation()).GetSafeNormal();
						const double Cos = FVector::DotProduct(A.Oyuncu->GetViewRotation().Vector(), Yon);
						UE_LOG(LogTemp, Log, TEXT("KizOlumTeshis: %s mesafe=%.0f olumMesafesi=%.0f cos=%.2f esik=%.2f mod=%s gizli=%d oyunBitti=%d hedef=%s"),
							*A.Oyuncu->GetName(), A.Mesafe, OlumMesafe, Cos, KonCos, *Mod, Kiz->IsHidden() ? 1 : 0, OyunBitti,
							HedefKarakter.IsValid() ? *HedefKarakter->GetName() : TEXT("yok"));
					}
				}
			}
		}

		if (OlumMesafe > 0.0)
		{
			const FAdayOyuncu* Kurban = nullptr;
			bool bKurbanKonide = false;
			for (const FAdayOyuncu& A : Liste)
			{
				if (A.Mesafe > OlumMesafe * 1.05)
				{
					continue;
				}
				const FVector Goz = A.Oyuncu->GetPawnViewLocation();
				// Kızın aktör orijini kapsül merkezidir; göz hizası ~70 cm yukarıda olduğundan yakında
				// yatay bakan oyuncu "konide değil" çıkıyordu. Üst gövde noktasına göre ölç (BP ile aynı +60).
				const FVector Yon = (Kiz->GetActorLocation() + FVector(0.0, 0.0, 60.0) - Goz).GetSafeNormal();
				const bool bKonide = FVector::DotProduct(A.Oyuncu->GetViewRotation().Vector(), Yon) >= KonCos;
				if (!Kurban || (bKonide && !bKurbanKonide) || (bKonide == bKurbanKonide && A.Mesafe < Kurban->Mesafe))
				{
					Kurban = &A;
					bKurbanKonide = bKonide;
				}
			}
			if (Kurban)
			{
				if (bLogla && HedefKarakter.Get() != Kurban->Oyuncu)
				{
					UE_LOG(LogTemp, Log, TEXT("KizHedefSecici: olum menzili -> hedef %s (%.0f cm, konide=%d)"),
						*Kurban->Oyuncu->GetName(), Kurban->Mesafe, bKurbanKonide ? 1 : 0);
				}
				HedefKarakter = Kurban->Oyuncu;
				return;
			}
		}
	}

	const FAdayOyuncu* Mevcut = nullptr;
	for (const FAdayOyuncu& A : Liste)
	{
		if (A.Oyuncu == HedefKarakter.Get())
		{
			Mevcut = &A;
			break;
		}
	}

	// Görüşteki en yakın (eşitse pili düşük olan) aday.
	const FAdayOyuncu* EnYakinGorunen = nullptr;
	const FAdayOyuncu* EnYakin = nullptr;
	for (const FAdayOyuncu& A : Liste)
	{
		if (!EnYakin || A.Mesafe < EnYakin->Mesafe)
		{
			EnYakin = &A;
		}
		if (A.bGorunuyor
			&& (!EnYakinGorunen || A.Mesafe < EnYakinGorunen->Mesafe
				|| (FMath::Abs(A.Mesafe - EnYakinGorunen->Mesafe) < EsitMesafeFarkiCm && A.Pil < EnYakinGorunen->Pil)))
		{
			EnYakinGorunen = &A;
		}
	}

	const ACharacter* Onceki = HedefKarakter.Get();

	// Sadakat yalnız yakın zamanda GERÇEKTEN görülmüş hedefe uygulanır. Kimse görüşte değilken "en yakın oyuncu"ya
	// atanan hedef kovalanmıyordu; iki oyuncu birden görüşe girince ona sadık kalmak yakın olanı gözden kaçırıyordu.
	const bool bMevcutSadik = Mevcut && Mevcut->bGorunuyor && (Simdi - HedefSonGorulme) <= GorusSadakatPenceresiSn;

	if (EnYakinGorunen)
	{
		if (!bMevcutSadik)
		{
			HedefKarakter = EnYakinGorunen->Oyuncu;
		}
		else if (EnYakinGorunen->Oyuncu != Mevcut->Oyuncu)
		{
			const bool bYakinlik = EnYakinGorunen->Mesafe < Mevcut->Mesafe * HedefDegistirmeOrani;
			const bool bEsitPil = FMath::Abs(EnYakinGorunen->Mesafe - Mevcut->Mesafe) < EsitMesafeFarkiCm
				&& EnYakinGorunen->Pil <= EsitMesafePilEsigi && Mevcut->Pil > EsitMesafePilEsigi;
			if (bYakinlik || bEsitPil)
			{
				HedefKarakter = EnYakinGorunen->Oyuncu;
			}
		}
	}
	else if (!Mevcut || !bTakipte)
	{
		// Kimse görünmüyor: iz sürülüyorsa eski hedefte kal, değilse en yakın oyuncu.
		HedefKarakter = EnYakin->Oyuncu;
	}

	// Şu anki hedef görüşteyse "son görülme" zamanını tazele (sadakat penceresi buna bakar).
	for (const FAdayOyuncu& A : Liste)
	{
		if (A.Oyuncu == HedefKarakter.Get() && A.bGorunuyor)
		{
			HedefSonGorulme = Simdi;
			break;
		}
	}

	if (bLogla && HedefKarakter.Get() != Onceki)
	{
		UE_LOG(LogTemp, Log, TEXT("KizHedefSecici: hedef oyuncu -> %s"),
			HedefKarakter.IsValid() ? *HedefKarakter->GetName() : TEXT("-"));
	}
}

void UKizHedefSecici::TakipDurumunuTuret(double Simdi)
{
	// Kızın Blueprint'indeki GoruyorMu bayrağı görüşün tek kaynağıdır; üstüne iz süresi eklenir.
	bool bGoruyor = false;
	if (const AActor* Kiz = GetOwner())
	{
		if (const FBoolProperty* P = CastField<FBoolProperty>(Kiz->GetClass()->FindPropertyByName(TEXT("GoruyorMu"))))
		{
			bGoruyor = P->GetPropertyValue_InContainer(Kiz);
		}
	}
	if (bGoruyor)
	{
		SonGorulmeZamani = Simdi;
	}
	TakipAktifAyarla(bGoruyor || (Simdi - SonGorulmeZamani) <= IzSuresiSn);
}

void UKizHedefSecici::ModAyarla(bool bDinler, bool bKatlarArasi)
{
	bModDinler = bDinler;
	bModKatlarArasi = bKatlarArasi;

	// Her mod değişiminde alışma sayaçları sıfırlanır: yeni modda kız "taze" başlar.
	FenerKayitlari.Empty();
	AlismaKayitlari.Empty();

	if (!bDinler)
	{
		Adaylar.Empty();
		Askida = FKizAday();
		SecimiGuncelle(FKizAday());
	}
}

void UKizHedefSecici::TakipAktifAyarla(bool bYeniTakip)
{
	if (bTakipte == bYeniTakip)
	{
		return;
	}
	bTakipte = bYeniTakip;

	if (bTakipte)
	{
		// Biri görüldü: fener alışma sayaçları sıfırlanır, kesilen olay hedefi unutulur.
		FenerKayitlari.Empty();
		AlismaKayitlari.Empty();
		Askida = FKizAday();
		SecimiGuncelle(FKizAday());
	}
}

void UKizHedefSecici::EnIyiAdayiTuket()
{
	// Kız bir olay yerine gidip döndü (vardı ya da vazgeçti): o oyuncunun oradaki sonraki olayı biraz daha az çeker.
	if (EnIyi.Tur == EKizOlay::Esya || EnIyi.Tur == EKizOlay::Kapi || EnIyi.Tur == EKizOlay::Muhur)
	{
		UWorld* Dunya = GetWorld();
		const double Simdi = Dunya ? Dunya->GetTimeSeconds() : 0.0;

		AlismaKayitlari.RemoveAll([&](const FAlismaKayit& K) { return Simdi - K.Son > AlismaSifirlamaSn; });

		FAlismaKayit* Var = nullptr;
		for (FAlismaKayit& K : AlismaKayitlari)
		{
			if (K.Kaynak == EnIyi.Kaynak
				&& FVector::DistSquared(K.Konum, EnIyi.OlayKonumu) <= FMath::Square(AlismaYaricapCm))
			{
				Var = &K;
				break;
			}
		}
		if (Var)
		{
			Var->Son = Simdi;
			Var->Sayi += 1;
		}
		else
		{
			if (AlismaKayitlari.Num() >= EnFazlaAday)
			{
				AlismaKayitlari.RemoveAt(0);
			}
			FAlismaKayit Yeni;
			Yeni.Kaynak = EnIyi.Kaynak;
			Yeni.Konum = EnIyi.OlayKonumu;
			Yeni.Son = Simdi;
			Yeni.Sayi = 1;
			AlismaKayitlari.Add(Yeni);
		}
	}

	for (int32 i = Adaylar.Num() - 1; i >= 0; --i)
	{
		if (AyniAdayMi(Adaylar[i], EnIyi))
		{
			Adaylar.RemoveAt(i);
		}
	}

	// Bir olay hedefi tüketildiyse kesilen olay da artık geçersiz; fener tüketildiyse ona geri dönülür.
	if (EnIyi.Tur != EKizOlay::Fener)
	{
		Askida = FKizAday();
	}

	SecimiGuncelle(FKizAday());
}

void UKizHedefSecici::FenerleriTara(double Simdi)
{
	UWorld* Dunya = GetWorld();
	AActor* Kiz = GetOwner();
	const FKizTurAyari* Ay = Ayar(EKizOlay::Fener);
	if (!Dunya || !Kiz || !Ay || Ay->Carpan <= 0.f)
	{
		return;
	}

	const FVector Hedef = Kiz->GetActorLocation();

	for (FConstPlayerControllerIterator It = Dunya->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		APawn* Oyuncu = PC ? PC->GetPawn() : nullptr;
		if (!Oyuncu || OlenOyuncular.Contains(Oyuncu))
		{
			continue;
		}

		const UFenerPili* Pil = Oyuncu->FindComponentByClass<UFenerPili>();
		if (!Pil || !Pil->FenerAcikMi())
		{
			continue;
		}

		const USpotLightComponent* Fener = Pil->FenerBileseni();
		if (!Fener)
		{
			continue;
		}

		if (FFenerKayit* Kayit = FenerKayitlari.Find(Oyuncu))
		{
			if (Simdi - Kayit->Son > FenerAlismaSifirlamaSn)
			{
				Kayit->Sayi = 0;
			}
			if (Simdi - Kayit->Son < FenerTekrarBeklemeSn || Kayit->Sayi >= FenerAlismaSayisi)
			{
				continue;
			}
		}

		const FVector Kaynak = Fener->GetComponentLocation();
		const FVector Yon = Hedef - Kaynak;
		const float Mesafe = Yon.Size();
		const float Menzil = FMath::Min(FenerIsikMenziliCm, Fener->AttenuationRadius);
		if (Mesafe < 1.f || Mesafe > Menzil)
		{
			continue;
		}

		const float Kosinus = FVector::DotProduct(Fener->GetForwardVector(), Yon / Mesafe);
		if (Kosinus < FMath::Cos(FMath::DegreesToRadians(Fener->OuterConeAngle)))
		{
			continue;
		}

		FCollisionQueryParams Parametre(SCENE_QUERY_STAT(KizFenerAlgisi), false);
		Parametre.AddIgnoredActor(Oyuncu);
		Parametre.AddIgnoredActor(Kiz);
		FHitResult Vurus;
		if (Dunya->LineTraceSingleByChannel(Vurus, Kaynak, Hedef, ECC_Visibility, Parametre))
		{
			continue;
		}

		FKizAday Yeni;
		Yeni.Tur = EKizOlay::Fener;
		Yeni.OlayKonumu = Oyuncu->GetActorLocation();
		Yeni.Konum = FenerAdimHedefi(Hedef, Yeni.OlayKonumu);
		Yeni.Kaynak = Oyuncu;
		Yeni.PilOrani = Pil->KalanYuzde();
		Yeni.bFenerAcik = true;
		Yeni.DogusZamani = Simdi;
		Yeni.OmurSn = Ay->OmurSn;

		if (Adaylar.Num() >= EnFazlaAday)
		{
			Adaylar.RemoveAt(0);
		}
		Adaylar.Add(Yeni);

		FFenerKayit& Kayit = FenerKayitlari.FindOrAdd(Oyuncu);
		Kayit.Son = Simdi;
		Kayit.Sayi += 1;
	}
}

FKizAday UKizHedefSecici::EnIyiSec()
{
	const AActor* Sahip = GetOwner();
	if (!Sahip)
	{
		return FKizAday();
	}

	const FVector KizKonum = Sahip->GetActorLocation();

	// 1) Kıza ışık isabet ettiyse tepki verir (yürüdüğü olayı keser). Mevcut fener hedefi korunur.
	int32 FenerIndeks = INDEX_NONE;
	float FenerDeger = TNumericLimits<float>::Max();
	for (int32 i = 0; i < Adaylar.Num(); ++i)
	{
		FKizAday& A = Adaylar[i];
		if (A.Tur != EKizOlay::Fener)
		{
			continue;
		}
		if (EnIyi.Tur == EKizOlay::Fener && AyniAdayMi(A, EnIyi))
		{
			return A;
		}

		A.YolUzunlugu = YolUzunluguHesapla(KizKonum, A.OlayKonumu);
		A.EtkinMesafe = EtkinMesafeHesapla(A, A.YolUzunlugu, 1.f);
		if (A.EtkinMesafe < FenerDeger)
		{
			FenerDeger = A.EtkinMesafe;
			FenerIndeks = i;
		}
	}
	if (FenerIndeks != INDEX_NONE)
	{
		return Adaylar[FenerIndeks];
	}

	// 2) Bağlı hedef: seçilmiş bir olay (ya da fenerle kesilen olay) varsa vazgeçilmez.
	const FKizAday& Bagli = (EnIyi.Tur == EKizOlay::Yok || EnIyi.Tur == EKizOlay::Fener) ? Askida : EnIyi;
	if (Bagli.Tur != EKizOlay::Yok)
	{
		for (const FKizAday& A : Adaylar)
		{
			if (AyniAdayMi(A, Bagli))
			{
				// Seçili olay yalnız yeni bir olay ona giden yolun OlayOlayGecisOrani'ndan kısaysa bırakılır
				// (fener kesintisinde bekletilen olay Askida: ona dokunulmaz).
				if (OlayOlayGecisOrani > 0.f && EnIyi.Tur != EKizOlay::Yok && EnIyi.Tur != EKizOlay::Fener)
				{
					FKizAday Gecis;
					if (GecisAdayiBul(KizKonum, YolUzunluguHesapla(KizKonum, A.OlayKonumu), OlayOlayGecisOrani, &A, Gecis))
					{
						return Gecis;
					}
				}
				return A;
			}
		}
	}

	// 3) Yeni hedef: duyulabilen adaylar arasından etkin mesafesi en küçük olan.
	const int32 KizKat = KatIndeksi(KizKonum.Z);
	UWorld* Dunya = GetWorld();
	const double Simdi = Dunya ? Dunya->GetTimeSeconds() : 0.0;
	const float GrupEnFazla = 1.f + GrupBonusEnFazla;

	struct FAdayAlt
	{
		int32 Indeks;
		float AltSinir;
	};
	TArray<FAdayAlt, TInlineAllocator<8>> Liste;
	for (int32 i = 0; i < Adaylar.Num(); ++i)
	{
		const FKizAday& A = Adaylar[i];
		const FKizTurAyari* Ay = Ayar(A.Tur);
		if (A.Tur == EKizOlay::Fener || !Ay || Ay->Carpan <= 0.f)
		{
			continue;
		}
		if (!(bModKatlarArasi && Ay->bKatlarArasi) && KatIndeksi(A.OlayKonumu.Z) != KizKat)
		{
			continue;
		}

		const float Duz = FVector::Dist(KizKonum, A.OlayKonumu);
		const float Menzil = EtkinMenzil(Ay);
		if (Menzil > 0.f && Duz > Menzil)
		{
			continue;
		}

		// Alt sınır iyimser: yol düz mesafeden kısa olamaz, grup bonusu en çok ne ise o.
		Liste.Add({i, EtkinMesafeHesapla(A, Duz, GrupEnFazla)});
	}

	if (Liste.Num() == 0)
	{
		return FKizAday();
	}

	Liste.Sort([](const FAdayAlt& X, const FAdayAlt& Y) { return X.AltSinir < Y.AltSinir; });

	// Pahalı yol sorgusu yalnız kazanma şansı olanlar için: alt sınırı mevcut en iyiden büyük olanlar elenir.
	float EnIyiDeger = TNumericLimits<float>::Max();
	int32 EnIyiIndeks = INDEX_NONE;
	for (const FAdayAlt& L : Liste)
	{
		if (L.AltSinir >= EnIyiDeger)
		{
			break;
		}

		FKizAday& A = Adaylar[L.Indeks];
		const FKizTurAyari* Ay = Ayar(A.Tur);
		A.YolUzunlugu = YolUzunluguHesapla(KizKonum, A.OlayKonumu);
		const float YolMenzili = EtkinMenzil(Ay);
		if (YolMenzili > 0.f && A.YolUzunlugu > YolMenzili)
		{
			continue;
		}

		A.EtkinMesafe = EtkinMesafeHesapla(A, A.YolUzunlugu, GrupCarpani(A) * AlismaCarpani(A, Simdi));
		if (A.EtkinMesafe < EnIyiDeger)
		{
			EnIyiDeger = A.EtkinMesafe;
			EnIyiIndeks = L.Indeks;
		}
	}

	return EnIyiIndeks == INDEX_NONE ? FKizAday() : Adaylar[EnIyiIndeks];
}

void UKizHedefSecici::SecimiGuncelle(const FKizAday& Yeni)
{
	const bool bDegisti = Yeni.Tur != EnIyi.Tur || (Yeni.Tur != EKizOlay::Yok && !AyniAdayMi(Yeni, EnIyi));

	if (bDegisti)
	{
		UWorld* Dunya = GetWorld();
		const double Simdi = Dunya ? Dunya->GetTimeSeconds() : 0.0;

		if (Yeni.Tur == EKizOlay::Fener && EnIyi.Tur != EKizOlay::Fener)
		{
			// Fener bir olay yolunu kesti: o olayı bekletir, bekleme boyunca süresi dolmasın.
			if (EnIyi.Tur != EKizOlay::Yok)
			{
				Askida = EnIyi;
			}
			FenerTepkisiniBaslat(Yeni);
			const FKizTurAyari* FA = Ayar(EKizOlay::Fener);
			const double Ek = FA ? FA->OmurSn : 4.0;
			for (FKizAday& A : Adaylar)
			{
				if (A.Tur != EKizOlay::Fener)
				{
					A.DogusZamani += Ek;
				}
			}
		}
		else if (Yeni.Tur != EKizOlay::Yok && Yeni.Tur != EKizOlay::Fener)
		{
			// Yeni (ya da geri dönülen) olay hedefi: yürüme süresine yetecek kadar ömür verilir.
			Askida = FKizAday();
			for (FKizAday& A : Adaylar)
			{
				if (AyniAdayMi(A, Yeni))
				{
					const float Gerekli = (Yeni.YolUzunlugu > 0.f ? Yeni.YolUzunlugu / MinYurumeHiziCm : 0.f) + VarisPayiSn;
					A.OmurSn = FMath::Max(A.OmurSn, Gerekli);
					A.DogusZamani = Simdi;
					break;
				}
			}
		}

		if (bLogla)
		{
			UE_LOG(LogTemp, Log, TEXT("KizHedefSecici: %s -> %s | kaynak %s | yol %.0f cm | pil %.0f%% | etkin %.0f"),
				*UEnum::GetValueAsString(EnIyi.Tur),
				*UEnum::GetValueAsString(Yeni.Tur),
				Yeni.Kaynak.IsValid() ? *Yeni.Kaynak->GetName() : TEXT("-"),
				Yeni.YolUzunlugu, Yeni.PilOrani * 100.f, Yeni.EtkinMesafe);
		}
	}

	EnIyi = Yeni;
}

void UKizHedefSecici::TickComponent(float DeltaSeconds, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaSeconds, TickType, ThisTickFunction);

	AActor* Sahip = GetOwner();
	UWorld* Dunya = GetWorld();
	if (!bAktif || !Sahip || !Dunya || !Sahip->HasAuthority())
	{
		return;
	}

	FenerDonusunuYurut(DeltaSeconds);

	Birikim += DeltaSeconds;
	if (Birikim < KararAraligiSn)
	{
		return;
	}
	Birikim = 0.f;

	const double SimdiZaman = Dunya->GetTimeSeconds();
	HedefOyuncuGuncelle(SimdiZaman);
	TakipDurumunuTuret(SimdiZaman);

	if (!bModDinler)
	{
		return;
	}

	const double Simdi = Dunya->GetTimeSeconds();
	Adaylar.RemoveAll([Simdi](const FKizAday& A)
	{
		return Simdi - A.DogusZamani > A.OmurSn;
	});

	// Kız birini GÖRÜYORSA hiçbir şey onu sapmaz (olay listesine bakılmaz, yol sorgusu bile yapılmaz).
	if (bTakipte && KizBoolOku(TEXT("GoruyorMu")))
	{
		return;
	}

	// Kızın şu an yürüdüğü hedef (köşe tahmini / son görülen iz ya da seçilmiş olay).
	FVector TetikKonumu = FVector::ZeroVector;
	float TetikYol = -1.f;
	if (TetikHedefiOku(TetikKonumu))
	{
		TetikYol = YolUzunluguHesapla(Sahip->GetActorLocation(), TetikKonumu);
	}

	// İZ SÜRERKEN (görüş yok): yeni bir olay, iz noktasına giden yolun IzOlayGecisOrani'ndan kısaysa ona geçilir.
	if (bTakipte)
	{
		if (EnIyi.Tur == EKizOlay::Yok && TetikYol > 0.f && !TetikBeklemede(Simdi))
		{
			FKizAday Gecis;
			if (GecisAdayiBul(Sahip->GetActorLocation(), TetikYol, IzOlayGecisOrani, nullptr, Gecis))
			{
				SonGorulmeZamani = -1000.0;        // iz bırakıldı: takip durumu bir sonraki karede sönsün
				SecimiGuncelle(Gecis);
			}
		}
		return;
	}

	FenerleriTara(Simdi);
	FKizAday Secilen = EnIyiSec();

	// BİR OLAYA YÜRÜRKEN (EnIyi boş, kız yolda): yeni olay, mevcut hedefe giden yolun OlayOlayGecisOrani'ndan
	// kısa değilse seçilmez; aday listede bekler, kız varınca (ya da vazgeçince) seçilir.
	if (Secilen.Tur != EKizOlay::Yok && Secilen.Tur != EKizOlay::Fener && EnIyi.Tur == EKizOlay::Yok
		&& TetikYol > 0.f && OlayOlayGecisOrani > 0.f && Secilen.YolUzunlugu >= TetikYol * OlayOlayGecisOrani)
	{
		Secilen = FKizAday();
	}

	// BP'nin bekleme süresi (TetikBeklemeSuresi) dolmadan seçilirse BP hedefi reddeder ama adayı tüketir: olay kaybolur.
	if (Secilen.Tur != EKizOlay::Yok && Secilen.Tur != EKizOlay::Fener && EnIyi.Tur == EKizOlay::Yok && TetikBeklemede(Simdi))
	{
		Secilen = FKizAday();
	}

	SecimiGuncelle(Secilen);
}
