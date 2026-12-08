#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SULEndingTrigger.generated.h"

class UBoxComponent;

UENUM(BlueprintType)
enum class ESULEndingCondition : uint8
{
	/** Stay inside the shop for StaySeconds. */
	StayInShop,
	/** Arrive on the far kerb while the walk signal is on, holding the umbrella. */
	CrossOnGreenWithUmbrella
};

/** Box volume that reports the soft ending to the world state when its condition holds. */
UCLASS()
class SIGNALUNDERLIGHTS_API ASULEndingTrigger : public AActor
{
	GENERATED_BODY()
public:
	ASULEndingTrigger();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UBoxComponent> Box;

	UPROPERTY(EditAnywhere, Category="SUL")
	ESULEndingCondition Condition = ESULEndingCondition::StayInShop;

	UPROPERTY(EditAnywhere, Category="SUL")
	float StaySeconds = 4.f;

protected:
	virtual void Tick(float DeltaSeconds) override;
	float Inside = 0.f;
};
