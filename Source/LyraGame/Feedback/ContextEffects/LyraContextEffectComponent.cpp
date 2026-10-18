// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraContextEffectComponent.h"

#include "Feedback/ContextEffects/LyraContextEffectsSubsystem.h"
#include "Components/AudioComponent.h"
#include "NiagaraComponent.h"
#include "PhysicalMaterials/PhysicalMaterial.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraContextEffectComponent)

ULyraContextEffectComponent::ULyraContextEffectComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	bAutoActivate = true;
}

void ULyraContextEffectComponent::BeginPlay()
{
	Super::BeginPlay();
	CurrentContexts = DefaultEffectContexts;
	CurrentContextEffectsLibraries = DefaultContextEffectsLibraries;
	if (ULyraContextEffectsSubsystem* Subsystem = GetWorld()->GetSubsystem<ULyraContextEffectsSubsystem>())
	{
		Subsystem->LoadAndAddContextEffectsLibraries(GetOwner(), CurrentContextEffectsLibraries);
	}
}

void ULyraContextEffectComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ULyraContextEffectsSubsystem* Subsystem = GetWorld()->GetSubsystem<ULyraContextEffectsSubsystem>())
	{
		Subsystem->UnloadAndRemoveContextEffectsLibraries(GetOwner());
	}
	ActiveAudioComponents.Reset();
	ActiveNiagaraComponents.Reset();
	Super::EndPlay(EndPlayReason);
}

void ULyraContextEffectComponent::AnimMotionEffect_Implementation(const FName Bone, const FGameplayTag MotionEffect, USceneComponent* StaticMeshComponent,
	const FVector LocationOffset, const FRotator RotationOffset, const UAnimSequenceBase* AnimationSequence,
	const bool bHitSuccess, const FHitResult HitResult, FGameplayTagContainer Contexts,
	FVector VFXScale, float AudioVolume, float AudioPitch)
{
	FGameplayTagContainer CombinedContexts = CurrentContexts;
	CombinedContexts.AppendTags(Contexts);

	if (bConvertPhysicalSurfaceToContext && bHitSuccess)
	{
		if (UPhysicalMaterial* PhysicalMaterial = HitResult.PhysMaterial.Get())
		{
			FGameplayTag SurfaceContext;
			if (ULyraContextEffectsSubsystem* Subsystem = GetWorld()->GetSubsystem<ULyraContextEffectsSubsystem>())
			{
				if (Subsystem->GetContextFromSurfaceType(PhysicalMaterial->SurfaceType, SurfaceContext))
				{
					CombinedContexts.AddTag(SurfaceContext);
				}
			}
		}
	}

	if (ULyraContextEffectsSubsystem* Subsystem = GetWorld()->GetSubsystem<ULyraContextEffectsSubsystem>())
	{
		TArray<UAudioComponent*> Audio;
		TArray<UNiagaraComponent*> Niagara;
		Subsystem->SpawnContextEffects(GetOwner(), StaticMeshComponent, Bone, LocationOffset, RotationOffset,
			MotionEffect, CombinedContexts, Audio, Niagara, VFXScale, AudioVolume, AudioPitch);
		ActiveAudioComponents.Append(Audio);
		ActiveNiagaraComponents.Append(Niagara);
		ActiveAudioComponents.RemoveAll([](const UAudioComponent* Item) { return !IsValid(Item); });
		ActiveNiagaraComponents.RemoveAll([](const UNiagaraComponent* Item) { return !IsValid(Item); });
	}
}

void ULyraContextEffectComponent::UpdateEffectContexts(FGameplayTagContainer NewEffectContexts)
{
	CurrentContexts = MoveTemp(NewEffectContexts);
}

void ULyraContextEffectComponent::UpdateLibraries(TSet<TSoftObjectPtr<ULyraContextEffectsLibrary>> NewContextEffectsLibraries)
{
	CurrentContextEffectsLibraries = MoveTemp(NewContextEffectsLibraries);
	if (ULyraContextEffectsSubsystem* Subsystem = GetWorld()->GetSubsystem<ULyraContextEffectsSubsystem>())
	{
		Subsystem->LoadAndAddContextEffectsLibraries(GetOwner(), CurrentContextEffectsLibraries);
	}
}
