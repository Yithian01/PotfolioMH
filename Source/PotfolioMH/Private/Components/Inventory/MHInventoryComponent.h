#pragma once

#include "Components/ActorComponent.h"
#include "Data/Item/MHItemInstance.h"
#include "MHInventoryComponent.generated.h"

UCLASS(Blueprintable, meta = (BlueprintSpawnableComponent))
class POTFOLIOMH_API UMHInventoryComponent : public UActorComponent
{
    GENERATED_BODY()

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
    UFUNCTION(BlueprintCallable, Category = "Inventory|Items")
    bool PickupItem(const FMHItemInstance& NewItem, FGuid IgnoreItemUID);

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

    // Event
protected:
    UFUNCTION(BlueprintImplementableEvent, Category = "Inventory|UI")
    void OnInventoryRefreshRequested();


    // Internal cell validation
private:
    bool CanOccupyInventoryCells(FGuid ItemUID, FIntPoint StartPoint, FIntPoint ItemSize, FGuid IgnoreItemUID = FGuid()) const;

};