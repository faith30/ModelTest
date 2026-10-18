// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Accolades/LyraAccoladeDefinition.h"
#include "AsyncMixin.h"
#include "CommonUserWidget.h"
#include "GameFramework/GameplayMessageSubsystem.h"

#include "LyraAccoladeHostWidget.generated.h"

class UObject;
class USoundBase;
class UUserWidget;
class UPanelWidget;
struct FLyraNotificationMessage;

USTRUCT(BlueprintType)
struct FPendingAccoladeEntry
{
	GENERATED_BODY();

	UPROPERTY(BlueprintReadOnly)
	FLyraAccoladeDefinitionRow Row;

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<USoundBase> Sound = nullptr;

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UObject> Icon = nullptr;

	UPROPERTY()
	TObjectPtr<UUserWidget> AllocatedWidget = nullptr;
};

/**
 *
 */
UCLASS(BlueprintType)
class ULyraAccoladeHostWidget : public UCommonUserWidget, public FAsyncMixin
{
	GENERATED_BODY()

public:
	// The location tag (used to filter incoming messages to only display the appropriate accolades in a given location)
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FGameplayTag LocationName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Accolades")
	TSubclassOf<UUserWidget> AccoladeWidgetClass;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UPanelWidget> AccoladeContainer;

	//~UUserWidget interface
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	//~End of UUserWidget interface

	UFUNCTION(BlueprintImplementableEvent)
	void DestroyAccoladeWidget(UUserWidget* Widget);

	UFUNCTION(BlueprintImplementableEvent)
	UUserWidget* CreateAccoladeWidget(const FPendingAccoladeEntry& Entry);

	/** Small native primitives intentionally called by the inspectable Widget Blueprint graphs. */
	UFUNCTION(BlueprintCallable, Category="Accolades")
	UUserWidget* CreateConfiguredAccoladeWidget(const FPendingAccoladeEntry& Entry);

	UFUNCTION(BlueprintCallable, Category="Accolades")
	void RemoveConfiguredAccoladeWidget(UUserWidget* Widget);

private:
	struct FAccoladeRequest
	{
		uint64 Sequence = 0;
		FGameplayTag AccoladeTag;
		FLyraAccoladeDefinitionRow Row;
		bool bResolved = false;
		bool bFailed = false;
	};

	void OnNotificationMessage(FGameplayTag Channel, const FLyraNotificationMessage& Message);
	void OnDefinitionAcquired(TSharedPtr<FAccoladeRequest> Request, const struct FDataRegistryAcquireResult& Result);
	void ApplyCancellation(const FLyraAccoladeDefinitionRow& NewRow);
	void TryProcessQueue();
	void BeginLoadingEntry(const FLyraAccoladeDefinitionRow& Row);
	void FinishLoadingEntry();
	void HandleDisplayExpired();
	void DestroyCurrentWidget();
	void LogBadDefinitionOnce(FGameplayTag AccoladeTag, const TCHAR* Reason);

	FGameplayMessageListenerHandle NotificationListener;
	TArray<TSharedPtr<FAccoladeRequest>> OrderedRequests;
	uint64 NextSequence = 1;
	bool bLoadingEntry = false;
	bool bHasActiveEntry = false;
	FPendingAccoladeEntry LoadingEntry;
	FPendingAccoladeEntry ActiveEntry;
	FTimerHandle DisplayTimer;
	TSet<FGameplayTag> DiagnosedDefinitions;
};
