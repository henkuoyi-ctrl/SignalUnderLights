#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "SULWorldStateSubsystem.generated.h"

UENUM(BlueprintType)
enum class ESULTrafficLight : uint8
{
	Red,
	FlashingGreen,
	Green
};

UENUM(BlueprintType)
enum class ESULRainLevel : uint8
{
	Light,
	Heavy
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTrafficLightChanged, ESULTrafficLight, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRainChanged, ESULRainLevel, NewLevel);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEndingReached, FName, Reason);

/**
 * Single owner of the corner's world state. Producers (the master traffic light,
 * timers) call the setters; feedback objects (puddles, rain, HUD) subscribe to the
 * delegates and never reference each other.
 */
UCLASS()
class SIGNALUNDERLIGHTS_API USULWorldStateSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()
public:
	UPROPERTY(BlueprintReadOnly, Category="World")
	ESULTrafficLight TrafficLight = ESULTrafficLight::Red;

	UPROPERTY(BlueprintReadOnly, Category="World")
	ESULRainLevel Rain = ESULRainLevel::Light;

	UPROPERTY(BlueprintReadOnly, Category="World")
	bool bEndingReached = false;

	UPROPERTY(BlueprintReadOnly, Category="World")
	FName EndingReason = NAME_None;

	/** World time (seconds) when the ending was reached. */
	UPROPERTY(BlueprintReadOnly, Category="World")
	float EndingTime = 0.f;

	UPROPERTY(BlueprintAssignable, Category="World")
	FOnTrafficLightChanged OnTrafficLightChanged;

	UPROPERTY(BlueprintAssignable, Category="World")
	FOnRainChanged OnRainChanged;

	UPROPERTY(BlueprintAssignable, Category="World")
	FOnEndingReached OnEndingReached;

	UFUNCTION(BlueprintCallable, Category="World")
	void SetTrafficLight(ESULTrafficLight NewState);

	UFUNCTION(BlueprintCallable, Category="World")
	void SetRain(ESULRainLevel NewLevel);

	/** Soft ending: only the first call counts. */
	UFUNCTION(BlueprintCallable, Category="World")
	void ReachEnding(FName Reason);

	/** Pedestrians may walk (green or flashing green). */
	UFUNCTION(BlueprintPure, Category="World")
	bool IsWalkSignal() const { return TrafficLight != ESULTrafficLight::Red; }
};
