#include "Actors/SULShelfActor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Feedback/SULVisual.h"

static constexpr int32 SULProductColours = 6;

ASULShelfActor::ASULShelfActor()
{
	PrimaryActorTick.bCanEverTick = false;
	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Frame = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Frame"));
	Frame->SetupAttachment(Root);
	Frame->SetStaticMesh(SULVisual::CubeMesh());

	GlowBand = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("GlowBand"));
	GlowBand->SetupAttachment(Root);
	GlowBand->SetStaticMesh(SULVisual::CubeMesh());
	GlowBand->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	for (int32 i = 0; i < SULProductColours; ++i)
	{
		UInstancedStaticMeshComponent* P = CreateDefaultSubobject<UInstancedStaticMeshComponent>(*FString::Printf(TEXT("Products%d"), i));
		P->SetupAttachment(Root);
		P->SetStaticMesh(SULVisual::CubeMesh());
		P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Products.Add(P);
	}

	Palette = {
		SULVisual::Hex(TEXT("D9773F")), SULVisual::Hex(TEXT("F0C36A")), SULVisual::Hex(TEXT("EDE3CF")),
		SULVisual::Hex(TEXT("7FB3B0")), SULVisual::Hex(TEXT("B8423A")), SULVisual::Hex(TEXT("9C93C9"))
	};
}

void ASULShelfActor::AddBox(UInstancedStaticMeshComponent* ISM, const FVector& Center, const FVector& Extent)
{
	ISM->AddInstance(FTransform(FQuat::Identity, Center, Extent / 50.f));
}

void ASULShelfActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Build();
}

void ASULShelfActor::BeginPlay()
{
	Super::BeginPlay();
	Build();
}

void ASULShelfActor::Build()
{
	Frame->ClearInstances();
	GlowBand->ClearInstances();
	for (UInstancedStaticMeshComponent* P : Products) { P->ClearInstances(); }

	const float D = Size.X, W = Size.Y, H = Size.Z;
	const float T = 2.5f; // board thickness
	// back panel, two sides, boards
	AddBox(Frame, FVector(-D * 0.5f + T * 0.5f, 0.f, H * 0.5f), FVector(T, W, H) * 0.5f);
	AddBox(Frame, FVector(0.f, -W * 0.5f + T * 0.5f, H * 0.5f), FVector(D, T, H) * 0.5f);
	AddBox(Frame, FVector(0.f, W * 0.5f - T * 0.5f, H * 0.5f), FVector(D, T, H) * 0.5f);
	const float Step = (H - 10.f) / FMath::Max(1, Levels);
	FRandomStream R(Seed);
	for (int32 L = 0; L < Levels; ++L)
	{
		const float Z = 8.f + L * Step;
		AddBox(Frame, FVector(0.f, 0.f, Z), FVector(D, W - 2.f * T, T) * 0.5f);
		// products on this board
		float Y = -W * 0.5f + T + 2.f;
		const int32 Run = R.RandRange(0, SULProductColours - 1); // runs of one colour read like facings
		int32 Colour = Run;
		int32 RunLeft = R.RandRange(2, 5);
		while (true)
		{
			const float PW = R.FRandRange(8.f, 14.f);
			if (Y + PW > W * 0.5f - T - 2.f) break;
			const float PH = FMath::Min(Step - 6.f, R.FRandRange(14.f, 26.f));
			const float PD = R.FRandRange(D * 0.45f, D * 0.8f);
			AddBox(Products[Colour], FVector(D * 0.5f - PD * 0.5f - 2.f, Y + PW * 0.5f, Z + T * 0.5f + PH * 0.5f), FVector(PD, PW - 1.5f, PH) * 0.5f);
			Y += PW;
			if (--RunLeft <= 0)
			{
				Colour = R.RandRange(0, SULProductColours - 1);
				RunLeft = R.RandRange(2, 6);
			}
		}
	}
	AddBox(Frame, FVector(0.f, 0.f, H - T * 0.5f), FVector(D, W, T) * 0.5f);
	if (bGlowTop)
	{
		AddBox(GlowBand, FVector(D * 0.5f - 1.f, 0.f, H - 8.f), FVector(2.f, W - 4.f, 8.f) * 0.5f);
		AddBox(Frame, FVector(D * 0.5f + 1.f, 0.f, H + 12.f), FVector(4.f, W, 24.f) * 0.5f); // header board
	}

	SULVisual::Paint(Frame, FrameColor, 0.7f);
	SULVisual::Paint(GlowBand, GlowColor, 0.5f, GlowColor, GlowStrength);
	for (int32 i = 0; i < Products.Num(); ++i)
	{
		const FLinearColor C = Palette.IsValidIndex(i) ? Palette[i] : FLinearColor::Gray;
		SULVisual::Paint(Products[i], C, 0.7f, C, ProductGlow);
	}
}
