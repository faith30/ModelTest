// Copyright Epic Games, Inc. All Rights Reserved.

#include "GameplayAbilityTargetActor_Interact.h"
#include "Async/TaskGraphInterfaces.h"
#include "CollisionQueryParams.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/LightWeightInstanceSubsystem.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(GameplayAbilityTargetActor_Interact)

AGameplayAbilityTargetActor_Interact::AGameplayAbilityTargetActor_Interact(
	const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

FHitResult
AGameplayAbilityTargetActor_Interact::PerformTrace(AActor* InSourceActor)
{
	if (!InSourceActor)
	{
		return FHitResult();
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(InteractionTargetActor), false,
								 InSourceActor);
	Params.bReturnPhysicalMaterial = true;
	const FVector TraceStart =
		StartLocation.GetTargetingTransform().GetLocation();
	FVector TraceEnd;
	AimWithPlayerController(InSourceActor, Params, TraceStart, TraceEnd,
							!bTraceAffectsAimPitch);
	FHitResult Result;
	LineTraceWithFilter(Result, InSourceActor->GetWorld(), Filter, TraceStart,
						TraceEnd, TraceProfile.Name, Params);
	if (!Result.bBlockingHit)
	{
		Result.Location = TraceEnd;
	}
#if ENABLE_DRAW_DEBUG
	if (bDebug)
	{
		DrawDebugLine(GetWorld(), TraceStart, TraceEnd,
					  Result.bBlockingHit ? FColor::Green : FColor::Red, false,
					  0.05f);
	}
#endif
	return Result;
}
