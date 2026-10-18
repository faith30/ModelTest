#include "LyraInteractionValidationLibrary.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "InputKeyEventArgs.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Inventory/LyraInventoryManagerComponent.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "Inventory/LyraInventoryItemDefinition.h"
#include "Inventory/LyraInventoryWidgets.h"
#include "UI/IndicatorSystem/LyraIndicatorManagerComponent.h"
#include "Interaction/InteractionStatics.h"
#include "Serialization/JsonWriter.h"
#include "Serialization/JsonSerializer.h"
#include "UObject/UObjectIterator.h"

TArray<UWorld*> ULyraInteractionValidationLibrary::PlayWorlds()
{
 TArray<UWorld*> Result;
#if !UE_BUILD_SHIPPING
 for (const auto& Context : GEngine->GetWorldContexts())
  if (Context.World() && (Context.WorldType==EWorldType::PIE || Context.WorldType==EWorldType::Game)) Result.Add(Context.World());
#endif
 return Result;
}
void ULyraInteractionValidationLibrary::PlacePlayers(AActor* Target,float Distance)
{
#if !UE_BUILD_SHIPPING
 if (!IsValid(Target) || !Target->HasAuthority()) return;
 int32 Index=0;
 for (auto It=Target->GetWorld()->GetPlayerControllerIterator();It;++It)
 {
  auto* PC=It->Get();APawn* Pawn=PC->GetPawn();if (!Pawn) continue;
  const FVector Location=Target->GetActorLocation()+FVector(-Distance,Index++*120-60,60);
  Pawn->TeleportTo(Location,FRotator::ZeroRotator,false,true);
  FVector Eye;FRotator Old;Pawn->GetActorEyesViewPoint(Eye,Old);
  const FRotator Aim=(Target->GetActorLocation()-Eye).Rotation();
  PC->SetControlRotation(Aim);PC->ClientSetRotation(Aim,true);
 }
#endif
}
void ULyraInteractionValidationLibrary::SendKey(APlayerController* PC,FName Key,bool bPressed)
{
#if !UE_BUILD_SHIPPING
 if (IsValid(PC) && PC->IsLocalController())
  PC->InputKey(FInputKeyEventArgs(nullptr,IPlatformInputDeviceMapper::Get().GetPrimaryInputDeviceForUser(PC->GetPlatformUserId()),FKey(Key),bPressed?IE_Pressed:IE_Released,bPressed?1.f:0.f,false,FPlatformTime::Cycles64()));
#endif
}
void ULyraInteractionValidationLibrary::AimPlayers(AActor* Target)
{
#if !UE_BUILD_SHIPPING
 if (!IsValid(Target) || !Target->HasAuthority()) return;
 // Aim through each real local camera; the regular movement RPC carries that view
 // to the authority. Iterating this from the driver accommodates shoulder offsets.
 for (UWorld* World : PlayWorlds())
  for (auto It=World->GetPlayerControllerIterator();It;++It)
  {
   auto* PC=It->Get();if (!PC->IsLocalController()) continue;
   FVector Eye;FRotator Old;PC->GetPlayerViewPoint(Eye,Old);
   PC->SetControlRotation((Target->GetActorLocation()-Eye).Rotation());
  }
#endif
}
FString ULyraInteractionValidationLibrary::Snapshot()
{
 TArray<TSharedPtr<FJsonValue>> Worlds;
 for (auto* World:PlayWorlds())
 {
  auto W=MakeShared<FJsonObject>();W->SetStringField(TEXT("world"),World->GetName());W->SetNumberField(TEXT("netMode"),World->GetNetMode());
  TArray<TSharedPtr<FJsonValue>> Players;
  for (auto It=World->GetPlayerControllerIterator();It;++It)
  {
   auto* PC=It->Get();auto P=MakeShared<FJsonObject>();P->SetStringField(TEXT("controller"),PC->GetName());P->SetBoolField(TEXT("local"),PC->IsLocalController());P->SetStringField(TEXT("pawn"),GetNameSafe(PC->GetPawn()));
   if (PC->GetPawn()) P->SetStringField(TEXT("position"),PC->GetPawn()->GetActorLocation().ToString());
   if (auto* Inventory=PC->FindComponentByClass<ULyraInventoryManagerComponent>())
   {
    TArray<TSharedPtr<FJsonValue>> Items;
    for (auto* Item:Inventory->GetAllItems()) Items.Add(MakeShared<FJsonValueString>(GetNameSafe(Item->GetItemDef())));
    P->SetArrayField(TEXT("items"),Items);
   }
   if (auto* ASC=UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(PC->GetPawn()))
   {
    TArray<TSharedPtr<FJsonValue>> Specs;
    for (const auto& Spec:ASC->GetActivatableAbilities())
     Specs.Add(MakeShared<FJsonValueString>(FString::Printf(TEXT("%s:active=%d"),*GetNameSafe(Spec.Ability),Spec.IsActive())));
    P->SetArrayField(TEXT("abilities"),Specs);
   }
   if (auto* Manager=ULyraIndicatorManagerComponent::GetComponent(PC)) P->SetNumberField(TEXT("indicators"),Manager->GetIndicators().Num());
   if (PC->GetPawn()) P->SetStringField(TEXT("trace"),GetNameSafe(UInteractionStatics::TraceInteraction(PC->GetPawn(),PC,500).GetActor()));
   Players.Add(MakeShared<FJsonValueObject>(P));
  }
  W->SetArrayField(TEXT("players"),Players);
  TArray<TSharedPtr<FJsonValue>> Widgets;
  for (TObjectIterator<UUserWidget> It;It;++It)
   if (It->GetWorld()==World && (It->IsA<ULyraInventoryScreenWidget>() || It->IsA<ULyraInventoryGridWidget>() || It->IsA<ULyraItemAcquiredWidget>()))
    Widgets.Add(MakeShared<FJsonValueString>(FString::Printf(TEXT("%s owner=%s visible=%d"),*It->GetName(),*GetNameSafe(It->GetOwningPlayer()),It->IsVisible())));
  W->SetArrayField(TEXT("widgets"),Widgets);
  Worlds.Add(MakeShared<FJsonValueObject>(W));
 }
 FString Result;FJsonSerializer::Serialize(Worlds,TJsonWriterFactory<>::Create(&Result));return Result;
}


