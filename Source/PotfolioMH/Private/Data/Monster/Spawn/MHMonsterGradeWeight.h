#pragma once

#include "CoreMinimal.h"
#include "Data/Monster/MHMonsterGrade.h"
#include "MHMonsterGradeWeight.generated.h"

USTRUCT(BlueprintType)
struct POTFOLIOMH_API FMHMonsterGradeWeight
{
    GENERATED_BODY()

    // Relative selection weight
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn|Grade")
    EMHMonsterGrade Grade = EMHMonsterGrade::Normal;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn|Grade", meta = (ClampMin = "0"))
    int32 Weight = 1;
};
