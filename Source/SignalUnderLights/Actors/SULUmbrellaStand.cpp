#include "Actors/SULUmbrellaStand.h"
#include "Character/SULCharacter.h"
#include "Inventory/SULInventoryComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Feedback/SULVisual.h"

#define LOCTEXT_NAMESPACE "SUL"

ASULUmbrellaStand::ASULUmbrellaStand()
{
	PrimaryActorTick.bCanEverTick = false;
	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	UseVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("UseVolume"));
	UseVolume->SetupAttachment(Root);
	UseVolume->SetRelativeLocation(FVector(0.f, 0.f, 55.f));
	UseVolume->SetBoxExtent(FVector(28.f, 28.f, 55.f));
	UseVolume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	UseVolume->SetCollisionResponseToAllChannels(ECR_Ignore);
	UseVolume->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	UseVolume->SetHiddenInGame(true);
	Bucket = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Bucket"));
	Bucket->SetupAttachment(Root);
	Bucket->SetStaticMesh(SULVisual::CylinderMesh());
	Bucket->SetRelativeLocation(FVector(0.f, 0.f, 25.f));
	Bucket->SetRelativeScale3D(FVector(0.34f, 0.34f, 0.5f));

	for (int32 i = 0; i < 2; ++i)
	{
		const float Sx = i == 0 ? 6.f : -6.f;
		const float Sy = i == 0 ? -5.f : 5.f;
		// closed canopy, tip down into the bucket
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Canopy%d"), i));
		C->SetupAttachment(Root);
		C->SetStaticMesh(SULVisual::ConeMesh());
		C->SetRelativeScale3D(FVector(0.11f, 0.11f, 0.68f));
		C->SetRelativeRotation(FRotator(180.f, 0.f, i == 0 ? 5.f : -6.f));
		C->SetRelativeLocation(FVector(Sx, Sy, 44.f));
		Canopies.Add(C);

		UStaticMeshComponent* Hn = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Handle%d"), i));
		Hn->SetupAttachment(Root);
		Hn->SetStaticMesh(SULVisual::CylinderMesh());
		Hn->SetRelativeScale3D(FVector(0.025f, 0.025f, 0.24f));
		Hn->SetRelativeRotation(FRotator(0.f, 0.f, i == 0 ? 5.f : -6.f));
		Hn->SetRelativeLocation(FVector(Sx, Sy + (i == 0 ? -2.f : 2.f), 88.f));
		Handles.Add(Hn);
	}
	UmbrellaColors = { FLinearColor(0.62f, 0.31f, 0.03f), SULVisual::Hex(TEXT("2F4B6E")) };
}

void ASULUmbrellaStand::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	BuildVisuals();
}

void ASULUmbrellaStand::BeginPlay()
{
	Super::BeginPlay();
	BuildVisuals();
}

void ASULUmbrellaStand::BuildVisuals()
{
	SULVisual::Paint(Bucket, SULVisual::Hex(TEXT("3E4A52")), 0.5f);
	for (int32 i = 0; i < Canopies.Num(); ++i)
	{
		const FLinearColor C = UmbrellaColors.IsValidIndex(i) ? UmbrellaColors[i] : FLinearColor::Gray;
		SULVisual::Paint(Canopies[i], C, 0.7f, C, 0.03f);
		SULVisual::Paint(Handles[i], SULVisual::Hex(TEXT("3A2A20")), 0.6f);
	}
	RefreshVisible();
}

void ASULUmbrellaStand::RefreshVisible()
{
	for (int32 i = 0; i < Canopies.Num(); ++i)
	{
		const bool bShow = i < Count;
		Canopies[i]->SetVisibility(bShow);
		Handles[i]->SetVisibility(bShow);
		Canopies[i]->SetCollisionEnabled(bShow ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
		Handles[i]->SetCollisionEnabled(bShow ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
	}
}

void ASULUmbrellaStand::Interact_Implementation(AActor* InstigatorActor)
{
	ASULCharacter* C = Cast<ASULCharacter>(InstigatorActor);
	if (!C || !C->Inventory) return;
	if (C->IsHoldingUmbrella())
	{
		C->SetUmbrellaOpen(false, true);
		C->Inventory->ClearHeld();
		Count = FMath::Min(Count + 1, Canopies.Num());
	}
	else if (!C->Inventory->HasHeld() && Count > 0)
	{
		if (C->Inventory->TryHold(ASULCharacter::UmbrellaId))
		{
			--Count;
		}
	}
	RefreshVisible();
}

FText ASULUmbrellaStand::GetInteractPrompt_Implementation() const
{
	const ASULCharacter* C = Cast<ASULCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (C && C->IsHoldingUmbrella()) return LOCTEXT("ReturnUmbrella", "把伞插回去");
	if (Count <= 0) return LOCTEXT("NoUmbrella", "伞架空了");
	return LOCTEXT("TakeUmbrella", "拿一把伞");
}

#undef LOCTEXT_NAMESPACE
