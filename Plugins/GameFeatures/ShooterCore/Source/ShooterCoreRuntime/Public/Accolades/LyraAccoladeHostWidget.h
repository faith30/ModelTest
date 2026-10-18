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
	int64 Sequence = 0;
	double RequestedAt = 0;
	bool bRowReady = false;
	bool bInvalid = false;
	FGameplayTag AwardTag;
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
	friend class FAccoladeQueueTest;
	friend class FAccoladePresentationTest;
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FGameplayTag LocationName;

	//~UUserWidget interface
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	//~End of UUserWidget interface

	UFUNCTION(BlueprintImplementableEvent)
	void DestroyAccoladeWidget(UUserWidget* Widget);

	UFUNCTION(BlueprintImplementableEvent)
	UUserWidget* CreateAccoladeWidget(const FPendingAccoladeEntry& Entry);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Accolades")
	FName RegistryType = TEXT("Accolades");
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Accolades")
	TSubclassOf<UUserWidget> ToastClass;
	UFUNCTION(BlueprintCallable, Category="Accolades")
	UUserWidget* PresentToast(const FPendingAccoladeEntry& Entry);
	UFUNCTION(BlueprintCallable, Category="Accolades")
	UUserWidget* AttachToast(UUserWidget* Widget, const FPendingAccoladeEntry& Entry);
	UFUNCTION(BlueprintCallable, Category="Accolades")
	void RemoveToast(UUserWidget* Widget);
private:
	void OnAward(FGameplayTag Channel, const struct FLyraAccoladeNotification& Notification);
	void RowReady(int64 Sequence, uint32 Generation, const FLyraAccoladeDefinitionRow* Row);
	void Pump();
	void EndCurrent();
	void ResetPresentation();
	void WarnOnce(FGameplayTag Tag, const TCHAR* Reason);
	UPROPERTY(Transient) TArray<FPendingAccoladeEntry> Pending;
	UPROPERTY(Transient) FPendingAccoladeEntry Current;
	FGameplayMessageListenerHandle Listener;
	FTimerHandle PumpTimer;
	TSharedPtr<struct FStreamableHandle> AssetLoad;
	TWeakObjectPtr<class APawn> LastPawn;
	TSet<FGameplayTag> WarnedTags;
	uint32 Generation = 0;
	int64 NextSequence = 0;
	int64 LoadingSequence = 0;
	double LoadStarted = 0;
	double CurrentUntil = 0;
	bool bConstructed = false;
};
