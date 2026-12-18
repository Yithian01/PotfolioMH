#include "Components/Equipment/MHEquipmentComponent.h"
#include "Components/Inventory/MHInventoryComponent.h"
#include "Components/Stats/MHPlayerStatComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Actor.h"
#include "Data/Item/MHItemDefinition.h"
#include "Data/Combat/Weapon/MHMeleeWeaponData.h"
#include "Animation/AnimMontage.h"


#include "Net/UnrealNetwork.h"

bool UMHEquipmentComponent::TryEquipItem(
    EMHEquipmentSlot TargetSlot, EMHStorageType StorageType, EMHEquipmentSlot EquippedSlotType, FGuid TargetItemUID,
    EMHEquipmentSlot& EquippedSlot, EMHStorageType& ItemStorageType, EMHEquipmentSlot& ItemEquippedSlotType, FGuid& EquippedItemUID)
{
    EquippedSlot = TargetSlot;
    ItemStorageType = StorageType;
    ItemEquippedSlotType = EquippedSlotType;
    EquippedItemUID = TargetItemUID;

    if (TargetSlot == EMHEquipmentSlot::None || !TargetItemUID.IsValid())
    {
        return false;
    }

    if (StorageType == EMHStorageType::Equipment)
    {
        return SwapEquipToEquipItem(TargetSlot, EquippedSlotType, TargetItemUID);
    }

    if (StorageType != EMHStorageType::Inventory)
    {
        return false;
    }

    EMHEquipmentSlot ResolvedSlot = EMHEquipmentSlot::None;
    const bool bNeedsSwap = FindCanEquipSlot(TargetSlot, TargetItemUID, ResolvedSlot);

    if (!bNeedsSwap)
    {
        return EquipToInventoryItem(TargetSlot, TargetItemUID);
    }

    FGuid PreviouslyEquippedUID;
    GetEquippedItemUID(ResolvedSlot, PreviouslyEquippedUID);

    return SwapEquipToInventoryItem(ResolvedSlot, PreviouslyEquippedUID, TargetItemUID);
}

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

UAnimMontage* UMHEquipmentComponent::GetMeleeWeaponMontage(EMHMeleeBehaviorType BehaviorType, bool& bSucceeded) const
{
    bSucceeded = false;

    const UMHMeleeWeaponData* MeleeWeaponData = Cast<UMHMeleeWeaponData>(CurrentWeaponData.Get());

    if (!IsValid(MeleeWeaponData))
    {
        return nullptr;
    }

    UAnimMontage* Montage = nullptr;

    switch (BehaviorType)
    {
    case EMHMeleeBehaviorType::ComboAttack:
        Montage = MeleeWeaponData->ComboAttackMontage.Get();
        break;

    case EMHMeleeBehaviorType::ChargeAttack:
        Montage = MeleeWeaponData->ChargeAttackMontage.Get();
        break;

    case EMHMeleeBehaviorType::Dodge:
        Montage = MeleeWeaponData->DodgeMontage.Get();
        break;

    default:
        return nullptr;
    }

    bSucceeded = IsValid(Montage);
    return Montage;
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

bool UMHEquipmentComponent::SwapEquipToInventoryWeapon(FGuid InventoryItem, EMHEquipmentSlot TargetSlot)
{
    const EMHEquipmentSlot LeftSlot = EMHEquipmentSlot::LeftWeapon;
    const EMHEquipmentSlot RightSlot = EMHEquipmentSlot::RightWeapon;

    if (!InventoryItem.IsValid())
    {
        return false;
    }

    if (TargetSlot == EMHEquipmentSlot::Weapon)
    {
        EMHEquipmentSlot ResolvedSlot = EMHEquipmentSlot::None;
        FindCanEquipSlot(TargetSlot, InventoryItem, ResolvedSlot);
        TargetSlot = ResolvedSlot;
    }

    if (TargetSlot != LeftSlot && TargetSlot != RightSlot)
    {
        return false;
    }

    UMHInventoryComponent* Inventory = GetOrCreateInventoryComponent();
    if (!IsValid(Inventory))
    {
        return false;
    }

    FIntPoint StartPoint;
    if (!Inventory->GetStartPointByUID(InventoryItem, StartPoint))
    {
        return false;
    }

    const FMHItemInstance IncomingItem = Inventory->GetItemByUID(InventoryItem);
    if (IncomingItem.ItemUID != InventoryItem ||
        !IsValid(IncomingItem.ItemDefinition.Get()))
    {
        return false;
    }

    bool bSwapLeftSlot = false;
    bool bSwapRightSlot = false;
    if (!CanEquipWeaponsToInventory(
        InventoryItem, TargetSlot, bSwapLeftSlot, bSwapRightSlot))
    {
        return false;
    }

    FGuid LeftItemUID;
    FGuid RightItemUID;
    const bool bHasLeftItem = GetEquippedItemUID(LeftSlot, LeftItemUID);
    const bool bHasRightItem = GetEquippedItemUID(RightSlot, RightItemUID);

    // 장착 대상에 기존 무기가 있으면 그 무기도 반드시 회수 대상이어야 한다.
    if ((TargetSlot == LeftSlot && bHasLeftItem && !bSwapLeftSlot) ||
        (TargetSlot == RightSlot && bHasRightItem && !bSwapRightSlot))
    {
        return false;
    }

    if (!Inventory->RemoveToInventory(InventoryItem))
    {
        return false;
    }

    if (bSwapLeftSlot && !Inventory->TryAddEquipmentItem(LeftItemUID))
    {
        const bool bRestored = Inventory->TryAddEquipmentItem(InventoryItem);
        ensureMsgf(bRestored, TEXT("Failed to restore incoming weapon to inventory."));
        return false;
    }

    if (bSwapRightSlot && !Inventory->TryAddEquipmentItem(RightItemUID))
    {
        // 오른손 배치에 실패하면 앞서 인벤토리에 넣은 왼손 무기도 되돌린다.
        if (bSwapLeftSlot)
        {
            const bool bRemoved = Inventory->RemoveToInventory(LeftItemUID);
            ensureMsgf(bRemoved, TEXT("Failed to roll back left weapon placement."));
        }

        const bool bRestored = Inventory->TryAddEquipmentItem(InventoryItem);
        ensureMsgf(bRestored, TEXT("Failed to restore incoming weapon to inventory."));
        return false;
    }

    // 인벤토리 배치가 모두 성공한 뒤 최종 장비 상태를 반영한다.
    if (bSwapLeftSlot)
    {
        RemoveEquipmentItem(LeftSlot);
    }

    if (bSwapRightSlot)
    {
        RemoveEquipmentItem(RightSlot);
    }

    AddEquipmentItem(TargetSlot, InventoryItem);

    if (bSwapLeftSlot && TargetSlot != LeftSlot)
    {
        RefreshItem(LeftSlot, FMHItemInstance{});
    }

    if (bSwapRightSlot && TargetSlot != RightSlot)
    {
        RefreshItem(RightSlot, FMHItemInstance{});
    }

    RefreshItem(TargetSlot, IncomingItem);
    return true;
}

bool UMHEquipmentComponent::SwapEquipToInventoryItem(EMHEquipmentSlot EquippedSlot, FGuid EquippedItemUID, FGuid InventoryItemUID)
{
    if (EquippedSlot == EMHEquipmentSlot::None || !InventoryItemUID.IsValid())
    {
        return false;
    }

    if (EquippedSlot == EMHEquipmentSlot::LeftWeapon ||
        EquippedSlot == EMHEquipmentSlot::RightWeapon)
    {
        return SwapEquipToInventoryWeapon(InventoryItemUID, EquippedSlot);
    }

    FGuid CurrentEquippedUID;
    if (!EquippedItemUID.IsValid() ||
        EquippedItemUID == InventoryItemUID ||
        !GetEquippedItemUID(EquippedSlot, CurrentEquippedUID) ||
        CurrentEquippedUID != EquippedItemUID)
    {
        return false;
    }

    UMHInventoryComponent* Inventory = GetOrCreateInventoryComponent();
    if (!IsValid(Inventory))
    {
        return false;
    }

    FIntPoint InventoryStartPoint;
    if (!Inventory->GetStartPointByUID(InventoryItemUID, InventoryStartPoint))
    {
        return false;
    }

    const FMHItemInstance IncomingItem = Inventory->GetItemByUID(InventoryItemUID);
    if (IncomingItem.ItemUID != InventoryItemUID ||
        !IsValid(IncomingItem.ItemDefinition.Get()))
    {
        return false;
    }

    FIntPoint AvailableStartPoint;
    if (!Inventory->FindFirstAvailableSlot(
        EquippedItemUID,
        FIntPoint::ZeroValue,
        InventoryItemUID,
        AvailableStartPoint))
    {
        return false;
    }

    if (!Inventory->RemoveToInventory(InventoryItemUID))
    {
        return false;
    }

    if (!Inventory->TryAddEquipmentItem(EquippedItemUID))
    {
        const bool bRestored = Inventory->TryAddEquipmentItem(InventoryItemUID);
        ensureMsgf(bRestored, TEXT("Failed to restore inventory item %s after equipment swap."), *InventoryItemUID.ToString());
        return false;
    }

    AddEquipmentItem(EquippedSlot, InventoryItemUID);
    RefreshItem(EquippedSlot, IncomingItem);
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

bool UMHEquipmentComponent::CanEquipWeaponsToInventory(FGuid IgnoreItemUID, EMHEquipmentSlot TargetSlot, bool& bSwapLeftSlot, bool& bSwapRightSlot)
{
    bSwapLeftSlot = false;
    bSwapRightSlot = false;

    const EMHEquipmentSlot LeftSlot = EMHEquipmentSlot::LeftWeapon;
    const EMHEquipmentSlot RightSlot = EMHEquipmentSlot::RightWeapon;

    if (!IgnoreItemUID.IsValid() ||
        (TargetSlot != LeftSlot && TargetSlot != RightSlot))
    {
        return false;
    }

    UMHInventoryComponent* Inventory = GetOrCreateInventoryComponent();
    if (!IsValid(Inventory))
    {
        return false;
    }

    const FMHItemInstance IncomingItem = Inventory->GetItemByUID(IgnoreItemUID);
    if (IncomingItem.ItemUID != IgnoreItemUID ||
        !IsValid(IncomingItem.ItemDefinition.Get()))
    {
        return false;
    }

    const bool bIncomingUsesBothHands = IsTwoHandedItem(IncomingItem);

    if (bIncomingUsesBothHands && TargetSlot == LeftSlot)
    {
        return false;
    }

    FGuid LeftItemUID;
    FGuid RightItemUID;
    GetEquippedItemUID(LeftSlot, LeftItemUID);
    GetEquippedItemUID(RightSlot, RightItemUID);

    if (!bIncomingUsesBothHands)
    {
        if (TargetSlot == RightSlot)
        {
            LeftItemUID.Invalidate();
        }
        else if (RightItemUID.IsValid())
        {
            const FMHItemInstance RightItem = Inventory->GetItemByUID(RightItemUID);
            if (RightItem.ItemUID != RightItemUID ||
                !IsValid(RightItem.ItemDefinition.Get()))
            {
                return false;
            }

            if (!IsTwoHandedItem(RightItem))
            {
                RightItemUID.Invalidate();
            }
        }
    }

    bool bReturnLeft = false;
    bool bReturnRight = false;
    if (!Inventory->CanPlaceWeapon(
        LeftItemUID,
        RightItemUID,
        IgnoreItemUID,
        bReturnLeft,
        bReturnRight))
    {
        return false;
    }

    bSwapLeftSlot = bReturnLeft;
    bSwapRightSlot = bReturnRight;
    return true;
}





void UMHEquipmentComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(UMHEquipmentComponent, CurrentWeaponData);
    DOREPLIFETIME(UMHEquipmentComponent, CurrentWeaponBehaviorState);
}
