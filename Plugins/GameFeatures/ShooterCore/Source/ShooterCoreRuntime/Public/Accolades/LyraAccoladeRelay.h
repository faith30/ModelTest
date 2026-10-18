#pragma once
#include "Messages/GameplayMessageProcessor.h"
#include "Messages/LyraVerbMessage.h"
#include "GameFramework/Info.h"
#include "LyraAccoladeRelay.generated.h"

USTRUCT()
struct FLyraAccoladeNotification
{
	GENERATED_BODY()
	UPROPERTY() FLyraVerbMessage Award;
	// An old reliable message must not be replayed into the recipient's next life.
	UPROPERTY() TObjectPtr<class APawn> AwardPawn = nullptr;
};

// One reliable owner-only channel per human player. Never creates a HUD on a server.
UCLASS(NotBlueprintable, Transient)
class ALyraAccoladeCourier : public AInfo
{
	GENERATED_BODY()
public:
	ALyraAccoladeCourier();
	virtual void BeginPlay() override;
	UFUNCTION() void OwnerDestroyed(AActor* Actor);
	UFUNCTION(Client, Reliable) void ClientAward(const FLyraAccoladeNotification& Notification);
};

UCLASS(Abstract, Blueprintable)
class ULyraAccoladeRelay : public UGameplayMessageProcessor
{
	GENERATED_BODY()
public:
	virtual void StartListening() override;
	virtual void StopListening() override;
	// Blueprint is the explicit policy bridge between the server message and the owner channel.
	UFUNCTION(BlueprintImplementableEvent) void RouteAward(const FLyraVerbMessage& Award);
	UFUNCTION(BlueprintCallable, Category="Accolades") void SendAwardToOwner(const FLyraVerbMessage& Award);
private:
	void OnAward(FGameplayTag Channel, const FLyraVerbMessage& Award);
	FGameplayMessageListenerHandle Listener;
	TMap<TWeakObjectPtr<class APlayerController>, TWeakObjectPtr<ALyraAccoladeCourier>> Couriers;
};
