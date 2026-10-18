#pragma once
#include "Blueprint/UserWidget.h"
#include "CommonActivatableWidget.h"
#include "UI/IndicatorSystem/IActorIndicatorWidget.h"
#include "LyraInventoryWidgets.generated.h"

class ULyraInventoryItemInstance;
class ULyraInventoryManagerComponent;

/** Item presentation reads the definition's fragments; no item-specific branches. */
UCLASS()
class ULyraInventoryTileWidget : public UUserWidget
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable) void PresentItem(ULyraInventoryItemInstance* Item, bool bAcquired = false);
};

/** Snapshot on construct, then reconcile by instance identity, including late replicated definitions. */
UCLASS()
class ULyraInventoryGridWidget : public UUserWidget
{
 GENERATED_BODY()
public:
 UPROPERTY(EditDefaultsOnly) TSubclassOf<ULyraInventoryTileWidget> TileClass;
 UPROPERTY(EditDefaultsOnly) float RefreshPeriod = 0.15f;
protected:
 virtual void NativeConstruct() override;
 virtual void NativeDestruct() override;
 void Refresh();
 FTimerHandle RefreshTimer;
 TArray<TWeakObjectPtr<ULyraInventoryItemInstance>> Displayed;
};

/** Persistent HUD presenter; it never enumerates another controller's inventory. */
UCLASS()
class ULyraItemAcquiredWidget : public UUserWidget
{
 GENERATED_BODY()
public:
 UPROPERTY(EditDefaultsOnly) TSubclassOf<ULyraInventoryTileWidget> RowClass;
 UPROPERTY(EditDefaultsOnly) float ToastLifetime = 4.0f;
protected:
 virtual void NativeConstruct() override;
 virtual void NativeDestruct() override;
 void Refresh();
 FTimerHandle RefreshTimer;
 TWeakObjectPtr<ULyraInventoryManagerComponent> ObservedInventory;
 TSet<TWeakObjectPtr<ULyraInventoryItemInstance>> Seen;
 TArray<TPair<TWeakObjectPtr<UUserWidget>, double>> Expirations;
};

UCLASS()
class ULyraInventoryScreenWidget : public UCommonActivatableWidget
{
 GENERATED_BODY()
public:
 ULyraInventoryScreenWidget(const FObjectInitializer& Initializer);
 virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;
protected:
 virtual UWidget* NativeGetDesiredFocusTarget() const override;
 virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
};

UCLASS()
class ULyraInteractionPromptWidget : public UUserWidget, public IIndicatorWidgetInterface
{
 GENERATED_BODY()
public:
 virtual void BindIndicator_Implementation(UIndicatorDescriptor* Indicator) override;
 virtual void UnbindIndicator_Implementation(const UIndicatorDescriptor* Indicator) override {}
};
