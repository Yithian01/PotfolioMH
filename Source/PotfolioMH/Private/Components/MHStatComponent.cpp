#include "Components/MHStatComponent.h"
#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"

UMHStatComponent::UMHStatComponent()
{
    SetIsReplicatedByDefault(true);
}

void UMHStatComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(UMHStatComponent, PhysicalAttackPower, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(UMHStatComponent, MagicalAttackPower, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(UMHStatComponent, PhysicalDefensePower, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(UMHStatComponent, MagicalDefensePower, COND_OwnerOnly);
    DOREPLIFETIME(UMHStatComponent, CurrentHp);
    DOREPLIFETIME(UMHStatComponent, MaxHp);
}

void UMHStatComponent::SetHealthLimits(double NewMaxHp, bool bFill)
{
    if (!GetOwner() || !GetOwner()->HasAuthority() || !FMath::IsFinite(NewMaxHp))
    {
        return;
    }

    const double Limit = FMath::Max(0.0, NewMaxHp);
    const double Health = bFill ? Limit : FMath::Clamp(CurrentHp, 0.0, Limit);
    if (MaxHp != Limit || CurrentHp != Health)
    {
        MaxHp = Limit;
        CurrentHp = Health;
        OnHealthChanged(CurrentHp, MaxHp);
    }
}

bool UMHStatComponent::ApplyDamageToHealth(double AppliedDamage)
{
    if (!GetOwner() || !GetOwner()->HasAuthority())
    {
        return false;
    }

    if (CurrentHp > 0.0 && FMath::IsFinite(AppliedDamage) && AppliedDamage > 0.0)
    {
        CurrentHp = FMath::Max(0.0, CurrentHp - AppliedDamage);
        OnHealthChanged(CurrentHp, MaxHp);
    }
    return CurrentHp <= 0.0;
}

void UMHStatComponent::OnRep_HealthCurrent()
{
    OnHealthChanged(CurrentHp, MaxHp);
}

void UMHStatComponent::OnRep_HealthMaximum()
{
    OnHealthChanged(CurrentHp, MaxHp);
}

void UMHStatComponent::SetCurrentHp(double Value)
{
    if (GetOwner() && GetOwner()->HasAuthority() && FMath::IsFinite(Value))
    {
        const double Health = FMath::Clamp(Value, 0.0, MaxHp);
        if (CurrentHp != Health)
        {
            CurrentHp = Health;
            OnHealthChanged(CurrentHp, MaxHp);
        }
    }
}

void UMHStatComponent::SetMaxHp(double Value)
{
    SetHealthLimits(Value, false);
}

void UMHStatComponent::BeginPlay()
{
    RefreshCombatStats();
    Super::BeginPlay();
}

void UMHStatComponent::SetBasePhysicalAttack(double Value)
{
    if (GetOwner() && GetOwner()->HasAuthority() && FMath::IsFinite(Value))
    {
        AttackPower = Value;
        RefreshCombatStats();
    }
}

void UMHStatComponent::SetBaseMagicalAttack(double Value)
{
    if (GetOwner() && GetOwner()->HasAuthority() && FMath::IsFinite(Value))
    {
        BaseMagicalAttack = Value;
        RefreshCombatStats();
    }
}

void UMHStatComponent::SetBasePhysicalDefense(double Value)
{
    if (GetOwner() && GetOwner()->HasAuthority() && FMath::IsFinite(Value))
    {
        DefensePower = Value;
        RefreshCombatStats();
    }
}

void UMHStatComponent::SetBaseMagicalDefense(double Value)
{
    if (GetOwner() && GetOwner()->HasAuthority() && FMath::IsFinite(Value))
    {
        BaseMagicalDefense = Value;
        RefreshCombatStats();
    }
}

void UMHStatComponent::RefreshCombatStats()
{
    if (GetOwner() && GetOwner()->HasAuthority())
    {
        PhysicalAttackPower = CalculateEquipmentStat(EMHItemStatType::PhysicalAttackPower, AttackPower);
        MagicalAttackPower = CalculateEquipmentStat(EMHItemStatType::MagicalAttackPower, BaseMagicalAttack);
        PhysicalDefensePower = CalculateEquipmentStat(EMHItemStatType::PhysicalDefensePower, DefensePower);
        MagicalDefensePower = CalculateEquipmentStat(EMHItemStatType::MagicalDefensePower, BaseMagicalDefense);
    }
}

double UMHStatComponent::CalculateEquipmentStat(EMHItemStatType Type, double Base) const
{
    return FMath::Max(0.0, Base);
}

double UMHStatComponent::GetDefensePower(EMHDamageKind Kind) const
{
    return Kind == EMHDamageKind::Magical ? MagicalDefensePower : PhysicalDefensePower;
}

double UMHStatComponent::CalculateDamageAfterDefense(double RawDamage, EMHDamageKind Kind) const
{
    if (!FMath::IsFinite(RawDamage) || RawDamage <= 0.0)
        return 0.0;
    return RawDamage * (100.0 / (100.0 + GetDefensePower(Kind)));
}

double UMHStatComponent::GetAttackPower(EMHDamageKind Kind) const
{
    return Kind == EMHDamageKind::Magical ? MagicalAttackPower : PhysicalAttackPower;
}
