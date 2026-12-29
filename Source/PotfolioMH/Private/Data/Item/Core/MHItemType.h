#pragma once

#include "CoreMinimal.h"
#include "MHItemType.generated.h"

UENUM(BlueprintType)
enum class EMHItemType : uint8
{
    None = 0 UMETA(DisplayName = "None"),
    Weapon = 1 UMETA(DisplayName = "Weapon"),
    Helmet = 2 UMETA(DisplayName = "Helmet"),
    Gloves = 3 UMETA(DisplayName = "Gloves"),
    Armor = 4 UMETA(DisplayName = "Armor"),
    Boots = 5 UMETA(DisplayName = "Boots"),
    Accssory = 6 UMETA(DisplayName = "Accssory"),
    Material = 7 UMETA(DisplayName = "Material"),
    Consumable = 8 UMETA(DisplayName = "Consumable"),
    Belt = 9 UMETA(DisplayName = "Belt"),
    Ring = 10 UMETA(DisplayName = "Ring"),
    Amulet = 11 UMETA(DisplayName = "Amulet")
};
