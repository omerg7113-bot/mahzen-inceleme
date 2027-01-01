#pragma once

#include "CoreMinimal.h"
#include "AnahtarDagitici.h"

class UWorld;

/**
 * Haritadaki bp_kapı aktörlerinden ÇALIŞMA ZAMANINDA kurulan oda–kapı–koridor grafı.
 *
 * Sabit oda kuralları ("Depo yalnız salondan", "Kütüphane yalnız tapınaktan"...) yerine
 * erişilebilirlik bu graftan okunur:
 *  - Her kapının `gerekenanahtar` adı (kat, anahtar odası) verir; kapı o odanın kapısıdır.
 *  - Kapının diğer tarafı: kapı konumu başka bir odanın (OdaMerkez/OdaYariBoyut) 60 cm
 *    yakınındaysa o oda, değilse koridor. Yeni krokilerde diğer taraf HER ZAMAN koridordur.
 *  - Kenar = (oda bölgesi) <-> (diğer bölge), geçmek için (kat, anahtar odası) anahtarı gerekir.
 *  - 2. kat koridoru: iki Merdiven anahtarı (kat 1 + kat 2) birlikte gerekir.
 * Koridor/giriş/güvenlik kapıları (kat önekli oda anahtarı taşımayanlar) grafa girmez.
 */
struct MYPROJECT2_API FMahzenKapiGrafi
{
	static constexpr int32 ODA_N = (int32)EMahzenOda::ODA_SAYISI;

	struct FKenar
	{
		int32 A = 0;                               // anahtar odasının bölgesi
		int32 B = 0;                               // kapının diğer tarafı (koridor ya da başka oda)
		int32 AnahtarKat = 0;                      // 0 = 1. kat
		EMahzenOda AnahtarOda = EMahzenOda::Koridor;
		FString KapiAdi;
		bool bOdaOda = false;                      // diğer taraf bir oda (yeni krokilerde hiç olmamalı)
		bool bGecit = false;                       // kilitli koridor geçidi: iki taraf da koridor kümesi
	};

	/** Koridor bölgesi (MahzenBolgeler): ad, kat (0/1), AABB (XY), küme. */
	struct FBolgeKutusu
	{
		FString Ad;
		int32 Kat = 0;
		FVector2D Min = FVector2D::ZeroVector;
		FVector2D Max = FVector2D::ZeroVector;
		int32 Kume = 0;
	};

	TArray<FKenar> Kenarlar;
	TArray<FBolgeKutusu> Bolgeler;
	int32 KumeSayisi = 0;                          // kilitli küme sayısı (kume 1..KumeSayisi)

	/** Kilitli koridor kümesi düğümü: kume >= 1. */
	static int32 KumeDugumu(int32 Kume) { return 2 * ODA_N + (Kume - 1); }
	int32 DugumSayisi() const { return 2 * ODA_N + KumeSayisi; }

	/** Nokta (x,y,kat) hangi koridor bölgesinde? Küme döner (0 = başlangıç koridoru), bulunamazsa INDEX_NONE. */
	int32 KumeBul(int32 Kat, double X, double Y) const;

	/** Tam erişim: ilk ODA_N*2 düğüm oda/koridor (Bolge()), sonrası kilitli koridor kümeleri. */
	void ErisilebilirTam(const bool bAnahtarVar[2][ODA_N], TArray<bool>& Dugumler) const;

	static int32 Bolge(int32 Kat, EMahzenOda Oda) { return Kat * ODA_N + (int32)Oda; }

	/** Dünyadaki kapı aktörlerinden grafı kurar. Boşsa Kenarlar.Num() == 0. */
	static FMahzenKapiGrafi Kur(UWorld* Dunya);

	/** Eldeki anahtarlarla ulaşılabilen odalar (sabit nokta). bOdaErisilir[kat][oda], Koridor dahil. */
	void Erisilebilir(const bool bAnahtarVar[2][ODA_N], bool bOdaErisilir[2][ODA_N]) const;

	/** Doğrudan oda–oda kapısı sayısı (K2 ihlali tespiti). */
	int32 OdaOdaKapiSayisi() const;

	/** MuhurPanosu: "oda -> o odaya açılan kapının sahibi oda" (yeni krokilerde boş). */
	TMap<FString, FString> EkKosulHaritasi() const;

	static FString OdaGorunenAdi(EMahzenOda Oda);
	static FString Normalle(const FString& Ad);
	static bool OdaAdindanEnum(const FString& Ad, EMahzenOda& Out);
};
