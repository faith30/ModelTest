// Copyright Epic Games, Inc. All Rights Reserved.

#include "AnimNotify_LyraContextEffects.h"

#include "Feedback/ContextEffects/LyraContextEffectsInterface.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AnimNotify_LyraContextEffects)

UAnimNotify_LyraContextEffects::UAnimNotify_LyraContextEffects()
{
	bAttached = true;
	bPerformTrace = true;
	SocketName = NAME_None;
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
	return Effect.IsValid() ? Effect.ToString() : TEXT("Context Effect");
}

void UAnimNotify_LyraContextEffects::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);
	if (!IsValid(MeshComp)) return;
	AActor* Owner = MeshComp->GetOwner();
	UWorld* World = MeshComp->GetWorld();
	if (!IsValid(Owner) || !World) return;

	FHitResult Hit;
	bool bHit = false;
	if (bPerformTrace)
	{
		const FVector Start = MeshComp->GetSocketTransform(SocketName).TransformPosition(LocationOffset);
		FCollisionQueryParams Params(SCENE_QUERY_STAT(LyraContextEffect), false);
		Params.bReturnPhysicalMaterial = true;
		if (TraceProperties.bIgnoreActor) Params.AddIgnoredActor(Owner);
		bHit = World->LineTraceSingleByChannel(Hit, Start, Start + TraceProperties.EndTraceLocationOffset,
			TraceProperties.TraceChannel, Params);
	}

	USceneComponent* SpawnComponent = bAttached ? MeshComp : nullptr;
	TSet<UObject*> Receivers;
	if (Owner->GetClass()->ImplementsInterface(ULyraContextEffectsInterface::StaticClass()))
	{
		Receivers.Add(Owner);
	}
	TArray<UActorComponent*> InterfaceComponents;
	Owner->GetComponents(ULyraContextEffectsInterface::StaticClass(), InterfaceComponents);
	for (UActorComponent* Component : InterfaceComponents) Receivers.Add(Component);

	for (UObject* Receiver : Receivers)
	{
		ILyraContextEffectsInterface::Execute_AnimMotionEffect(Receiver, SocketName, Effect, SpawnComponent,
			LocationOffset, RotationOffset, Animation, bHit, Hit, FGameplayTagContainer(),
			VFXProperties.Scale, AudioProperties.VolumeMultiplier, AudioProperties.PitchMultiplier);
	}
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
