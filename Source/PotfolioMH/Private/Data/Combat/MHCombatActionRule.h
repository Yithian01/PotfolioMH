#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "MHCombatActionRule.generated.h"

USTRUCT(BlueprintType)
struct FMHCombatActionRule : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
    bool bCanPerform = false;
};
