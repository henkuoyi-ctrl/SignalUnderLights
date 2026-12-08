#include "Actors/SULEndingTrigger.h"
#include "Components/BoxComponent.h"
#include "Character/SULCharacter.h"
#include "World/SULWorldStateSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

ASULEndingTrigger::ASULEndingTrigger()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.1f;
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	SetRootComponent(Box);
	Box->SetBoxExtent(FVector(200.f, 200.f, 120.f));
	Box->SetCollisionProfileName(TEXT("Trigger"));
	Box->SetGenerateOverlapEvents(true);
	SetHidden(true);
}

void ASULEndingTrigger::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	USULWorldStateSubsystem* WS = GetWorld()->GetSubsystem<USULWorldStateSubsystem>();
	ASULCharacter* C = Cast<ASULCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!WS || !C || WS->bEndingReached) return;

	if (!Box->IsOverlappingActor(C))
	{
		Inside = 0.f;
		return;
	}
	Inside += DeltaSeconds;
	switch (Condition)
	{
	case ESULEndingCondition::StayInShop:
		if (Inside >= StaySeconds) WS->ReachEnding(TEXT("Shop"));
		break;
	case ESULEndingCondition::CrossOnGreenWithUmbrella:
		if (WS->IsWalkSignal() && C->IsHoldingUmbrella()) WS->ReachEnding(TEXT("Cross"));
		break;
	}
}
