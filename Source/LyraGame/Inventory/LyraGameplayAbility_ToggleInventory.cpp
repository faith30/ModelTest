#include "LyraGameplayAbility_ToggleInventory.h"
#include "CommonUIExtensions.h"
#include "CommonActivatableWidget.h"
#include "GameFramework/PlayerController.h"

ULyraGameplayAbility_ToggleInventory::ULyraGameplayAbility_ToggleInventory()
{
 NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalOnly;
 InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
 ActivationPolicy = ELyraAbilityActivationPolicy::OnInputTriggered;
}
void ULyraGameplayAbility_ToggleInventory::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* Event)
{
 APlayerController* PC = ActorInfo ? ActorInfo->PlayerController.Get() : nullptr;
 if (PC && PC->IsLocalController() && WidgetToSpawn)
  Screen = UCommonUIExtensions::PushContentToLayer_ForPlayer(PC->GetLocalPlayer(), FGameplayTag::RequestGameplayTag(TEXT("UI.Layer.GameMenu")), WidgetToSpawn);
 if (!Screen) { EndAbility(Handle, ActorInfo, ActivationInfo, false, true); return; }
 Screen->OnDeactivated().AddUObject(this, &ThisClass::ScreenClosed);
}
void ULyraGameplayAbility_ToggleInventory::ScreenClosed()
{
 if (IsActive()) EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, false, false);
}
void ULyraGameplayAbility_ToggleInventory::InputPressed(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo)
{
 if (Screen) Screen->DeactivateWidget();
}
void ULyraGameplayAbility_ToggleInventory::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
 if (Screen)
 {
  Screen->OnDeactivated().RemoveAll(this);
  UCommonUIExtensions::PopContentFromLayer(Screen);
  Screen = nullptr;
 }
 Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
