#include "MahzenSCSOnarim.h"
#include "Engine/Blueprint.h"
#include "Engine/SCS_Node.h"
#include "Engine/SimpleConstructionScript.h"
#include "Components/SceneComponent.h"
#include "Engine/Engine.h"

FString UMahzenSCSOnarim::SCSDokum(UBlueprint* BP)
{
	if (!BP || !BP->SimpleConstructionScript)
	{
		return TEXT("BP ya da SCS yok");
	}
	USimpleConstructionScript* SCS = BP->SimpleConstructionScript;
	FString Cikti;
	const TArray<USCS_Node*>& Hepsi = SCS->GetAllNodes();
	const TArray<USCS_Node*>& Kokler = SCS->GetRootNodes();
	Cikti += FString::Printf(TEXT("dugum=%d kok=%d\n"), Hepsi.Num(), Kokler.Num());
	for (USCS_Node* N : Hepsi)
	{
		if (!N)
		{
			Cikti += TEXT("NULL DUGUM\n");
			continue;
		}
		Cikti += FString::Printf(TEXT("%s | sinif=%s | sablon=%s | kok=%d | ebeveyn='%s' native=%d sahip='%s' soket='%s' | cocuk=%d\n"),
			*N->GetVariableName().ToString(),
			N->ComponentClass ? *N->ComponentClass->GetName() : TEXT("NULL"),
			N->ComponentTemplate ? *N->ComponentTemplate->GetClass()->GetName() : TEXT("NULL"),
			Kokler.Contains(N) ? 1 : 0,
			*N->ParentComponentOrVariableName.ToString(),
			N->bIsParentComponentNative ? 1 : 0,
			*N->ParentComponentOwnerClassName.ToString(),
			*N->AttachToName.ToString(),
			N->GetChildNodes().Num());
	}
	return Cikti;
}

FString UMahzenSCSOnarim::SCSEbeveynYaz(UBlueprint* BP, FName Dugum, FName Ebeveyn, bool bEbeveynNative, FName SahipSinif, FName SoketAdi)
{
	if (!BP || !BP->SimpleConstructionScript)
	{
		return TEXT("BP ya da SCS yok");
	}
	for (USCS_Node* N : BP->SimpleConstructionScript->GetAllNodes())
	{
		if (N && N->GetVariableName() == Dugum)
		{
			N->Modify();
			N->ParentComponentOrVariableName = Ebeveyn;
			N->bIsParentComponentNative = bEbeveynNative;
			N->ParentComponentOwnerClassName = SahipSinif;
			N->AttachToName = SoketAdi;
			BP->MarkPackageDirty();
			return TEXT("tamam");
		}
	}
	return TEXT("dugum bulunamadi");
}

FString UMahzenSCSOnarim::SCSSablonYenile(UBlueprint* BP, FName Dugum)
{
	if (!BP || !BP->SimpleConstructionScript)
	{
		return TEXT("BP ya da SCS yok");
	}
	for (USCS_Node* N : BP->SimpleConstructionScript->GetAllNodes())
	{
		if (!N || N->GetVariableName() != Dugum || !N->ComponentTemplate)
		{
			continue;
		}
		UActorComponent* Eski = N->ComponentTemplate;
		UObject* Dis = Eski->GetOuter();
		const FName Ad = Eski->GetFName();
		N->Modify();
		Eski->Rename(*MakeUniqueObjectName(Dis, Eski->GetClass(), *(Ad.ToString() + TEXT("_ESKI"))).ToString(), nullptr, REN_DontCreateRedirectors | REN_NonTransactional | REN_ForceNoResetLoaders);
		UActorComponent* Yeni = NewObject<UActorComponent>(Dis, Eski->GetClass(), Ad, RF_Transactional);
		UEngine::FCopyPropertiesForUnrelatedObjectsParams P;
		P.bDoDelta = false;
		UEngine::CopyPropertiesForUnrelatedObjects(Eski, Yeni, P);
		N->ComponentTemplate = Yeni;
		BP->MarkPackageDirty();
		return FString::Printf(TEXT("tamam: %s yenilendi (eski %s)"), *Ad.ToString(), *Eski->GetName());
	}
	return TEXT("dugum bulunamadi");
}
FString UMahzenSCSOnarim::SCSKokDokum(UBlueprint* BP)
{
	if (!BP || !BP->SimpleConstructionScript)
	{
		return TEXT("BP ya da SCS yok");
	}
	const TArray<USCS_Node*>& Kokler = BP->SimpleConstructionScript->GetRootNodes();
	const TArray<USCS_Node*> Hepsi = BP->SimpleConstructionScript->GetAllNodes();
	FString Cikti;
	for (int32 i = 0; i < Kokler.Num(); ++i)
	{
		USCS_Node* N = Kokler[i];
		const bool bYinelenen = N && Kokler.Find(N) != i;
		Cikti += FString::Printf(TEXT("[%d] %s null=%d yinelenen=%d agacta=%d\n"), i, N ? *N->GetVariableName().ToString() : TEXT("-"), N ? 0 : 1, bYinelenen ? 1 : 0, (N && Hepsi.Contains(N)) ? 1 : 0);
	}
	return Cikti;
}

FString UMahzenSCSOnarim::SCSKokTemizle(UBlueprint* BP)
{
	if (!BP || !BP->SimpleConstructionScript)
	{
		return TEXT("BP ya da SCS yok");
	}
	USimpleConstructionScript* SCS = BP->SimpleConstructionScript;
	const TArray<USCS_Node*> Kokler = SCS->GetRootNodes();
	int32 Silinen = 0;
	TSet<USCS_Node*> Gorulen;
	const TArray<USCS_Node*> Agac = SCS->GetAllNodes();
	SCS->Modify();
	for (USCS_Node* N : Kokler)
	{
		if (!N)
		{
			continue;
		}
		if (Gorulen.Contains(N) || !Agac.Contains(N))
		{
			// Yetim/yinelenen kok kaydi: yalniz bu nesneyi kok listesinden cikar
			SCS->RemoveNode(N, false);
			++Silinen;
			continue;
		}
		Gorulen.Add(N);
	}
	BP->MarkPackageDirty();
	return FString::Printf(TEXT("silinen kayit=%d, kalan kok=%d"), Silinen, SCS->GetRootNodes().Num());
}





FString UMahzenSCSOnarim::SCSDugumCikar(UBlueprint* BP, FName Dugum)
{
	if (!BP || !BP->SimpleConstructionScript)
	{
		return TEXT("BP ya da SCS yok");
	}
	for (USCS_Node* N : BP->SimpleConstructionScript->GetAllNodes())
	{
		if (N && N->GetVariableName() == Dugum)
		{
			BP->SimpleConstructionScript->RemoveNode(N, false);
			return TEXT("cikarildi");
		}
	}
	return TEXT("dugum bulunamadi");
}
