#include "Components/Inventory/MHInventoryComponent.h"
#include "Components/Equipment/MHEquipmentComponent.h"
#include "Utils/MHComponentUtils.h"
#include "Data/Item/Affix/MHAffixRow.h"
#include "Data/Item/Core/MHItemDefinition.h"

#include "GameFramework/Pawn.h"
#include "Engine/GameInstance.h"
#include "Engine/DataTable.h"

#include "GameSubSystem/MHItemDefinitionSubsystem.h"

#include "WebApi/MHCharacterInGameData.h"


// Inventory initialization
bool UMHInventoryComponent::RestoreInventory(const TArray<FMHEntryItem>& SavedItems)
{
    const AActor* Owner = GetOwner();

    if (!IsValid(Owner) || !Owner->HasAuthority())
    {
        return false;
    }

    const UGameInstance* GameInstance = Owner->GetGameInstance();

    if (!IsValid(GameInstance))
    {
        return false;
    }

    const UMHItemDefinitionSubsystem* ItemSubsystem = GameInstance->GetSubsystem<UMHItemDefinitionSubsystem>();

    if (!IsValid(ItemSubsystem) || !ItemSubsystem->IsReady())
    {
        return false;
    }

    TArray<FMHItemInstance> RestoredOwnedItems;
    TMap<FGuid, FIntPoint> RestoredInventoryItems;
    TMap<int32, FGuid> RestoredOccupants;
    TSet<FGuid> RegisteredUIDs;

    RestoredOwnedItems.Reserve(SavedItems.Num());
    RegisteredUIDs.Reserve(SavedItems.Num());

    for (const FMHEntryItem& SavedItem : SavedItems)
    {
        if (!SavedItem.ItemUid.IsValid())
        {
            return false;
        }

        if (RegisteredUIDs.Contains(SavedItem.ItemUid))
        {
            return false;
        }

        FMHItemInstance Item;

        if (!BuildItemInstance(SavedItem, *ItemSubsystem, Item))
        {
            return false;
        }

        if (SavedItem.Location == TEXT("bag"))
        {
            const FIntPoint StartPoint(SavedItem.GridX, SavedItem.GridY);

            if (!SavedItem.SlotKey.IsEmpty())
            {
                return false;
            }

            if (!RegisterInventoryCells(
                Item,
                StartPoint,
                RestoredOccupants))
            {
                return false;
            }

            RestoredInventoryItems.Add(
                Item.ItemUID,
                StartPoint
            );
        }
        else if (SavedItem.Location == TEXT("equipped"))
        {
            if (SavedItem.SlotKey.IsEmpty() ||
                SavedItem.GridX != INDEX_NONE ||
                SavedItem.GridY != INDEX_NONE)
            {
                return false;
            }
        }
        else
        {
            return false;
        }

        RegisteredUIDs.Add(Item.ItemUID);

        RestoredOwnedItems.Add(MoveTemp(Item));
    }

    OwnedItems = MoveTemp(RestoredOwnedItems);
    InventoryItems = MoveTemp(RestoredInventoryItems);
    InventoryIndexByUID = MoveTemp(RestoredOccupants);

    return true;
}

bool UMHInventoryComponent::BuildItemInstance(const FMHEntryItem& SavedItem, const UMHItemDefinitionSubsystem& ItemSubsystem, FMHItemInstance& OutItem) const
{
    if (SavedItem.DefinitionKey.IsEmpty() ||
        SavedItem.Quantity <= 0 ||
        SavedItem.ItemLevel < 0)
    {
        return false;
    }

    const FName ItemId(*SavedItem.DefinitionKey);

    UMHItemDefinition* Definition = ItemSubsystem.FindItemDefinition(ItemId);

    if (!IsValid(Definition))
    {
        UE_LOG(LogTemp, Warning,
            TEXT("Unkown item definition: %s"),
            *SavedItem.DefinitionKey);

        return false;
    }

    if (!Definition->Stackable && SavedItem.Quantity > 1)
    {
        return false;
    }

    const UEnum* QualityEnum = StaticEnum<EMHItemQuality>();

    const int64 QualityValue = QualityEnum->GetValueByNameString(SavedItem.QualityKey);

    if (QualityValue == INDEX_NONE ||
        QualityValue == QualityEnum->GetMaxEnumValue())
    {
        return false;
    }

    OutItem.ItemUID = SavedItem.ItemUid;
    OutItem.ItemDefinition = Definition;
    OutItem.Quantity = SavedItem.Quantity;
    OutItem.ItemLevel = SavedItem.ItemLevel;
    OutItem.Quality = static_cast<EMHItemQuality>(QualityValue);

    if (!RestoreItemAffixes(SavedItem, OutItem))
    {
        return false;
    }

    return true;
}

bool UMHInventoryComponent::RestoreItemAffixes(const FMHEntryItem& SavedItem, FMHItemInstance& OutItem) const
{
    OutItem.RolledAffixes.Reset();

    if (SavedItem.RolledAffixes.IsEmpty())
    {
        return true;
    }

    if (!IsValid(AffixDataTable.Get()))
    {
        return false;
    }

    const UEnum* StatEnum = StaticEnum<EMHItemStatType>();

    const UEnum* OperationEnum = StaticEnum<EMHStatModifierOp>();

    for (const FMHEntryAffix& SavedAffix : SavedItem.RolledAffixes)
    {
        const FName RowName(*SavedAffix.AffixRowKey);

        const FMHAffixRow* AffixRow = AffixDataTable->FindRow<FMHAffixRow>(
                RowName,
                TEXT("RestoreItemAffixes")
            );

        if (!AffixRow)
        {
            return false;
        }

        FMHRolledAffix RolledAffix;

        RolledAffix.AffixRow.DataTable = AffixDataTable.Get();
        RolledAffix.AffixRow.RowName = RowName;

        for (const FMHEntryModifier& SavedModifier : SavedAffix.Modifiers)
        {
            const int64 StatValue = StatEnum->GetValueByNameString(SavedModifier.StatKey);

            const int64 OperationValue =  OperationEnum->GetValueByNameString(SavedModifier.OperationKey);

            if (StatValue == INDEX_NONE ||
                StatValue == StatEnum->GetMaxEnumValue() ||
                StatValue == static_cast<int64>(EMHItemStatType::None))
            {
                return false;
            }

            if (OperationValue == INDEX_NONE ||
                OperationValue == OperationEnum->GetMaxEnumValue())
            {
                return false;
            }

            if (!FMath::IsFinite(SavedModifier.StatValue))
            {
                return false;
            }

            FMHStatModifier Modifier;

            Modifier.StatType = static_cast<EMHItemStatType>(StatValue);

            Modifier.Operation = static_cast<EMHStatModifierOp>(OperationValue);

            Modifier.Value = SavedModifier.StatValue;

            RolledAffix.Modifiers.Add(Modifier);
        }

        OutItem.RolledAffixes.Add(MoveTemp(RolledAffix));
    }

    return true;
}

bool UMHInventoryComponent::RegisterInventoryCells(const FMHItemInstance& Item, FIntPoint StartPoint, TMap<int32, FGuid>& OutOccupants) const
{
    const UMHItemDefinition* Definition = Item.ItemDefinition.Get();

    if (!IsValid(Definition))
    {
        return false;
    }

    const FIntPoint ItemSize = Definition->ItemSize;

    if (StartPoint.X < 0 || StartPoint.Y < 0 ||
        ItemSize.X <= 0 || ItemSize.Y <= 0)
    {
        return 0;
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
            const int64 CellIndex = static_cast<int64>(Y) * MaxWidth + X;

            if (CellIndex > MAX_int32)
            {
                return false;
            }

            const int32 Index = static_cast<int32>(CellIndex);

            if (OutOccupants.Contains(Index))
            {
                return false;
            }

            OutOccupants.Add(Index, Item.ItemUID);
        }
    }

    return true;

}

void UMHInventoryComponent::RefreshInventory()
{
    const APawn* OwnerPawn = Cast<APawn>(GetOwner());
    if (!IsValid(OwnerPawn) || !OwnerPawn->IsLocallyControlled())
    {
        return;
    }

    OnInventoryUpdate.Broadcast();
}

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
    RefreshInventory();

    return bSucceeded;
}

bool UMHInventoryComponent::TryAddEquipmentItem(FGuid TargetItemUID)
{
    FIntPoint StartPoint;
    if (!FindFirstAvailableSlot(TargetItemUID, FIntPoint::ZeroValue, FGuid(), StartPoint))
    {
        return false;
    }

    if (!MoveItem(TargetItemUID, StartPoint))
    {
        return false;
    }

    RefreshInventory();
    return true;
}

TMap<int32, FMHItemInstance> UMHInventoryComponent::GetInvnetoryItems() const
{
    TMap<int32, FMHItemInstance> ItemsByCellIndex;
    ItemsByCellIndex.Reserve(InventoryIndexByUID.Num());

    for (const TPair<int32, FGuid>& Cell : InventoryIndexByUID)
    {
        ItemsByCellIndex.Add(Cell.Key, GetItemByUID(Cell.Value));
    }

    return ItemsByCellIndex;
}

bool UMHInventoryComponent::DropItem(FGuid TargetItemUID)
{
    if (!RemoveItemIndexOrAll(TargetItemUID, true))
    {
        return false;
    }

    RefreshInventory();
    return true;
}

bool UMHInventoryComponent::RemoveToInventory(FGuid TargetItemUID)
{
    if (!RemoveItemIndexOrAll(TargetItemUID, false))
    {
        return false;
    }

    RefreshInventory();
    return true;
}

bool UMHInventoryComponent::TryRemoveItem(FGuid TargetItemUID)
{
    FIntPoint StartPoint;
    if (!GetStartPointByUID(TargetItemUID, StartPoint))
    {
        return false;
    }

    const FIntPoint ItemSize = GetItemSizeByUID(TargetItemUID);
    if (ItemSize.X <= 0 || ItemSize.Y <= 0)
    {
        return false;
    }

    if (!RemoveInventoryItem(StartPoint, ItemSize, TargetItemUID))
    {
        return false;
    }

    RefreshInventory();
    return true;
}

bool UMHInventoryComponent::CanPlaceWeapon(FGuid LeftItemUID, FGuid RightItemUID, FGuid IgnoreItemUID, bool& bCanPlaceLeft, bool& bCanPlaceRight)
{
    bCanPlaceLeft = false;
    bCanPlaceRight = false;

    TGuardValue<TMap<FGuid, FIntPoint>> RestoreItemPositions(
        InventoryItems, TMap<FGuid, FIntPoint>(InventoryItems));

    TGuardValue<TMap<int32, FGuid>> RestoreOccupiedCells(
        InventoryIndexByUID, TMap<int32, FGuid>(InventoryIndexByUID));

    if (IgnoreItemUID.IsValid())
    {
        RemoveItemIndexOrAll(IgnoreItemUID, false);
    }

    if (LeftItemUID.IsValid())
    {
        FIntPoint LeftStartPoint;
        if (!FindFirstAvailableSlot(
            LeftItemUID, FIntPoint::ZeroValue, FGuid(), LeftStartPoint))
        {
            return false;
        }

        if (!MoveItem(LeftItemUID, LeftStartPoint))
        {
            return false;
        }
    }

    bCanPlaceLeft = LeftItemUID.IsValid();
    bCanPlaceRight = RightItemUID.IsValid();

    if (!bCanPlaceRight)
    {
        return true;
    }

    FIntPoint RightStartPoint;
    return FindFirstAvailableSlot(RightItemUID, FIntPoint::ZeroValue, FGuid(), RightStartPoint);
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

bool UMHInventoryComponent::RemoveInventoryItem(FIntPoint StartPoint, FIntPoint ItemSize, FGuid TargetItemUID)
{
    bool bSucceeded = true;

    for (int32 OffsetY = 0; OffsetY < ItemSize.Y; ++OffsetY)
    {
        for (int32 OffsetX = 0; OffsetX < ItemSize.X; ++OffsetX)
        {
            const int32 X = StartPoint.X + OffsetX;
            const int32 Y = StartPoint.Y + OffsetY;
            const int32 CellIndex = Y * MaxWidth + X;

            if (InventoryIndexByUID.Remove(CellIndex) == 0)
            {
                bSucceeded = false;
            }
        }
    }

    if (InventoryItems.Remove(TargetItemUID) == 0)
    {
        bSucceeded = false;
    }

    const int32 ItemIndex = FindItemIndexByUID(TargetItemUID);
    if (ItemIndex != INDEX_NONE)
    {
        OwnedItems.RemoveAt(ItemIndex);
    }

    return bSucceeded;
}

bool UMHInventoryComponent::TryMoveInventoryItem(FGuid ItemUID, FIntPoint StartPoint)
{
    if (!CanPlaceItem(ItemUID, StartPoint))
    {
        return false;
    }

    const bool bMoved = MoveItem(ItemUID, StartPoint);
    RefreshInventory();

    return bMoved;
}

void UMHInventoryComponent::S2C_UpdateInventoryItem_Implementation(FGuid ItemUID, FIntPoint ItemStartPoint, EMHStorageType StorageType, EMHEquipmentSlot EquippedSlotType)
{
    UpdateInventoryItem(
        ItemUID,
        ItemStartPoint,
        StorageType,
        EquippedSlotType
    );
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
UMHEquipmentComponent* UMHInventoryComponent::GetOrCreateEquipmentComponent()
{
    return MHComponentUtils::GetOrCacheComponent(GetOwner(), EquipmentComponentRef);
}

bool UMHInventoryComponent::UpdateInventoryItem(FGuid ItemUID, FIntPoint StartPoint, EMHStorageType StorageType, EMHEquipmentSlot EquippedSlotType)
{
    if (!ItemUID.IsValid())
    {
        return false;
    }

    switch (StorageType)
    {
        case EMHStorageType::Inventory:
        {
            if (!InventoryItems.Contains(ItemUID))
            {
                return false;
            }

            return TryMoveInventoryItem(ItemUID, StartPoint);
        }

        case EMHStorageType::Equipment:
        {
            UMHEquipmentComponent* EquipmentComponent =
                GetOrCreateEquipmentComponent();

            if (!IsValid(EquipmentComponent))
            {
                return false;
            }

            EMHEquipmentSlot UnequipSlot = EMHEquipmentSlot::None;
            FGuid UnequipItemUID;

            if (!EquipmentComponent->TryUnequipItem(
                EquippedSlotType,
                ItemUID,
                UnequipSlot,
                UnequipItemUID))
            {
                return false;
            }

            if (!EquipmentComponent->HandleUpdateEquipmentVisual(UnequipSlot))
            {
                UE_LOG(LogTemp, Warning,
                    TEXT("Failed to update equipment visual after unequipping item %s."),
                    *UnequipItemUID.ToString());
            }

            return true;
        }

        default:
        {
            return false;
        }
    }
}

void UMHInventoryComponent::C2S_UpdateInventoryItem_Implementation(FGuid ItemUID, FIntPoint TargetStartPoint, EMHStorageType StorageType, EMHEquipmentSlot EquippedSlotType)
{
    const APawn* OwnerPawn = Cast<APawn>(GetOwner());
    if (!IsValid(OwnerPawn))
    {
        return;
    }

    const bool bSucceeded = UpdateInventoryItem(
        ItemUID,
        TargetStartPoint,
        StorageType,
        EquippedSlotType
    );

    if (!bSucceeded)
    {
        RefreshInventory();
        return;
    }

    if (OwnerPawn->IsLocallyControlled())
    {
        return;
    }

    S2C_UpdateInventoryItem(
        ItemUID,
        TargetStartPoint,
        StorageType,
        EquippedSlotType
    );
}
