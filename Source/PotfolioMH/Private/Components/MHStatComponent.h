#pragma once

#include "Components/ActorComponent.h"
#include "Data/Item/MHEquipmentSlot.h"
#include "Data/Item/MHItemInstance.h"
#include "MHStatComponent.generated.h"

// Shared BP stat component parent. Only player stat BPs implement the resource update.
UCLASS(Abstract, Blueprintable)
class POTFOLIOMH_API UMHStatComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UMHStatComponent();
    void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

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
    // Matches the original player melee notify damage.
    static constexpr double UnarmedAttackPower = 100.0;

    UPROPERTY(Replicated)
    double PhysicalAttackPower = UnarmedAttackPower;

    void UpdateLimits(int32 InvestedVitality);
    bool bVitalityInitialized = false;
};
