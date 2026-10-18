// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraContextEffectComponent.h"
#include "LyraContextEffectsSubsystem.h"
#include "Components/AudioComponent.h"
#include "NiagaraComponent.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "GameFramework/Actor.h"

static TAutoConsoleVariable<int32> CVarLyraContextEffectsDebug(TEXT("lyra.ContextEffects.Debug"), 0,
	TEXT("Log each dispatched context event and the components actually spawned."));

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraContextEffectComponent)

// Context effects runtime implementation.
ULyraContextEffectComponent::ULyraContextEffectComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	bAutoActivate = true;
}

void ULyraContextEffectComponent::BeginPlay()
{
	Super::BeginPlay();
	CurrentContexts = DefaultEffectContexts;
	UpdateLibraries(DefaultContextEffectsLibraries);
}

void ULyraContextEffectComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
		if (auto* Subsystem = World->GetSubsystem<ULyraContextEffectsSubsystem>())
			Subsystem->UnloadAndRemoveContextEffectsLibraries(GetOwner());
	StopActiveEffects();
	Super::EndPlay(EndPlayReason);
}

void ULyraContextEffectComponent::AnimMotionEffect_Implementation(const FName Bone, const FGameplayTag MotionEffect, USceneComponent* StaticMeshComponent,
	const FVector LocationOffset, const FRotator RotationOffset, const UAnimSequenceBase* AnimationSequence,
	const bool bHitSuccess, const FHitResult HitResult, FGameplayTagContainer Contexts,
	FVector VFXScale, float AudioVolume, float AudioPitch)
{
	if (!GetWorld() || GetWorld()->GetNetMode() == NM_DedicatedServer || !LyraContextDispatch::Visit(this)) return;
	auto* Subsystem = GetWorld()->GetSubsystem<ULyraContextEffectsSubsystem>();
	if (!Subsystem) return;
	Contexts.AppendTags(CurrentContexts);
	if (bConvertPhysicalSurfaceToContext && bHitSuccess)
	{
		FGameplayTag Surface;
		if (Subsystem->GetContextFromSurfaceType(UPhysicalMaterial::DetermineSurfaceType(HitResult.PhysMaterial.Get()), Surface)) Contexts.AddTag(Surface);
	}
	// Prune on events, never by scanning all characters every frame. Bound simultaneous voices.
	ActiveAudioComponents.RemoveAll([](const auto& C) { return !IsValid(C) || !C->IsPlaying(); });
	ActiveNiagaraComponents.RemoveAll([](const auto& C) { return !IsValid(C) || !C->IsActive(); });
	while (ActiveAudioComponents.Num() >= 64) { ActiveAudioComponents[0]->Stop(); ActiveAudioComponents.RemoveAt(0); }
	while (ActiveNiagaraComponents.Num() >= 64) { ActiveNiagaraComponents[0]->DestroyComponent(); ActiveNiagaraComponents.RemoveAt(0); }
	TArray<UAudioComponent*> Audio;
	TArray<UNiagaraComponent*> Niagara;
	Subsystem->SpawnContextEffects(GetOwner(), StaticMeshComponent, Bone, LocationOffset, RotationOffset,
		MotionEffect, Contexts, Audio, Niagara, VFXScale, AudioVolume, AudioPitch);
	for (UAudioComponent* C : Audio) ActiveAudioComponents.Add(C);
	for (UNiagaraComponent* C : Niagara) ActiveNiagaraComponents.Add(C);
	while (ActiveAudioComponents.Num() > 64) { if (IsValid(ActiveAudioComponents[0])) ActiveAudioComponents[0]->Stop(); ActiveAudioComponents.RemoveAt(0); }
	while (ActiveNiagaraComponents.Num() > 64) { if (IsValid(ActiveNiagaraComponents[0])) ActiveNiagaraComponents[0]->DestroyComponent(); ActiveNiagaraComponents.RemoveAt(0); }
	if (CVarLyraContextEffectsDebug.GetValueOnGameThread())
	{
		UE_LOG(LogTemp, Display, TEXT("ContextEffects actor=%s bone=%s event=%s hit=%d contexts=%s audio=%d niagara=%d offset=%s scale=%s volume=%.2f pitch=%.2f"),
			*GetNameSafe(GetOwner()), *Bone.ToString(), *MotionEffect.ToString(), bHitSuccess, *Contexts.ToStringSimple(),
			Audio.Num(), Niagara.Num(), *LocationOffset.ToString(), *VFXScale.ToString(), AudioVolume, AudioPitch);
	}
}

void ULyraContextEffectComponent::UpdateEffectContexts(FGameplayTagContainer NewEffectContexts)
{
	CurrentContexts = MoveTemp(NewEffectContexts);
}

void ULyraContextEffectComponent::UpdateLibraries(TSet<TSoftObjectPtr<ULyraContextEffectsLibrary>> NewContextEffectsLibraries)
{
	StopActiveEffects();
	CurrentContextEffectsLibraries = MoveTemp(NewContextEffectsLibraries);
	if (UWorld* World = GetWorld())
		if (auto* Subsystem = World->GetSubsystem<ULyraContextEffectsSubsystem>())
			Subsystem->LoadAndAddContextEffectsLibraries(GetOwner(), CurrentContextEffectsLibraries);
}

void ULyraContextEffectComponent::StopActiveEffects()
{
	for (UAudioComponent* C : ActiveAudioComponents) if (IsValid(C)) C->Stop();
	for (UNiagaraComponent* C : ActiveNiagaraComponents) if (IsValid(C)) C->DestroyComponent();
	ActiveAudioComponents.Reset();
	ActiveNiagaraComponents.Reset();
}
