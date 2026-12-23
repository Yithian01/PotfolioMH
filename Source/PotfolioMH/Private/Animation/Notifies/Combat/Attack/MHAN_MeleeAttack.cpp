#include "Animation/Notifies/Combat/Attack/MHAN_MeleeAttack.h"

#include "Engine/HitResult.h"
#include "GameFramework/Actor.h"

// Attack implementation
bool UMHAN_MeleeAttack::UsesNativeAttackTrace() const
{
    return true;
}

bool UMHAN_MeleeAttack::GetAttackTraceRange(
    const USkeletalMeshComponent* MeshComp,
    AActor* Attacker,
    FVector& OutStart,
    FVector& OutEnd,
    double& OutRadius) const
{
    OutStart = FVector::ZeroVector;
    OutEnd = FVector::ZeroVector;
    OutRadius = 0.0;

    if (!IsValid(Attacker))
    {
        return false;
    }

    double AttackDistance = 0.0;
    if (!GetWeaponAttackRange(Attacker, OutRadius, AttackDistance))
    {
        return false;
    }

    OutStart = Attacker->GetActorLocation();
    OutEnd = OutStart + Attacker->GetActorForwardVector() * AttackDistance;

    return true;
}

// Attack direction
FVector UMHAN_MeleeAttack::GetAttackDirection(
    const AActor* Attacker,
    const FHitResult& HitInfo) const
{
    return -HitInfo.ImpactNormal;
}

// Damage source
AActor* UMHAN_MeleeAttack::GetDamageCauser(AActor* Attacker) const
{
    return Attacker;
}
