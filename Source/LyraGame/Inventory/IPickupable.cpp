// Copyright Epic Games, Inc. All Rights Reserved.

#include "IPickupable.h"

#include "GameFramework/Actor.h"
#include "LyraInventoryManagerComponent.h"
#include "UObject/ScriptInterface.h"
#include "Components/ActorComponent.h"
#include "LyraInventoryItemDefinition.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(IPickupable)

class UActorComponent;

UPickupableStatics::UPickupableStatics()
	: Super(FObjectInitializer::Get())
{
}

TScriptInterface<IPickupable> UPickupableStatics::GetFirstPickupableFromActor(AActor* Actor)
{
	if (!IsValid(Actor)) return {};
	if (Cast<IPickupable>(Actor)) return TScriptInterface<IPickupable>(Actor);
	TInlineComponentArray<UActorComponent*> Components(Actor);
	for (UActorComponent* Component : Components)
		if (IsValid(Component) && Component->IsRegistered() && Cast<IPickupable>(Component)) return TScriptInterface<IPickupable>(Component);
	return TScriptInterface<IPickupable>();
}

void UPickupableStatics::AddPickupToInventory(ULyraInventoryManagerComponent* InventoryComponent, TScriptInterface<IPickupable> Pickup)
{
	TryAddPickupToInventory(InventoryComponent, Pickup);
}

bool UPickupableStatics::TryAddPickupToInventory(ULyraInventoryManagerComponent* Inventory, TScriptInterface<IPickupable> Pickup)
{
	if (!IsValid(Inventory) || !Inventory->GetOwner()->HasAuthority() || !IsValid(Pickup.GetObject()) || !Pickup.GetInterface()) return false;
	AActor* Actor = Cast<AActor>(Pickup.GetObject());
	if (UActorComponent* Component = Cast<UActorComponent>(Pickup.GetObject())) Actor = Component->GetOwner();
	static const FName Claimed(TEXT("Interaction.Claimed"));
	if (!IsValid(Actor) || !Actor->HasAuthority() || Actor->IsActorBeingDestroyed() || Actor->Tags.Contains(Claimed)) return false;
	const FInventoryPickup Contents = Pickup->GetPickupInventory();
	if (Contents.Templates.IsEmpty() || !Contents.Instances.IsEmpty()) return false;
	for (const FPickupTemplate& Template : Contents.Templates)
		if (!Template.ItemDef || Template.StackCount != 1 || !Inventory->CanAddItemDefinition(Template.ItemDef, 1)) return false;
	// Game-thread serialized claim prevents competing clients and reentrant callbacks.
	Actor->Tags.Add(Claimed);
	TArray<ULyraInventoryItemInstance*> Added;
	for (const FPickupTemplate& Template : Contents.Templates)
	{
		ULyraInventoryItemInstance* Item = Inventory->AddItemDefinition(Template.ItemDef, 1);
		if (!Item)
		{
			for (auto* Previous : Added) Inventory->RemoveItemInstance(Previous);
			Actor->Tags.Remove(Claimed);
			UE_LOG(LogTemp, Warning, TEXT("Pickup rolled back: %s"), *GetNameSafe(Actor));
			return false;
		}
		Added.Add(Item);
	}
	UE_LOG(LogTemp, Log, TEXT("Pickup committed target=%s owner=%s items=%d"), *GetNameSafe(Actor), *GetNameSafe(Inventory->GetOwner()), Added.Num());
	Actor->Destroy();
	return true;
}
