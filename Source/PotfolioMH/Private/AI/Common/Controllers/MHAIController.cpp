#include "AI/Common/Controllers/MHAIController.h"

#include "BehaviorTree/BehaviorTree.h"
#include "BrainComponent.h"
#include "GameFramework/Pawn.h"

bool AMHAIController::StartAI()
{
    if (!HasAuthority() || GetNetMode() == NM_Client || !IsValid(GetPawn()) || !IsValid(BehaviorTreeAsset))
    {
        return false;
    }

    const UBrainComponent* Brain = GetBrainComponent();
    if (IsValid(Brain) && Brain->IsRunning())
    {
        return true;
    }

    return RunBehaviorTree(BehaviorTreeAsset);
}

void AMHAIController::StopAI()
{
    if (!HasAuthority() || GetNetMode() == NM_Client)
    {
        return;
    }

    UBrainComponent* Brain = GetBrainComponent();
    if (IsValid(Brain))
    {
        Brain->StopLogic(TEXT("AI stopped"));
    }

    StopMovement();
}
