#include "AI/Monster/BehaviorTree/Tasks/MHBTT_Attack.h"

#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Characters/Monster/MHMonsterCharacter.h"
#include "Characters/Player/MHPlayerCharacter.h"
#include "Components/Stats/Monster/MHMonsterStatComponent.h"
#include "Components/Stats/Player/MHPlayerStatComponent.h"
#include "UObject/Class.h"

// Lifecycle
UMHBTT_Attack::UMHBTT_Attack(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    NodeName = TEXT("MH Attack");
    BlackboardKey.AddObjectFilter(
        this,
        GET_MEMBER_NAME_CHECKED(UMHBTT_Attack, BlackboardKey),
        AActor::StaticClass());
    BlackboardKey.SelectedKeyName = TEXT("PlayerObject");
}

// Attack execution
EBTNodeResult::Type UMHBTT_Attack::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
    AAIController* Controller = OwnerComp.GetAIOwner();
    if (!IsValid(Controller) || !Controller->HasAuthority() || Controller->GetNetMode() == NM_Client)
    {
        return EBTNodeResult::Failed;
    }

    AMHMonsterCharacter* Monster = Cast<AMHMonsterCharacter>(Controller->GetPawn());
    if (!IsValid(Monster) || Monster->IsActorBeingDestroyed() || !Monster->CanAttack())
    {
        return EBTNodeResult::Failed;
    }

    const UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
    if (!IsValid(Blackboard) || GetSelectedBlackboardKey().IsNone())
    {
        return EBTNodeResult::Failed;
    }

    const AMHPlayerCharacter* Target = Cast<AMHPlayerCharacter>(
        Blackboard->GetValueAsObject(GetSelectedBlackboardKey()));
    if (!IsValid(Target) || Target->IsActorBeingDestroyed())
    {
        return EBTNodeResult::Failed;
    }

    const UMHMonsterStatComponent* Stats = Monster->FindComponentByClass<UMHMonsterStatComponent>();
    const UMHPlayerStatComponent* TargetStats = Target->FindComponentByClass<UMHPlayerStatComponent>();
    if (!IsValid(Stats) || !Stats->IsMonsterStatsInitialized() || Stats->GetCurrentHp() <= 0.0 ||
        !IsValid(TargetStats) || TargetStats->GetCurrentHp() <= 0.0)
    {
        return EBTNodeResult::Failed;
    }

    const double Range = Stats->GetAttackRange();
    const double DistanceSquared = FVector::DistSquared(Monster->GetActorLocation(), Target->GetActorLocation());
    if (!FMath::IsFinite(Range) || Range <= 0.0 || DistanceSquared > FMath::Square(Range))
    {
        return EBTNodeResult::Failed;
    }

    if (!Monster->TryStartAttack())
    {
        return EBTNodeResult::Failed;
    }

    return EBTNodeResult::Succeeded;
}
