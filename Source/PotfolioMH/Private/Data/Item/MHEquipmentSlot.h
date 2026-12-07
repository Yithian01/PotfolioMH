#pragma once

#include "CoreMinimal.h"
#include "MHEquipmentSlot.generated.h"

UENUM(BlueprintType)
enum class EMHEquipmentSlot : uint8
{
    None = 0 UMETA(DisplayName = "None"),
    Weapon = 1 UMETA(DisplayName = "Weapon"),
    Helmet = 2 UMETA(DisplayName = "Helmet"),
    Gloves = 3 UMETA(DisplayName = "Gloves"),
    Armor = 4 UMETA(DisplayName = "Armor"),
    Boots = 5 UMETA(DisplayName = "Boots"),
    LeftRing = 6 UMETA(DisplayName = "LeftRing"),
    RightRing = 7 UMETA(DisplayName = "RightRing"),
    Amulet = 8 UMETA(DisplayName = "Amulet"),
    Belt = 9 UMETA(DisplayName = "Belt"),
    Ring = 10 UMETA(DisplayName = "Ring"),
    LeftWeapon = 11 UMETA(DisplayName = "LeftWeapon"),
    RightWeapon = 12 UMETA(DisplayName = "RightWeapon")
};
