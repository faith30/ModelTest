#pragma once
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "LyraGameplayAbility_ToggleInventory.generated.h"
class UCommonActivatableWidget;
UCLASS()
class ULyraGameplayAbility_ToggleInventory : public ULyraGameplayAbility
{
 GENERATED_BODY()
public:
 ULyraGameplayAbility_ToggleInventory();
 UPROPERTY(EditDefaultsOnly) TSubclassOf<UCommonActivatableWidget> WidgetToSpawn;
 virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* Event) override;
 virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
 virtual void InputPressed(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) override;
private:
 void ScreenClosed();
 UPROPERTY() TObjectPtr<UCommonActivatableWidget> Screen;
};
