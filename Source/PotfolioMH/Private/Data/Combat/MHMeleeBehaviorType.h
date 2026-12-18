#pragma once

#include "CoreMinimal.h"
#include "MHMeleeBehaviorType.generated.h"

UENUM(BlueprintType)
enum class EMHMeleeBehaviorType : uint8
{
    ComboAttack = 0 UMETA(DisplayName = "Combo Attack"),
    ChargeAttack = 1 UMETA(DisplayName = "Charge Attack"),
    Dodge = 2 UMETA(DisplayName = "Dodge")
};
