// Copyright Epic Games, Inc. All Rights Reserved.

#include "AbilityTask_GrantNearbyInteraction.h"

#include "AbilitySystemComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Interaction/IInteractableTarget.h"
#include "Interaction/InteractionOption.h"
#include "Interaction/InteractionQuery.h"
#include "Interaction/InteractionStatics.h"
#include "Physics/LyraCollisionChannels.h"
#include "TimerManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AbilityTask_GrantNearbyInteraction)

UAbilityTask_GrantNearbyInteraction::UAbilityTask_GrantNearbyInteraction(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

UAbilityTask_GrantNearbyInteraction* UAbilityTask_GrantNearbyInteraction::GrantAbilitiesForNearbyInteractors(UGameplayAbility* OwningAbility, float InteractionScanRange, float InteractionScanRate)
{
	UAbilityTask_GrantNearbyInteraction* MyObj = NewAbilityTask<UAbilityTask_GrantNearbyInteraction>(OwningAbility);
	MyObj->InteractionScanRange = InteractionScanRange;
	MyObj->InteractionScanRate = InteractionScanRate;
	return MyObj;
}

void UAbilityTask_GrantNearbyInteraction::Activate()
{
	SetWaitingOnAvatar();

	UWorld* World = GetWorld();
	World->GetTimerManager().SetTimer(QueryTimerHandle, this, &ThisClass::QueryInteractables, FMath::Max(0.02f, InteractionScanRate), true);
	QueryInteractables();
}

void UAbilityTask_GrantNearbyInteraction::OnDestroy(bool AbilityEnded)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(QueryTimerHandle);
	}

	if (UAbilitySystemComponent* ASC = AbilitySystemComponent.Get())
		for (const auto& Entry : InteractionAbilityCache) ASC->SetRemoveAbilityOnEnd(Entry.Value);
	InteractionAbilityCache.Reset();
	Super::OnDestroy(AbilityEnded);
}

void UAbilityTask_GrantNearbyInteraction::QueryInteractables()
{
	AActor* Avatar = GetAvatarActor();
	UAbilitySystemComponent* ASC = AbilitySystemComponent.Get();
	if (!IsValid(Avatar) || !Avatar->HasAuthority() || !ASC) return;
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GrantInteraction), false, Avatar);
	GetWorld()->OverlapMultiByObjectType(Overlaps, Avatar->GetActorLocation(), FQuat::Identity,
		FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllObjects), FCollisionShape::MakeSphere(InteractionScanRange), Params);
	TArray<TScriptInterface<IInteractableTarget>> Targets;
	UInteractionStatics::AppendInteractableTargetsFromOverlapResults(Overlaps, Targets);
	FInteractionQuery Query;
	Query.RequestingAvatar = Avatar;
	Query.RequestingController = Cast<APawn>(Avatar) ? Cast<APawn>(Avatar)->GetController() : nullptr;
	for (const auto& Target : Targets)
	{
		TArray<FInteractionOption> Options;
		FInteractionOptionBuilder Builder(Target, Options);
		Target->GatherInteractionOptions(Query, Builder);
		for (const auto& Option : Options)
		{
			UClass* Class = Option.InteractionAbilityToGrant;
			// GiveAbility may be deferred while GAS holds its ability-list lock (including
			// our initial activation). Check our pending grants as well as installed specs.
			if (!Class || InteractionAbilityCache.Contains(FObjectKey(Class)) || ASC->FindAbilitySpecFromClass(Class)) continue;
			InteractionAbilityCache.Add(FObjectKey(Class), ASC->GiveAbility(FGameplayAbilitySpec(Class, 1)));
		}
	}
}

