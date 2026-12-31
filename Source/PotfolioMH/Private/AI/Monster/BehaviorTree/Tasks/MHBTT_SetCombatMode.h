#pragma once

#include "BehaviorTree/BTTaskNode.h"
#include "MHBTT_SetCombatMode.generated.h"

UCLASS()
class POTFOLIOMH_API UMHBTT_SetCombatMode : public UBTTaskNode
{
    GENERATED_BODY()

    // Lifecycle
public:
    UMHBTT_SetCombatMode(const FObjectInitializer& ObjectInitializer);

    // Combat mode settings
private:
    UPROPERTY(EditAnywhere, Category = "Monster|Combat")
    bool bCombatMode = true;

    // Behavior tree description
public:
    virtual FString GetStaticDescription() const override;

    // Combat mode execution
protected:
    virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
};
