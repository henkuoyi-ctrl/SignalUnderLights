#include "Dev/SULShotDirector.h"
#include "Actors/SULTrafficLightActor.h"
#include "Character/SULCharacter.h"
#include "Inventory/SULInventoryComponent.h"
#include "UI/SULHUD.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "ShaderCompiler.h"
#include "UnrealClient.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/PlatformMisc.h"
#include "Engine/World.h"

ASULShotDirector::ASULShotDirector()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;
}

void ASULShotDirector::BeginPlay()
{
	Super::BeginPlay();
	TArray<FString> Lines;
	FFileHelper::LoadFileToStringArray(Lines, *(FPaths::ProjectDir() / TEXT("Scripts/shots.txt")));
	for (const FString& Raw : Lines)
	{
		const FString L = Raw.TrimStartAndEnd();
		if (L.IsEmpty() || L.StartsWith(TEXT("#"))) continue;
		TArray<FString> T;
		L.ParseIntoArrayWS(T);
		if (T.Num() < 10) continue;
		FShot S;
		S.Name = T[0];
		S.Eye = FVector(FCString::Atof(*T[1]), FCString::Atof(*T[2]), FCString::Atof(*T[3]));
		S.Rot = FRotator(FCString::Atof(*T[4]), FCString::Atof(*T[5]), 0.f);
		S.Light = T[6] == TEXT("G") ? ESULTrafficLight::Green : (T[6] == TEXT("F") ? ESULTrafficLight::FlashingGreen : ESULTrafficLight::Red);
		S.Rain = T[7] == TEXT("H") ? ESULRainLevel::Heavy : ESULRainLevel::Light;
		S.Umbrella = FCString::Atoi(*T[8]);
		S.bEnding = FCString::Atoi(*T[9]) != 0;
		S.bHud = T.Num() > 10 && FCString::Atoi(*T[10]) != 0;
		Shots.Add(S);
	}
	UE_LOG(LogTemp, Display, TEXT("SULShots: %d shots"), Shots.Num());
	if (Shots.Num() == 0)
	{
		FPlatformMisc::RequestExit(false);
		return;
	}
	Index = 0;
	Setup(Shots[0]);
}

void ASULShotDirector::Setup(const FShot& S)
{
	UWorld* W = GetWorld();
	for (TActorIterator<ASULTrafficLightActor> It(W); It; ++It)
	{
		It->ForceState(true, S.Light);
	}
	if (USULWorldStateSubsystem* WS = W->GetSubsystem<USULWorldStateSubsystem>())
	{
		WS->SetTrafficLight(S.Light);
		WS->SetRain(S.Rain);
		WS->bEndingReached = S.bEnding;
		WS->EndingReason = TEXT("Cross");
		WS->EndingTime = W->GetTimeSeconds() - 30.f;
	}
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	ASULCharacter* C = Cast<ASULCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (C)
	{
		C->GetCharacterMovement()->DisableMovement();
		C->GetCharacterMovement()->GravityScale = 0.f;
		C->SetActorLocation(S.Eye - FVector(0.f, 0.f, 64.f), false, nullptr, ETeleportType::TeleportPhysics);
		C->Inventory->ClearHeld();
		if (S.Umbrella > 0)
		{
			C->Inventory->TryHold(ASULCharacter::UmbrellaId);
		}
		C->SetUmbrellaOpen(S.Umbrella == 2, true);
	}
	if (PC)
	{
		PC->SetControlRotation(S.Rot);
		if (ASULHUD* HUD = Cast<ASULHUD>(PC->GetHUD()))
		{
			HUD->bMinimalForShots = !S.bHud;
		}
	}
	Clock = 0.f;
	Phase = 0;
}

void ASULShotDirector::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Index < 0) return;
	Clock += DeltaSeconds;

	if (Phase == 0)
	{
		const bool bShadersBusy = GShaderCompilingManager && GShaderCompilingManager->GetNumRemainingJobs() > 0;
		if (!bShadersBusy || Clock > 600.f)
		{
			Phase = 1;
			Clock = 0.f;
		}
		return;
	}
	if (Phase == 1 && Clock > (Index == 0 ? SettleSeconds + 4.f : SettleSeconds))
	{
		const FString Dir = FPaths::ProjectSavedDir() / TEXT("Screenshots/SUL");
		const FString File = FPaths::ConvertRelativePathToFull(Dir / (Shots[Index].Name + TEXT(".png")));
		FScreenshotRequest::RequestScreenshot(File, true, false);
		UE_LOG(LogTemp, Display, TEXT("SULShots: requested %s"), *File);
		Phase = 2;
		Clock = 0.f;
		return;
	}
	if (Phase == 2 && Clock > 1.0f)
	{
		++Index;
		if (Index >= Shots.Num())
		{
			UE_LOG(LogTemp, Display, TEXT("SULShots: done"));
			Index = -1;
			FPlatformMisc::RequestExit(false);
			return;
		}
		Setup(Shots[Index]);
	}
}
