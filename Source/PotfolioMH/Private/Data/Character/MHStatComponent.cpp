#include "Data/Character/MHStatComponent.h"
#include "Data/Character/MHCharacterGrowthComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"

#include "Data/Combat/Weapon/MHWeaponData.h"
#include "Data/Item/MHEquipmentBaseRow.h"
#include "Net/UnrealNetwork.h"

UMHStatComponent::UMHStatComponent()
{
    SetIsReplicatedByDefault(true);
}

void UMHStatComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(UMHStatComponent, PhysicalAttackPower, COND_OwnerOnly);
}

double UMHStatComponent::GetPhysicalAttackPower(const AActor* Attacker)
{
    const auto* Stats = Attacker ? Attacker->FindComponentByClass<UMHStatComponent>() : nullptr;
    return Stats ? Stats->PhysicalAttackPower : UnarmedAttackPower;
}

void UMHStatComponent::UpdateWeaponAttackPower(UActorComponent* Equipment, EMHEquipmentSlot ChangedSlot, const FMHItemInstance& Item)
{
    AActor* Owner = Equipment ? Equipment->GetOwner() : nullptr;
    if (ChangedSlot != EMHEquipmentSlot::RightWeapon || !Owner || !Owner->HasAuthority())
    {
        return;
    }
    auto* Stats = Owner->FindComponentByClass<UMHStatComponent>();
    if (!Stats)
    {
        return;
    }

    FDataTableRowHandle BaseRow;
    UMHWeaponData* Weapon = nullptr;
    if (Item.ItemDefinition)
    {
        Item.ItemDefinition->GetMeleeEquipmentStats(BaseRow, Weapon);
    }

    double Flat = 0.0;
    double Percent = 0.0;
    if (Weapon && Weapon->WeaponType == EMHWeaponBehaviorType::TwoHandedMelee)
    {
        auto Accumulate = [&](const TArray<FMHStatModifier>& Modifiers)
        {
            for (const FMHStatModifier& Modifier : Modifiers)
            {
                if (Modifier.StatType == EMHItemStatType::AttackPower)
                {
                    switch (Modifier.Operation)
                    {
                    case EMHStatModifierOp::Flat: Flat += Modifier.Value; break;
                    case EMHStatModifierOp::AddPercent: Percent += Modifier.Value; break;
                    }
                }
            }
        };
        if (const auto* Row = BaseRow.GetRow<FMHEquipmentBaseRow>(TEXT("UpdateWeaponAttackPower")))
        {
            Accumulate(Row->BaseStats);
        }
        for (const FMHRolledAffix& Affix : Item.RolledAffixes)
        {
            Accumulate(Affix.Modifiers);
        }
    }
    Stats->PhysicalAttackPower = FMath::Max(0.0, (UnarmedAttackPower + Flat) * (1.0 + Percent / 100.0));
}

void UMHStatComponent::InitializeVitalityLimits()
{
    const APawn* Pawn = Cast<APawn>(GetOwner());
    const APlayerState* State = Pawn ? Pawn->GetPlayerState() : nullptr;
    const auto* Growth = State ? State->FindComponentByClass<UMHCharacterGrowthComponent>() : nullptr;
    if (Growth && Pawn->HasAuthority())
    {
        UpdateLimits(Growth->InvestedAttributes.Vitality);
    }
}

void UMHStatComponent::ApplyInvestedVitality(int32 InvestedVitality)
{
    if (bUseVitalityLimits && GetOwner() && GetOwner()->HasAuthority())
    {
        UpdateLimits(InvestedVitality);
    }
}

void UMHStatComponent::UpdateLimits(int32 InvestedVitality)
{
    const bool bFill = !bVitalityInitialized;
    bVitalityInitialized = true;
    ReceiveVitalityLimits(StartingHealth + InvestedVitality * HealthPerVitality,
                          StartingStamina + InvestedVitality * StaminaPerVitality, bFill);
}

double UMHStatComponent::ResolveCurrentResource(double Current, double Limit, bool bFill)
{
    return bFill ? Limit : FMath::Clamp(Current, 0.0, Limit);
}
