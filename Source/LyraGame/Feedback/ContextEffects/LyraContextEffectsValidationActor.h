#pragma once

#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "LyraContextEffectsInterface.h"
#include "LyraContextEffectsValidationActor.generated.h"

class USkeletalMeshComponent;
class ULyraContextEffectComponent;
class ULyraContextEffectsLibrary;
class UChildActorComponent;
class UAnimSequence;

// Small, reusable fixture for the dedicated validation map. All effect choices live in assets.
UCLASS(Blueprintable)
class LYRAGAME_API ALyraContextEffectsValidationActor : public AActor, public ILyraContextEffectsInterface
{
	GENERATED_BODY()
public:
	ALyraContextEffectsValidationActor();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<USkeletalMeshComponent> Mesh;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<ULyraContextEffectComponent> ContextEffects;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UChildActorComponent> Footsteps;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<ULyraContextEffectsLibrary> PrimaryLibrary;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<ULyraContextEffectsLibrary> AlternateLibrary;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bSecondCharacter = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UAnimSequence> WalkAnimation;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UAnimSequence> LandAnimation;
	UFUNCTION(BlueprintCallable, CallInEditor) void Walk();
	UFUNCTION(BlueprintCallable, CallInEditor) void Land();
	UFUNCTION(BlueprintCallable, CallInEditor) void ReplaceLibrary();
	UFUNCTION(BlueprintCallable, CallInEditor) void ClearLibrary();
	UFUNCTION(BlueprintCallable, CallInEditor) void RestoreLibrary();
	UFUNCTION(BlueprintCallable, CallInEditor) void ToggleContext();
	UFUNCTION(BlueprintCallable) void SelectSurface(int32 SurfaceIndex);
	virtual void AnimMotionEffect_Implementation(const FName Bone, const FGameplayTag MotionEffect, USceneComponent* StaticMeshComponent,
		const FVector LocationOffset, const FRotator RotationOffset, const UAnimSequenceBase* AnimationSequence,
		const bool bHitSuccess, const FHitResult HitResult, FGameplayTagContainer Contexts,
		FVector VFXScale, float AudioVolume, float AudioPitch) override;
protected:
	virtual void BeginPlay() override;
private:
	void SmokeStep();
	FTimerHandle SmokeTimer;
	int32 SmokeIndex = 0;
	void Trigger(bool bLand);
	bool bRightFoot = false;
	bool bExtraContext = false;
};
