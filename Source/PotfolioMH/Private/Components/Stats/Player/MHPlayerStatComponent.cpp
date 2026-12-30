#include "Components/Stats/Player/MHPlayerStatComponent.h"

#include "Components/Growth/MHGrowthComponent.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/Pawn.h"
#include "WebApi/MHCharacterInGameData.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Data/Combat/Weapon/MHWeaponData.h"
#include "Data/Item/Equipment/MHEquipmentBaseRow.h"

bool FMHPlayerResource::SetCurrent(double Value)
{
    if (!FMath::IsFinite(Value))
    {
        return false;
    }

    const double Clamped = FMath::Clamp(Value, 0.0, Maximum);
    
    if (Current == Clamped)
    {
        return false;
    }

    Current = Clamped;

    return true;
}

bool FMHPlayerResource::SetMaximum(double Value)
{
    if (!FMath::IsFinite(Value) || Value < 0.0 || Maximum == Value)
    {
        return false;
    }

    Maximum = Value;

    Current = FMath::Min(Current, Maximum);

    return true;
}

// Lifecycle

void UMHPlayerStatComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(StaminaTimer);
    }

    Super::EndPlay(EndPlayReason);
}

// Character initialization

void UMHPlayerStatComponent::InitializePlayerStats()
{
    if (!GetOwner() || !GetOwner()->HasAuthority())
    {
        return;
    }

    RecalculatePrimaryAttributes();
}

void UMHPlayerStatComponent::InitializeEntryResources(const FMHCharacterInGameData& CharacterData)
{
    if (!GetOwner() || !GetOwner()->HasAuthority() || !CharacterData.CharacterId.IsValid() || bEntryResourcesApplied)
        return;

    bEntryResourcesApplied = true;

    // Restore invested attributes
    PendingInvestments = CharacterData.InvestedAttributes;

    RecalculatePrimaryAttributes();

    // Restore saved resources
    const FMHEntryResources& Resources = CharacterData.Resources;

    if (Resources.CurrentHp.bHasSavedValue)
    {
        SetCurrentHp(Resources.CurrentHp.Value);
    }
    else
    {
        SetCurrentHp(GetMaxHp());
    }

    if (Resources.CurrentMana.bHasSavedValue)
    {
        SetCurrentMana(Resources.CurrentMana.Value);
    }
    else
    {
        SetCurrentMana(GetMaxMana());
    }

    if (Resources.CurrentStamina.bHasSavedValue)
    {
        SetCurrentStamina(Resources.CurrentStamina.Value);
    }
    else
    {
        SetCurrentStamina(GetMaxStamina());
    }
}

// Replication

void UMHPlayerStatComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    // Primary attributes
    DOREPLIFETIME_CONDITION(UMHPlayerStatComponent, CurrentPrimaryAttributes, COND_OwnerOnly);

    // Resources
    DOREPLIFETIME_CONDITION(UMHPlayerStatComponent, Mana, COND_OwnerOnly);

    DOREPLIFETIME_CONDITION(UMHPlayerStatComponent, Stamina, COND_OwnerOnly);

    // Speed multipliers
    DOREPLIFETIME_CONDITION(UMHPlayerStatComponent, AttackSpeedMultiplier, COND_OwnerOnly);

    DOREPLIFETIME(UMHPlayerStatComponent, MoveSpeedMultiplier);

    DOREPLIFETIME_CONDITION(UMHPlayerStatComponent, CastSpeedMultiplier, COND_OwnerOnly);
}

// Replication callbacks

void UMHPlayerStatComponent::OnRep_CurrentPrimaryAttributes()
{
    OnPrimaryAttributesChanged.Broadcast(true);
}

void UMHPlayerStatComponent::OnRep_Mana()
{
    NotifyManaChanged();
}

void UMHPlayerStatComponent::OnRep_Stamina()
{
    NotifyStaminaChanged();
}

void UMHPlayerStatComponent::OnRep_AttackSpeedMultiplier()
{
    NotifyAttackSpeedChanged();
}

void UMHPlayerStatComponent::OnRep_MoveSpeedMultiplier()
{
    NotifyMoveSpeedChanged();
}

void UMHPlayerStatComponent::OnRep_CastSpeedMultiplier()
{
    NotifyCastSpeedChanged();
}

// Primary attribute queries

void UMHPlayerStatComponent::GetCurrentPrimaryAttribute(EMHPrimaryAttribute Attribute, int32& AttributeValue) const
{
    switch (Attribute)
    {
        case EMHPrimaryAttribute::Strength:
            AttributeValue = CurrentPrimaryAttributes.Strength; 
            break;
        case EMHPrimaryAttribute::Dexterity:
            AttributeValue = CurrentPrimaryAttributes.Dexterity;
            break;
        case EMHPrimaryAttribute::Vitality:
            AttributeValue = CurrentPrimaryAttributes.Vitality;
            break;
        case EMHPrimaryAttribute::Intelligence:
            AttributeValue = CurrentPrimaryAttributes.Intelligence;
            break;
        default: 
            AttributeValue = 0;
            break;
    }
}

// Stamina queries

bool UMHPlayerStatComponent::HasStaminaAbove(double Required) const
{
    return FMath::IsFinite(Required) && Required >= 0.0 && Stamina.Current > Required;
}

// Primary attribute updates

void UMHPlayerStatComponent::RecalculatePrimaryAttributes()
{
    const APawn* Pawn = Cast<APawn>(GetOwner());
    if (!Pawn || !Pawn->HasAuthority())
    {
        return;
    }

    const APlayerState* State = Pawn->GetPlayerState();

    UMHGrowthComponent* Growth = nullptr;

    if (State)
    {
        Growth = State->FindComponentByClass<UMHGrowthComponent>();
    }

    if (Growth)
    {
        RefreshFromGrowth(*Growth);
    }
    else
    {
        UpdatePrimaryAttributes(PendingInvestments.Get(FMHPrimaryAttributeValues{}));
    }
}

void UMHPlayerStatComponent::RefreshFromGrowth(UMHGrowthComponent& Growth)
{
    if (!GetOwner() || !GetOwner()->HasAuthority())
    {
        return;
    }

    if (PendingInvestments.IsSet())
    {
        Growth.RestoreInvestments(PendingInvestments.GetValue());
        PendingInvestments.Reset();
    }

    UpdatePrimaryAttributes(Growth.GetInvestments());
}

// Equipment updates
void UMHPlayerStatComponent::UpdateEquipmentModifiers(EMHEquipmentSlot ChangedSlot, const FMHItemInstance& Item)
{
    if (!GetOwner() ||
        !GetOwner()->HasAuthority() ||
        ChangedSlot == EMHEquipmentSlot::None)
    {
        return;
    }

    // Remove previous equipment data
    EquippedModifiers.Remove(ChangedSlot);
    WeaponBaseAttackSpeeds.Remove(ChangedSlot);

    if (IsValid(Item.ItemDefinition.Get()))
    {
        TArray<FMHStatModifier>& Modifiers = EquippedModifiers.Add(ChangedSlot);

        FDataTableRowHandle BaseRow;
        UMHWeaponData* Weapon = nullptr;

        Item.ItemDefinition->GetMeleeEquipmentStats(BaseRow, Weapon);

        const bool bIsWeaponSlot =
            ChangedSlot == EMHEquipmentSlot::RightWeapon ||
            ChangedSlot == EMHEquipmentSlot::LeftWeapon;
            
        //Collect equipment base stats
        if (!BaseRow.IsNull())
        {
            const FMHEquipmentBaseRow* Row = BaseRow.GetRow<FMHEquipmentBaseRow>(TEXT("Equipment stats"));
        
            if (Row)
            {
                for (const FMHStatModifier& Modifier : Row->BaseStats)
                {
                    if (bIsWeaponSlot &&
                        Modifier.StatType == EMHItemStatType::AttackSpeed &&
                        Modifier.Operation == EMHStatModifierOp::Flat)
                    {
                        if (FMath::IsFinite(Modifier.Value) && Modifier.Value > 0.0)
                        {
                            WeaponBaseAttackSpeeds.Add(ChangedSlot, Modifier.Value);
                        }
                        continue;
                    }

                    Modifiers.Add(Modifier);
                }
            }
        }

        // Fallback to weapon data
        if (bIsWeaponSlot && !WeaponBaseAttackSpeeds.Contains(ChangedSlot))
        {
            double BaseSpeed = 1.0;

            if (IsValid(Weapon) &&
                FMath::IsFinite(Weapon->BaseAttackSpeed) &&
                Weapon->BaseAttackSpeed > 0.0)
            {
                BaseSpeed = Weapon->BaseAttackSpeed;
            }

            WeaponBaseAttackSpeeds.Add(ChangedSlot, BaseSpeed);
        }

        // Collect rolled affixes
        for (const FMHRolledAffix& Affix : Item.RolledAffixes)
        {
            Modifiers.Append(Affix.Modifiers);
        }
    }

    bEquipmentDirty = true;

    RecalculatePrimaryAttributes();
}

// Primary attribute calculations

void UMHPlayerStatComponent::UpdatePrimaryAttributes(const FMHPrimaryAttributeValues& Investments)
{
    // Equipment is applied separately so flat and percentage bonuses share one calculation.
    FMHPrimaryAttributeValues Total = AttributeScaling.CalculatePrimaryAttributes(
        Investments, FMHPrimaryAttributeValues{});

    Total.Strength = CalculatePrimaryAttributeWithEquipment(EMHItemStatType::Strength, Total.Strength);
    Total.Dexterity = CalculatePrimaryAttributeWithEquipment(EMHItemStatType::Dexterity, Total.Dexterity);
    Total.Vitality = CalculatePrimaryAttributeWithEquipment(EMHItemStatType::Vitality, Total.Vitality);
    Total.Intelligence = CalculatePrimaryAttributeWithEquipment(EMHItemStatType::Intelligence, Total.Intelligence);

    const bool bPrimaryChanged =
        Total.Strength != CurrentPrimaryAttributes.Strength ||
        Total.Dexterity != CurrentPrimaryAttributes.Dexterity ||
        Total.Vitality != CurrentPrimaryAttributes.Vitality ||
        Total.Intelligence != CurrentPrimaryAttributes.Intelligence;

    // Equipment can change combat or resource bonuses without changing any primary attribute.
    if (!bPrimaryChanged && !bEquipmentDirty && bResourcesInitialized)
    {
        return;
    }

    CurrentPrimaryAttributes = Total;
    bEquipmentDirty = false;
    const bool bFill = !bResourcesInitialized;
    bResourcesInitialized = true;

    RefreshCombatStats();
    RefreshResourceLimits(bFill);
    RefreshSpeedStats();

    if (bPrimaryChanged)
    {
        GetOwner()->ForceNetUpdate();
        OnRep_CurrentPrimaryAttributes();
    }
}

int32 UMHPlayerStatComponent::CalculatePrimaryAttributeWithEquipment(EMHItemStatType Type, int32 BaseValue) const
{
    const double Value = CalculateEquipmentStat(Type, BaseValue);
    if (!FMath::IsFinite(Value))
    {
        return BaseValue;
    }

    return FMath::FloorToInt(FMath::Clamp(Value, 0.0, static_cast<double>(MAX_int32)));
}

// Equipment stat queries
double UMHPlayerStatComponent::GetWeaponBaseAttackSpeed() const
{
    const double* RightWeaponSpeed = WeaponBaseAttackSpeeds.Find(EMHEquipmentSlot::RightWeapon);

    if (RightWeaponSpeed)
    {
        return *RightWeaponSpeed;
    }

    const double* LeftWeaponSpeed = WeaponBaseAttackSpeeds.Find(EMHEquipmentSlot::LeftWeapon);

    if (LeftWeaponSpeed)
    {
        return *LeftWeaponSpeed;
    }

    return 1.0;
}

double UMHPlayerStatComponent::GetEquipmentBonusPercent(EMHItemStatType Type) const
{
    double TotalPercent = 0.0;

    for (const auto& Slot : EquippedModifiers)
    {
        for (const FMHStatModifier& Modifier : Slot.Value)
        {
            if (Modifier.StatType != Type)
            {
                continue;
            }

            if (Modifier.Operation != EMHStatModifierOp::AddPercent)
            {
                continue;
            }

            if (!FMath::IsFinite(Modifier.Value))
            {
                continue;
            }

            TotalPercent += Modifier.Value;
        }
    }

    return TotalPercent;
}

// Equipment stat calculations

double UMHPlayerStatComponent::CalculateEquipmentStat(EMHItemStatType Type, double Base) const
{
    switch (Type)
    {
        case EMHItemStatType::PhysicalAttackPower:
            Base = AttributeScaling.CalculatePhysicalAttack(CurrentPrimaryAttributes);
            break;
        case EMHItemStatType::MagicalAttackPower:
            Base = AttributeScaling.CalculateMagicalAttack(CurrentPrimaryAttributes);
            break;
        case EMHItemStatType::PhysicalDefensePower:
            Base = AttributeScaling.CalculatePhysicalDefense(CurrentPrimaryAttributes);
            break;
        case EMHItemStatType::MagicalDefensePower:
            Base = AttributeScaling.CalculateMagicalDefense(CurrentPrimaryAttributes);
            break;
        default:
            break;
    }

    double Flat = 0.0;
    double Percent = 0.0;
    for (const auto& Slot : EquippedModifiers)
    {
        for (const FMHStatModifier& Modifier : Slot.Value)
        {
            if (Modifier.StatType != Type)
            {
                continue;
            }

            if (Modifier.Operation == EMHStatModifierOp::Flat)
            {
                Flat += Modifier.Value;
            }
            else if (Modifier.Operation == EMHStatModifierOp::AddPercent)
            {
                Percent += Modifier.Value;
            }
        }
    }
    return FMath::Max(0.0, (Base + Flat) * (1.0 + Percent / 100.0));
}

// Resource calculations
void UMHPlayerStatComponent::RefreshResourceLimits(bool bFill)
{
    const double HealthLimit = CalculateEquipmentStat(EMHItemStatType::MaxHp, AttributeScaling.CalculateMaxHealth(CurrentPrimaryAttributes));

    const double ManaLimit = CalculateEquipmentStat(EMHItemStatType::MaxMana, AttributeScaling.CalculateMaxMana(CurrentPrimaryAttributes));

    const double StaminaLimit = CalculateEquipmentStat(EMHItemStatType::MaxStamina, AttributeScaling.CalculateMaxStamina(CurrentPrimaryAttributes));

    SetHealthLimits(FMath::Max(1.0, HealthLimit), bFill);

    const bool bManaLimitChanged = Mana.SetMaximum(ManaLimit);
    const bool bManaFilled = bFill && Mana.SetCurrent(Mana.Maximum);
    if (bManaLimitChanged || bManaFilled)
    {
        NotifyManaChanged();
    }

    const bool bStaminaLimitChanged = Stamina.SetMaximum(StaminaLimit);
    const bool bStaminaFilled = bFill && Stamina.SetCurrent(Stamina.Maximum);
    if (bStaminaLimitChanged || bStaminaFilled)
    {
        NotifyStaminaChanged();
    }
}

void UMHPlayerStatComponent::RefreshSpeedStats()
{
    if (!GetOwner() || !GetOwner()->HasAuthority())
    {
        return;
    }

    // Weapon base attack speed
    const double WeaponBaseSpeed = GetWeaponBaseAttackSpeed();

    // Equipment speed bonuses
    const double AttackBonusPercent = GetEquipmentBonusPercent(EMHItemStatType::AttackSpeed);

    const double MoveBonusPercent = GetEquipmentBonusPercent(EMHItemStatType::MoveSpeed);

    const double CastBonusPercent = GetEquipmentBonusPercent(EMHItemStatType::CastSpeed);

    // Calculate final speed multipliers
    const double NewAttackSpeed = AttributeScaling.CalculateAttackSpeedMultiplier(CurrentPrimaryAttributes, WeaponBaseSpeed, AttackBonusPercent);

    const double NewMoveSpeed = AttributeScaling.CalculateMoveSpeedMultiplier(CurrentPrimaryAttributes, MoveBonusPercent);

    const double NewCastSpeed = AttributeScaling.CalculateCastSpeedMultiplier(CurrentPrimaryAttributes, CastBonusPercent);

    // Check speed changes
    const bool bAttackSpeedChanged = !FMath::IsNearlyEqual(AttackSpeedMultiplier, NewAttackSpeed);

    const bool bMoveSpeedChanged = !FMath::IsNearlyEqual(MoveSpeedMultiplier, NewMoveSpeed);

    const bool bCastSpeedChanged = !FMath::IsNearlyEqual(CastSpeedMultiplier, NewCastSpeed);

    if (!bAttackSpeedChanged &&
        !bMoveSpeedChanged &&
        !bCastSpeedChanged)
    {
        return;
    }

    // Update speed multipliers
    if (bAttackSpeedChanged)
    {
        AttackSpeedMultiplier = NewAttackSpeed;
    }

    if (bMoveSpeedChanged)
    {
        MoveSpeedMultiplier = NewMoveSpeed;
    }

    if (bCastSpeedChanged)
    {
        CastSpeedMultiplier = NewCastSpeed;
    }

    // Notify server-side listeners
    if (bAttackSpeedChanged)
    {
        NotifyAttackSpeedChanged();
    }

    if (bMoveSpeedChanged)
    {
        NotifyMoveSpeedChanged();
    }

    if (bCastSpeedChanged)
    {
        NotifyCastSpeedChanged();
    }

    GetOwner()->ForceNetUpdate();
}

// Mana operations
void UMHPlayerStatComponent::SetCurrentMana(double Value)
{
    if (GetOwner() && GetOwner()->HasAuthority() && Mana.SetCurrent(Value))
    {
        NotifyManaChanged();
    }
}

void UMHPlayerStatComponent::SetMaxMana(double Value)
{
    if (GetOwner() && GetOwner()->HasAuthority() && Mana.SetMaximum(Value))
    {
        NotifyManaChanged();
    }
}

// Stamina operations
void UMHPlayerStatComponent::SetCurrentStamina(double Value)
{
    if (GetOwner() && GetOwner()->HasAuthority() && Stamina.SetCurrent(Value))
    {
        if (bSprintDraining && Stamina.Current <= 0.0)
        {
            StartStaminaRecovery();
            OnSprintExhausted.Broadcast();
        }

        NotifyStaminaChanged();
    }
}

void UMHPlayerStatComponent::SetMaxStamina(double Value)
{
    if (GetOwner() && GetOwner()->HasAuthority() && Stamina.SetMaximum(Value))
    {
        NotifyStaminaChanged();
    }
}

void UMHPlayerStatComponent::SpendStamina(double Amount)
{
    if (!FMath::IsFinite(Amount) || Amount <= 0.0)
    {
        return;
    }

    const double PreviousStamina = Stamina.Current;
    SetCurrentStamina(PreviousStamina - Amount);

    // Sprint drain and recovery share the same timer.
    if (!bSprintDraining && Stamina.Current < PreviousStamina)
    {
        StartStaminaRecovery();
    }
}

void UMHPlayerStatComponent::RestoreStamina(double Amount)
{
    if (Amount > 0.0 && FMath::IsFinite(Amount))
    {
        SetCurrentStamina(Stamina.Current + Amount);
    }
}

// Sprint and recovery

void UMHPlayerStatComponent::StartSprintDrain()
{
    if (!GetOwner() ||
        !GetOwner()->HasAuthority() ||
        bSprintDraining ||
        !HasStaminaAbove(0.0))
    {
        return;
    }

    bSprintDraining = true;
    SpendStamina(SprintStartCost);
    if (!bSprintDraining)
    {
        return;
    }

    GetWorld()->GetTimerManager().SetTimer(
        StaminaTimer,
        this, 
        &ThisClass::DrainSprintTick,
        SprintTickInterval, 
        true);
}

void UMHPlayerStatComponent::StartStaminaRecovery()
{
    if (!GetOwner() || !GetOwner()->HasAuthority())
    {
        return;
    }

    FTimerManager& Timers = GetWorld()->GetTimerManager();
    if (!bSprintDraining && Timers.IsTimerActive(StaminaTimer))
    {
        return;
    }

    bSprintDraining = false;
    Timers.SetTimer(StaminaTimer, this, &ThisClass::RecoverStaminaTick, RecoveryInterval, true);
}

// Stamina timer callbacks

void UMHPlayerStatComponent::DrainSprintTick()
{
    SpendStamina(SprintTickCost);
}

void UMHPlayerStatComponent::RecoverStaminaTick()
{
    RestoreStamina(RecoveryPerTick);
}

// Resource notifications

void UMHPlayerStatComponent::NotifyManaChanged()
{
    ManaChanged.Broadcast(Mana.Current, Mana.Maximum);

    ReceiveManaChanged();
}

void UMHPlayerStatComponent::NotifyStaminaChanged()
{
    StaminaChanged.Broadcast(Stamina.Current, Stamina.Maximum);

    ReceiveStaminaChanged();
}

void UMHPlayerStatComponent::NotifyAttackSpeedChanged()
{
    AttackSpeedChanged.Broadcast(AttackSpeedMultiplier);
}

void UMHPlayerStatComponent::NotifyMoveSpeedChanged()
{
    MoveSpeedChanged.Broadcast(MoveSpeedMultiplier);
}

void UMHPlayerStatComponent::NotifyCastSpeedChanged()
{
    CastSpeedChanged.Broadcast(CastSpeedMultiplier);
}
