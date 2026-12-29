#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Data/Item/Affix/MHAffixKind.h"
#include "Data/Item/Quality/MHItemQuality.h"
#include "Data/Item/Core/MHItemType.h"
#include "Data/Item/Stat/MHStatRoll.h"
#include "MHAffixRow.generated.h"

USTRUCT(BlueprintType)
struct FMHAffixRow : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Affix")
    FText DisplayName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Affix")
    FName GroupId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Affix")
    int32 MinItemLevel = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Affix")
    int32 MaxItemLevel = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Affix")
    int32 Weight = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Affix")
    TArray<EMHItemType> AllowedItemTypes;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Affix")
    TArray<FName> AllowedBaseIds;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Affix")
    TArray<EMHItemQuality> AllowedQualities;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Affix")
    TArray<FMHStatRoll> Effects;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Affix")
    EMHAffixKind AffixKind = EMHAffixKind::Prefix;
};
