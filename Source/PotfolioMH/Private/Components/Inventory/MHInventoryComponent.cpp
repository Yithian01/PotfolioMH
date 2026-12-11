#include "Components/Inventory/MHInventoryComponent.h"
#include "Data/Item/MHItemDefinition.h"

bool UMHInventoryComponent::CanPlaceItem(FGuid ItemUID, FIntPoint StartPoint) const
{
    const int32 ItemIndex = FindItemIndexByUID(ItemUID);
    if (ItemIndex == INDEX_NONE)
    {
        return false;
    }

    const UMHItemDefinition* Definition = OwnedItems[ItemIndex].ItemDefinition.Get();
    if (!IsValid(Definition))
    {
        return false;
    }

    return CanOccupyInventoryCells(ItemUID, StartPoint, Definition->ItemSize);
}

int32 UMHInventoryComponent::FindItemIndexByUID(FGuid ItemUID) const
{
    if (!ItemUID.IsValid())
    {
        return INDEX_NONE;
    }

    for (int32 Index = 0; Index < OwnedItems.Num(); ++Index)
    {
        if (OwnedItems[Index].ItemUID == ItemUID)
        {
            return Index;
        }
    }

    return INDEX_NONE;
}

bool UMHInventoryComponent::CanOccupyInventoryCells(FGuid ItemUID, FIntPoint StartPoint, FIntPoint ItemSize) const
{
    if (StartPoint.X < 0 || StartPoint.Y < 0 || ItemSize.X <= 0 || ItemSize.Y <= 0)
    {
        return false;
    }

    if (ItemSize.X > MaxWidth || ItemSize.Y > MaxHeight)
    {
        return false;
    }

    if (StartPoint.X > MaxWidth - ItemSize.X ||
        StartPoint.Y > MaxHeight - ItemSize.Y)
    {
        return false;
    }

    const int32 EndX = StartPoint.X + ItemSize.X;
    const int32 EndY = StartPoint.Y + ItemSize.Y;

    for (int32 Y = StartPoint.Y; Y < EndY; ++Y)
    {
        for (int32 X = StartPoint.X; X < EndX; ++X)
        {
            const int32 CellIndex = Y * MaxWidth + X;
            const FGuid* OccupantUID = InventoryIndexByUID.Find(CellIndex);

            if (OccupantUID && *OccupantUID != ItemUID)
            {
                return false;
            }
        }
    }

    return true;
}
