// Copyright Epic Games, Inc. All Rights Reserved.

#include "AbilityTask_GrantNearbyInteraction.h"

#include "AbilitySystemComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "Interaction/IInteractableTarget.h"
#include "Interaction/InteractionOption.h"
#include "Interaction/InteractionQuery.h"
#include "Interaction/InteractionStatics.h"
#include "Physics/LyraCollisionChannels.h"
#include "TimerManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AbilityTask_GrantNearbyInteraction)

UAbilityTask_GrantNearbyInteraction::UAbilityTask_GrantNearbyInteraction(
	const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

UAbilityTask_GrantNearbyInteraction*
UAbilityTask_GrantNearbyInteraction::GrantAbilitiesForNearbyInteractors(
	UGameplayAbility* OwningAbility, float InteractionScanRange,
	float InteractionScanRate)
{
	UAbilityTask_GrantNearbyInteraction* MyObj =
		NewAbilityTask<UAbilityTask_GrantNearbyInteraction>(OwningAbility);
	MyObj->InteractionScanRange = InteractionScanRange;
	MyObj->InteractionScanRate = InteractionScanRate;
	return MyObj;
}

void UAbilityTask_GrantNearbyInteraction::Activate()
{
	SetWaitingOnAvatar();

	if (UWorld* World = GetWorld())
	{
		QueryInteractables();
		World->GetTimerManager().SetTimer(
			QueryTimerHandle, this, &ThisClass::QueryInteractables,
			FMath::Max(InteractionScanRate, 0.02f), true);
	}
}

void UAbilityTask_GrantNearbyInteraction::OnDestroy(bool AbilityEnded)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(QueryTimerHandle);
	}
	if (UAbilitySystemComponent* ASC = AbilitySystemComponent.Get())
	{
		if (AActor* Avatar = Ability ? Ability->GetAvatarActorFromActorInfo() : nullptr; Avatar && Avatar->HasAuthority())
		{
			for (const TPair<FObjectKey, FGameplayAbilitySpecHandle>& Entry : InteractionAbilityCache)
			{
				ASC->ClearAbility(Entry.Value);
			}
		}
	}
	InteractionAbilityCache.Reset();

	Super::OnDestroy(AbilityEnded);
}

void UAbilityTask_GrantNearbyInteraction::QueryInteractables()
{
	UAbilitySystemComponent* ASC = AbilitySystemComponent.Get();
	AActor* Avatar = Ability ? Ability->GetAvatarActorFromActorInfo() : nullptr;
	UWorld* World = GetWorld();
	if (!ASC || !Avatar || !World || !Avatar->HasAuthority())
	{
		return;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(GrantNearbyInteraction), false,
								 Avatar);
	TArray<FOverlapResult> Overlaps;
	World->OverlapMultiByChannel(
		Overlaps, Avatar->GetActorLocation(), FQuat::Identity,
		Lyra_TraceChannel_Interaction,
		FCollisionShape::MakeSphere(InteractionScanRange), Params);

	TArray<TScriptInterface<IInteractableTarget>> Targets;
	UInteractionStatics::AppendInteractableTargetsFromOverlapResults(Overlaps,
																	 Targets);
	FInteractionQuery Query;
	Query.RequestingAvatar = Avatar;
	Query.RequestingController = Cast<AController>(Avatar->GetOwner());

	TSet<FObjectKey> RequiredAbilities;
	for (const TScriptInterface<IInteractableTarget>& Target : Targets)
	{
		if (!Target.GetInterface())
		{
			continue;
		}
		TArray<FInteractionOption> Options;
		FInteractionOptionBuilder Builder(Target, Options);
		Target->GatherInteractionOptions(Query, Builder);
		for (const FInteractionOption& Option : Options)
		{
			if (Option.InteractionAbilityToGrant)
			{
				const FObjectKey Key(Option.InteractionAbilityToGrant.Get());
				RequiredAbilities.Add(Key);
				if (!ASC->FindAbilitySpecFromClass(Option.InteractionAbilityToGrant) &&
					!InteractionAbilityCache.Contains(Key))
				{
					const FGameplayAbilitySpecHandle Handle = ASC->GiveAbility(
						FGameplayAbilitySpec(Option.InteractionAbilityToGrant, 1,
											 INDEX_NONE, Target.GetObject()));
					InteractionAbilityCache.Add(Key, Handle);
				}
			}
		}
	}

	for (auto It = InteractionAbilityCache.CreateIterator(); It; ++It)
	{
		if (!RequiredAbilities.Contains(It.Key()))
		{
			ASC->ClearAbility(It.Value());
			It.RemoveCurrent();
		}
	}
}
