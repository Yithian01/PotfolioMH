#include "Characters/Monster/MHMonsterCharacter.h"
#include "Components/Stats/Monster/MHMonsterStatComponent.h"
#include "Utils/MHComponentUtils.h"
#include "Data/Monster/MHMonsterDefinitionRow.h"
#include "Data/Monster/MHMonsterGradeRow.h"
#include "Components/SkeletalMeshComponent.h"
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

// Target detection
bool AMHMonsterCharacter::GetForwardArc(FVector TargetLocation) const
{
    const FVector Direction = (TargetLocation - GetActorLocation()).GetSafeNormal();
    return FVector::DotProduct(Direction, GetActorForwardVector()) >= 0.707;
}

// Attack timer callback
void AMHMonsterCharacter::EnableAttack()
{
    bIsEnableAttack = true;
}
