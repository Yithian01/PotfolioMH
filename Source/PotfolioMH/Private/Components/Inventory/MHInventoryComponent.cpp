#include "Components/Inventory/MHInventoryComponent.h"
#include "Data/Item/MHItemDefinition.h"

FMHItemInstance UMHInventoryComponent::GetItemByUID(FGuid ItemUID) const
{
    const int32 ItemIndex = FindItemIndexByUID(ItemUID);
    if (ItemIndex == INDEX_NONE)
    {
        return FMHItemInstance{};
    }

    return OwnedItems[ItemIndex];
}

FIntPoint UMHInventoryComponent::GetItemSizeByUID(FGuid ItemUID) const
{
    const int32 ItemIndex = FindItemIndexByUID(ItemUID);
    if (ItemIndex == INDEX_NONE)
    {
        return FIntPoint(-1, -1);
    }

    const UMHItemDefinition* Definition = OwnedItems[ItemIndex].ItemDefinition.Get();
    if (!IsValid(Definition))
    {
        return FIntPoint(-1, -1);
    }

    return Definition->ItemSize;
}

bool UMHInventoryComponent::GetStartPointByUID(FGuid ItemUID, FIntPoint& FoundStartPoint) const
{
    const FIntPoint* StartPoint = InventoryItems.Find(ItemUID);
    if (StartPoint == nullptr)
    {
        FoundStartPoint = FIntPoint::ZeroValue;
        return false;
    }

    FoundStartPoint = *StartPoint;
    return true;
}

bool UMHInventoryComponent::FindFirstAvailableSlot(FGuid TargetItemUID, FIntPoint TargetItemSize, FGuid IgnoreItemUID, FIntPoint& StartPoint) const
{
    StartPoint = FIntPoint(-1, -1);
    
    if (!TargetItemUID.IsValid())
    {
        return false;
    }

    FIntPoint ItemSize = TargetItemSize;

    const int32 ItemIndex = FindItemIndexByUID(TargetItemUID);
    if (ItemIndex != INDEX_NONE)
    {
        const UMHItemDefinition* Definition = OwnedItems[ItemIndex].ItemDefinition.Get();
        if (IsValid(Definition))
        {
            ItemSize = Definition->ItemSize;
        }
    }

    if (ItemSize.X <= 0 || ItemSize.Y <= 0 ||
        ItemSize.X > MaxWidth || ItemSize.Y > MaxHeight)
    {
        return false;
    }

    const int32 LastStartX = MaxWidth - ItemSize.X;
    const int32 LastStartY = MaxHeight - ItemSize.Y;

    for (int32 Y = 0; Y <= LastStartY; ++Y)
    {
        for (int32 X = 0; X <= LastStartX; ++X)
        {
            const FIntPoint Candidate(X, Y);
            if (CanOccupyInventoryCells(TargetItemUID, Candidate, ItemSize, IgnoreItemUID))
            {
                StartPoint = Candidate;
                return true;
            }
        }
    }

    return false;
}

bool UMHInventoryComponent::PickupItem(const FMHItemInstance& NewItem, FGuid IgnoreItemUID)
{
    const UMHItemDefinition* Definition = NewItem.ItemDefinition.Get();
    if (!IsValid(Definition))
    {
        return false;
    }

    // 기존 BP의 일반 습득은 다른 아이템의 점유 칸을 무시하지 않는다.
    const FGuid NoIgnoredItemUID;
    FIntPoint StartPoint;
    if (!FindFirstAvailableSlot(
        NewItem.ItemUID,
        Definition->ItemSize,
        NoIgnoredItemUID,
        StartPoint))
    {
        return false;
    }

    const bool bSucceeded = AddItem(NewItem, StartPoint);
    OnInventoryRefreshRequested();

    return bSucceeded;
}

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

bool UMHInventoryComponent::RemoveItemIndexOrAll(FGuid TargetItemUID, bool bIsDrop)
{
    for (auto CellItem = InventoryIndexByUID.CreateIterator(); CellItem; ++CellItem)
    {
        if (CellItem.Value() == TargetItemUID)
        {
            CellItem.RemoveCurrent();
        }
    }

    InventoryItems.Remove(TargetItemUID);

    if (bIsDrop)
    {
        const int32 ItemIndex = FindItemIndexByUID(TargetItemUID);
        if (ItemIndex != INDEX_NONE)
        {
            OwnedItems.RemoveAt(ItemIndex);
        }
    }

    return true;
}

bool UMHInventoryComponent::MoveItem(FGuid TargetItemUID, FIntPoint TargetStartPoint)
{
    const FIntPoint ItemSize = GetItemSizeByUID(TargetItemUID);
    if (ItemSize.X <= 0 || ItemSize.Y <= 0)
    {
        return false;
    }
    
    if (ItemSize.X > MaxWidth || ItemSize.Y > MaxHeight)
    {
        return false;
    }
   
    if (TargetStartPoint.X < 0 || TargetStartPoint.Y < 0 ||
        TargetStartPoint.X > MaxWidth - ItemSize.X ||
        TargetStartPoint.Y > MaxHeight - ItemSize.Y)
    {
        return false;
    }

    if (!RemoveItemIndexOrAll(TargetItemUID, false))
    {
        return false;
    }

    InventoryItems.Add(TargetItemUID, TargetStartPoint);

    const int32 EndX = TargetStartPoint.X + ItemSize.X;
    const int32 EndY = TargetStartPoint.Y + ItemSize.Y;

    for (int32 Y = TargetStartPoint.Y; Y < EndY; ++Y)
    {
        for (int32 X = TargetStartPoint.X; X < EndX; ++X)
        {
            const int32 CellIndex = Y * MaxWidth + X;
            InventoryIndexByUID.Add(CellIndex, TargetItemUID);
        }
    }

    return true;
}

bool UMHInventoryComponent::AddItem(const FMHItemInstance& NewItem, FIntPoint AddStartPoint)
{
    const FGuid ItemUID = NewItem.ItemUID;
    if (!ItemUID.IsValid() || FindItemIndexByUID(ItemUID) != INDEX_NONE)
    {
        return false;
    }

    const UMHItemDefinition* Definition = NewItem.ItemDefinition.Get();
    if (!IsValid(Definition))
    {
        return false;
    }

    if (!CanOccupyInventoryCells(ItemUID, AddStartPoint, Definition->ItemSize))
    {
        return false;
    }

    const int32 AddedIndex = OwnedItems.Add(NewItem);

    if (!MoveItem(ItemUID, AddStartPoint))
    {
        OwnedItems.RemoveAt(AddedIndex);
        return false;
    }

    return true;
}

bool UMHInventoryComponent::CanOccupyInventoryCells(FGuid ItemUID, FIntPoint StartPoint, FIntPoint ItemSize, FGuid IgnoreItemUID) const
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

            if (OccupantUID == nullptr || *OccupantUID == ItemUID)
            {
                continue;
            }

            if (IgnoreItemUID.IsValid() && *OccupantUID == IgnoreItemUID)
            {
                continue;
            }

            return false;
        }
    }

    return true;
}
