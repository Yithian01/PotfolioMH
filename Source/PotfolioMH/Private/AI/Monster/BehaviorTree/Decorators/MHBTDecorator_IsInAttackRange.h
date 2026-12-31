#pragma once

#include "BehaviorTree/Decorators/BTDecorator_BlackboardBase.h"
#include "MHBTDecorator_IsInAttackRange.generated.h"

UCLASS()
class POTFOLIOMH_API UMHBTDecorator_IsInAttackRange : public UBTDecorator_BlackboardBase
{
    GENERATED_BODY()

    // Lifecycle
public:
    UMHBTDecorator_IsInAttackRange(const FObjectInitializer& ObjectInitializer);

    // Attack range condition
protected:
    virtual bool CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const override;

    // Distance observation
protected:
    virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
};
