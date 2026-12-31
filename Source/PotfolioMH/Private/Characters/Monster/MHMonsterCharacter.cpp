#include "Characters/Monster/MHMonsterCharacter.h"
#include "Components/Stats/Monster/MHMonsterStatComponent.h"
#include "Utils/MHComponentUtils.h"
#include "Data/Monster/MHMonsterDefinitionRow.h"
#include "Data/Monster/MHMonsterGradeRow.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimInstance.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "AI/Monster/Controllers/MHMonsterController.h"
#include "TimerManager.h"
#include "Net/UnrealNetwork.h"

// Lifecycle
AMHMonsterCharacter::AMHMonsterCharacter(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    bReplicates = true;
}

// Replication
void AMHMonsterCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    // Monster identity
    DOREPLIFETIME(AMHMonsterCharacter, MonsterType);
    DOREPLIFETIME(AMHMonsterCharacter, MonsterGrade);
    DOREPLIFETIME(AMHMonsterCharacter, MonsterLevel);

    // Monster appearance
    DOREPLIFETIME(AMHMonsterCharacter, MonsterMeshScale);

    // Combat state
    DOREPLIFETIME(AMHMonsterCharacter, bIsCombat);
}

// Character component access
UMHMonsterStatComponent* AMHMonsterCharacter::GetOrCreateMonsterStatComponent()
{
    return MHComponentUtils::GetOrCacheComponent(this, MonsterStatComponentRef);
}

// Monster appearance application
void AMHMonsterCharacter::ApplyMonsterAppearance()
{
    USkeletalMeshComponent* MeshComponent = GetMesh();
    
    if (!IsValid(MeshComponent))
    {
        return;
    }

    if (!FMath::IsFinite(MonsterMeshScale) || MonsterMeshScale <= 0.0)
    {
        return;
    }

    MeshComponent->SetRelativeScale3D(FVector(MonsterMeshScale));
}

// Monster appearance replication
void AMHMonsterCharacter::OnRep_MonsterMeshScale()
{
    ApplyMonsterAppearance();
}

// Monster initialization
bool AMHMonsterCharacter::InitializeMonster(
    const FMHMonsterDefinitionRow& Definition, 
    const FMHMonsterGradeRow& Grade,
    int32 InMonsterLevel,
    int32 PlayerCount)
{
    // Validate server authority
    if (!HasAuthority())
    {
        return false;
    }

    // Validate initialization parameters
    if (InMonsterLevel <= 0 || PlayerCount <= 0)
    {
        return false;
    }

    // Prevent duplicate initialization
    if (MonsterType != EMHMonsterType::None)
    {
        return false;
    }

    // Calculate monster mesh scale
    const double CalculatedMeshScale = Definition.BaseMeshScale * Grade.MeshScaleMultiplier;

    if (!FMath::IsFinite(CalculatedMeshScale) ||
        Definition.BaseMeshScale <= 0.0 ||
        Grade.MeshScaleMultiplier <= 0.0 ||
        CalculatedMeshScale <= 0.0)
    {
        return false;
    }
    
    UMHMonsterStatComponent* MonsterStat = GetOrCreateMonsterStatComponent();
    
    if (!IsValid(MonsterStat) || MonsterStat->IsMonsterStatsInitialized())
    {
        return false;
    }

    // Initialize monster identity
    if (!InitializeMonsterIdentity(
        Definition.MonsterType,
        Grade.Grade,
        InMonsterLevel))
    {
        return false;
    }

    // Initialize monster stats
    if (!MonsterStat->InitializeMonsterStats(
        Definition,
        Grade,
        InMonsterLevel,
        PlayerCount))
    {
        // Restore uninitialized identity
        MonsterType = EMHMonsterType::None;
        MonsterGrade = EMHMonsterGrade::Normal;
        MonsterLevel = 1;

        return false;
    }

    // Apply monster appearance
    MonsterMeshScale = CalculatedMeshScale;
    ApplyMonsterAppearance();

    return true;
}

// Monster identity initialization
bool AMHMonsterCharacter::InitializeMonsterIdentity (EMHMonsterType InMonsterType, EMHMonsterGrade InMonsterGrade, int32 InMonsterLevel)
{
    // Validate server authority
    if (!HasAuthority())
    {
        return false;
    }

    // Prevent duplicate initialization
    if (MonsterType != EMHMonsterType::None)
    {
        return false;
    }

    // Validate monster identity
    if (InMonsterType == EMHMonsterType::None || InMonsterLevel <= 0)
    {
        return false;
    }

    if (!StaticEnum<EMHMonsterType>()->IsValidEnumValue(static_cast<int64>(InMonsterType)) ||
        !StaticEnum<EMHMonsterGrade>()->IsValidEnumValue(static_cast<int64>(InMonsterGrade)))
    {
        return false;
    }

    // Initialize monster identity
    MonsterType = InMonsterType;
    MonsterGrade = InMonsterGrade;
    MonsterLevel = InMonsterLevel;

    return true;
}

// Attack execution
bool AMHMonsterCharacter::TryStartAttack()
{
    // Validate server authority
    if (!HasAuthority() || GetNetMode() == NM_Client)
    {
        return false;
    }

    // Validate attack state
    if (!CanAttack() || bIsDead)
    {
        return false;
    }

    // Validate attack montage
    if (!IsValid(AttackMontage) || AttackSectionCount <= 0)
    {
        return false;
    }

    // Validate monster stats
    UMHMonsterStatComponent* MonsterStat =
        GetOrCreateMonsterStatComponent();

    if (!IsValid(MonsterStat) ||
        !MonsterStat->IsMonsterStatsInitialized() ||
        MonsterStat->GetCurrentHp() <= 0.0)
    {
        return false;
    }

    // Get attack behavior
    const float AttackCooldown =
        static_cast<float>(MonsterStat->GetAttackCooldown());

    const float PlayRate =
        static_cast<float>(MonsterStat->GetAttackSpeed());

    // Validate attack behavior
    if (!FMath::IsFinite(AttackCooldown) || AttackCooldown <= 0.0f ||
        !FMath::IsFinite(PlayRate) || PlayRate <= 0.0f)
    {
        return false;
    }

    // Select attack section
    const int32 SectionIndex =
        FMath::RandHelper(AttackSectionCount);

    const FName SectionName(
        *FString::Printf(TEXT("Attack_%d"), SectionIndex));

    if (AttackMontage->GetSectionIndex(SectionName) == INDEX_NONE)
    {
        return false;
    }

    // Update attack state
    bIsEnableAttack = false;
    ChangeCombatModeSpeed(true);

    // Play attack montage
    S2M_PlayAttack(SectionName, PlayRate);

    // Schedule next attack
    GetWorldTimerManager().SetTimer(
        AttackTimerHandle,
        this,
        &AMHMonsterCharacter::EnableAttack,
        AttackCooldown,
        false
    );

    return true;
}

// Attack multicast RPC
void AMHMonsterCharacter::S2M_PlayAttack_Implementation(FName SectionName, float PlayRate)
{
    // Validate attack montage
    if (!IsValid(AttackMontage))
    {
        return;
    }

    // Validate attack section
    if (SectionName.IsNone())
    {
        return;
    }

    // Validate attack speed
    if (!FMath::IsFinite(PlayRate) || PlayRate <= 0.0f)
    {
        return;
    }

    // Play attack montage
    PlayAnimMontage(
        AttackMontage,
        PlayRate,
        SectionName);
}

void AMHMonsterCharacter::S2M_StopAttackAnim_Implementation()
{
    if (!IsValid(AttackMontage))
    {
        return;
    }

    USkeletalMeshComponent* MeshComponent = GetMesh();

    if (!IsValid(MeshComponent))
    {
        return;
    }

    // Get animation instance
    UAnimInstance* AnimInstance = MeshComponent->GetAnimInstance();

    if (!IsValid(AnimInstance))
    {
        return;
    }

    // Stop attack montage
    AnimInstance->Montage_Stop(0.0f, AttackMontage);
}

// Combat movement
void AMHMonsterCharacter::ChangeCombatModeSpeed(bool bCombatMode)
{
    if (!HasAuthority() || GetNetMode() == NM_Client)
    {
        return;
    }

    if (bIsDead)
    {
        return;
    }

    // Validate monster stats
    UMHMonsterStatComponent* MonsterStat = GetOrCreateMonsterStatComponent();

    if (!IsValid(MonsterStat) || !MonsterStat->IsMonsterStatsInitialized())
    {
        return;
    }

    // Validate movement component
    UCharacterMovementComponent* Movement = GetCharacterMovement();

    if (!IsValid(Movement))
    {
        return;
    }

    // Select movement speed
    double MovementSpeed = MonsterStat->GetMoveSpeed();

    if (bCombatMode)
    {
        MovementSpeed = MonsterStat->GetChaseSpeed();
    }

    // Apply combat state
    bIsCombat = bCombatMode;

    // Apply movement speed
    Movement->MaxWalkSpeed = static_cast<float>(MovementSpeed);
}

// Target detection
bool AMHMonsterCharacter::GetForwardArc(FVector TargetLocation) const
{
    const FVector Direction = (TargetLocation - GetActorLocation()).GetSafeNormal();
    return FVector::DotProduct(Direction, GetActorForwardVector()) >= 0.707;
}

// Attack timer callback
void AMHMonsterCharacter::EnableAttack()
{
    if (!HasAuthority() || bIsDead)
    {
        return;
    }

    bIsEnableAttack = true;
}

// Damage processing
void AMHMonsterCharacter::TakeDamageProcess_Implementation(double AppliedDamage)
{
    if (!HasAuthority() || GetNetMode() == NM_Client)
    {
        return;
    }

    if (bIsDead || bIsInvincible)
    {
        return;
    }

    if (!FMath::IsFinite(AppliedDamage) || AppliedDamage <= 0.0)
    {
        return;
    }

    // Get monster stats
    UMHMonsterStatComponent* MonsterStat = GetOrCreateMonsterStatComponent();

    if (!IsValid(MonsterStat) || !MonsterStat->IsMonsterStatsInitialized())
    {
        return;
    }

    // Apply damage
    if (MonsterStat->ApplyDamageToHealth(AppliedDamage))
    {
        HandleDeath();
    }
}

// Death processing
void AMHMonsterCharacter::HandleDeath()
{
    if (!HasAuthority() || GetNetMode() == NM_Client || bIsDead)
    {
        return;
    }

    bIsDead = true;
    
    bIsEnableAttack = false;
    bIsCombat = false;

    GetWorldTimerManager().ClearTimer(AttackTimerHandle);
    
    S2M_StopAttackAnim();

    AMHMonsterController* MonsterController = Cast<AMHMonsterController>(GetController());

    if (IsValid(MonsterController))
    {
        MonsterController->UnPossess();
    }
}
