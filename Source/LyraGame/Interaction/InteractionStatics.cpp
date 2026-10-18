// Copyright Epic Games, Inc. All Rights Reserved.

#include "InteractionStatics.h"

#include "Components/PrimitiveComponent.h"
#include "Engine/OverlapResult.h"
#include "IInteractableTarget.h"
#include "UObject/ScriptInterface.h"
#include "GameFramework/Controller.h"
#include "Engine/World.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(InteractionStatics)

UInteractionStatics::UInteractionStatics()
	: Super(FObjectInitializer::Get())
{
}

AActor* UInteractionStatics::GetActorFromInteractableTarget(TScriptInterface<IInteractableTarget> InteractableTarget)
{
	UObject* Object = InteractableTarget.GetObject();
	if (!IsValid(Object)) return nullptr;
	if (AActor* Actor = Cast<AActor>(Object)) return Actor;
	if (UActorComponent* Component = Cast<UActorComponent>(Object)) return Component->GetOwner();
	return nullptr;
}

void UInteractionStatics::GetInteractableTargetsFromActor(AActor* Actor, TArray<TScriptInterface<IInteractableTarget>>& OutInteractableTargets)
{
	if (!IsValid(Actor)) return;
	if (IInteractableTarget* Target = Cast<IInteractableTarget>(Actor))
	{
		OutInteractableTargets.AddUnique(TScriptInterface<IInteractableTarget>(Actor));
	}
	TInlineComponentArray<UActorComponent*> Components(Actor);
	for (UActorComponent* Component : Components)
	{
		if (IsValid(Component) && Component->IsRegistered() && Cast<IInteractableTarget>(Component))
			OutInteractableTargets.AddUnique(TScriptInterface<IInteractableTarget>(Component));
	}
}

void UInteractionStatics::AppendInteractableTargetsFromOverlapResults(const TArray<FOverlapResult>& OverlapResults, TArray<TScriptInterface<IInteractableTarget>>& OutInteractableTargets)
{
	for (const FOverlapResult& Overlap : OverlapResults)
		GetInteractableTargetsFromActor(Overlap.GetActor(), OutInteractableTargets);
}

void UInteractionStatics::AppendInteractableTargetsFromHitResult(const FHitResult& HitResult, TArray<TScriptInterface<IInteractableTarget>>& OutInteractableTargets)
{
	GetInteractableTargetsFromActor(HitResult.GetActor(), OutInteractableTargets);
}

FHitResult UInteractionStatics::TraceInteraction(AActor* Avatar, AController* Controller, float Range)
{
	FHitResult Hit;
	if (!IsValid(Avatar) || !IsValid(Controller) || Range <= 0) return Hit;
	FVector Eye; FRotator Rotation;
	Controller->GetPlayerViewPoint(Eye, Rotation);
	const FVector Direction = Rotation.Vector();
	const FVector ToCenter = Avatar->GetActorLocation() - Eye;
	const float Along = FVector::DotProduct(ToCenter, Direction);
	const float Discriminant = FMath::Square(Range) - (ToCenter.SizeSquared() - FMath::Square(Along));
	if (Discriminant < 0) return Hit;
	const float Distance = Along + FMath::Sqrt(Discriminant);
	if (Distance <= 0) return Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(Interaction), false, Avatar);
	Avatar->GetWorld()->LineTraceSingleByChannel(Hit, Eye, Eye + Direction * Distance, ECC_Visibility, Params);
	if (!Hit.bBlockingHit || FVector::DistSquared(Avatar->GetActorLocation(), Hit.ImpactPoint) > FMath::Square(Range + 1)) return FHitResult();
	FVector PawnEye; FRotator PawnRotation;
	Avatar->GetActorEyesViewPoint(PawnEye, PawnRotation);
	FHitResult Obstruction;
	Avatar->GetWorld()->LineTraceSingleByChannel(Obstruction, PawnEye, Hit.ImpactPoint, ECC_Visibility, Params);
	if (Obstruction.bBlockingHit && Obstruction.GetActor() != Hit.GetActor()) return FHitResult();
	return Hit;
}
