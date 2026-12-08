#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/SULInteractable.h"
#include "SULUmbrellaStand.generated.h"

class UStaticMeshComponent;
class UBoxComponent;

/** Umbrella bucket by the shop door. E takes an umbrella (if hands are free) or puts yours back. */
UCLASS()
class SIGNALUNDERLIGHTS_API ASULUmbrellaStand : public AActor, public ISULInteractable
{
	GENERATED_BODY()
public:
	ASULUmbrellaStand();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Bucket;

	/** Generous Visibility-blocking volume so the thin meshes are easy to focus. */
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UBoxComponent> UseVolume;

	UPROPERTY(VisibleAnywhere)
	TArray<TObjectPtr<UStaticMeshComponent>> Canopies;

	UPROPERTY(VisibleAnywhere)
	TArray<TObjectPtr<UStaticMeshComponent>> Handles;

	UPROPERTY(EditAnywhere, Category="SUL")
	int32 Count = 2;

	UPROPERTY(EditAnywhere, Category="SUL")
	TArray<FLinearColor> UmbrellaColors;

	virtual void Interact_Implementation(AActor* InstigatorActor) override;
	virtual FText GetInteractPrompt_Implementation() const override;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	void BuildVisuals();
	void RefreshVisible();
};
