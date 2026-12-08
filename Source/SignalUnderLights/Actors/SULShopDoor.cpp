#include "Actors/SULShopDoor.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Feedback/SULVisual.h"

#define LOCTEXT_NAMESPACE "SUL"

ASULShopDoor::ASULShopDoor()
{
	PrimaryActorTick.bCanEverTick = true;
	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	Slider = CreateDefaultSubobject<USceneComponent>(TEXT("Slider"));
	Slider->SetupAttachment(Root);

	auto Part = [this](const TCHAR* Name)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(Slider);
		C->SetStaticMesh(SULVisual::CubeMesh());
		return C;
	};
	FrameTop = Part(TEXT("FrameTop"));
	FrameLeft = Part(TEXT("FrameLeft"));
	FrameRight = Part(TEXT("FrameRight"));
	Glass = Part(TEXT("Glass"));
	PushBar = Part(TEXT("PushBar"));
	PushBar->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
}

void ASULShopDoor::Layout()
{
	const float F = 11.f; // frame width — whole-colour edge for looking-out framing
	// panel spans local Y [0, Width], Z [0, Height], thin along X
	FrameLeft->SetRelativeLocation(FVector(0.f, F * 0.5f, Height * 0.5f));
	FrameLeft->SetRelativeScale3D(FVector(0.05f, F / 100.f, Height / 100.f));
	FrameRight->SetRelativeLocation(FVector(0.f, Width - F * 0.5f, Height * 0.5f));
	FrameRight->SetRelativeScale3D(FVector(0.05f, F / 100.f, Height / 100.f));
	FrameTop->SetRelativeLocation(FVector(0.f, Width * 0.5f, Height - F * 0.5f));
	FrameTop->SetRelativeScale3D(FVector(0.05f, Width / 100.f, F / 100.f));
	Glass->SetRelativeLocation(FVector(0.f, Width * 0.5f, Height * 0.5f));
	Glass->SetRelativeScale3D(FVector(0.015f, (Width - 2 * F) / 100.f, (Height - F) / 100.f));
	PushBar->SetRelativeLocation(FVector(4.f, Width - 18.f, 105.f));
	PushBar->SetRelativeScale3D(FVector(0.03f, 0.03f, 0.5f));
	Slider->SetRelativeLocation(FVector(-6.f * OpenAlpha, -(Width - 12.f) * OpenAlpha, 0.f));
}

void ASULShopDoor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	BuildVisuals();
}

void ASULShopDoor::BeginPlay()
{
	Super::BeginPlay();
	BuildVisuals();
}

void ASULShopDoor::BuildVisuals()
{
	const FLinearColor Frame = SULVisual::Hex(TEXT("1A2228"));
	SULVisual::Paint(FrameTop, Frame, 0.6f);
	SULVisual::Paint(FrameLeft, Frame, 0.6f);
	SULVisual::Paint(FrameRight, Frame, 0.6f);
	SULVisual::Paint(PushBar, SULVisual::Hex(TEXT("B9B2A3")), 0.4f);
	if (UMaterialInterface* G = SULVisual::GlassMaterial())
	{
		Glass->SetMaterial(0, G);
	}
	OpenAlpha = bOpen ? 1.f : 0.f;
	Layout();
}

void ASULShopDoor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Target = bOpen ? 1.f : 0.f;
	if (!FMath::IsNearlyEqual(OpenAlpha, Target))
	{
		OpenAlpha = FMath::FInterpConstantTo(OpenAlpha, Target, DeltaSeconds, 1.6f);
		Layout();
	}
}

void ASULShopDoor::Interact_Implementation(AActor* InstigatorActor)
{
	bOpen = !bOpen;
}

FText ASULShopDoor::GetInteractPrompt_Implementation() const
{
	if (bOpen) return LOCTEXT("CloseDoor", "把门带上");
	const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0);
	const bool bInside = P && FVector::DotProduct(P->GetActorLocation() - GetActorLocation(), GetActorForwardVector()) < 0.f;
	return bInside ? LOCTEXT("ExitShop", "推门出去") : LOCTEXT("EnterShop", "推门进店");
}

#undef LOCTEXT_NAMESPACE
