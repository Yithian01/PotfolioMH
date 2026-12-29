#pragma once

#include "CoreMinimal.h"
#include "Data/Item/Drop/MHDropEntryType.h"
#include "Data/Item/Core/MHItemDefinition.h"
#include "MHDropEntry.generated.h"

USTRUCT(BlueprintType)
struct FMHDropEntry
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drop")
    TObjectPtr<UMHItemDefinition> ItemDefinition = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drop")
    int32 Weight = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drop")
    int32 MinQuantity = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drop")
    int32 MaxQuantity = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drop")
    EMHDropEntryType EntryType = EMHDropEntryType::Item;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drop")
    FName DropRowName = NAME_None;
};
