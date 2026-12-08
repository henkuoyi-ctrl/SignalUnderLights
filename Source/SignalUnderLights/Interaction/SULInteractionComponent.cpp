#include "Interaction/SULInteractionComponent.h"
#include "Interaction/SULInteractable.h"
#include "GameFramework/Pawn.h"
#include "Engine/World.h"

USULInteractionComponent::USULInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void USULInteractionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	Focused = FindFocusInteractable();
}

AActor* USULInteractionComponent::FindFocusInteractable() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn) return nullptr;
	FVector Start; FRotator Rot;
	Pawn->GetActorEyesViewPoint(Start, Rot);
	if (const AController* C = Pawn->GetController())
	{
		Rot = C->GetControlRotation();
	}
	const FVector End = Start + Rot.Vector() * TraceDistance;
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SULInteract), false, Pawn);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		if (Hit.GetActor() && Hit.GetActor()->GetClass()->ImplementsInterface(USULInteractable::StaticClass()))
		{
			return Hit.GetActor();
		}
	}
	return nullptr;
}

FText USULInteractionComponent::GetFocusPrompt() const
{
	if (Focused)
	{
		return ISULInteractable::Execute_GetInteractPrompt(Focused);
	}
	return FText::GetEmpty();
}

void USULInteractionComponent::TryInteract()
{
	if (AActor* Target = FindFocusInteractable())
	{
		ISULInteractable::Execute_Interact(Target, GetOwner());
	}
}
