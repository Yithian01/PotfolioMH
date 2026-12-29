#pragma once

#include "CoreMinimal.h"
#include "MHStorageType.generated.h"

UENUM(BlueprintType)
enum class EMHStorageType : uint8
{
    Inventory = 0 UMETA(DisplayName = "Inventory"),
    Equipment = 1 UMETA(DisplayName = "Equipment")
};
