#pragma once

#include "Components/ActorComponent.h"
#include "Data/Item/Core/MHItemInstance.h"
#include "Data/Item/Equipment/MHEquipmentSlot.h"
#include "Data/Item/Core/MHStorageType.h"
#include "MHInventoryComponent.generated.h"

class UMHEquipmentComponent;
class UMHItemDefinitionSubsystem;
class UDataTable;
struct FMHEntryItem;

class UMHEquipmentComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMHInventoryUpdated);

UCLASS(Blueprintable, meta = (BlueprintSpawnableComponent))
class POTFOLIOMH_API UMHInventoryComponent : public UActorComponent
{
    GENERATED_BODY()

    // Inventory data references
protected:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory|Data")
    TObjectPtr<UDataTable> AffixDataTable = nullptr;

    // Inventory initialization
public:
    bool RestoreInventory(const TArray<FMHEntryItem>& SavedItems);

    // Inventory initialization helpers
private:
    bool BuildItemInstance(
        const FMHEntryItem& SavedItem,
        const UMHItemDefinitionSubsystem& ItemSubsystem,
        FMHItemInstance& OutItem
    ) const;

    bool RestoreItemAffixes(
        const FMHEntryItem& SavedItem,
        FMHItemInstance& OutItem
    ) const;

    bool RegisterInventoryCells(
        const FMHItemInstance& Item,
        FIntPoint StartPoint,
        TMap<int32, FGuid>& OutOccupants
    ) const;

    // Component references
private:
    UPROPERTY(Transient)
    TObjectPtr<UMHEquipmentComponent> EquipmentComponentRef = nullptr;

    // Inventory UI notifications
public:
    UPROPERTY(BlueprintAssignable, Category = "Inventory|UI")
    FMHInventoryUpdated OnInventoryUpdate;

    // Inventory UI refresh
public:
    UFUNCTION(BlueprintCallable, Category = "Inventory|UI")
    void RefreshInventory();

    // Inventory grid settings
protected:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory|Settings", meta = (ClampMin = "1"))
    int32 MaxWidth = 10;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory|Settings", meta = (ClampMin = "1"))
    int32 MaxHeight = 4;

    // Owned item instances
protected:
    UPROPERTY(BlueprintReadWrite, Category = "Inventory|Items", meta = (BlueprintProtected = "true"))
    TArray<FMHItemInstance> OwnedItems;

    // Inventory placement
protected:
    UPROPERTY(BlueprintReadWrite, Category = "Inventory|Placement", meta = (BlueprintProtected = "true"))
    TMap<FGuid, FIntPoint> InventoryItems;

    UPROPERTY(BlueprintReadWrite, Category = "Inventory|Placement", meta = (BlueprintProtected = "true"))
    TMap<int32, FGuid> InventoryIndexByUID;

    // Item queries
public:
    UFUNCTION(BlueprintPure, Category = "Inventory|Items")
    FMHItemInstance GetItemByUID(FGuid ItemUID) const;

    UFUNCTION(BlueprintPure, Category = "Inventory|Items")
    FIntPoint GetItemSizeByUID(FGuid ItemUID) const;

    UFUNCTION(BlueprintPure, Category = "Inventory|Items")
    bool GetStartPointByUID(FGuid ItemUID, FIntPoint& FoundStartPoint) const;

    UFUNCTION(BlueprintCallable, BlueprintPure = false, Category = "Inventory|Placement")
    bool FindFirstAvailableSlot(FGuid TargetItemUID, FIntPoint TargetItemSize, FGuid IgnoreItemUID, FIntPoint& StartPoint) const;

    // Action
public:
    UFUNCTION(BlueprintCallable, Category = "Inventory|Action")
    bool PickupItem(const FMHItemInstance& NewItem, FGuid IgnoreItemUID);

    UFUNCTION(BlueprintCallable, Category = "Inventory|Action")
    bool TryAddEquipmentItem(FGuid TargetItemUID);

    UFUNCTION(BlueprintPure, Category = "Inventory|Action")
    TMap<int32, FMHItemInstance> GetInvnetoryItems() const;

    UFUNCTION(BlueprintCallable, Category = "Inventory|Action")
    bool DropItem(FGuid TargetItemUID);

    UFUNCTION(BlueprintCallable, Category = "Inventory|Action")
    bool RemoveToInventory(FGuid TargetItemUID);

    UFUNCTION(BlueprintCallable, Category = "Inventory|Action")
    bool TryRemoveItem(FGuid TargetItemUID);

    UFUNCTION(BlueprintCallable, Category = "Inventory|Action", meta = (ReturnDisplayName = "Can Place"))
    bool CanPlaceWeapon(FGuid LeftItemUID, FGuid RightItemUID, FGuid IgnoreItemUID, bool& bCanPlaceLeft, bool& bCanPlaceRight);

    // Placement query for the child Blueprint
protected:
    UFUNCTION(BlueprintPure, Category = "Inventory|Internal", meta = (BlueprintProtected = "true"))
    bool CanPlaceItem(FGuid ItemUID, FIntPoint StartPoint) const;

    UFUNCTION(BlueprintPure, Category = "Inventory|Internal", meta = (BlueprintProtected = "true"))
    int32 FindItemIndexByUID(FGuid ItemUID) const;

    UFUNCTION(BlueprintCallable, Category = "Inventory|Internal", meta = (BlueprintProtected = "true"))
    bool RemoveItemIndexOrAll(FGuid TargetItemUID, bool bIsDrop);

    UFUNCTION(BlueprintCallable, Category = "Inventory|Internal", meta = (BlueprintProtected = "true"))
    bool MoveItem(FGuid TargetItemUID, FIntPoint TargetStartPoint);

    UFUNCTION(BlueprintCallable, Category = "Inventory|Internal", meta = (BlueprintProtected = "true"))
    bool AddItem(const FMHItemInstance& NewItem, FIntPoint AddStartPoint);

    UFUNCTION(BlueprintCallable, Category = "Inventory|Internal", meta = (BlueprintProtected = "true"))
    bool RemoveInventoryItem(FIntPoint StartPoint, FIntPoint ItemSize, FGuid TargetItemUID);

    UFUNCTION(BlueprintCallable, Category = "Inventory|Internal", meta = (BlueprintProtected = "true"))
    bool TryMoveInventoryItem(FGuid ItemUID, FIntPoint StartPoint);

    UFUNCTION(BlueprintPure, Category = "Inventory|Internal", meta = (BlueprintProtected = "true"))
    UMHEquipmentComponent* GetOrCreateEquipmentComponent();

    UFUNCTION(BlueprintCallable, Category = "Inventory|Internal", meta = (BlueprintProtected = "true"))
    bool UpdateInventoryItem(
        FGuid ItemUID,
        FIntPoint StartPoint,
        EMHStorageType StorageType,
        EMHEquipmentSlot EquippedSlotType
    );

    // Server inventory RPC
public:
    UFUNCTION(Server, Reliable, BlueprintCallable, Category = "Inventory|Network|Server")
    void C2S_UpdateInventoryItem(
        FGuid ItemUID,
        FIntPoint TargetStartPoint,
        EMHStorageType StorageType,
        EMHEquipmentSlot EquippedSlotType
    );

    virtual void C2S_UpdateInventoryItem_Implementation(
        FGuid ItemUID,
        FIntPoint TargetStartPoint,
        EMHStorageType StorageType,
        EMHEquipmentSlot EquippedSlotType
    );


    // Client inventory RPC
protected:
    UFUNCTION(Client, Reliable, BlueprintCallable, Category = "Inventory|Network|Client", meta = (BlueprintProtected = "true"))
    void S2C_UpdateInventoryItem(
        FGuid ItemUID,
        FIntPoint ItemStartPoint,
        EMHStorageType StorageType,
        EMHEquipmentSlot EquippedSlotType
    );

    virtual void S2C_UpdateInventoryItem_Implementation(
        FGuid ItemUID,
        FIntPoint ItemStartPoint,
        EMHStorageType StorageType,
        EMHEquipmentSlot EquippedSlotType
    );


    // Internal cell validation
private:
    bool CanOccupyInventoryCells(FGuid ItemUID, FIntPoint StartPoint, FIntPoint ItemSize, FGuid IgnoreItemUID = FGuid()) const;

};