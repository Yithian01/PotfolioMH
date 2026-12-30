#include "Components/Equipment/MHEquipmentComponent.h"
#include "Components/Inventory/MHInventoryComponent.h"
#include "Components/Stats/Player/MHPlayerStatComponent.h"
#include "Utils/MHComponentUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Actor.h"
#include "Data/Item/Core/MHItemDefinition.h"
#include "Data/Combat/Weapon/MHMeleeWeaponData.h"
#include "Components/StaticMeshComponent.h"
#include "Components/Combat/MHCombatComponent.h"
#include "Animation/AnimMontage.h"

#include "Net/UnrealNetwork.h"
#include "Characters/Player/MHPlayerCharacter.h"
#include "WebApi/MHCharacterInGameData.h"

// Equipment initialization
bool UMHEquipmentComponent::RestoreEquipment(const TArray<FMHEntryItem>& SavedItems)
{
    AActor* Owner = GetOwner();

    if (!IsValid(Owner) || !Owner->HasAuthority())
    {
        return false;
    }

    UMHInventoryComponent* Inventory = GetOrCreateInventoryComponent();

    if (!IsValid(Inventory))
    {
        return false;
    }

    UMHPlayerStatComponent* PlayerStats = MHComponentUtils::GetOrCacheComponent(Owner, PlayerStatComponentRef);

    if (!IsValid(PlayerStats))
    {
        return false;
    }

    TMap<EMHEquipmentSlot, FGuid> RestoredEquipment;
    TSet<FGuid> EquippedUIDs;

    for (const FMHEntryItem& SavedItem : SavedItems)
    {
        if (SavedItem.Location == TEXT("bag"))
        {
            continue;
        }

        if (SavedItem.Location != TEXT("equipped"))
        {
            return false;
        }

        if (!SavedItem.ItemUid.IsValid() || EquippedUIDs.Contains(SavedItem.ItemUid))
        {
            return false;
        }

        EMHEquipmentSlot Slot = EMHEquipmentSlot::None;

        if (!ResolveEquipmentSlot(SavedItem.SlotKey, Slot))
        {
            return false;
        }

        if (RestoredEquipment.Contains(Slot))
        {
            return false;
        }

        const FMHItemInstance Item = Inventory->GetItemByUID(SavedItem.ItemUid);

        if (Item.ItemUID != SavedItem.ItemUid || !IsValid(Item.ItemDefinition.Get()))
        {
            return false;
        }

        if (Item.ItemDefinition->ItemId != FName(*SavedItem.DefinitionKey))
        {
            return false;
        }

        FIntPoint StartPoint;

        if (Inventory->GetStartPointByUID(SavedItem.ItemUid, StartPoint))
        {
            return false;
        }

        if (!IsValidEquipmentSlot(Slot, Item))
        {
            return false;
        }

        RestoredEquipment.Add(Slot, Item.ItemUID);
        EquippedUIDs.Add(Item.ItemUID);
    }

    if (!ValidateWeaponSlots(RestoredEquipment, *Inventory))
    {
        return false;
    }

    const TMap<EMHEquipmentSlot, FGuid> PreviousEquipment = EquipmentItems;

    EquipmentItems = MoveTemp(RestoredEquipment);

    ApplyRestoredEquipment(PreviousEquipment, *Inventory);

    return true;
}

bool UMHEquipmentComponent::ResolveEquipmentSlot(const FString& SlotKey, EMHEquipmentSlot& OutSlot) const
{
    static const TMap<FString, EMHEquipmentSlot> SlotMap =
    {
        { TEXT("right_weapon"), EMHEquipmentSlot::RightWeapon },
        { TEXT("left_weapon"),  EMHEquipmentSlot::LeftWeapon },
        { TEXT("right_ring"),   EMHEquipmentSlot::RightRing },
        { TEXT("left_ring"),    EMHEquipmentSlot::LeftRing },
        { TEXT("helmet"),       EMHEquipmentSlot::Helmet },
        { TEXT("armor"),        EMHEquipmentSlot::Armor },
        { TEXT("gloves"),       EMHEquipmentSlot::Gloves },
        { TEXT("boots"),        EMHEquipmentSlot::Boots },
        { TEXT("amulet"),       EMHEquipmentSlot::Amulet },
        { TEXT("belt"),         EMHEquipmentSlot::Belt }
    };

    OutSlot = EMHEquipmentSlot::None;

    const EMHEquipmentSlot* FoundSlot = SlotMap.Find(SlotKey);

    if (!FoundSlot)
    {
        return false;
    }

    OutSlot = *FoundSlot;

    return true;
}

bool UMHEquipmentComponent::IsValidEquipmentSlot(EMHEquipmentSlot Slot, const FMHItemInstance& Item) const
{
    const UMHItemDefinition* Definition = Item.ItemDefinition.Get();

    if (!IsValid(Definition))
    {
        return false;
    }

    switch (Definition->ItemType)
    {
    case EMHItemType::Weapon:
    {
        if (IsTwoHandedItem(Item))
        {
            return Slot == EMHEquipmentSlot::RightWeapon;
        }

        return Slot == EMHEquipmentSlot::RightWeapon ||
            Slot == EMHEquipmentSlot::LeftWeapon;
    }

    case EMHItemType::Helmet:
        return Slot == EMHEquipmentSlot::Helmet;

    case EMHItemType::Armor:
        return Slot == EMHEquipmentSlot::Armor;

    case EMHItemType::Gloves:
        return Slot == EMHEquipmentSlot::Gloves;

    case EMHItemType::Boots:
        return Slot == EMHEquipmentSlot::Boots;

    case EMHItemType::Belt:
        return Slot == EMHEquipmentSlot::Belt;

    case EMHItemType::Amulet:
        return Slot == EMHEquipmentSlot::Amulet;

    case EMHItemType::Ring:
        return Slot == EMHEquipmentSlot::LeftRing ||
            Slot == EMHEquipmentSlot::RightRing;

    default:
        return false;
    }
}

bool UMHEquipmentComponent::ValidateWeaponSlots(const TMap<EMHEquipmentSlot, FGuid>& RestoredEquipment, const UMHInventoryComponent& Inventory) const
{
    const FGuid* RightWeaponUID = RestoredEquipment.Find(EMHEquipmentSlot::RightWeapon);

    if (!RightWeaponUID)
    {
        return true;
    }

    const FMHItemInstance RightWeapon = Inventory.GetItemByUID(*RightWeaponUID);

    if (!IsValid(RightWeapon.ItemDefinition.Get()))
    {
        return false;
    }

    if (IsTwoHandedItem(RightWeapon) &&  RestoredEquipment.Contains(EMHEquipmentSlot::LeftWeapon))
    {
        return false;
    }

    return true;
}

void UMHEquipmentComponent::ApplyRestoredEquipment(const TMap<EMHEquipmentSlot, FGuid>& PreviousEquipment, const UMHInventoryComponent& Inventory)
{
    // Remove previous equipment modifiers
    for (const TPair<EMHEquipmentSlot, FGuid>& Pair : PreviousEquipment)
    {
        if (!EquipmentItems.Contains(Pair.Key))
        {
            RefreshItem(Pair.Key, FMHItemInstance());
        }
    }

    // Apply restored equipment modifiers
    for (const TPair<EMHEquipmentSlot, FGuid>& Pair : EquipmentItems)
    {
        const FMHItemInstance Item = Inventory.GetItemByUID(Pair.Value);

        RefreshItem(Pair.Key, Item);
    }

    // Update weapon visuals and behavior state
    CurrentWeaponBehaviorState = UpdateWeaponVisual();

    // Update armor visuals
    UpdateArmorVisual(EMHEquipmentSlot::Helmet);
}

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

void UMHEquipmentComponent::GetEquipmentInfoByUID(EMHEquipmentSlot EquipmentSlot, UStaticMesh*& EquipmentStaticMesh, FName& RightSocketName, FName& LeftSocketName, UMHWeaponData*& WeaponData)
{
    EquipmentStaticMesh = nullptr;
    RightSocketName = NAME_None;
    LeftSocketName = NAME_None;
    WeaponData = nullptr;

    FGuid ItemUID;

    if (!GetEquippedItemUID(EquipmentSlot, ItemUID))
    {
        return;
    }

    if (!ItemUID.IsValid())
    {
        return;
    }

    UMHInventoryComponent* Inventory = GetOrCreateInventoryComponent();

    if (!IsValid(Inventory))
    {
        return;
    }

    const FMHItemInstance Item = Inventory->GetItemByUID(ItemUID);

    UMHItemDefinition* ItemDefinition = Item.ItemDefinition.Get();

    if (!IsValid(ItemDefinition))
    {
        return;
    }

    if (!ItemDefinition->GetEquipmentVisualInfo(
        EquipmentStaticMesh,
        RightSocketName,
        LeftSocketName))
    {
        return;
    }


    FDataTableRowHandle BaseRow;

    ItemDefinition->GetMeleeEquipmentStats(
        BaseRow,
        WeaponData
    );
}

bool UMHEquipmentComponent::HandleUpdateEquipmentVisual(EMHEquipmentSlot UpdatedSlot)
{
    switch (UpdatedSlot)
    {
        case EMHEquipmentSlot::Weapon:
        case EMHEquipmentSlot::RightWeapon:
        case EMHEquipmentSlot::LeftWeapon:
        {
            // Update weapon visuals and behavior state
            CurrentWeaponBehaviorState = UpdateWeaponVisual();

            // Find owner
            AActor* Owner = GetOwner();
            if (!IsValid(Owner))
            {
                return false;
            }

            // Find combat component
            UMHCombatComponent* CombatComponent =
                Owner->FindComponentByClass<UMHCombatComponent>();

            if (!IsValid(CombatComponent))
            {
                return false;
            }

            // Find player stat component
            UMHPlayerStatComponent* StatComponent =
                Owner->FindComponentByClass<UMHPlayerStatComponent>();

            if (!IsValid(StatComponent))
            {
                return false;
            }

            // Refresh combat settings
            CombatComponent->InitializeCombat(this, StatComponent);

            return true;
        }

        case EMHEquipmentSlot::Helmet:
        {
            UpdateArmorVisual(UpdatedSlot);

            return true;
        }

        default:
            return false;
    }
}

void UMHEquipmentComponent::UpdateArmorVisual(EMHEquipmentSlot UpdatedSlot)
{
    // Find the equipment visual component
    const TObjectPtr<UStaticMeshComponent>* FoundVisual =
        EquipmentVisualSlots.Find(UpdatedSlot);

    if (!FoundVisual || !IsValid(FoundVisual->Get()))
    {
        return;
    }

    UStaticMeshComponent* EquipmentVisual = FoundVisual->Get();

    // Check the equipped item
    FGuid ItemUID;
    if (!GetEquippedItemUID(UpdatedSlot, ItemUID) || !ItemUID.IsValid())
    {
        EquipmentVisual->SetStaticMesh(nullptr);
        return;
    }

    // Find the inventory component
    UMHInventoryComponent* Inventory = GetOrCreateInventoryComponent();
    if (!IsValid(Inventory))
    {
        return;
    }

    // Find the item definition
    const FMHItemInstance Item = Inventory->GetItemByUID(ItemUID);
    const UMHItemDefinition* ItemDefinition = Item.ItemDefinition.Get();

    if (!IsValid(ItemDefinition))
    {
        return;
    }

    // Get equipment visual information
    UStaticMesh* EquipmentStaticMesh = nullptr;
    FName RightSocketName = NAME_None;
    FName LeftSocketName = NAME_None;

    if (!ItemDefinition->GetEquipmentVisualInfo(
        EquipmentStaticMesh,
        RightSocketName,
        LeftSocketName))
    {
        return;
    }

    // Apply the armor mesh
    EquipmentVisual->SetStaticMesh(EquipmentStaticMesh);
}

EMHWeaponBehaviorType UMHEquipmentComponent::UpdateWeaponVisual()
{
    // Calculate weapon behavior state
    const EMHWeaponBehaviorType WeaponBehaviorState =
        GetCurrentWeaponBehaviorState(bEquipLeftWeapon);

    // Weapon visual information
    UStaticMesh* RightWeaponMesh = nullptr;
    UStaticMesh* LeftWeaponMesh = nullptr;

    FName RightSocketName = NAME_None;
    FName LeftSocketName = NAME_None;

    UMHWeaponData* RightWeaponData = nullptr;
    UMHWeaponData* LeftWeaponData = nullptr;

    FName UnusedSocketName = NAME_None;

    // Resolve weapon information
    switch (WeaponBehaviorState)
    {
        case EMHWeaponBehaviorType::Unarmed:
        {
            CurrentWeaponData = UnarmedWeaponData;
            break;
        }
        case EMHWeaponBehaviorType::OneHandedMelee:
        case EMHWeaponBehaviorType::DualMelee:
        {
            GetEquipmentInfoByUID(
                EMHEquipmentSlot::RightWeapon,
                RightWeaponMesh,
                RightSocketName,
                UnusedSocketName,
                RightWeaponData
            );

            GetEquipmentInfoByUID(
                EMHEquipmentSlot::LeftWeapon,
                LeftWeaponMesh,
                UnusedSocketName,
                LeftSocketName,
                LeftWeaponData
            );

            if (bEquipLeftWeapon)
            {
                CurrentWeaponData = LeftWeaponData;
            }
            else
            {
                CurrentWeaponData = RightWeaponData;
            }

            break;
        }
        case EMHWeaponBehaviorType::TwoHandedMelee:
        {
            GetEquipmentInfoByUID(
                EMHEquipmentSlot::RightWeapon,
                RightWeaponMesh,
                RightSocketName,
                LeftSocketName,
                RightWeaponData
            );

            CurrentWeaponData = RightWeaponData;

            break;
        }

        default:
            break;
    }

    // Apply weapon visuals
    ApplyWeaponVisual(
        EMHEquipmentSlot::RightWeapon,
        RightWeaponMesh,
        RightSocketName
    );

    ApplyWeaponVisual(
        EMHEquipmentSlot::LeftWeapon,
        LeftWeaponMesh,
        LeftSocketName
    );

    return WeaponBehaviorState;
}

void UMHEquipmentComponent::ApplyWeaponVisual(EMHEquipmentSlot EquipmentSlot, UStaticMesh* WeaponMesh, FName SocketName)
{
    const TObjectPtr<UStaticMeshComponent>* FoundVisual =
        EquipmentVisualSlots.Find(EquipmentSlot);

    if (!FoundVisual || !IsValid(FoundVisual->Get()))
    {
        return;
    }

    UStaticMeshComponent* WeaponVisual = FoundVisual->Get();

    USceneComponent* AttachParent = WeaponVisual->GetAttachParent();

    if (IsValid(AttachParent))
    {
        WeaponVisual->AttachToComponent(
            AttachParent,
            FAttachmentTransformRules(
                EAttachmentRule::KeepRelative,
                true
            ),
            SocketName
        );
    }

    WeaponVisual->SetStaticMesh(WeaponMesh);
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

void UMHEquipmentComponent::InitializeEquipmentVisualSlots(const TMap<EMHEquipmentSlot, UStaticMeshComponent*>& VisualSlots)
{
    EquipmentVisualSlots.Reset();

    for (const auto& Pair : VisualSlots)
    {
        if (Pair.Key == EMHEquipmentSlot::None)
        {
            continue;
        }

        if (!IsValid(Pair.Value))
        {
            continue;
        }

        EquipmentVisualSlots.Add(Pair.Key, Pair.Value);
    }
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
    return MHComponentUtils::GetOrCacheComponent(GetOwner(), InventoryComponentRef);
}

void UMHEquipmentComponent::RefreshItem( EMHEquipmentSlot ChangedSlot, const FMHItemInstance& EquipmentItem)
{
    AActor* Owner = GetOwner();
    if (!IsValid(Owner))
    {
        return;
    }

    UMHPlayerStatComponent* PlayerStats = MHComponentUtils::GetOrCacheComponent(Owner, PlayerStatComponentRef);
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

void UMHEquipmentComponent::C2S_UnequipItem_Implementation(EMHEquipmentSlot TargetSlot, FGuid TargetItemUID)
{
    // Validate owner
    const APawn* OwnerPawn = Cast<APawn>(GetOwner());

    if (!IsValid(OwnerPawn))
    {
        return;
    }

    // Try to unequip the item
    EMHEquipmentSlot UnequipSlot = EMHEquipmentSlot::None;
    FGuid UnequipItemUID;

    if (!TryUnequipItem(
        TargetSlot,
        TargetItemUID,
        UnequipSlot,
        UnequipItemUID))
    {
        return;
    }

    // Update equipment visuals
    HandleUpdateEquipmentVisual(UnequipSlot);

    // Notify the owning client
    if (!OwnerPawn->IsLocallyControlled())
    {
        S2C_UnequipItem(UnequipSlot, UnequipItemUID);
    }
}

void UMHEquipmentComponent::C2S_EquipmentItem_Implementation(EMHEquipmentSlot TargetSlot, EMHStorageType StorageType, EMHEquipmentSlot EquippedSlotType, FGuid TargetItemUID)
{
    // Validate owner
    const APawn* OwnerPawn = Cast<APawn>(GetOwner());

    if (!IsValid(OwnerPawn))
    {
        return;
    }

    // Equipment operation results
    EMHEquipmentSlot EquippedSlot = EMHEquipmentSlot::None;
    EMHStorageType ItemStorageType = StorageType;
    EMHEquipmentSlot ItemEquippedSlotType = EMHEquipmentSlot::None;
    FGuid EquippedItemUID;

    // Try to equip the item
    if (!TryEquipItem(
        TargetSlot,
        StorageType,
        EquippedSlotType,
        TargetItemUID,
        EquippedSlot,
        ItemStorageType,
        ItemEquippedSlotType,
        EquippedItemUID))
    {
        return;
    }

    // Update equipment visuals
    HandleUpdateEquipmentVisual(EquippedSlot);

    // Notify the owning client
    if (!OwnerPawn->IsLocallyControlled())
    {
        S2C_EquipmentItem(
            EquippedSlot,
            ItemStorageType,
            ItemEquippedSlotType,
            EquippedItemUID
        );
    }
}

void UMHEquipmentComponent::S2C_UnequipItem_Implementation(EMHEquipmentSlot TargetSlot, FGuid TargetItemUID)
{
    EMHEquipmentSlot UnequipSlot = EMHEquipmentSlot::None;
    FGuid UnequipItemUID;

    TryUnequipItem( 
        TargetSlot,
        TargetItemUID,
        UnequipSlot,
        UnequipItemUID
    );
}

void UMHEquipmentComponent::S2C_EquipmentItem_Implementation(EMHEquipmentSlot TargetSlot, EMHStorageType StorageType, EMHEquipmentSlot EquippedSlotType, FGuid EquippedItemUID)
{
    EMHEquipmentSlot EquippedSlot = EMHEquipmentSlot::None;
    EMHStorageType ItemStorageType = StorageType;
    EMHEquipmentSlot ItemEquippedSlotType = EMHEquipmentSlot::None;
    FGuid ItemUID;

    TryEquipItem(
        TargetSlot,
        StorageType,
        EquippedSlotType,
        EquippedItemUID,
        EquippedSlot,
        ItemStorageType,
        ItemEquippedSlotType,
        ItemUID
    );
}


void UMHEquipmentComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(UMHEquipmentComponent, CurrentWeaponData);
    DOREPLIFETIME(UMHEquipmentComponent, CurrentWeaponBehaviorState);
}
