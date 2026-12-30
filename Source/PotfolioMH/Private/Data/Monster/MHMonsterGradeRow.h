#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Data/Monster/MHMonsterGrade.h"
#include "MHMonsterGradeRow.generated.h"

USTRUCT(BlueprintType)
struct POTFOLIOMH_API FMHMonsterGradeRow : public FTableRowBase
{
    GENERATED_BODY()

    // Monster grade
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Grade")
    EMHMonsterGrade Grade = EMHMonsterGrade::Normal;

    // Combat multipliers
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Stats", meta = (ClampMin = "0.01"))
    double HealthMultiplier = 1.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Stats", meta = (ClampMin = "0.0"))
    double AttackMultiplier = 1.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Stats", meta = (ClampMin = "0.0"))
    double DefenseMultiplier = 1.0;

    // Kill rewards
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Rewards", meta = (ClampMin = "0.0"))
    double ExperienceMultiplier = 1.0;

    // Relative to the mesh scale of a normal monster of this type
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Visual", meta = (ClampMin = "0.01"))
    double MeshScaleMultiplier = 1.0;
};
