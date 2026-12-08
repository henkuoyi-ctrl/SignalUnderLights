#include "Feedback/SULPuddleActor.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Feedback/SULVisual.h"
#include "Engine/World.h"

ASULPuddleActor::ASULPuddleActor()
{
	PrimaryActorTick.bCanEverTick = true;
	Surface = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Surface"));
	SetRootComponent(Surface);
	Surface->SetStaticMesh(SULVisual::CylinderMesh());
	Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Surface->SetCastShadow(false);
}

void ASULPuddleActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Surface->SetRelativeScale3D(FVector(Size.X / 100.f, Size.Y / 100.f, 0.006f));
	MID = SULVisual::Paint(Surface, WaterColor, Roughness);
	UpdateEmissive();
}

void ASULPuddleActor::BeginPlay()
{
	Super::BeginPlay();
	MID = SULVisual::Paint(Surface, WaterColor, Roughness);
	if (USULWorldStateSubsystem* WS = GetWorld()->GetSubsystem<USULWorldStateSubsystem>())
	{
		WS->OnTrafficLightChanged.AddDynamic(this, &ASULPuddleActor::HandleLight);
		WS->OnRainChanged.AddDynamic(this, &ASULPuddleActor::HandleRain);
		Light = WS->TrafficLight;
		TargetGrow = WS->Rain == ESULRainLevel::Heavy ? HeavyRainGrow : 1.f;
	}
	UpdateEmissive();
}

void ASULPuddleActor::HandleLight(ESULTrafficLight NewState)
{
	Light = NewState;
	UpdateEmissive();
}

void ASULPuddleActor::HandleRain(ESULRainLevel NewLevel)
{
	TargetGrow = NewLevel == ESULRainLevel::Heavy ? HeavyRainGrow : 1.f;
}

void ASULPuddleActor::UpdateEmissive()
{
	if (!MID) return;
	// Soft wash, not a sticker: desaturate and cap the signal contribution.
	const FLinearColor Signal = Light == ESULTrafficLight::Red
		? FLinearColor(0.55f, 0.08f, 0.04f)
		: FLinearColor(0.10f, 0.45f, 0.28f);
	const float RainMul = TargetGrow > 1.05f ? 1.f : 0.55f;
	const FLinearColor Sum = ReflectColor * ReflectStrength + Signal * (SignalTint * 0.45f * RainMul);
	SULVisual::SetEmissive(MID, Sum, 1.f);
}

void ASULPuddleActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!FMath::IsNearlyEqual(Grow, TargetGrow))
	{
		Grow = FMath::FInterpTo(Grow, TargetGrow, DeltaSeconds, 0.4f);
		Surface->SetRelativeScale3D(FVector(Size.X / 100.f * Grow, Size.Y / 100.f * Grow, 0.006f));
	}
}
