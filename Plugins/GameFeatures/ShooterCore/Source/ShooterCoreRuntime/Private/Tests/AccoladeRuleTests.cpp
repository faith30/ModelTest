// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Accolades/AccoladeRuntimeLibrary.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAccoladeChainRuleTest,
	"ShooterCore.Accolades.ChainRule",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAccoladeChainRuleTest::RunTest(const FString& Parameters)
{
	int32 Count = 0;
	double Previous = -DBL_MAX;
	const double Times[] = { 0.0, 4.0, 8.0, 12.0 };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Times); ++Index)
	{
		Count = UAccoladeRuntimeLibrary::AdvanceEliminationChain(Count, Previous, Times[Index], 4.5f);
		Previous = Times[Index];
		TestEqual(FString::Printf(TEXT("Adjacent interval sample %d"), Index), Count, Index + 1);
	}

	TestEqual(TEXT("4.5 second boundary is inclusive"),
		UAccoladeRuntimeLibrary::AdvanceEliminationChain(1, 10.0, 14.5, 4.5f), 2);
	TestEqual(TEXT("Greater than 4.5 seconds resets"),
		UAccoladeRuntimeLibrary::AdvanceEliminationChain(3, 10.0, 14.5001, 4.5f), 1);
	return true;
}

#endif
