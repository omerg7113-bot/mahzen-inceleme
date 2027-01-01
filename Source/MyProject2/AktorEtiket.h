#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

/**
 * Aktörün editördeki etiketi (Outliner adı). GetActorLabel yalnız editör derlemesinde vardır;
 * paketli oyunda boş döner (etikete göre nesne bulan kodlar orada eşleşme bulamaz).
 * KALICI ÇÖZÜM: ilgili aktörlere etiketi Tag olarak yazıp burada Tag okumak.
 */
inline FString MzEtiket(const AActor* A)
{
#if WITH_EDITOR
	return A ? A->GetActorLabel() : FString();
#else
	return FString();
#endif
}
