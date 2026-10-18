// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Messages/GameplayMessageProcessor.h"

#include "ElimChainProcessor.generated.h"

USTRUCT()
struct FPlayerElimChainInfo
{
	GENERATED_BODY()

	int32 ChainLength = 0;
	double LastEliminationTime = -DBL_MAX;
};

class APlayerState;
struct FLyraVerbMessage;

// Tracks a chain of eliminations (X eliminations without more than Y seconds passing between each one)
UCLASS(Abstract)
class UElimChainProcessor : public UGameplayMessageProcessor
{
	GENERATED_BODY()

public:
	virtual void StartListening() override;
	virtual void StopListening() override;

protected:
	UPROPERTY(EditDefaultsOnly)
	float ChainTimeLimit = 4.5f;

	// The event to rebroadcast when a user gets a chain of a certain length
	UPROPERTY(EditDefaultsOnly)
	TMap<int32, FGameplayTag> ElimChainTags;

private:
	void OnEliminationMessage(FGameplayTag Channel, const FLyraVerbMessage& Payload);

	// Weak keys ensure disconnected players are never retained by accolade history.
	TMap<TWeakObjectPtr<APlayerState>, FPlayerElimChainInfo> PlayerChainHistory;
};
