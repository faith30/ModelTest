// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Messages/GameplayMessageProcessor.h"

#include "ElimChainProcessor.generated.h"

USTRUCT()
struct FPlayerElimChainInfo
{
	GENERATED_BODY()
	int32 Count = 0;
	double LastTime = 0;
};

// Tracks a chain of eliminations (X eliminations without more than Y seconds passing between each one)
UCLASS(Abstract)
class UElimChainProcessor : public UGameplayMessageProcessor
{
	GENERATED_BODY()

public:
	friend class FAccoladeRulesTest;
	virtual void StartListening() override;
	virtual void StopListening() override;

protected:
	UPROPERTY(EditDefaultsOnly)
	float ChainTimeLimit = 4.5f;

	// The event to rebroadcast when a user gets a chain of a certain length
	UPROPERTY(EditDefaultsOnly)
	TMap<int32, FGameplayTag> ElimChainTags;

	void OnElimination(FGameplayTag Channel, const struct FLyraVerbMessage& Message);
	void ProcessAtTime(const struct FLyraVerbMessage& Message, double Now);
	TMap<TWeakObjectPtr<class APlayerState>, FPlayerElimChainInfo> History;
	FGameplayMessageListenerHandle EliminationListener;
};
