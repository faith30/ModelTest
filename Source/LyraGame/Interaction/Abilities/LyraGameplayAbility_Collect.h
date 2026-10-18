// Copyright Epic Games, Inc. All Rights Reserved.
#pragma once

#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "LyraGameplayAbility_Collect.generated.h"

/** Server-authoritative terminal step for world inventory pickups. */
UCLASS()
class ULyraGameplayAbility_Collect : public ULyraGameplayAbility
{
	GENERATED_BODY()

public:
	ULyraGameplayAbility_Collect(
		const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual void
	ActivateAbility(const FGameplayAbilitySpecHandle Handle,
					const FGameplayAbilityActorInfo* ActorInfo,
					const FGameplayAbilityActivationInfo ActivationInfo,
					const FGameplayEventData* TriggerEventData) override;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Interaction")
	float MaximumPickupDistance = 550.0f;
};
