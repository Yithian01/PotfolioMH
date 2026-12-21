#pragma once

#include "Components/ActorComponent.h"
#include "Data/Item/MHEquipmentSlot.h"
#include "Data/Combat/MHWeaponBehaviorType.h"
#include "Data/Combat/MHMeleeBehaviorType.h"
#include "Data/Item/MHItemInstance.h"
#include "Data/Item/MHStorageType.h"
#include "MHEquipmentComponent.generated.h"

class UAnimMontage;
class UMHWeaponData;
class UMHInventoryComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMHOnEquipmentChanged, EMHEquipmentSlot, ChangedSlot, FMHItemInstance, EquipmentItem);

UCLASS(Blueprintable, meta = (BlueprintSpawnableComponent))
class POTFOLIOMH_API UMHEquipmentComponent : public UActorComponent
{
    GENERATED_BODY()


    // Equipment change notifications
public:
    UPROPERTY(BlueprintAssignable, BlueprintCallable, Category = "Equipment|Events")
    FMHOnEquipmentChanged OnEquipmentChanged;

    // Cached component references
private:
    UPROPERTY(Transient)
    TObjectPtr<UMHInventoryComponent> InventoryComponentRef = nullptr;

    // Equipment actions
public:
    UFUNCTION(BlueprintCallable, Category = "Equipment|Action", meta = (ReturnDisplayName = "bSucceeded"))
    bool TryEquipItem(EMHEquipmentSlot TargetSlot, EMHStorageType StorageType, EMHEquipmentSlot EquippedSlotType, FGuid TargetItemUID, EMHEquipmentSlot& EquippedSlot, EMHStorageType& ItemStorageType, EMHEquipmentSlot& ItemEquippedSlotType, FGuid& EquippedItemUID);

    UFUNCTION(BlueprintCallable, Category = "Equipment|Action", meta = (ReturnDisplayName = "bSucceeded"))
    bool TryUnequipItem(EMHEquipmentSlot TargetSlot, FGuid TargetItemUID, EMHEquipmentSlot& UnequipSlot, FGuid& UnequipItemUID);

    UFUNCTION(BlueprintCallable, Category = "Equipment|Action", meta = (ReturnDisplayName = "bSucceeded"))
    bool DropEquipmentItem(EMHEquipmentSlot SlotType);

    // Equipment queries
public:
    EMHWeaponBehaviorType GetWeaponBehaviorState() const
    {
        return CurrentWeaponBehaviorState;
    }

    UMHWeaponData* GetCurrentWeaponData() const
    {
        return CurrentWeaponData.Get();
    }

    bool IsLeftWeaponEquipped() const
    {
        return bEquipLeftWeapon;
    }

    UFUNCTION(BlueprintPure, Category = "Equipment|Query", meta = (ReturnDisplayName = "bSucceeded"))
    bool GetEquippedItemUID(EMHEquipmentSlot Slot, FGuid& ItemUID) const;

    UFUNCTION(BlueprintPure, Category = "Equipment|Query", meta = (ReturnDisplayName = "bIsTwoHanded"))
    bool IsTwoHandedItem(const FMHItemInstance& TargetItem) const;

    UFUNCTION(BlueprintPure, Category = "Equipment|Visual|Query", meta = (ReturnDisplayName = "CurrentWeaponBehaviorState"))
    EMHWeaponBehaviorType GetCurrentWeaponBehaviorState(UPARAM(DisplayName = "bEquipLeftWeapon") bool& bOutEquipLeftWeapon);

    UFUNCTION(BlueprintPure, Category = "Equipment|Query", meta = (ReturnDisplayName = "bCanEquip"))
    bool CanEquipItem(EMHEquipmentSlot TargetSlot, FGuid TargetItemUID, EMHEquipmentSlot& SwapSlot, FGuid& EquippedItemUID);

    UFUNCTION(BlueprintPure, Category = "Equipment|Visual|Query")
    UAnimMontage* GetMeleeWeaponMontage(EMHMeleeBehaviorType BehaviorType, bool& bSucceeded) const;

    // Equipment Item UIDs by Slot
protected:
    UPROPERTY(BlueprintReadWrite, Category = "Equipment|Data", meta = (BlueprintProtected = "true"))
    TMap<EMHEquipmentSlot, FGuid> EquipmentItems;

    // Current weapon data
protected:
    UPROPERTY(Replicated, EditDefaultsOnly, BlueprintReadWrite, Category = "Equipment|Weapon", meta = (BlueprintProtected = "true"))
    TObjectPtr<UMHWeaponData> CurrentWeaponData = nullptr;

    // Weapon state
protected:
    UPROPERTY(BlueprintReadWrite, Category = "Equipment|Weapon", meta = (BlueprintProtected = "true"))
    bool bEquipLeftWeapon = false;

    UPROPERTY(Replicated, BlueprintReadWrite, Category = "Equipment|Weapon", meta = (BlueprintProtected = "true"))
    EMHWeaponBehaviorType CurrentWeaponBehaviorState = EMHWeaponBehaviorType::Unarmed;



    // Equipment slot updates
protected:
    UFUNCTION(BlueprintCallable, Category = "Equipment|Internal", meta = (BlueprintProtected = "true"))
    void AddEquipmentItem(EMHEquipmentSlot Slot, FGuid ItemUID);

    UFUNCTION(BlueprintCallable, Category = "Equipment|Internal", meta = (BlueprintProtected = "true", ReturnDisplayName = "bSucceeded"))
    bool RemoveEquipmentItem(EMHEquipmentSlot TargetSlot);

    UFUNCTION(BlueprintPure, Category = "Equipment|Internal|Reference", meta = (BlueprintProtected = "true", ReturnDisplayName = "InventoryComponentRef"))
    UMHInventoryComponent* GetOrCreateInventoryComponent();

    UFUNCTION(BlueprintCallable, Category = "Equipment|Internal", meta = (BlueprintProtected = "true", AutoCreateRefTerm = "EquipmentItem"))
    void RefreshItem(EMHEquipmentSlot ChangedSlot, const FMHItemInstance& EquipmentItem);

    UFUNCTION(BlueprintCallable, Category = "Equipment|Internal|Action", meta = (BlueprintProtected = "true", ReturnDisplayName = "bSucceeded"))
    bool EquipToInventoryItem(EMHEquipmentSlot TargetSlot, FGuid TargetItemUID);

    UFUNCTION(BlueprintCallable, Category = "Equipment|Internal|Action", meta = (BlueprintProtected = "true", ReturnDisplayName = "bSucceeded"))
    bool SwapEquipToEquipItem(EMHEquipmentSlot TargetSlot, EMHEquipmentSlot OriginSlot, FGuid OriginItemUID);

    UFUNCTION(BlueprintCallable, Category = "Equipment|Internal|Action", meta = (BlueprintProtected = "true", ReturnDisplayName = "bSucceeded"))
    bool SwapEquipToInventoryWeapon(FGuid InventoryItem, EMHEquipmentSlot TargetSlot);
    
    UFUNCTION(BlueprintCallable, Category = "Equipment|Internal|Action", meta = (BlueprintProtected = "true", ReturnDisplayName = "bSucceeded"))
    bool SwapEquipToInventoryItem(EMHEquipmentSlot EquippedSlot, FGuid EquippedItemUID, FGuid InventoryItemUID);

    


protected:
    UFUNCTION(BlueprintPure, Category = "Equipment|Internal|Query", meta = (BlueprintProtected = "true", ReturnDisplayName = "bExist"))
    bool FindCanEquipSlot(EMHEquipmentSlot SlotType, FGuid TargetItemUID, EMHEquipmentSlot& FindSlot);
    UFUNCTION(BlueprintCallable, Category = "Equipment|Internal|Query", meta = (BlueprintProtected = "true", ReturnDisplayName = "bCanEquip"))
    bool CanEquipWeaponsToInventory(FGuid IgnoreItemUID, EMHEquipmentSlot TargetSlot, bool& bSwapLeftSlot, bool& bSwapRightSlot);



    // Network replication
public:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

};
