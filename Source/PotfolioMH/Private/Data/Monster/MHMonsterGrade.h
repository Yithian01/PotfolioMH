#pragma once

#include "CoreMinimal.h"
#include "MHMonsterGrade.generated.h"

UENUM(BlueprintType)
enum class EMHMonsterGrade : uint8
{
    Normal = 0 UMETA(DisplayName = "Normal"),
    Champion = 1 UMETA(DisplayName = "Champion"),
    Unique = 2 UMETA(DisplayName = "Unique"),
    Boss = 3 UMETA(DisplayName = "Boss")
};
