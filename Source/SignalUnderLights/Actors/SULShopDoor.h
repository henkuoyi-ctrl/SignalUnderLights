#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/SULInteractable.h"
#include "SULShopDoor.generated.h"

class UStaticMeshComponent;

/** Sliding glass door. Actor +X points out to the street. E opens / closes. */
UCLASS()
class SIGNALUNDERLIGHTS_API ASULShopDoor : public AActor, public ISULInteractable
{
	GENERATED_BODY()
public:
	ASULShopDoor();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Slider;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> FrameTop;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> FrameLeft;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> FrameRight;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Glass;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> PushBar;

	UPROPERTY(EditAnywhere, Category="SUL")
	float Width = 120.f;

	UPROPERTY(EditAnywhere, Category="SUL")
	float Height = 225.f;

	UPROPERTY(EditAnywhere, Category="SUL")
	bool bOpen = false;

	virtual void Interact_Implementation(AActor* InstigatorActor) override;
	virtual FText GetInteractPrompt_Implementation() const override;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	void BuildVisuals();
	virtual void Tick(float DeltaSeconds) override;
	void Layout();
	float OpenAlpha = 0.f;
};
