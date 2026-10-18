#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "MessageProcessors/ElimChainProcessor.h"
#include "MessageProcessors/ElimStreakProcessor.h"
#include "MessageProcessors/AssistProcessor.h"
#include "Accolades/LyraAccoladeHostWidget.h"
#include "Messages/LyraVerbMessage.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/PlayerController.h"
#include "Engine/LocalPlayer.h"
#include "Engine/GameViewportClient.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Engine/GameInstance.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "TimerManager.h"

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
	// Regression exercise of the unchanged shared AssistProcessor.
	auto* Assist=NewObject<UAssistProcessor>(Owner);
	Assist->StartListening();
	TArray<FLyraVerbMessage> Assists;
	auto AssistListener=Router.RegisterListener<FLyraVerbMessage>(FGameplayTag::RequestGameplayTag(TEXT("Lyra.Assist.Message")),
		[&Assists](FGameplayTag,const FLyraVerbMessage& M) { Assists.Add(M); });
	Message.Instigator=A; Message.Target=V; Message.Magnitude=20;
	Router.BroadcastMessage(FGameplayTag::RequestGameplayTag(TEXT("Lyra.Damage.Message")),Message);
	Message.Instigator=B;
	Router.BroadcastMessage(FGameplayTag::RequestGameplayTag(TEXT("Lyra.Damage.Message")),Message);
	Router.BroadcastMessage(FGameplayTag::RequestGameplayTag(TEXT("Lyra.Elimination.Message")),Message);
	TestEqual(TEXT("public assist still emits once"),Assists.Num(),1);
	if(Assists.Num()) TestTrue(TEXT("public assist excludes killer"),Assists[0].Instigator==A);
	Router.BroadcastMessage(FGameplayTag::RequestGameplayTag(TEXT("Lyra.Elimination.Message")),Message);
	TestEqual(TEXT("public assist clears victim history"),Assists.Num(),1);
	AssistListener.Unregister();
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
	FPendingAccoladeEntry Missing; Missing.Sequence=4; Missing.AwardTag=Double; Host->Pending.Add(Missing);
	AddExpectedError(TEXT("row missing or acquisition failed"),EAutomationExpectedErrorFlags::Contains,1);
	Host->RowReady(4,1,nullptr);
	TestTrue(TEXT("missing row is terminal and skippable"),Host->Pending[0].bInvalid);
	FPendingAccoladeEntry InvalidDuration; InvalidDuration.Sequence=5; InvalidDuration.AwardTag=Triple; Host->Pending.Add(InvalidDuration);
	High.DisplayDuration=0;
	AddExpectedError(TEXT("invalid duration; using 2.5 seconds"),EAutomationExpectedErrorFlags::Contains,1);
	Host->RowReady(5,1,&High);
	TestEqual(TEXT("invalid duration recovers to finite default"),Host->Pending[1].Row.DisplayDuration,2.5f);
	TestFalse(TEXT("valid row following bad row remains usable"),Host->Pending[1].bInvalid);
	Host->Current.Sequence=3; Host->Current.Row=Low;
	Host->RowReady(5,1,&High);
	TestEqual(TEXT("higher pending replaces current lower"),Host->Current.Sequence,int64(0));
	Host->ResetPresentation();
	Host->bConstructed=false;
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAccoladePresentationTest, "Lyra.Accolades.AuthoredWidgetFallbackAndLifecycle", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAccoladePresentationTest::RunTest(const FString& Parameters)
{
	UGameInstance* GI=NewObject<UGameInstance>(GEngine); GI->InitializeStandalone();
	UWorld* World=GI->GetWorld();
	APlayerController* PC=World->SpawnActor<APlayerController>();
	UGameViewportClient* Viewport=NewObject<UGameViewportClient>(GEngine);
	Viewport->Init(*GEngine->GetWorldContextFromWorld(World),GI,false);
	ULocalPlayer* LP=NewObject<ULocalPlayer>(GEngine);
	LP->ViewportClient=Viewport;
	PC->Player=LP; LP->PlayerController=PC;
	World->AddController(PC);
	PC->PlayerState=World->SpawnActor<APlayerState>();
	UClass* HostClass=LoadClass<ULyraAccoladeHostWidget>(nullptr,TEXT("/ShooterCore/UserInterface/Notifications/Accolades/W_AccoladeHostWidget.W_AccoladeHostWidget_C"));
	ULyraAccoladeHostWidget* Host=CreateWidget<ULyraAccoladeHostWidget>(PC,HostClass);
	if(!TestNotNull(TEXT("authored host created"),Host)) return false;
	TSharedPtr<SWidget> SlateHost=Host->TakeWidget();
	TestTrue(TEXT("native construct registered host"),Host->bConstructed);
	FPendingAccoladeEntry Entry;
	Entry.Sequence=1; Entry.bRowReady=true; Entry.AwardTag=FGameplayTag::RequestGameplayTag(TEXT("Lyra.ShooterGame.Accolade.EliminationChain.2x"));
	Entry.Row.DisplayName=FText::FromString(TEXT("Text survives missing optional assets"));
	Entry.Row.DisplayDuration=1; Entry.Row.LocationTag=Host->LocationName;
	Host->Pending.Add(Entry);
	AddExpectedError(TEXT("optional icon/sound missing or timed out"),EAutomationExpectedErrorFlags::Contains,1);
	Host->Pump();
	UUserWidget* Toast=Host->Current.AllocatedWidget;
	TestNotNull(TEXT("authored BP Create Widget returns actual toast"),Toast);
	if(Toast)
	{
		auto* Text=Cast<UTextBlock>(Toast->GetWidgetFromName(TEXT("AccoladeName")));
		auto* Icon=Cast<UImage>(Toast->GetWidgetFromName(TEXT("AccoladeIcon")));
		TestTrue(TEXT("missing optional assets retain exact text"),Text && Text->GetText().EqualTo(Entry.Row.DisplayName));
		TestTrue(TEXT("missing icon collapsed"),Icon && Icon->GetVisibility()==ESlateVisibility::Collapsed);
	}
	Host->EndCurrent();
	TestTrue(TEXT("authored BP removal detaches toast"),!Toast || !Toast->GetParent());
	Entry.Sequence=2; Host->Pending.Add(Entry);
	Host->Pump();
	TestNotNull(TEXT("later valid entry still creates toast"),Host->Current.AllocatedWidget.Get());
	Host->NativeDestruct();
	TestFalse(TEXT("destruct stops host"),Host->bConstructed);
	TestEqual(TEXT("destruct clears queue"),Host->Pending.Num(),0);
	TestFalse(TEXT("destruct clears recurring timer"),World->GetTimerManager().IsTimerActive(Host->PumpTimer));
	Host->NativeConstruct();
	TestTrue(TEXT("reconstruct listens again"),Host->bConstructed);
	TestEqual(TEXT("reconstruct has no stale display"),Host->Current.Sequence,int64(0));
	Host->NativeDestruct();
	SlateHost.Reset();
	GI->Shutdown(); GEngine->DestroyWorldContext(World); World->DestroyWorld(false);
	return true;
}
#endif
