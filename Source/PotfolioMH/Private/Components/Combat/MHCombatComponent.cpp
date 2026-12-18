#include "Components/Combat/MHCombatComponent.h"
#include "Components/Equipment/MHEquipmentComponent.h"
#include "Components/Stats/MHPlayerStatComponent.h"
#include "Data/Combat/MHWeaponBehaviorType.h"
#include "Data/Combat/MHMeleeBehaviorType.h"
#include "Animation/AnimMontage.h"
#include "GameFramework/Character.h"
#include "GameFramework/Actor.h"

#include "Net/UnrealNetwork.h"

UMHCombatComponent::UMHCombatComponent()
{
    SetIsReplicatedByDefault(true);
}

void UMHCombatComponent::SetIdleState()
{
    AActor* Owner = GetOwner();

    if (!IsValid(Owner) || !Owner->HasAuthority())
    {
        return;
    }

    CombatState = EMHCombatState::Idle;
}


ACharacter* UMHCombatComponent::GetOrCreatePlayer()
{
    if (IsValid(PlayerRef.Get()))
    {
        return PlayerRef.Get();
    }

    AActor* Owner = GetOwner();

    if (!IsValid(Owner))
    {
        return nullptr;
    }

    PlayerRef = Cast<ACharacter>(Owner);

    return PlayerRef.Get();
}


UMHEquipmentComponent* UMHCombatComponent::GetOrCreateEquipmentComponent()
{
    if (IsValid(EquipmentComponentRef.Get()))
    {
        return EquipmentComponentRef.Get();
    }

    AActor* Owner = GetOwner();
    if (!IsValid(Owner))
    {
        return nullptr;
    }

    EquipmentComponentRef =
        Owner->FindComponentByClass<UMHEquipmentComponent>();

    return EquipmentComponentRef.Get();
}

UMHPlayerStatComponent* UMHCombatComponent::GetOrCreateStatComponent()
{
    if (IsValid(StatComponentRef.Get()))
    {
        return StatComponentRef.Get();
    }

    AActor* Owner = GetOwner();
    if (!IsValid(Owner))
    {
        return nullptr;
    }

    StatComponentRef =
        Owner->FindComponentByClass<UMHPlayerStatComponent>();

    return StatComponentRef.Get();
}

void UMHCombatComponent::GetDodgeMontageAndSection(double Direction, bool& bSucceeded, UAnimMontage*& WeaponMontage, FName& SectionName)
{
    bSucceeded = false;
    WeaponMontage = nullptr;
    SectionName = NAME_None;

    UMHEquipmentComponent* Equipment = GetOrCreateEquipmentComponent();

    if (!IsValid(Equipment))
    {
        return;
    }

    bool bFoundMontage = false;

    UAnimMontage* Montage = Equipment->GetMeleeWeaponMontage(EMHMeleeBehaviorType::Dodge, bFoundMontage);

    if (!bFoundMontage || !IsValid(Montage))
    {
        return;
    }

    if (Direction >= -45.0 && Direction <= 45.0)
    {
        SectionName = TEXT("Forward");
    }
    else if (Direction > 45.0 && Direction < 135.0)
    {
        SectionName = TEXT("Right");
    }
    else if (Direction >= 135.0 || Direction <= -135.0)
    {
        SectionName = TEXT("Back");
    }
    else if (Direction > -135.0 && Direction < -45.0)
    {
        SectionName = TEXT("Left");
    }
    else
    {
        return;
    }

    WeaponMontage = Montage;
    bSucceeded = true;
}

void UMHCombatComponent::GetComboAttackMontageAndSection(int32 ComboCount, UAnimMontage*& ComboAttackMontage, FName& SectionName)
{
    ComboAttackMontage = nullptr;
    SectionName = NAME_None;

    UMHEquipmentComponent* Equipment = GetOrCreateEquipmentComponent();

    if (!IsValid(Equipment))
    {
        return;
    }

    bool bFoundMontage = false;

    UAnimMontage* Montage = Equipment->GetMeleeWeaponMontage(
        EMHMeleeBehaviorType::ComboAttack,
        bFoundMontage
    );

    if (!bFoundMontage || !IsValid(Montage))
    {
        return;
    }

    const EMHWeaponBehaviorType WeaponState =
        Equipment->GetWeaponBehaviorState();

    FString Hand = TEXT("R");

    switch (WeaponState)
    {
    case EMHWeaponBehaviorType::Unarmed:
    case EMHWeaponBehaviorType::DualMelee:
        if (ComboCount % 2 == 0)
        {
            Hand = TEXT("L");
        }
        break;

    case EMHWeaponBehaviorType::OneHandedMelee:
        if (Equipment->IsLeftWeaponEquipped())
        {
            Hand = TEXT("L");
        }
        break;

    case EMHWeaponBehaviorType::TwoHandedMelee:
        break;

    default:
        return;
    }

    ComboAttackMontage = Montage;

    SectionName = FName(*FString::Printf(
        TEXT("Combo_Level_%d_%s"),
        ComboCount,
        *Hand
    ));
}

void UMHCombatComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(UMHCombatComponent, CombatState);
}


