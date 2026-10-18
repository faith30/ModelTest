// Copyright Epic Games, Inc. All Rights Reserved.

#include "Accolades/AccoladeRelayProcessor.h"

#include "GameFramework/PlayerState.h"
#include "Messages/LyraNotificationMessage.h"
#include "Messages/LyraVerbMessage.h"
#include "NativeGameplayTags.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AccoladeRelayProcessor)

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Accolade_Root, "Lyra.ShooterGame.Accolade");

void UAccoladeRelayProcessor::StartListening()
{
	Super::StartListening();
	FGameplayMessageListenerParams<FLyraVerbMessage> Params;
	Params.MatchType = EGameplayMessageMatch::PartialMatch;
	Params.SetMessageReceivedCallback(this, &ThisClass::HandleAccoladeMessage);
	AddListenerHandle(UGameplayMessageSubsystem::Get(this).RegisterListener(TAG_Accolade_Root, Params));
}

void UAccoladeRelayProcessor::HandleAccoladeMessage(FGameplayTag Channel, const FLyraVerbMessage& Payload)
{
	OnTargetedAccoladeReceived(Channel, Payload);
}

void UAccoladeRelayProcessor::ForwardAccoladeToHUD(FGameplayTag AccoladeTag, const FLyraVerbMessage& Payload)
{
	APlayerState* Recipient = Cast<APlayerState>(Payload.Instigator);
	if (!Recipient || !AccoladeTag.IsValid())
	{
		return;
	}

	FLyraNotificationMessage Notification;
	Notification.TargetPlayer = Recipient;
	Notification.TargetChannel = AccoladeTag;
	Notification.PayloadTag = AccoladeTag;
	UGameplayMessageSubsystem::Get(this).BroadcastMessage(TAG_Lyra_AddNotification_Message, Notification);
}
