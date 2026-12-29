#pragma once

#include "CoreMinimal.h"
#include "MHAffixKind.generated.h"

UENUM(BlueprintType)
enum class EMHAffixKind : uint8
{
    Prefix = 0 UMETA(DisplayName = "Prefix"),
    Suffix = 1 UMETA(DisplayName = "Suffix")
};
