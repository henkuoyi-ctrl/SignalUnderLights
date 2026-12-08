#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SULCharacter.generated.h"

class USULInteractionComponent;
class USULInventoryComponent;
class UCameraComponent;
class UStaticMeshComponent;
class USceneComponent;

/** First-person walker. Holds at most one item; the umbrella is drawn as a simple cone + shaft attached to the camera. */
UCLASS()
class SIGNALUNDERLIGHTS_API ASULCharacter : public ACharacter
{
	GENERATED_BODY()
public:
	ASULCharacter();

	static const FName UmbrellaId;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="SUL")
	TObjectPtr<UCameraComponent> FirstPersonCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="SUL")
	TObjectPtr<USULInteractionComponent> Interaction;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="SUL")
	TObjectPtr<USULInventoryComponent> Inventory;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="SUL")
	bool bUmbrellaOpen = false;

	UFUNCTION(BlueprintCallable, Category="SUL")
	void ToggleUmbrella();

	/** Force the umbrella pose (used when giving the umbrella back, and by the shot director). */
	UFUNCTION(BlueprintCallable, Category="SUL")
	void SetUmbrellaOpen(bool bOpen, bool bSnap = false);

	UFUNCTION(BlueprintPure, Category="SUL")
	bool IsHoldingUmbrella() const;

	/** 0 = closed, 1 = open; animated. */
	UFUNCTION(BlueprintPure, Category="SUL")
	float GetUmbrellaOpenAlpha() const { return UmbrellaAlpha; }

	// --- Held umbrella visual (placeholder geometry, coloured by material) ---
	UPROPERTY(VisibleAnywhere, Category="SUL|Umbrella")
	TObjectPtr<USceneComponent> UmbrellaPivot;

	UPROPERTY(VisibleAnywhere, Category="SUL|Umbrella")
	TObjectPtr<UStaticMeshComponent> UmbrellaHandle;

	UPROPERTY(VisibleAnywhere, Category="SUL|Umbrella")
	TObjectPtr<UStaticMeshComponent> UmbrellaShaft;

	UPROPERTY(VisibleAnywhere, Category="SUL|Umbrella")
	TObjectPtr<UStaticMeshComponent> UmbrellaCanopy;

	UPROPERTY(EditAnywhere, Category="SUL|Umbrella")
	FLinearColor UmbrellaColor = FLinearColor(0.62f, 0.31f, 0.03f);

	UPROPERTY(EditAnywhere, Category="SUL|Umbrella")
	float UmbrellaAnimSpeed = 5.f;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	void ApplyUmbrellaPose(float Alpha);

	float UmbrellaAlpha = 0.f;
};
