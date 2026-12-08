#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputActionValue.h"
#include "SULPlayerController.generated.h"

class UInputMappingContext;
class UInputAction;

UCLASS()
class SIGNALUNDERLIGHTS_API ASULPlayerController : public APlayerController
{
	GENERATED_BODY()
public:
	ASULPlayerController();

	UPROPERTY(EditDefaultsOnly, Category="Input")
	TObjectPtr<UInputMappingContext> DefaultMapping;

	UPROPERTY(EditDefaultsOnly, Category="Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, Category="Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditDefaultsOnly, Category="Input")
	TObjectPtr<UInputAction> InteractAction;

	UPROPERTY(EditDefaultsOnly, Category="Input")
	TObjectPtr<UInputAction> UmbrellaAction;

	UPROPERTY(EditDefaultsOnly, Category="Input")
	TObjectPtr<UInputAction> PauseAction;

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

	void OnMove(const FInputActionValue& Value);
	void OnLook(const FInputActionValue& Value);
	void OnInteract();
	void OnToggleUmbrella();
	void OnTogglePause();
	void OnQuit();

	void LegacyMoveForward(float V);
	void LegacyMoveRight(float V);
	void LegacyTurn(float V);
	void LegacyLookUp(float V);
};
