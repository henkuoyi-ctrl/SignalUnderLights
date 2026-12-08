#include "Feedback/SULProceduralRainSound.h"

void USULProceduralRainSound::Setup(int32 InSampleRate)
{
	SR = InSampleRate;
	SetSampleRate(SR);
	NumChannels = 2;
	Duration = INDEFINITELY_LOOPING_DURATION;
	SoundGroup = SOUNDGROUP_Effects;
	bLooping = true;
	bProcedural = true;
	VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
}

int32 USULProceduralRainSound::OnGeneratePCMAudio(TArray<uint8>& OutAudio, int32 NumSamples)
{
	const int32 Frames = NumSamples / 2;
	OutAudio.SetNumUninitialized(Frames * 2 * sizeof(int16));
	int16* Out = reinterpret_cast<int16*>(OutAudio.GetData());

	const float Dt = 1.f / (float)SR;
	const float TargetI = TargetIntensity.load();
	const float TargetC = TargetCover.load();
	const float Smooth = 1.f - FMath::Exp(-Dt * 1.2f);

	for (int32 n = 0; n < Frames; ++n)
	{
		Intensity = FMath::Lerp(Intensity, TargetI, Smooth);
		Cover = FMath::Lerp(Cover, TargetC, Smooth);

		BreathPhase += Dt * 0.07f;
		if (BreathPhase > 1.f) BreathPhase -= 1.f;
		const float Breath = 0.88f + 0.12f * FMath::Sin(BreathPhase * 2.f * PI);

		// bed: band-passed noise, brighter when heavy, duller when covered
		const float HiCut = FMath::Lerp(0.22f, 0.38f, Intensity) * FMath::Lerp(1.f, 0.45f, Cover);
		const float LoCut = 0.012f;
		float Bed[2];
		for (int32 c = 0; c < 2; ++c)
		{
			const float W = White(RngBed);
			Lp1[c] += HiCut * (W - Lp1[c]);
			Hp1[c] += LoCut * (Lp1[c] - Hp1[c]);
			Bed[c] = Lp1[c] - Hp1[c];
		}
		const float BedGain = FMath::Lerp(0.16f, 0.34f, Intensity) * FMath::Lerp(1.f, 0.45f, Cover) * Breath;

		// low rumble (rain on roofs/road as a body)
		Rumble += 0.004f * (White(RngBed) - Rumble);
		const float RumbleGain = FMath::Lerp(1.2f, 2.6f, Intensity) * FMath::Lerp(1.f, 0.6f, Cover);

		// droplets: Poisson arrivals, denser in heavy rain, rarer / softer under cover
		// Poisson arrivals via exponential inter-arrival spacing
		DropTimer -= Dt;
		if (DropTimer <= 0.f)
		{
			const float DropsPerSec = FMath::Lerp(35.f, 140.f, Intensity) * FMath::Lerp(1.f, 0.35f, Cover);
			const float U = FMath::Max(1e-4f, (float)(NextRand(RngDrop) & 0xFFFF) / 65535.f);
			DropTimer = -FMath::Loge(U) / DropsPerSec;
			for (FDroplet& D : Drops)
			{
				if (D.Env <= 0.0005f)
				{
					const float Freq = FMath::Lerp(1800.f, 5200.f, (float)(NextRand(RngDrop) & 0xFFFF) / 65535.f);
					const float w = 2.f * PI * Freq / (float)SR;
					const float r = 0.93f;
					D.B0 = 2.f * r * FMath::Cos(w);
					D.B1 = -r * r;
					D.Amp = FMath::Lerp(0.012f, 0.03f, Intensity);
					D.Env = 1.f;
					D.Decay = FMath::Exp(-Dt * FMath::Lerp(220.f, 420.f, (float)(NextRand(RngDrop) & 0xFF) / 255.f));
					D.Pan = (float)(NextRand(RngDrop) & 0xFFFF) / 65535.f;
					// excite
					D.P0 = 1.f;
					break;
				}
			}
		}

		float DropL = 0.f, DropR = 0.f;
		for (FDroplet& D : Drops)
		{
			if (D.Env <= 0.0005f) continue;
			const float Y = D.B0 * D.P0 + D.B1 * D.P1;
			D.P1 = D.P0;
			D.P0 = Y;
			D.Env *= D.Decay;
			const float S = Y * D.Amp * D.Env;
			DropL += S * (1.f - D.Pan);
			DropR += S * D.Pan;
		}

		const float L = Bed[0] * BedGain + Rumble * RumbleGain + DropL;
		const float R = Bed[1] * BedGain + Rumble * RumbleGain + DropR;
		Out[n * 2] = (int16)(FMath::Clamp(L, -1.f, 1.f) * 32767.f);
		Out[n * 2 + 1] = (int16)(FMath::Clamp(R, -1.f, 1.f) * 32767.f);
	}
	return Frames * 2 * sizeof(int16);
}
