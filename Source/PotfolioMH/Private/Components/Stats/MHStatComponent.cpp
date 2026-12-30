#include "Components/Stats/MHStatComponent.h"
#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"

UMHStatComponent::UMHStatComponent()
{
    SetIsReplicatedByDefault(true);
}

void UMHStatComponent::BeginPlay()
{
    RefreshCombatStats();
    Super::BeginPlay();
}

double UMHStatComponent::GetAttackPower(EMHDamageKind Kind) const
{
    if (Kind == EMHDamageKind::Magical)
    {
        return MagicalAttackPower;
    }
    return PhysicalAttackPower;
}

double UMHStatComponent::GetDefensePower(EMHDamageKind Kind) const
{
    if (Kind == EMHDamageKind::Magical)
    {
        return MagicalDefensePower;
    }
    return PhysicalDefensePower;
}

double UMHStatComponent::CalculateDamageAfterDefense(double RawDamage, EMHDamageKind Kind) const
{
    if (!FMath::IsFinite(RawDamage) || RawDamage <= 0.0)
        return 0.0;
    return RawDamage * (100.0 / (100.0 + GetDefensePower(Kind)));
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
        NotifyHealthChanged();
    }
    return CurrentHp <= 0.0;
}

double UMHStatComponent::CalculateEquipmentStat(EMHItemStatType Type, double Base) const
{
    return FMath::Max(0.0, Base);
}

void UMHStatComponent::SetBasePhysicalDefense(double Value)
{
    if (GetOwner() && GetOwner()->HasAuthority() && FMath::IsFinite(Value))
    {
        DefensePower = Value;
        RefreshCombatStats();
    }
}

void UMHStatComponent::RefreshCombatStats()
{
    if (!GetOwner() || !GetOwner()->HasAuthority())
    {
        return;
    }

    const double NewPhysicalAttack = CalculateEquipmentStat(EMHItemStatType::PhysicalAttackPower, AttackPower);
    const double NewMagicalAttack = CalculateEquipmentStat(EMHItemStatType::MagicalAttackPower, BaseMagicalAttack);
    const double NewPhysicalDefense = CalculateEquipmentStat(EMHItemStatType::PhysicalDefensePower, DefensePower);
    const double NewMagicalDefense = CalculateEquipmentStat(EMHItemStatType::MagicalDefensePower, BaseMagicalDefense);

    PhysicalAttackPower = NewPhysicalAttack;
    MagicalAttackPower = NewMagicalAttack;
    PhysicalDefensePower = NewPhysicalDefense;
    MagicalDefensePower = NewMagicalDefense;

    NotifyCombatStatsChanged();
}

void UMHStatComponent::SetHealthLimits(double NewMaxHp, bool bFill)
{
    if (!GetOwner() || !GetOwner()->HasAuthority() || !FMath::IsFinite(NewMaxHp))
    {
        return;
    }

    const double Limit = FMath::Max(0.0, NewMaxHp);
    double Health = Limit;
    if (!bFill)
    {
        Health = FMath::Clamp(CurrentHp, 0.0, Limit);
    }
    if (MaxHp != Limit || CurrentHp != Health)
    {
        MaxHp = Limit;
        CurrentHp = Health;

        NotifyHealthChanged();
    }
}

void UMHStatComponent::SetBaseCombatStats(double PhysicalAttack, double MagicalAttack, double PhysicalDefense, double MagicalDefense)
{
    if (!IsValid(GetOwner()) || !GetOwner()->HasAuthority())
    {
        return;
    }

    if (!FMath::IsFinite(PhysicalAttack) ||
        !FMath::IsFinite(MagicalAttack) ||
        !FMath::IsFinite(PhysicalDefense) ||
        !FMath::IsFinite(MagicalDefense))
    {
        return;
    }

    // Set base combat stats
    AttackPower = FMath::Max(0.0, PhysicalAttack);
    BaseMagicalAttack = FMath::Max(0.0, MagicalAttack);
    
    DefensePower = FMath::Max(0.0, PhysicalDefense);
    BaseMagicalDefense = FMath::Max(0.0, MagicalDefense);

    RefreshCombatStats();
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

void UMHStatComponent::SetBaseMagicalDefense(double Value)
{
    if (GetOwner() && GetOwner()->HasAuthority() && FMath::IsFinite(Value))
    {
        BaseMagicalDefense = Value;
        RefreshCombatStats();
    }
}

void UMHStatComponent::SetCurrentHp(double Value)
{
    if (GetOwner() && GetOwner()->HasAuthority() && FMath::IsFinite(Value))
    {
        const double Health = FMath::Clamp(Value, 0.0, MaxHp);
        if (CurrentHp != Health)
        {
            CurrentHp = Health;

            NotifyHealthChanged();
        }
    }
}

void UMHStatComponent::SetMaxHp(double Value)
{
    SetHealthLimits(Value, false);
}

void UMHStatComponent::NotifyHealthChanged()
{
    HealthChanged.Broadcast(CurrentHp, MaxHp);

    OnHealthChanged(CurrentHp, MaxHp);
}

void UMHStatComponent::NotifyCombatStatsChanged()
{
    CombatStatsChanged.Broadcast();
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

void UMHStatComponent::OnRep_HealthCurrent()
{
    NotifyHealthChanged();
}

void UMHStatComponent::OnRep_HealthMaximum()
{
    NotifyHealthChanged();
}

void UMHStatComponent::OnRep_CombatStats()
{
    NotifyCombatStatsChanged();
}
