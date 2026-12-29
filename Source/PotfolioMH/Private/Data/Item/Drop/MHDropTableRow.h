#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Data/Item/Drop/MHDropEntry.h"
#include "MHDropTableRow.generated.h"

USTRUCT(BlueprintType)
struct FMHDropTableRow : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drop")
    FName TCGroupId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drop")
    int32 MainMonsterLevel = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drop")
    int32 RollCount = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drop")
    int32 NoDropWeight = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drop")
    TArray<FMHDropEntry> Entries;
};
