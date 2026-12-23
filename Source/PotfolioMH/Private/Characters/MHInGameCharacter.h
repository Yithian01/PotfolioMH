#pragma once

#include "GameFramework/Character.h"
#include "MHInGameCharacter.generated.h"

UCLASS(Blueprintable)
class POTFOLIOMH_API AMHInGameCharacter : public ACharacter
{
    GENERATED_BODY()

    // Lifecycle
public:
    AMHInGameCharacter(const FObjectInitializer& ObjectInitializer);

    // Relication
public:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    
    // Charater state
protected:
    UPROPERTY(Replicated, BlueprintReadOnly, Category = "Character|State")
    bool bIsInvincible = false;

    UPROPERTY(Replicated, BlueprintReadWrite, Category = "Character|State", meta = (BlueprintProtected = "true"))
    bool bIsDead = false;

    // Damage processing
protected:
    UFUNCTION(BlueprintCallable, BlueprintNativeEvent, BlueprintAuthorityOnly, Category = "Character|Damage", meta = (ForceAsFunction, BlueprintProtected = "true"))
    void TakeDamageProcess(double AppliedDamage);

    virtual void TakeDamageProcess_Implementation(double AppliedDamage);

    // Point damage
protected:
    virtual float InternalTakePointDamage(
        float Damage,
        const FPointDamageEvent& PointDamageEvent,
        AController* EventInstigator,
        AActor* DamageCauser
    ) override;

    // Invincibility
public:
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Character|State")
    void SetInvincible(bool bNewInvincible);

    UFUNCTION(BlueprintPure, Category = "Character|State")
    bool GetInvincible() const;
};
