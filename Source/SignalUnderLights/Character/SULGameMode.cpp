#include "Character/SULGameMode.h"
#include "Character/SULCharacter.h"
#include "Character/SULPlayerController.h"
#include "UI/SULHUD.h"
#include "Dev/SULShotDirector.h"
#include "Feedback/SULRainAudioActor.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

ASULGameMode::ASULGameMode()
{
	DefaultPawnClass = ASULCharacter::StaticClass();
	PlayerControllerClass = ASULPlayerController::StaticClass();
	HUDClass = ASULHUD::StaticClass();
}

void ASULGameMode::StartPlay()
{
	Super::StartPlay();
	GetWorld()->SpawnActor<ASULRainAudioActor>();
	// Dev only: `-SULShots` runs the screenshot list in Scripts/shots.txt and quits.
	if (FParse::Param(FCommandLine::Get(), TEXT("SULShots")))
	{
		GetWorld()->SpawnActor<ASULShotDirector>();
	}
}
