#pragma once

#include "Animation/AnimNotifies/AnimNotify.h"
#include "Data/Combat/MHDamageKind.h"
#include "Engine/EngineTypes.h"
#include "MHAttackNotify.generated.h"

class AMHInGameCharacter;

UCLASS(Abstract, Blueprintable)
class POTFOLIOMH_API UMHAttackNotify : public UAnimNotify
{
    GENERATED_BODY()

    // Damage settings
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Damage")
    EMHDamageKind DamageKind = EMHDamageKind::Physical;

    // Trace settings
protected:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Trace")
    TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Trace", meta = (ClampMin = "0"))
    int32 MaxHitTargets = 0;

    // Debug settings
protected:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Debug")
    bool bDrawDebug = false;

    // Notify lifecycle
public:
    virtual void Notify(
        USkeletalMeshComponent* MeshComp,
        UAnimSequenceBase* Animation,
        const FAnimNotifyEventReference& EventReference
    ) override final;

    // Attack implementation
protected:
    virtual bool UsesNativeAttackTrace() const;

    virtual bool GetAttackTraceRange(
        const USkeletalMeshComponent* MeshComp,
        AActor* Attacker,
        FVector& OutStart,
        FVector& OutEnd,
        double& OutRadius
    ) const;

    virtual FVector GetAttackDirection(const AActor* Attacker, const FHitResult& HitInfo) const;

    virtual AActor* GetDamageCauser(AActor* Attacker) const;

    // Weapon range queries
protected:
    bool GetWeaponAttackRange(
        AActor* Attacker,
        double& OutRadius,
        double& OutDistance
    ) const;

    // Attack trace
private:
    bool PerformAttackTrace(
        AActor* Attacker,
        const FVector& Start,
        const FVector& End,
        double Radius,
        TArray<FHitResult>& OutHits
    ) const;

    // Target validation
private:
    bool IsValidAttackTarget(const AActor* Attacker, const AMHInGameCharacter* Target) const;

    // Hit processing
private:
    void ProcessAttackHits(AActor* Attacker, const TArray<FHitResult>& Hits) const;

    // Damage queries
public:
    UFUNCTION(BlueprintPure, Category = "Attack")
    double GetNotifyAttackPower(const AActor* Attacker) const;

    // Damage operations
public:
    UFUNCTION(BlueprintCallable, BlueprintPure = false, BlueprintAuthorityOnly, Category = "Attack")
    float ApplyAttackPointDamage(
        AActor* DamagedActor,
        float BaseDamage,
        FVector HitFromDirection,
        const FHitResult& HitInfo,
        AController* EventInstigator,
        AActor* DamageCauser
    ) const;
};
