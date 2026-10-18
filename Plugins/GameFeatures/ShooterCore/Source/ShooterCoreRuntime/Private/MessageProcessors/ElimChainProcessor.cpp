// Copyright Epic Games, Inc. All Rights Reserved.

#include "MessageProcessors/ElimChainProcessor.h"

#include "Accolades/AccoladeRuntimeLibrary.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Messages/LyraVerbMessage.h"
#include "Messages/LyraVerbMessageHelpers.h"
#include "NativeGameplayTags.h"
#include "Player/LyraPlayerState.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(ElimChainProcessor)

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Accolade_Elimination_Message, "Lyra.Elimination.Message");

namespace
{
void SendAccoladeToPlayer(UObject* WorldContext, APlayerState* Recipient, FGameplayTag AccoladeTag, const FLyraVerbMessage& Elimination)
{
	ALyraPlayerState* LyraPS = Cast<ALyraPlayerState>(Recipient);
	if (!LyraPS || !AccoladeTag.IsValid())
	{
		return;
	}

	FLyraVerbMessage Accolade;
	Accolade.Verb = AccoladeTag;
	Accolade.Instigator = Recipient;
	Accolade.Target = Elimination.Target;
	Accolade.ContextTags = Elimination.ContextTags;
	Accolade.Magnitude = 1.0;

	// The RPC reaches only this PlayerState's owning remote connection.
	LyraPS->ClientBroadcastMessage(Accolade);

	// Client RPC implementations do not execute for the listen host/standalone local player.
	if (APlayerController* PC = LyraPS->GetPlayerController(); PC && PC->IsLocalController())
	{
		UGameplayMessageSubsystem::Get(WorldContext).BroadcastMessage(Accolade.Verb, Accolade);
	}
}
}

void UElimChainProcessor::StartListening()
{
	Super::StartListening();
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	UGameplayMessageSubsystem& Messages = UGameplayMessageSubsystem::Get(this);
	AddListenerHandle(Messages.RegisterListener(TAG_Accolade_Elimination_Message, this, &ThisClass::OnEliminationMessage));
}

void UElimChainProcessor::StopListening()
{
	PlayerChainHistory.Empty();
	Super::StopListening();
}

void UElimChainProcessor::OnEliminationMessage(FGameplayTag Channel, const FLyraVerbMessage& Payload)
{
	APlayerState* InstigatorPS = ULyraVerbMessageHelpers::GetPlayerStateFromObject(Payload.Instigator);
	APlayerState* TargetPS = ULyraVerbMessageHelpers::GetPlayerStateFromObject(Payload.Target);
	if (!InstigatorPS || InstigatorPS == TargetPS)
	{
		return; // No attacker and suicides never advance a chain.
	}

	for (auto It = PlayerChainHistory.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid())
		{
			It.RemoveCurrent();
		}
	}

	const double Now = GetServerTime();
	FPlayerElimChainInfo& Info = PlayerChainHistory.FindOrAdd(InstigatorPS);
	Info.ChainLength = UAccoladeRuntimeLibrary::AdvanceEliminationChain(
		Info.ChainLength, Info.LastEliminationTime, Now, ChainTimeLimit);
	Info.LastEliminationTime = Now;

	if (const FGameplayTag* AccoladeTag = ElimChainTags.Find(Info.ChainLength))
	{
		SendAccoladeToPlayer(this, InstigatorPS, *AccoladeTag, Payload);
	}
}
