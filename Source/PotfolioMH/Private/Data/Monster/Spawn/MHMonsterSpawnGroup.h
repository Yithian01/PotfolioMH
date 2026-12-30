#pragma once

#include "CoreMinimal.h"
#include "Data/Monster/MHMonsterType.h"
#include "MHMonsterSpawnGroup.generated.h"

class ATargetPoint;

USTRUCT(BlueprintType)
struct POTFOLIOMH_API FMHMonsterSpawnGroup
{
    GENERATED_BODY()

    // Spawn area
public:
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Monster|Spawn|Area")
    TObjectPtr<ATargetPoint> SpawnPoint = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn|Area", meta = (ClampMin = "0.0", Units = "cm"))
    float SpawnRadius = 800.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn|Area", meta = (ClampMin = "0.0", Units = "cm"))
    float MinSpawnDistance = 150.0f;

    // Monster selection
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn|Selection")
    TArray<EMHMonsterType> MonsterTypes;

    // Group size
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn|Count", meta = (ClampMin = "1"))
    int32 MinSpawnCount = 5;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn|Count", meta = (ClampMin = "1"))
    int32 MaxSpawnCount = 8;

    // Monster level range
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn|Level", meta = (ClampMin = "1"))
    int32 MinMonsterLevel = 1;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn|Level", meta = (ClampMin = "1"))
    int32 MaxMonsterLevel = 2;
};
