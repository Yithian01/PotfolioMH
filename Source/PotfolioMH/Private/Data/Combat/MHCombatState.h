#pragma once

#include "CoreMinimal.h"
#include "MHCombatState.generated.h"

UENUM(BlueprintType)
enum class EMHCombatState : uint8
{
    Idle = 0 UMETA(DisplayName = "Idle"),
    Attacking = 1 UMETA(DisplayName = "Attacking"),
    Charging = 2 UMETA(DisplayName = "Charging"),
    Dodging = 3 UMETA(DisplayName = "Dodging"),
    HitReact = 4 UMETA(DisplayName = "HitReact"),
    Stunned = 5 UMETA(DisplayName = "Stunned"),
    Dead = 6 UMETA(DisplayName = "Dead")
};
