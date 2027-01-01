#pragma once
#include "CoreMinimal.h"
class UWorld;
/** Karakol kasetleri (31.12): odalarda gecen eski kayitlar. Sahneler Content/Kaset/kasetler.json icinde; derlemeden degisir. */
void KasetTik(UWorld* W, float Dt);
bool KasetAcikMi();
/** Kizin ya da bebegin isaret ettigi yerler: oda adi, dunya yeri, esyanin yonu. */
struct FKasetIpucuYeri { FString Oda; FVector Yer = FVector::ZeroVector; float Yon = 0; };
const TArray<FKasetIpucuYeri>& KasetIpuclari();
/** Bulunan kasetlerdeki kayitlari ekranda acar. */
void KasetIzle();
bool KasetIzlendiMi(const FString& Oda);
/** Dolabin g numarali gozundeki anahtarin durusu. */
FTransform KasetAnahtarYeri(int32 g);
FString KasetSifre(int32 g);
