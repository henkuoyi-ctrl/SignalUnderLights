#include "Character/SULPlayerController.h"
#include "Character/SULCharacter.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Interaction/SULInteractionComponent.h"
#include "GameFramework/Character.h"
#include "Engine/LocalPlayer.h"
#include "Kismet/KismetSystemLibrary.h"

ASULPlayerController::ASULPlayerController()
{
	bShowMouseCursor = false;
}

void ASULPlayerController::BeginPlay()
{
	Super::BeginPlay();
	SetInputMode(FInputModeGameOnly());
	if (ULocalPlayer* LP = GetLocalPlayer())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Sub = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			if (DefaultMapping)
			{
				Sub->AddMappingContext(DefaultMapping, 0);
			}
		}
	}
}

void ASULPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(InputComponent))
	{
		if (MoveAction) EIC->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ASULPlayerController::OnMove);
		if (LookAction) EIC->BindAction(LookAction, ETriggerEvent::Triggered, this, &ASULPlayerController::OnLook);
		if (InteractAction) EIC->BindAction(InteractAction, ETriggerEvent::Started, this, &ASULPlayerController::OnInteract);
		if (UmbrellaAction) EIC->BindAction(UmbrellaAction, ETriggerEvent::Started, this, &ASULPlayerController::OnToggleUmbrella);
		if (PauseAction) EIC->BindAction(PauseAction, ETriggerEvent::Started, this, &ASULPlayerController::OnTogglePause);
	}

	// Legacy fallback (works even before Enhanced Input assets exist)
	if (InputComponent)
	{
		InputComponent->BindAxis(TEXT("MoveForward"), this, &ASULPlayerController::LegacyMoveForward);
		InputComponent->BindAxis(TEXT("MoveRight"), this, &ASULPlayerController::LegacyMoveRight);
		InputComponent->BindAxis(TEXT("Turn"), this, &ASULPlayerController::LegacyTurn);
		InputComponent->BindAxis(TEXT("LookUp"), this, &ASULPlayerController::LegacyLookUp);
		InputComponent->BindAction(TEXT("Interact"), IE_Pressed, this, &ASULPlayerController::OnInteract);
		InputComponent->BindAction(TEXT("ToggleUmbrella"), IE_Pressed, this, &ASULPlayerController::OnToggleUmbrella);
		InputComponent->BindAction(TEXT("PauseGame"), IE_Pressed, this, &ASULPlayerController::OnTogglePause).bExecuteWhenPaused = true;
		InputComponent->BindAction(TEXT("QuitGame"), IE_Pressed, this, &ASULPlayerController::OnQuit).bExecuteWhenPaused = true;
	}
}

void ASULPlayerController::LegacyMoveForward(float V)
{
	if (FMath::IsNearlyZero(V) || !GetPawn()) return;
	const FRotator Yaw(0.f, GetControlRotation().Yaw, 0.f);
	GetPawn()->AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), V);
}

void ASULPlayerController::LegacyMoveRight(float V)
{
	if (FMath::IsNearlyZero(V) || !GetPawn()) return;
	const FRotator Yaw(0.f, GetControlRotation().Yaw, 0.f);
	GetPawn()->AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), V);
}

void ASULPlayerController::LegacyTurn(float V) { AddYawInput(V); }
void ASULPlayerController::LegacyLookUp(float V) { AddPitchInput(V); }

void ASULPlayerController::OnMove(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	if (APawn* P = GetPawn())
	{
		const FRotator Yaw(0.f, GetControlRotation().Yaw, 0.f);
		P->AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), Axis.Y);
		P->AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Axis.X);
	}
}

void ASULPlayerController::OnLook(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddYawInput(Axis.X);
	AddPitchInput(Axis.Y);
}

void ASULPlayerController::OnInteract()
{
	if (IsPaused()) return;
	if (ASULCharacter* C = Cast<ASULCharacter>(GetPawn()))
	{
		if (C->Interaction) C->Interaction->TryInteract();
	}
}

void ASULPlayerController::OnToggleUmbrella()
{
	if (IsPaused()) return;
	if (ASULCharacter* C = Cast<ASULCharacter>(GetPawn()))
	{
		C->ToggleUmbrella();
	}
}

void ASULPlayerController::OnTogglePause()
{
	SetPause(!IsPaused());
}

void ASULPlayerController::OnQuit()
{
	if (IsPaused())
	{
		UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
	}
}
