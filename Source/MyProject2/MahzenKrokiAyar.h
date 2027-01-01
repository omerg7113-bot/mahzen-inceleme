#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "AnahtarDagitici.h"
#include "MahzenKrokiAyar.generated.h"

/**
 * Harita başına anahtar yerleşim kısıtları (K8). DefaultGame.ini:
 *
 * [/Script/MyProject2.MahzenKrokiAyar]
 * HaritaKisitlari=(("FirstPersonMap","Kutuphane>Tapinak;Depo>Salon"),("Mahzen_Kroki_B","..."))
 *
 * Değer: "AnahtarOdası>SaklanabileceğiOda;..." (aynı katta). Oda adları Türkçe karakter/büyük
 * harf farkından bağımsız. Tablo ya da harita satırı yoksa kısıtsız çalışılır ve log'a uyarı yazılır.
 */
UCLASS(Config = Game, DefaultConfig)
class MYPROJECT2_API UMahzenKrokiAyar : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(Config, EditAnywhere, Category = "Kroki")
	TMap<FString, FString> HaritaKisitlari;

	/** Dünyanın harita adı (PIE öneki atılmış). */
	static FString HaritaAdi(const UWorld* Dunya);

	/** Bu harita için kısıtlar: anahtar odası -> yalnız bu odada saklanabilir. false = tablo yok. */
	static bool KisitlariAl(const UWorld* Dunya, TMap<EMahzenOda, EMahzenOda>& Out);
};

/**
 * Koridor bölgeleri (KARAKOL). DefaultGame.ini:
 *
 * [/Script/MyProject2.MahzenBolgeler]
 * +Bolgeler=KOR_K1_HOL|1|1300|1900|2500|2460|0
 *
 * Satır: ad|kat(1/2)|x0|y0|x1|y1|kume. Küme 0 = başlangıç koridoru (her zaman erişilebilir);
 * küme > 0 = yalnız kilitli koridor geçidi (kapı) anahtarıyla açılan bölge. Üretici: Tools/kroki/karakol_bolge.py.
 */
UCLASS(Config = Game, DefaultConfig)
class MYPROJECT2_API UMahzenBolgeler : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(Config, EditAnywhere, Category = "Bolgeler")
	TArray<FString> Bolgeler;
};
