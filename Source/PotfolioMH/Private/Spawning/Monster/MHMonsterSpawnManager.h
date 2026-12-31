#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Data/Monster/Spawn/MHMonsterGradeWeight.h"
#include "Data/Monster/Spawn/MHMonsterSpawnGroup.h"
#include "UObject/WeakObjectPtrTemplates.h"
#include "MHMonsterSpawnManager.generated.h"

class UDataTable;
class UCapsuleComponent;
class AMHMonsterCharacter;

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

    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;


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

    // Spawn initialization state
private:
    bool bSpawnInitialized = false;

    // Spawned monster tracking
private:
    using FMonsterWeakPtr = TWeakObjectPtr<AMHMonsterCharacter>;

    TSet<FMonsterWeakPtr, TWeakObjectPtrSetKeyFuncs<FMonsterWeakPtr>> SpawnedMonsters;

    // Spawn initialization
public:
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Monster|Spawn")
    bool InitializeSpawning();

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

    // Spawn location queries
private:
    bool FindSpawnLocation(const FMHMonsterSpawnGroup& Group, const UCapsuleComponent* Capsule, FVector& OutLocation) const;
    
    bool IsSpawnDistanceValid(const FVector& Location, float MinDistance) const;

    // Monster spawning
private:
    AMHMonsterCharacter* SpawnMonster(const FMHMonsterSpawnGroup& Group, int32 PlayerCount);

    int32 SpawnMonsterGroup(const FMHMonsterSpawnGroup& Group, int32 PlayerCount);

    // Spawned monster registration
private:
    void RegisterSpawnedMonster(AMHMonsterCharacter* Monster);

    // Spawned monster callbacks
private:
    UFUNCTION()
    void HandleSpawnedMonsterEndPlay(AActor* Actor, EEndPlayReason::Type EndPlayReason);
};
