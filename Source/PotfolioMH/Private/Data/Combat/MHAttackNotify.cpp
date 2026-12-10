#include "Data/Combat/MHAttackNotify.h"

#include "Components/MHStatComponent.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"

double UMHAttackNotify::GetNotifyAttackPower(const AActor* Attacker) const
{
    const auto* Stats = Attacker ? Attacker->FindComponentByClass<UMHStatComponent>() : nullptr;
    if (Stats)
        return Stats->GetAttackPower(DamageKind);
    return DamageKind == EMHDamageKind::Physical ? UMHStatComponent::DefaultPhysicalAttack : 0.0;
}

float UMHAttackNotify::ApplyAttackPointDamage(AActor* DamagedActor, float BaseDamage, FVector HitFromDirection,
    const FHitResult& HitInfo, AController* EventInstigator, AActor* DamageCauser) const
{
    if (!IsValid(DamagedActor) || !DamagedActor->HasAuthority() || DamagedActor->GetNetMode() == NM_Client
        || !FMath::IsFinite(BaseDamage) || BaseDamage <= 0.0f)
        return 0.0f;

    const auto* Stats = DamagedActor->FindComponentByClass<UMHStatComponent>();
    const float Damage = Stats ? static_cast<float>(Stats->CalculateDamageAfterDefense(BaseDamage, DamageKind)) : BaseDamage;
    return UGameplayStatics::ApplyPointDamage(DamagedActor, Damage, HitFromDirection, HitInfo,
        EventInstigator, DamageCauser, nullptr);
}
