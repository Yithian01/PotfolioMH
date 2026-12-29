#pragma once

#include "CoreMinimal.h"
#include "Data/Item/Stat/MHItemStatType.h"
#include "Data/Item/Stat/MHStatModifierOp.h"
#include "MHStatModifier.generated.h"

USTRUCT(BlueprintType)
struct FMHStatModifier
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stat")
    EMHItemStatType StatType = EMHItemStatType::None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stat")
    EMHStatModifierOp Operation = EMHStatModifierOp::Flat;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stat")
    double Value = 0.0;
};
