#include "Character/SULCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Interaction/SULInteractionComponent.h"
#include "Inventory/SULInventoryComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Feedback/SULVisual.h"

const FName ASULCharacter::UmbrellaId(TEXT("Umbrella"));

namespace
{
	struct FUmbrellaPose
	{
		FVector PivotLoc; FRotator PivotRot;
		FVector ShaftLoc; FVector ShaftScale;
		FVector CanopyLoc; FRotator CanopyRot; FVector CanopyScale;
	};

	// Camera space: X forward, Y right, Z up (cm). Closed: handle + top of the folded canopy low right.
	const FUmbrellaPose ClosedPose{
		FVector(46.f, 21.f, -17.f), FRotator(-12.f, 0.f, 8.f),
		FVector(0.f, 0.f, -10.f), FVector(0.014f, 0.014f, 0.2f),
		FVector(0.f, 0.f, -58.f), FRotator(180.f, 0.f, 0.f), FVector(0.12f, 0.12f, 0.72f)
	};
	// Open: shaft rises from the hand, canopy rim sits across the top of the frame.
	const FUmbrellaPose OpenPose{
		FVector(30.f, 22.f, -30.f), FRotator(4.f, 0.f, -6.f),
		FVector(0.f, 0.f, 52.f), FVector(0.014f, 0.014f, 1.05f),
		FVector(2.f, -4.f, 88.f), FRotator(0.f, 0.f, 6.f), FVector(2.45f, 2.45f, 0.28f)
	};
}

ASULCharacter::ASULCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	bUseControllerRotationYaw = true;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
	FirstPersonCamera->bUsePawnControlRotation = true;
	FirstPersonCamera->SetRelativeLocation(FVector(0.f, 0.f, 64.f));
	FirstPersonCamera->SetFieldOfView(80.f);

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->MaxWalkSpeed = 250.f;          // unhurried walk in the rain
	Move->MaxAcceleration = 1100.f;
	Move->BrakingDecelerationWalking = 1500.f;
	Move->GroundFriction = 7.f;
	Move->RotationRate = FRotator(0.f, 540.f, 0.f);

	Interaction = CreateDefaultSubobject<USULInteractionComponent>(TEXT("Interaction"));
	Inventory = CreateDefaultSubobject<USULInventoryComponent>(TEXT("Inventory"));

	UmbrellaPivot = CreateDefaultSubobject<USceneComponent>(TEXT("UmbrellaPivot"));
	UmbrellaPivot->SetupAttachment(FirstPersonCamera);

	auto MakePart = [this](const TCHAR* Name, UStaticMesh* InMesh)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(UmbrellaPivot);
		C->SetStaticMesh(InMesh);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->SetHiddenInGame(true);
		return C;
	};
	UmbrellaHandle = MakePart(TEXT("UmbrellaHandle"), SULVisual::SphereMesh());
	UmbrellaHandle->SetRelativeScale3D(FVector(0.05f, 0.05f, 0.07f));
	UmbrellaShaft = MakePart(TEXT("UmbrellaShaft"), SULVisual::CylinderMesh());
	UmbrellaCanopy = MakePart(TEXT("UmbrellaCanopy"), SULVisual::ConeMesh());
}

void ASULCharacter::BeginPlay()
{
	Super::BeginPlay();
	SULVisual::Paint(UmbrellaCanopy, UmbrellaColor, 0.7f, UmbrellaColor, 0.12f);
	SULVisual::Paint(UmbrellaHandle, SULVisual::Hex(TEXT("3A2A20")), 0.6f);
	SULVisual::Paint(UmbrellaShaft, SULVisual::Hex(TEXT("2A2E33")), 0.5f);
	ApplyUmbrellaPose(0.f);
}

bool ASULCharacter::IsHoldingUmbrella() const
{
	return Inventory && Inventory->IsHolding(UmbrellaId);
}

void ASULCharacter::ToggleUmbrella()
{
	if (!IsHoldingUmbrella())
	{
		return;
	}
	bUmbrellaOpen = !bUmbrellaOpen;
}

void ASULCharacter::SetUmbrellaOpen(bool bOpen, bool bSnap)
{
	bUmbrellaOpen = bOpen && IsHoldingUmbrella();
	if (bSnap)
	{
		UmbrellaAlpha = bUmbrellaOpen ? 1.f : 0.f;
		ApplyUmbrellaPose(UmbrellaAlpha);
	}
}

void ASULCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const bool bHolding = IsHoldingUmbrella();
	if (!bHolding)
	{
		bUmbrellaOpen = false;
	}
	UmbrellaHandle->SetHiddenInGame(!bHolding);
	UmbrellaShaft->SetHiddenInGame(!bHolding);
	UmbrellaCanopy->SetHiddenInGame(!bHolding);

	const float Target = bUmbrellaOpen ? 1.f : 0.f;
	if (!FMath::IsNearlyEqual(UmbrellaAlpha, Target))
	{
		UmbrellaAlpha = FMath::FInterpConstantTo(UmbrellaAlpha, Target, DeltaSeconds, UmbrellaAnimSpeed);
		ApplyUmbrellaPose(UmbrellaAlpha);
	}
}

void ASULCharacter::ApplyUmbrellaPose(float Alpha)
{
	const float A = FMath::SmoothStep(0.f, 1.f, Alpha);
	const FUmbrellaPose& C = ClosedPose;
	const FUmbrellaPose& O = OpenPose;

	UmbrellaPivot->SetRelativeLocationAndRotation(FMath::Lerp(C.PivotLoc, O.PivotLoc, A),
		FQuat::Slerp(C.PivotRot.Quaternion(), O.PivotRot.Quaternion(), A));
	UmbrellaShaft->SetRelativeLocation(FMath::Lerp(C.ShaftLoc, O.ShaftLoc, A));
	UmbrellaShaft->SetRelativeScale3D(FMath::Lerp(C.ShaftScale, O.ShaftScale, A));
	UmbrellaCanopy->SetRelativeLocationAndRotation(FMath::Lerp(C.CanopyLoc, O.CanopyLoc, A),
		FQuat::Slerp(C.CanopyRot.Quaternion(), O.CanopyRot.Quaternion(), A));
	UmbrellaCanopy->SetRelativeScale3D(FMath::Lerp(C.CanopyScale, O.CanopyScale, A));
}
