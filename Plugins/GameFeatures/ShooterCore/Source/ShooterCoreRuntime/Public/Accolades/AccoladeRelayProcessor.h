// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Messages/GameplayMessageProcessor.h"

#include "AccoladeRelayProcessor.generated.h"

struct FLyraVerbMessage;

/** Client-side bridge from a targeted accolade verb to the local HUD notification stream. */
UCLASS(Abstract, BlueprintType, Blueprintable)
class UAccoladeRelayProcessor : public UGameplayMessageProcessor
{
	GENERATED_BODY()

public:
	virtual void StartListening() override;

	/** Called for the targeted client message. The Blueprint relay must explicitly forward it. */
	UFUNCTION(BlueprintImplementableEvent, Category="Accolades", meta=(DisplayName="On Targeted Accolade Received"))
	void OnTargetedAccoladeReceived(FGameplayTag AccoladeTag, const FLyraVerbMessage& Payload);

	/** Blueprint's forwarding step: publishes a local, player-filtered HUD notification. */
	UFUNCTION(BlueprintCallable, Category="Accolades")
	void ForwardAccoladeToHUD(FGameplayTag AccoladeTag, const FLyraVerbMessage& Payload);

private:
	void HandleAccoladeMessage(FGameplayTag Channel, const FLyraVerbMessage& Payload);
};
