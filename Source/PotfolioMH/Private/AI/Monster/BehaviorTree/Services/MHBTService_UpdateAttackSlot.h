#pragma once

#include "BehaviorTree/Services/BTService_BlackboardBase.h"
#include "MHBTService_UpdateAttackSlot.generated.h"

UCLASS()
class POTFOLIOMH_API UMHBTService_UpdateAttackSlot : public UBTService_BlackboardBase
{
    GENERATED_BODY()

    // Lifecycle
public:
    UMHBTService_UpdateAttackSlot(const FObjectInitializer& ObjectInitializer);

    // Slot maintenance
protected:
    virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
    virtual void OnCeaseRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

    // Reservation cleanup
private:
    void ClearAttackSlot(UBehaviorTreeComponent& OwnerComp) const;
};
