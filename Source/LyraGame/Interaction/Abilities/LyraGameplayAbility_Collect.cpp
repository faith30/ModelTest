#include "LyraGameplayAbility_Collect.h"
#include "Inventory/IPickupable.h"
#include "Inventory/LyraInventoryManagerComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

ULyraGameplayAbility_Collect::ULyraGameplayAbility_Collect()
{
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
	NetSecurityPolicy = EGameplayAbilityNetSecurityPolicy::ServerOnly;
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
}

void ULyraGameplayAbility_Collect::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* Event)
{
	bool bSuccess = false;
	if (ActorInfo && ActorInfo->IsNetAuthority() && Event)
	{
		const APawn* Instigator = Cast<APawn>(Event->Instigator.Get());
		AController* Controller = Instigator ? Instigator->GetController() : nullptr;
		ULyraInventoryManagerComponent* Inventory = Controller ? Controller->FindComponentByClass<ULyraInventoryManagerComponent>() : nullptr;
		AActor* Target = const_cast<AActor*>(Event->Target.Get());
		if (IsValid(Target) && Inventory)
			bSuccess = UPickupableStatics::TryAddPickupToInventory(Inventory, UPickupableStatics::GetFirstPickupableFromActor(Target));
	}
	if (!bSuccess) UE_LOG(LogTemp, Warning, TEXT("Collect rejected: missing owner, target or invalid pickup configuration"));
	EndAbility(Handle, ActorInfo, ActivationInfo, true, !bSuccess);
}
