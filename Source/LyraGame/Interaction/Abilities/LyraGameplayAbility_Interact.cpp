// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraGameplayAbility_Interact.h"

#include "AbilitySystemComponent.h"
#include "Interaction/IInteractableTarget.h"
#include "Interaction/InteractionStatics.h"
#include "Interaction/Tasks/AbilityTask_GrantNearbyInteraction.h"
#include "NativeGameplayTags.h"
#include "Player/LyraPlayerController.h"
#include "UI/IndicatorSystem/IndicatorDescriptor.h"
#include "UI/IndicatorSystem/LyraIndicatorManagerComponent.h"
#include "Interaction/Tasks/AbilityTask_WaitForInteractableTargets_SingleLineTrace.h"
#include "Abilities/Tasks/AbilityTask_WaitInputPress.h"
#include "Interaction/InteractionQuery.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraGameplayAbility_Interact)

class UUserWidget;

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Ability_Interaction_Activate, "Ability.Interaction.Activate");
UE_DEFINE_GAMEPLAY_TAG(TAG_INTERACTION_DURATION_MESSAGE, "Ability.Interaction.Duration.Message");

ULyraGameplayAbility_Interact::ULyraGameplayAbility_Interact(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ActivationPolicy = ELyraAbilityActivationPolicy::OnSpawn;
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
}

void ULyraGameplayAbility_Interact::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	if (!ActorInfo || !ActorInfo->AvatarActor.IsValid()) return;
	if (ActorInfo->IsNetAuthority())
	{
		ActorInfo->AbilitySystemComponent->AbilityTargetDataSetDelegate(Handle, ActivationInfo.GetActivationPredictionKey()).AddUObject(this, &ThisClass::OnTargetData);
		auto* Grant = UAbilityTask_GrantNearbyInteraction::GrantAbilitiesForNearbyInteractors(this, InteractionScanRange, InteractionScanRate);
		Grant->ReadyForActivation();
	}
	FInteractionQuery Query;
	Query.RequestingAvatar = ActorInfo->AvatarActor;
	Query.RequestingController = ActorInfo->PlayerController;
	ScanTask = UAbilityTask_WaitForInteractableTargets_SingleLineTrace::WaitForInteractableTargets_SingleLineTrace(this, Query,
		FCollisionProfileName(TEXT("Interaction")), FGameplayAbilityTargetingLocationInfo(), InteractionScanRange, InteractionScanRate, false);
	ScanTask->InteractableObjectsChanged.AddDynamic(this, &ThisClass::UpdateInteractions);
	ScanTask->ReadyForActivation();
	WaitForInput();
}

void ULyraGameplayAbility_Interact::UpdateInteractions(const TArray<FInteractionOption>& InteractiveOptions)
{
	if (CurrentOptions == InteractiveOptions) return;
	for (UIndicatorDescriptor* Indicator : Indicators) if (Indicator) Indicator->UnregisterIndicator();
	Indicators.Reset();
	CurrentOptions = InteractiveOptions;
	if (!CurrentActorInfo || !CurrentActorInfo->IsLocallyControlled()) return;
	ULyraIndicatorManagerComponent* Manager = ULyraIndicatorManagerComponent::GetComponent(GetLyraPlayerControllerFromActorInfo());
	if (!Manager) return;
	for (const FInteractionOption& Option : CurrentOptions)
	{
		AActor* Actor = UInteractionStatics::GetActorFromInteractableTarget(Option.InteractableTarget);
		if (!IsValid(Actor) || !Actor->GetRootComponent()) continue;
		UIndicatorDescriptor* Indicator = NewObject<UIndicatorDescriptor>(this);
		Indicator->SetDataObject(Option.InteractableTarget.GetObject());
		Indicator->SetSceneComponent(Actor->GetRootComponent());
		Indicator->SetIndicatorClass(Option.InteractionWidgetClass.IsNull() ? DefaultInteractionWidgetClass : Option.InteractionWidgetClass);
		Indicator->SetAutoRemoveWhenIndicatorComponentIsNull(true);
		Manager->AddIndicator(Indicator);
		Indicators.Add(Indicator);
		break;
	}
}

void ULyraGameplayAbility_Interact::TriggerInteraction()
{
	if (!CurrentActorInfo || !CurrentActorInfo->IsNetAuthority() || !ScanTask) return;
	ScanTask->RefreshTargets();
	if (CurrentOptions.IsEmpty())
	{
		UE_LOG(LogTemp, Verbose, TEXT("Interaction rejected: no visible eligible target"));
		return;
	}
	const FInteractionOption Option = CurrentOptions[0];
	UAbilitySystemComponent* ASC = Option.TargetAbilitySystem;
	AActor* TargetActor = UInteractionStatics::GetActorFromInteractableTarget(Option.InteractableTarget);
	// A competing pickup must never silently fall through to a different actor
	// behind the item the client actually selected.
	if (RequestedTarget.IsValid() && RequestedTarget.Get() != TargetActor) return;
	if (!IsValid(TargetActor) || !IsValid(Option.InteractableTarget.GetObject()) || !Option.InteractableTarget.GetInterface() || !IsValid(ASC)) return;
	FGameplayAbilitySpec* Spec = ASC->FindAbilitySpecFromHandle(Option.TargetInteractionAbilityHandle);
	if (!Spec || !Spec->Ability || !ASC->AbilityActorInfo.IsValid()) return;
	FGameplayEventData Event;
	Event.EventTag = TAG_Ability_Interaction_Activate;
	Event.Instigator = GetAvatarActorFromActorInfo();
	Event.Target = TargetActor;
	Event.OptionalObject = Option.InteractableTarget.GetObject();
	Option.InteractableTarget->CustomizeInteractionEventData(Event.EventTag, Event);
	const bool bActivated = ASC->TriggerAbilityFromGameplayEvent(Spec->Handle, ASC->AbilityActorInfo.Get(), Event.EventTag, &Event, *ASC);
	UE_LOG(LogTemp, Log, TEXT("Interaction dispatch target=%s accepted=%d"), *GetNameSafe(TargetActor), bActivated);
}

void ULyraGameplayAbility_Interact::WaitForInput()
{
	InputTask = UAbilityTask_WaitInputPress::WaitInputPress(this, false);
	InputTask->OnPress.AddDynamic(this, &ThisClass::OnInteractionPressed);
	InputTask->ReadyForActivation();
}

void ULyraGameplayAbility_Interact::OnInteractionPressed(float TimeWaited)
{
	if (CurrentActorInfo && CurrentActorInfo->IsNetAuthority())
	{
		if (CurrentActorInfo->IsLocallyControlled()) TriggerInteraction();
	}
	else if (ScanTask && CurrentActorInfo && CurrentActorInfo->AbilitySystemComponent.IsValid())
	{
		ScanTask->RefreshTargets();
		if (!CurrentOptions.IsEmpty())
		{
			AActor* Target = UInteractionStatics::GetActorFromInteractableTarget(CurrentOptions[0].InteractableTarget);
			if (IsValid(Target))
			{
				FGameplayAbilityTargetDataHandle Data;
				auto* Actors = new FGameplayAbilityTargetData_ActorArray();
				Actors->TargetActorArray.Add(Target);
				Data.Add(Actors);
				auto* ASC = CurrentActorInfo->AbilitySystemComponent.Get();
				ASC->ServerSetReplicatedTargetData(CurrentSpecHandle, CurrentActivationInfo.GetActivationPredictionKey(), Data, FGameplayTag(), ASC->ScopedPredictionKey);
			}
		}
	}
	if (IsActive()) WaitForInput();
}

void ULyraGameplayAbility_Interact::OnTargetData(const FGameplayAbilityTargetDataHandle& Data, FGameplayTag ApplicationTag)
{
	AActor* Target = nullptr;
	if (Data.Num() == 1 && Data.Get(0))
	{
		const auto Actors = Data.Get(0)->GetActors();
		if (Actors.Num() == 1) Target = Actors[0].Get();
	}
	CurrentActorInfo->AbilitySystemComponent->ConsumeClientReplicatedTargetData(CurrentSpecHandle, CurrentActivationInfo.GetActivationPredictionKey());
	if (!IsValid(Target) || !IsActive()) return;
	RequestedTarget = Target;
	TriggerInteraction();
	RequestedTarget.Reset();
}

void ULyraGameplayAbility_Interact::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	UpdateInteractions({});
	if (InputTask && ActorInfo && ActorInfo->AbilitySystemComponent.IsValid())
		ActorInfo->AbilitySystemComponent->AbilityReplicatedEventDelegate(EAbilityGenericReplicatedEvent::InputPressed, Handle, ActivationInfo.GetActivationPredictionKey()).RemoveAll(InputTask);
	InputTask = nullptr;
	if (ActorInfo && ActorInfo->AbilitySystemComponent.IsValid())
	{
		ActorInfo->AbilitySystemComponent->AbilityTargetDataSetDelegate(Handle, ActivationInfo.GetActivationPredictionKey()).RemoveAll(this);
		ActorInfo->AbilitySystemComponent->ConsumeClientReplicatedTargetData(Handle, ActivationInfo.GetActivationPredictionKey());
	}
	RequestedTarget.Reset();
	ScanTask = nullptr;
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

