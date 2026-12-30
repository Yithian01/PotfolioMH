#pragma once

#include "Components/ActorComponent.h"
#include "Data/Combat/MHCombatState.h"
#include "Data/Combat/MHPlayerActionType.h"
#include "Engine/TimerHandle.h"
#include "MHCombatComponent.generated.h"

class UMHEquipmentComponent;
class UMHPlayerStatComponent;
class UMHMeleeWeaponData;
class UAnimMontage;
class ACharacter;
class UDataTable;

UCLASS(Blueprintable, meta = (BlueprintSpawnableComponent))
class POTFOLIOMH_API UMHCombatComponent : public UActorComponent
{
    GENERATED_BODY()

    // Constructor
public:
    UMHCombatComponent();

    // Owner reference
private:
    UPROPERTY(Transient)
    TObjectPtr<ACharacter> PlayerRef = nullptr;

    // Combat initialization
public:
    UFUNCTION(BlueprintCallable, Category = "Combat|Initialization")
    void InitializeCombat(UMHEquipmentComponent* EquipmentComponent, UMHPlayerStatComponent* StatComponent);

    // Component references 
protected:
    UPROPERTY(Transient, BlueprintReadWrite, Category = "Combat|Reference", meta = (BlueprintProtected="true"))
    TObjectPtr<UMHEquipmentComponent> EquipmentComponentRef = nullptr;

    UPROPERTY(Transient, BlueprintReadWrite, Category = "Combat|Reference", meta = (BlueprintProtected = "true"))
    TObjectPtr<UMHPlayerStatComponent> StatComponentRef = nullptr;

    // Combat state
protected:
    UPROPERTY(Replicated, BlueprintReadWrite, Category = "Combat|State", meta = (BlueprintProtected = "true"))
    EMHCombatState CombatState = EMHCombatState::Idle;

    UPROPERTY(Transient, BlueprintReadWrite, Category = "Combat|Combo|State", meta = (BlueprintProtected = "true"))
    int32 CurrentComboCount = 0;

    UPROPERTY(Transient, BlueprintReadWrite, Category = "Combat|Combo|State", meta = (BlueprintProtected = "true"))
    int32 PlayingComboCount = 0;

    // Combat data
protected:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Data")
    TObjectPtr<UDataTable> CombatActionRuleTable = nullptr;

    UPROPERTY(BlueprintReadWrite, Category = "Combat|Combo|Settings", meta = (BlueprintProtected = "true"))
    bool bCanComboAttack = true;

    UPROPERTY(BlueprintReadWrite, Category = "Combat|Combo|Settings", meta = (BlueprintProtected = "true"))
    int32 MaxComboCount = -1;

    UPROPERTY(BlueprintReadWrite, Category = "Combat|Combo|Settings", meta = (BlueprintProtected = "true"))
    double ComboResetTime = 0.0;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Dodge|Settings", meta = (ClampMin = "0.0"))
    double DodgeStaminaCost = 30.0;

    // Weapon data queries
private:
    const UMHMeleeWeaponData* GetCurrentMeleeWeaponData();

    // Melee attack range
public:
    UFUNCTION(BlueprintPure, Category = "Combat|Attack|Range")
    bool GetMeleeAttackRange(double& OutAttackRadius, double& OutAttackDistance);

    // Combo settings
private:
    void RefreshComboSettings();

    // Attack speed queries
private:
    float GetAttackPlayRate();

    // Combo timer
protected:
    UPROPERTY(Transient, BlueprintReadWrite, Category = "Combat|Combo|Timer", meta = (BlueprintProtected = "true"))
    FTimerHandle ComboTimerHandle;  

    // Component Action 
public:
    UFUNCTION(BlueprintPure, Category = "Combat|Action|State")
    EMHCombatState GetCombatState() const
    {
        return CombatState;
    }

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Combat|Action|Dodge")
    void EndDodge();

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Combat|Action|Finish")
    void FinishAction();

    UFUNCTION(BlueprintPure, Category = "Combat|Action|Query", meta = (ReturnDisplayName = "bIsEnableInput"))
    bool CanPerformAction(EMHPlayerActionType ActionType) const;

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Combat|Action|HitReaction")
    void HitReaction();

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Combat|Action|Attack")
    void BeginAttackInput();

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Combat|Action|Combo")
    void CheckCombo();

    // Component queries
protected:
    UFUNCTION(BlueprintPure, Category = "Combat|Internal|Reference", meta = (BlueprintProtected = "true", ReturnDisplayName = "PlayerRef"))
    ACharacter* GetOrCreatePlayer();

    UFUNCTION(BlueprintPure, Category = "Combat|Internal|Reference", meta = (BlueprintProtected="true", ReturnDisplayName = "EquipmentComponentRef"))
    UMHEquipmentComponent* GetOrCreateEquipmentComponent();

    UFUNCTION(BlueprintPure, Category = "Combat|Internal|Reference", meta = (BlueprintProtected = "true", ReturnDisplayName = "StatComponentRef"))
    UMHPlayerStatComponent* GetOrCreateStatComponent();

    UFUNCTION(BlueprintCallable, Category = "Combat|Internal|Montage", meta = (BlueprintProtected = "true"))
    void GetDodgeMontageAndSection(double Direction, bool& bSucceeded, UAnimMontage*& WeaponMontage, FName& SectionName);

    UFUNCTION(BlueprintPure, Category = "Combat|Internal|Montage", meta = (BlueprintProtected = "true"))
    void GetComboAttackMontageAndSection(int32 ComboCount, UAnimMontage*& ComboAttackMontage, FName& SectionName);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Combat|Action|State", meta = (BlueprintProtected = "true"))
    void SetIdleState();


    // Combo management
protected:
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Combat|Internal|Combo", meta = (BlueprintProtected = "true"))
    void EndCombatAttack();

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Combat|Internal|Combo", meta = (BlueprintProtected = "true"))
    void HandleComboTimeout();

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Combat|Internal|Combo", meta = (BlueprintProtected = "true"))
    void StartComboAttack();

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Combat|Internal|Dodge", meta = (BlueprintProtected = "true"))
    void StartDodge(double DodgeDirection);


public:
    UFUNCTION(Server, Reliable, BlueprintCallable, Category = "Combat|RPC|Dodge")
    void C2S_HandleStartDodge(double DodgeDirection);

    // Combo montage RPC
protected:
    UFUNCTION(NetMulticast, Reliable, BlueprintCallable, Category = "Combat|RPC|Combo", meta = (BlueprintProtected = "true"))
    void S2M_PlayComboAttackMontage(UAnimMontage* AttackMontage, FName SectionName, float PlayRate);

    virtual void S2M_PlayComboAttackMontage_Implementation(UAnimMontage* AttackMontage, FName SectionName, float PlayRate);

    virtual void C2S_HandleStartDodge_Implementation(double DodgeDirection);

    UFUNCTION(NetMulticast, Reliable, BlueprintCallable, Category = "Combat|RPC|Dodge", meta = (BlueprintProtected = "true"))
    void S2M_PlayDodgeMontage(UAnimMontage* DodgeMontage, FName SectionName);   

    virtual void S2M_PlayDodgeMontage_Implementation(UAnimMontage* DodgeMontage, FName SectionName);

    // Montage callbacks
private:
    void HandleComboAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted);

    // Combat rule helpers
private:
    static FName MakeCombatActionRuleRowName(EMHCombatState State, EMHPlayerActionType ActionType);

    // Network replication
public:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;


};
