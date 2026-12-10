#include "Components/MHCombatStatComponent.h"
#include "Components/MHCharacterGrowthComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"

#include "Data/Combat/Weapon/MHWeaponData.h"
#include "Data/Item/MHEquipmentBaseRow.h"
double UMHCombatStatComponent::GetPhysicalAttackPower(const AActor* Attacker)
{
    const auto* Stats = Attacker ? Attacker->FindComponentByClass<UMHStatComponent>() : nullptr;
    return Stats ? Stats->GetAttackPower(EMHDamageKind::Physical) : DefaultPhysicalAttack;
}

void UMHCombatStatComponent::UpdateWeaponAttackPower(UActorComponent* Equipment, EMHEquipmentSlot ChangedSlot, const FMHItemInstance& Item)
{
    AActor* Owner = Equipment ? Equipment->GetOwner() : nullptr;
    if (!Owner || !Owner->HasAuthority() || ChangedSlot == EMHEquipmentSlot::None)
        return;

    auto* Stats = Owner->FindComponentByClass<UMHCombatStatComponent>();
    if (!Stats)
        return;

    Stats->EquippedModifiers.Remove(ChangedSlot);
    if (Item.ItemDefinition)
    {
        auto& Modifiers = Stats->EquippedModifiers.Add(ChangedSlot);
        FDataTableRowHandle BaseRow;
        UMHWeaponData* Weapon = nullptr;
        Item.ItemDefinition->GetMeleeEquipmentStats(BaseRow, Weapon);
        if (!BaseRow.IsNull())
        {
            if (const auto* Row = BaseRow.GetRow<FMHEquipmentBaseRow>(TEXT("Equipment stats")))
                Modifiers.Append(Row->BaseStats);
        }
        for (const FMHRolledAffix& Affix : Item.RolledAffixes)
            Modifiers.Append(Affix.Modifiers);
    }
    Stats->RefreshCombatStats();
}

double UMHCombatStatComponent::CalculateEquipmentStat(EMHItemStatType Type, double Base) const
{
    double Flat = 0.0;
    double Percent = 0.0;
    for (const auto& Slot : EquippedModifiers)
    {
        for (const FMHStatModifier& Modifier : Slot.Value)
        {
            if (Modifier.StatType != Type)
                continue;
            if (Modifier.Operation == EMHStatModifierOp::Flat)
                Flat += Modifier.Value;
            else if (Modifier.Operation == EMHStatModifierOp::AddPercent)
                Percent += Modifier.Value;
        }
    }
    return FMath::Max(0.0, (Base + Flat) * (1.0 + Percent / 100.0));
}

void UMHCombatStatComponent::InitializeVitalityLimits()
{
    const APawn* Pawn = Cast<APawn>(GetOwner());
    const APlayerState* State = Pawn ? Pawn->GetPlayerState() : nullptr;
    const auto* Growth = State ? State->FindComponentByClass<UMHCharacterGrowthComponent>() : nullptr;
    if (Growth && Pawn->HasAuthority())
    {
        UpdateLimits(Growth->InvestedAttributes.Vitality);
    }
}

void UMHCombatStatComponent::ApplyInvestedVitality(int32 InvestedVitality)
{
    if (bUseVitalityLimits && GetOwner() && GetOwner()->HasAuthority())
    {
        UpdateLimits(InvestedVitality);
    }
}

void UMHCombatStatComponent::UpdateLimits(int32 InvestedVitality)
{
    const bool bFill = !bVitalityInitialized;
    bVitalityInitialized = true;
    ReceiveVitalityLimits(StartingHealth + InvestedVitality * HealthPerVitality,
                          StartingStamina + InvestedVitality * StaminaPerVitality, bFill);
}

double UMHCombatStatComponent::ResolveCurrentResource(double Current, double Limit, bool bFill)
{
    return bFill ? Limit : FMath::Clamp(Current, 0.0, Limit);
}
