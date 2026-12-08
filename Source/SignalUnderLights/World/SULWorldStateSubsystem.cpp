#include "World/SULWorldStateSubsystem.h"
#include "Engine/World.h"

void USULWorldStateSubsystem::SetTrafficLight(ESULTrafficLight NewState)
{
	if (TrafficLight == NewState) return;
	TrafficLight = NewState;
	OnTrafficLightChanged.Broadcast(TrafficLight);
}

void USULWorldStateSubsystem::SetRain(ESULRainLevel NewLevel)
{
	if (Rain == NewLevel) return;
	Rain = NewLevel;
	OnRainChanged.Broadcast(Rain);
}

void USULWorldStateSubsystem::ReachEnding(FName Reason)
{
	if (bEndingReached) return;
	bEndingReached = true;
	EndingReason = Reason;
	EndingTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	OnEndingReached.Broadcast(Reason);
}
