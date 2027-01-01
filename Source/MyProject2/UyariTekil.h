#pragma once

#include "CoreMinimal.h"

// 23.12: ekranda ayni anda tek uyari. Yeni uyari cikarken baska kaynagin onceki uyarisi silinir.
namespace UyariTekil
{
	inline void Ac(FName Kanal, TFunction<void()> Kapat)
	{
		static FName Aktif;
		static TFunction<void()> Kapatici;
		if (Aktif != Kanal && Kapatici) { Kapatici(); }
		Aktif = Kanal;
		Kapatici = MoveTemp(Kapat);
	}
}
