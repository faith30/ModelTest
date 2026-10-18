#include "LyraContextEffectsAuthoringLibrary.h"
#include "K2Node_DynamicCast.h"
#include "K2Node_CallFunction.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "AnimationModifier.h"
#include "Animation/AnimSequence.h"
#include "Feedback/ContextEffects/AnimNotify_LyraContextEffects.h"
#include "NiagaraSystem.h"
#include "Misc/AutomationTest.h"

TArray<FString> ULyraContextEffectsAuthoringLibrary::RunNativeTests()
{
	TArray<FString> Results;
#if WITH_DEV_AUTOMATION_TESTS
	for (const TCHAR* Name : {TEXT("FLyraContextLibraryTest"), TEXT("FLyraContextLifecycleTest")})
	{
		FAutomationTestFramework::Get().StartTestByName(Name, 0);
		FAutomationTestExecutionInfo Info;
		const bool bPassed = FAutomationTestFramework::Get().StopTest(Info);
		Results.Add(FString::Printf(TEXT("%s: %s errors=%d warnings=%d"), Name, bPassed && Info.bSuccessful ? TEXT("PASS") : TEXT("FAIL"), Info.GetErrorTotal(), Info.GetWarningTotal()));
		for (const FAutomationExecutionEntry& Entry : Info.GetEntries()) Results.Add(Entry.Event.Message);
	}
#else
	Results.Add(TEXT("FAIL: developer automation tests are disabled"));
#endif
	return Results;
}

UK2Node* ULyraContextEffectsAuthoringLibrary::AddFunctionCall(UEdGraph* Graph, const FString& FunctionPath)
{
	if (!Graph) return nullptr;
	UBlueprint* Blueprint = FBlueprintEditorUtils::FindBlueprintForGraphChecked(Graph);
	UFunction* Function = Blueprint->SkeletonGeneratedClass->FindFunctionByName(*FunctionPath);
	if (!Function) Function = Cast<UFunction>(FSoftObjectPath(FunctionPath).TryLoad());
	if (!Function) return nullptr;
	FGraphNodeCreator<UK2Node_CallFunction> Creator(*Graph);
	UK2Node_CallFunction* Node = Creator.CreateNode();
	Node->SetFromFunction(Function);
	Creator.Finalize();
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
	return Node;
}

UK2Node* ULyraContextEffectsAuthoringLibrary::AddDynamicCast(UEdGraph* Graph, UClass* TargetClass)
{
	if (!Graph || !TargetClass) return nullptr;
	FGraphNodeCreator<UK2Node_DynamicCast> Creator(*Graph);
	UK2Node_DynamicCast* Node = Creator.CreateNode();
	Node->TargetType = TargetClass;
	Creator.Finalize();
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(FBlueprintEditorUtils::FindBlueprintForGraphChecked(Graph));
	return Node;
}
void ULyraContextEffectsAuthoringLibrary::ApplyModifier(UAnimationModifier* Modifier, UAnimSequence* Sequence)
{
	if (Modifier && Sequence) Modifier->ApplyToAnimationSequence(Sequence);
}
TArray<FString> ULyraContextEffectsAuthoringLibrary::DescribeNotifyEvents(UAnimSequence* Sequence)
{
	TArray<FString> Result;
	if (Sequence) for (const FAnimNotifyEvent& Event : Sequence->Notifies)
	{
		if (const auto* Notify = Cast<UAnimNotify_LyraContextEffects>(Event.Notify))
			Result.Add(FString::Printf(TEXT("time=%.6f track=%d effect=%s socket=%s attached=%d trace=%d channel=%d end=%s ignoreOwner=%d"),
				Event.GetTime(), Event.TrackIndex, *Notify->Effect.ToString(), *Notify->SocketName.ToString(), Notify->bAttached,
				Notify->bPerformTrace, int32(Notify->TraceProperties.TraceChannel), *Notify->TraceProperties.EndTraceLocationOffset.ToString(), Notify->TraceProperties.bIgnoreActor));
	}
	return Result;
}
TArray<FString> ULyraContextEffectsAuthoringLibrary::DescribeNiagaraParameters(UNiagaraSystem* System)
{
	TArray<FString> Result;
	if (System) for (const FNiagaraVariableWithOffset& Var : System->GetExposedParameters().ReadParameterVariables())
		Result.Add(Var.GetName().ToString() + TEXT(": ") + Var.GetType().GetName());
	return Result;
}
