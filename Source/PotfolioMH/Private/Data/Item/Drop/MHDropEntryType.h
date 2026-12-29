#pragma once

#include "CoreMinimal.h"
#include "MHDropEntryType.generated.h"

UENUM(BlueprintType)
enum class EMHDropEntryType : uint8
{
    Item = 0 UMETA(DisplayName = "Item"),
    DropTable = 1 UMETA(DisplayName = "DropTable")
};
