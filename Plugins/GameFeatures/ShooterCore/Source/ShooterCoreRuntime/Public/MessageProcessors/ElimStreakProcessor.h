// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Messages/GameplayMessageProcessor.h"

#include "ElimStreakProcessor.generated.h"

// Tracks a streak of eliminations (X eliminations without being eliminated)
UCLASS(Abstract)
class UElimStreakProcessor : public UGameplayMessageProcessor
{
	GENERATED_BODY()

public:
	friend class FAccoladeRulesTest;
	virtual void StartListening() override;
	virtual void StopListening() override;

protected:
	// The event to rebroadcast when a user gets a streak of a certain length
	UPROPERTY(EditDefaultsOnly)
	TMap<int32, FGameplayTag> ElimStreakTags;

	void OnElimination(FGameplayTag Channel, const struct FLyraVerbMessage& Message);
	TMap<TWeakObjectPtr<class APlayerState>, int32> History;
	FGameplayMessageListenerHandle EliminationListener;
};
