#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MahzenSCSOnarim.generated.h"

class UBlueprint;

/**
 * Editör aracı: Blueprint bileşen ağacının (SimpleConstructionScript) ham kayıtlarını döker ve bozuk ebeveyn
 * kaydını onarır. Neden: BP_FirstPersonCharacter'ı editörde açmak SubobjectEditor'ı çökertiyordu (kamera düğümünün
 * ebeveyn verisi bozuk); Python bu alanlara erişemiyor. Yalnız editörde anlamlı, oyunda hiçbir şey yapmaz.
 */
UCLASS()
class MYPROJECT2_API UMahzenSCSOnarim : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Her SCS düğümünün ham kayıtlarını satır satır döndürür. */
	UFUNCTION(BlueprintCallable, Category = "Mahzen|Editor")
	static FString SCSDokum(UBlueprint* BP);

	/** Düğümün ebeveyn kaydını yazar (ParentComponentOrVariableName / bIsParentComponentNative / OwnerClassName / AttachToName). */
	UFUNCTION(BlueprintCallable, Category = "Mahzen|Editor")
	static FString SCSEbeveynYaz(UBlueprint* BP, FName Dugum, FName Ebeveyn, bool bEbeveynNative, FName SahipSinif, FName SoketAdi);

	/** Düğümün bileşen şablonunu temiz bir kopyayla değiştirir (özellikler kopyalanır, eski şablon yeniden adlandırılıp atılır). */
	UFUNCTION(BlueprintCallable, Category = "Mahzen|Editor")
	static FString SCSSablonYenile(UBlueprint* BP, FName Dugum);

	/** Kok dugum listesini indeks sirasiyla dokar (null/yinelenen/ulasilamayan kayitlari isaretler). */
	UFUNCTION(BlueprintCallable, Category = "Mahzen|Editor")
	static FString SCSKokDokum(UBlueprint* BP);

	/** Kok listesinden null, yinelenen ve agacta olmayan kayitlari siler. */
	UFUNCTION(BlueprintCallable, Category = "Mahzen|Editor")
	static FString SCSKokTemizle(UBlueprint* BP);

	/** TEST: duğümü yalnız bellekte ağaçtan çıkarır (kaydetme!). Çökme avı için. */
	UFUNCTION(BlueprintCallable, Category = "Mahzen|Editor")
	static FString SCSDugumCikar(UBlueprint* BP, FName Dugum);
};


