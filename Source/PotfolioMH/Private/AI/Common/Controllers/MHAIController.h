#pragma once

#include "AIController.h"
#include "MHAIController.generated.h"

class UBehaviorTree;

UCLASS(Abstract, Blueprintable)
class POTFOLIOMH_API AMHAIController : public AAIController
{
    GENERATED_BODY()

    // Behavior tree settings
private:
    UPROPERTY(EditDefaultsOnly, Category = "AI|Behavior")
    TObjectPtr<UBehaviorTree> BehaviorTreeAsset = nullptr;

    // AI execution
protected:
    // Call only after possession and pawn initialization are both complete.
    bool StartAI();
    void StopAI();
};
