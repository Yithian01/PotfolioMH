#pragma once

#include "CoreMinimal.h"
#include "MHItemDefinition.h"
#include "MHItemQuality.h"
#include "MHRolledAffix.h"
#include "MHItemInstance.generated.h"

USTRUCT(BlueprintType)
struct FMHItemInstance
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
    FGuid ItemUID;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
    TObjectPtr<UMHItemDefinition> ItemDefinition = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
    int32 Quantity = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
    int32 ItemLevel = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
    EMHItemQuality Quality = EMHItemQuality::Normal;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
    TArray<FMHRolledAffix> RolledAffixes;
};
