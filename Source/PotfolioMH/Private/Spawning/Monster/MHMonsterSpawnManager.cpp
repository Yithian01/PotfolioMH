#include "Spawning/Monster/MHMonsterSpawnManager.h"
#include "Data/Monster/MHMonsterDefinitionRow.h"
#include "Data/Monster/MHMonsterGradeRow.h"
#include "Engine/DataTable.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"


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
