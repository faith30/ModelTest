#include "Accolades/LyraAccoladeRelay.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/Pawn.h"
#include "NativeGameplayTags.h"
#include "Engine/World.h"
#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraAccoladeRelay)

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Accolade_Notification, "Lyra.Accolade.Notification");

ALyraAccoladeCourier::ALyraAccoladeCourier()
{
	bReplicates = true;
	bOnlyRelevantToOwner = true;
	NetPriority = 3;
}

void ALyraAccoladeCourier::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority() && GetOwner()) GetOwner()->OnDestroyed.AddDynamic(this, &ThisClass::OwnerDestroyed);
}

void ALyraAccoladeCourier::OwnerDestroyed(AActor* Actor)
{
	Destroy();
}

void ALyraAccoladeCourier::ClientAward_Implementation(const FLyraAccoladeNotification& Notification)
{
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (GetNetMode() != NM_DedicatedServer && PC && PC->IsLocalController() && PC->PlayerState == Notification.Award.Target &&
		PC->GetPawn() == Notification.AwardPawn)
		UGameplayMessageSubsystem::Get(this).BroadcastMessage(TAG_Accolade_Notification, Notification);
}

void ULyraAccoladeRelay::StartListening()
{
	StopListening();
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		TWeakObjectPtr<ULyraAccoladeRelay> WeakThis(this);
		Listener = UGameplayMessageSubsystem::Get(this).RegisterListener<FLyraVerbMessage>(FGameplayTag::RequestGameplayTag(TEXT("Lyra.ShooterGame.Accolade")),
			[WeakThis](FGameplayTag Channel, const FLyraVerbMessage& Award) { if (WeakThis.IsValid()) WeakThis->OnAward(Channel, Award); }, EGameplayMessageMatch::PartialMatch);
	}
}

void ULyraAccoladeRelay::StopListening()
{
	Listener.Unregister();
	for (auto& Pair : Couriers) if (Pair.Value.IsValid()) Pair.Value->Destroy();
	Couriers.Empty();
}

void ULyraAccoladeRelay::OnAward(FGameplayTag Channel, const FLyraVerbMessage& Award)
{
	if (GetOwner()->HasAuthority()) RouteAward(Award);
}

void ULyraAccoladeRelay::SendAwardToOwner(const FLyraVerbMessage& Award)
{
	if (!GetOwner() || !GetOwner()->HasAuthority()) return;
	APlayerState* PS = Cast<APlayerState>(Award.Target);
	APlayerController* PC = PS ? Cast<APlayerController>(PS->GetOwner()) : nullptr;
	if (!PC || PS != Award.Instigator) return;
	FLyraAccoladeNotification Notification;
	Notification.Award = Award;
	Notification.AwardPawn = PC->GetPawn();
	UE_LOG(LogTemp, Display, TEXT("Accolade server award player=%s tag=%s mode=%d local=%d"), *PS->GetPlayerName(), *Award.Verb.ToString(), int32(GetNetMode()), PC->IsLocalController());
	for (auto It = Couriers.CreateIterator(); It; ++It)
		if (!It.Key().IsValid()) { if (It.Value().IsValid()) It.Value()->Destroy(); It.RemoveCurrent(); }
	if (PC->IsLocalController())
	{
		if (GetNetMode() != NM_DedicatedServer) UGameplayMessageSubsystem::Get(this).BroadcastMessage(TAG_Accolade_Notification, Notification);
		return;
	}
	auto& Courier = Couriers.FindOrAdd(PC);
	if (!Courier.IsValid())
	{
		FActorSpawnParameters Params;
		Params.Owner = PC;
		Courier = GetWorld()->SpawnActor<ALyraAccoladeCourier>(Params);
	}
	if (Courier.IsValid()) Courier->ClientAward(Notification);
}
