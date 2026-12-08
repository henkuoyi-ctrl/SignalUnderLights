#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/SULWorldStateSubsystem.h"
#include "SULShotDirector.generated.h"

/**
 * Dev tool, spawned only with `-SULShots`. Reads Scripts/shots.txt
 *   name  eyeX eyeY eyeZ  pitch yaw  light(R|G|F)  rain(L|H)  umbrella(0 none|1 closed|2 open)  ending(0|1)  [hud(0|1)]
 * places the player camera, forces the world state, waits for shaders + a settle time, writes
 * Saved/Screenshots/SUL/<name>.png, then quits.
 */
UCLASS(NotPlaceable)
class SIGNALUNDERLIGHTS_API ASULShotDirector : public AActor
{
	GENERATED_BODY()
public:
	ASULShotDirector();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	struct FShot
	{
		FString Name;
		FVector Eye = FVector::ZeroVector;
		FRotator Rot = FRotator::ZeroRotator;
		ESULTrafficLight Light = ESULTrafficLight::Red;
		ESULRainLevel Rain = ESULRainLevel::Light;
		int32 Umbrella = 0;
		bool bEnding = false;
		bool bHud = false;
	};

	void Setup(const FShot& S);

	TArray<FShot> Shots;
	int32 Index = -1;
	float Clock = 0.f;
	int32 Phase = 0; // 0 wait shaders, 1 settle, 2 captured
	float SettleSeconds = 2.5f;
};
