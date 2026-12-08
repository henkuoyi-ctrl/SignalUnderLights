#include "Actors/SULCounterItem.h"
#include "Character/SULCharacter.h"
#include "Inventory/SULInventoryComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Feedback/SULVisual.h"

#define LOCTEXT_NAMESPACE "SUL"

ASULCounterItem::ASULCounterItem()
{
	PrimaryActorTick.bCanEverTick = false;
	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	UseVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("UseVolume"));
	UseVolume->SetupAttachment(Root);
	UseVolume->SetRelativeLocation(FVector(0.f, 0.f, 18.f));
	UseVolume->SetBoxExtent(FVector(22.f, 32.f, 20.f));
	UseVolume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	UseVolume->SetCollisionResponseToAllChannels(ECR_Ignore);
	UseVolume->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	UseVolume->SetHiddenInGame(true);
	Warmer = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Warmer"));
	Warmer->SetupAttachment(Root);
	Warmer->SetStaticMesh(SULVisual::CubeMesh());
	Warmer->SetRelativeLocation(FVector(0.f, 0.f, 4.f));
	Warmer->SetRelativeScale3D(FVector(0.3f, 0.5f, 0.08f));
	for (int32 i = 0; i < 3; ++i)
	{
		UStaticMeshComponent* B = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Bottle%d"), i));
		B->SetupAttachment(Root);
		B->SetStaticMesh(SULVisual::CylinderMesh());
		B->SetRelativeLocation(FVector(0.f, -14.f + i * 14.f, 17.f));
		B->SetRelativeScale3D(FVector(0.07f, 0.07f, 0.18f));
		B->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Bottles.Add(B);
	}
}

void ASULCounterItem::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	BuildVisuals();
}

void ASULCounterItem::BeginPlay()
{
	Super::BeginPlay();
	BuildVisuals();
}

void ASULCounterItem::BuildVisuals()
{
	const FLinearColor Warm = SULVisual::Hex(TEXT("F2A65A"));
	SULVisual::Paint(Warmer, SULVisual::Hex(TEXT("7A2E36")), 0.6f, Warm, 0.6f);
	for (UStaticMeshComponent* B : Bottles)
	{
		SULVisual::Paint(B, SULVisual::Hex(TEXT("EFE4CC")), 0.5f, Warm, 0.15f);
	}
	Refresh();
}

void ASULCounterItem::Refresh()
{
	for (int32 i = 0; i < Bottles.Num(); ++i)
	{
		Bottles[i]->SetVisibility(i < Count);
		Bottles[i]->SetCollisionEnabled(i < Count ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
	}
}

void ASULCounterItem::Interact_Implementation(AActor* InstigatorActor)
{
	ASULCharacter* C = Cast<ASULCharacter>(InstigatorActor);
	if (!C || !C->Inventory || Count <= 0) return;
	if (C->Inventory->AddToBag(ItemId))
	{
		--Count;
		Refresh();
	}
}

FText ASULCounterItem::GetInteractPrompt_Implementation() const
{
	const ASULCharacter* C = Cast<ASULCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (Count <= 0) return LOCTEXT("SoldOut", "热豆浆卖完了");
	if (C && C->Inventory && C->Inventory->IsBagFull()) return LOCTEXT("BagFull", "包里装不下了");
	return LOCTEXT("BuySoy", "买一瓶热豆浆");
}

#undef LOCTEXT_NAMESPACE
