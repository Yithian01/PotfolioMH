#include "Characters/MHInGameCharacter.h"
#include "Engine/DamageEvents.h"

#include "Net/UnrealNetwork.h"

AMHInGameCharacter::AMHInGameCharacter(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
}

void AMHInGameCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(AMHInGameCharacter, bIsInvincible);
    DOREPLIFETIME(AMHInGameCharacter, bIsDead);
}

void AMHInGameCharacter::TakeDamageProcess_Implementation(double AppliedDamage)
{
}

// Point damage
float AMHInGameCharacter::InternalTakePointDamage(float Damage, const FPointDamageEvent& PointDamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
    if (!HasAuthority())
    {
        return 0.0f;
    }

    if (bIsInvincible || bIsDead)
    {
        return 0.0f;
    }

    const float ActualDamage = Super::InternalTakePointDamage(
        Damage,
        PointDamageEvent,
        EventInstigator,
        DamageCauser
    );

    if (ActualDamage <= 0.0f)
    {
        return 0.0f;
    }

    TakeDamageProcess(ActualDamage);

    return ActualDamage;
}


void AMHInGameCharacter::SetInvincible(bool bNewInvincible)
{
    if (!HasAuthority())
    {
        return;
    }

    bIsInvincible = bNewInvincible;
}

bool AMHInGameCharacter::GetInvincible() const
{
    return bIsInvincible;
}
