#pragma once

#include "Components/ActorComponent.h"
#include "Data/Combat/MHDamageKind.h"
#include "Data/Item/Stat/MHItemStatType.h"
#include "MHStatComponent.generated.h"

// Health and combat stats shared by player and monster stat components.
UCLASS(Abstract, Blueprintable)
class POTFOLIOMH_API UMHStatComponent : public UActorComponent
{
    GENERATED_BODY()

    // Delegate types
public:
    DECLARE_MULTICAST_DELEGATE_TwoParams(FHealthChanged, double, double);
    DECLARE_MULTICAST_DELEGATE(FCombatStatsChanged);

    // Delegate accessors
public:
    FHealthChanged& OnHealthChangedNative()
    {
        return HealthChanged;
    }

    FCombatStatsChanged& OnCombatStatsChanged()
    {
        return CombatStatsChanged;
    }

    // Delegate instances
private:
    FHealthChanged HealthChanged;

    FCombatStatsChanged CombatStatsChanged;

    // Constants
public:
    static constexpr double DefaultPhysicalAttack = 100.0;

    // Settings
private:
    UPROPERTY(EditDefaultsOnly, BlueprintSetter = SetBasePhysicalAttack, Category = "Stats|Attack",
        meta = (AllowPrivateAccess = "true", DisplayName = "Base Physical Attack"))
    double AttackPower = DefaultPhysicalAttack;

    UPROPERTY(EditDefaultsOnly, BlueprintSetter = SetBaseMagicalAttack, Category = "Stats|Attack",
        meta = (AllowPrivateAccess = "true"))
    double BaseMagicalAttack = 0.0;

    UPROPERTY(EditDefaultsOnly, BlueprintSetter = SetBasePhysicalDefense, Category = "Stats|Defense",
        meta = (AllowPrivateAccess = "true", DisplayName = "Base Physical Defense"))
    double DefensePower = 0.0;

    UPROPERTY(EditDefaultsOnly, BlueprintSetter = SetBaseMagicalDefense, Category = "Stats|Defense",
        meta = (AllowPrivateAccess = "true"))
    double BaseMagicalDefense = 0.0;

    // Runtime state
private:
    UPROPERTY(ReplicatedUsing = OnRep_CombatStats)
    double PhysicalAttackPower = DefaultPhysicalAttack;

    UPROPERTY(ReplicatedUsing = OnRep_CombatStats)
    double MagicalAttackPower = 0.0;

    UPROPERTY(ReplicatedUsing = OnRep_CombatStats)
    double PhysicalDefensePower = 0.0;

    UPROPERTY(ReplicatedUsing = OnRep_CombatStats)
    double MagicalDefensePower = 0.0;

    UPROPERTY(ReplicatedUsing = OnRep_HealthCurrent, EditDefaultsOnly, BlueprintSetter = SetCurrentHp,
        Category = "Stats|Resources|Health", meta = (AllowPrivateAccess = "true"))
    double CurrentHp = 100.0;

    UPROPERTY(ReplicatedUsing = OnRep_HealthMaximum, EditDefaultsOnly, BlueprintSetter = SetMaxHp,
        Category = "Stats|Resources|Health", meta = (AllowPrivateAccess = "true"))
    double MaxHp = 100.0;

    // Lifecycle
public:
    UMHStatComponent();

    // Lifecycle
protected:
    void BeginPlay() override;

    // Queries
public:
    UFUNCTION(BlueprintPure, Category = "Stats|Attack")
    double GetAttackPower(EMHDamageKind Kind) const;

    UFUNCTION(BlueprintPure, Category = "Stats|Defense")
    double GetDefensePower(EMHDamageKind Kind) const;

    UFUNCTION(BlueprintPure, BlueprintAuthorityOnly, Category = "Stats|Defense")
    double CalculateDamageAfterDefense(double RawDamage, EMHDamageKind Kind) const;

    UFUNCTION(BlueprintPure, Category = "Stats|Resources|Health")
    double GetCurrentHp() const { return CurrentHp; }

    UFUNCTION(BlueprintPure, Category = "Stats|Resources|Health")
    double GetMaxHp() const { return MaxHp; }

    // Operations
public:
    // 피해 적용 후 체력이 0이면 true를 반환합니다.
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Resources|Health")
    bool ApplyDamageToHealth(double AppliedDamage);

    // Calculations
protected:
    virtual double CalculateEquipmentStat(EMHItemStatType Type, double Base) const;

    // Internal updates
protected:
    UFUNCTION(BlueprintSetter)
    void SetBasePhysicalDefense(double Value);

    void RefreshCombatStats();

    // bFill이 true면 현재 HP를 채우고, false면 새 최대치 범위 안에서 유지합니다.
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Resources|Health",
        meta = (BlueprintProtected = "true"))
    void SetHealthLimits(double NewMaxHp, bool bFill);

    // Base combat stat initialization
protected:
    void SetBaseCombatStats(
        double PhysicalAttack,
        double MagicalAttack,
        double PhysicalDefense,
        double MagicalDefense
    );

    // Internal updates
private:
    UFUNCTION(BlueprintSetter)
    void SetBasePhysicalAttack(double Value);

    UFUNCTION(BlueprintSetter)
    void SetBaseMagicalAttack(double Value);

    UFUNCTION(BlueprintSetter)
    void SetBaseMagicalDefense(double Value);

    // Health restoration
protected:
    UFUNCTION(BlueprintSetter)
    void SetCurrentHp(double Value);

    // Health limits
private:

    UFUNCTION(BlueprintSetter)
    void SetMaxHp(double Value);

    // Health notifications
protected:
    void NotifyHealthChanged();

    // Combat stat notifications
private:
    void NotifyCombatStatsChanged();

    // Blueprint events
protected:
    // 플레이어와 몬스터의 자식 BP가 각각 자기 UI에 변경을 전달합니다.
    UFUNCTION(BlueprintImplementableEvent, Category = "Stats|Resources|Health")
    void OnHealthChanged(double NewCurrentHp, double NewMaxHp);

    // Replication
public:
    void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    // Replication callbacks
private:
    UFUNCTION()
    void OnRep_HealthCurrent();

    UFUNCTION()
    void OnRep_HealthMaximum();

    UFUNCTION()
    void OnRep_CombatStats();
};
