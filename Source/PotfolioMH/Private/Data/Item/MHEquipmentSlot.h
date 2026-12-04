#pragma once

#include "CoreMinimal.h"
#include "MHEquipmentSlot.generated.h"

UENUM(BlueprintType)
enum class EMHEquipmentSlot : uint8
{
    None = 0,
    Weapon = 1,
    Helmet = 2,
    Gloves = 3,
    Armor = 4,
    Boots = 5,
    LeftRing = 6,
    RightRing = 7,
    Amulet = 8,
    Belt = 9,
    Ring = 10,
    LeftWeapon = 11,
    RightWeapon = 12
};
