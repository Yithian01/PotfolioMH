#pragma once

#include "CoreMinimal.h"
#include "MHSharpnessType.generated.h"

UENUM(BlueprintType)
enum class EMHSharpnessType : uint8
{
    Red = 0 UMETA(DisplayName = "Red"),
    Orange = 1 UMETA(DisplayName = "Orange"),
    Yellow = 2 UMETA(DisplayName = "Yellow"),
    Green = 3 UMETA(DisplayName = "Green"),
    Blue = 4 UMETA(DisplayName = "Blue")
};
