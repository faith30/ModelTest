#include "LyraInteractableComponent.h"
#include "AbilitySystemComponent.h"
#include "GameFramework/Actor.h"

void ULyraInteractableComponent::GatherInteractionOptions(const FInteractionQuery& Query, FInteractionOptionBuilder& Builder)
{
 if (!IsRegistered() || !bInteractionEnabled || !IsValid(GetOwner()) || GetOwner()->IsActorBeingDestroyed() || GetOwner()->Tags.Contains(TEXT("Interaction.Claimed"))) return;
 FInteractionOption Resolved = Option;
 if (TargetAbilityClass)
 {
  auto* ASC = GetOwner()->FindComponentByClass<UAbilitySystemComponent>();
  if (!ASC) return;
  const auto* Spec = ASC->FindAbilitySpecFromClass(TargetAbilityClass);
  if (!Spec) return;
  Resolved.InteractionAbilityToGrant = nullptr;
  Resolved.TargetAbilitySystem = ASC;
  Resolved.TargetInteractionAbilityHandle = Spec->Handle;
 }
 Builder.AddInteractionOption(Resolved);
}
void ULyraInteractableComponent::CustomizeInteractionEventData(const FGameplayTag& Tag, FGameplayEventData& Data)
{
 Data.EventMagnitude = EventMagnitude;
 Data.OptionalObject = this;
}
