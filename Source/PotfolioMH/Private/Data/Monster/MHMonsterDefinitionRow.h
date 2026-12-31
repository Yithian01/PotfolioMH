#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "UObject/SoftObjectPtr.h"
#include "Data/Monster/MHMonsterType.h"
#include "MHMonsterDefinitionRow.generated.h"

class AMHMonsterCharacter;

USTRUCT(BlueprintType)
struct FMHMonsterDefinitionRow : public FTableRowBase
{
    GENERATED_BODY()

    // Monster identity and spawn class
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Definition")
    EMHMonsterType MonsterType = EMHMonsterType::None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Definition")
    FText DisplayName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Definition")
    TSoftClassPtr<AMHMonsterCharacter> MonsterClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Definition", meta = (ClampMin = "1"))
    int32 BaseLevel = 1;

    // Normal-grade mesh scale, independent of capsule size
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Visual", meta = (ClampMin = "0.01"))
    double BaseMeshScale = 1.0;

    // Base combat stats
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Stats", meta = (ClampMin = "1.0"))
    double MaxHealth = 100.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Stats", meta = (ClampMin = "0.0"))
    double PhysicalAttack = 0.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Stats", meta = (ClampMin = "0.0"))
    double MagicAttack = 0.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Stats", meta = (ClampMin = "0.0"))
    double PhysicalDefense = 0.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Stats", meta = (ClampMin = "0.0"))
    double MagicDefense = 0.0;

    // Movement settings
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Movement", meta = (ClampMin = "0.0", Units = "cm/s"))
    double MoveSpeed = 300.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Movement", meta = (ClampMin = "0.0", Units = "cm/s"))
    double ChaseSpeed = 550.0;

    // Attack settings
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Attack", meta = (ClampMin = "0.01"))
    double AttackSpeed = 1.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Attack", meta = (ClampMin = "0.1", Units = "s"))
    double AttackCooldown = 2.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Attack", meta = (ClampMin = "0.0", Units = "cm"))
    double AttackRange = 150.0;

    // Detection settings
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Detection", meta = (ClampMin = "0.0", Units = "cm"))
    double DetectionRange = 1000.0;

    // Kill rewards
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Rewards", meta = (ClampMin = "0"))
    int32 ExperienceReward = 100;

    // Matches FMHDropTableRow::TCGroupId in DT_ItemDrops.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monster|Rewards")
    FName DropGroupId = NAME_None;
};
