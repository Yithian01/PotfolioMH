#pragma once

#include "Components/ActorComponent.h"
#include "Data/Combat/MHCombatState.h"
#include "MHCombatComponent.generated.h"

class UMHEquipmentComponent;
class UMHPlayerStatComponent;
class UAnimMontage;
class ACharacter;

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

    // Component references
protected:
    UPROPERTY(Transient, BlueprintReadWrite, Category = "Combat|Reference", meta = (BlueprintProtected="true"))
    TObjectPtr<UMHEquipmentComponent> EquipmentComponentRef = nullptr;

    UPROPERTY(Transient, BlueprintReadWrite, Category = "Combat|Reference", meta = (BlueprintProtected = "true"))
    TObjectPtr<UMHPlayerStatComponent> StatComponentRef = nullptr;

    UPROPERTY(Replicated, BlueprintReadWrite, Category = "Combat|State", meta = (BlueprintProtected = "true"))
    EMHCombatState CombatState = EMHCombatState::Idle;

    // Component Action 
public:
    UFUNCTION(BlueprintPure, Category = "Combat|Action|State")
    EMHCombatState GetCombatState() const
    {
        return CombatState;
    }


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


    // Network replication
public:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;


};
