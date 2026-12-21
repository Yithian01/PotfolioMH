#pragma once

#include "CoreMinimal.h"
#include "MHPlayerActionType.generated.h"

UENUM(BlueprintType)
enum class EMHPlayerActionType : uint8
{
    None = 0 UMETA(DisplayName = "None"),
    Move = 1 UMETA(DisplayName = "Move"),
    Look = 2 UMETA(DisplayName = "Look"),
    Jump = 3 UMETA(DisplayName = "Jump"),
    Sprint = 4 UMETA(DisplayName = "Sprint"),
    Attack = 5 UMETA(DisplayName = "Attack"),
    Dodge = 6 UMETA(DisplayName = "Dodge"),
    DrawWeapon = 7 UMETA(DisplayName = "DrawWeapon"),
    HitReact = 8 UMETA(DisplayName = "HitReact")
};
