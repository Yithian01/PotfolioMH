#pragma once

#include "CoreMinimal.h"
#include "MHItemStatType.generated.h"

UENUM(BlueprintType)
enum class EMHItemStatType : uint8
{
    None = 0 UMETA(DisplayName = "None"),

    // Physical combat
    PhysicalAttackPower = 1 UMETA(DisplayName = "PhysicalAttackPower"),
    PhysicalDefensePower = 2 UMETA(DisplayName = "PhysicalDefensePower"),

    // Resources
    MaxHp = 3 UMETA(DisplayName = "MaxHp"),
    MaxStamina = 4 UMETA(DisplayName = "MaxStamina"),

    // Speed
    AttackSpeed = 5 UMETA(DisplayName = "AttackSpeed"),
    MoveSpeed = 6 UMETA(DisplayName = "MoveSpeed"),

    // Magical combat
    MagicalAttackPower = 7 UMETA(DisplayName = "MagicalAttackPower"),
    MagicalDefensePower = 8 UMETA(DisplayName = "MagicalDefensePower"),

    // Primary attributes
    Strength = 9 UMETA(DisplayName = "Strength"),
    Dexterity = 10 UMETA(DisplayName = "Dexterity"),
    Vitality = 11 UMETA(DisplayName = "Vitality"),
    Intelligence = 12 UMETA(DisplayName = "Intelligence"),

    // Additional resources
    MaxMana = 13 UMETA(DisplayName = "MaxMana"),

    // Casting
    CastSpeed = 14 UMETA(DisplayName = "CastSpeed")
};
