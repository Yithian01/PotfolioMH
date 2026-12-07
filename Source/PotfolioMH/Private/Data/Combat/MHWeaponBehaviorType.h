#pragma once

#include "CoreMinimal.h"
#include "MHWeaponBehaviorType.generated.h"

UENUM(BlueprintType)
enum class EMHWeaponBehaviorType : uint8
{
    Unarmed = 0 UMETA(DisplayName = "Unarmed"),
    OneHandedMelee = 1 UMETA(DisplayName = "OneHandedMelee"),
    TwoHandedMelee = 2 UMETA(DisplayName = "TwoHandedMelee"),
    DualMelee = 3 UMETA(DisplayName = "DualMelee"),
    Ranged = 4 UMETA(DisplayName = "Ranged")
};
