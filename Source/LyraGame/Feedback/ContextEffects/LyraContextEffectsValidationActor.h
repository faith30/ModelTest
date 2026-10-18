// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "LyraContextEffectsValidationActor.generated.h"

class ULyraContextEffectComponent;
class ULyraContextEffectsLibrary;
class USceneComponent;

/** Editor-facing harness used only by the Context Effects validation map. */
UCLASS(Blueprintable)
class LYRAGAME_API ALyraContextEffectsValidationActor : public AActor
{
	GENERATED_BODY()

public:
	ALyraContextEffectsValidationActor();
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="ContextFX")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="ContextFX")
	TObjectPtr<ULyraContextEffectComponent> ContextEffectComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="ContextFX")
	TSoftObjectPtr<ULyraContextEffectsLibrary> InitialLibrary;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="ContextFX")
	FGameplayTagContainer ValidationContexts;

	UFUNCTION(BlueprintCallable, CallInEditor, Category="ContextFX") void TriggerWalk();
	UFUNCTION(BlueprintCallable, CallInEditor, Category="ContextFX") void TriggerLand();
	UFUNCTION(BlueprintCallable, CallInEditor, Category="ContextFX") void UseDefaultLibrary();
	UFUNCTION(BlueprintCallable, CallInEditor, Category="ContextFX") void UseAlternateLibrary();
	UFUNCTION(BlueprintCallable, CallInEditor, Category="ContextFX") void ClearLibraries();
	UFUNCTION(BlueprintCallable, CallInEditor, Category="ContextFX") void ContextDefault();
	UFUNCTION(BlueprintCallable, CallInEditor, Category="ContextFX") void ContextConcrete();
	UFUNCTION(BlueprintCallable, CallInEditor, Category="ContextFX") void ContextGlass();

private:
	void Trigger(FName EffectTagName);
	void SelectLibrary(const TCHAR* Path);
	void SelectContext(FName ContextTagName);
};
