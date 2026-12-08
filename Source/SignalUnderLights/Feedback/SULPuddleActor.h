#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/SULWorldStateSubsystem.h"
#include "SULPuddleActor.generated.h"

class UStaticMeshComponent;
class UMaterialInstanceDynamic;

/**
 * A puddle as a flat, darker, glossier colour plane. Optionally carries a block of reflected colour:
 * a fixed one (shop glow) and/or the current signal colour (subscribes to the traffic light).
 * Grows a little when the rain turns heavy.
 */
UCLASS()
class SIGNALUNDERLIGHTS_API ASULPuddleActor : public AActor
{
	GENERATED_BODY()
public:
	ASULPuddleActor();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Surface;

	/** Puddle size in cm (ellipse). */
	UPROPERTY(EditAnywhere, Category="Puddle")
	FVector2D Size = FVector2D(220.f, 120.f);

	UPROPERTY(EditAnywhere, Category="Puddle")
	FLinearColor WaterColor = FLinearColor(0.008f, 0.012f, 0.022f);

	UPROPERTY(EditAnywhere, Category="Puddle")
	float Roughness = 0.08f;

	/** Fixed reflected colour block (e.g. shop glazing). */
	UPROPERTY(EditAnywhere, Category="Puddle")
	FLinearColor ReflectColor = FLinearColor(1.f, 0.6f, 0.3f);

	UPROPERTY(EditAnywhere, Category="Puddle")
	float ReflectStrength = 0.f;

	/** How much of the pedestrian signal colour shows in this puddle. */
	UPROPERTY(EditAnywhere, Category="Puddle")
	float SignalTint = 0.f;

	UPROPERTY(EditAnywhere, Category="Puddle")
	float HeavyRainGrow = 1.3f;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION()
	void HandleLight(ESULTrafficLight NewState);

	UFUNCTION()
	void HandleRain(ESULRainLevel NewLevel);

	void UpdateEmissive();

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MID;

	ESULTrafficLight Light = ESULTrafficLight::Red;
	float Grow = 1.f;
	float TargetGrow = 1.f;
};
