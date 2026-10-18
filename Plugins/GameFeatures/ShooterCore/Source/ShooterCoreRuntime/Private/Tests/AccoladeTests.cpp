#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "MessageProcessors/ElimChainProcessor.h"
#include "MessageProcessors/ElimStreakProcessor.h"
#include "Accolades/LyraAccoladeHostWidget.h"
#include "Messages/LyraVerbMessage.h"
#include "GameFramework/PlayerState.h"
#include "Engine/GameInstance.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAccoladeRulesTest, "Lyra.Accolades.RulesAndIsolation", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAccoladeRulesTest::RunTest(const FString& Parameters)
{
	UGameInstance* GI = NewObject<UGameInstance>(GEngine);
	GI->InitializeStandalone();
	UWorld* World = GI->GetWorld();
	AActor* Owner = World->SpawnActor<AActor>();
	auto* A = World->SpawnActor<APlayerState>();
	auto* B = World->SpawnActor<APlayerState>();
	auto* V = World->SpawnActor<APlayerState>();
	UClass* ChainClass = LoadClass<UElimChainProcessor>(nullptr, TEXT("/ShooterCore/Accolades/B_ElimChainProcessor.B_ElimChainProcessor_C"));
	UClass* StreakClass = LoadClass<UElimStreakProcessor>(nullptr, TEXT("/ShooterCore/Accolades/B_ElimStreakProcessor.B_ElimStreakProcessor_C"));
	if (!TestNotNull(TEXT("configured chain BP"), ChainClass) || !TestNotNull(TEXT("configured streak BP"), StreakClass)) return false;
	auto* Chain = NewObject<UElimChainProcessor>(Owner, ChainClass);
	auto* Streak = NewObject<UElimStreakProcessor>(Owner, StreakClass);
	TArray<FLyraVerbMessage> Awards;
	auto& Router = UGameplayMessageSubsystem::Get(World);
	auto Listener = Router.RegisterListener<FLyraVerbMessage>(FGameplayTag::RequestGameplayTag(TEXT("Lyra.ShooterGame.Accolade")),
		[&Awards](FGameplayTag, const FLyraVerbMessage& Message) { Awards.Add(Message); }, EGameplayMessageMatch::PartialMatch);
	auto Kill = [&](APlayerState* Killer, APlayerState* Victim, double Time)
	{
		FLyraVerbMessage Message; Message.Instigator = Killer; Message.Target = Victim;
		Chain->ProcessAtTime(Message, Time); Streak->OnElimination(FGameplayTag(), Message);
	};
	auto Reset = [&]() { Chain->StopListening(); Streak->StopListening(); Awards.Empty(); };
	Kill(A,V,0); Kill(A,V,4); Kill(A,V,8); Kill(A,V,12);
	TestEqual(TEXT("sliding gap yields double/triple/quad"), Awards.Num(), 3);
	TestEqual(TEXT("four kills retained"), Chain->History.FindChecked(A).Count, 4);
	Reset(); Kill(A,V,0); Kill(A,V,4.5);
	TestEqual(TEXT("4.5 boundary inclusive"), Awards.Num(), 1);
	Kill(A,V,9.0001);
	TestEqual(TEXT("greater than 4.5 resets"), Chain->History.FindChecked(A).Count, 1);
	Reset();
	for (int32 N=0; N<20; ++N) Kill(A,V,N*5.0);
	TestEqual(TEXT("all four lifetime thresholds exactly once"), Awards.Num(), 4);
	for (int32 N=0; N<Awards.Num(); ++N) TestEqual(TEXT("threshold count"), Awards[N].Magnitude, double((N+1)*5));
	Kill(A,V,105);
	TestEqual(TEXT("no substitute for unconfigured 21"), Awards.Num(), 4);
	Reset(); for(int32 N=0; N<4; ++N) Kill(A,V,N*5.0);
	Kill(B,A,21); Kill(A,V,30);
	TestEqual(TEXT("death resets four kills"), Streak->History.FindChecked(A), 1);
	TestEqual(TEXT("no fifth reward after death"), Awards.Num(), 0);
	Kill(A,A,31);
	TestFalse(TEXT("suicide resets lifetime"), Streak->History.Contains(A));
	Kill(A,V,40); Kill(nullptr,A,41);
	TestFalse(TEXT("environment resets lifetime"), Streak->History.Contains(A));
	TestEqual(TEXT("suicide and environment never award"), Awards.Num(), 0);
	Reset(); Kill(A,V,0); Kill(B,V,1); Kill(A,V,2); Kill(B,V,3);
	TestEqual(TEXT("independent players double kills"), Awards.Num(), 2);
	TestTrue(TEXT("award A target"), Awards[0].Target == A);
	TestTrue(TEXT("award B target"), Awards[1].Target == B);
	Reset(); Kill(A,V,0); Kill(A,V,5); Kill(A,V,10); Kill(A,V,15); Kill(A,V,16);
	TestEqual(TEXT("one kill awards both categories"), Awards.Num(), 2);
	TestTrue(TEXT("chain first follows processor dispatch"), Awards[0].Verb.ToString().Contains(TEXT("EliminationChain")));
	TestTrue(TEXT("streak second"), Awards[1].Verb.ToString().Contains(TEXT("EliminationStreak")));
	Reset();
	Chain->StartListening(); Chain->StartListening(); Streak->StartListening(); Streak->StartListening();
	FLyraVerbMessage Message; Message.Instigator=A; Message.Target=V;
	Router.BroadcastMessage(FGameplayTag::RequestGameplayTag(TEXT("Lyra.Elimination.Message")),Message);
	Router.BroadcastMessage(FGameplayTag::RequestGameplayTag(TEXT("Lyra.Elimination.Message")),Message);
	TestEqual(TEXT("restart listening is idempotent"),Awards.Num(),1);
	Reset();
	Router.BroadcastMessage(FGameplayTag::RequestGameplayTag(TEXT("Lyra.Elimination.Message")),Message);
	TestEqual(TEXT("stop removes listeners"),Chain->History.Num(),0);
	Listener.Unregister();
	GI->Shutdown(); GEngine->DestroyWorldContext(World); World->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAccoladeQueueTest, "Lyra.Accolades.AsyncOrderAndReplacement", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAccoladeQueueTest::RunTest(const FString& Parameters)
{
	auto* Host=NewObject<ULyraAccoladeHostWidget>();
	Host->bConstructed=true;
	Host->LocationName=FGameplayTag::RequestGameplayTag(TEXT("HUD.Slot.TopAccolades"));
	const auto Double=FGameplayTag::RequestGameplayTag(TEXT("Lyra.ShooterGame.Accolade.EliminationChain.2x"));
	const auto Triple=FGameplayTag::RequestGameplayTag(TEXT("Lyra.ShooterGame.Accolade.EliminationChain.3x"));
	FLyraAccoladeDefinitionRow Low,High,Other;
	Low.DisplayName=FText::FromString(TEXT("double")); Low.LocationTag=Host->LocationName; Low.AccoladeTags.AddTag(Double);
	High=Low; High.DisplayName=FText::FromString(TEXT("triple")); High.AccoladeTags.Reset(); High.AccoladeTags.AddTag(Triple); High.CancelAccoladesWithTag.AddTag(Double);
	Other=Low; Other.AccoladeTags.Reset(); Other.AccoladeTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Lyra.ShooterGame.Accolade.EliminationStreak.5")));
	for(int64 Sequence=1;Sequence<=3;++Sequence) { FPendingAccoladeEntry Entry; Entry.Sequence=Sequence; Host->Pending.Add(Entry); }
	Host->RowReady(3,0,&High); Host->RowReady(2,0,&Other); Host->RowReady(1,0,&Low);
	TestTrue(TEXT("late low completion still suppressed"),Host->Pending[0].bInvalid);
	TestFalse(TEXT("other category retained"),Host->Pending[1].bInvalid);
	TestEqual(TEXT("other category keeps trigger order"),Host->Pending[1].Sequence,int64(2));
	TestFalse(TEXT("higher award retained"),Host->Pending[2].bInvalid);
	Host->RowReady(2,99,nullptr);
	TestFalse(TEXT("stale epoch ignored"),Host->Pending[1].bInvalid);
	Host->ResetPresentation();
	TestEqual(TEXT("reset drops pending entries"),Host->Pending.Num(),0);
	TestEqual(TEXT("reset invalidates callbacks"),Host->Generation,uint32(1));
	Host->bConstructed=false;
	return true;
}
#endif
