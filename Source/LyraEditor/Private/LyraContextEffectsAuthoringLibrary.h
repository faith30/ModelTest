#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "LyraContextEffectsAuthoringLibrary.generated.h"
class UEdGraph;
class UK2Node;
class UAnimationModifier;
class UAnimSequence;
class UNiagaraSystem;

// Generic native-editor operations missing from the scripting surface. No runtime effect logic.
UCLASS()
class ULyraContextEffectsAuthoringLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category="ContextEffects|Validation")
	static TArray<FString> RunNativeTests();
	UFUNCTION(BlueprintCallable, Category="ContextEffects|Authoring")
	static UK2Node* AddFunctionCall(UEdGraph* Graph, const FString& FunctionPath);
	UFUNCTION(BlueprintCallable, Category="ContextEffects|Authoring")
	static UK2Node* AddDynamicCast(UEdGraph* Graph, UClass* TargetClass);
	UFUNCTION(BlueprintCallable, Category="ContextEffects|Authoring")
	static void ApplyModifier(UAnimationModifier* Modifier, UAnimSequence* Sequence);
	UFUNCTION(BlueprintCallable, Category="ContextEffects|Authoring")
	static TArray<FString> DescribeNotifyEvents(UAnimSequence* Sequence);
	UFUNCTION(BlueprintCallable, Category="ContextEffects|Authoring")
	static TArray<FString> DescribeNiagaraParameters(UNiagaraSystem* System);
};
