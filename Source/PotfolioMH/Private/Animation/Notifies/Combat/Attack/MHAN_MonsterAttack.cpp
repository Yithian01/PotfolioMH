#include "Animation/Notifies/Combat/Attack/MHAN_MonsterAttack.h"

#include "Components/SkeletalMeshComponent.h"

// Attack implementation
bool UMHAN_MonsterAttack::UsesNativeAttackTrace() const
{
    return true;
}

bool UMHAN_MonsterAttack::GetAttackTraceRange(
    const USkeletalMeshComponent* MeshComp,
    AActor* Attacker,
    FVector& OutStart,
    FVector& OutEnd,
    double& OutRadius) const
{
    OutStart = FVector::ZeroVector;
    OutEnd = FVector::ZeroVector;
    OutRadius = 0.0;

    if (!IsValid(MeshComp) || !IsValid(Attacker))
    {
        return false;
    }

    if (!FMath::IsFinite(AttackRadius) || AttackRadius <= 0.0)
    {
        return false;
    }

    if (!FMath::IsFinite(AttackDistance) || AttackDistance < 0.0)
    {
        return false;
    }

    OutStart = Attacker->GetActorLocation();
    OutEnd = OutStart + Attacker->GetActorForwardVector() * AttackDistance;
    OutRadius = AttackRadius;

    return true;
}
