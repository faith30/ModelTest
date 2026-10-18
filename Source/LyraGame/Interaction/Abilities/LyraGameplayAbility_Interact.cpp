// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraGameplayAbility_Interact.h"

#include "AbilitySystemComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Interaction/IInteractableTarget.h"
#include "Interaction/InteractionQuery.h"
#include "Interaction/InteractionStatics.h"
#include "Interaction/Tasks/AbilityTask_GrantNearbyInteraction.h"
#include "Interaction/Tasks/AbilityTask_WaitForInteractableTargets_SingleLineTrace.h"
#include "NativeGameplayTags.h"
#include "Player/LyraPlayerController.h"
#include "UI/IndicatorSystem/IndicatorDescriptor.h"
#include "UI/IndicatorSystem/LyraIndicatorManagerComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraGameplayAbility_Interact)

class UUserWidget;

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Ability_Interaction_Activate,
							  "Ability.Interaction.Activate");
UE_DEFINE_GAMEPLAY_TAG(TAG_INTERACTION_DURATION_MESSAGE,
					   "Ability.Interaction.Duration.Message");

ULyraGameplayAbility_Interact::ULyraGameplayAbility_Interact(
	const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ActivationPolicy = ELyraAbilityActivationPolicy::OnSpawn;
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
}

void ULyraGameplayAbility_Interact::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	if (!ActorInfo || !ActorInfo->AvatarActor.IsValid())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	FInteractionQuery Query;
	Query.RequestingAvatar = ActorInfo->AvatarActor.Get();
	Query.RequestingController = ActorInfo->PlayerController.Get();

	if (ActorInfo->IsLocallyControlled())
	{
		FGameplayAbilityTargetingLocationInfo StartLocation;
		StartLocation.LocationType =
			EGameplayAbilityTargetingLocationType::ActorTransform;
		StartLocation.SourceActor = ActorInfo->AvatarActor.Get();
		auto* WaitTask = UAbilityTask_WaitForInteractableTargets_SingleLineTrace::
			WaitForInteractableTargets_SingleLineTrace(
				this, Query,
				FCollisionProfileName(TEXT("BlockAll")),
				StartLocation, InteractionScanRange, InteractionScanRate, false);
		WaitTask->InteractableObjectsChanged.AddDynamic(
			this, &ThisClass::UpdateInteractions);
		WaitTask->ReadyForActivation();
	}

	if (ActorInfo->IsNetAuthority())
	{
		auto* GrantTask =
			UAbilityTask_GrantNearbyInteraction::GrantAbilitiesForNearbyInteractors(
				this, InteractionScanRange, InteractionScanRate);
		GrantTask->ReadyForActivation();
	}
}

void ULyraGameplayAbility_Interact::EndAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	for (UIndicatorDescriptor* Indicator : Indicators)
	{
		if (Indicator)
		{
			Indicator->UnregisterIndicator();
		}
	}
	Indicators.Reset();
	CurrentOptions.Reset();
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility,
					  bWasCancelled);
}

void ULyraGameplayAbility_Interact::UpdateInteractions(
	const TArray<FInteractionOption>& InteractiveOptions)
{
	if (CurrentOptions == InteractiveOptions)
	{
		return;
	}

	for (UIndicatorDescriptor* Indicator : Indicators)
	{
		if (Indicator)
		{
			Indicator->UnregisterIndicator();
		}
	}
	Indicators.Reset();
	CurrentOptions = InteractiveOptions;

	APlayerController* PC = GetCurrentActorInfo()
								? GetCurrentActorInfo()->PlayerController.Get()
								: nullptr;
	ULyraIndicatorManagerComponent* IndicatorManager =
		ULyraIndicatorManagerComponent::GetComponent(PC);
	if (!IndicatorManager)
	{
		return;
	}

	for (const FInteractionOption& Option : CurrentOptions)
	{
		AActor* TargetActor = UInteractionStatics::GetActorFromInteractableTarget(
			Option.InteractableTarget);
		if (!IsValid(TargetActor) || !TargetActor->GetRootComponent())
		{
			continue;
		}

		TSoftClassPtr<UUserWidget> WidgetClass =
			Option.InteractionWidgetClass.IsNull() ? DefaultInteractionWidgetClass
												   : Option.InteractionWidgetClass;
		if (WidgetClass.IsNull())
		{
			continue;
		}

		UIndicatorDescriptor* Descriptor = NewObject<UIndicatorDescriptor>(this);
		Descriptor->SetDataObject(Option.InteractableTarget.GetObject());
		Descriptor->SetSceneComponent(TargetActor->GetRootComponent());
		Descriptor->SetIndicatorClass(WidgetClass);
		Descriptor->SetAutoRemoveWhenIndicatorComponentIsNull(true);
		IndicatorManager->AddIndicator(Descriptor);
		Indicators.Add(Descriptor);
	}
}

void ULyraGameplayAbility_Interact::TriggerInteraction()
{
	if (CurrentOptions.IsEmpty())
	{
		return;
	}

	const FInteractionOption Option = CurrentOptions[0];
	AActor* Avatar = GetAvatarActorFromActorInfo();
	AActor* TargetActor = UInteractionStatics::GetActorFromInteractableTarget(
		Option.InteractableTarget);
	UAbilitySystemComponent* InstigatorASC =
		GetAbilitySystemComponentFromActorInfo();
	if (!IsValid(Avatar) || !IsValid(TargetActor) || !InstigatorASC ||
		FVector::DistSquared(Avatar->GetActorLocation(),
							 TargetActor->GetActorLocation()) >
			FMath::Square(InteractionScanRange))
	{
		UpdateInteractions({});
		return;
	}

	FGameplayEventData Payload;
	Payload.EventTag = TAG_Ability_Interaction_Activate;
	Payload.Instigator = Avatar;
	Payload.Target = TargetActor;
	Option.InteractableTarget->CustomizeInteractionEventData(
		TAG_Ability_Interaction_Activate, Payload);

	if (Option.InteractionAbilityToGrant)
	{
		if (FGameplayAbilitySpec* Spec = InstigatorASC->FindAbilitySpecFromClass(
				Option.InteractionAbilityToGrant))
		{
			InstigatorASC->TriggerAbilityFromGameplayEvent(
				Spec->Handle, InstigatorASC->AbilityActorInfo.Get(),
				TAG_Ability_Interaction_Activate, &Payload, *InstigatorASC);
		}
	}
	else if (IsValid(Option.TargetAbilitySystem) &&
			 Option.TargetInteractionAbilityHandle.IsValid() &&
			 Option.TargetAbilitySystem->FindAbilitySpecFromHandle(
				 Option.TargetInteractionAbilityHandle))
	{
		Option.TargetAbilitySystem->TriggerAbilityFromGameplayEvent(
			Option.TargetInteractionAbilityHandle,
			Option.TargetAbilitySystem->AbilityActorInfo.Get(),
			TAG_Ability_Interaction_Activate, &Payload,
			*Option.TargetAbilitySystem);
	}
}
