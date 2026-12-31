#include "Components/Stats/Monster/MHMonsterStatComponent.h"
#include "Data/Monster/MHMonsterDefinitionRow.h"
#include "Data/Monster/MHMonsterGradeRow.h"
#include "Characters/Monster/MHMonsterCharacter.h"
#include "Components/Growth/MHExperienceRewardComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/CurveTable.h"

bool UMHMonsterStatComponent::InitializeMonsterStats(const FMHMonsterDefinitionRow& Definition, const FMHMonsterGradeRow& Grade, int32 MonsterLevel, int32 PlayerCount)
{
    // Validate server authority
    AMHMonsterCharacter* Monster = Cast<AMHMonsterCharacter>(GetOwner());

    if (!IsValid(Monster) || !Monster->HasAuthority())
    {
        return false;
    }

    // Prevent duplicate initialization
    if (bMonsterStatsInitialized)
    {
        return false;
    }

    // Validate required components
    UCharacterMovementComponent* MovementComponent =
        Monster->GetCharacterMovement();

    UMHExperienceRewardComponent* RewardComponent =
        Monster->FindComponentByClass<UMHExperienceRewardComponent>();

    if (!IsValid(MovementComponent) || !IsValid(RewardComponent))
    {
        return false;
    }

    // Calculate final monster stats
    FMHMonsterCalculatedStats CalculatedStats;

    if (!CalculateMonsterStats(
        Definition,
        Grade,
        MonsterLevel,
        PlayerCount,
        CalculatedStats))
    {
        return false;
    }

    // Validate float conversion
    if (CalculatedStats.MoveSpeed > MAX_flt ||
        CalculatedStats.ChaseSpeed > MAX_flt ||
        CalculatedStats.AttackSpeed > MAX_flt ||
        CalculatedStats.AttackCooldown > MAX_flt)
    {
        return false;
    }

    // Prevent reinitialization during stat notifications
    bMonsterStatsInitialized = true;

    // Apply movement
    MoveSpeed = CalculatedStats.MoveSpeed;
    ChaseSpeed = CalculatedStats.ChaseSpeed;

    MovementComponent->MaxWalkSpeed = static_cast<float>(MoveSpeed);

    // Apply attack behavior
    AttackSpeed = CalculatedStats.AttackSpeed;
    AttackCooldown = CalculatedStats.AttackCooldown;
    AttackRange = CalculatedStats.AttackRange;

    // Apply detection
    DetectionRange = CalculatedStats.DetectionRange;

    // Apply kill reward
    RewardComponent->ExperienceReward = CalculatedStats.ExperienceReward;

    // Apply base combat stats
    SetBaseCombatStats(
        CalculatedStats.PhysicalAttack,
        CalculatedStats.MagicalAttack,
        CalculatedStats.PhysicalDefense,
        CalculatedStats.MagicalDefense);

    // Initialize health
    SetHealthLimits(CalculatedStats.MaxHealth, true);

    return true;
}

void UMHMonsterStatComponent::RefreshMonsterHealth()
{
    NotifyHealthChanged();
}

bool UMHMonsterStatComponent::CalculateLevelMultiplier(FName CurveName, int32 BaseLevel, int32 MonsterLevel, double& OutMultiplier) const
{
    OutMultiplier = 1.0;

    if (!IsValid(MonsterLevelScaling.Get()) || CurveName.IsNone())
    {
        return false;
    }

    if (BaseLevel <= 0 || MonsterLevel <= 0)
    {
        return false;
    }

    const FRealCurve* Curve = MonsterLevelScaling->FindCurve(
        CurveName,
        TEXT("CalculateLevelMultiplier"));

    if (!Curve || Curve->GetNumKeys() == 0)
    {
        return false;
    }

    const double BaseValue = Curve->Eval(static_cast<float>(BaseLevel));

    const double CurrentValue = Curve->Eval(static_cast<float>(MonsterLevel));

    if (!FMath::IsFinite(BaseValue) || BaseValue <= 0.0 ||
        !FMath::IsFinite(CurrentValue) || CurrentValue <= 0.0)
    {
        return false;
    }

    OutMultiplier = CurrentValue / BaseValue;
    return true;
}

bool UMHMonsterStatComponent::CalculateMonsterStats(
    const FMHMonsterDefinitionRow& Definition,
    const FMHMonsterGradeRow& Grade,
    int32 MonsterLevel,
    int32 PlayerCount,
    FMHMonsterCalculatedStats& OutStats) const
{
    if (Definition.BaseLevel <= 0 ||
        MonsterLevel <= 0 ||
        PlayerCount <= 0)
    {
        return false;
    }

    // Level multipliers
    double HealthLevelMultiplier = 1.0;
    double AttackLevelMultiplier = 1.0;
    double DefenseLevelMultiplier = 1.0;
    double ExperienceLevelMultiplier = 1.0;

    if (!CalculateLevelMultiplier(
        TEXT("HealthMultiplier"),
        Definition.BaseLevel,
        MonsterLevel,
        HealthLevelMultiplier))
    {
        return false;
    }

    if (!CalculateLevelMultiplier(
        TEXT("AttackMultiplier"),
        Definition.BaseLevel,
        MonsterLevel,
        AttackLevelMultiplier))
    {
        return false;
    }

    if (!CalculateLevelMultiplier(
        TEXT("DefenseMultiplier"),
        Definition.BaseLevel,
        MonsterLevel,
        DefenseLevelMultiplier))
    {
        return false;
    }

    if (!CalculateLevelMultiplier(
        TEXT("ExperienceMultiplier"),
        Definition.BaseLevel,
        MonsterLevel,
        ExperienceLevelMultiplier))
    {
        return false;
    }

    // Multiplayer multipliers
    const double MultiplayerHealth = MultiplayerScaling.CalculateHealthMultiplier(PlayerCount);

    const double MultiplayerAttack = MultiplayerScaling.CalculateAttackMultiplier(PlayerCount);

    const double MultiplayerExperience = MultiplayerScaling.CalculateExperienceMultiplier(PlayerCount);

    // Combined multipliers
    const double HealthMultiplier =
        HealthLevelMultiplier
        * Grade.HealthMultiplier
        * MultiplayerHealth;

    const double AttackMultiplier =
        AttackLevelMultiplier
        * Grade.AttackMultiplier
        * MultiplayerAttack;

    const double DefenseMultiplier =
        DefenseLevelMultiplier
        * Grade.DefenseMultiplier;

    const double ExperienceMultiplier =
        ExperienceLevelMultiplier
        * Grade.ExperienceMultiplier
        * MultiplayerExperience;

    // Validate multipliers
    if (!FMath::IsFinite(HealthMultiplier) || HealthMultiplier <= 0.0 ||
        !FMath::IsFinite(AttackMultiplier) || AttackMultiplier < 0.0 ||
        !FMath::IsFinite(DefenseMultiplier) || DefenseMultiplier < 0.0 ||
        !FMath::IsFinite(ExperienceMultiplier) || ExperienceMultiplier < 0.0)
    {
        return false;
    }

    FMHMonsterCalculatedStats CalculatedStats;

    // Health
    CalculatedStats.MaxHealth = Definition.MaxHealth * HealthMultiplier;

    // Attack
    CalculatedStats.PhysicalAttack = Definition.PhysicalAttack * AttackMultiplier;

    CalculatedStats.MagicalAttack = Definition.MagicAttack * AttackMultiplier;

    // Defense
    CalculatedStats.PhysicalDefense = Definition.PhysicalDefense * DefenseMultiplier;

    CalculatedStats.MagicalDefense = Definition.MagicDefense * DefenseMultiplier;

    // Movement
    CalculatedStats.MoveSpeed = Definition.MoveSpeed;
    CalculatedStats.ChaseSpeed = Definition.ChaseSpeed;

    // Attack behavior
    CalculatedStats.AttackSpeed = Definition.AttackSpeed;
    CalculatedStats.AttackCooldown = Definition.AttackCooldown;
    CalculatedStats.AttackRange = Definition.AttackRange;

    // Detection
    CalculatedStats.DetectionRange = Definition.DetectionRange;

    // Experience reward
    const double ExperienceReward =
        Definition.ExperienceReward * ExperienceMultiplier;

    // Validate health and combat stats
    if (!FMath::IsFinite(CalculatedStats.MaxHealth) || CalculatedStats.MaxHealth <= 0.0 ||
        !FMath::IsFinite(CalculatedStats.PhysicalAttack) || CalculatedStats.PhysicalAttack < 0.0 ||
        !FMath::IsFinite(CalculatedStats.MagicalAttack) || CalculatedStats.MagicalAttack < 0.0 ||
        !FMath::IsFinite(CalculatedStats.PhysicalDefense) || CalculatedStats.PhysicalDefense < 0.0 ||
        !FMath::IsFinite(CalculatedStats.MagicalDefense) || CalculatedStats.MagicalDefense < 0.0)
    {
        return false;
    }

    // Validate movement
    if (!FMath::IsFinite(CalculatedStats.MoveSpeed) || CalculatedStats.MoveSpeed < 0.0 ||
        !FMath::IsFinite(CalculatedStats.ChaseSpeed) || CalculatedStats.ChaseSpeed < 0.0)
    {
        return false;
    }

    // Validate attack behavior
    if (!FMath::IsFinite(CalculatedStats.AttackSpeed) || CalculatedStats.AttackSpeed <= 0.0 ||
        !FMath::IsFinite(CalculatedStats.AttackCooldown) || CalculatedStats.AttackCooldown < 0.1 ||
        !FMath::IsFinite(CalculatedStats.AttackRange) || CalculatedStats.AttackRange < 0.0)
    {
        return false;
    }

    // Validate detection
    if (!FMath::IsFinite(CalculatedStats.DetectionRange) ||
        CalculatedStats.DetectionRange < 0.0)
    {
        return false;
    }

    // Validate experience reward
    if (!FMath::IsFinite(ExperienceReward) ||
        ExperienceReward < 0.0 ||
        ExperienceReward > MAX_int32)
    {
        return false;
    }

    CalculatedStats.ExperienceReward = FMath::RoundToInt(ExperienceReward);

    // Return calculated stats
    OutStats = CalculatedStats;

    return true;
}
