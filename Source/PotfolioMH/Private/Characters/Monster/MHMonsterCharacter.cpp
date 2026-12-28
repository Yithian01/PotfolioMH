#include "Characters/Monster/MHMonsterCharacter.h"
#include "Net/UnrealNetwork.h"

// Lifecycle
AMHMonsterCharacter::AMHMonsterCharacter(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
}

// Replication
void AMHMonsterCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(AMHMonsterCharacter, bIsCombat);
}

// Target detection
bool AMHMonsterCharacter::GetForwardArc(FVector TargetLocation) const
{
    const FVector Direction = (TargetLocation - GetActorLocation()).GetSafeNormal();
    return FVector::DotProduct(Direction, GetActorForwardVector()) >= 0.707;
}

// Attack timer callback
void AMHMonsterCharacter::EnableAttack()
{
    bIsEnableAttack = true;
}
