#pragma once

#include "Animation/Notifies/Combat/Attack/MHAttackNotify.h"
#include "MHAN_MonsterAttack.generated.h"

UCLASS(Blueprintable, meta = (DisplayName = "MH Monster Attack"))
class POTFOLIOMH_API UMHAN_MonsterAttack : public UMHAttackNotify
{
    GENERATED_BODY()

    // Monster attack range
protected:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Range",
        meta = (ClampMin = "0.1", Units = "cm"))
    double AttackRadius = 300.0;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Range",
        meta = (ClampMin = "0.0", Units = "cm"))
    double AttackDistance = 300.0;

    // Attack implementation
protected:
    virtual bool UsesNativeAttackTrace() const override;

    virtual bool GetAttackTraceRange(
        const USkeletalMeshComponent* MeshComp,
        AActor* Attacker,
        FVector& OutStart,
        FVector& OutEnd,
        double& OutRadius
    ) const override;
};
