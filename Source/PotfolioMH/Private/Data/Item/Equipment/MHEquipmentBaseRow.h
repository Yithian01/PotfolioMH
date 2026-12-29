#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Data/Item/Stat/MHStatModifier.h"
#include "MHEquipmentBaseRow.generated.h"

USTRUCT(BlueprintType)
struct FMHEquipmentBaseRow : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
    FText DisplayName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
    int32 BaseItemLevel = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
    TArray<FMHStatModifier> BaseStats;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
    int32 RequiredLevel = 0;
};
