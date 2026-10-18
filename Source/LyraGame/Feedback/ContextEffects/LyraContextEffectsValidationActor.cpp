// Copyright Epic Games, Inc. All Rights Reserved.

#include "Feedback/ContextEffects/LyraContextEffectsValidationActor.h"

#include "Components/SceneComponent.h"
#include "Feedback/ContextEffects/LyraContextEffectComponent.h"
#include "Feedback/ContextEffects/LyraContextEffectsLibrary.h"
#include "Feedback/ContextEffects/LyraContextEffectsSubsystem.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraContextEffectsValidationActor)

ALyraContextEffectsValidationActor::ALyraContextEffectsValidationActor()
{
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);
	ContextEffectComponent = CreateDefaultSubobject<ULyraContextEffectComponent>(TEXT("ContextEffects"));
	InitialLibrary = TSoftObjectPtr<ULyraContextEffectsLibrary>(FSoftObjectPath(TEXT("/Game/ContextEffects/CFX_DefaultSkin.CFX_DefaultSkin")));
}

void ALyraContextEffectsValidationActor::BeginPlay()
{
	Super::BeginPlay();
	TSet<TSoftObjectPtr<ULyraContextEffectsLibrary>> Libraries;
	if (!InitialLibrary.IsNull()) Libraries.Add(InitialLibrary);
	ContextEffectComponent->UpdateLibraries(MoveTemp(Libraries));
	ContextEffectComponent->UpdateEffectContexts(ValidationContexts);
}

void ALyraContextEffectsValidationActor::Trigger(FName EffectTagName)
{
	const FGameplayTag Effect = ULyraContextEffectsSubsystem::ResolveContextEffectsTag(EffectTagName);
	ContextEffectComponent->AnimMotionEffect_Implementation(NAME_None, Effect, SceneRoot, FVector::ZeroVector,
		FRotator::ZeroRotator, nullptr, false, FHitResult(), ValidationContexts, FVector(1), 1, 1);
}

void ALyraContextEffectsValidationActor::TriggerWalk() { Trigger(TEXT("AnimEffect.Footstep.Walk")); }
void ALyraContextEffectsValidationActor::TriggerLand() { Trigger(TEXT("AnimEffect.Footstep.Land")); }
void ALyraContextEffectsValidationActor::UseDefaultLibrary() { SelectLibrary(TEXT("/Game/ContextEffects/CFX_DefaultSkin.CFX_DefaultSkin")); }
void ALyraContextEffectsValidationActor::UseAlternateLibrary() { SelectLibrary(TEXT("/Game/Benchmarks/ContextEffects/CFX_AlternateCharacter.CFX_AlternateCharacter")); }
void ALyraContextEffectsValidationActor::ClearLibraries() { ContextEffectComponent->UpdateLibraries({}); }
void ALyraContextEffectsValidationActor::ContextDefault() { SelectContext(TEXT("SurfaceType.Default")); }
void ALyraContextEffectsValidationActor::ContextConcrete() { SelectContext(TEXT("SurfaceType.Concrete")); }
void ALyraContextEffectsValidationActor::ContextGlass() { SelectContext(TEXT("SurfaceType.Glass")); }

void ALyraContextEffectsValidationActor::SelectLibrary(const TCHAR* Path)
{
	TSet<TSoftObjectPtr<ULyraContextEffectsLibrary>> Libraries;
	Libraries.Add(TSoftObjectPtr<ULyraContextEffectsLibrary>(FSoftObjectPath(Path)));
	ContextEffectComponent->UpdateLibraries(MoveTemp(Libraries));
}

void ALyraContextEffectsValidationActor::SelectContext(FName ContextTagName)
{
	ValidationContexts = ULyraContextEffectsSubsystem::ResolveContextEffectsTags({ContextTagName});
	ContextEffectComponent->UpdateEffectContexts(ValidationContexts);
}
