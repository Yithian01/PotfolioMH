#include "Components/Stats/MHPlayerStatComponent.h"

#include "Components/Growth/MHGrowthComponent.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/Pawn.h"
#include "WebApi/MHCharacterInGameData.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Player/MHInGamePlayerState.h"
#include "Data/Combat/Weapon/MHWeaponData.h"
#include "Data/Item/MHEquipmentBaseRow.h"

bool FMHPlayerResource::SetCurrent(double Value)
{
    if (!FMath::IsFinite(Value))
        return false;
    const double Clamped = FMath::Clamp(Value, 0.0, Maximum);
    if (Current == Clamped)
        return false;
    Current = Clamped;
    return true;
}

bool FMHPlayerResource::SetMaximum(double Value)
{
    if (!FMath::IsFinite(Value) || Value < 0.0 || Maximum == Value)
        return false;
    Maximum = Value;
    Current = FMath::Min(Current, Maximum);
    return true;
}

void UMHPlayerStatComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (UWorld* World = GetWorld())
        World->GetTimerManager().ClearTimer(StaminaTimer);
    Super::EndPlay(EndPlayReason);
}

void UMHPlayerStatComponent::GetCurrentPrimaryAttribute(EMHPrimaryAttribute Attribute, int32& AttributeValue) const
{
    switch (Attribute)
    {
    case EMHPrimaryAttribute::Strength: AttributeValue = CurrentPrimaryAttributes.Strength; break;
    case EMHPrimaryAttribute::Dexterity: AttributeValue = CurrentPrimaryAttributes.Dexterity; break;
    case EMHPrimaryAttribute::Vitality: AttributeValue = CurrentPrimaryAttributes.Vitality; break;
    case EMHPrimaryAttribute::Intelligence: AttributeValue = CurrentPrimaryAttributes.Intelligence; break;
    default: AttributeValue = 0; break;
    }
}

bool UMHPlayerStatComponent::HasStaminaAbove(double Required) const
{
    return FMath::IsFinite(Required) && Required >= 0.0 && Stamina.Current > Required;
}

void UMHPlayerStatComponent::InitializePlayerStats()
{
    if (!GetOwner() || !GetOwner()->HasAuthority())
    {
        return;
    }

    if (bUseVitalityLimits)
    {
        InitializeVitalityLimits();
    }
    else
    {
        SetHealthLimits(StartingHealth, true);
    }

    RecalculatePrimaryAttributes();
    SetBasePhysicalDefense(10.0);
}

void UMHPlayerStatComponent::InitializeEntryResources(const FMHCharacterInGameData& CharacterData)
{
    if (!GetOwner() || !GetOwner()->HasAuthority() || !CharacterData.CharacterId.IsValid() || bEntryResourcesApplied)
        return;

    bEntryResourcesApplied = true;
    SetBasePhysicalDefense(10.0);
    PendingInvestments = CharacterData.InvestedAttributes;
    RecalculatePrimaryAttributes();
    if (bUseVitalityLimits)
        ApplyInvestedVitality(CharacterData.InvestedAttributes.Vitality);
    else
        SetHealthLimits(StartingHealth, true);

    const FMHEntryResources& Resources = CharacterData.Resources;
    if (Resources.CurrentHp.bHasSavedValue)
    {
        SetCurrentHp(Resources.CurrentHp.Value);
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

void UMHPlayerStatComponent::RecalculatePrimaryAttributes()
{
    const APawn* Pawn = Cast<APawn>(GetOwner());
    if (!Pawn || !Pawn->HasAuthority())
        return;

    const APlayerState* State = Pawn->GetPlayerState();
    UMHGrowthComponent* Growth = nullptr;
    if (State)
    {
        Growth = State->FindComponentByClass<UMHGrowthComponent>();
    }
    if (Growth)
        RefreshFromGrowth(*Growth);
    else
        UpdatePrimaryAttributes(PendingInvestments.Get(FMHPrimaryAttributeValues{}));
}

void UMHPlayerStatComponent::RefreshFromGrowth(UMHGrowthComponent& Growth)
{
    if (!GetOwner() || !GetOwner()->HasAuthority())
        return;

    if (PendingInvestments.IsSet())
    {
        Growth.RestoreInvestments(PendingInvestments.GetValue());
        PendingInvestments.Reset();
    }
    UpdatePrimaryAttributes(Growth.GetInvestments());
}

void UMHPlayerStatComponent::UpdateEquipmentModifiers(EMHEquipmentSlot ChangedSlot, const FMHItemInstance& Item)
{
    if (!GetOwner() || !GetOwner()->HasAuthority() || ChangedSlot == EMHEquipmentSlot::None)
        return;

    EquippedModifiers.Remove(ChangedSlot);
    if (Item.ItemDefinition)
    {
        auto& Modifiers = EquippedModifiers.Add(ChangedSlot);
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
    RefreshCombatStats();
}

void UMHPlayerStatComponent::InitializeVitalityLimits()
{
    const APawn* Pawn = Cast<APawn>(GetOwner());
    if (!Pawn)
        return;

    const auto* State = Pawn->GetPlayerState<AMHInGamePlayerState>();
    if (State && Pawn->HasAuthority())
    {
        ApplyInvestedVitality(State->GetGrowthInvestments().Vitality);
    }
}

void UMHPlayerStatComponent::ApplyInvestedVitality(int32 InvestedVitality)
{
    if (!bUseVitalityLimits || !GetOwner() || !GetOwner()->HasAuthority())
        return;

    const bool bFill = !bVitalityInitialized;
    bVitalityInitialized = true;
    ApplyVitalityLimits(StartingHealth + InvestedVitality * HealthPerVitality,
                          StartingStamina + InvestedVitality * StaminaPerVitality, bFill);
}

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
        SetCurrentStamina(Stamina.Current + Amount);
}

void UMHPlayerStatComponent::StartSprintDrain()
{
    if (!GetOwner() || !GetOwner()->HasAuthority() || bSprintDraining || !HasStaminaAbove(0.0))
        return;

    bSprintDraining = true;
    SpendStamina(SprintStartCost);
    if (!bSprintDraining)
    {
        return;
    }

    GetWorld()->GetTimerManager().SetTimer(StaminaTimer, this, &ThisClass::DrainSprintTick, SprintTickInterval, true);
}

void UMHPlayerStatComponent::StartStaminaRecovery()
{
    if (!GetOwner() || !GetOwner()->HasAuthority())
        return;

    FTimerManager& Timers = GetWorld()->GetTimerManager();
    if (!bSprintDraining && Timers.IsTimerActive(StaminaTimer))
        return;

    bSprintDraining = false;
    Timers.SetTimer(StaminaTimer, this, &ThisClass::RecoverStaminaTick, RecoveryInterval, true);
}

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

double UMHPlayerStatComponent::CalculateEquipmentStat(EMHItemStatType Type, double Base) const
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

void UMHPlayerStatComponent::UpdatePrimaryAttributes(const FMHPrimaryAttributeValues& Investments)
{
    auto Add = [](int32 Base, int32 Invested)
    {
        return static_cast<int32>(FMath::Clamp<int64>(static_cast<int64>(Base) + Invested, 0, MAX_int32));
    };
    FMHPrimaryAttributeValues Total;
    Total.Strength = Add(BasePrimaryAttributes.Strength, Investments.Strength);
    Total.Dexterity = Add(BasePrimaryAttributes.Dexterity, Investments.Dexterity);
    Total.Vitality = Add(BasePrimaryAttributes.Vitality, Investments.Vitality);
    Total.Intelligence = Add(BasePrimaryAttributes.Intelligence, Investments.Intelligence);
    if (Total.Strength == CurrentPrimaryAttributes.Strength && Total.Dexterity == CurrentPrimaryAttributes.Dexterity
        && Total.Vitality == CurrentPrimaryAttributes.Vitality && Total.Intelligence == CurrentPrimaryAttributes.Intelligence)
        return;

    CurrentPrimaryAttributes = Total;
    GetOwner()->ForceNetUpdate();
    OnRep_CurrentPrimaryAttributes();
}

void UMHPlayerStatComponent::ApplyVitalityLimits(double HealthLimit, double StaminaLimit, bool bFill)
{
    SetHealthLimits(HealthLimit, bFill);

    const bool bMaximumChanged = Stamina.SetMaximum(StaminaLimit);
    const bool bCurrentChanged = bFill && Stamina.SetCurrent(Stamina.Maximum);
    if (bMaximumChanged || bCurrentChanged)
    {
        NotifyStaminaChanged();
    }
}

void UMHPlayerStatComponent::DrainSprintTick()
{
    SpendStamina(SprintTickCost);
}

void UMHPlayerStatComponent::RecoverStaminaTick()
{
    RestoreStamina(RecoveryPerTick);
}

void UMHPlayerStatComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(UMHPlayerStatComponent, CurrentPrimaryAttributes, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(UMHPlayerStatComponent, Mana, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(UMHPlayerStatComponent, Stamina, COND_OwnerOnly);
}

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
