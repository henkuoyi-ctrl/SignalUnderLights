#include "Actors/SULTrafficLightActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "Feedback/SULVisual.h"

ASULTrafficLightActor::ASULTrafficLightActor()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	auto Part = [this](const TCHAR* Name, UStaticMesh* Mesh, FVector Loc, FVector Scale)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(Root);
		C->SetStaticMesh(Mesh);
		C->SetRelativeLocation(Loc);
		C->SetRelativeScale3D(Scale);
		return C;
	};
	// Actor forward (+X) is the side the lamps face.
	Pole       = Part(TEXT("Pole"),       SULVisual::CylinderMesh(), FVector(0.f, 0.f, 150.f), FVector(0.1f, 0.1f, 3.0f));
	LampHead   = Part(TEXT("LampHead"),   SULVisual::CubeMesh(),     FVector(8.f, 0.f, 262.f), FVector(0.22f, 0.34f, 0.76f));
	RedLamp    = Part(TEXT("RedLamp"),    SULVisual::CubeMesh(),     FVector(19.6f, 0.f, 280.f), FVector(0.01f, 0.26f, 0.28f));
	GreenLamp  = Part(TEXT("GreenLamp"),  SULVisual::CubeMesh(),     FVector(19.6f, 0.f, 244.f), FVector(0.01f, 0.26f, 0.28f));
	RedVisor   = Part(TEXT("RedVisor"),   SULVisual::CubeMesh(),     FVector(25.f, 0.f, 296.f), FVector(0.12f, 0.32f, 0.02f));
	GreenVisor = Part(TEXT("GreenVisor"), SULVisual::CubeMesh(),     FVector(25.f, 0.f, 260.f), FVector(0.12f, 0.32f, 0.02f));
	RedLamp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GreenLamp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RedLamp->SetCastShadow(false);
	GreenLamp->SetCastShadow(false);

	Spill = CreateDefaultSubobject<UPointLightComponent>(TEXT("Spill"));
	Spill->SetupAttachment(Root);
	Spill->SetRelativeLocation(FVector(60.f, 0.f, 230.f));
	Spill->SetAttenuationRadius(420.f);
	Spill->SetCastShadows(false);
	Spill->SetIntensityUnits(ELightUnits::Candelas);
	Spill->SetIntensity(SpillIntensity);
}

void ASULTrafficLightActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	BuildVisuals();
}

void ASULTrafficLightActor::BuildVisuals()
{
	const FLinearColor Metal = SULVisual::Hex(TEXT("2C343C"));
	SULVisual::Paint(Pole, Metal, 0.6f);
	SULVisual::Paint(LampHead, SULVisual::Hex(TEXT("1E2328")), 0.7f);
	SULVisual::Paint(RedVisor, SULVisual::Hex(TEXT("1E2328")), 0.7f);
	SULVisual::Paint(GreenVisor, SULVisual::Hex(TEXT("1E2328")), 0.7f);
	RedMID = SULVisual::Paint(RedLamp, FLinearColor(0.05f, 0.01f, 0.01f), 0.4f);
	GreenMID = SULVisual::Paint(GreenLamp, FLinearColor(0.01f, 0.05f, 0.03f), 0.4f);
	ApplyVisual(ESULTrafficLight::Red, 0.f);
}

void ASULTrafficLightActor::BeginPlay()
{
	Super::BeginPlay();
	BuildVisuals();
	Timer = StartOffsetSeconds;
	if (USULWorldStateSubsystem* WS = GetWorld()->GetSubsystem<USULWorldStateSubsystem>())
	{
		ApplyVisual(WS->TrafficLight, 0.f);
	}
}

void ASULTrafficLightActor::ForceState(bool bForce, ESULTrafficLight State)
{
	bForced = bForce;
	ForcedState = State;
}

void ASULTrafficLightActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Timer += DeltaSeconds;
	USULWorldStateSubsystem* WS = GetWorld()->GetSubsystem<USULWorldStateSubsystem>();
	if (!WS) return;

	if (bDrivesWorldState)
	{
		ESULTrafficLight Next = ForcedState;
		if (!bForced)
		{
			const float T = FMath::Fmod(Timer, CycleSeconds) / CycleSeconds;
			Next = T < 0.5f ? ESULTrafficLight::Red : (T < 0.82f ? ESULTrafficLight::Green : ESULTrafficLight::FlashingGreen);

			if (!bRainBumped && HeavyRainAfterSeconds > 0.f && Timer - StartOffsetSeconds > HeavyRainAfterSeconds)
			{
				bRainBumped = true;
				WS->SetRain(ESULRainLevel::Heavy);
			}
		}
		WS->SetTrafficLight(Next);
	}
	ApplyVisual(WS->TrafficLight, GetWorld()->GetTimeSeconds());
}

void ASULTrafficLightActor::ApplyVisual(ESULTrafficLight State, float Time)
{
	const bool bRed = State == ESULTrafficLight::Red;
	bool bGreen = State == ESULTrafficLight::Green;
	if (State == ESULTrafficLight::FlashingGreen)
	{
		bGreen = FMath::Fmod(Time * 2.f, 1.f) < 0.55f;
	}
	SULVisual::SetEmissive(RedMID, RedColor, bRed ? LampEmissive : 0.35f);
	SULVisual::SetEmissive(GreenMID, GreenColor, bGreen ? LampEmissive : 0.35f);
	if (Spill)
	{
		Spill->SetLightColor(bRed ? RedColor : GreenColor);
		Spill->SetIntensity((bRed || bGreen) ? SpillIntensity : SpillIntensity * 0.15f);
	}
}
