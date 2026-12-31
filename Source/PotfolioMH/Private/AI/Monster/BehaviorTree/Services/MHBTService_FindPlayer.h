#pragma once

#include "BehaviorTree/Services/BTService_BlackboardBase.h"
#include "MHBTService_FindPlayer.generated.h"

class AMHMonsterCharacter;
class AMHPlayerCharacter;

UCLASS()
class POTFOLIOMH_API UMHBTService_FindPlayer : public UBTService_BlackboardBase
{
    GENERATED_BODY()

    // Lifecycle
public:
    UMHBTService_FindPlayer(const FObjectInitializer& ObjectInitializer);

    // Detection settings
private:
    UPROPERTY(EditAnywhere, Category = "Detection", meta = (ClampMin = "0.0", Units = "cm"))
    double NearDistance = 800.0;

    // Blackboard update
protected:
    virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;

    // Target selection
private:
    AMHPlayerCharacter* FindClosestPlayer(const AMHMonsterCharacter& Monster) const;
    bool IsTargetable(const AMHPlayerCharacter* Player) const;
};
