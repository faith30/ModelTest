// Copyright Epic Games, Inc. All Rights Reserved.

#include "Interaction/Abilities/LyraGameplayAbility_Collect.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/IPickupable.h"
#include "Inventory/LyraInventoryItemDefinition.h"
#include "Inventory/LyraInventoryManagerComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraGameplayAbility_Collect)

DEFINE_LOG_CATEGORY_STATIC(LogLyraCollect, Log, All);

ULyraGameplayAbility_Collect::ULyraGameplayAbility_Collect(
	const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
}

void ULyraGameplayAbility_Collect::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	AActor* Avatar = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
	AActor* Target =
		TriggerEventData
			? const_cast<AActor*>(Cast<AActor>(TriggerEventData->Target.Get()))
			: nullptr;

	if (!Avatar || !Avatar->HasAuthority())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, false, false);
		return;
	}
	if (!IsValid(Target) || Target->IsActorBeingDestroyed() ||
		FVector::DistSquared(Avatar->GetActorLocation(),
							 Target->GetActorLocation()) >
			FMath::Square(MaximumPickupDistance))
	{
		UE_LOG(LogLyraCollect, Warning,
			   TEXT("Pickup rejected: invalid or out-of-range target for %s"),
			   *GetNameSafe(Avatar));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	FCollisionQueryParams VisibilityParams(
		SCENE_QUERY_STAT(ServerPickupVisibility), false, Avatar);
	FHitResult VisibilityHit;
	if (GetWorld()->LineTraceSingleByChannel(
			VisibilityHit, Avatar->GetActorLocation(), Target->GetActorLocation(),
			ECC_Visibility, VisibilityParams) &&
		VisibilityHit.GetActor() != Target)
	{
		UE_LOG(LogLyraCollect, Warning,
			   TEXT("Pickup rejected: %s is occluded for %s"), *GetNameSafe(Target),
			   *GetNameSafe(Avatar));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	APlayerController* PC = ActorInfo->PlayerController.Get();
	ULyraInventoryManagerComponent* Inventory =
		PC ? PC->GetComponentByClass<ULyraInventoryManagerComponent>() : nullptr;
	TScriptInterface<IPickupable> Pickup =
		UPickupableStatics::GetFirstPickupableFromActor(Target);
	if (!Inventory || !Pickup.GetInterface())
	{
		UE_LOG(LogLyraCollect, Warning,
			   TEXT("Pickup rejected: missing inventory or pickup interface on %s"),
			   *GetNameSafe(Target));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	const FInventoryPickup Contents = Pickup->GetPickupInventory();
	bool bCanCollect = !Contents.Templates.IsEmpty();
	for (const FPickupTemplate& Template : Contents.Templates)
	{
		bCanCollect &=
			Template.ItemDef != nullptr && Template.StackCount > 0 &&
			Inventory->CanAddItemDefinition(Template.ItemDef, Template.StackCount);
	}
	if (!bCanCollect)
	{
		UE_LOG(LogLyraCollect, Warning,
			   TEXT("Pickup rejected: empty or invalid template on %s"),
			   *GetNameSafe(Target));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UPickupableStatics::AddPickupToInventory(Inventory, Pickup);
	UE_LOG(LogLyraCollect, Log,
		   TEXT("Pickup succeeded: %s collected %s (%d template(s))"),
		   *GetNameSafe(PC), *GetNameSafe(Target), Contents.Templates.Num());
	Target->Destroy();
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
