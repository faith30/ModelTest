// Explicit development fixture: position a real enemy and drive the normal weapon
// input. This never applies damage or broadcasts elimination/accolade messages.
#if !UE_BUILD_SHIPPING
#include "HAL/IConsoleManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PawnMovementComponent.h"
#include "AIController.h"
#include "BrainComponent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AbilitySystem/Attributes/LyraHealthSet.h"
#include "Player/LyraPlayerState.h"
#include "Teams/LyraTeamSubsystem.h"

struct FAccoladeAimFireState
{
	FTimerHandle Timer;
	TWeakObjectPtr<APawn> Target;
	TWeakObjectPtr<ULyraAbilitySystemComponent> Source;
	TSet<TWeakObjectPtr<APawn>> FrozenBots;
	float PreviousHealth = 0;
	int32 Ticks = 0;
	int32 Kills = 0;
	int32 Goal = 3;
};

static FAutoConsoleCommandWithWorldAndArgs AccoladeAimFireProbe(
	TEXT("Lyra.Accolades.AimFireProbe"), TEXT("Development only: stage enemy bots and press normal weapon input; args: goal kills."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args,UWorld* World)
	{
		if(!World || World->GetNetMode()==NM_Client) return;
		auto State=MakeShared<FAccoladeAimFireState>();
		if(Args.Num()) State->Goal=FMath::Clamp(FCString::Atoi(*Args[0]),2,5);
		TWeakObjectPtr<UWorld> WeakWorld(World);
		World->GetTimerManager().SetTimer(State->Timer,FTimerDelegate::CreateLambda([State,WeakWorld]()
		{
			UWorld* W=WeakWorld.Get(); if(!W) return;
			const auto Fire=FGameplayTag::RequestGameplayTag(TEXT("InputTag.Weapon.Fire"));
			const auto Auto=FGameplayTag::RequestGameplayTag(TEXT("InputTag.Weapon.FireAuto"));
			if(++State->Ticks>1600 || State->Kills>=State->Goal)
			{
				if(State->Source.IsValid())
				{
					State->Source->AbilityInputTagReleased(Fire); State->Source->AbilityInputTagReleased(Auto);
					State->Source->AbilityInputTagReleased(FGameplayTag::RequestGameplayTag(TEXT("InputTag.Weapon.Reload")));
				}
				for(const auto& Bot : State->FrozenBots)
					if(Bot.IsValid()) if(auto* AI=Cast<AAIController>(Bot->GetController())) if(AI->BrainComponent) AI->BrainComponent->RestartLogic();
				UE_LOG(LogTemp,Display,TEXT("AccoladeAimFireProbe finished weapon-input kills=%d goal=%d"),State->Kills,State->Goal);
				W->GetTimerManager().ClearTimer(State->Timer); return;
			}
			APlayerController* PC=W->GetFirstPlayerController();
			if(!PC || !PC->IsLocalController() || !PC->GetPawn() || !PC->PlayerState) return;
			auto* Source=Cast<ULyraAbilitySystemComponent>(UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(PC->PlayerState));
			if(!Source) return; State->Source=Source;
			auto* Teams=W->GetSubsystem<ULyraTeamSubsystem>(); if(!Teams) return;
			// Isolate the shooter from bot crossfire in this explicit fixture. The
			// first probe showed health deaths caused by other bots, so health alone
			// is not evidence of the human's kill; scoreboard changes are logged below.
			for(TActorIterator<APawn> It(W);It;++It)
			{
				APawn* Bot=*It;
				if(!Bot->GetPlayerState() || !Bot->GetPlayerState()->IsABot() || State->FrozenBots.Contains(Bot)) continue;
				auto* BotASC=Cast<ULyraAbilitySystemComponent>(UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Bot));
				if(!BotASC || BotASC->HasMatchingGameplayTag(TAG_Gameplay_DamageImmunity) || BotASC->GetNumericAttribute(ULyraHealthSet::GetHealthAttribute())<=0) continue;
				if(auto* AI=Cast<AAIController>(Bot->GetController())) if(AI->BrainComponent) AI->BrainComponent->StopLogic(TEXT("Accolade isolated shooting fixture"));
				if(Bot->GetMovementComponent()) Bot->GetMovementComponent()->StopMovementImmediately();
				BotASC->ClearAbilityInput(); BotASC->CancelAllAbilities(); State->FrozenBots.Add(Bot);
			}
			if(State->Target.IsValid())
			{
				auto* ASC=UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(State->Target.Get());
				const float Health=ASC ? ASC->GetNumericAttribute(ULyraHealthSet::GetHealthAttribute()) : 0;
				if(Health!=State->PreviousHealth) UE_LOG(LogTemp,Display,TEXT("AccoladeAimFireProbe observed target=%s health=%.1f->%.1f"),*GetNameSafe(State->Target.Get()),State->PreviousHealth,Health);
				State->PreviousHealth=Health;
				if(Health<=0)
				{
					++State->Kills; State->Target.Reset();
					if(auto* PS=Cast<ALyraPlayerState>(PC->PlayerState)) UE_LOG(LogTemp,Display,TEXT("AccoladeAimFireProbe real score eliminations=%d"),PS->GetStatTagStackCount(FGameplayTag::RequestGameplayTag(TEXT("ShooterGame.Score.Eliminations"))));
					Source->AbilityInputTagReleased(Fire); Source->AbilityInputTagReleased(Auto); return;
				}
			}
			if(!State->Target.IsValid())
			{
				for(TActorIterator<APawn> It(W);It;++It)
				{
					APawn* Candidate=*It;
					if(!Candidate->GetPlayerState() || !Candidate->GetPlayerState()->IsABot() || !Teams->CanCauseDamage(PC->GetPawn(),Candidate)) continue;
					auto* ASC=UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Candidate);
					if(!ASC || ASC->GetNumericAttribute(ULyraHealthSet::GetHealthAttribute())<=0 || ASC->HasMatchingGameplayTag(TAG_Gameplay_DamageImmunity)) continue;
					if(auto* AI=Cast<AAIController>(Candidate->GetController())) if(AI->BrainComponent) AI->BrainComponent->StopLogic(TEXT("Accolade shooting fixture"));
					if(Candidate->GetMovementComponent()) Candidate->GetMovementComponent()->StopMovementImmediately();
					const FVector Location=PC->GetPawn()->GetActorLocation()+PC->GetPawn()->GetActorForwardVector()*350;
					Candidate->TeleportTo(Location,FRotator::ZeroRotator,false,true);
					State->Target=Candidate; State->PreviousHealth=ASC->GetNumericAttribute(ULyraHealthSet::GetHealthAttribute());
					UE_LOG(LogTemp,Display,TEXT("AccoladeAimFireProbe staged real enemy=%s"),*Candidate->GetName());
					break;
				}
			}
			if(!State->Target.IsValid()) return;
			FVector View; FRotator Rotation; PC->GetPlayerViewPoint(View,Rotation);
			PC->SetControlRotation((State->Target->GetActorLocation()+FVector(0,0,25)-View).Rotation());
			Source->AbilityInputTagReleased(Fire);
			Source->ProcessAbilityInput(0.1f,false);
			Source->AbilityInputTagPressed(Fire); Source->AbilityInputTagPressed(Auto);
			if(State->Ticks%35==0) Source->AbilityInputTagPressed(FGameplayTag::RequestGameplayTag(TEXT("InputTag.Weapon.Reload")));
			Source->ProcessAbilityInput(0.1f,false);
		}),0.1f,true,12.0f);
		UE_LOG(LogTemp,Display,TEXT("AccoladeAimFireProbe scheduled normal weapon input"));
	}));
#endif
