#pragma once

#include "Engine/DataAsset.h"
#include "Data/Combat/MHWeaponBehaviorType.h"
#include "MHWeaponData.generated.h"

UCLASS(Abstract, BlueprintType, Blueprintable)
class POTFOLIOMH_API UMHWeaponData : public UPrimaryDataAsset
{
    GENERATED_BODY()

    // Settings
public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Identify")
    EMHWeaponBehaviorType WeaponType = EMHWeaponBehaviorType::Unarmed;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Identify")
    FText WeaponName;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Identify")
    FText WeaponDescription;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Identify")
    bool CanCombo = false;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Identify")
    bool CanCharge = false;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Combat")
    double BaseAttackPower = 0.0;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Combat")
    double BaseAttackSpeed = 0.0;
};
