#include "Inventory/SULInventoryComponent.h"

USULInventoryComponent::USULInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	BagSlots.SetNum(3);
}

bool USULInventoryComponent::TryHold(FName ItemId)
{
	if (ItemId.IsNone() || HeldItemId != NAME_None) return false;
	HeldItemId = ItemId;
	return true;
}

void USULInventoryComponent::ClearHeld()
{
	HeldItemId = NAME_None;
	HeldItem.Reset();
}

bool USULInventoryComponent::AddToBag(FName ItemId)
{
	if (ItemId.IsNone()) return false;
	for (FName& Slot : BagSlots)
	{
		if (Slot.IsNone())
		{
			Slot = ItemId;
			return true;
		}
	}
	return false;
}

int32 USULInventoryComponent::CountInBag(FName ItemId) const
{
	int32 N = 0;
	for (const FName& Slot : BagSlots)
	{
		if (Slot == ItemId) ++N;
	}
	return N;
}

bool USULInventoryComponent::IsBagFull() const
{
	for (const FName& Slot : BagSlots)
	{
		if (Slot.IsNone()) return false;
	}
	return true;
}
