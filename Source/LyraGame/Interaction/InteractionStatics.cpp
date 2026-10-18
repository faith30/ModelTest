// Copyright Epic Games, Inc. All Rights Reserved.

#include "InteractionStatics.h"

#include "Components/PrimitiveComponent.h"
#include "Engine/OverlapResult.h"
#include "IInteractableTarget.h"
#include "UObject/ScriptInterface.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(InteractionStatics)

UInteractionStatics::UInteractionStatics()
	: Super(FObjectInitializer::Get())
{
}

AActor* UInteractionStatics::GetActorFromInteractableTarget(
	TScriptInterface<IInteractableTarget> InteractableTarget)
{
	UObject* Object = InteractableTarget.GetObject();
	if (AActor* Actor = Cast<AActor>(Object))
	{
		return Actor;
	}
	if (const UActorComponent* Component = Cast<UActorComponent>(Object))
	{
		return Component->GetOwner();
	}
	return nullptr;
}

void UInteractionStatics::GetInteractableTargetsFromActor(
	AActor* Actor,
	TArray<TScriptInterface<IInteractableTarget>>& OutInteractableTargets)
{
	if (!IsValid(Actor))
	{
		return;
	}

	auto AddObject = [&OutInteractableTargets](UObject* Object) {
		if (IsValid(Object) && Object->GetClass()->ImplementsInterface(
								   UInteractableTarget::StaticClass()))
		{
			TScriptInterface<IInteractableTarget> Target;
			Target.SetObject(Object);
			Target.SetInterface(Cast<IInteractableTarget>(Object));
			OutInteractableTargets.AddUnique(Target);
		}
	};

	AddObject(Actor);
	TArray<UActorComponent*> Components;
	Actor->GetComponents(Components);
	for (UActorComponent* Component : Components)
	{
		AddObject(Component);
	}
}

void UInteractionStatics::AppendInteractableTargetsFromOverlapResults(
	const TArray<FOverlapResult>& OverlapResults,
	TArray<TScriptInterface<IInteractableTarget>>& OutInteractableTargets)
{
	for (const FOverlapResult& Overlap : OverlapResults)
	{
		if (UPrimitiveComponent* Component = Overlap.Component.Get())
		{
			if (Component->GetClass()->ImplementsInterface(
					UInteractableTarget::StaticClass()))
			{
				TScriptInterface<IInteractableTarget> Target;
				Target.SetObject(Component);
				Target.SetInterface(Cast<IInteractableTarget>(Component));
				OutInteractableTargets.AddUnique(Target);
			}
		}
		GetInteractableTargetsFromActor(Overlap.GetActor(), OutInteractableTargets);
	}
}

void UInteractionStatics::AppendInteractableTargetsFromHitResult(
	const FHitResult& HitResult,
	TArray<TScriptInterface<IInteractableTarget>>& OutInteractableTargets)
{
	if (UPrimitiveComponent* Component = HitResult.GetComponent())
	{
		if (Component->GetClass()->ImplementsInterface(
				UInteractableTarget::StaticClass()))
		{
			TScriptInterface<IInteractableTarget> Target;
			Target.SetObject(Component);
			Target.SetInterface(Cast<IInteractableTarget>(Component));
			OutInteractableTargets.AddUnique(Target);
		}
	}
	GetInteractableTargetsFromActor(HitResult.GetActor(), OutInteractableTargets);
}
