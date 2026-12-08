#include "Feedback/SULRainAudioActor.h"
#include "Feedback/SULProceduralRainSound.h"
#include "Components/AudioComponent.h"
#include "Character/SULCharacter.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"

ASULRainAudioActor::ASULRainAudioActor()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ASULRainAudioActor::BeginPlay()
{
	Super::BeginPlay();

	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(ShelterTag))
		{
			Shelters.Add(It->GetComponentsBoundingBox(true).ExpandBy(FVector(4.f, 4.f, 0.f)));
		}
	}

	RainSound = NewObject<USULProceduralRainSound>(this, TEXT("SULRainSynth"));
	RainSound->Setup(48000);

	if (USULWorldStateSubsystem* WS = GetWorld()->GetSubsystem<USULWorldStateSubsystem>())
	{
		WS->OnRainChanged.AddDynamic(this, &ASULRainAudioActor::HandleRainChanged);
		WS->OnEndingReached.AddDynamic(this, &ASULRainAudioActor::HandleEnding);
		RainIntensity = WS->Rain == ESULRainLevel::Heavy ? HeavyIntensity : LightIntensity;
	}
	RainSound->SetIntensity(RainIntensity);

	Audio = UGameplayStatics::SpawnSound2D(this, RainSound, 0.f, 1.f, 0.f, nullptr, true, false);
	UE_LOG(LogTemp, Display, TEXT("SULAudio: procedural rain started (%d shelter volumes)"), Shelters.Num());
}

void ASULRainAudioActor::HandleRainChanged(ESULRainLevel NewLevel)
{
	RainIntensity = NewLevel == ESULRainLevel::Heavy ? HeavyIntensity : LightIntensity;
	if (RainSound) RainSound->SetIntensity(RainIntensity);
}

void ASULRainAudioActor::HandleEnding(FName Reason)
{
	bEnding = true;
}

bool ASULRainAudioActor::IsPlayerSheltered() const
{
	const APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Pawn) return false;
	const FVector P = Pawn->GetActorLocation();
	for (const FBox& B : Shelters)
	{
		if (P.X > B.Min.X && P.X < B.Max.X && P.Y > B.Min.Y && P.Y < B.Max.Y && P.Z < B.Max.Z && P.Z > B.Min.Z - 100.f)
		{
			return true;
		}
	}
	return false;
}

void ASULRainAudioActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	TimeAlive += DeltaSeconds;

	const ASULCharacter* C = Cast<ASULCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	float TargetCover = 0.f;
	float Vol = MasterVolume;
	if (C && C->IsHoldingUmbrella())
	{
		const float Open = C->GetUmbrellaOpenAlpha();
		TargetCover = FMath::Max(TargetCover, Open * 0.6f);
		Vol *= FMath::Lerp(1.f, 1.f - UmbrellaAttenuation, Open);
	}
	if (IsPlayerSheltered())
	{
		TargetCover = FMath::Max(TargetCover, 0.85f);
		Vol *= 1.f - ShelterAttenuation;
	}
	EndingSoft = FMath::FInterpTo(EndingSoft, bEnding ? 1.f : 0.f, DeltaSeconds, 0.8f);
	Vol *= 1.f - EndingAttenuation * EndingSoft;
	const float Fade = FadeInSeconds > 0.f ? FMath::Clamp(TimeAlive / FadeInSeconds, 0.f, 1.f) : 1.f;
	Vol *= Fade;

	Cover = FMath::FInterpTo(Cover, TargetCover, DeltaSeconds, 2.f);
	if (RainSound) RainSound->SetCover(Cover);
	if (Audio) Audio->SetVolumeMultiplier(Vol);
}
