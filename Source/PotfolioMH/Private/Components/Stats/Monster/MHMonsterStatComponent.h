#pragma once

#include "Components/Stats/MHStatComponent.h"
#include "Data/Monster/MHMonsterScaling.h"
#include "MHMonsterStatComponent.generated.h"

class UCurveTable;

struct FMHMonsterDefinitionRow;
struct FMHMonsterGradeRow;

// Calculated monster stats
struct FMHMonsterCalculatedStats
{
    // Health
    double MaxHealth = 0.0;

    // Attack
    double PhysicalAttack = 0.0;
    double MagicalAttack = 0.0;

    // Defense
    double PhysicalDefense = 0.0;
    double MagicalDefense = 0.0;

    // Movement and combat behavior
    double MoveSpeed = 0.0;
    double AttackSpeed = 1.0;
    double AttackRange = 0.0;
    double DetectionRange = 0.0;

    // Kill rewards
    int32 ExperienceReward = 0;
};

UCLASS(Abstract, Blueprintable)
class POTFOLIOMH_API UMHMonsterStatComponent : public UMHStatComponent
{
    GENERATED_BODY()

    // Level scaling settings
protected:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster|Scaling")
    TObjectPtr<UCurveTable> MonsterLevelScaling = nullptr;

    // Multiplayer scaling settings
protected:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster|Scaling")
    FMHMonsterScaling MultiplayerScaling;

    // Initialization state
private:
    bool bMonsterStatsInitialized = false;
    
    // Runtime combat behavior
private:
    double AttackSpeed = 1.0;
    double AttackRange = 0.0;
    double DetectionRange = 0.0;

    // Monster state initialization
public:
    bool InitializeMonsterStats(
        const FMHMonsterDefinitionRow& Definition,
        const FMHMonsterGradeRow& Grade,
        int32 MonsterLevel,
        int32 PlayerCount);

    // Combat behavior queries
public:
    double GetAttackSpeed() const { return AttackSpeed; }
    double GetAttackRange() const { return AttackRange; }
    double GetDetectionRange() const { return DetectionRange; }

    // Initialization queries
public:
    bool IsMonsterStatsInitialized() const
    {
        return bMonsterStatsInitialized;
    }

    // Health notifications
public:
    UFUNCTION(BlueprintCallable, Category = "Stats|Resources|Health")
    void RefreshMonsterHealth();

    // Level scaling calculations
private:
    bool CalculateLevelMultiplier(
        FName CurveName,
        int32 BaseLevel,
        int32 MonsterLevel,
        double& OutMultiplier) const;

    // Final monster stat calculations
private:
    bool CalculateMonsterStats(
        const FMHMonsterDefinitionRow& Definition,
        const FMHMonsterGradeRow& Grade,
        int32 MonsterLevel,
        int32 PlayerCount,
        FMHMonsterCalculatedStats& OutStats
    ) const;
};
