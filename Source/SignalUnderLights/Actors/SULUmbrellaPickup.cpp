#include "Actors/SULUmbrellaPickup.h"
#include "Character/SULCharacter.h"
#include "Inventory/SULInventoryComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

ASULUmbrellaPickup::ASULUmbrellaPickup()
{
	PrimaryActorTick.bCanEverTick = false;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (Cylinder.Succeeded())
	{
		Mesh->SetStaticMesh(Cylinder.Object);
		Mesh->SetRelativeScale3D(FVector(0.15f, 0.15f, 0.9f));
	}
	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Mesh->SetCollisionResponseToAllChannels(ECR_Block);
}

void ASULUmbrellaPickup::Interact_Implementation(AActor* InstigatorActor)
{
	if (ASULCharacter* C = Cast<ASULCharacter>(InstigatorActor))
	{
		if (C->Inventory && C->Inventory->TryHold(FName(TEXT("Umbrella"))))
		{
			Destroy();
		}
	}
}

FText ASULUmbrellaPickup::GetInteractPrompt_Implementation() const
{
	return NSLOCTEXT("SUL", "PickUmbrella", "拿起伞");
}
