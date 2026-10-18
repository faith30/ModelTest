// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraContextEffectsSubsystem.h"
#include "LyraContextEffectsLibrary.h"
#include "Components/AudioComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraContextEffectsSubsystem)

// Context effects runtime implementation.
void ULyraContextEffectsSubsystem::SpawnContextEffects(
	const AActor* SpawningActor
	, USceneComponent* AttachToComponent
	, const FName AttachPoint
	, const FVector LocationOffset
	, const FRotator RotationOffset
	, FGameplayTag Effect
	, FGameplayTagContainer Contexts
	, TArray<UAudioComponent*>& AudioOut
	, TArray<UNiagaraComponent*>& NiagaraOut
	, FVector VFXScale
	, float AudioVolume
	, float AudioPitch)
{
	AudioOut.Reset();
	NiagaraOut.Reset();
	if (!IsValid(SpawningActor) || GetWorld()->GetNetMode() == NM_DedicatedServer) return;
	const TObjectPtr<ULyraContextEffectsSet>* Set = ActiveActorEffectsMap.Find(SpawningActor);
	if (!Set || !IsValid(Set->Get())) return;
	for (ULyraContextEffectsLibrary* Library : (*Set)->LyraContextEffectsLibraries)
	{
		TArray<USoundBase*> Sounds;
		TArray<UNiagaraSystem*> Systems;
		Library->GetEffects(Effect, Contexts, Sounds, Systems);
		for (USoundBase* Sound : Sounds)
		{
			UAudioComponent* Audio = IsValid(AttachToComponent)
				? UGameplayStatics::SpawnSoundAttached(Sound, AttachToComponent, AttachPoint, LocationOffset, RotationOffset, EAttachLocation::KeepRelativeOffset, true, AudioVolume, AudioPitch)
				: UGameplayStatics::SpawnSoundAtLocation(this, Sound, LocationOffset, RotationOffset, AudioVolume, AudioPitch);
			if (Audio) AudioOut.Add(Audio);
		}
		for (UNiagaraSystem* System : Systems)
		{
			UNiagaraComponent* Niagara = IsValid(AttachToComponent)
				? UNiagaraFunctionLibrary::SpawnSystemAttached(System, AttachToComponent, AttachPoint, LocationOffset, RotationOffset, VFXScale, EAttachLocation::KeepRelativeOffset, true, ENCPoolMethod::None)
				: UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, System, LocationOffset, RotationOffset, VFXScale, true, true, ENCPoolMethod::None);
			if (Niagara) NiagaraOut.Add(Niagara);
		}
	}
}

bool ULyraContextEffectsSubsystem::GetContextFromSurfaceType(TEnumAsByte<EPhysicalSurface> PhysicalSurface, FGameplayTag& Context)
{
	Context = FGameplayTag();
	if (const FGameplayTag* Found = GetDefault<ULyraContextEffectsSettings>()->SurfaceTypeToContextMap.Find(PhysicalSurface))
	{
		Context = *Found;
		return Context.IsValid();
	}
	return false;
}

void ULyraContextEffectsSubsystem::LoadAndAddContextEffectsLibraries(AActor* OwningActor,
	TSet<TSoftObjectPtr<ULyraContextEffectsLibrary>> ContextEffectsLibraries)
{
	if (!IsValid(OwningActor)) return;
	UnloadAndRemoveContextEffectsLibraries(OwningActor);
	if (ContextEffectsLibraries.IsEmpty() || GetWorld()->GetNetMode() == NM_DedicatedServer) return;
	ULyraContextEffectsSet* Set = NewObject<ULyraContextEffectsSet>(this);
	for (const TSoftObjectPtr<ULyraContextEffectsLibrary>& SoftLibrary : ContextEffectsLibraries)
	{
		if (ULyraContextEffectsLibrary* Library = SoftLibrary.LoadSynchronous())
		{
			if (Library->GetContextEffectsLibraryLoadState() != EContextEffectsLibraryLoadState::Loaded) Library->LoadEffects();
			Set->LyraContextEffectsLibraries.Add(Library);
		}
	}
	ActiveActorEffectsMap.Add(OwningActor, Set);
	OwningActor->OnEndPlay.AddUniqueDynamic(this, &ThisClass::OnActorEndPlay);
	OwningActor->OnDestroyed.AddUniqueDynamic(this, &ThisClass::OnActorDestroyed);
}

void ULyraContextEffectsSubsystem::UnloadAndRemoveContextEffectsLibraries(AActor* OwningActor)
{
	ActiveActorEffectsMap.Remove(OwningActor);
	if (OwningActor) OwningActor->OnEndPlay.RemoveDynamic(this, &ThisClass::OnActorEndPlay);
	if (OwningActor) OwningActor->OnDestroyed.RemoveDynamic(this, &ThisClass::OnActorDestroyed);
}

void ULyraContextEffectsSubsystem::OnActorEndPlay(AActor* Actor, EEndPlayReason::Type Reason)
{
	UnloadAndRemoveContextEffectsLibraries(Actor);
}

void ULyraContextEffectsSubsystem::OnActorDestroyed(AActor* Actor)
{
	UnloadAndRemoveContextEffectsLibraries(Actor);
}

void ULyraContextEffectsSubsystem::Deinitialize()
{
	for (const auto& Pair : ActiveActorEffectsMap)
		if (IsValid(Pair.Key))
		{
			Pair.Key->OnEndPlay.RemoveDynamic(this, &ThisClass::OnActorEndPlay);
			Pair.Key->OnDestroyed.RemoveDynamic(this, &ThisClass::OnActorDestroyed);
		}
	ActiveActorEffectsMap.Reset();
	Super::Deinitialize();
}
