#include "Components/Combat/MHCombatComponent.h"
#include "Components/Equipment/MHEquipmentComponent.h"
#include "Components/Stats/Player/MHPlayerStatComponent.h"
#include "Utils/MHComponentUtils.h"
#include "Data/Combat/MHWeaponBehaviorType.h"
#include "Data/Combat/MHMeleeBehaviorType.h"
#include "Animation/AnimMontage.h"
#include "GameFramework/Character.h"
#include "GameFramework/Actor.h"
#include "Data/Combat/MHCombatActionRule.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Data/Combat/Weapon/MHMeleeWeaponData.h"


#include "Net/UnrealNetwork.h"

UMHCombatComponent::UMHCombatComponent()
{
    SetIsReplicatedByDefault(true);
}

void UMHCombatComponent::InitializeCombat(UMHEquipmentComponent* EquipmentComponent, UMHPlayerStatComponent* StatComponent)
{
    EquipmentComponentRef = EquipmentComponent;
    StatComponentRef = StatComponent;

    AActor* Owner = GetOwner();
    if (!IsValid(Owner) || !Owner->HasAuthority())
    {
        return;
    }

    RefreshComboSettings();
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

void UMHCombatComponent::EndCombatAttack()
{
    AActor* Owner = GetOwner();
    if (!IsValid(Owner) || !Owner->HasAuthority())
    {
        return;
    }

    FinishAction();

    CurrentComboCount = 0;
    PlayingComboCount = 0;

    if (ComboTimerHandle.IsValid())
    {
        if (UWorld* World = GetWorld())
        {
            World->GetTimerManager().ClearTimer(ComboTimerHandle);
        }
    }
}

void UMHCombatComponent::HandleComboTimeout()
{
    AActor* Owner = GetOwner();
    if (!IsValid(Owner) || !Owner->HasAuthority())
    {
        return;
    }

    if (PlayingComboCount != MaxComboCount)
    {
        EndCombatAttack();
        return;
    }

    ACharacter* Player = GetOrCreatePlayer();
    if (!IsValid(Player))
    {
        EndCombatAttack();
        return;
    }

    USkeletalMeshComponent* Mesh = Player->GetMesh();
    if (!IsValid(Mesh))
    {
        EndCombatAttack();
        return;
    }

    UAnimInstance* AnimInstance = Mesh->GetAnimInstance();
    if (!IsValid(AnimInstance))
    {
        EndCombatAttack();
        return;
    }

    UAnimMontage* ComboAttackMontage = nullptr;
    FName SectionName = NAME_None;

    GetComboAttackMontageAndSection(
        PlayingComboCount,
        ComboAttackMontage,
        SectionName
    );

    if (IsValid(ComboAttackMontage) &&
        AnimInstance->Montage_IsActive(ComboAttackMontage))
    {
        return;
    }

    EndCombatAttack();
}

void UMHCombatComponent::CheckCombo()
{
    AActor* Owner = GetOwner();

    if (!IsValid(Owner) || !Owner->HasAuthority())
    {
        return;
    }

    if (CombatState != EMHCombatState::Attacking)
    {
        return;
    }

    if (CurrentComboCount == PlayingComboCount)
    {
        return;
    }

    UWorld* World = GetWorld();

    if (!World ||
        !FMath::IsFinite(ComboResetTime) ||
        ComboResetTime <= 0.0)
    {
        EndCombatAttack();
        return;
    }

    UAnimMontage* ComboAttackMontage = nullptr;
    FName SectionName = NAME_None;

    GetComboAttackMontageAndSection(
        CurrentComboCount,
        ComboAttackMontage,
        SectionName
    );

    if (!IsValid(ComboAttackMontage) || !ComboAttackMontage->IsValidSectionName(SectionName))
    {
        EndCombatAttack();
        return;
    }

    // Calculate attack play rate
    const float PlayRate = GetAttackPlayRate();

    // Calculate combo reset time
    const float AdjustedComboResetTime = static_cast<float>(ComboResetTime / PlayRate);

    PlayingComboCount = CurrentComboCount;

    // Play attack montage
    S2M_PlayComboAttackMontage(ComboAttackMontage, SectionName, PlayRate);

    // Start combo timer
    World->GetTimerManager().SetTimer(
        ComboTimerHandle,
        this,
        &UMHCombatComponent::HandleComboTimeout,
        AdjustedComboResetTime,
        true
    );
}

void UMHCombatComponent::StartComboAttack()
{
    AActor* Owner = GetOwner();
    if (!IsValid(Owner) || !Owner->HasAuthority())
    {
        return;
    }

    if (!bCanComboAttack || MaxComboCount <= 0)
    {
        return;
    }

    if (CombatState == EMHCombatState::Idle)
    {
        CurrentComboCount = 1;
        PlayingComboCount = 0;

        CombatState = EMHCombatState::Attacking;

        CheckCombo();
        return;
    }

    if (CombatState != EMHCombatState::Attacking)
    {
        return;
    }

    if (CurrentComboCount != PlayingComboCount)
    {
        return;
    }

    if (CurrentComboCount >= MaxComboCount)
    {
        return;
    }

    ++CurrentComboCount;
}

void UMHCombatComponent::StartDodge(double DodgeDirection)
{
    AActor* Owner = GetOwner();
    if (!IsValid(Owner) || !Owner->HasAuthority())
    {
        return;
    }

    if (!FMath::IsFinite(DodgeDirection))
    {
        return;
    }

    if (!CanPerformAction(EMHPlayerActionType::Dodge))
    {
        return;
    }

    UMHPlayerStatComponent* StatComponent = GetOrCreateStatComponent();

    if (!IsValid(StatComponent))
    {
        return;
    }

    if (!StatComponent->HasStaminaAbove(DodgeStaminaCost))
    {
        return;
    }

    bool bSucceeded = false;
    UAnimMontage* DodgeMontage = nullptr;
    FName SectionName = NAME_None;

    GetDodgeMontageAndSection(
        DodgeDirection,
        bSucceeded,
        DodgeMontage,
        SectionName
    );

    if (!bSucceeded || !IsValid(DodgeMontage) || !DodgeMontage->IsValidSectionName(SectionName))
    {
        return;
    }

    if (CombatState == EMHCombatState::Attacking)
    {
        EndCombatAttack();
    }

    CombatState = EMHCombatState::Dodging;

    StatComponent->SpendStamina(DodgeStaminaCost);

    S2M_PlayDodgeMontage(DodgeMontage, SectionName);
}



void UMHCombatComponent::S2M_PlayComboAttackMontage_Implementation(UAnimMontage* AttackMontage, FName SectionName, float PlayRate)
{
    if (!IsValid(AttackMontage) || !AttackMontage->IsValidSectionName(SectionName))
    {
        return;
    }

    if (!FMath::IsFinite(PlayRate) || PlayRate <= 0.0f)
    {
        return;
    }

    ACharacter* Player = GetOrCreatePlayer();

    if (!IsValid(Player))
    {
        return;
    }

    USkeletalMeshComponent* Mesh = Player->GetMesh();

    if (!IsValid(Mesh))
    {
        return;
    }

    UAnimInstance* AnimInstance = Mesh->GetAnimInstance();

    if (!IsValid(AnimInstance))
    {
        return;
    }

    // Apply attack speed
    const float PlayLength = AnimInstance->Montage_Play(AttackMontage, PlayRate);

    if (PlayLength <= 0.0f)
    {
        return;
    }

    AnimInstance->Montage_JumpToSection(SectionName, AttackMontage);

    // Server only
    if (!Player->HasAuthority())
    {
        return;
    }

    FOnMontageEnded EndDelegate;

    EndDelegate.BindUObject(
        this,
        &UMHCombatComponent::HandleComboAttackMontageEnded
    );

    AnimInstance->Montage_SetEndDelegate(
        EndDelegate,
        AttackMontage
    );
}

void UMHCombatComponent::C2S_HandleStartDodge_Implementation(double DodgeDirection)
{
    StartDodge(DodgeDirection);
}

void UMHCombatComponent::S2M_PlayDodgeMontage_Implementation(UAnimMontage* DodgeMontage, FName SectionName)
{
    if (!IsValid(DodgeMontage) ||
        !DodgeMontage->IsValidSectionName(SectionName))
    {
        return;
    }

    ACharacter* Player = GetOrCreatePlayer();
    if (!IsValid(Player))
    {
        return;
    }

    USkeletalMeshComponent* Mesh = Player->GetMesh();
    if (!IsValid(Mesh))
    {
        return;
    }

    UAnimInstance* AnimInstance = Mesh->GetAnimInstance();
    if (!IsValid(AnimInstance))
    {
        return;
    }

    const float PlayLength = AnimInstance->Montage_Play(DodgeMontage);

    if (PlayLength <= 0.0f)
    {
        return;
    }

    AnimInstance->Montage_JumpToSection(SectionName, DodgeMontage);
}

void UMHCombatComponent::HandleComboAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
    AActor* Owner = GetOwner();
    if (!IsValid(Owner) || !Owner->HasAuthority())
    {
        return;
    }

    if (bInterrupted)
    {
        return;
    }

    if (CombatState != EMHCombatState::Attacking)
    {
        return;
    }

    EndCombatAttack();
}

bool UMHCombatComponent::CanPerformAction(EMHPlayerActionType ActionType) const
{
    if (!IsValid(CombatActionRuleTable.Get()))
    {
        return false;
    }

    const FName RowName = MakeCombatActionRuleRowName(CombatState, ActionType);

    if (RowName.IsNone())
    {
        return false;
    }

    const FMHCombatActionRule* Rule =
        CombatActionRuleTable->FindRow<FMHCombatActionRule>(
            RowName,
            TEXT("CanPerformAction"),
            false
        );

    if (!Rule)
    {
        return false;
    }

    return Rule->bCanPerform;
}

void UMHCombatComponent::HitReaction()
{
    AActor* Owner = GetOwner();
    if (!IsValid(Owner) || !Owner->HasAuthority())
    {
        return;
    }

    EndCombatAttack();

    CombatState = EMHCombatState::HitReact;
}

void UMHCombatComponent::BeginAttackInput()
{
    AActor* Owner = GetOwner();
    if (!IsValid(Owner) || !Owner->HasAuthority())
    {
        return;
    }

    if (!CanPerformAction(EMHPlayerActionType::Attack))
    {
        return;
    }

    StartComboAttack();
}

FName UMHCombatComponent::MakeCombatActionRuleRowName(EMHCombatState State, EMHPlayerActionType ActionType)
{
    const UEnum* StateEnum = StaticEnum<EMHCombatState>();
    const UEnum* ActionEnum = StaticEnum<EMHPlayerActionType>();

    if (!StateEnum || !ActionEnum)
    {
        return NAME_None;
    }

    const FString StateName = StateEnum->GetNameStringByValue(static_cast<int64>(State));

    const FString ActionName = ActionEnum->GetNameStringByValue(static_cast<int64>(ActionType));

    if (StateName.IsEmpty() || ActionName.IsEmpty())
    {
        return NAME_None;
    }

    return FName(*FString::Printf(
        TEXT("%s_%s"),
        *StateName,
        *ActionName
    ));
}

const UMHMeleeWeaponData* UMHCombatComponent::GetCurrentMeleeWeaponData()
{
    const UMHEquipmentComponent* Equipment = GetOrCreateEquipmentComponent();

    if (!IsValid(Equipment))
    {
        return nullptr;
    }

    const UMHWeaponData* WeaponData = Equipment->GetCurrentWeaponData();

    if (!IsValid(WeaponData))
    {
        return nullptr;
    }

    return Cast<UMHMeleeWeaponData>(WeaponData);
}

// Melee attack range
bool UMHCombatComponent::GetMeleeAttackRange(double& OutAttackRadius, double& OutAttackDistance)
{
    OutAttackRadius = 0.0;
    OutAttackDistance = 0.0;

    const UMHMeleeWeaponData* MeleeWeaponData = GetCurrentMeleeWeaponData();

    if (!IsValid(MeleeWeaponData))
    {
        return false;
    }

    if (!FMath::IsFinite(MeleeWeaponData->BaseAttackRadius) || MeleeWeaponData->BaseAttackRadius <= 0.0)
    {
        return false;
    }

    if (!FMath::IsFinite(MeleeWeaponData->BaseAttackDistance) || MeleeWeaponData->BaseAttackDistance < 0.0)
    {
        return false;
    }

    OutAttackRadius = MeleeWeaponData->BaseAttackRadius;
    OutAttackDistance = MeleeWeaponData->BaseAttackDistance;

    return true;
}


void UMHCombatComponent::RefreshComboSettings()
{
    bCanComboAttack = false;
    MaxComboCount = -1;
    ComboResetTime = 0.0;

    const UMHMeleeWeaponData* MeleeWeaponData = GetCurrentMeleeWeaponData();

    if (!IsValid(MeleeWeaponData))
    {
        return;
    }

    if (MeleeWeaponData->MaxComboCount <= 0 ||
        !FMath::IsFinite(MeleeWeaponData->ComboResetTime) ||
        MeleeWeaponData->ComboResetTime <= 0.0)
    {
        return;
    }

    bCanComboAttack = true;
    MaxComboCount = MeleeWeaponData->MaxComboCount;
    ComboResetTime = MeleeWeaponData->ComboResetTime;
}

// Attack speed queries
float UMHCombatComponent::GetAttackPlayRate()
{
    const UMHPlayerStatComponent* StatComponent = GetOrCreateStatComponent();

    if (!IsValid(StatComponent))
    {
        return 1.0f;
    }

    const double AttackSpeedMultiplier = StatComponent->GetAttackSpeedMultiplier();

    if (!FMath::IsFinite(AttackSpeedMultiplier) || AttackSpeedMultiplier <= 0.0)
    {
        return 1.0;
    }

    return static_cast<float>(AttackSpeedMultiplier);
}


void UMHCombatComponent::EndDodge()
{
    if (CombatState == EMHCombatState::Dodging)
    {
        SetIdleState();
    }
}

void UMHCombatComponent::FinishAction()
{
    SetIdleState();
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
    return MHComponentUtils::GetOrCacheComponent(GetOwner(), EquipmentComponentRef);
}

UMHPlayerStatComponent* UMHCombatComponent::GetOrCreateStatComponent()
{
    return MHComponentUtils::GetOrCacheComponent(GetOwner(), StatComponentRef);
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


