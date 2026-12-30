#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Data/Monster/Spawn/MHMonsterGradeWeight.h"
#include "Data/Monster/Spawn/MHMonsterSpawnGroup.h"
#include "MHMonsterSpawnManager.generated.h"

class UDataTable;

struct FMHMonsterDefinitionRow;
struct FMHMonsterGradeRow;

UCLASS(Blueprintable)
class POTFOLIOMH_API AMHMonsterSpawnManager : public AActor
{
    GENERATED_BODY()

    // Lifecycle
public:
    AMHMonsterSpawnManager();

protected:
    virtual void BeginPlay() override;

    // Monster data tables
protected:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster|Spawn|Data")
    TObjectPtr<UDataTable> MonsterDefinitions = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster|Spawn|Data")
    TObjectPtr<UDataTable> MonsterGrades = nullptr;

    // Level spawn points
protected:
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Monster|Spawn|Groups")
    TArray<FMHMonsterSpawnGroup> SpawnGroups;

    // Grade selection
protected:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn|Grade")
    TArray<FMHMonsterGradeWeight> GradeWeights;

    // Placement settings
protected:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn|Placement", meta = (ClampMin = "1"))
    int32 MaxSpawnAttempts = 10;

    // Spawn configuration validation
private:
    bool ValidateSpawnSettings() const;

    // Active player count
private:
    int32 GetActivePlayerCount() const;

    // Monster selection
private:
    EMHMonsterType SelectMonsterType(const FMHMonsterSpawnGroup& Group) const;

    EMHMonsterGrade SelectMonsterGrade() const;

    int32 SelectMonsterLevel(const FMHMonsterSpawnGroup& Group) const;

    // Monster datatable queries
private:
    const FMHMonsterDefinitionRow* FindMonsterDefinition(EMHMonsterType MonsterType) const;

    const FMHMonsterGradeRow* FindMonsterGrade(EMHMonsterGrade MonsterGrade) const;

};
