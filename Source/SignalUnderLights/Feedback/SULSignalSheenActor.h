#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/SULWorldStateSubsystem.h"
#include "SULSignalSheenActor.generated.h"

class UStaticMeshComponent;
class UMaterialInstanceDynamic;

/**
 * Thin wet strip along the curb / zebra. Softly picks up the pedestrian signal colour
 * (not a puddle sticker) so Red / Green / FlashingGreen read on the ground.
 */
UCLASS()
class SIGNALUNDERLIGHTS_API ASULSignalSheenActor : public AActor
{
	GENERATED_BODY()
public:
	ASULSignalSheenActor();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Strip;

	/** Length (X) x width (Y) in cm. */
	UPROPERTY(EditAnywhere, Category="Sheen")
	FVector2D Size = FVector2D(400.f, 28.f);

	UPROPERTY(EditAnywhere, Category="Sheen")
	FLinearColor BaseColor = FLinearColor(0.012f, 0.016f, 0.028f);

	UPROPERTY(EditAnywhere, Category="Sheen")
	float Roughness = 0.1f;

	/** Peak emissive strength when the signal is solid red/green. */
	UPROPERTY(EditAnywhere, Category="Sheen")
	float PeakStrength = 0.045f;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION()
	void HandleLight(ESULTrafficLight NewState);

	void ApplySize();
	void UpdateEmissive(float Time);

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MID;

	ESULTrafficLight Light = ESULTrafficLight::Red;
	float CurrentStrength = 0.f;
};
