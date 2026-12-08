#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/SULWorldStateSubsystem.h"
#include "SULRainAudioActor.generated.h"

class USULProceduralRainSound;
class UAudioComponent;

/**
 * Rain audio: one 2D procedural loop. Follows the world rain level (light / heavy),
 * gets quieter and duller under an open umbrella or inside a SULShelter volume, and
 * softens after the ending. Spawned by the game mode; nothing to place in the level.
 */
UCLASS()
class SIGNALUNDERLIGHTS_API ASULRainAudioActor : public AActor
{
	GENERATED_BODY()
public:
	ASULRainAudioActor();

	UPROPERTY(EditAnywhere, Category="Audio")
	float MasterVolume = 0.7f;

	UPROPERTY(EditAnywhere, Category="Audio")
	float FadeInSeconds = 2.5f;

	UPROPERTY(EditAnywhere, Category="Audio")
	float UmbrellaAttenuation = 0.35f;

	UPROPERTY(EditAnywhere, Category="Audio")
	float ShelterAttenuation = 0.5f;

	/** Intensity value fed to the synth for Light / Heavy. */
	UPROPERTY(EditAnywhere, Category="Audio")
	float LightIntensity = 0.f;

	UPROPERTY(EditAnywhere, Category="Audio")
	float HeavyIntensity = 1.f;

	/** Shop ending: rain heard through the shop window, warmer/quieter. */
	UPROPERTY(EditAnywhere, Category="Audio")
	float EndingAttenuation = 0.25f;

	UPROPERTY(EditAnywhere, Category="Audio")
	FName ShelterTag = TEXT("SULShelter");

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION()
	void HandleRainChanged(ESULRainLevel NewLevel);

	UFUNCTION()
	void HandleEnding(FName Reason);

	bool IsPlayerSheltered() const;

	UPROPERTY(Transient)
	TObjectPtr<USULProceduralRainSound> RainSound;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Audio;

	TArray<FBox> Shelters;
	float RainIntensity = 0.f;
	float Cover = 0.f;
	float TimeAlive = 0.f;
	bool bEnding = false;
	float EndingSoft = 0.f;
};
