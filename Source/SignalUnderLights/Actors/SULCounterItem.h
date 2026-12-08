#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/SULInteractable.h"
#include "SULCounterItem.generated.h"

class UStaticMeshComponent;
class UBoxComponent;

/** Hot-drink warmer on the counter. E puts a 热豆浆 into the first free bag slot. */
UCLASS()
class SIGNALUNDERLIGHTS_API ASULCounterItem : public AActor, public ISULInteractable
{
	GENERATED_BODY()
public:
	ASULCounterItem();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Warmer;

	/** Generous Visibility-blocking volume so the thin meshes are easy to focus. */
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UBoxComponent> UseVolume;

	UPROPERTY(VisibleAnywhere)
	TArray<TObjectPtr<UStaticMeshComponent>> Bottles;

	UPROPERTY(EditAnywhere, Category="SUL")
	FName ItemId = TEXT("Soymilk");

	UPROPERTY(EditAnywhere, Category="SUL")
	int32 Count = 3;

	virtual void Interact_Implementation(AActor* InstigatorActor) override;
	virtual FText GetInteractPrompt_Implementation() const override;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	void BuildVisuals();
	void Refresh();
};
