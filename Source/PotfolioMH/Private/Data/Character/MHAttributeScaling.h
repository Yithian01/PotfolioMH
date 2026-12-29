#pragma once

#include "CoreMinimal.h"
#include "Data/Character/MHPrimaryAttribute.h"
#include "MHAttributeScaling.generated.h"

// Player coefficients use total attributes, including starting values and equipment.
USTRUCT(BlueprintType)
struct POTFOLIOMH_API FMHAttributeScaling
{
    GENERATED_BODY()

    // Default primary attributes
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scaling|Primary")
    FMHPrimaryAttributeValues BaseAttributes;

    // Physical combat
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scaling|Physical", meta = (ClampMin = "0.0"))
    double PhysicalAttackPerStrength = 1.0;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scaling|Physical", meta = (ClampMin = "0.0"))
    double PhysicalDefensePerDexterity = 0.5;

    // Magical combat
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scaling|Magical", meta = (ClampMin = "0.0"))
    double MagicalAttackPerIntelligence = 1.0;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scaling|Magical", meta = (ClampMin = "0.0"))
    double MagicalDefensePerIntelligence = 0.5;

    // Base resources
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scaling|Resources", meta = (ClampMin = "1.0"))
    double BaseHealth = 60.0;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scaling|Resources", meta = (ClampMin = "0.0"))
    double BaseMana = 70.0;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scaling|Resources", meta = (ClampMin = "0.0"))
    double BaseStamina = 90.0;

    // Resource scaling
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scaling|Resources", meta = (ClampMin = "0.0"))
    double HealthPerVitality = 4.0;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scaling|Resources", meta = (ClampMin = "0.0"))
    double ManaPerIntelligence = 3.0;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scaling|Resources", meta = (ClampMin = "0.0"))
    double StaminaPerVitality = 1.0;

    // Attack speed scaling
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scaling|Speed|Attack", meta = (ClampMin = "0.0"))
    double AttackSpeedPercentPerDexterity = 0.2;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scaling|Speed|Attack", meta = (ClampMin = "0.01"))
    double MinAttackSpeedMultiplier = 0.5;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scaling|Speed|Attack", meta = (ClampMin = "0.01"))
    double MaxAttackSpeedMultiplier = 2.0;

    // Movement speed scaling
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scaling|Speed|Movement", meta = (ClampMin = "0.0"))
    double MoveSpeedPercentPerDexterity = 0.05;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scaling|Speed|Movement", meta = (ClampMin = "0.01"))
    double MinMoveSpeedMultiplier = 0.5;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scaling|Speed|Movement", meta = (ClampMin = "0.01"))
    double MaxMoveSpeedMultiplier = 1.8;

    // Cast speed scaling
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scaling|Speed|Casting", meta = (ClampMin = "0.0"))
    double CastSpeedPercentPerIntelligence = 0.2;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scaling|Speed|Casting", meta = (ClampMin = "0.01"))
    double MinCastSpeedMultiplier = 0.5;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scaling|Speed|Casting", meta = (ClampMin = "0.01"))
    double MaxCastSpeedMultiplier = 2.0;

    // Initialization
public:
    FMHAttributeScaling()
    {
        BaseAttributes.Strength = 10;
        BaseAttributes.Dexterity = 10;
        BaseAttributes.Vitality = 10;
        BaseAttributes.Intelligence = 10;
    }

    // Primary attribute calculation
public:
    FMHPrimaryAttributeValues CalculatePrimaryAttributes(
        const FMHPrimaryAttributeValues& Investments,
        const FMHPrimaryAttributeValues& EquipmentBonus) const
    {
        FMHPrimaryAttributeValues Result;

        Result.Strength = CalculateAttribute(
            BaseAttributes.Strength,
            Investments.Strength,
            EquipmentBonus.Strength);

        Result.Dexterity = CalculateAttribute(
            BaseAttributes.Dexterity,
            Investments.Dexterity,
            EquipmentBonus.Dexterity);

        Result.Vitality = CalculateAttribute(
            BaseAttributes.Vitality,
            Investments.Vitality,
            EquipmentBonus.Vitality);

        Result.Intelligence = CalculateAttribute(
            BaseAttributes.Intelligence,
            Investments.Intelligence,
            EquipmentBonus.Intelligence);

        return Result;
    }

    // Physical combat calculation
public:
    double CalculatePhysicalAttack(const FMHPrimaryAttributeValues& Attributes) const
    {
        return Attributes.Strength * PhysicalAttackPerStrength;
    }

    double CalculatePhysicalDefense(const FMHPrimaryAttributeValues& Attributes) const
    {
        return Attributes.Dexterity * PhysicalDefensePerDexterity;
    }

    // Magical combat calculation
public:
    double CalculateMagicalAttack(const FMHPrimaryAttributeValues& Attributes) const
    {
        return Attributes.Intelligence * MagicalAttackPerIntelligence;
    }

    double CalculateMagicalDefense(const FMHPrimaryAttributeValues& Attributes) const
    {
        return Attributes.Intelligence * MagicalDefensePerIntelligence;
    }

    // Resource calculation
public:
    double CalculateMaxHealth(const FMHPrimaryAttributeValues& Attributes) const
    {
        return BaseHealth + Attributes.Vitality * HealthPerVitality;
    }

    double CalculateMaxMana(const FMHPrimaryAttributeValues& Attributes) const
    {
        return BaseMana + Attributes.Intelligence * ManaPerIntelligence;
    }

    double CalculateMaxStamina(const FMHPrimaryAttributeValues& Attributes) const
    {
        return BaseStamina + Attributes.Vitality * StaminaPerVitality;
    }

    // Attack speed calculation
public:
    double CalculateAttackSpeedMultiplier(
        const FMHPrimaryAttributeValues& Attributes,
        double WeaponBaseSpeed,
        double EquipmentBonusPercent) const
    {
        const double AdditionalDexterity = FMath::Max(
            0.0,
            static_cast<double>(Attributes.Dexterity)
            - BaseAttributes.Dexterity);

        const double AttributeBonusPercent = AdditionalDexterity * AttackSpeedPercentPerDexterity;

        return CalculateSpeedMultiplier(
            WeaponBaseSpeed,
            AttributeBonusPercent,
            EquipmentBonusPercent,
            MinAttackSpeedMultiplier,
            MaxAttackSpeedMultiplier);
    }

    // Internal calculation
private:
    static int32 CalculateAttribute(
        int32 Base,
        int32 Invested,
        int32 EquipmentBonus)
    {
        const int64 Total = static_cast<int64>(Base) + Invested + EquipmentBonus;

        return static_cast<int32>(FMath::Clamp<int64>(Total, 0, MAX_int32));
    }

    // Internal speed calculation
private:
    static double CalculateSpeedMultiplier(
        double BaseMultiplier,
        double AttributeBonusPercent,
        double EquipmentBonusPercent,
        double MinMultiplier,
        double MaxMultiplier)
    {
        if (!FMath::IsFinite(BaseMultiplier) ||
            !FMath::IsFinite(AttributeBonusPercent) ||
            !FMath::IsFinite(EquipmentBonusPercent) ||
            !FMath::IsFinite(MinMultiplier) ||
            !FMath::IsFinite(MaxMultiplier) ||
            BaseMultiplier <= 0.0 ||
            MinMultiplier <= 0.0 ||
            MaxMultiplier < MinMultiplier)
        {
            return 1.0;
        }

        const double TotalBonusPercent =
            AttributeBonusPercent + EquipmentBonusPercent;

        const double Result =
            BaseMultiplier * (1.0 + TotalBonusPercent / 100.0);

        return FMath::Clamp(
            Result,
            MinMultiplier,
            MaxMultiplier);
    }

    // Movement speed calculation
public:
    double CalculateMoveSpeedMultiplier(
        const FMHPrimaryAttributeValues& Attributes,
        double EquipmentBonusPercent) const
    {
        const double AdditionalDexterity = FMath::Max(
            0.0,
            static_cast<double>(Attributes.Dexterity)
            - BaseAttributes.Dexterity);

        const double AttributeBonusPercent =
            AdditionalDexterity * MoveSpeedPercentPerDexterity;

        return CalculateSpeedMultiplier(
            1.0,
            AttributeBonusPercent,
            EquipmentBonusPercent,
            MinMoveSpeedMultiplier,
            MaxMoveSpeedMultiplier);
    }

    // Cast speed calculation
public:
    double CalculateCastSpeedMultiplier(
        const FMHPrimaryAttributeValues& Attributes,
        double EquipmentBonusPercent) const
    {
        const double AdditionalIntelligence = FMath::Max(
            0.0,
            static_cast<double>(Attributes.Intelligence)
            - BaseAttributes.Intelligence);

        const double AttributeBonusPercent = AdditionalIntelligence * CastSpeedPercentPerIntelligence;

        return CalculateSpeedMultiplier(
            1.0,
            AttributeBonusPercent,
            EquipmentBonusPercent,
            MinCastSpeedMultiplier,
            MaxCastSpeedMultiplier);
    }



};
