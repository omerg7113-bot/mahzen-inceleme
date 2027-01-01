#include "FenerProfilHacmi.h"
#include "Components/BrushComponent.h"
#include "Engine/CollisionProfile.h"

AFenerProfilHacmi::AFenerProfilHacmi()
{
	// Salt-okunur bölge: çarpışma ve olay yok, yalnız konum sorgusu.
	if (UBrushComponent* B = GetBrushComponent())
	{
		B->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		B->SetGenerateOverlapEvents(false);
	}
	SetCanBeDamaged(false);
}
