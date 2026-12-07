#pragma once

#include "CoreMinimal.h"
#include "MHItemQuality.generated.h"

UENUM(BlueprintType)
enum class EMHItemQuality : uint8
{
    Normal = 0 UMETA(DisplayName = "Normal"),
    Magic = 1 UMETA(DisplayName = "Magic"),
    Rare = 2 UMETA(DisplayName = "Rare")
};
