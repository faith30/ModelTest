// Copyright Epic Games, Inc. All Rights Reserved.

#include "Accolades/LyraAccoladeHostWidget.h"

#include "Accolades/LyraAccoladeToastWidget.h"
#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "DataRegistrySubsystem.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "Messages/LyraNotificationMessage.h"
#include "TimerManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraAccoladeHostWidget)

DEFINE_LOG_CATEGORY_STATIC(LogLyraAccolades, Log, All);

namespace
{
const FDataRegistryType AccoladeRegistryType(TEXT("Accolades"));
}

void ULyraAccoladeHostWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (NotificationListener.IsValid())
	{
		UGameplayMessageSubsystem::Get(this).UnregisterListener(NotificationListener);
	}
	NotificationListener = UGameplayMessageSubsystem::Get(this).RegisterListener(
		TAG_Lyra_AddNotification_Message, this, &ThisClass::OnNotificationMessage);
}

void ULyraAccoladeHostWidget::NativeDestruct()
{
	if (NotificationListener.IsValid())
	{
		UGameplayMessageSubsystem::Get(this).UnregisterListener(NotificationListener);
		NotificationListener = FGameplayMessageListenerHandle();
	}
	GetWorld()->GetTimerManager().ClearTimer(DisplayTimer);
	CancelAsyncLoading();
	OrderedRequests.Empty();
	bLoadingEntry = false;
	if (ActiveEntry.AllocatedWidget)
	{
		ActiveEntry.AllocatedWidget->RemoveFromParent();
	}
	ActiveEntry = FPendingAccoladeEntry();
	LoadingEntry = FPendingAccoladeEntry();
	bHasActiveEntry = false;
	Super::NativeDestruct();
}

UUserWidget* ULyraAccoladeHostWidget::CreateConfiguredAccoladeWidget(const FPendingAccoladeEntry& Entry)
{
	if (!AccoladeWidgetClass || !GetOwningPlayer())
	{
		return nullptr;
	}
	UUserWidget* Widget = CreateWidget<UUserWidget>(GetOwningPlayer(), AccoladeWidgetClass);
	if (Widget && AccoladeContainer)
	{
		AccoladeContainer->AddChild(Widget);
	}
	return Widget;
}

void ULyraAccoladeHostWidget::RemoveConfiguredAccoladeWidget(UUserWidget* Widget)
{
	if (Widget)
	{
		Widget->RemoveFromParent();
	}
}

void ULyraAccoladeHostWidget::OnNotificationMessage(FGameplayTag Channel, const FLyraNotificationMessage& Message)
{
	APlayerState* LocalPlayerState = GetOwningPlayerState();
	if (!LocalPlayerState || Message.TargetPlayer != LocalPlayerState || !Message.PayloadTag.IsValid())
	{
		return;
	}

	TSharedPtr<FAccoladeRequest> Request = MakeShared<FAccoladeRequest>();
	Request->Sequence = NextSequence++;
	Request->AccoladeTag = Message.PayloadTag;
	OrderedRequests.Add(Request);

	UDataRegistrySubsystem* Registry = GEngine ? GEngine->GetEngineSubsystem<UDataRegistrySubsystem>() : nullptr;
	const FDataRegistryId ItemId(AccoladeRegistryType, FName(*Message.PayloadTag.ToString()));
	if (!Registry || !Registry->AcquireItem(ItemId,
		FDataRegistryItemAcquiredCallback::CreateWeakLambda(this,
			[this, Request](const FDataRegistryAcquireResult& Result)
			{
				OnDefinitionAcquired(Request, Result);
			})))
	{
		Request->bFailed = true;
		LogBadDefinitionOnce(Request->AccoladeTag, TEXT("registry request could not be scheduled"));
		TryProcessQueue();
	}
}

void ULyraAccoladeHostWidget::OnDefinitionAcquired(TSharedPtr<FAccoladeRequest> Request, const FDataRegistryAcquireResult& Result)
{
	if (const FLyraAccoladeDefinitionRow* Row = Result.GetItem<FLyraAccoladeDefinitionRow>())
	{
		Request->Row = *Row;
		Request->bResolved = true;
		ApplyCancellation(Request->Row);
	}
	else
	{
		Request->bFailed = true;
		LogBadDefinitionOnce(Request->AccoladeTag, TEXT("registry row is missing or has the wrong structure"));
	}
	TryProcessQueue();
}

void ULyraAccoladeHostWidget::ApplyCancellation(const FLyraAccoladeDefinitionRow& NewRow)
{
	if (NewRow.CancelAccoladesWithTag.IsEmpty())
	{
		return;
	}

	OrderedRequests.RemoveAll([&NewRow](const TSharedPtr<FAccoladeRequest>& Request)
	{
		return Request.IsValid() && NewRow.CancelAccoladesWithTag.HasTag(Request->AccoladeTag);
	});

	if (bLoadingEntry && LoadingEntry.Row.AccoladeTags.HasAny(NewRow.CancelAccoladesWithTag))
	{
		CancelAsyncLoading();
		LoadingEntry = FPendingAccoladeEntry();
		bLoadingEntry = false;
	}

	if (bHasActiveEntry && ActiveEntry.Row.AccoladeTags.HasAny(NewRow.CancelAccoladesWithTag))
	{
		DestroyCurrentWidget();
	}
}

void ULyraAccoladeHostWidget::TryProcessQueue()
{
	if (bHasActiveEntry || bLoadingEntry)
	{
		return;
	}

	while (!OrderedRequests.IsEmpty())
	{
		const TSharedPtr<FAccoladeRequest> Request = OrderedRequests[0];
		if (!Request->bResolved && !Request->bFailed)
		{
			return; // Strictly preserve trigger order across asynchronous registry loads.
		}
		OrderedRequests.RemoveAt(0);
		if (Request->bFailed)
		{
			continue;
		}
		if (Request->Row.LocationTag != LocationName)
		{
			continue;
		}
		if (!FMath::IsFinite(Request->Row.DisplayDuration) || Request->Row.DisplayDuration <= 0.0f)
		{
			LogBadDefinitionOnce(Request->AccoladeTag, TEXT("display duration must be positive and finite"));
			continue;
		}
		BeginLoadingEntry(Request->Row);
		return;
	}
}

void ULyraAccoladeHostWidget::BeginLoadingEntry(const FLyraAccoladeDefinitionRow& Row)
{
	bLoadingEntry = true;
	LoadingEntry = FPendingAccoladeEntry();
	LoadingEntry.Row = Row;
	CancelAsyncLoading();

	if (!Row.Icon.IsNull())
	{
		AsyncLoad<UObject>(Row.Icon, TFunction<void(UObject*)>([this](UObject* LoadedIcon) { LoadingEntry.Icon = LoadedIcon; }));
	}
	if (!Row.Sound.IsNull())
	{
		AsyncLoad<USoundBase>(Row.Sound, TFunction<void(USoundBase*)>([this](USoundBase* LoadedSound) { LoadingEntry.Sound = LoadedSound; }));
	}
	AsyncEvent([this]() { FinishLoadingEntry(); });
	StartAsyncLoading();
}

void ULyraAccoladeHostWidget::FinishLoadingEntry()
{
	if (!bLoadingEntry)
	{
		return;
	}
	bLoadingEntry = false;
	ActiveEntry = LoadingEntry;
	LoadingEntry = FPendingAccoladeEntry();

	UUserWidget* Widget = CreateAccoladeWidget(ActiveEntry);
	if (!Widget && AccoladeWidgetClass && GetOwningPlayer())
	{
		Widget = CreateWidget<UUserWidget>(GetOwningPlayer(), AccoladeWidgetClass);
	}
	if (!Widget)
	{
		UE_LOG(LogLyraAccolades, Warning, TEXT("Accolade '%s' has no presentable widget; continuing queue"), *ActiveEntry.Row.DisplayName.ToString());
		ActiveEntry = FPendingAccoladeEntry();
		TryProcessQueue();
		return;
	}

	ActiveEntry.AllocatedWidget = Widget;
	if (AccoladeContainer && !Widget->GetParent())
	{
		AccoladeContainer->AddChild(Widget);
	}
	if (ULyraAccoladeToastWidget* Toast = Cast<ULyraAccoladeToastWidget>(Widget))
	{
		Toast->Present(ActiveEntry.Row.DisplayName, ActiveEntry.Icon, ActiveEntry.Row.DisplayDuration);
	}
	else
	{
		if (UTextBlock* Text = Cast<UTextBlock>(Widget->GetWidgetFromName(TEXT("AccoladeText"))))
		{
			Text->SetText(ActiveEntry.Row.DisplayName);
		}
		if (UImage* Image = Cast<UImage>(Widget->GetWidgetFromName(TEXT("AccoladeIcon"))))
		{
			FSlateBrush Brush = Image->GetBrush();
			Brush.SetResourceObject(ActiveEntry.Icon);
			Image->SetBrush(Brush);
		}
	}
	if (ActiveEntry.Sound)
	{
		UGameplayStatics::PlaySound2D(this, ActiveEntry.Sound);
	}

	bHasActiveEntry = true;
	GetWorld()->GetTimerManager().SetTimer(DisplayTimer, this, &ThisClass::HandleDisplayExpired, ActiveEntry.Row.DisplayDuration, false);
}

void ULyraAccoladeHostWidget::HandleDisplayExpired()
{
	DestroyCurrentWidget();
	TryProcessQueue();
}

void ULyraAccoladeHostWidget::DestroyCurrentWidget()
{
	GetWorld()->GetTimerManager().ClearTimer(DisplayTimer);
	if (ActiveEntry.AllocatedWidget)
	{
		DestroyAccoladeWidget(ActiveEntry.AllocatedWidget);
		ActiveEntry.AllocatedWidget->RemoveFromParent();
	}
	ActiveEntry = FPendingAccoladeEntry();
	bHasActiveEntry = false;
}

void ULyraAccoladeHostWidget::LogBadDefinitionOnce(FGameplayTag AccoladeTag, const TCHAR* Reason)
{
	if (!DiagnosedDefinitions.Contains(AccoladeTag))
	{
		DiagnosedDefinitions.Add(AccoladeTag);
		UE_LOG(LogLyraAccolades, Warning, TEXT("Skipping accolade definition %s: %s"), *AccoladeTag.ToString(), Reason);
	}
}
