#pragma once

#include "Animation/Notifies/Combat/Attack/MHAttackNotify.h"
#include "MHAN_MeleeAttack.generated.h"

UCLASS(Blueprintable, meta = (DisplayName = "MH Melee Attack"))
class POTFOLIOMH_API UMHAN_MeleeAttack : public UMHAttackNotify
{
    GENERATED_BODY()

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

    // Attack direction
protected:
    virtual FVector GetAttackDirection(
        const AActor* Attacker,
        const FHitResult& HitInfo
    ) const override;

    // Damage source
protected:
    virtual AActor* GetDamageCauser(AActor* Attacker) const override;
};
