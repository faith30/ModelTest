#include "LyraContextEffectsValidationActor.h"
#include "AnimNotify_LyraContextEffects.h"
#include "LyraContextEffectComponent.h"
#include "LyraContextEffectsLibrary.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/ChildActorComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Animation/AnimSequence.h"
#include "TimerManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

ALyraContextEffectsValidationActor::ALyraContextEffectsValidationActor()
{
	PrimaryActorTick.bCanEverTick = false;
	Mesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	ContextEffects = CreateDefaultSubobject<ULyraContextEffectComponent>(TEXT("ContextEffects"));
	Footsteps = CreateDefaultSubobject<UChildActorComponent>(TEXT("Footsteps"));
	Footsteps->SetupAttachment(Mesh);
}
void ALyraContextEffectsValidationActor::BeginPlay()
{
	Super::BeginPlay();
	RestoreLibrary();
	EnableInput(GetWorld()->GetFirstPlayerController());
	if (GetWorld()->WorldType == EWorldType::Game && FParse::Param(FCommandLine::Get(), TEXT("ContextEffectsSmoke")))
		GetWorldTimerManager().SetTimer(SmokeTimer, this, &ThisClass::SmokeStep, 1.0f, true, 2.0f);
}

void ALyraContextEffectsValidationActor::SmokeStep()
{
	const int32 Step = SmokeIndex++;
	if (Step < 12)
	{
		SelectSurface(Step / 4);
		if ((Step % 4) == 0) Walk();
		if ((Step % 4) == 2) Land();
	}
	else if (Step == 12 && !bSecondCharacter) ReplaceLibrary();
	else if (Step == 13) Walk();
	else if (Step == 15 && !bSecondCharacter) ClearLibrary();
	else if (Step == 16) Land();
	else if (Step == 18 && !bSecondCharacter) { RestoreLibrary(); SelectSurface(1); ToggleContext(); }
	else if (Step == 19) Walk();
	else if (Step == 21 && !bSecondCharacter) ToggleContext();
	else if (Step == 22) Walk();
	else if (Step == 24)
	{
		GetWorldTimerManager().ClearTimer(SmokeTimer);
		UE_LOG(LogTemp, Display, TEXT("ContextValidation smoke sequence complete: %s"), *GetName());
		if (!bSecondCharacter) if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) PC->ConsoleCommand(TEXT("quit"));
	}
}
void ALyraContextEffectsValidationActor::Trigger(bool bLand)
{
	if (UAnimSequence* Sequence = (bLand ? LandAnimation : WalkAnimation).LoadSynchronous())
	{
		Mesh->PlayAnimation(Sequence, false);
		UE_LOG(LogTemp, Display, TEXT("ContextValidation %s: play %s"), *GetName(), *Sequence->GetName());
		return;
	}
	UAnimNotify_LyraContextEffects* Notify = NewObject<UAnimNotify_LyraContextEffects>(this);
	Notify->Effect = FGameplayTag::RequestGameplayTag(bLand ? TEXT("AnimEffect.Footstep.Land") : TEXT("AnimEffect.Footstep.Walk"));
	Notify->SocketName = bRightFoot ? TEXT("foot_r") : TEXT("foot_l");
	Notify->bAttached = false;
	Notify->LocationOffset = FVector(0, 0, 15);
	Notify->TraceProperties.EndTraceLocationOffset = FVector(0, 0, -150);
	Notify->AudioProperties.VolumeMultiplier = bLand ? 1.0f : 0.7f;
	Notify->VFXProperties.Scale = FVector(bLand ? 1.5f : 1.0f);
	Notify->Notify(Mesh, nullptr, FAnimNotifyEventReference());
	UE_LOG(LogTemp, Display, TEXT("ContextValidation %s: %s socket=%s location=%s"), *GetName(), *Notify->Effect.ToString(), *Notify->SocketName.ToString(), *GetActorLocation().ToString());
	bRightFoot = !bRightFoot;
}
void ALyraContextEffectsValidationActor::Walk() { Trigger(false); }
void ALyraContextEffectsValidationActor::Land() { Trigger(true); }
void ALyraContextEffectsValidationActor::ReplaceLibrary() { ContextEffects->UpdateLibraries({AlternateLibrary}); }
void ALyraContextEffectsValidationActor::ClearLibrary() { ContextEffects->UpdateLibraries({}); }
void ALyraContextEffectsValidationActor::RestoreLibrary() { ContextEffects->UpdateLibraries({PrimaryLibrary}); }
void ALyraContextEffectsValidationActor::ToggleContext()
{
	bExtraContext = !bExtraContext;
	FGameplayTagContainer ValidationContexts;
	if (bExtraContext) ValidationContexts.AddTag(FGameplayTag::RequestGameplayTag(TEXT("SurfaceType.Character")));
	ContextEffects->UpdateEffectContexts(ValidationContexts);
}
void ALyraContextEffectsValidationActor::SelectSurface(int32 SurfaceIndex)
{
	SetActorLocation(FVector(FMath::Clamp(SurfaceIndex, 0, 2) * 400.0, bSecondCharacter ? 120.0 : -120.0, 25.0));
}

void ALyraContextEffectsValidationActor::AnimMotionEffect_Implementation(const FName Bone, const FGameplayTag MotionEffect,
	USceneComponent* StaticMeshComponent, const FVector LocationOffset, const FRotator RotationOffset,
	const UAnimSequenceBase* AnimationSequence, const bool bHitSuccess, const FHitResult HitResult,
	FGameplayTagContainer Contexts, FVector VFXScale, float AudioVolume, float AudioPitch)
{
	// Deliberately forward to our component: notify also discovers it, exercising duplicate suppression.
	ILyraContextEffectsInterface::Execute_AnimMotionEffect(ContextEffects, Bone, MotionEffect, StaticMeshComponent,
		LocationOffset, RotationOffset, AnimationSequence, bHitSuccess, HitResult, Contexts, VFXScale, AudioVolume, AudioPitch);
	if (AActor* Visual = Footsteps->GetChildActor(); Visual && Visual->Implements<ULyraContextEffectsInterface>())
		ILyraContextEffectsInterface::Execute_AnimMotionEffect(Visual, Bone, MotionEffect, StaticMeshComponent,
			LocationOffset, RotationOffset, AnimationSequence, bHitSuccess, HitResult, Contexts, VFXScale, AudioVolume, AudioPitch);
}

