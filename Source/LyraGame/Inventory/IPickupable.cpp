// Copyright Epic Games, Inc. All Rights Reserved.

#include "IPickupable.h"

#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "LyraInventoryItemDefinition.h"
#include "LyraInventoryManagerComponent.h"
#include "UObject/ScriptInterface.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(IPickupable)

class UActorComponent;

UPickupableStatics::UPickupableStatics()
	: Super(FObjectInitializer::Get())
{
}

TScriptInterface<IPickupable>
UPickupableStatics::GetFirstPickupableFromActor(AActor* Actor)
{
	TScriptInterface<IPickupable> Result;
	if (!IsValid(Actor))
	{
		return Result;
	}
	if (Actor->GetClass()->ImplementsInterface(UPickupable::StaticClass()))
	{
		Result.SetObject(Actor);
		Result.SetInterface(Cast<IPickupable>(Actor));
		return Result;
	}
	for (UActorComponent* Component : Actor->GetComponents())
	{
		if (IsValid(Component) && Component->GetClass()->ImplementsInterface(
									  UPickupable::StaticClass()))
		{
			Result.SetObject(Component);
			Result.SetInterface(Cast<IPickupable>(Component));
			return Result;
		}
	}
	return Result;
}

void UPickupableStatics::AddPickupToInventory(
	ULyraInventoryManagerComponent* InventoryComponent,
	TScriptInterface<IPickupable> Pickup)
{
	if (!IsValid(InventoryComponent) || !Pickup.GetInterface() ||
		!InventoryComponent->GetOwner() ||
		!InventoryComponent->GetOwner()->HasAuthority())
	{
		return;
	}
	const FInventoryPickup Inventory = Pickup->GetPickupInventory();
	for (const FPickupTemplate& Template : Inventory.Templates)
	{
		if (Template.ItemDef && Template.StackCount > 0 &&
			InventoryComponent->CanAddItemDefinition(Template.ItemDef,
													 Template.StackCount))
		{
			InventoryComponent->AddItemDefinition(Template.ItemDef,
												  Template.StackCount);
		}
	}
}
