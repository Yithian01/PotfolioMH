#pragma once

#include "Components/Stats/MHStatComponent.h"
#include "Data/Item/Core/MHItemInstance.h"
#include "Data/Item/Equipment/MHEquipmentSlot.h"
#include "Data/Character/MHAttributeScaling.h"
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

    // Lifecycle
protected:
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    // Default combat settings
public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Stats|Offense")
    double AttackSpeed = 0.0;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Stats|Movement")
    double MoveSpeed = 400.0;

    // Attribute scaling settings
protected:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats|Scaling")
    FMHAttributeScaling AttributeScaling;

    // Stamina consumption settings
protected:
    UPROPERTY(EditDefaultsOnly, Category = "Stats|Stamina", meta = (ClampMin = "0"))
    double SprintStartCost = 1.0;

    UPROPERTY(EditDefaultsOnly, Category = "Stats|Stamina", meta = (ClampMin = "0"))
    double SprintTickCost = 2.0;

    UPROPERTY(EditDefaultsOnly, Category = "Stats|Stamina", meta = (ClampMin = "0.01"))
    float SprintTickInterval = 1.0f;

    // Stamina recovery settings
protected:
    UPROPERTY(EditDefaultsOnly, Category = "Stats|Stamina",
        meta = (ClampMin = "0"))
    double RecoveryPerTick = 1.0;

    UPROPERTY(EditDefaultsOnly, Category = "Stats|Stamina",
        meta = (ClampMin = "0.01"))
    float RecoveryInterval = 0.5f;

    // Character entry state
private:
    bool bEntryResourcesApplied = false;

    bool bResourcesInitialized = false;

    TOptional<FMHPrimaryAttributeValues> PendingInvestments;

    // Character initialization
public:
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Initialization")
    void InitializePlayerStats();

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Initialization")
    void InitializeEntryResources(const FMHCharacterInGameData& CharacterData);

    // Replicated attributes
private:
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_CurrentPrimaryAttributes, Category = "Stats|Primary", meta = (AllowPrivateAccess = "true"))
    FMHPrimaryAttributeValues CurrentPrimaryAttributes;

    // Replicated resources
private:
    UPROPERTY(ReplicatedUsing = OnRep_Mana)
    FMHPlayerResource Mana{ 100.0 };

    UPROPERTY(ReplicatedUsing = OnRep_Stamina)
    FMHPlayerResource Stamina{ 100.0 };

    // Replication
public:
    virtual void GetLifetimeReplicatedProps(
        TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    // Replication callbacks
private:
    UFUNCTION()
    void OnRep_CurrentPrimaryAttributes();

    UFUNCTION()
    void OnRep_Mana();

    UFUNCTION()
    void OnRep_Stamina();

    // Runtime equipment state
private:
    TMap<EMHEquipmentSlot, TArray<FMHStatModifier>> EquippedModifiers;

    bool bEquipmentDirty = false;

    // Runtime stamina state
private:
    FTimerHandle StaminaTimer;

    bool bSprintDraining = false;

    // Primary attribute queries
public:
    UFUNCTION(BlueprintPure, Category = "Stats|Primary")
    void GetCurrentPrimaryAttribute(EMHPrimaryAttribute Attribute, int32& AttributeValue) const;

    // Mana queries
public:
    UFUNCTION(BlueprintPure, Category = "Stats|Mana")
    double GetCurrentMana() const { return Mana.Current; }

    UFUNCTION(BlueprintPure, Category = "Stats|Mana")
    double GetMaxMana() const { return Mana.Maximum; }

    // Stamina queries
public:
    UFUNCTION(BlueprintPure, Category = "Stats|Stamina")
    double GetCurrentStamina() const { return Stamina.Current; }

    UFUNCTION(BlueprintPure, Category = "Stats|Stamina")
    double GetMaxStamina() const { return Stamina.Maximum; }

    UFUNCTION(BlueprintPure, Category = "Stats|Stamina")
    bool HasStaminaAbove(double Required) const;

    // Primary attribute updates
public:
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Primary")
    void RecalculatePrimaryAttributes();

    void RefreshFromGrowth(UMHGrowthComponent& Growth);

    // Equipment updates
public:
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Equipment")
    void UpdateEquipmentModifiers(EMHEquipmentSlot ChangedSlot, const FMHItemInstance& Item);

    // Primary attribute calculations
private:
    void UpdatePrimaryAttributes(const FMHPrimaryAttributeValues& Investments);

    int32 CalculatePrimaryAttributeWithEquipment(EMHItemStatType Type, int32 BaseValue) const;

    // Equipment stat calculations
protected:
    double CalculateEquipmentStat(EMHItemStatType Type, double Base) const override;

    // Resource calculations
private:
    void RefreshResourceLimits(bool bFill);

    // Mana operations
public:
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Mana")
    void SetCurrentMana(double Value);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Mana")
    void SetMaxMana(double Value);

    // Stamina operations
public:
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Stamina")
    void SetCurrentStamina(double Value);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Stamina")
    void SetMaxStamina(double Value);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Stamina")
    void SpendStamina(double Amount);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Stamina")
    void RestoreStamina(double Amount);

    // Sprint and recovery
public:
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Stamina")
    void StartSprintDrain();

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Stamina")
    void StartStaminaRecovery();

    // Stamina timer callbacks
private:
    void DrainSprintTick();

    void RecoverStaminaTick();

    // Native delegate types
public:
    DECLARE_MULTICAST_DELEGATE_TwoParams(FResourceChanged, double, double);

    DECLARE_MULTICAST_DELEGATE(FSprintExhausted);

    // Blueprint delegates
public:
    UPROPERTY(BlueprintAssignable, Category = "Stats|Primary")
    FMHPrimaryAttributesChanged OnPrimaryAttributesChanged;

    // Native delegate instances
private:
    FResourceChanged ManaChanged;

    FResourceChanged StaminaChanged;

    // Sprint delegates
public:
    FSprintExhausted OnSprintExhausted;

    // Native delegate accessors
public:
    FResourceChanged& OnManaChangedNative()
    {
        return ManaChanged;
    }

    FResourceChanged& OnStaminaChangedNative()
    {
        return StaminaChanged;
    }

    // Resource notifications
private:
    void NotifyManaChanged();

    void NotifyStaminaChanged();

    // Blueprint events
protected:
    UFUNCTION(BlueprintImplementableEvent, Category = "Stats|Mana")
    void ReceiveManaChanged();

    UFUNCTION(BlueprintImplementableEvent, Category = "Stats|Stamina")
    void ReceiveStaminaChanged();
};
