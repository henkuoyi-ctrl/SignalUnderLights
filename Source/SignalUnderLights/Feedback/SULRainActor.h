#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/SULWorldStateSubsystem.h"
#include "SULRainActor.generated.h"

class UInstancedStaticMeshComponent;
class AExponentialHeightFog;

/**
 * Rain without Niagara: a pool of thin translucent streak instances recycled in a box around the
 * camera. Subscribes to the rain level and eases the active streak count / fall speed / fog density.
 * When the player's umbrella is open, streaks are cut off above the head.
 */
UCLASS()
class SIGNALUNDERLIGHTS_API ASULRainActor : public AActor
{
	GENERATED_BODY()
public:
	ASULRainActor();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UInstancedStaticMeshComponent> Streaks;

	UPROPERTY(EditAnywhere, Category="Rain")
	int32 LightCount = 1400;

	UPROPERTY(EditAnywhere, Category="Rain")
	int32 HeavyCount = 5200;

	UPROPERTY(EditAnywhere, Category="Rain")
	float Radius = 1700.f;

	UPROPERTY(EditAnywhere, Category="Rain")
	float Height = 1300.f;

	UPROPERTY(EditAnywhere, Category="Rain")
	float LightSpeed = 800.f;

	UPROPERTY(EditAnywhere, Category="Rain")
	float HeavySpeed = 1200.f;

	/** Streak size in cm (width, length). */
	UPROPERTY(EditAnywhere, Category="Rain")
	FVector2D StreakSize = FVector2D(0.7f, 46.f);

	UPROPERTY(EditAnywhere, Category="Rain")
	FVector WindDir = FVector(0.18f, 0.08f, 0.f);

	UPROPERTY(EditAnywhere, Category="Rain")
	FLinearColor StreakColor = FLinearColor(0.55f, 0.65f, 0.85f);

	UPROPERTY(EditAnywhere, Category="Rain")
	float StreakBrightness = 0.35f;

	UPROPERTY(EditAnywhere, Category="Rain")
	float StreakOpacity = 0.45f;

	UPROPERTY(EditAnywhere, Category="Rain")
	TObjectPtr<AExponentialHeightFog> Fog;

	UPROPERTY(EditAnywhere, Category="Rain")
	float LightFogDensity = 0.02f;

	UPROPERTY(EditAnywhere, Category="Rain")
	float HeavyFogDensity = 0.05f;

	UPROPERTY(EditAnywhere, Category="Rain")
	float GroundZ = 0.f;

	/** Streaks closer than this to the camera are not drawn (avoids big white sticks). */
	UPROPERTY(EditAnywhere, Category="Rain")
	float NearFade = 160.f;

	UPROPERTY(EditAnywhere, Category="Rain")
	FName ShelterTag = TEXT("SULShelter");

	/** Seconds to ease between densities. */
	UPROPERTY(EditAnywhere, Category="Rain")
	float BlendSeconds = 3.f;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION()
	void HandleRainChanged(ESULRainLevel NewLevel);

	FVector RandomSpawn(const FVector& Center, bool bAnyHeight) const;
	bool IsSheltered(const FVector& P) const;

	/** Bounds of actors tagged SULShelter (roofs, awning, building volumes): no rain inside. */
	TArray<FBox> Shelters;

	TArray<FVector> Pos;
	TArray<float> SpeedJitter;
	TArray<FTransform> Xforms;
	float Blend = 0.f;       // 0 light .. 1 heavy
	float TargetBlend = 0.f;
};
