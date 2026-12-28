#pragma once

#include "Components/Stats/MHStatComponent.h"
#include "Data/Item/MHItemInstance.h"
#include "Data/Item/MHEquipmentSlot.h"
#include "WebApi/MHCharacterInGameData.h"
#include "MHPlayerStatComponent.generated.h"

class UMHGrowthComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMHPrimaryAttributesChanged, bool, NewPrimary);

USTRUCT()
struct FMHPlayerResource
{
    GENERATED_BODY()

    FMHPlayerResource() = default;
    explicit FMHPlayerResource(double Initial) : Current(Initial), Maximum(Initial) {}

    UPROPERTY()
    double Current = 0.0;

    UPROPERTY()
    double Maximum = 0.0;

    bool SetCurrent(double Value);
    bool SetMaximum(double Value);
};

UCLASS(Abstract, Blueprintable)
class POTFOLIOMH_API UMHPlayerStatComponent : public UMHStatComponent
{
    GENERATED_BODY()

    // Settings
public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Stats|Offense")
    double AttackSpeed = 0.0;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Stats|Movement")
    double MoveSpeed = 400.0;

    // Settings
protected:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats|Primary")
    FMHPrimaryAttributeValues BasePrimaryAttributes;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats|Vitality")
    bool bUseVitalityLimits = false;

    // Level-one resource totals already include the class's starting vitality.
    UPROPERTY(EditDefaultsOnly, Category = "Stats|Vitality", meta = (ClampMin = "1"))
    double StartingHealth = 100.0;

    UPROPERTY(EditDefaultsOnly, Category = "Stats|Vitality", meta = (ClampMin = "1"))
    double StartingStamina = 100.0;

    UPROPERTY(EditDefaultsOnly, Category = "Stats|Vitality", meta = (ClampMin = "0"))
    double HealthPerVitality = 4.0;

    UPROPERTY(EditDefaultsOnly, Category = "Stats|Vitality", meta = (ClampMin = "0"))
    double StaminaPerVitality = 1.0;

    UPROPERTY(EditDefaultsOnly, Category = "Stats|Stamina", meta = (ClampMin = "0"))
    double SprintStartCost = 1.0;

    UPROPERTY(EditDefaultsOnly, Category = "Stats|Stamina", meta = (ClampMin = "0"))
    double SprintTickCost = 2.0;

    UPROPERTY(EditDefaultsOnly, Category = "Stats|Stamina", meta = (ClampMin = "0.01"))
    float SprintTickInterval = 1.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Stats|Stamina", meta = (ClampMin = "0"))
    double RecoveryPerTick = 1.0;

    UPROPERTY(EditDefaultsOnly, Category = "Stats|Stamina", meta = (ClampMin = "0.01"))
    float RecoveryInterval = 0.5f;

    // Runtime state
private:
    bool bEntryResourcesApplied = false;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_CurrentPrimaryAttributes,
        Category = "Stats|Primary", meta = (AllowPrivateAccess = "true"))
    FMHPrimaryAttributeValues CurrentPrimaryAttributes;

    TOptional<FMHPrimaryAttributeValues> PendingInvestments;

    TMap<EMHEquipmentSlot, TArray<FMHStatModifier>> EquippedModifiers;

    bool bVitalityInitialized = false;

    UPROPERTY(ReplicatedUsing = OnRep_Mana)
    FMHPlayerResource Mana{120.0};

    UPROPERTY(ReplicatedUsing = OnRep_Stamina)
    FMHPlayerResource Stamina{100.0};

    FTimerHandle StaminaTimer;

    bool bSprintDraining = false;

    // Lifecycle
protected:
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    // Queries
public:
    UFUNCTION(BlueprintPure, Category = "Stats|Primary")
    void GetCurrentPrimaryAttribute(EMHPrimaryAttribute Attribute, int32& AttributeValue) const;

    UFUNCTION(BlueprintPure, Category = "Stats|Mana")
    double GetCurrentMana() const { return Mana.Current; }

    UFUNCTION(BlueprintPure, Category = "Stats|Mana")
    double GetMaxMana() const { return Mana.Maximum; }

    UFUNCTION(BlueprintPure, Category = "Stats|Stamina")
    double GetCurrentStamina() const { return Stamina.Current; }

    UFUNCTION(BlueprintPure, Category = "Stats|Stamina")
    double GetMaxStamina() const { return Stamina.Maximum; }

    UFUNCTION(BlueprintPure, Category = "Stats|Stamina")
    bool HasStaminaAbove(double Required) const;

    // Operations
public:
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats")
    void InitializePlayerStats();

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Resources")
    void InitializeEntryResources(const FMHCharacterInGameData& CharacterData);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Primary")
    void RecalculatePrimaryAttributes();

    void RefreshFromGrowth(UMHGrowthComponent& Growth);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Equipment")
    void UpdateEquipmentModifiers(EMHEquipmentSlot ChangedSlot, const FMHItemInstance& Item);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Vitality")
    void InitializeVitalityLimits();

    void ApplyInvestedVitality(int32 InvestedVitality);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Mana")
    void SetCurrentMana(double Value);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Mana")
    void SetMaxMana(double Value);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Stamina")
    void SetCurrentStamina(double Value);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Stamina")
    void SetMaxStamina(double Value);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Stamina")
    void SpendStamina(double Amount);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Stamina")
    void RestoreStamina(double Amount);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Stamina")
    void StartSprintDrain();

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Stamina")
    void StartStaminaRecovery();

    // Delegates
public:
    UPROPERTY(BlueprintAssignable, Category = "Stats|Primary")
    FMHPrimaryAttributesChanged OnPrimaryAttributesChanged;

    // Delegate types
public:
    DECLARE_MULTICAST_DELEGATE_TwoParams(FResourceChanged, double, double);

    DECLARE_MULTICAST_DELEGATE(FSprintExhausted);

    // Delegate accessors
public:
    FResourceChanged& OnManaChangedNative()
    {
        return ManaChanged;
    }

    FResourceChanged& OnStaminaChangedNative()
    {
        return StaminaChanged;
    }

    // Resource delegate instances
private:
    FResourceChanged ManaChanged;
    FResourceChanged StaminaChanged;

    // Sprint delegate instances
public:
    FSprintExhausted OnSprintExhausted;

    // Resource notifications
private:
    void NotifyManaChanged();
    void NotifyStaminaChanged();

    // Calculations
protected:
    double CalculateEquipmentStat(EMHItemStatType Type, double Base) const override;

    // Internal updates
private:
    void UpdatePrimaryAttributes(const FMHPrimaryAttributeValues& Investments);

    void ApplyVitalityLimits(double HealthLimit, double StaminaLimit, bool bFill);

    // Event handlers
private:
    void DrainSprintTick();

    void RecoverStaminaTick();

    // Blueprint events
protected:
    UFUNCTION(BlueprintImplementableEvent, Category = "Stats|Mana")
    void ReceiveManaChanged();

    UFUNCTION(BlueprintImplementableEvent, Category = "Stats|Stamina")
    void ReceiveStaminaChanged();

    // Replication
public:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    // Replication callbacks
private:
    UFUNCTION()
    void OnRep_CurrentPrimaryAttributes();

    UFUNCTION()
    void OnRep_Mana();

    UFUNCTION()
    void OnRep_Stamina();
};
