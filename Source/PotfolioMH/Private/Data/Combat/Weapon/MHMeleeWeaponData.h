#pragma once

#include "Data/Combat/Weapon/MHWeaponData.h"
#include "MHMeleeWeaponData.generated.h"

class UAnimMontage;

UCLASS(Abstract, BlueprintType, Blueprintable)
class POTFOLIOMH_API UMHMeleeWeaponData : public UMHWeaponData
{
    GENERATED_BODY()

    // Melee animation montages
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee|Montage")
    TObjectPtr<UAnimMontage> ChargeAttackMontage = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee|Montage")
    TObjectPtr<UAnimMontage> ComboAttackMontage = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee|Montage")
    TObjectPtr<UAnimMontage> DodgeMontage = nullptr;

    // Charge timing
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee|Charge")
    double ChargeLevel1Time = 0.5;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee|Charge")
    double ChargeLevel2Time = 1.0;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee|Charge")
    double ChargeLevel3Time = 3.0;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee|Charge")
    double MaxChargeTime = 1.5;

    // Combo settings
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee|Combo")
    int32 MaxComboCount = 3;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee|Combo")
    double ComboResetTime = 2.0;

    // Melee attack range
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee|Combat", meta = (ClampMin = "0.1", Units = "cm"))
    double BaseAttackRadius = 50.0;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee|Combat", meta = (ClampMin = "0.0", Units = "cm"))
    double BaseAttackDistance = 50.0;

    // Asset Manager registration
public:
    virtual FPrimaryAssetId GetPrimaryAssetId() const override;
};
