#pragma once
#include "CoreMinimal.h"
#include <atomic>
#include "Sound/SoundWaveProcedural.h"
#include "SULProceduralRainSound.generated.h"

/**
 * Runtime-synthesised rain, no audio assets. The audio render thread pulls PCM from
 * OnGeneratePCMAudio: a filtered noise bed ("hiss"), a low rumble, and Poisson-distributed
 * droplet pings on a resonant comb, all slowly breathing so the loop never reads as a loop.
 * Game thread sets targets (intensity 0..1, cover 0..1) through atomics.
 */
UCLASS()
class SIGNALUNDERLIGHTS_API USULProceduralRainSound : public USoundWaveProcedural
{
	GENERATED_BODY()
public:
	void Setup(int32 InSampleRate = 48000);

	/** 0 = light rain, 1 = heavy rain. Smoothed on the audio thread. */
	void SetIntensity(float InIntensity) { TargetIntensity.store(FMath::Clamp(InIntensity, 0.f, 1.f)); }
	/** 0 = exposed, 1 = under umbrella / roof: quieter and duller. */
	void SetCover(float InCover) { TargetCover.store(FMath::Clamp(InCover, 0.f, 1.f)); }

	virtual int32 OnGeneratePCMAudio(TArray<uint8>& OutAudio, int32 NumSamples) override;

protected:
	struct FDroplet
	{
		float Amp = 0.f;
		float Env = 0.f;
		float Decay = 0.f;
		float B0 = 0.f, B1 = 0.f;
		float Pan = 0.5f;
		float P0 = 0.f, P1 = 0.f;
	};

	static uint32 NextRand(uint32& S) { S ^= S << 13; S ^= S >> 17; S ^= S << 5; return S; }
	static float White(uint32& S) { return (float)(NextRand(S) & 0xFFFFFF) / 8388608.f - 1.f; }

	uint32 RngBed = 0x9E3779B9u;
	uint32 RngDrop = 0x2545F491u;

	// filters (per channel for the bed)
	float Lp1[2] = { 0, 0 };
	float Hp1[2] = { 0, 0 };
	float Rumble = 0.f;
	float BreathPhase = 0.f;

	float Intensity = 0.f;
	float Cover = 0.f;
	std::atomic<float> TargetIntensity{ 0.f };
	std::atomic<float> TargetCover{ 0.f };

	FDroplet Drops[24];
	float DropTimer = 0.f;
	int32 SR = 48000;
};
