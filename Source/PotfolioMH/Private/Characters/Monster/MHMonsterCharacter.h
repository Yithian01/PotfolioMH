#pragma once

#include "Characters/MHInGameCharacter.h"
#include "Data/Monster/MHMonsterType.h"
#include "Data/Monster/MHMonsterGrade.h"
#include "MHMonsterCharacter.generated.h"

class UMHMonsterStatComponent;
class UAnimMontage;

struct FMHMonsterDefinitionRow;
struct FMHMonsterGradeRow;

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

    // Character component references
private:
    UPROPERTY(Transient)
    TObjectPtr<UMHMonsterStatComponent> MonsterStatComponentRef = nullptr;

    // Character component access
protected:
    UMHMonsterStatComponent* GetOrCreateMonsterStatComponent();

    // Monster identity
private:
    UPROPERTY(Replicated)
    EMHMonsterType MonsterType = EMHMonsterType::None;

    UPROPERTY(Replicated)
    EMHMonsterGrade MonsterGrade = EMHMonsterGrade::Normal;

    UPROPERTY(Replicated)
    int32 MonsterLevel = 1;

    // Monster appearance
private:
    UPROPERTY(ReplicatedUsing = OnRep_MonsterMeshScale)
    double MonsterMeshScale = 0.0;

    // Monster appearance application
private:
    void ApplyMonsterAppearance();

    // Monster appearance replication
private:
    UFUNCTION()
    void OnRep_MonsterMeshScale();

    // Monster initialization
public:
    bool InitializeMonster(
        const FMHMonsterDefinitionRow& Definition,
        const FMHMonsterGradeRow& Grade,
        int32 InMonsterLevel,
        int32 PlayerCount);

    // Monster identity initialization
private:
    bool InitializeMonsterIdentity(
        EMHMonsterType InMonsterType,
        EMHMonsterGrade InMonsterGrade,
        int32 InMonsterLevel);

    // Monster identity queries
public:
    UFUNCTION(BlueprintPure, Category = "Monster|Identity")
    EMHMonsterType GetMonsterType() const
    {
        return MonsterType;
    }

    UFUNCTION(BlueprintPure, Category = "Monster|Identity")
    EMHMonsterGrade GetMonsterGrade() const
    {
        return MonsterGrade;
    }

    UFUNCTION(BlueprintPure, Category = "Monster|Identity")
    int32 GetMonsterLevel() const
    {
        return MonsterLevel;
    }

    // Attack settings
protected:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster|Attack")
    TObjectPtr<UAnimMontage> AttackMontage = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster|Attack", meta = (ClampMin = "1"))
    int32 AttackSectionCount = 2;

    // Attack timer
private:
    FTimerHandle AttackTimerHandle;

    // Attack execution
public:
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Monster|Attack")
    bool TryStartAttack();

    // Attack multicast RPC
protected:
    UFUNCTION(NetMulticast, Reliable)
    void S2M_PlayAttack(FName SectionName, float PlayRate);

    virtual void S2M_PlayAttack_Implementation(FName SectionName, float PlayRate);

    UFUNCTION(NetMulticast, Reliable)
    void S2M_StopAttackAnim();

    virtual void S2M_StopAttackAnim_Implementation();

    // Attack state
protected:
    UPROPERTY(BlueprintReadWrite, Category = "Monster|Attack", meta = (BlueprintProtected = "true"))
    bool bIsEnableAttack = true;

    // Combat state
protected:
    UPROPERTY(Replicated, BlueprintReadWrite, Category = "Monster|Combat", meta = (BlueprintProtected = "true"))
    bool bIsCombat = false;

    // Combat movement
public:
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Monster|Combat")
    void ChangeCombatModeSpeed(bool bCombatMode);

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

    // Damage processing
protected:
    virtual void TakeDamageProcess_Implementation(double AppliedDamage) override;

    // Death processing
private:
    void HandleDeath();
};
