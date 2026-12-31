#pragma once

#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "MHBTT_Attack.generated.h"

UCLASS()
class POTFOLIOMH_API UMHBTT_Attack : public UBTTask_BlackboardBase
{
    GENERATED_BODY()

    // Lifecycle
public:
    UMHBTT_Attack(const FObjectInitializer& ObjectInitializer);

    // Attack execution
protected:
    virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

};
