// Copyright Epic Games, Inc. All Rights Reserved.

#include "AbilityTask_WaitForInteractableTargets_SingleLineTrace.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "Interaction/InteractionStatics.h"
#include "TimerManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AbilityTask_WaitForInteractableTargets_SingleLineTrace)

UAbilityTask_WaitForInteractableTargets_SingleLineTrace::
	UAbilityTask_WaitForInteractableTargets_SingleLineTrace(
		const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

UAbilityTask_WaitForInteractableTargets_SingleLineTrace*
UAbilityTask_WaitForInteractableTargets_SingleLineTrace::
	WaitForInteractableTargets_SingleLineTrace(
		UGameplayAbility* OwningAbility, FInteractionQuery InteractionQuery,
		FCollisionProfileName TraceProfile,
		FGameplayAbilityTargetingLocationInfo StartLocation,
		float InteractionScanRange, float InteractionScanRate,
		bool bShowDebug)
{
	UAbilityTask_WaitForInteractableTargets_SingleLineTrace* MyObj =
		NewAbilityTask<UAbilityTask_WaitForInteractableTargets_SingleLineTrace>(
			OwningAbility);
	MyObj->InteractionScanRange = InteractionScanRange;
	MyObj->InteractionScanRate = InteractionScanRate;
	MyObj->StartLocation = StartLocation;
	MyObj->InteractionQuery = InteractionQuery;
	MyObj->TraceProfile = TraceProfile;
	MyObj->bShowDebug = bShowDebug;

	return MyObj;
}

void UAbilityTask_WaitForInteractableTargets_SingleLineTrace::Activate()
{
	SetWaitingOnAvatar();

	if (UWorld* World = GetWorld())
	{
		PerformTrace();
		World->GetTimerManager().SetTimer(
			TimerHandle, this, &ThisClass::PerformTrace,
			FMath::Max(InteractionScanRate, 0.02f), true);
	}
}

void UAbilityTask_WaitForInteractableTargets_SingleLineTrace::OnDestroy(
	bool AbilityEnded)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TimerHandle);
	}

	Super::OnDestroy(AbilityEnded);
}

void UAbilityTask_WaitForInteractableTargets_SingleLineTrace::PerformTrace()
{
	AActor* Avatar = Ability ? Ability->GetAvatarActorFromActorInfo() : nullptr;
	UWorld* World = GetWorld();
	if (!Avatar || !World)
	{
		UpdateInteractableOptions(InteractionQuery, {});
		return;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(InteractionTrace), false,
								 Avatar);
	const FVector TraceStart =
		StartLocation.GetTargetingTransform().GetLocation();
	FVector TraceEnd;
	AimWithPlayerController(Avatar, Params, TraceStart, InteractionScanRange,
							TraceEnd, !bTraceAffectsAimPitch);
	FHitResult Hit;
	LineTrace(Hit, World, TraceStart, TraceEnd, TraceProfile.Name, Params);

	TArray<TScriptInterface<IInteractableTarget>> Targets;
	if (Hit.bBlockingHit || Hit.GetActor())
	{
		UInteractionStatics::AppendInteractableTargetsFromHitResult(Hit, Targets);
	}
	UpdateInteractableOptions(InteractionQuery, Targets);

#if ENABLE_DRAW_DEBUG
	if (bShowDebug)
	{
		DrawDebugLine(World, TraceStart, TraceEnd,
					  Hit.bBlockingHit ? FColor::Green : FColor::Red, false,
					  InteractionScanRate);
	}
#endif
}
