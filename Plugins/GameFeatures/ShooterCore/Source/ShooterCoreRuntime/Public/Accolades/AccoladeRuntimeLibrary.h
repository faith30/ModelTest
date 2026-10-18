// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Kismet/BlueprintFunctionLibrary.h"
#include "GameplayTagContainer.h"
#include "Accolades/LyraAccoladeDefinition.h"

#include "AccoladeRuntimeLibrary.generated.h"

/** Small reflected helpers shared by Blueprint configuration and automated resource tooling. */
UCLASS()
class UAccoladeRuntimeLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category="Accolades")
	static FGameplayTag ResolveAccoladeTag(FName TagName);

	UFUNCTION(BlueprintPure, Category="Accolades")
	static FGameplayTagContainer ResolveAccoladeTags(const TArray<FName>& TagNames);

	/** Shared deterministic rule used by the authority processor and automation test. */
	UFUNCTION(BlueprintPure, Category="Accolades")
	static int32 AdvanceEliminationChain(int32 CurrentCount, double PreviousEliminationTime,
		double CurrentEliminationTime, float WindowSeconds);

	/** Generic reflected wrapper used by native editor automation to author real table rows. */
	UFUNCTION(BlueprintCallable, Category="Accolades")
	static bool AddAccoladeDefinitionRow(UDataTable* DataTable, FName RowName, const FLyraAccoladeDefinitionRow& Row);
};
