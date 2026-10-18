// Explicit development-only console probe. Uses the shipped rifle GameplayEffect and
// real ASC/health/death/scoring pipeline; never broadcasts eliminations or HUD awards.
#if !UE_BUILD_SHIPPING
#include "HAL/IConsoleManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/Pawn.h"
#include "Components/PrimitiveComponent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/Attributes/LyraHealthSet.h"
#include "AbilitySystem/Attributes/LyraCombatSet.h"
#include "Teams/LyraTeamSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"

struct FAccoladeCombatProbeState
{
	FTimerHandle Timer;
	int32 Attempts = 0;
	int32 Kills = 0;
	int32 Goal = 5;
	int32 PlayerIndex = 0;
};

static FAutoConsoleCommandWithWorldAndArgs AccoladeCombatProbe(
	TEXT("Lyra.Accolades.CombatProbe"), TEXT("Development: apply real rifle damage to enemy bots. Args: kill count, human index. No synthetic messages."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (!World || World->GetNetMode() == NM_Client) return;
		auto State = MakeShared<FAccoladeCombatProbeState>();
		if (Args.Num()) State->Goal = FMath::Clamp(FCString::Atoi(*Args[0]), 1, 20);
		if (Args.Num()>1) State->PlayerIndex = FMath::Max(0,FCString::Atoi(*Args[1]));
		TWeakObjectPtr<UWorld> WeakWorld(World);
		World->GetTimerManager().SetTimer(State->Timer, FTimerDelegate::CreateLambda([State,WeakWorld]()
		{
			UWorld* W=WeakWorld.Get(); if(!W) return;
			if (++State->Attempts>180 || State->Kills>=State->Goal)
			{
				UE_LOG(LogTemp, Display, TEXT("AccoladeCombatProbe finished real kills=%d requested=%d attempts=%d"),State->Kills,State->Goal,State->Attempts);
				W->GetTimerManager().ClearTimer(State->Timer); return;
			}
			APlayerController* PC=nullptr; int32 Index=0;
			for(auto It=W->GetPlayerControllerIterator();It;++It)
				if (It->Get() && It->Get()->PlayerState && !It->Get()->PlayerState->IsABot())
					if(Index++==State->PlayerIndex) { PC=It->Get(); break; }
			if(!PC || !PC->GetPawn()) return;
			auto* Source=UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(PC->PlayerState);
			auto* Teams=W->GetSubsystem<ULyraTeamSubsystem>();
			if(!Source || !Teams) return;
			for(TActorIterator<APawn> It(W);It;++It)
			{
				APawn* Victim=*It;
				if(!Victim->GetPlayerState() || !Victim->GetPlayerState()->IsABot() || !Teams->CanCauseDamage(PC->GetPawn(),Victim)) continue;
				auto* Target=UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Victim);
				if(!Target || Target->GetNumericAttribute(ULyraHealthSet::GetHealthAttribute())<=0 || Target->HasMatchingGameplayTag(TAG_Gameplay_DamageImmunity)) continue;
				UClass* Effect=LoadClass<UGameplayEffect>(nullptr,TEXT("/ShooterCore/Weapons/Rifle/GE_Damage_RifleAuto.GE_Damage_RifleAuto_C"));
				if(!Effect) { UE_LOG(LogTemp,Error,TEXT("AccoladeCombatProbe rifle effect missing")); return; }
				const float Before=Target->GetNumericAttribute(ULyraHealthSet::GetHealthAttribute());
				const float PreviousDamage=Source->GetNumericAttribute(ULyraCombatSet::GetBaseDamageAttribute());
				Source->SetNumericAttributeBase(ULyraCombatSet::GetBaseDamageAttribute(),200);
				FGameplayEffectContextHandle Context=Source->MakeEffectContext();
				Context.AddInstigator(PC->PlayerState,PC->GetPawn());
				FHitResult Hit(Victim,Cast<UPrimitiveComponent>(Victim->GetRootComponent()),Victim->GetActorLocation(),FVector::UpVector);
				Context.AddHitResult(Hit);
				auto Spec=Source->MakeOutgoingSpec(Effect,1,Context);
				Source->SetNumericAttributeBase(ULyraCombatSet::GetBaseDamageAttribute(),PreviousDamage);
				if(!Spec.IsValid()) return;
				for(int Shot=0;Shot<30 && Target->GetNumericAttribute(ULyraHealthSet::GetHealthAttribute())>0;++Shot)
					Source->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(),Target);
				const float After=Target->GetNumericAttribute(ULyraHealthSet::GetHealthAttribute());
				if(After<=0) ++State->Kills;
				UE_LOG(LogTemp,Display,TEXT("AccoladeCombatProbe rifle damage killer=%s victim=%s health=%.1f->%.1f kills=%d"),*PC->PlayerState->GetPlayerName(),*Victim->GetPlayerState()->GetPlayerName(),Before,After,State->Kills);
				return;
			}
		}),1.0f,true,10.0f);
		UE_LOG(LogTemp,Display,TEXT("AccoladeCombatProbe scheduled count=%d human=%d"),State->Goal,State->PlayerIndex);
	}));
#endif
