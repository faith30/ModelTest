#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Components/BoxComponent.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "Interaction/InteractionStatics.h"
#include "Interaction/LyraInteractableComponent.h"
#include "Interaction/InteractionQuery.h"
#include "Inventory/LyraInventoryManagerComponent.h"
#include "Inventory/LyraInventoryItemDefinition.h"
#include "Inventory/LyraInventoryItemInstance.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FExplorerInteractionTest, "Lyra.Explorer.Interaction.AuthorityAndTargets", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FExplorerInteractionTest::RunTest(const FString& Parameters)
{
 UClass* ItemClass = LoadClass<ULyraInventoryItemDefinition>(nullptr, TEXT("/ShooterExplorer/Items/TestID_Rock.TestID_Rock_C"));
 UClass* CollectClass = LoadClass<UGameplayAbility>(nullptr, TEXT("/ShooterExplorer/Interact/GA_Interaction_Collect.GA_Interaction_Collect_C"));
 UClass* ActorClass = LoadClass<AActor>(nullptr, TEXT("/ShooterExplorer/Items/B_InteractableRock.B_InteractableRock_C"));
 if (!TestNotNull(TEXT("Persisted item definition"), ItemClass) || !TestNotNull(TEXT("Persisted collect ability"), CollectClass) || !TestNotNull(TEXT("Persisted actor target"), ActorClass)) return false;
 UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
 GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
 auto MakeBody = [World](AActor* Actor, FVector Location)
 {
  auto* Body = NewObject<UBoxComponent>(Actor);
  Body->SetBoxExtent(FVector(45));
  Actor->SetRootComponent(Body);
  Body->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
  Body->SetCollisionResponseToAllChannels(ECR_Block);
  Body->RegisterComponent();
  Actor->SetActorLocation(Location);
  return Body;
 };
 auto* PC = World->SpawnActor<APlayerController>();
 auto* OtherPC = World->SpawnActor<APlayerController>();
 auto* Pawn = World->SpawnActor<APawn>();
 MakeBody(Pawn, FVector::ZeroVector);
 PC->Possess(Pawn);
 PC->SetControlRotation(FRotator::ZeroRotator);
 auto* Inventory = NewObject<ULyraInventoryManagerComponent>(PC);Inventory->RegisterComponent();
 auto* OtherInventory = NewObject<ULyraInventoryManagerComponent>(OtherPC);OtherInventory->RegisterComponent();
 auto MakeTarget = [&]()
 {
  auto* Actor = World->SpawnActor<AActor>();MakeBody(Actor, FVector(300,0,35));
  auto* Component = NewObject<ULyraInteractableComponent>(Actor);Component->RegisterComponent();
  Component->Option.InteractionAbilityToGrant = CollectClass;
  FPickupTemplate Template;Template.ItemDef=ItemClass;Template.StackCount=1;Component->Inventory.Templates.Add(Template);
  return Component;
 };
 auto* Target = MakeTarget();
 TArray<TScriptInterface<IInteractableTarget>> Found;
 UInteractionStatics::GetInteractableTargetsFromActor(Target->GetOwner(),Found);
 TestEqual(TEXT("ActorComponent target discovered once"),Found.Num(),1);
 TestEqual(TEXT("Component resolves owner"),UInteractionStatics::GetActorFromInteractableTarget(Found[0]),Target->GetOwner());
 TestEqual(TEXT("Visible in-range target"),UInteractionStatics::TraceInteraction(Pawn,PC,500).GetActor(),Target->GetOwner());
 TestNull(TEXT("Out of range target rejected"),UInteractionStatics::TraceInteraction(Pawn,PC,100).GetActor());
 auto* Blocker=World->SpawnActor<AActor>();MakeBody(Blocker,FVector(150,0,35));
 Found.Reset();UInteractionStatics::AppendInteractableTargetsFromHitResult(UInteractionStatics::TraceInteraction(Pawn,PC,500),Found);
 TestTrue(TEXT("Wall hides interaction"),Found.IsEmpty());Blocker->Destroy();
 PC->SetControlRotation(FRotator(0,180,0));
 TestNull(TEXT("Looking away rejects target"),UInteractionStatics::TraceInteraction(Pawn,PC,500).GetActor());PC->SetControlRotation(FRotator::ZeroRotator);
 auto Pickup=UPickupableStatics::GetFirstPickupableFromActor(Target->GetOwner());
 TestEqual(TEXT("Pickup component discovered"),Pickup.GetObject(),static_cast<UObject*>(Target));
 TestTrue(TEXT("First authority claim succeeds"),UPickupableStatics::TryAddPickupToInventory(Inventory,Pickup));
 TestFalse(TEXT("Competing second claim fails"),UPickupableStatics::TryAddPickupToInventory(OtherInventory,Pickup));
 TestEqual(TEXT("Winner receives exactly one"),Inventory->GetAllItems().Num(),1);
 TestEqual(TEXT("Other inventory remains empty"),OtherInventory->GetAllItems().Num(),0);
 TestEqual(TEXT("Definition retained"),Inventory->GetAllItems()[0]->GetItemDef().Get(),ItemClass);
 Target=MakeTarget();Target->Inventory.Templates[0].StackCount=2;
 TestFalse(TEXT("Unsupported stack rejected without hiding"),UPickupableStatics::TryAddPickupToInventory(Inventory,UPickupableStatics::GetFirstPickupableFromActor(Target->GetOwner())));
 TestFalse(TEXT("Failed pickup remains in world"),Target->GetOwner()->IsActorBeingDestroyed());
 Target->Inventory.Templates[0].StackCount=1;
 auto* ASC=NewObject<ULyraAbilitySystemComponent>(Target->GetOwner());ASC->RegisterComponent();ASC->InitAbilityActorInfo(Target->GetOwner(),Target->GetOwner());
 Target->TargetAbilityClass=CollectClass;
 FInteractionQuery Query;Query.RequestingAvatar=Pawn;Query.RequestingController=PC;
 TArray<FInteractionOption> Options;FInteractionOptionBuilder Builder(TScriptInterface<IInteractableTarget>(Target),Options);
 Target->GatherInteractionOptions(Query,Builder);TestTrue(TEXT("Missing target ability safely rejected"),Options.IsEmpty());
 auto Handle=ASC->GiveAbility(FGameplayAbilitySpec(CollectClass,1));Target->GatherInteractionOptions(Query,Builder);
 TestEqual(TEXT("Existing target ASC option"),Options.Num(),1);
 if (!Options.IsEmpty())
 {
  TestTrue(TEXT("Existing handle retained"),Options[0].TargetInteractionAbilityHandle==Handle);
  FGameplayEventData Event;Event.Instigator=Pawn;Event.Target=Target->GetOwner();Event.EventTag=FGameplayTag::RequestGameplayTag(TEXT("Ability.Interaction.Activate"));
  Target->EventMagnitude=42;Target->CustomizeInteractionEventData(Event.EventTag,Event);
  TestEqual(TEXT("Target custom magnitude"),Event.EventMagnitude,42.f);TestEqual(TEXT("Target custom object"),Event.OptionalObject.Get(),static_cast<const UObject*>(Target));
  TestTrue(TEXT("Target-owned ability receives event"),ASC->TriggerAbilityFromGameplayEvent(Handle,ASC->AbilityActorInfo.Get(),Event.EventTag,&Event,*ASC));
  TestEqual(TEXT("Target ability delivers to instigator inventory"),Inventory->GetAllItems().Num(),2);
 }
 auto* ActorTarget=World->SpawnActor<AActor>(ActorClass,FVector(800,0,0),FRotator::ZeroRotator);
 Found.Reset();UInteractionStatics::GetInteractableTargetsFromActor(ActorTarget,Found);TestTrue(TEXT("Persisted Actor interface target discovered"),Found.Num()>0);
 TestTrue(TEXT("Actor pickup configuration delivers"),UPickupableStatics::TryAddPickupToInventory(Inventory,UPickupableStatics::GetFirstPickupableFromActor(ActorTarget)));
 TestEqual(TEXT("Actor template count"),Inventory->GetAllItems().Num(),3);
 TestNull(TEXT("Null interface safe"),UInteractionStatics::GetActorFromInteractableTarget({}));
 GEngine->DestroyWorldContext(World);World->DestroyWorld(false);
 return true;
}
#endif

