#include "Components/Equipment/MHEquipmentComponent.h"
#include "Components/Inventory/MHInventoryComponent.h"
#include "Components/Stats/MHPlayerStatComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Actor.h"
#include "Data/Item/MHItemDefinition.h"

#include "Net/UnrealNetwork.h"

bool UMHEquipmentComponent::TryUnequipItem(EMHEquipmentSlot TargetSlot, FGuid TargetItemUID, EMHEquipmentSlot& UnequipSlot, FGuid& UnequipItemUID)
{
    UnequipSlot = EMHEquipmentSlot::None;
    UnequipItemUID = FGuid();

    const FGuid* EquippedItemUID = EquipmentItems.Find(TargetSlot);
    if (!TargetItemUID.IsValid() || !EquippedItemUID || *EquippedItemUID != TargetItemUID)
    {
        return false;
    }

    UMHInventoryComponent* Inventory = GetOrCreateInventoryComponent();
    if (!IsValid(Inventory))
    {
        return false;
    }

    if (!RemoveEquipmentItem(TargetSlot))
    {
        return false;
    }

    if (!Inventory->TryAddEquipmentItem(TargetItemUID))
    {
        AddEquipmentItem(TargetSlot, TargetItemUID);
        return false;
    }

    RefreshItem(TargetSlot, FMHItemInstance{});

    UnequipSlot = TargetSlot;
    UnequipItemUID = TargetItemUID;
    return true;
}

bool UMHEquipmentComponent::DropEquipmentItem(EMHEquipmentSlot SlotType)
{
    if (!RemoveEquipmentItem(SlotType))
    {
        return false;
    }

    RefreshItem(SlotType, FMHItemInstance{});
    return true;
}

bool UMHEquipmentComponent::GetEquippedItemUID(EMHEquipmentSlot Slot, FGuid& ItemUID) const
{
    const FGuid* FoundItemUID = EquipmentItems.Find(Slot);
    if (!FoundItemUID)
    {
        ItemUID = FGuid();
        return false;
    }

    ItemUID = *FoundItemUID;
    return true;
}

bool UMHEquipmentComponent::IsTwoHandedItem(const FMHItemInstance& TargetItem) const
{
    const UMHItemDefinition* ItemDefinition = TargetItem.ItemDefinition.Get();
    if (!IsValid(ItemDefinition))
    {
        return false;
    }

    return ItemDefinition->UsesBothHands();
}

bool UMHEquipmentComponent::CanEquipItem(EMHEquipmentSlot TargetSlot, FGuid TargetItemUID, EMHEquipmentSlot& SwapSlot, FGuid& EquippedItemUID)
{
    SwapSlot = EMHEquipmentSlot::None;
    EquippedItemUID = FGuid();

    EMHEquipmentSlot FoundSlot = EMHEquipmentSlot::None;
    const bool bExist = FindCanEquipSlot(TargetSlot, FGuid(), FoundSlot);
    if (!bExist)
    {
        return false;
    }

    SwapSlot = FoundSlot;
    return !GetEquippedItemUID(SwapSlot, EquippedItemUID);
}

EMHWeaponBehaviorType UMHEquipmentComponent::GetCurrentWeaponBehaviorState(bool& bOutEquipLeftWeapon)
{
    bOutEquipLeftWeapon = false;

    FGuid RightWeaponUID;
    const bool bHasRightWeapon =
        GetEquippedItemUID(EMHEquipmentSlot::RightWeapon, RightWeaponUID) &&
        RightWeaponUID.IsValid();

    const bool bHasLeftWeapon =
        EquipmentItems.Contains(EMHEquipmentSlot::LeftWeapon);

    if (!bHasRightWeapon)
    {
        if (bHasLeftWeapon)
        {
            bOutEquipLeftWeapon = true;
            return EMHWeaponBehaviorType::OneHandedMelee;
        }

        return EMHWeaponBehaviorType::Unarmed;
    }

    UMHInventoryComponent* Inventory = GetOrCreateInventoryComponent();
    if (IsValid(Inventory))
    {
        const FMHItemInstance RightWeapon = Inventory->GetItemByUID(RightWeaponUID);
        if (IsTwoHandedItem(RightWeapon))
        {
            return EMHWeaponBehaviorType::TwoHandedMelee;
        }
    }

    if (bHasLeftWeapon)
    {
        return EMHWeaponBehaviorType::DualMelee;
    }

    return EMHWeaponBehaviorType::OneHandedMelee;
}


void UMHEquipmentComponent::AddEquipmentItem(EMHEquipmentSlot Slot, FGuid ItemUID)
{
    EquipmentItems.Add(Slot, ItemUID);
}

bool UMHEquipmentComponent::RemoveEquipmentItem(EMHEquipmentSlot TargetSlot)
{
    return EquipmentItems.Remove(TargetSlot) > 0;
}

UMHInventoryComponent* UMHEquipmentComponent::GetOrCreateInventoryComponent()
{
    if (IsValid(InventoryComponentRef.Get()))
    {
        return InventoryComponentRef.Get();
    }

    AActor* Owner = GetOwner();
    if (!IsValid(Owner))
    {
        return nullptr;
    }

    InventoryComponentRef = Owner->FindComponentByClass<UMHInventoryComponent>();
    return InventoryComponentRef.Get();
}

void UMHEquipmentComponent::RefreshItem( EMHEquipmentSlot ChangedSlot, const FMHItemInstance& EquipmentItem)
{
    AActor* Owner = GetOwner();
    if (!IsValid(Owner))
    {
        return;
    }

    UMHPlayerStatComponent* PlayerStats = Owner->FindComponentByClass<UMHPlayerStatComponent>();
    if (IsValid(PlayerStats))
    {
        PlayerStats->UpdateEquipmentModifiers(ChangedSlot, EquipmentItem);
    }

    const APawn* OwnerPawn = Cast<APawn>(Owner);
    if (IsValid(OwnerPawn) && OwnerPawn->IsLocallyControlled())
    {
        OnEquipmentChanged.Broadcast(ChangedSlot, EquipmentItem);
    }
}

bool UMHEquipmentComponent::EquipToInventoryItem(EMHEquipmentSlot TargetSlot, FGuid TargetItemUID)
{
    UMHInventoryComponent* Inventory = GetOrCreateInventoryComponent();
    if (!IsValid(Inventory))
    {
        return false;
    }

    EMHEquipmentSlot FindSlot = EMHEquipmentSlot::None;
    FindCanEquipSlot(TargetSlot, TargetItemUID, FindSlot);

    if (!Inventory->RemoveToInventory(TargetItemUID))
    {
        return false;
    }

    AddEquipmentItem(FindSlot, TargetItemUID);

    const FMHItemInstance EquipmentItem = Inventory->GetItemByUID(TargetItemUID);
    RefreshItem(FindSlot, EquipmentItem);
    return true;
}

bool UMHEquipmentComponent::SwapEquipToEquipItem(EMHEquipmentSlot TargetSlot, EMHEquipmentSlot OriginSlot, FGuid OriginItemUID)
{
    if (OriginSlot == EMHEquipmentSlot::None ||
        TargetSlot == EMHEquipmentSlot::None ||
        OriginSlot == TargetSlot ||
        !OriginItemUID.IsValid())
    {
        return false;
    }

    FGuid EquippedOriginUID;
    if (!GetEquippedItemUID(OriginSlot, EquippedOriginUID) ||
        EquippedOriginUID != OriginItemUID)
    {
        return false;
    }

    UMHInventoryComponent* Inventory = GetOrCreateInventoryComponent();
    if (!IsValid(Inventory))
    {
        return false;
    }

    const FMHItemInstance OriginItem = Inventory->GetItemByUID(OriginItemUID);
    if (OriginItem.ItemUID != OriginItemUID ||
        !IsValid(OriginItem.ItemDefinition.Get()))
    {
        return false;
    }

    if (TargetSlot == EMHEquipmentSlot::LeftWeapon && IsTwoHandedItem(OriginItem))
    {
        return false;
    }

    FGuid TargetItemUID;
    if (GetEquippedItemUID(TargetSlot, TargetItemUID))
    {
        const FMHItemInstance TargetItem = Inventory->GetItemByUID(TargetItemUID);
        if (!TargetItemUID.IsValid() ||
            TargetItem.ItemUID != TargetItemUID ||
            !IsValid(TargetItem.ItemDefinition.Get()))
        {
            return false;
        }

        if (OriginSlot == EMHEquipmentSlot::LeftWeapon && IsTwoHandedItem(TargetItem))
        {
            return false;
        }

        AddEquipmentItem(TargetSlot, OriginItemUID);
        AddEquipmentItem(OriginSlot, TargetItemUID);

        RefreshItem(TargetSlot, OriginItem);
        RefreshItem(OriginSlot, TargetItem);
        return true;
    }

    if (!RemoveEquipmentItem(OriginSlot))
    {
        return false;
    }

    AddEquipmentItem(TargetSlot, OriginItemUID);

    RefreshItem(OriginSlot, FMHItemInstance{});
    RefreshItem(TargetSlot, OriginItem);
    return true;
}



bool UMHEquipmentComponent::FindCanEquipSlot(
    EMHEquipmentSlot SlotType,
    FGuid TargetItemUID,
    EMHEquipmentSlot& FindSlot)
{
    if (SlotType == EMHEquipmentSlot::Ring)
    {
        FindSlot = EMHEquipmentSlot::LeftRing;
        if (!EquipmentItems.Contains(FindSlot))
        {
            return false;
        }

        if (!EquipmentItems.Contains(EMHEquipmentSlot::RightRing))
        {
            FindSlot = EMHEquipmentSlot::RightRing;
            return false;
        }

        return true;
    }

    const bool bIsWeaponSlot =
        SlotType == EMHEquipmentSlot::Weapon ||
        SlotType == EMHEquipmentSlot::LeftWeapon ||
        SlotType == EMHEquipmentSlot::RightWeapon;

    if (!bIsWeaponSlot)
    {
        FindSlot = SlotType;
        return EquipmentItems.Contains(FindSlot);
    }

    const FGuid* RightWeaponUID = EquipmentItems.Find(EMHEquipmentSlot::RightWeapon);
    const bool bHasRightWeapon = RightWeaponUID != nullptr;
    const bool bHasLeftWeapon = EquipmentItems.Contains(EMHEquipmentSlot::LeftWeapon);

    UMHInventoryComponent* Inventory = GetOrCreateInventoryComponent();

    if (IsValid(Inventory) && IsTwoHandedItem(Inventory->GetItemByUID(TargetItemUID)))
    {
        FindSlot = EMHEquipmentSlot::RightWeapon;
        return bHasRightWeapon || bHasLeftWeapon;
    }

    if (SlotType == EMHEquipmentSlot::Weapon)
    {
        FindSlot = EMHEquipmentSlot::LeftWeapon;
        return bHasRightWeapon;
    }

    FindSlot = EMHEquipmentSlot::RightWeapon;

    if (!bHasRightWeapon)
    {
        return false;
    }

    if (IsValid(Inventory) && IsTwoHandedItem(Inventory->GetItemByUID(*RightWeaponUID)))
    {
        return true;
    }

    if (!bHasLeftWeapon)
    {
        FindSlot = EMHEquipmentSlot::LeftWeapon;
        return false;
    }

    return true;
}



void UMHEquipmentComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(UMHEquipmentComponent, CurrentWeaponData);
    DOREPLIFETIME(UMHEquipmentComponent, CurrentWeaponBehaviorState);
}
