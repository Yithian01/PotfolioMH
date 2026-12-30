#pragma once

#include "CoreMinimal.h"
#include "MHMonsterType.generated.h"

UENUM(BlueprintType)
enum class EMHMonsterType : uint8
{
    None = 0 UMETA(DisplayName = "None"),
    Zombie = 1 UMETA(DisplayName = "Zombie"),
    QuillRat = 2 UMETA(DisplayName = "Quill Rat"),
    Fallen = 3 UMETA(DisplayName = "Fallen")
};
