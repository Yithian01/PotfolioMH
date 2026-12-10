#include "Components/MHPlayerStatComponent.h"

#include "Engine/GameInstance.h"
#include "GameFramework/Pawn.h"
#include "GameSubSystem/MHCharacterEntrySubsystem.h"
#include "Net/UnrealNetwork.h"

void UMHPlayerStatComponent::InitializePlayerStats()
{
    if (!GetOwner() || !GetOwner()->HasAuthority())
        return;

    const APawn* Pawn = Cast<APawn>(GetOwner());
    const UGameInstance* Instance = Pawn ? Pawn->GetGameInstance() : nullptr;
    const auto* Entry = Instance && Pawn->GetNetMode() == NM_Standalone && Pawn->IsPlayerControlled()
        ? Instance->GetSubsystem<UMHCharacterEntrySubsystem>() : nullptr;
    if (Entry && Entry->HasPendingInGameData() && Entry->PendingInGameData.CharacterId == Entry->SelectedCharacterId)
        InitializeEntryResources(Entry->PendingInGameData);
    else if (bUseVitalityLimits)
        InitializeVitalityLimits();
    else
        SetHealthLimits(StartingHealth, true);

    SetBasePhysicalDefense(10.0);
}

void UMHPlayerStatComponent::InitializeEntryResources(const FMHCharacterInGameData& CharacterData)
{
    if (!GetOwner() || !GetOwner()->HasAuthority() || !CharacterData.CharacterId.IsValid() || bEntryResourcesApplied)
        return;

    bEntryResourcesApplied = true;
    if (bUseVitalityLimits)
        ApplyInvestedVitality(CharacterData.InvestedAttributes.Vitality);
    else
        SetHealthLimits(StartingHealth, true);

    const FMHEntryResources& Resources = CharacterData.Resources;
    SetCurrentMana(Resources.CurrentMana.bHasSavedValue ? Resources.CurrentMana.Value : GetMaxMana());
    SetCurrentStamina(Resources.CurrentStamina.bHasSavedValue ? Resources.CurrentStamina.Value : GetMaxStamina());
}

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

void UMHPlayerStatComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(UMHPlayerStatComponent, Mana, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(UMHPlayerStatComponent, Stamina, COND_OwnerOnly);
}

void UMHPlayerStatComponent::SetCurrentMana(double Value)
{
    if (GetOwner() && GetOwner()->HasAuthority() && Mana.SetCurrent(Value))
        OnRep_Mana();
}

void UMHPlayerStatComponent::SetMaxMana(double Value)
{
    if (GetOwner() && GetOwner()->HasAuthority() && Mana.SetMaximum(Value))
        OnRep_Mana();
}

void UMHPlayerStatComponent::OnRep_Mana()
{
    ReceiveManaChanged();
}

void UMHPlayerStatComponent::SetCurrentStamina(double Value)
{
    if (GetOwner() && GetOwner()->HasAuthority() && Stamina.SetCurrent(Value))
        OnRep_Stamina();
}

void UMHPlayerStatComponent::SetMaxStamina(double Value)
{
    if (GetOwner() && GetOwner()->HasAuthority() && Stamina.SetMaximum(Value))
        OnRep_Stamina();
}

void UMHPlayerStatComponent::OnRep_Stamina()
{
    ReceiveStaminaChanged();
}
