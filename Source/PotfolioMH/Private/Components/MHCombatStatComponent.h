#pragma once

#include "Components/MHStatComponent.h"
#include "Data/Item/MHEquipmentSlot.h"
#include "Data/Combat/MHDamageKind.h"
#include "Data/Item/MHItemInstance.h"
#include "MHCombatStatComponent.generated.h"

// Preserves the combat and vitality API used by the existing stat Blueprints.
UCLASS(Abstract, Blueprintable)
class POTFOLIOMH_API UMHCombatStatComponent : public UMHStatComponent
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintPure, Category = "Stats|Attack")
    static double GetPhysicalAttackPower(const AActor* Attacker);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Attack", meta = (DefaultToSelf = "Equipment"))
    static void UpdateWeaponAttackPower(UActorComponent* Equipment, EMHEquipmentSlot ChangedSlot, const FMHItemInstance& Item);

    // Player stat Blueprints opt in; monsters retain their own initialization.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats|Vitality")
    bool bUseVitalityLimits = false;

    void ApplyInvestedVitality(int32 InvestedVitality);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Vitality")
    void InitializeVitalityLimits();

    UFUNCTION(BlueprintPure, Category = "Stats|Vitality")
    static double ResolveCurrentResource(double Current, double Limit, bool bFill);

protected:
    double CalculateEquipmentStat(EMHItemStatType Type, double Base) const override;

    UFUNCTION(BlueprintImplementableEvent, Category = "Stats|Vitality")
    void ReceiveVitalityLimits(double HealthLimit, double StaminaLimit, bool bFill);

    // Level-one resource totals already include the class's starting vitality.
    UPROPERTY(EditDefaultsOnly, Category = "Stats|Vitality", meta = (ClampMin = "1"))
    double StartingHealth = 100.0;

    UPROPERTY(EditDefaultsOnly, Category = "Stats|Vitality", meta = (ClampMin = "1"))
    double StartingStamina = 100.0;

    UPROPERTY(EditDefaultsOnly, Category = "Stats|Vitality", meta = (ClampMin = "0"))
    double HealthPerVitality = 4.0;

    UPROPERTY(EditDefaultsOnly, Category = "Stats|Vitality", meta = (ClampMin = "0"))
    double StaminaPerVitality = 1.0;

private:
    // Only numeric modifiers are retained. Repeated refreshes replace a slot's contribution.
    TMap<EMHEquipmentSlot, TArray<FMHStatModifier>> EquippedModifiers;

    void UpdateLimits(int32 InvestedVitality);
    bool bVitalityInitialized = false;
};
