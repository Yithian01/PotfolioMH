#pragma once

#include "CoreMinimal.h"
#include "MHSharpnessType.h"
#include "MHSharpnessSegmentArray.generated.h"

USTRUCT(BlueprintType)
struct FMHSharpnessSegmentArray
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sharpness")
    EMHSharpnessType SharpnessType = EMHSharpnessType::Red;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sharpness")
    int32 MaxValue = 0;
};
