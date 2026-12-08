#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SULInteractionComponent.generated.h"

/** Traces from the owner's eyes every frame, remembers the interactable in focus, forwards E to it. */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class SIGNALUNDERLIGHTS_API USULInteractionComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	USULInteractionComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction")
	float TraceDistance = 240.f;

	UFUNCTION(BlueprintCallable, Category="Interaction")
	void TryInteract();

	/** Prompt of the interactable currently in focus (empty if none). Used by the HUD. */
	UFUNCTION(BlueprintPure, Category="Interaction")
	FText GetFocusPrompt() const;

	UFUNCTION(BlueprintPure, Category="Interaction")
	AActor* GetFocusedActor() const { return Focused; }

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	AActor* FindFocusInteractable() const;

	UPROPERTY(Transient)
	TObjectPtr<AActor> Focused;
};
