// Copyright Epic Games, Inc. All Rights Reserved.
#pragma once

#include "Blueprint/UserWidget.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "Inventory/LyraInventoryManagerComponent.h"
#include "LyraInventoryWidgets.generated.h"

class UPanelWidget;
class ULyraInventoryItemInstance;

/** Designer-backed tile; native code supplies definition name and configured
 * icon. */
UCLASS(Abstract, Blueprintable)
class ULyraInventoryTileWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void SetInventoryItem(ULyraInventoryItemInstance* InItem);

protected:
	UPROPERTY(BlueprintReadOnly, Transient, Category = "Inventory")
	TObjectPtr<ULyraInventoryItemInstance> Item;
};

/** Live local-player inventory view. Registration is paired with widget
 * lifetime. */
UCLASS(Abstract, Blueprintable)
class ULyraInventoryGridWidget : public UUserWidget
{
	GENERATED_BODY()
protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	void RefreshInventory();
	void OnInventoryChanged(FGameplayTag Channel,
							const FLyraInventoryChangeMessage& Message);
	UPROPERTY(EditDefaultsOnly, Category = "Inventory")
	TSubclassOf<ULyraInventoryTileWidget> TileWidgetClass;

private:
	UPanelWidget* FindItemsPanel() const;
	FGameplayMessageListenerHandle ListenerHandle;
};

/** Positive-delta, owner-filtered acquisition feed. */
UCLASS(Abstract, Blueprintable)
class ULyraItemAcquiredListWidget : public UUserWidget
{
	GENERATED_BODY()
protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	void OnInventoryChanged(FGameplayTag Channel,
							const FLyraInventoryChangeMessage& Message);
	UPROPERTY(EditDefaultsOnly, Category = "Inventory")
	TSubclassOf<ULyraInventoryTileWidget> ToastWidgetClass;
	UPROPERTY(EditDefaultsOnly, Category = "Inventory", meta = (ClampMin = "0.1"))
	float ToastLifetime = 3.5f;

private:
	UPanelWidget* FindToastPanel() const;
	FGameplayMessageListenerHandle ListenerHandle;
};
