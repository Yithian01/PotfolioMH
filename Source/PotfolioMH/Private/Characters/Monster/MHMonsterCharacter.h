#pragma once

#include "Characters/MHInGameCharacter.h"
#include "MHMonsterCharacter.generated.h"

UCLASS(Blueprintable)
class POTFOLIOMH_API AMHMonsterCharacter : public AMHInGameCharacter
{
    GENERATED_BODY()

    // Lifecycle
public:
    AMHMonsterCharacter(const FObjectInitializer& ObjectInitializer);

    // Replication
public:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    // Attack state
protected:
    UPROPERTY(BlueprintReadWrite, Category = "Monster|Attack", meta = (BlueprintProtected = "true"))
    bool bIsEnableAttack = true;

    // Combat state
protected:
    UPROPERTY(Replicated, BlueprintReadWrite, Category = "Monster|Combat", meta = (BlueprintProtected = "true"))
    bool bIsCombat = false;

    // State queries
public:
    UFUNCTION(BlueprintPure, Category = "Monster|Attack")
    bool CanAttack() const { return bIsEnableAttack; }

    UFUNCTION(BlueprintPure, Category = "Monster|Combat")
    bool IsInCombat() const { return bIsCombat; }

    // Target detection
public:
    UFUNCTION(BlueprintPure, Category = "Monster|Detection")
    bool GetForwardArc(FVector TargetLocation) const;

    // Attack timer callback
protected:
    UFUNCTION(BlueprintCallable, Category = "Monster|Attack", meta = (BlueprintProtected = "true"))
    void EnableAttack();
};
