#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "MHStatModifier.h"
#include "MHRolledAffix.generated.h"

USTRUCT(BlueprintType)
struct FMHRolledAffix
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Affix")
    FDataTableRowHandle AffixRow;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Affix")
    TArray<FMHStatModifier> Modifiers;
};
