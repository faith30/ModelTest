#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "LyraInteractionValidationLibrary.generated.h"
class APlayerController;
/** Development-only test driver; no automatic runtime behavior and no shipping mutations. */
UCLASS()
class ULyraInteractionValidationLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable) static TArray<UWorld*> PlayWorlds();
 UFUNCTION(BlueprintCallable) static FString Snapshot();
 UFUNCTION(BlueprintCallable) static void PlacePlayers(AActor* Target, float Distance = 220.f);
 UFUNCTION(BlueprintCallable) static void AimPlayers(AActor* Target);
 UFUNCTION(BlueprintCallable) static void SendKey(APlayerController* PC, FName Key, bool bPressed);
};
