#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "LyraContextEffectsLibrary.h"
#include "LyraContextEffectsInterface.h"
#include "LyraContextEffectsSubsystem.h"
#include "Sound/SoundWave.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Engine/Engine.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLyraContextLibraryTest, "Lyra.ContextEffects.ExactMatchingAndReload", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLyraContextLibraryTest::RunTest(const FString&)
{
	auto Tag = [](const TCHAR* Name) { return FGameplayTag::RequestGameplayTag(Name); };
	const FGameplayTag Walk = Tag(TEXT("AnimEffect.Footstep.Walk"));
	const FGameplayTag Concrete = Tag(TEXT("SurfaceType.Concrete"));
	const FGameplayTag Glass = Tag(TEXT("SurfaceType.Glass"));
	ULyraContextEffectsLibrary* Library = NewObject<ULyraContextEffectsLibrary>();
	TestTrue(TEXT("Initially unloaded"), Library->GetContextEffectsLibraryLoadState() == EContextEffectsLibraryLoadState::Unloaded);
	USoundWave* Sound = NewObject<USoundWave>(GetTransientPackage(), TEXT("ContextTestSound"));
	FLyraContextEffects Entry;
	Entry.EffectTag = Walk;
	Entry.Context.AddTag(Concrete);
	Entry.Effects.Add(FSoftObjectPath(Sound));
	Library->ContextEffects.Add(Entry);
	Library->ContextEffects.Add(Entry);
	Entry.Context.Reset();
	Library->ContextEffects.Add(Entry);
	Entry.Context.AddTag(Glass);
	Entry.Effects = {FSoftObjectPath(Library)}; // wrong asset class must be skipped
	Library->ContextEffects.Add(Entry);
	TArray<USoundBase*> Sounds;
	TArray<UNiagaraSystem*> Niagara;
	Library->LoadEffects();
	TestTrue(TEXT("Loaded"), Library->GetContextEffectsLibraryLoadState() == EContextEffectsLibraryLoadState::Loaded);
	Library->GetEffects(Walk, FGameplayTagContainer(Concrete), Sounds, Niagara);
	TestEqual(TEXT("Both matching entries contribute"), Sounds.Num(), 2);
	Library->LoadEffects();
	Library->GetEffects(Walk, FGameplayTagContainer(Concrete), Sounds, Niagara);
	TestEqual(TEXT("Reload replaces, not appends"), Sounds.Num(), 2);
	FGameplayTagContainer Extra(Concrete); Extra.AddTag(Glass);
	Library->GetEffects(Walk, Extra, Sounds, Niagara);
	TestEqual(TEXT("Required context is exact subset"), Sounds.Num(), 2);
	Library->GetEffects(Walk, FGameplayTagContainer(), Sounds, Niagara);
	TestEqual(TEXT("Empty only matches empty"), Sounds.Num(), 1);
	Library->GetEffects(Walk, FGameplayTagContainer(Glass), Sounds, Niagara);
	TestEqual(TEXT("Wrong class and unmatched context produce empty output"), Sounds.Num(), 0);
	Library->GetEffects(Tag(TEXT("AnimEffect.Footstep")), FGameplayTagContainer(Concrete), Sounds, Niagara);
	TestEqual(TEXT("Parent event does not match"), Sounds.Num(), 0);
	Library->GetEffects(Walk, FGameplayTagContainer(Tag(TEXT("SurfaceType"))), Sounds, Niagara);
	TestEqual(TEXT("Parent context does not match"), Sounds.Num(), 0);
	Library->ContextEffects.Reset(); Library->LoadEffects();
	Library->GetEffects(Walk, Extra, Sounds, Niagara);
	TestTrue(TEXT("Clear removes stale loaded results"), Sounds.IsEmpty() && Niagara.IsEmpty());
	LyraContextDispatch::Begin();
	TestTrue(TEXT("First receiver visit"), LyraContextDispatch::Visit(Library));
	TestFalse(TEXT("Forwarded duplicate suppressed"), LyraContextDispatch::Visit(Library));
	LyraContextDispatch::Begin();
	TestTrue(TEXT("Nested event independent"), LyraContextDispatch::Visit(Library));
	LyraContextDispatch::End(); LyraContextDispatch::End();
	TestTrue(TEXT("Next direct event independent"), LyraContextDispatch::Visit(Library));
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLyraContextLifecycleTest, "Lyra.ContextEffects.ActorIsolationAndLifecycle", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLyraContextLifecycleTest::RunTest(const FString&)
{
	const auto Init = UWorld::InitializationValues().AllowAudioPlayback(false).CreatePhysicsScene(false).CreateNavigation(false).CreateAISystem(false);
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Init);
	auto* Subsystem = World->GetSubsystem<ULyraContextEffectsSubsystem>();
	if (!TestNotNull(TEXT("World owns a subsystem"), Subsystem)) { World->DestroyWorld(false); return false; }
	AActor* A = World->SpawnActor<AActor>();
	AActor* B = World->SpawnActor<AActor>();
	ULyraContextEffectsLibrary* First = NewObject<ULyraContextEffectsLibrary>(GetTransientPackage(), TEXT("ContextLibraryA"));
	ULyraContextEffectsLibrary* Second = NewObject<ULyraContextEffectsLibrary>(GetTransientPackage(), TEXT("ContextLibraryB"));
	Subsystem->LoadAndAddContextEffectsLibraries(A, {First});
	Subsystem->LoadAndAddContextEffectsLibraries(B, {Second});
	TestEqual(TEXT("Two actor registrations"), Subsystem->ActiveActorEffectsMap.Num(), 2);
	Subsystem->LoadAndAddContextEffectsLibraries(A, {First});
	TestEqual(TEXT("Repeat registration does not grow"), Subsystem->ActiveActorEffectsMap.Num(), 2);
	Subsystem->LoadAndAddContextEffectsLibraries(A, {Second});
	TestTrue(TEXT("Replace removes first library"), !Subsystem->ActiveActorEffectsMap[A]->LyraContextEffectsLibraries.Contains(First));
	Subsystem->LoadAndAddContextEffectsLibraries(A, {});
	TestFalse(TEXT("Clear removes A"), Subsystem->ActiveActorEffectsMap.Contains(A));
	TestTrue(TEXT("Clear A leaves B unchanged"), Subsystem->ActiveActorEffectsMap[B]->LyraContextEffectsLibraries.Contains(Second));
	FGameplayTag Out;
	TestTrue(TEXT("Concrete mapping exists"), Subsystem->GetContextFromSurfaceType(SurfaceType2, Out));
	TestEqual(TEXT("Concrete exact tag"), Out.ToString(), FString(TEXT("SurfaceType.Concrete")));
	TestFalse(TEXT("Unmapped surface"), Subsystem->GetContextFromSurfaceType(SurfaceType62, Out));
	TestFalse(TEXT("Failure clears prior output"), Out.IsValid());
	B->Destroy();
	TestEqual(TEXT("Destroyed actor unregisters even before BeginPlay"), Subsystem->ActiveActorEffectsMap.Num(), 0);
	Subsystem->LoadAndAddContextEffectsLibraries(A, {First});
	Subsystem->Deinitialize();
	TestEqual(TEXT("World deinitialization clears registration"), Subsystem->ActiveActorEffectsMap.Num(), 0);
	World->DestroyWorld(false);
	return true;
}
#endif
