#include "LyraInventoryWidgets.h"
#include "Inventory/LyraInventoryManagerComponent.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "Inventory/LyraInventoryItemDefinition.h"
#include "Inventory/InventoryFragment_QuickBarIcon.h"
#include "Inventory/InventoryFragment_PickupIcon.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "Input/UIActionBinding.h"
#include "Interaction/IInteractableTarget.h"
#include "Interaction/InteractionQuery.h"
#include "UI/IndicatorSystem/IndicatorDescriptor.h"

namespace
{
 ULyraInventoryManagerComponent* LocalInventory(const UUserWidget* Widget)
 {
  APlayerController* PC = Widget->GetOwningPlayer();
  return PC && PC->IsLocalController() ? PC->FindComponentByClass<ULyraInventoryManagerComponent>() : nullptr;
 }
}

void ULyraInventoryTileWidget::PresentItem(ULyraInventoryItemInstance* Item, bool bAcquired)
{
 if (!IsValid(Item) || !Item->GetItemDef()) return;
 const auto* Definition = GetDefault<ULyraInventoryItemDefinition>(Item->GetItemDef());
 FText Name = Definition->DisplayName;
 if (const auto* Fragment = Item->FindFragmentByClass<UInventoryFragment_PickupIcon>())
  if (!Fragment->DisplayName.IsEmpty()) Name = Fragment->DisplayName;
 if (auto* Label = Cast<UTextBlock>(GetWidgetFromName(TEXT("ItemName"))))
  Label->SetText(FText::Format(bAcquired ? NSLOCTEXT("Explorer", "Acquired", "+1  {0}") : NSLOCTEXT("Explorer", "Item", "{0}  x1"), Name));
 if (auto* Icon = Cast<UImage>(GetWidgetFromName(TEXT("ItemIcon"))))
  if (const auto* Fragment = Item->FindFragmentByClass<UInventoryFragment_QuickBarIcon>()) Icon->SetBrush(Fragment->Brush);
 SetToolTipText(Name);
}

void ULyraInventoryGridWidget::NativeConstruct()
{
 Super::NativeConstruct();
 Displayed.Reset();
 Refresh();
 GetWorld()->GetTimerManager().SetTimer(RefreshTimer, this, &ThisClass::Refresh, FMath::Max(0.05f, RefreshPeriod), true);
}
void ULyraInventoryGridWidget::NativeDestruct()
{
 if (GetWorld()) GetWorld()->GetTimerManager().ClearTimer(RefreshTimer);
 Displayed.Reset();
 Super::NativeDestruct();
}
void ULyraInventoryGridWidget::Refresh()
{
 auto* Panel = Cast<UPanelWidget>(GetWidgetFromName(TEXT("InventoryEntries")));
 auto* Inventory = LocalInventory(this);
 if (!Panel || !TileClass) return;
 TArray<TWeakObjectPtr<ULyraInventoryItemInstance>> Items;
 if (Inventory) for (auto* Item : Inventory->GetAllItems()) if (IsValid(Item) && Item->GetItemDef()) Items.Add(Item);
 if (Items == Displayed && Panel->GetChildrenCount() == Items.Num()) return;
 Displayed = Items;
 Panel->ClearChildren();
 for (const auto& Item : Items)
 {
  auto* Tile = CreateWidget<ULyraInventoryTileWidget>(GetOwningPlayer(), TileClass);
  Panel->AddChild(Tile);
  Tile->PresentItem(Item.Get());
 }
 UE_LOG(LogTemp, Log, TEXT("Inventory UI snapshot owner=%s entries=%d"), *GetNameSafe(GetOwningPlayer()), Items.Num());
}

void ULyraItemAcquiredWidget::NativeConstruct()
{
 Super::NativeConstruct();
 Refresh();
 GetWorld()->GetTimerManager().SetTimer(RefreshTimer, this, &ThisClass::Refresh, 0.15f, true);
}
void ULyraItemAcquiredWidget::NativeDestruct()
{
 if (GetWorld()) GetWorld()->GetTimerManager().ClearTimer(RefreshTimer);
 Expirations.Reset();
 Super::NativeDestruct();
}
void ULyraItemAcquiredWidget::Refresh()
{
 auto* Inventory = LocalInventory(this);
 auto* Panel = Cast<UPanelWidget>(GetWidgetFromName(TEXT("AcquiredEntries")));
 if (!Inventory || !Panel || !RowClass) return;
 const auto Items = Inventory->GetAllItems();
 if (ObservedInventory != Inventory)
 {
  ObservedInventory = Inventory;
  Seen.Reset();
  for (auto* Item : Items) Seen.Add(Item);
  Panel->ClearChildren();
  Expirations.Reset();
  return;
 }
 for (auto* Item : Items)
 {
  if (!IsValid(Item) || !Item->GetItemDef() || Seen.Contains(Item)) continue;
  Seen.Add(Item);
  auto* Row = CreateWidget<ULyraInventoryTileWidget>(GetOwningPlayer(), RowClass);
  Panel->AddChild(Row);
  Row->PresentItem(Item, true);
  Expirations.Emplace(Row, GetWorld()->GetTimeSeconds() + ToastLifetime);
  UE_LOG(LogTemp, Log, TEXT("Inventory toast owner=%s item=%s"), *GetNameSafe(GetOwningPlayer()), *GetNameSafe(Item->GetItemDef()));
 }
 for (int32 Index = Expirations.Num() - 1; Index >= 0; --Index)
 {
  if (Expirations[Index].Value <= GetWorld()->GetTimeSeconds())
  {
   if (auto* Row = Expirations[Index].Key.Get()) Row->RemoveFromParent();
   Expirations.RemoveAt(Index);
  }
 }
}

ULyraInventoryScreenWidget::ULyraInventoryScreenWidget(const FObjectInitializer& Initializer) : Super(Initializer)
{
 SetIsFocusable(true);
 bIsBackHandler = true;
}
TOptional<FUIInputConfig> ULyraInventoryScreenWidget::GetDesiredInputConfig() const
{
 return FUIInputConfig(ECommonInputMode::All, EMouseCaptureMode::CapturePermanently);
}
UWidget* ULyraInventoryScreenWidget::NativeGetDesiredFocusTarget() const
{
 return const_cast<ULyraInventoryScreenWidget*>(this);
}
FReply ULyraInventoryScreenWidget::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
 if (Event.GetKey() == EKeys::Tab || Event.GetKey() == EKeys::Escape)
 {
  DeactivateWidget();
  return FReply::Handled();
 }
 return Super::NativeOnKeyDown(Geometry, Event);
}

void ULyraInteractionPromptWidget::BindIndicator_Implementation(UIndicatorDescriptor* Indicator)
{
 if (!Indicator) return;
 UObject* Object = Indicator->GetDataObject();
 auto* Target = IsValid(Object) ? Cast<IInteractableTarget>(Object) : nullptr;
 if (!Target) return;
 FInteractionQuery Query;
 Query.RequestingAvatar = GetOwningPlayerPawn();
 Query.RequestingController = GetOwningPlayer();
 TArray<FInteractionOption> Options;
 FInteractionOptionBuilder Builder(TScriptInterface<IInteractableTarget>(Object), Options);
 Target->GatherInteractionOptions(Query, Builder);
 if (auto* Label = Cast<UTextBlock>(GetWidgetFromName(TEXT("PromptText"))))
  Label->SetText(FText::Format(NSLOCTEXT("Explorer", "Prompt", "[F]  {0}"), Options.IsEmpty() ? FText::GetEmpty() : Options[0].Text));
}
