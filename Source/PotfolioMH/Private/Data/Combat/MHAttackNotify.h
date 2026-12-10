#pragma once

#include "Animation/AnimNotifies/AnimNotify.h"
#include "Data/Combat/MHDamageKind.h"
#include "MHAttackNotify.generated.h"

UCLASS(Abstract, Blueprintable)
class POTFOLIOMH_API UMHAttackNotify : public UAnimNotify
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
    EMHDamageKind DamageKind = EMHDamageKind::Physical;

    UFUNCTION(BlueprintPure, Category = "Attack")
    double GetNotifyAttackPower(const AActor* Attacker) const;

    UFUNCTION(BlueprintCallable, BlueprintPure = false, BlueprintAuthorityOnly, Category = "Attack")
    float ApplyAttackPointDamage(AActor* DamagedActor, float BaseDamage, FVector HitFromDirection,
        const FHitResult& HitInfo, AController* EventInstigator, AActor* DamageCauser) const;
};
