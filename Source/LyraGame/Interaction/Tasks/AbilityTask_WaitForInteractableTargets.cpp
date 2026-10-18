// Copyright Epic Games, Inc. All Rights Reserved.

#include "Interaction/Tasks/AbilityTask_WaitForInteractableTargets.h"

#include "Abilities/GameplayAbility.h"
#include "AbilitySystemComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Interaction/IInteractableTarget.h"
#include "Interaction/InteractionQuery.h"
#include "Interaction/InteractionStatics.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AbilityTask_WaitForInteractableTargets)

struct FInteractionQuery;

UAbilityTask_WaitForInteractableTargets::
	UAbilityTask_WaitForInteractableTargets(
		const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void UAbilityTask_WaitForInteractableTargets::LineTrace(
	FHitResult& OutHitResult, const UWorld* World, const FVector& Start,
	const FVector& End, FName ProfileName, const FCollisionQueryParams Params)
{
	OutHitResult = FHitResult();
	OutHitResult.TraceStart = Start;
	OutHitResult.TraceEnd = End;
	if (World)
	{
		World->LineTraceSingleByProfile(OutHitResult, Start, End, ProfileName,
										Params);
	}
}

void UAbilityTask_WaitForInteractableTargets::AimWithPlayerController(
	const AActor* InSourceActor, FCollisionQueryParams Params,
	const FVector& TraceStart, float MaxRange, FVector& OutTraceEnd,
	bool bIgnorePitch) const
{
	OutTraceEnd = TraceStart;
	if (!Ability || !InSourceActor)
	{
		return;
	}
	APlayerController* PC =
		Ability->GetCurrentActorInfo()
			? Ability->GetCurrentActorInfo()->PlayerController.Get()
			: nullptr;
	if (!PC)
	{
		return;
	}
	FVector ViewStart;
	FRotator ViewRotation;
	PC->GetPlayerViewPoint(ViewStart, ViewRotation);
	const FVector ViewDirection = ViewRotation.Vector();
	FVector ViewEnd = ViewStart + ViewDirection * MaxRange;
	ClipCameraRayToAbilityRange(ViewStart, ViewDirection, TraceStart, MaxRange,
								ViewEnd);

	FHitResult CameraHit;
	LineTrace(CameraHit, InSourceActor->GetWorld(), ViewStart, ViewEnd,
			  TraceProfile.Name, Params);
	const bool bUseHit = CameraHit.bBlockingHit &&
						 FVector::DistSquared(TraceStart, CameraHit.Location) <=
							 FMath::Square(MaxRange);
	FVector AimDirection =
		((bUseHit ? CameraHit.Location : ViewEnd) - TraceStart).GetSafeNormal();
	if (AimDirection.IsNearlyZero())
	{
		AimDirection = ViewDirection;
	}
	if (bIgnorePitch)
	{
		AimDirection.Z = 0.0f;
		AimDirection.Normalize();
	}
	OutTraceEnd = TraceStart + AimDirection * MaxRange;
}

bool UAbilityTask_WaitForInteractableTargets::ClipCameraRayToAbilityRange(
	FVector CameraLocation, FVector CameraDirection, FVector AbilityCenter,
	float AbilityRange, FVector& ClippedPosition)
{
	const FVector CameraToCenter = AbilityCenter - CameraLocation;
	const float AlongRay = FVector::DotProduct(CameraToCenter, CameraDirection);
	if (AlongRay >= 0.0f)
	{
		const float PerpendicularSq =
			CameraToCenter.SizeSquared() - FMath::Square(AlongRay);
		const float RangeSq = FMath::Square(AbilityRange);
		if (PerpendicularSq <= RangeSq)
		{
			ClippedPosition =
				CameraLocation +
				CameraDirection * (AlongRay + FMath::Sqrt(RangeSq - PerpendicularSq));
			return true;
		}
	}
	return false;
}

void UAbilityTask_WaitForInteractableTargets::UpdateInteractableOptions(
	const FInteractionQuery& InteractQuery,
	const TArray<TScriptInterface<IInteractableTarget>>& InteractableTargets)
{
	TArray<FInteractionOption> NewOptions;
	for (const TScriptInterface<IInteractableTarget>& Target :
		 InteractableTargets)
	{
		if (!Target.GetInterface() ||
			!IsValid(UInteractionStatics::GetActorFromInteractableTarget(Target)))
		{
			continue;
		}
		FInteractionOptionBuilder Builder(Target, NewOptions);
		Target->GatherInteractionOptions(InteractQuery, Builder);
	}

	NewOptions.RemoveAll([](const FInteractionOption& Option) {
		const bool bHasGrantedAbility = Option.InteractionAbilityToGrant != nullptr;
		const bool bHasTargetAbility =
			IsValid(Option.TargetAbilitySystem) &&
			Option.TargetInteractionAbilityHandle.IsValid() &&
			Option.TargetAbilitySystem->FindAbilitySpecFromHandle(
				Option.TargetInteractionAbilityHandle) != nullptr;
		return !Option.InteractableTarget.GetInterface() ||
			   (!bHasGrantedAbility && !bHasTargetAbility);
	});
	NewOptions.Sort();
	if (NewOptions != CurrentOptions)
	{
		CurrentOptions = MoveTemp(NewOptions);
		InteractableObjectsChanged.Broadcast(CurrentOptions);
	}
}
