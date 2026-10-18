#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ExplorerPIEValidationLibrary.generated.h"

/** Reproducible PIE setup using transient settings, without changing user preferences. */
UCLASS()
class UExplorerPIEValidationLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable) static void StartPIE(bool bMultiplayer);
};
