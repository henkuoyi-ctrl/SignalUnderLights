#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/SULInteractable.h"
#include "SULUmbrellaPickup.generated.h"

UCLASS()
class SIGNALUNDERLIGHTS_API ASULUmbrellaPickup : public AActor, public ISULInteractable
{
	GENERATED_BODY()
public:
	ASULUmbrellaPickup();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Mesh;

	virtual void Interact_Implementation(AActor* InstigatorActor) override;
	virtual FText GetInteractPrompt_Implementation() const override;
};
