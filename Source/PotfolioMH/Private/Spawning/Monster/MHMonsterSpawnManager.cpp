#include "Spawning/Monster/MHMonsterSpawnManager.h"
#include "Data/Monster/MHMonsterDefinitionRow.h"
#include "Data/Monster/MHMonsterGradeRow.h"
#include "Engine/DataTable.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "NavigationSystem.h"
#include "Components/CapsuleComponent.h"
#include "Characters/Monster/MHMonsterCharacter.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "CollisionQueryParams.h"


// Lifecycle
AMHMonsterSpawnManager::AMHMonsterSpawnManager()
{
    PrimaryActorTick.bCanEverTick = false;
    bReplicates = false;

    GradeWeights = {
        { EMHMonsterGrade::Normal, 90 },
        { EMHMonsterGrade::Champion, 8 },
        { EMHMonsterGrade::Unique, 2 },
        { EMHMonsterGrade::Boss, 0 }
    };
}

void AMHMonsterSpawnManager::BeginPlay()
{
    Super::BeginPlay();

    if (GetNetMode() == NM_Client)
    {
        return;
    }

    if (!ValidateSpawnSettings())
    {
        UE_LOG(LogTemp, Warning, TEXT("%s has invalid monster spawn settings."), *GetPathName());
    }
}

void AMHMonsterSpawnManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    // Unbind monster removal events
    for (const FMonsterWeakPtr& MonsterRef : SpawnedMonsters)
    {
        AMHMonsterCharacter* Monster = MonsterRef.Get();

        if (!IsValid(Monster))
        {
            continue;
        }

        Monster->OnEndPlay.RemoveDynamic(this, &AMHMonsterSpawnManager::HandleSpawnedMonsterEndPlay);
    }

   // Clear runtime references
    SpawnedMonsters.Reset();
    
    Super::EndPlay(EndPlayReason);
}

// Spawn initialization
bool AMHMonsterSpawnManager::InitializeSpawning()
{
    // Validate server authority
    if (GetNetMode() == NM_Client)
    {
        return false;
    }

    // Prevent duplicate initialization
    if (bSpawnInitialized)
    {
        return false;
    }

    // Validate spawn settings
    if (!ValidateSpawnSettings())
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("%s has invalid monster spawn settings"),
            *GetPathName());
        
        return false;
    }

    // Resolve active player count
    const int32 PlayerCount = GetActivePlayerCount();

    if (PlayerCount <= 0)
    {
        return false;
    }

    // Prevent reentrant spawning
    bSpawnInitialized = true;

    int32 TotalSpawnedCount = 0;

    // Spawn all monster groups
    for (const FMHMonsterSpawnGroup& Group : SpawnGroups)
    {
        const int32 SpawnedCount = SpawnMonsterGroup(Group, PlayerCount);

        TotalSpawnedCount += SpawnedCount;
    }

    // Allow retry if No monsters were spawned
    if (TotalSpawnedCount <= 0)
    {
        bSpawnInitialized = false;

        return false;
    }

    // Report spawn result
    UE_LOG(
        LogTemp,
        Log,
        TEXT("Monster spawning completed. Players: %d, Monsters: %d"),
        PlayerCount, TotalSpawnedCount);

    return true;

}

// Spawn configuration validation
bool AMHMonsterSpawnManager::ValidateSpawnSettings() const
{
    if (!IsValid(MonsterDefinitions.Get()) ||
        MonsterDefinitions->GetRowStruct() != FMHMonsterDefinitionRow::StaticStruct() ||
        !IsValid(MonsterGrades.Get()) ||
        MonsterGrades->GetRowStruct() != FMHMonsterGradeRow::StaticStruct())
    {
        return false;
    }

    if (SpawnGroups.IsEmpty() || MaxSpawnAttempts < 1)
    {
        return false;
    }

    int64 TotalWeight = 0;
    for (const FMHMonsterGradeWeight& Entry : GradeWeights)
    {
        if (Entry.Weight < 0)
        {
            return false;
        }

        TotalWeight += Entry.Weight;
    }

    if (TotalWeight <= 0 || TotalWeight > MAX_int32)
    {
        return false;
    }

    for (const FMHMonsterSpawnGroup& Group : SpawnGroups)
    {
        if (!IsValid(Group.SpawnPoint.Get()) ||
            Group.MonsterTypes.IsEmpty() || Group.MonsterTypes.Contains(EMHMonsterType::None) ||
            Group.MinSpawnCount < 1 || Group.MaxSpawnCount < Group.MinSpawnCount ||
            Group.MinMonsterLevel < 1 || Group.MaxMonsterLevel < Group.MinMonsterLevel ||
            !FMath::IsFinite(Group.SpawnRadius) || Group.SpawnRadius < 0.0f ||
            !FMath::IsFinite(Group.MinSpawnDistance) || Group.MinSpawnDistance < 0.0f)
        {
            return false;
        }
    }

    return true;
}

// Active player count
int32 AMHMonsterSpawnManager::GetActivePlayerCount() const
{
    const UWorld* World = GetWorld();

    if (!IsValid(World) || World->GetNetMode() == NM_Client)
    {
        return 0;
    }

    const AGameStateBase* GameState = World->GetGameState();

    if (!IsValid(GameState))
    {
        return 0;
    }

    int32 PlayerCount = 0;

    for (const APlayerState* PlayerState : GameState->PlayerArray)
    {
        if (!IsValid(PlayerState))
        {
            continue;
        }

        if (PlayerState->IsABot() ||
            PlayerState->IsInactive() ||
            PlayerState->IsOnlyASpectator())
        {
            continue;
        }

        ++PlayerCount;
    }

    return PlayerCount;
}

// Monster selection
EMHMonsterType AMHMonsterSpawnManager::SelectMonsterType(const FMHMonsterSpawnGroup& Group) const
{
    if (Group.MonsterTypes.IsEmpty())
    {
        return EMHMonsterType::None;
    }

    const int32 RandomIndex = FMath::RandRange(0, Group.MonsterTypes.Num() - 1);

    return Group.MonsterTypes[RandomIndex];
}

EMHMonsterGrade AMHMonsterSpawnManager::SelectMonsterGrade() const
{
    int64 TotalWeight = 0;

    for (const FMHMonsterGradeWeight& Entry : GradeWeights)
    {
        if (Entry.Weight <= 0)
        {
            continue;
        }
        
        TotalWeight += Entry.Weight;
    }

    if (TotalWeight <= 0 || TotalWeight > MAX_int32)
    {
        return EMHMonsterGrade::Normal;
    }

    const int32 RandomWeight = FMath::RandRange(1, static_cast<int32>(TotalWeight));

    int32 CurrentWeight = 0;

    for (const FMHMonsterGradeWeight& Entry : GradeWeights)
    {
        if (Entry.Weight <= 0)
        {
            continue;
        }

        CurrentWeight += Entry.Weight;

        if (RandomWeight <= CurrentWeight)
        {
            return Entry.Grade;
        }
    }

    return EMHMonsterGrade::Normal;
}

int32 AMHMonsterSpawnManager::SelectMonsterLevel(const FMHMonsterSpawnGroup& Group) const
{
    if (Group.MinMonsterLevel <= 0 ||
        Group.MaxMonsterLevel < Group.MinMonsterLevel)
    {
        return 0;
    }

    return FMath::RandRange(Group.MinMonsterLevel, Group.MaxMonsterLevel);
}

// Monster data table queries
const FMHMonsterDefinitionRow* AMHMonsterSpawnManager::FindMonsterDefinition(EMHMonsterType MonsterType) const
{
    if (!IsValid(MonsterDefinitions.Get()))
    {
        return nullptr;
    }

    if (MonsterType == EMHMonsterType::None)
    {
        return nullptr;
    }

    const FString TypeName = StaticEnum<EMHMonsterType>()->GetNameStringByValue(static_cast<int64>(MonsterType));

    if (TypeName.IsEmpty())
    {
        return nullptr;
    }

    const FName RowName(*TypeName);

    const FMHMonsterDefinitionRow* Row = 
        MonsterDefinitions->FindRow<FMHMonsterDefinitionRow>(
            RowName,
            TEXT("FindMonsterDefinition"));
    
    if (!Row || Row->MonsterType != MonsterType)
    {
        return nullptr;
    }

    return Row;
}

const FMHMonsterGradeRow* AMHMonsterSpawnManager::FindMonsterGrade(EMHMonsterGrade MonsterGrade) const
{
    if (!IsValid(MonsterGrades.Get()))
    {
        return nullptr;
    }

    const FString GradeName = StaticEnum<EMHMonsterGrade>()->GetNameStringByValue(static_cast<int64>(MonsterGrade));

    if (GradeName.IsEmpty())
    {
        return nullptr;
    }

    const FName RowName(*GradeName);

    const FMHMonsterGradeRow* Row =
        MonsterGrades->FindRow<FMHMonsterGradeRow>(
            RowName,
            TEXT("FindMonsterGrade"));

    if (!Row || Row->Grade != MonsterGrade)
    {
        return nullptr;
    }

    return Row;
}

bool AMHMonsterSpawnManager::FindSpawnLocation(const FMHMonsterSpawnGroup& Group, const UCapsuleComponent* Capsule, FVector& OutLocation) const
{
    UWorld* World = GetWorld();

    if (!IsValid(World) ||
        !IsValid(Group.SpawnPoint.Get()) ||
        !IsValid(Capsule))
    {
        return false;
    }

    if (MaxSpawnAttempts <= 0 ||
        Group.SpawnRadius < 0.0f || !FMath::IsFinite(Group.SpawnRadius) ||
        Group.MinSpawnDistance < 0.0f || !FMath::IsFinite(Group.MinSpawnDistance))
    {
        return false;
    }

    UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);

    if (!IsValid(NavSystem))
    {
        return false;
    }

    const FVector Origin = Group.SpawnPoint->GetActorLocation();

    FNavLocation ProjectedOrigin;

    const FVector QueryExtent(100.0, 100.0, 500.0);

    if (!NavSystem->ProjectPointToNavigation(
        Origin,
        ProjectedOrigin,
        QueryExtent))
    {
        return false;
    }

    // Prepare collision shape
    const float CapsuleRadius = Capsule->GetScaledCapsuleRadius();

    const float CapsuleHalfHeight = Capsule->GetScaledCapsuleHalfHeight();

    const FCollisionShape CollisionShape = FCollisionShape::MakeCapsule(CapsuleRadius, CapsuleHalfHeight);

    // Prepare collision settings
    const ECollisionChannel CollisionChannel = Capsule->GetCollisionObjectType();

    const FCollisionResponseParams ResponseParams(Capsule->GetCollisionResponseToChannels());

    const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MonsterSpawnOverlap), false);

    // Find valid spawn location
    for (int32 Attempt = 0; Attempt < MaxSpawnAttempts; ++Attempt)
    {
        FNavLocation Candidate = ProjectedOrigin;

        if (Group.SpawnRadius > 0.0f)
        {
            if (!NavSystem->GetRandomReachablePointInRadius(
                ProjectedOrigin.Location,
                Group.SpawnRadius,
                Candidate))
            {
                continue;
            }

            if (FVector::DistSquared2D(Origin, Candidate.Location) > FMath::Square(Group.SpawnRadius))
            {
                continue;
            }
        }

        // Adjust capsule center height
        FVector SpawnLocation = Candidate.Location;
        SpawnLocation.Z += CapsuleHalfHeight + 2.0f;

        // Validate distance from other monsters
        if (!IsSpawnDistanceValid(SpawnLocation, Group.MinSpawnDistance))
        {
            continue;
        }

        // Validate blocking collision
        if (World->OverlapBlockingTestByChannel(
            SpawnLocation,
            FQuat::Identity,
            CollisionChannel,
            CollisionShape,
            QueryParams,
            ResponseParams))
        {
            continue;
        }

        OutLocation = SpawnLocation;
        return true;
    }

    return false;

}

bool AMHMonsterSpawnManager::IsSpawnDistanceValid(const FVector& Location, float MinDistance) const
{
    if (MinDistance <= 0.0f)
    {
        return true;
    }

    const double MinDistanceSquared = FMath::Square(static_cast<double>(MinDistance));

    for (const FMonsterWeakPtr& MonsterRef : SpawnedMonsters)
    {
        const AMHMonsterCharacter* Monster = MonsterRef.Get();

        if (!IsValid(Monster))
        {
            continue;
        }

        const double DistanceSquared = FVector::DistSquared2D(Location, Monster->GetActorLocation());

        if (DistanceSquared < MinDistanceSquared)
        {
            return false;
        }
    }

    return true;
}

// Monster spawning
AMHMonsterCharacter* AMHMonsterSpawnManager::SpawnMonster(const FMHMonsterSpawnGroup& Group, int32 PlayerCount)
{
    // Validate world and server authority
    UWorld* World = GetWorld();

    if (!IsValid(World) ||
        World->GetNetMode() == NM_Client ||
        PlayerCount <= 0)
    {
        return nullptr;
    }

    // Select monster identity
    const EMHMonsterType MonsterType = SelectMonsterType(Group);

    const EMHMonsterGrade MonsterGrade = SelectMonsterGrade();

    const int32 MonsterLevel = SelectMonsterLevel(Group);

    if (MonsterType == EMHMonsterType::None || MonsterLevel <= 0)
    {
        return nullptr;
    }

    // Resolve monster data
    const FMHMonsterDefinitionRow* Definition = FindMonsterDefinition(MonsterType);

    const FMHMonsterGradeRow* Grade = FindMonsterGrade(MonsterGrade);

    if (!Definition || !Grade)
    {
        return nullptr;
    }

    // Load monster class
    UClass* MonsterClass = Definition->MonsterClass.LoadSynchronous();

    if (!IsValid(MonsterClass) ||
        !MonsterClass->IsChildOf(AMHMonsterCharacter::StaticClass()) ||
        MonsterClass->HasAnyClassFlags(CLASS_Abstract))
    {
        return nullptr;
    }

    // Resolve class default object
    const AMHMonsterCharacter* DefaultMonster = MonsterClass->GetDefaultObject<AMHMonsterCharacter>();

    if (!IsValid(DefaultMonster))
    {
        return nullptr;
    }

    // Resolve default collision capsule
    const UCapsuleComponent* Capsule = DefaultMonster->GetCapsuleComponent();

    if (!IsValid(Capsule))
    {
        return nullptr;
    }

    // Find spawn location
    FVector SpawnLocation;

    if (!FindSpawnLocation(Group, Capsule, SpawnLocation))
    {
        return nullptr;
    }

    // Determine spawn rotation
    const FRotator SpawnRotation(
        0.0,
        FMath::FRandRange(0.0f, 360.0f),
        0.0);

    // Configure spawn parameters
    FActorSpawnParameters SpawnParams;

    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding;

    // Spawn monster
    AMHMonsterCharacter* Monster =
        World->SpawnActor<AMHMonsterCharacter>(
            MonsterClass,
            SpawnLocation,
            SpawnRotation,
            SpawnParams);

    if (!IsValid(Monster))
    {
        return nullptr;
    }

    // Initialize monster
    if (!Monster->InitializeMonster(
        *Definition,
        *Grade,
        MonsterLevel,
        PlayerCount))
    {
        Monster->Destroy();

        return nullptr;
    }

    // Register spawnd monster
    RegisterSpawnedMonster(Monster);

    return Monster;
}

int32 AMHMonsterSpawnManager::SpawnMonsterGroup(const FMHMonsterSpawnGroup& Group, int32 PlayerCount)
{
    // Validate server authority
    if (GetNetMode() == NM_Client || PlayerCount <= 0)
    {
        return 0;
    }

    // Validate spawn group
    if (!IsValid(Group.SpawnPoint.Get()) ||
        Group.MonsterTypes.IsEmpty() ||
        Group.MinSpawnCount <= 0 ||
        Group.MaxSpawnCount < Group.MinSpawnCount)
    {
        return 0;
    }

    // Determine spawn count
    const int32 SpawnCount = FMath::RandRange(Group.MinSpawnCount, Group.MaxSpawnCount);

    int32 SpawnedCount = 0;

    // Spawn monsters
    for (int32 Index = 0; Index < SpawnCount; ++Index)
    {
        AMHMonsterCharacter* Monster =
            SpawnMonster(Group, PlayerCount);

        if (!IsValid(Monster))
        {
            continue;
        }

        ++SpawnedCount;
    }

    return SpawnedCount;
}

// Spawned monster registration
void AMHMonsterSpawnManager::RegisterSpawnedMonster(AMHMonsterCharacter* Monster)
{
    if (!IsValid(Monster))
    {
        return;
    }

    // Register monster
    SpawnedMonsters.Add(FMonsterWeakPtr(Monster));

    // Bind monster removal event
    Monster->OnEndPlay.AddUniqueDynamic(
        this,
        &AMHMonsterSpawnManager::HandleSpawnedMonsterEndPlay);
}

// Spawned monster callbacks
void AMHMonsterSpawnManager::HandleSpawnedMonsterEndPlay(AActor* Actor, EEndPlayReason::Type EndPlayReason)
{
    AMHMonsterCharacter* Monster = Cast<AMHMonsterCharacter>(Actor);

    if (!Monster)
    {
        return;
    }

    // Remove monster from tracking
    SpawnedMonsters.Remove(FMonsterWeakPtr(Monster));
}
