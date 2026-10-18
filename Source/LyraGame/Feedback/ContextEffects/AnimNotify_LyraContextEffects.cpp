// Copyright Epic Games, Inc. All Rights Reserved.

#include "AnimNotify_LyraContextEffects.h"
#include "LyraContextEffectsInterface.h"
#include "LyraContextEffectsLibrary.h"
#include "LyraContextEffectsSubsystem.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AnimNotify_LyraContextEffects)

// Context effects runtime implementation.
UAnimNotify_LyraContextEffects::UAnimNotify_LyraContextEffects()
{
	bAttached = true;
	bPerformTrace = true;
	TraceProperties.EndTraceLocationOffset = FVector(0, 0, -100);
#if WITH_EDITORONLY_DATA
	bPreviewInEditor = true;
#endif
}

void UAnimNotify_LyraContextEffects::PostLoad()
{
	Super::PostLoad();
}

#if WITH_EDITOR
void UAnimNotify_LyraContextEffects::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
}
#endif

FString UAnimNotify_LyraContextEffects::GetNotifyName_Implementation() const
{
	return Effect.IsValid() ? Effect.ToString() : TEXT("Context Effects");
}

void UAnimNotify_LyraContextEffects::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);
	if (!IsValid(MeshComp) || !MeshComp->GetWorld()) return;
	UWorld* World = MeshComp->GetWorld();
	if (World->GetNetMode() == NM_DedicatedServer) return;
	AActor* Owner = MeshComp->GetOwner();
	const FTransform Socket = MeshComp->GetSocketTransform(SocketName);
	const FVector Position = Socket.TransformPosition(LocationOffset);
	const FRotator Rotation = (Socket.GetRotation() * RotationOffset.Quaternion()).Rotator();
	FHitResult Hit;
	bool bHit = false;
	if (bPerformTrace)
	{
		FCollisionQueryParams Params(SCENE_QUERY_STAT(LyraContextEffects), false);
		Params.bReturnPhysicalMaterial = true;
		if (TraceProperties.bIgnoreActor && Owner) Params.AddIgnoredActor(Owner);
		bHit = World->LineTraceSingleByChannel(Hit, Position, Position + TraceProperties.EndTraceLocationOffset, TraceProperties.TraceChannel, Params);
	}
#if WITH_EDITOR
	if (World->WorldType == EWorldType::EditorPreview)
	{
		if (!bPreviewInEditor) return;
		if (auto* Library = Cast<ULyraContextEffectsLibrary>(PreviewProperties.PreviewContextEffectsLibrary.TryLoad()))
		{
			Library->LoadEffects();
			FGameplayTagContainer Contexts = PreviewProperties.PreviewContexts;
			if (PreviewProperties.bPreviewPhysicalSurfaceAsContext)
				if (const FGameplayTag* Tag = GetDefault<ULyraContextEffectsSettings>()->SurfaceTypeToContextMap.Find(PreviewProperties.PreviewPhysicalSurface)) Contexts.AddTag(*Tag);
			TArray<USoundBase*> Sounds;
			TArray<UNiagaraSystem*> Systems;
			Library->GetEffects(Effect, Contexts, Sounds, Systems);
			for (USoundBase* Sound : Sounds) UGameplayStatics::SpawnSoundAtLocation(World, Sound, Position, Rotation, AudioProperties.VolumeMultiplier, AudioProperties.PitchMultiplier);
			for (UNiagaraSystem* System : Systems) UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, System, Position, Rotation, VFXProperties.Scale);
		}
		return;
	}
#endif
	if (!IsValid(Owner)) return;
	LyraContextDispatch::Begin();
	TArray<UObject*> Receivers;
	if (Owner->Implements<ULyraContextEffectsInterface>()) Receivers.Add(Owner);
	for (UActorComponent* Component : Owner->GetComponents())
		if (IsValid(Component) && Component->Implements<ULyraContextEffectsInterface>()) Receivers.AddUnique(Component);
	for (UObject* Receiver : Receivers)
	{
		ILyraContextEffectsInterface::Execute_AnimMotionEffect(Receiver, SocketName, Effect,
			bAttached ? MeshComp : nullptr, bAttached ? LocationOffset : Position, bAttached ? RotationOffset : Rotation,
			Animation, bHit, Hit, FGameplayTagContainer(), VFXProperties.Scale, AudioProperties.VolumeMultiplier, AudioProperties.PitchMultiplier);
	}
	LyraContextDispatch::End();
}

#if WITH_EDITOR
void UAnimNotify_LyraContextEffects::ValidateAssociatedAssets()
{
	Super::ValidateAssociatedAssets();
}

void UAnimNotify_LyraContextEffects::SetParameters(FGameplayTag EffectIn, FVector LocationOffsetIn, FRotator RotationOffsetIn,
	FLyraContextEffectAnimNotifyVFXSettings VFXPropertiesIn, FLyraContextEffectAnimNotifyAudioSettings AudioPropertiesIn,
	bool bAttachedIn, FName SocketNameIn, bool bPerformTraceIn, FLyraContextEffectAnimNotifyTraceSettings TracePropertiesIn)
{
	Effect = EffectIn;
	LocationOffset = LocationOffsetIn;
	RotationOffset = RotationOffsetIn;
	VFXProperties = VFXPropertiesIn;
	AudioProperties = AudioPropertiesIn;
	bAttached = bAttachedIn;
	SocketName = SocketNameIn;
	bPerformTrace = bPerformTraceIn;
	TraceProperties = TracePropertiesIn;
}
#endif
