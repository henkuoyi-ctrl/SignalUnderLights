#include "Feedback/SULSignalSheenActor.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Feedback/SULVisual.h"
#include "Engine/World.h"

ASULSignalSheenActor::ASULSignalSheenActor()
{
	PrimaryActorTick.bCanEverTick = true;
	Strip = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Strip"));
	SetRootComponent(Strip);
	Strip->SetStaticMesh(SULVisual::CubeMesh());
	Strip->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Strip->SetCastShadow(false);
}

void ASULSignalSheenActor::ApplySize()
{
	Strip->SetRelativeScale3D(FVector(Size.X / 100.f, Size.Y / 100.f, 0.012f));
}

void ASULSignalSheenActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplySize();
	MID = SULVisual::Paint(Strip, BaseColor, Roughness);
	UpdateEmissive(0.f);
}

void ASULSignalSheenActor::BeginPlay()
{
	Super::BeginPlay();
	ApplySize();
	MID = SULVisual::Paint(Strip, BaseColor, Roughness);
	if (USULWorldStateSubsystem* WS = GetWorld()->GetSubsystem<USULWorldStateSubsystem>())
	{
		WS->OnTrafficLightChanged.AddDynamic(this, &ASULSignalSheenActor::HandleLight);
		Light = WS->TrafficLight;
	}
	UpdateEmissive(0.f);
}

void ASULSignalSheenActor::HandleLight(ESULTrafficLight NewState)
{
	Light = NewState;
}

void ASULSignalSheenActor::UpdateEmissive(float Time)
{
	if (!MID) return;
	FLinearColor Signal(0.08f, 1.f, 0.45f);
	float Target = PeakStrength;
	if (Light == ESULTrafficLight::Red)
	{
		Signal = FLinearColor(1.f, 0.08f, 0.04f);
	}
	else if (Light == ESULTrafficLight::FlashingGreen)
	{
		// brief pulse so flashing reads on the wet curb
		Target = PeakStrength * (FMath::Frac(Time * 2.5f) < 0.5f ? 1.f : 0.15f);
	}
	CurrentStrength = FMath::FInterpTo(CurrentStrength, Target, GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.016f, 6.f);
	SULVisual::SetEmissive(MID, Signal, CurrentStrength);
}

void ASULSignalSheenActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Time = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	UpdateEmissive(Time);
}
