#include "Feedback/SULRainActor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "Character/SULCharacter.h"
#include "Feedback/SULVisual.h"
#include "Engine/World.h"
#include "EngineUtils.h"

ASULRainActor::ASULRainActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
	Streaks = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Streaks"));
	SetRootComponent(Streaks);
	Streaks->SetStaticMesh(SULVisual::CubeMesh());
	Streaks->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Streaks->SetCastShadow(false);
	Streaks->SetMobility(EComponentMobility::Movable);
	Streaks->bAffectDistanceFieldLighting = false;
	Streaks->SetAbsolute(true, true, true);
}

void ASULRainActor::BeginPlay()
{
	Super::BeginPlay();
	if (UMaterialInterface* M = SULVisual::RainMaterial())
	{
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(M, this);
		MID->SetVectorParameterValue(TEXT("Color"), StreakColor);
		MID->SetScalarParameterValue(TEXT("Brightness"), StreakBrightness);
		MID->SetScalarParameterValue(TEXT("Opacity"), StreakOpacity);
		Streaks->SetMaterial(0, MID);
	}

	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(ShelterTag))
		{
			Shelters.Add(It->GetComponentsBoundingBox(true).ExpandBy(FVector(4.f, 4.f, 0.f)));
		}
	}
	UE_LOG(LogTemp, Display, TEXT("SULRain: %d shelter volumes"), Shelters.Num());

	const FVector Center = GetActorLocation();
	Pos.SetNum(HeavyCount);
	SpeedJitter.SetNum(HeavyCount);
	Xforms.SetNum(HeavyCount);
	for (int32 i = 0; i < HeavyCount; ++i)
	{
		Pos[i] = RandomSpawn(Center, true);
		SpeedJitter[i] = FMath::FRandRange(0.85f, 1.15f);
		Xforms[i] = FTransform(FQuat::Identity, Pos[i], FVector::ZeroVector);
	}
	Streaks->ClearInstances();
	Streaks->AddInstances(Xforms, false, true);

	if (USULWorldStateSubsystem* WS = GetWorld()->GetSubsystem<USULWorldStateSubsystem>())
	{
		WS->OnRainChanged.AddDynamic(this, &ASULRainActor::HandleRainChanged);
		TargetBlend = Blend = WS->Rain == ESULRainLevel::Heavy ? 1.f : 0.f;
	}
}

void ASULRainActor::HandleRainChanged(ESULRainLevel NewLevel)
{
	TargetBlend = NewLevel == ESULRainLevel::Heavy ? 1.f : 0.f;
}

bool ASULRainActor::IsSheltered(const FVector& P) const
{
	for (const FBox& B : Shelters)
	{
		if (P.X > B.Min.X && P.X < B.Max.X && P.Y > B.Min.Y && P.Y < B.Max.Y && P.Z < B.Max.Z)
		{
			return true;
		}
	}
	return false;
}

FVector ASULRainActor::RandomSpawn(const FVector& Center, bool bAnyHeight) const
{
	const float Z = bAnyHeight ? FMath::FRandRange(GroundZ, Center.Z + Height) : Center.Z + Height * FMath::FRandRange(0.85f, 1.f);
	return FVector(Center.X + FMath::FRandRange(-Radius, Radius), Center.Y + FMath::FRandRange(-Radius, Radius), Z);
}

void ASULRainActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Pos.Num() == 0) return;

	Blend = FMath::FInterpConstantTo(Blend, TargetBlend, DeltaSeconds, 1.f / FMath::Max(0.1f, BlendSeconds));
	const int32 Active = FMath::RoundToInt(FMath::Lerp((float)LightCount, (float)HeavyCount, Blend));
	const float Speed = FMath::Lerp(LightSpeed, HeavySpeed, Blend);

	FVector Center = GetActorLocation();
	if (APlayerCameraManager* PCM = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		Center = PCM->GetCameraLocation();
	}
	const ASULCharacter* Char = Cast<ASULCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	const bool bShelter = Char && Char->IsHoldingUmbrella() && Char->GetUmbrellaOpenAlpha() > 0.6f;

	const FVector Dir = (FVector(0.f, 0.f, -1.f) + WindDir).GetSafeNormal();
	const FQuat Rot = FRotationMatrix::MakeFromZ(-Dir).ToQuat();
	const FVector Scale(StreakSize.X / 100.f, StreakSize.X / 100.f, StreakSize.Y / 100.f);

	for (int32 i = 0; i < Pos.Num(); ++i)
	{
		if (i >= Active)
		{
			Xforms[i].SetScale3D(FVector::ZeroVector);
			continue;
		}
		FVector& P = Pos[i];
		P += Dir * Speed * SpeedJitter[i] * DeltaSeconds;

		// keep the pool centred on the camera
		if (P.X - Center.X > Radius) P.X -= 2.f * Radius; else if (Center.X - P.X > Radius) P.X += 2.f * Radius;
		if (P.Y - Center.Y > Radius) P.Y -= 2.f * Radius; else if (Center.Y - P.Y > Radius) P.Y += 2.f * Radius;

		bool bRespawn = P.Z < GroundZ;
		if (bShelter && P.Z > Center.Z - 10.f && P.Z < Center.Z + 75.f && FVector2D::DistSquared(FVector2D(P), FVector2D(Center)) < FMath::Square(105.f))
		{
			bRespawn = true;
		}
		if (bRespawn)
		{
			P = RandomSpawn(Center, false);
		}
		// under a roof / awning: keep falling (so density stays even) but do not draw
		const bool bTooClose = FVector::DistSquared(P, Center) < FMath::Square(NearFade);
		Xforms[i] = FTransform(Rot, P, (bTooClose || IsSheltered(P)) ? FVector::ZeroVector : Scale);
	}
	Streaks->BatchUpdateInstancesTransforms(0, Xforms, true, true, true);

	if (Fog)
	{
		if (UExponentialHeightFogComponent* FC = Fog->GetComponent())
		{
			FC->SetFogDensity(FMath::Lerp(LightFogDensity, HeavyFogDensity, Blend));
		}
	}
}
