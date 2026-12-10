#pragma once

#include "CoreMinimal.h"
#include "MHItemStatType.generated.h"

UENUM(BlueprintType)
enum class EMHItemStatType : uint8
{
    None = 0 UMETA(DisplayName = "None"),
    PhysicalAttackPower = 1 UMETA(DisplayName = "PhysicalAttackPower"),
    PhysicalDefensePower = 2 UMETA(DisplayName = "PhysicalDefensePower"),
    MaxHp = 3 UMETA(DisplayName = "MaxHp"),
    MaxStamina = 4 UMETA(DisplayName = "MaxStamina"),
    AttackSpeed = 5 UMETA(DisplayName = "AttackSpeed"),
    MoveSpeed = 6 UMETA(DisplayName = "MoveSpeed"),
    MagicalAttackPower = 7 UMETA(DisplayName = "MagicalAttackPower"),
    MagicalDefensePower = 8 UMETA(DisplayName = "MagicalDefensePower")
};
