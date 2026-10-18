// Copyright Epic Games, Inc. All Rights Reserved.

#include "Interaction/Tasks/AbilityTask_WaitForInteractableTargets.h"

#include "AbilitySystemComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Interaction/IInteractableTarget.h"
#include "Interaction/InteractionQuery.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AbilityTask_WaitForInteractableTargets)

struct FInteractionQuery;

UAbilityTask_WaitForInteractableTargets::UAbilityTask_WaitForInteractableTargets(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void UAbilityTask_WaitForInteractableTargets::LineTrace(FHitResult& OutHitResult, const UWorld* World, const FVector& Start, const FVector& End, FName ProfileName, const FCollisionQueryParams Params)
{
	OutHitResult = FHitResult();
	if (World) World->LineTraceSingleByProfile(OutHitResult, Start, End, ProfileName, Params);
}

void UAbilityTask_WaitForInteractableTargets::AimWithPlayerController(const AActor* InSourceActor, FCollisionQueryParams Params, const FVector& TraceStart, float MaxRange, FVector& OutTraceEnd, bool bIgnorePitch) const
{
	FVector Camera = TraceStart;
	FRotator Rotation = InSourceActor ? InSourceActor->GetActorRotation() : FRotator::ZeroRotator;
	if (const FGameplayAbilityActorInfo* Info = Ability ? Ability->GetCurrentActorInfo() : nullptr)
		if (APlayerController* PC = Info->PlayerController.Get()) PC->GetPlayerViewPoint(Camera, Rotation);
	if (bIgnorePitch) Rotation.Pitch = 0;
	OutTraceEnd = TraceStart + Rotation.Vector() * MaxRange;
	ClipCameraRayToAbilityRange(Camera, Rotation.Vector(), TraceStart, MaxRange, OutTraceEnd);
}

bool UAbilityTask_WaitForInteractableTargets::ClipCameraRayToAbilityRange(FVector CameraLocation, FVector CameraDirection, FVector AbilityCenter, float AbilityRange, FVector& ClippedPosition)
{
	CameraDirection = CameraDirection.GetSafeNormal();
	const FVector Offset = CameraLocation - AbilityCenter;
	const float B = FVector::DotProduct(Offset, CameraDirection);
	const float D = B * B - Offset.SizeSquared() + AbilityRange * AbilityRange;
	if (D < 0 || CameraDirection.IsNearlyZero()) return false;
	const float T = -B + FMath::Sqrt(D);
	if (T < 0) return false;
	ClippedPosition = CameraLocation + CameraDirection * T;
	return true;
}

void UAbilityTask_WaitForInteractableTargets::UpdateInteractableOptions(const FInteractionQuery& InteractQuery, const TArray<TScriptInterface<IInteractableTarget>>& InteractableTargets)
{
	TArray<FInteractionOption> Options;
	for (const auto& Target : InteractableTargets)
	{
		if (!IsValid(Target.GetObject()) || !Target.GetInterface()) continue;
		TArray<FInteractionOption> Gathered;
		FInteractionOptionBuilder Builder(Target, Gathered);
		Target->GatherInteractionOptions(InteractQuery, Builder);
		for (FInteractionOption& Option : Gathered)
		{
			UAbilitySystemComponent* ASC = Option.TargetAbilitySystem;
			FGameplayAbilitySpec* Spec = nullptr;
			if (Option.InteractionAbilityToGrant && AbilitySystemComponent.IsValid())
			{
				ASC = AbilitySystemComponent.Get();
				Spec = ASC->FindAbilitySpecFromClass(Option.InteractionAbilityToGrant);
			}
			else if (IsValid(ASC)) Spec = ASC->FindAbilitySpecFromHandle(Option.TargetInteractionAbilityHandle);
			if (!Spec || !Spec->Ability || !ASC->AbilityActorInfo.IsValid()) continue;
			// Lyra abilities require a Lyra ASC; arbitrary native GameplayAbilities may use a base ASC.
			if (Spec->Ability->IsA<ULyraGameplayAbility>() && !ASC->IsA<ULyraAbilitySystemComponent>()) continue;
			// CanActivateAbility intentionally rejects client execution of server-only abilities
			// and simulated target avatars. Those are previewable options, not local executions.
			// The authority always runs the full check again immediately before dispatch.
			const bool bAuthority = InteractQuery.RequestingAvatar.IsValid() && InteractQuery.RequestingAvatar->HasAuthority();
			const auto Security = Spec->Ability->GetNetSecurityPolicy();
			const bool bCanCheckLocally = Option.InteractionAbilityToGrant && Security != EGameplayAbilityNetSecurityPolicy::ServerOnly && Security != EGameplayAbilityNetSecurityPolicy::ServerOnlyExecution;
			if ((bAuthority || bCanCheckLocally) && !Spec->Ability->CanActivateAbility(Spec->Handle, ASC->AbilityActorInfo.Get())) continue;
			Option.TargetAbilitySystem = ASC;
			Option.TargetInteractionAbilityHandle = Spec->Handle;
			Options.AddUnique(Option);
		}
	}
	if (Options != CurrentOptions)
	{
		CurrentOptions = MoveTemp(Options);
		if (ShouldBroadcastAbilityTaskDelegates()) InteractableObjectsChanged.Broadcast(CurrentOptions);
	}
}
