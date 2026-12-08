#pragma once
#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "SULInteractable.generated.h"

UINTERFACE(MinimalAPI)
class USULInteractable : public UInterface
{
	GENERATED_BODY()
};

class SIGNALUNDERLIGHTS_API ISULInteractable
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Interaction")
	void Interact(AActor* InstigatorActor);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Interaction")
	FText GetInteractPrompt() const;
};
