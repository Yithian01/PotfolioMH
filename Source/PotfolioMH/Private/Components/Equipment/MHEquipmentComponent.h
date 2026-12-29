#pragma once

#include "Components/ActorComponent.h"
#include "Data/Item/Equipment/MHEquipmentSlot.h"
#include "Data/Combat/MHWeaponBehaviorType.h"
#include "Data/Combat/MHMeleeBehaviorType.h"
#include "Data/Item/Core/MHItemInstance.h"
#include "Data/Item/Core/MHStorageType.h"
#include "MHEquipmentComponent.generated.h"

class UAnimMontage;
class UMHWeaponData;
class UStaticMesh;
class UMHItemDefinition;
class UStaticMeshComponent;
class UMHInventoryComponent;
class UMHPlayerStatComponent;

struct FMHEntryItem;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMHOnEquipmentChanged, EMHEquipmentSlot, ChangedSlot, FMHItemInstance, EquipmentItem);

UCLASS(Blueprintable, meta = (BlueprintSpawnableComponent))
class POTFOLIOMH_API UMHEquipmentComponent : public UActorComponent
{
    GENERATED_BODY()

    // Equipment initialization
public:
    bool RestoreEquipment(const TArray<FMHEntryItem>& SavedItems);

    // Equipment initialization helpers
private:
    bool ResolveEquipmentSlot(const FString& SlotKey, EMHEquipmentSlot& OutSlot) const;

    bool IsValidEquipmentSlot(EMHEquipmentSlot Slot, const FMHItemInstance& Item) const;

    bool ValidateWeaponSlots(const TMap<EMHEquipmentSlot, FGuid>& RestoredEquipment, const UMHInventoryComponent& Inventory) const;
    
    void ApplyRestoredEquipment(const TMap<EMHEquipmentSlot, FGuid>& PreviousEquipment, const UMHInventoryComponent& Inventory);


    // Equipment change notifications
public:
    UPROPERTY(BlueprintAssignable, BlueprintCallable, Category = "Equipment|Events")
    FMHOnEquipmentChanged OnEquipmentChanged;

    // Cached component references
private:
    UPROPERTY(Transient)
    TObjectPtr<UMHInventoryComponent> InventoryComponentRef = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UMHPlayerStatComponent> PlayerStatComponentRef = nullptr;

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

    UFUNCTION(BlueprintCallable, Category = "Equipment|Visual", meta = (ReturnDisplayName = "bSucceeded"))
    bool HandleUpdateEquipmentVisual(EMHEquipmentSlot UpdatedSlot);


    // Equipment Item UIDs by Slot
protected:
    UPROPERTY(BlueprintReadWrite, Category = "Equipment|Data", meta = (BlueprintProtected = "true"))
    TMap<EMHEquipmentSlot, FGuid> EquipmentItems;

    // Current weapon data
protected:
    UPROPERTY(Replicated, EditDefaultsOnly, BlueprintReadWrite, Category = "Equipment|Weapon", meta = (BlueprintProtected = "true"))
    TObjectPtr<UMHWeaponData> CurrentWeaponData = nullptr;

    // Visual
protected:
    UPROPERTY(Transient, BlueprintReadOnly, Category = "Equipment|Visual")
    TMap<EMHEquipmentSlot, TObjectPtr<UStaticMeshComponent>> EquipmentVisualSlots;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Equipment|Weapon")
    TObjectPtr<UMHWeaponData> UnarmedWeaponData = nullptr;

    // Equipment visual initialization
public:
    UFUNCTION(BlueprintCallable, Category = "Equipment|Visual|Initialization")
    void InitializeEquipmentVisualSlots(const TMap<EMHEquipmentSlot, UStaticMeshComponent*>& VisualSlots);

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

    UFUNCTION(BlueprintCallable, Category = "Equipment|Visual|Query", meta = (BlueprintProtected = "true"))
    void GetEquipmentInfoByUID(
        EMHEquipmentSlot EquipmentSlot,
        UStaticMesh*& EquipmentStaticMesh,
        FName& RightSocketName,
        FName& LeftSocketName,
        UMHWeaponData*& WeaponData
    );

    UFUNCTION(BlueprintCallable, Category = "Equipment|Visual", meta = (BlueprintProtected = "true"))
    void UpdateArmorVisual(EMHEquipmentSlot UpdatedSlot);

    UFUNCTION(BlueprintCallable, Category = "Equipment|Visual",
        meta = (BlueprintProtected = "true", ReturnDisplayName = "WeaponBehaviorState"))
    EMHWeaponBehaviorType UpdateWeaponVisual();

    // Internal weapon visual application
private:
    void ApplyWeaponVisual(
        EMHEquipmentSlot EquipmentSlot,
        UStaticMesh* WeaponMesh,
        FName SocketName
    );

    // Server equipment RPC
public:
    UFUNCTION(Server, Reliable, BlueprintCallable, Category = "Equipment|Network|Server")
    void C2S_UnequipItem(EMHEquipmentSlot TargetSlot, FGuid TargetItemUID );

    virtual void C2S_UnequipItem_Implementation(EMHEquipmentSlot TargetSlot, FGuid TargetItemUID);

    UFUNCTION(Server, Reliable, BlueprintCallable, Category = "Equipment|Network|Server")
    void C2S_EquipmentItem(
        EMHEquipmentSlot TargetSlot,
        EMHStorageType StorageType,
        EMHEquipmentSlot EquippedSlotType,
        FGuid TargetItemUID
    );

    virtual void C2S_EquipmentItem_Implementation(
        EMHEquipmentSlot TargetSlot,
        EMHStorageType StorageType,
        EMHEquipmentSlot EquippedSlotType,
        FGuid TargetItemUID
    );

    // Client equipment RPC
protected:
    UFUNCTION(Client, Reliable, BlueprintCallable, Category = "Equipment|Network|Client", meta = (BlueprintProtected = "true"))
    void S2C_UnequipItem(EMHEquipmentSlot TargetSlot, FGuid TargetItemUID);

    virtual void S2C_UnequipItem_Implementation(EMHEquipmentSlot TargetSlot, FGuid TargetItemUID);

    UFUNCTION(Client, Reliable, BlueprintCallable, Category = "Equipment|Network|Client", meta = (BlueprintProtected = "true"))
    void S2C_EquipmentItem(
        EMHEquipmentSlot TargetSlot,
        EMHStorageType StorageType,
        EMHEquipmentSlot EquippedSlotType,
        FGuid EquippedItemUID
    );

    virtual void S2C_EquipmentItem_Implementation(
        EMHEquipmentSlot TargetSlot,
        EMHStorageType StorageType,
        EMHEquipmentSlot EquippedSlotType,
        FGuid EquippedItemUID
    );


    // Network replication
public:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

};
