#pragma once
#include "Components/ActorComponent.h"
#include "Interaction/IInteractableTarget.h"
#include "Inventory/IPickupable.h"
#include "LyraInteractableComponent.generated.h"

/** Optional reusable component target. TargetAbilityClass selects an already granted owner ability. */
UCLASS(Blueprintable, meta=(BlueprintSpawnableComponent))
class ULyraInteractableComponent : public UActorComponent, public IInteractableTarget, public IPickupable
{
 GENERATED_BODY()
public:
 UPROPERTY(EditAnywhere) FInteractionOption Option;
 UPROPERTY(EditAnywhere) FInventoryPickup Inventory;
 UPROPERTY(EditAnywhere) bool bInteractionEnabled = true;
 UPROPERTY(EditAnywhere) TSubclassOf<UGameplayAbility> TargetAbilityClass;
 UPROPERTY(EditAnywhere) float EventMagnitude = 1.0f;
 virtual void GatherInteractionOptions(const FInteractionQuery& Query, FInteractionOptionBuilder& Builder) override;
 virtual FInventoryPickup GetPickupInventory() const override { return Inventory; }
 virtual void CustomizeInteractionEventData(const FGameplayTag& Tag, FGameplayEventData& Data) override;
};
