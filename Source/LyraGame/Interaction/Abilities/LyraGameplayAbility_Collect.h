#pragma once
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "LyraGameplayAbility_Collect.generated.h"

/** Server-only receiver for an already validated interaction gameplay event. */
UCLASS()
class ULyraGameplayAbility_Collect : public ULyraGameplayAbility
{
	GENERATED_BODY()
public:
	ULyraGameplayAbility_Collect();
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};
