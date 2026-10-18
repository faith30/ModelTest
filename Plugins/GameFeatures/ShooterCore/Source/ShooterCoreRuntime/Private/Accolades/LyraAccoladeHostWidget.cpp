#include "Accolades/LyraAccoladeHostWidget.h"
#include "Accolades/LyraAccoladeToast.h"
#include "Accolades/LyraAccoladeRelay.h"
#include "Messages/LyraVerbMessage.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Components/PanelWidget.h"
#include "DataRegistrySubsystem.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraAccoladeHostWidget)

void ULyraAccoladeHostWidget::NativeConstruct()
{
	Super::NativeConstruct();
	bConstructed = false;
	if (GetWorld()) GetWorld()->GetTimerManager().ClearTimer(PumpTimer);
	Listener.Unregister();
	ResetPresentation();
	APlayerController* PC = GetOwningPlayer();
	if (!PC || !PC->IsLocalController() || GetWorld()->GetNetMode() == NM_DedicatedServer) return;
	bConstructed = true;
	LastPawn = PC->GetPawn();
	Listener = UGameplayMessageSubsystem::Get(this).RegisterListener(FGameplayTag::RequestGameplayTag(TEXT("Lyra.Accolade.Notification")), this, &ThisClass::OnAward);
	GetWorld()->GetTimerManager().SetTimer(PumpTimer, this, &ThisClass::Pump, 0.05f, true);
}

void ULyraAccoladeHostWidget::NativeDestruct()
{
	bConstructed = false;
	Listener.Unregister();
	if (GetWorld()) GetWorld()->GetTimerManager().ClearTimer(PumpTimer);
	ResetPresentation();
	CancelAsyncLoading();
	Super::NativeDestruct();
}

void ULyraAccoladeHostWidget::WarnOnce(FGameplayTag Tag, const TCHAR* Reason)
{
	if (!WarnedTags.Contains(Tag))
	{
		WarnedTags.Add(Tag);
		UE_LOG(LogTemp, Warning, TEXT("Accolade [%s] registry=%s: %s"), *Tag.ToString(), *RegistryType.ToString(), Reason);
	}
}

void ULyraAccoladeHostWidget::ResetPresentation()
{
	++Generation;
	if (AssetLoad) AssetLoad->CancelHandle();
	AssetLoad.Reset();
	LoadingSequence = 0;
	Pending.Empty();
	EndCurrent();
}

void ULyraAccoladeHostWidget::EndCurrent()
{
	if (Current.AllocatedWidget) DestroyAccoladeWidget(Current.AllocatedWidget);
	Current = FPendingAccoladeEntry();
	CurrentUntil = 0;
}

void ULyraAccoladeHostWidget::OnAward(FGameplayTag Channel, const FLyraAccoladeNotification& Notification)
{
	const FLyraVerbMessage& Award = Notification.Award;
	APlayerController* PC = GetOwningPlayer();
	if (!bConstructed || !PC || !PC->PlayerState || Award.Target != PC->PlayerState || !Award.Verb.IsValid()) return;
	if (PC->GetPawn() != Notification.AwardPawn) return;
	if (LastPawn != PC->GetPawn()) { ResetPresentation(); LastPawn = PC->GetPawn(); }
	FPendingAccoladeEntry Entry;
	Entry.Sequence = ++NextSequence;
	Entry.AwardTag = Award.Verb;
	Entry.RequestedAt = GetWorld()->GetTimeSeconds();
	Pending.Add(Entry); // Reserve order BEFORE starting any asynchronous operation.
	const uint32 Epoch = Generation;
	const int64 Sequence = Entry.Sequence;
	UDataRegistrySubsystem* Registry = UDataRegistrySubsystem::Get();
	if (!Registry || !Registry->AcquireItem(FDataRegistryId(RegistryType, Award.Verb.GetTagName()),
		FDataRegistryItemAcquiredCallback::CreateWeakLambda(this, [this, Sequence, Epoch](const FDataRegistryAcquireResult& Result)
		{ RowReady(Sequence, Epoch, Result.GetItem<FLyraAccoladeDefinitionRow>()); })))
		RowReady(Sequence, Epoch, nullptr);
}

void ULyraAccoladeHostWidget::RowReady(int64 Sequence, uint32 Epoch, const FLyraAccoladeDefinitionRow* Row)
{
	if (!bConstructed || Epoch != Generation) return;
	FPendingAccoladeEntry* Entry = Pending.FindByPredicate([Sequence](const auto& E) { return E.Sequence == Sequence; });
	if (!Entry) return;
	Entry->bRowReady = true;
	Entry->bInvalid = !Row || Row->DisplayName.IsEmpty() || Row->LocationTag != LocationName;
	if (!Row) { WarnOnce(Entry->AwardTag, TEXT("row missing or acquisition failed")); return; }
	Entry->Row = *Row;
	if (!FMath::IsFinite(Entry->Row.DisplayDuration) || Entry->Row.DisplayDuration <= 0)
	{
		Entry->Row.DisplayDuration = 2.5f;
		WarnOnce(Entry->AwardTag, TEXT("invalid duration; using 2.5 seconds"));
	}
	Entry->Row.DisplayDuration = FMath::Clamp(Entry->Row.DisplayDuration, 0.25f, 30.0f);
	// Apply cancellation by trigger order, never by callback order.
	for (auto& Older : Pending)
		for (const auto& Newer : Pending)
			if (Older.Sequence < Newer.Sequence && Older.bRowReady && Newer.bRowReady && !Newer.bInvalid &&
				Older.Row.AccoladeTags.HasAny(Newer.Row.CancelAccoladesWithTag)) Older.bInvalid = true;
	for (const auto& Newer : Pending)
		if (Newer.bRowReady && !Newer.bInvalid && Current.Sequence && Current.Sequence < Newer.Sequence &&
			Current.Row.AccoladeTags.HasAny(Newer.Row.CancelAccoladesWithTag)) { EndCurrent(); break; }
}

void ULyraAccoladeHostWidget::Pump()
{
	if (!bConstructed) return;
	APlayerController* PC = GetOwningPlayer();
	if (!PC || LastPawn != PC->GetPawn()) { ResetPresentation(); LastPawn = PC ? PC->GetPawn() : nullptr; return; }
	const double Now = GetWorld()->GetTimeSeconds();
	if (Current.Sequence && Now >= CurrentUntil) EndCurrent();
	while (!Pending.IsEmpty())
	{
		auto& Head = Pending[0];
		if (!Head.bRowReady && Now - Head.RequestedAt > 3.0)
		{
			WarnOnce(Head.AwardTag, TEXT("registry timeout; skipping row"));
			Head.bInvalid = true;
		}
		if (Head.bInvalid)
		{
			if (LoadingSequence == Head.Sequence) { if (AssetLoad) AssetLoad->CancelHandle(); AssetLoad.Reset(); LoadingSequence = 0; }
			Pending.RemoveAt(0);
			continue;
		}
		if (!Head.bRowReady || Current.Sequence) return;
		if (LoadingSequence != Head.Sequence)
		{
			LoadingSequence = Head.Sequence;
			LoadStarted = Now;
			TArray<FSoftObjectPath> Paths;
			if (!Head.Row.Icon.IsNull()) Paths.Add(Head.Row.Icon.ToSoftObjectPath());
			if (!Head.Row.Sound.IsNull()) Paths.Add(Head.Row.Sound.ToSoftObjectPath());
			if (!Paths.IsEmpty()) AssetLoad = UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths);
		}
		if (AssetLoad && !AssetLoad->HasLoadCompleted() && Now - LoadStarted < 2.0) return;
		Head.Icon = Head.Row.Icon.Get();
		Head.Sound = Head.Row.Sound.Get();
		if (!Head.Icon || !Head.Sound) WarnOnce(Head.AwardTag, TEXT("optional icon/sound missing or timed out; retaining text"));
		Current = Head;
		Pending.RemoveAt(0);
		Current.AllocatedWidget = CreateAccoladeWidget(Current);
		CurrentUntil = Now + Current.Row.DisplayDuration;
		UE_LOG(LogTemp, Display, TEXT("Accolade presented player=%s tag=%s widget=%s"), *GetNameSafe(PC->PlayerState), *Current.AwardTag.ToString(), *GetNameSafe(Current.AllocatedWidget));
		if (AssetLoad) AssetLoad->CancelHandle();
		AssetLoad.Reset();
		LoadingSequence = 0;
		return;
	}
}

UUserWidget* ULyraAccoladeHostWidget::PresentToast(const FPendingAccoladeEntry& Entry)
{
	UUserWidget* Widget = ToastClass ? CreateWidget<UUserWidget>(GetOwningPlayer(), ToastClass) : nullptr;
	return AttachToast(Widget, Entry);
}

UUserWidget* ULyraAccoladeHostWidget::AttachToast(UUserWidget* Widget, const FPendingAccoladeEntry& Entry)
{
	UPanelWidget* Panel = Cast<UPanelWidget>(GetWidgetFromName(TEXT("AccoladePanel")));
	if (Widget && Panel)
	{
		Panel->AddChild(Widget);
		if (auto* Toast = Cast<ULyraAccoladeToast>(Widget)) Toast->Present(Entry);
		return Widget;
	}
	WarnOnce(Entry.AwardTag, TEXT("Host requires AccoladePanel and ToastClass"));
	return nullptr;
}

void ULyraAccoladeHostWidget::RemoveToast(UUserWidget* Widget)
{
	if (Widget) Widget->RemoveFromParent();
}
