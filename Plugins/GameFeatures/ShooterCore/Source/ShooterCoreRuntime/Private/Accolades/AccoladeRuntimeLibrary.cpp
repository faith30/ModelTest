// Copyright Epic Games, Inc. All Rights Reserved.

#include "Accolades/AccoladeRuntimeLibrary.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AccoladeRuntimeLibrary)

FGameplayTag UAccoladeRuntimeLibrary::ResolveAccoladeTag(FName TagName)
{
	return FGameplayTag::RequestGameplayTag(TagName, false);
}

FGameplayTagContainer UAccoladeRuntimeLibrary::ResolveAccoladeTags(const TArray<FName>& TagNames)
{
	FGameplayTagContainer Result;
	for (const FName TagName : TagNames)
	{
		const FGameplayTag Tag = ResolveAccoladeTag(TagName);
		if (Tag.IsValid())
		{
			Result.AddTag(Tag);
		}
	}
	return Result;
}

int32 UAccoladeRuntimeLibrary::AdvanceEliminationChain(int32 CurrentCount, double PreviousEliminationTime,
	double CurrentEliminationTime, float WindowSeconds)
{
	const double Gap = CurrentEliminationTime - PreviousEliminationTime;
	return (CurrentCount > 0 && Gap <= static_cast<double>(WindowSeconds)) ? CurrentCount + 1 : 1;
}

bool UAccoladeRuntimeLibrary::AddAccoladeDefinitionRow(UDataTable* DataTable, FName RowName, const FLyraAccoladeDefinitionRow& Row)
{
	if (!DataTable || RowName.IsNone() || DataTable->GetRowStruct() != FLyraAccoladeDefinitionRow::StaticStruct())
	{
		return false;
	}
#if WITH_EDITOR
	DataTable->Modify();
#endif
	DataTable->AddRow(RowName, Row);
	return true;
}
