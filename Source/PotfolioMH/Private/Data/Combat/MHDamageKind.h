#pragma once

#include "CoreMinimal.h"
#include "MHDamageKind.generated.h"

UENUM(BlueprintType)
enum class EMHDamageKind : uint8
{
    Physical = 0,
    Magical = 1
};
