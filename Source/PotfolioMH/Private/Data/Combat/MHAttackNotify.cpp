#include "Data/Combat/MHAttackNotify.h"

#include "Components/Stats/MHStatComponent.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"

double UMHAttackNotify::GetNotifyAttackPower(const AActor* Attacker) const
{
    const UMHStatComponent* Stats = nullptr;
    if (Attacker)
    {
        Stats = Attacker->FindComponentByClass<UMHStatComponent>();
    }
    if (Stats)
        return Stats->GetAttackPower(DamageKind);
    if (DamageKind == EMHDamageKind::Physical)
    {
        return UMHStatComponent::DefaultPhysicalAttack;
    }
    return 0.0;
}

float UMHAttackNotify::ApplyAttackPointDamage(AActor* DamagedActor, float BaseDamage, FVector HitFromDirection,
    const FHitResult& HitInfo, AController* EventInstigator, AActor* DamageCauser) const
{
    if (!IsValid(DamagedActor) || !DamagedActor->HasAuthority() || DamagedActor->GetNetMode() == NM_Client
        || !FMath::IsFinite(BaseDamage) || BaseDamage <= 0.0f)
        return 0.0f;

    const auto* Stats = DamagedActor->FindComponentByClass<UMHStatComponent>();
    float Damage = BaseDamage;
    if (Stats)
    {
        Damage = static_cast<float>(Stats->CalculateDamageAfterDefense(BaseDamage, DamageKind));
    }
    return UGameplayStatics::ApplyPointDamage(DamagedActor, Damage, HitFromDirection, HitInfo,
        EventInstigator, DamageCauser, nullptr);
}
