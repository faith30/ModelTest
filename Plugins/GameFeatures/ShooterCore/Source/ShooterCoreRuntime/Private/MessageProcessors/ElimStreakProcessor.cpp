// Copyright Epic Games, Inc. All Rights Reserved.

#include "MessageProcessors/ElimStreakProcessor.h"

#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Messages/LyraVerbMessage.h"
#include "Messages/LyraVerbMessageHelpers.h"
#include "NativeGameplayTags.h"
#include "Player/LyraPlayerState.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(ElimStreakProcessor)

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Streak_Elimination_Message, "Lyra.Elimination.Message");

namespace
{
void SendStreakAccoladeToPlayer(UObject* WorldContext, APlayerState* Recipient, FGameplayTag AccoladeTag, const FLyraVerbMessage& Elimination)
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
	LyraPS->ClientBroadcastMessage(Accolade);
	if (APlayerController* PC = LyraPS->GetPlayerController(); PC && PC->IsLocalController())
	{
		UGameplayMessageSubsystem::Get(WorldContext).BroadcastMessage(Accolade.Verb, Accolade);
	}
}
}

void UElimStreakProcessor::StartListening()
{
	Super::StartListening();
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	UGameplayMessageSubsystem& Messages = UGameplayMessageSubsystem::Get(this);
	AddListenerHandle(Messages.RegisterListener(TAG_Streak_Elimination_Message, this, &ThisClass::OnEliminationMessage));
}

void UElimStreakProcessor::StopListening()
{
	PlayerStreakHistory.Empty();
	Super::StopListening();
}

void UElimStreakProcessor::OnEliminationMessage(FGameplayTag Channel, const FLyraVerbMessage& Payload)
{
	APlayerState* TargetPS = ULyraVerbMessageHelpers::GetPlayerStateFromObject(Payload.Target);
	APlayerState* InstigatorPS = ULyraVerbMessageHelpers::GetPlayerStateFromObject(Payload.Instigator);

	// Every death resets the victim, including suicide and deaths without an attacker.
	if (TargetPS)
	{
		PlayerStreakHistory.Remove(TargetPS);
	}

	for (auto It = PlayerStreakHistory.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid())
		{
			It.RemoveCurrent();
		}
	}

	if (!InstigatorPS || InstigatorPS == TargetPS)
	{
		return;
	}

	int32& Streak = PlayerStreakHistory.FindOrAdd(InstigatorPS);
	++Streak;
	if (const FGameplayTag* AccoladeTag = ElimStreakTags.Find(Streak))
	{
		SendStreakAccoladeToPlayer(this, InstigatorPS, *AccoladeTag, Payload);
	}
}
