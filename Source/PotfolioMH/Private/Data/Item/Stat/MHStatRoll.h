#pragma once

#include "CoreMinimal.h"
#include "Data/Item/Stat/MHItemStatType.h"
#include "Data/Item/Stat/MHStatModifierOp.h"
#include "MHStatRoll.generated.h"

USTRUCT(BlueprintType)
struct FMHStatRoll
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stat")
    EMHItemStatType StatType = EMHItemStatType::None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stat")
    EMHStatModifierOp Operation = EMHStatModifierOp::Flat;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stat")
    double MinValue = 0.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stat")
    double MaxValue = 0.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stat")
    bool bIntegerRoll = false;
};
