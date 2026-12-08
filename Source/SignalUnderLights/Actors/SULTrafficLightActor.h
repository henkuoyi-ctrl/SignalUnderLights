#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/SULWorldStateSubsystem.h"
#include "SULTrafficLightActor.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;

/**
 * Pedestrian signal. One instance in the level is the driver (bDrivesWorldState): it runs the
 * red -> green -> flashing cycle and writes USULWorldStateSubsystem. Every signal (driver or not)
 * renders whatever state the subsystem holds, through dynamic emissive material instances.
 */
UCLASS()
class SIGNALUNDERLIGHTS_API ASULTrafficLightActor : public AActor
{
	GENERATED_BODY()
public:
	ASULTrafficLightActor();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Pole;

	/** Housing box (kept name from the greybox pass). */
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> LampHead;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> RedLamp;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> GreenLamp;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> RedVisor;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> GreenVisor;

	/** Coloured spill so the wet curb and puddles pick up the signal colour. */
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UPointLightComponent> Spill;

	UPROPERTY(EditAnywhere, Category="SUL")
	bool bDrivesWorldState = true;

	/** Full cycle: red 50%, green 32%, flashing green 18%. */
	UPROPERTY(EditAnywhere, Category="SUL")
	float CycleSeconds = 16.f;

	UPROPERTY(EditAnywhere, Category="SUL")
	float StartOffsetSeconds = 0.f;

	/** The driver also bumps the rain to Heavy once, after this many seconds. <=0 disables. */
	UPROPERTY(EditAnywhere, Category="SUL")
	float HeavyRainAfterSeconds = 24.f;

	UPROPERTY(EditAnywhere, Category="SUL")
	float LampEmissive = 24.f;

	UPROPERTY(EditAnywhere, Category="SUL")
	float SpillIntensity = 2.8f;

	UPROPERTY(EditAnywhere, Category="SUL")
	FLinearColor RedColor = FLinearColor(1.f, 0.06f, 0.03f);

	UPROPERTY(EditAnywhere, Category="SUL")
	FLinearColor GreenColor = FLinearColor(0.08f, 1.f, 0.45f);

	/** Dev / tuning: hold a state (also stops the rain bump). */
	UFUNCTION(BlueprintCallable, Category="SUL")
	void ForceState(bool bForce, ESULTrafficLight State);

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	void ApplyVisual(ESULTrafficLight State, float Time);
	void BuildVisuals();

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> RedMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> GreenMID;

	float Timer = 0.f;
	bool bForced = false;
	ESULTrafficLight ForcedState = ESULTrafficLight::Red;
	bool bRainBumped = false;
};
