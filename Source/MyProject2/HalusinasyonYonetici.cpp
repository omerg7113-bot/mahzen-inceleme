#include "HalusinasyonYonetici.h"
#include "DisMekanYonetici.h"

#include "EtkilesimSunucu.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "HalusinasyonBileseni.h"
#include "OyunDurumu.h"
#include "OyunSonu.h"
#include "Stats/Stats.h"

namespace
{
	TAutoConsoleVariable<int32> CVarAcik(
		TEXT("mahzen.halusinasyon.acik"), 0, TEXT("0 = halusinasyonlar tamamen kapali (23.12: kullanici istegiyle varsayilan kapali), 1 = acik."), ECVF_Default);
	TAutoConsoleVariable<float> CVarPencere(
		TEXT("mahzen.halusinasyon.pencere"), 200.f, TEXT("Halusinasyon penceresinin uzunlugu (sn)."), ECVF_Default);
	TAutoConsoleVariable<int32> CVarHak(
		TEXT("mahzen.halusinasyon.hak"), 3, TEXT("Her pencerede toplam (tum oyunculara) halusinasyon sayisi."), ECVF_Default);
	TAutoConsoleVariable<float> CVarIlkGecikme(
		TEXT("mahzen.halusinasyon.ilk_gecikme"), 20.f, TEXT("Oyuncular gorulduktan sonra ilk pencerenin baslamasina kadar (sn)."), ECVF_Default);

	/** Oyuncu makinesi bu sureden uzun yanit vermezse istek dusmus sayilir (sn). */
	constexpr double GIstekZamanAsimi = 32.0;
	/** Basarisiz istekten sonra yeni oyuncu denemeden once bekleme (sn). */
	constexpr double GYenidenDeneme = 1.0;
}

bool UHalusinasyonYonetici::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer))
	{
		return false;
	}
	const UWorld* Dunya = Cast<UWorld>(Outer);
	return Dunya && Dunya->IsGameWorld();
}

TStatId UHalusinasyonYonetici::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UHalusinasyonYonetici, STATGROUP_Tickables);
}

void UHalusinasyonYonetici::AdaylariTopla(TArray<UHalusinasyonBileseni*>& Out) const
{
	Out.Reset();
	for (APawn* Pawn : UEtkilesimSunucu::YasayanOyuncular(GetWorld()))
	{
		if (Pawn && !Pawn->IsHidden())
		{
			if (UHalusinasyonBileseni* B = Pawn->FindComponentByClass<UHalusinasyonBileseni>())
			{
				Out.Add(B);
			}
		}
	}
}

void UHalusinasyonYonetici::YeniPencere(double Simdi)
{
	const float Pencere = FMath::Max(20.f, CVarPencere.GetValueOnGameThread());
	const int32 Hak = FMath::Clamp(CVarHak.GetValueOnGameThread(), 0, 20);

	Zamanlar.Reset();
	SiradakiHak = 0;
	bPencereVar = true;
	PencereSonu = Simdi + Pencere;
	// Yeni pencerede önceki pencereden kalan açık istek / yeniden deneme düşer (hak kaybı olmaz: istek zaten sonuçlanmadı).
	YenidenDenemeZamani = 0.0;

	if (Hak > 0)
	{
		// Haklar pencere içine rastgele dağılır; iki hak arası en az `Aralik` sn (uygun dağılım bulunamazsa eşit aralık).
		const float Kenar = 5.f;
		const float EnAzAralik = FMath::Max(8.f, 0.25f * Pencere / Hak);
		bool bTamam = false;
		for (int32 Deneme = 0; Deneme < 200 && !bTamam; ++Deneme)
		{
			TArray<double> Aday;
			for (int32 i = 0; i < Hak; ++i)
			{
				Aday.Add(Simdi + FMath::FRandRange(Kenar, Pencere - Kenar));
			}
			Aday.Sort();
			bTamam = true;
			for (int32 i = 1; i < Aday.Num(); ++i)
			{
				if (Aday[i] - Aday[i - 1] < EnAzAralik)
				{
					bTamam = false;
					break;
				}
			}
			if (bTamam)
			{
				Zamanlar = Aday;
			}
		}
		if (!bTamam)
		{
			for (int32 i = 0; i < Hak; ++i)
			{
				Zamanlar.Add(Simdi + Pencere * (i + 0.5f) / Hak);
			}
		}
	}

	FString Metin;
	for (const double Z : Zamanlar)
	{
		Metin += FString::Printf(TEXT("+%.0f sn  "), Z - Simdi);
	}
	UE_LOG(LogTemp, Log, TEXT("Halusinasyon: yeni pencere (%.0f sn, %d hak): %s"), Pencere, Hak, *Metin);
}

void UHalusinasyonYonetici::IstekGonder(double Simdi, bool bHakTuketir)
{
	TArray<UHalusinasyonBileseni*> Adaylar;
	AdaylariTopla(Adaylar);
	if (Adaylar.Num() == 0)
	{
		return;
	}

	// Oyuncu sayısından bağımsız tek hak: kime geleceği tamamen rastgele (aynı oyuncu üst üste de seçilebilir).
	UHalusinasyonBileseni* Secilen = Adaylar[FMath::RandRange(0, Adaylar.Num() - 1)];
	AcikIstekNo = ++IstekSayaci;
	bIstekAcik = true;
	bAcikIstekHakTuketir = bHakTuketir;
	IstekZamani = Simdi;
	UE_LOG(LogTemp, Log, TEXT("Halusinasyon: istek %d -> %s (%d aday, hak %d/%d)"), AcikIstekNo,
		*GetNameSafe(Secilen->GetOwner()), Adaylar.Num(), SiradakiHak + 1, Zamanlar.Num());
	Secilen->ClientIste(AcikIstekNo);
}

void UHalusinasyonYonetici::SonucAl(int32 IstekNo, bool bBasarili)
{
	UWorld* W = GetWorld();
	if (!W || !bIstekAcik || IstekNo != AcikIstekNo)
	{
		return;
	}
	bIstekAcik = false;
	const double Simdi = W->GetTimeSeconds();
	UE_LOG(LogTemp, Log, TEXT("Halusinasyon: istek %d sonuc: %s"), IstekNo, bBasarili ? TEXT("gosterildi") : TEXT("olmadi"));

	if (!bAcikIstekHakTuketir)
	{
		return;   // test isteği: sıra/hak etkilenmez
	}
	if (bBasarili)
	{
		++SiradakiHak;
	}
	else
	{
		YenidenDenemeZamani = Simdi + GYenidenDeneme;   // başka (rastgele) bir oyuncu dene
	}
}

void UHalusinasyonYonetici::TestIstegi()
{
	UWorld* W = GetWorld();
	if (!W || W->GetNetMode() == NM_Client || bIstekAcik)
	{
		return;
	}
	IstekGonder(W->GetTimeSeconds(), false);
}

void UHalusinasyonYonetici::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UWorld* W = GetWorld();
	if (!W || W->GetNetMode() == NM_Client)
	{
		return;
	}

	Birikim += DeltaTime;
	if (Birikim < 0.25)
	{
		return;
	}
	Birikim = 0.0;

	if (CVarAcik.GetValueOnGameThread() == 0 || UOyunSonu::Aktif() || UOyunDurumu::BeklemedeMi() || ADisMekanYonetici::Bekliyor(GetWorld()))
	{
		return;
	}

	TArray<UHalusinasyonBileseni*> Adaylar;
	AdaylariTopla(Adaylar);
	const double Simdi = W->GetTimeSeconds();
	if (Adaylar.Num() == 0)
	{
		// Oyun (ya da hayatta oyuncu) yok: zamanlayıcıyı sıfırla.
		bBasladi = false;
		bPencereVar = false;
		bIstekAcik = false;
		YenidenDenemeZamani = 0.0;
		return;
	}

	if (!bBasladi)
	{
		bBasladi = true;
		BaslamaZamani = Simdi + FMath::Max(0.f, CVarIlkGecikme.GetValueOnGameThread());
	}
	if (Simdi < BaslamaZamani)
	{
		return;
	}

	if (!bPencereVar || Simdi >= PencereSonu)
	{
		YeniPencere(Simdi);
	}

	if (bIstekAcik)
	{
		if (Simdi - IstekZamani > GIstekZamanAsimi)
		{
			// Oyuncu makinesinden yanıt gelmedi (çıktı/koptu): isteği düşür, başka oyuncuyu dene.
			bIstekAcik = false;
			if (bAcikIstekHakTuketir)
			{
				YenidenDenemeZamani = Simdi + GYenidenDeneme;
			}
		}
		return;
	}

	if (YenidenDenemeZamani > 0.0)
	{
		if (Simdi >= YenidenDenemeZamani)
		{
			YenidenDenemeZamani = 0.0;
			IstekGonder(Simdi, true);
		}
		return;
	}

	if (SiradakiHak < Zamanlar.Num() && Simdi >= Zamanlar[SiradakiHak])
	{
		IstekGonder(Simdi, true);
	}
}
