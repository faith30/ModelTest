// Copyright Epic Games, Inc. All Rights Reserved.

#include "MessageProcessors/ElimChainProcessor.h"
#include "Messages/LyraVerbMessage.h"
#include "Messages/LyraVerbMessageHelpers.h"
#include "GameFramework/PlayerState.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(ElimChainProcessor)

void UElimChainProcessor::StartListening()
{
	StopListening();
	if (GetOwner() && GetOwner()->HasAuthority())
		EliminationListener = UGameplayMessageSubsystem::Get(this).RegisterListener(FGameplayTag::RequestGameplayTag(TEXT("Lyra.Elimination.Message")), this, &ThisClass::OnElimination);
}

void UElimChainProcessor::StopListening()
{
	EliminationListener.Unregister();
	History.Empty();
}

void UElimChainProcessor::OnElimination(FGameplayTag Channel, const FLyraVerbMessage& Message)
{
	ProcessAtTime(Message, GetServerTime());
}

void UElimChainProcessor::ProcessAtTime(const FLyraVerbMessage& Message, double Now)
{
	if (!GetOwner()->HasAuthority()) return;
	for (auto It = History.CreateIterator(); It; ++It) if (!It.Key().IsValid()) It.RemoveCurrent();
	APlayerState* Killer = ULyraVerbMessageHelpers::GetPlayerStateFromObject(Message.Instigator);
	APlayerState* Victim = ULyraVerbMessageHelpers::GetPlayerStateFromObject(Message.Target);
	if (!IsValid(Killer) || !IsValid(Victim) || Killer == Victim) return;
	FPlayerElimChainInfo& Info = History.FindOrAdd(Killer);
	Info.Count = Info.Count > 0 && Now >= Info.LastTime && Now - Info.LastTime <= ChainTimeLimit ? Info.Count + 1 : 1;
	Info.LastTime = Now;
	if (const FGameplayTag* Tag = ElimChainTags.Find(Info.Count); Tag && Tag->IsValid())
	{
		FLyraVerbMessage Award;
		Award.Verb = *Tag;
		Award.Instigator = Killer;
		Award.Target = Killer;
		Award.Magnitude = Info.Count;
		UGameplayMessageSubsystem::Get(this).BroadcastMessage(*Tag, Award);
	}
}
