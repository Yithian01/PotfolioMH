#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "MHAffixKind.h"
#include "MHItemQuality.h"
#include "MHItemType.h"
#include "MHStatRoll.h"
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
