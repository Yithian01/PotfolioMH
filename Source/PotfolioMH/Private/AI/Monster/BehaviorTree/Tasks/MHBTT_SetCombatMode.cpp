#include "AI/Monster/BehaviorTree/Tasks/MHBTT_SetCombatMode.h"

#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "Characters/Monster/MHMonsterCharacter.h"
#include "Components/Stats/Monster/MHMonsterStatComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

// Lifecycle
UMHBTT_SetCombatMode::UMHBTT_SetCombatMode(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    NodeName = TEXT("MH Set Combat Mode");
}

// Behavior tree description
FString UMHBTT_SetCombatMode::GetStaticDescription() const
{
    if (bCombatMode)
    {
        return TEXT("Enter combat (ChaseSpeed)");
    }

    return TEXT("Leave combat (MoveSpeed)");
}

// Combat mode execution
EBTNodeResult::Type UMHBTT_SetCombatMode::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
    AAIController* Controller = OwnerComp.GetAIOwner();
    if (!IsValid(Controller) || !Controller->HasAuthority() || Controller->GetNetMode() == NM_Client)
    {
        return EBTNodeResult::Failed;
    }

    AMHMonsterCharacter* Monster = Cast<AMHMonsterCharacter>(Controller->GetPawn());
    if (!IsValid(Monster) || Monster->IsActorBeingDestroyed() || !IsValid(Monster->GetCharacterMovement()))
    {
        return EBTNodeResult::Failed;
    }

    const UMHMonsterStatComponent* Stats = Monster->FindComponentByClass<UMHMonsterStatComponent>();
    if (!IsValid(Stats) || !Stats->IsMonsterStatsInitialized() || Stats->GetCurrentHp() <= 0.0)
    {
        return EBTNodeResult::Failed;
    }

    // Preserve the chase task's attack lock without blocking a return to patrol.
    if (bCombatMode && !Monster->CanAttack())
    {
        return EBTNodeResult::Failed;
    }

    Monster->ChangeCombatModeSpeed(bCombatMode);
    if (Monster->IsInCombat() != bCombatMode)
    {
        return EBTNodeResult::Failed;
    }

    return EBTNodeResult::Succeeded;
}
