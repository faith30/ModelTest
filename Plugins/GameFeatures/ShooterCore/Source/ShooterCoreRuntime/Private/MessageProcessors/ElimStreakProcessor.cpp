// Copyright Epic Games, Inc. All Rights Reserved.

#include "MessageProcessors/ElimStreakProcessor.h"
#include "Messages/LyraVerbMessage.h"
#include "Messages/LyraVerbMessageHelpers.h"
#include "GameFramework/PlayerState.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(ElimStreakProcessor)

void UElimStreakProcessor::StartListening()
{
	StopListening();
	if (GetOwner() && GetOwner()->HasAuthority())
		EliminationListener = UGameplayMessageSubsystem::Get(this).RegisterListener(FGameplayTag::RequestGameplayTag(TEXT("Lyra.Elimination.Message")), this, &ThisClass::OnElimination);
}

void UElimStreakProcessor::StopListening()
{
	EliminationListener.Unregister();
	History.Empty();
}

void UElimStreakProcessor::OnElimination(FGameplayTag Channel, const FLyraVerbMessage& Message)
{
	if (!GetOwner()->HasAuthority()) return;
	for (auto It = History.CreateIterator(); It; ++It) if (!It.Key().IsValid()) It.RemoveCurrent();
	APlayerState* Victim = ULyraVerbMessageHelpers::GetPlayerStateFromObject(Message.Target);
	if (Victim) History.Remove(Victim); // Death always resets, including suicide and environmental damage.
	APlayerState* Killer = ULyraVerbMessageHelpers::GetPlayerStateFromObject(Message.Instigator);
	if (!IsValid(Killer) || !IsValid(Victim) || Killer == Victim) return;
	const int32 Count = ++History.FindOrAdd(Killer);
	if (const FGameplayTag* Tag = ElimStreakTags.Find(Count); Tag && Tag->IsValid())
	{
		FLyraVerbMessage Award;
		Award.Verb = *Tag;
		Award.Instigator = Killer;
		Award.Target = Killer;
		Award.Magnitude = Count;
		UGameplayMessageSubsystem::Get(this).BroadcastMessage(*Tag, Award);
	}
}
