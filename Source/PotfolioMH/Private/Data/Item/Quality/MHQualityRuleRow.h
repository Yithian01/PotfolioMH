#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Data/Item/Quality/MHItemQuality.h"
#include "MHQualityRuleRow.generated.h"

USTRUCT(BlueprintType)
struct FMHQualityRuleRow : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quality")
    EMHItemQuality Quality = EMHItemQuality::Normal;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quality")
    int32 Weight = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quality")
    int32 MinAffixes = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quality")
    int32 MaxAffixes = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quality")
    int32 MaxPrefixes = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quality")
    int32 MaxSuffixes = 0;
};
