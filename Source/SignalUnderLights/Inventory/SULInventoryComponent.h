#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SULInventoryComponent.generated.h"

/** One held item (the umbrella) plus up to three bag slots. Items are plain FName ids. */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class SIGNALUNDERLIGHTS_API USULInventoryComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	USULInventoryComponent();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Inventory")
	TSoftObjectPtr<UObject> HeldItem;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Inventory")
	TArray<FName> BagSlots;

	UFUNCTION(BlueprintCallable, Category="Inventory")
	bool TryHold(FName ItemId);

	UFUNCTION(BlueprintCallable, Category="Inventory")
	void ClearHeld();

	UFUNCTION(BlueprintCallable, Category="Inventory")
	bool HasHeld() const { return !HeldItem.IsNull() || HeldItemId != NAME_None; }

	UFUNCTION(BlueprintPure, Category="Inventory")
	bool IsHolding(FName ItemId) const { return HeldItemId == ItemId; }

	/** Puts ItemId into the first empty bag slot. False if the bag is full. */
	UFUNCTION(BlueprintCallable, Category="Inventory")
	bool AddToBag(FName ItemId);

	UFUNCTION(BlueprintPure, Category="Inventory")
	int32 CountInBag(FName ItemId) const;

	UFUNCTION(BlueprintPure, Category="Inventory")
	bool IsBagFull() const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Inventory")
	FName HeldItemId = NAME_None;
};
