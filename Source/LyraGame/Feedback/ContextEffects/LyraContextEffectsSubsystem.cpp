// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraContextEffectsSubsystem.h"

#include "Feedback/ContextEffects/LyraContextEffectsLibrary.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "GameplayTagsManager.h"
#include "Feedback/ContextEffects/AnimNotify_LyraContextEffects.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraContextEffectsSubsystem)

FGameplayTag ULyraContextEffectsSubsystem::ResolveContextEffectsTag(FName TagName)
{
	return UGameplayTagsManager::Get().RequestGameplayTag(TagName, false);
}

FGameplayTagContainer ULyraContextEffectsSubsystem::ResolveContextEffectsTags(const TArray<FName>& TagNames)
{
	FGameplayTagContainer Result;
	for (const FName TagName : TagNames)
	{
		const FGameplayTag Tag = ResolveContextEffectsTag(TagName);
		if (Tag.IsValid()) Result.AddTag(Tag);
	}
	return Result;
}

#if WITH_EDITOR
void ULyraContextEffectsSubsystem::ConfigureContextEffectsNotify(UAnimNotify* Notify, FName EffectTagName, FName SocketName)
{
	if (UAnimNotify_LyraContextEffects* ContextNotify = Cast<UAnimNotify_LyraContextEffects>(Notify))
	{
		ContextNotify->Effect = ResolveContextEffectsTag(EffectTagName);
		ContextNotify->SocketName = SocketName;
		ContextNotify->bAttached = false;
		ContextNotify->bPerformTrace = true;
		ContextNotify->TraceProperties.TraceChannel = ECC_Visibility;
		ContextNotify->TraceProperties.EndTraceLocationOffset = FVector(0, 0, -75);
		ContextNotify->TraceProperties.bIgnoreActor = true;
	}
}
#endif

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
	if (!IsValid(SpawningActor) || GetWorld()->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	const TObjectPtr<ULyraContextEffectsSet>* FoundSet = ActiveActorEffectsMap.Find(const_cast<AActor*>(SpawningActor));
	if (!FoundSet || !IsValid(FoundSet->Get()))
	{
		return;
	}

	TArray<USoundBase*> Sounds;
	TArray<UNiagaraSystem*> NiagaraSystems;
	for (ULyraContextEffectsLibrary* Library : FoundSet->Get()->LyraContextEffectsLibraries)
	{
		if (IsValid(Library))
		{
			TArray<USoundBase*> LibrarySounds;
			TArray<UNiagaraSystem*> LibraryNiagaraSystems;
			Library->GetEffects(Effect, Contexts, LibrarySounds, LibraryNiagaraSystems);
			Sounds.Append(LibrarySounds);
			NiagaraSystems.Append(LibraryNiagaraSystems);
		}
	}

	const FVector WorldLocation = AttachToComponent
		? AttachToComponent->GetSocketTransform(AttachPoint).TransformPosition(LocationOffset)
		: SpawningActor->GetActorTransform().TransformPosition(LocationOffset);
	const FRotator WorldRotation = (AttachToComponent
		? AttachToComponent->GetSocketRotation(AttachPoint)
		: SpawningActor->GetActorRotation()) + RotationOffset;

	for (USoundBase* Sound : Sounds)
	{
		if (!IsValid(Sound)) continue;
		UAudioComponent* Audio = AttachToComponent
			? UGameplayStatics::SpawnSoundAttached(Sound, AttachToComponent, AttachPoint, LocationOffset, RotationOffset,
				EAttachLocation::KeepRelativeOffset, false, AudioVolume, AudioPitch)
			: UGameplayStatics::SpawnSoundAtLocation(this, Sound, WorldLocation, WorldRotation, AudioVolume, AudioPitch);
		if (Audio) AudioOut.Add(Audio);
	}

	for (UNiagaraSystem* System : NiagaraSystems)
	{
		if (!IsValid(System)) continue;
		UNiagaraComponent* Niagara = AttachToComponent
			? UNiagaraFunctionLibrary::SpawnSystemAttached(System, AttachToComponent, AttachPoint, LocationOffset, RotationOffset,
				VFXScale, EAttachLocation::KeepRelativeOffset, true, ENCPoolMethod::AutoRelease, true)
			: UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, System, WorldLocation, WorldRotation, VFXScale,
				true, true, ENCPoolMethod::AutoRelease, true);
		if (Niagara) NiagaraOut.Add(Niagara);
	}
}

bool ULyraContextEffectsSubsystem::GetContextFromSurfaceType(TEnumAsByte<EPhysicalSurface> PhysicalSurface, FGameplayTag& Context)
{
	Context = FGameplayTag();
	const ULyraContextEffectsSettings* Settings = GetDefault<ULyraContextEffectsSettings>();
	if (const FGameplayTag* Found = Settings->SurfaceTypeToContextMap.Find(PhysicalSurface))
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

	// Replace, rather than append: runtime library switches must have immediate semantics.
	ActiveActorEffectsMap.Remove(OwningActor);
	if (ContextEffectsLibraries.IsEmpty()) return;

	ULyraContextEffectsSet* Set = NewObject<ULyraContextEffectsSet>(this);
	for (const TSoftObjectPtr<ULyraContextEffectsLibrary>& SoftLibrary : ContextEffectsLibraries)
	{
		if (ULyraContextEffectsLibrary* Library = SoftLibrary.LoadSynchronous())
		{
			Library->LoadEffects();
			Set->LyraContextEffectsLibraries.Add(Library);
		}
	}
	if (!Set->LyraContextEffectsLibraries.IsEmpty())
	{
		ActiveActorEffectsMap.Add(OwningActor, Set);
	}
}

void ULyraContextEffectsSubsystem::UnloadAndRemoveContextEffectsLibraries(AActor* OwningActor)
{
	if (OwningActor)
	{
		ActiveActorEffectsMap.Remove(OwningActor);
	}
}
