#pragma once

#include "CoreMinimal.h"
#include "MHMonsterScaling.generated.h"

// Use the participating player count at spawn time. A coefficient of 0.5 adds 50%.
USTRUCT(BlueprintType)
struct POTFOLIOMH_API FMHMonsterScaling
{
    GENERATED_BODY()

    // Multiplayer coefficients
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Multiplayer", meta = (ClampMin = "0.0"))
    double HealthPerAdditionalPlayer = 0.5;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Multiplayer", meta = (ClampMin = "0.0"))
    double AttackPerAdditionalPlayer = 0.05;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Multiplayer", meta = (ClampMin = "0.0"))
    double ExperiencePerAdditionalPlayer = 0.5;

    // Multiplayer multipliers
public:
    double CalculateHealthMultiplier(int32 PlayerCount) const
    {
        return CalculateMultiplier(PlayerCount, HealthPerAdditionalPlayer);
    }

    double CalculateAttackMultiplier(int32 PlayerCount) const
    {
        return CalculateMultiplier(PlayerCount, AttackPerAdditionalPlayer);
    }

    double CalculateExperienceMultiplier(int32 PlayerCount) const
    {
        return CalculateMultiplier(PlayerCount, ExperiencePerAdditionalPlayer);
    }

    // Single-player baseline
private:
    static double CalculateMultiplier(int32 PlayerCount, double PerAdditionalPlayer)
    {
        if (PlayerCount <= 1 || !FMath::IsFinite(PerAdditionalPlayer) || PerAdditionalPlayer <= 0.0)
        {
            return 1.0;
        }

        return 1.0 + (PlayerCount - 1) * PerAdditionalPlayer;
    }
};
