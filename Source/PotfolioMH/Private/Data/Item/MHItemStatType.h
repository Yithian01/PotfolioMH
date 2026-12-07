#pragma once

#include "CoreMinimal.h"
#include "MHItemStatType.generated.h"

UENUM(BlueprintType)
enum class EMHItemStatType : uint8
{
    None = 0 UMETA(DisplayName = "None"),
    AttackPower = 1 UMETA(DisplayName = "AttackPower"),
    DefensePower = 2 UMETA(DisplayName = "DefensePower"),
    MaxHp = 3 UMETA(DisplayName = "MaxHp"),
    MaxStamina = 4 UMETA(DisplayName = "MaxStamina"),
    AttackSpeed = 5 UMETA(DisplayName = "AttackSpeed"),
    MoveSpeed = 6 UMETA(DisplayName = "MoveSpeed")
};
