// Copyright Epic Games, Inc. All Rights Reserved.

#include "UI/Inventory/LyraInventoryWidgets.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/InventoryFragment_QuickBarIcon.h"
#include "Inventory/LyraInventoryItemDefinition.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "NativeGameplayTags.h"
#include "TimerManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraInventoryWidgets)

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Lyra_Inventory_UI_StackChanged,
							  "Lyra.Inventory.Message.StackChanged");

namespace
{
UPanelWidget* FindPanel(const UWidgetTree* Tree, const TCHAR* PreferredName)
{
	if (!Tree)
	{
		return nullptr;
	}
	TArray<UWidget*> Widgets;
	Tree->GetAllWidgets(Widgets);
	UPanelWidget* Fallback = nullptr;
	for (UWidget* Widget : Widgets)
	{
		if (UPanelWidget* Panel = Cast<UPanelWidget>(Widget))
		{
			Fallback = Fallback ? Fallback : Panel;
			if (Panel->GetName().Contains(PreferredName, ESearchCase::IgnoreCase) ||
				Panel->GetName().Contains(TEXT("Items"), ESearchCase::IgnoreCase))
			{
				return Panel;
			}
		}
	}
	return Fallback;
}
} // namespace

void ULyraInventoryTileWidget::SetInventoryItem(
	ULyraInventoryItemInstance* InItem)
{
	Item = InItem;
	if (!Item || !WidgetTree)
	{
		return;
	}
	const ULyraInventoryItemDefinition* Definition =
		GetDefault<ULyraInventoryItemDefinition>(Item->GetItemDef());
	const UInventoryFragment_QuickBarIcon* Icon =
		Item->FindFragmentByClass<UInventoryFragment_QuickBarIcon>();
	TArray<UWidget*> Widgets;
	WidgetTree->GetAllWidgets(Widgets);
	for (UWidget* Widget : Widgets)
	{
		if (UTextBlock* Text = Cast<UTextBlock>(Widget))
		{
			Text->SetText(Definition ? Definition->DisplayName : FText::GetEmpty());
			break;
		}
	}
	if (Icon)
	{
		for (UWidget* Widget : Widgets)
		{
			if (UImage* Image = Cast<UImage>(Widget))
			{
				Image->SetBrush(Icon->Brush);
				break;
			}
		}
	}
}

UPanelWidget* ULyraInventoryGridWidget::FindItemsPanel() const
{
	return FindPanel(WidgetTree, TEXT("Grid"));
}

void ULyraInventoryGridWidget::NativeConstruct()
{
	Super::NativeConstruct();
	ListenerHandle.Unregister();
	ListenerHandle = UGameplayMessageSubsystem::Get(this).RegisterListener(
		TAG_Lyra_Inventory_UI_StackChanged, this, &ThisClass::OnInventoryChanged);
	RefreshInventory();
}

void ULyraInventoryGridWidget::NativeDestruct()
{
	ListenerHandle.Unregister();
	Super::NativeDestruct();
}

void ULyraInventoryGridWidget::OnInventoryChanged(
	FGameplayTag, const FLyraInventoryChangeMessage& Message)
{
	APlayerController* PC = GetOwningPlayer();
	if (PC && Message.InventoryOwner ==
				  PC->GetComponentByClass<ULyraInventoryManagerComponent>())
	{
		RefreshInventory();
	}
}

void ULyraInventoryGridWidget::RefreshInventory()
{
	APlayerController* PC = GetOwningPlayer();
	ULyraInventoryManagerComponent* Inventory =
		PC ? PC->GetComponentByClass<ULyraInventoryManagerComponent>() : nullptr;
	UPanelWidget* Panel = FindItemsPanel();
	if (!Inventory || !Panel || !TileWidgetClass)
	{
		return;
	}
	Panel->ClearChildren();
	int32 Index = 0;
	for (ULyraInventoryItemInstance* ItemInstance : Inventory->GetAllItems())
	{
		ULyraInventoryTileWidget* Tile =
			CreateWidget<ULyraInventoryTileWidget>(PC, TileWidgetClass);
		Tile->SetInventoryItem(ItemInstance);
		if (UUniformGridPanel* Grid = Cast<UUniformGridPanel>(Panel))
		{
			Grid->AddChildToUniformGrid(Tile, Index / 5, Index % 5);
		}
		else
		{
			Panel->AddChild(Tile);
		}
		++Index;
	}
}

UPanelWidget* ULyraItemAcquiredListWidget::FindToastPanel() const
{
	return FindPanel(WidgetTree, TEXT("Toast"));
}

void ULyraItemAcquiredListWidget::NativeConstruct()
{
	Super::NativeConstruct();
	ListenerHandle.Unregister();
	ListenerHandle = UGameplayMessageSubsystem::Get(this).RegisterListener(
		TAG_Lyra_Inventory_UI_StackChanged, this, &ThisClass::OnInventoryChanged);
}

void ULyraItemAcquiredListWidget::NativeDestruct()
{
	ListenerHandle.Unregister();
	Super::NativeDestruct();
}

void ULyraItemAcquiredListWidget::OnInventoryChanged(
	FGameplayTag, const FLyraInventoryChangeMessage& Message)
{
	APlayerController* PC = GetOwningPlayer();
	UPanelWidget* Panel = FindToastPanel();
	if (!PC || Message.Delta <= 0 ||
		Message.InventoryOwner !=
			PC->GetComponentByClass<ULyraInventoryManagerComponent>() ||
		!Panel || !ToastWidgetClass)
	{
		return;
	}
	ULyraInventoryTileWidget* Toast =
		CreateWidget<ULyraInventoryTileWidget>(PC, ToastWidgetClass);
	Toast->SetInventoryItem(Message.Instance);
	Panel->AddChild(Toast);
	FTimerHandle Handle;
	TWeakObjectPtr<UUserWidget> WeakToast(Toast);
	GetWorld()->GetTimerManager().SetTimer(
		Handle,
		[WeakToast]() {
			if (UUserWidget* Widget = WeakToast.Get())
			{
				Widget->RemoveFromParent();
			}
		},
		ToastLifetime, false);
}
