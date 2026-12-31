#include "AI/Monster/BehaviorTree/Decorators/MHBTDecorator_IsInAttackRange.h"

#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Characters/Monster/MHMonsterCharacter.h"
#include "Characters/Player/MHPlayerCharacter.h"
#include "Components/Stats/Monster/MHMonsterStatComponent.h"
#include "Components/Stats/Player/MHPlayerStatComponent.h"

// Lifecycle
UMHBTDecorator_IsInAttackRange::UMHBTDecorator_IsInAttackRange(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    INIT_DECORATOR_NODE_NOTIFY_FLAGS();
    NodeName = TEXT("MH Is In Attack Range");
    FlowAbortMode = EBTFlowAbortMode::LowerPriority;
    bTickIntervals = true;

    BlackboardKey.AddObjectFilter(
        this,
        GET_MEMBER_NAME_CHECKED(UMHBTDecorator_IsInAttackRange, BlackboardKey),
        AActor::StaticClass());
    BlackboardKey.SelectedKeyName = TEXT("PlayerObject");
}

// Attack range condition
bool UMHBTDecorator_IsInAttackRange::CalculateRawConditionValue(
    UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const
{
    const AAIController* Controller = OwnerComp.GetAIOwner();
    if (!IsValid(Controller) || !Controller->HasAuthority() || Controller->GetNetMode() == NM_Client)
    {
        return false;
    }

    const AMHMonsterCharacter* Monster = Cast<AMHMonsterCharacter>(Controller->GetPawn());
    const UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
    if (!IsValid(Monster) || !IsValid(Blackboard) || GetSelectedBlackboardKey().IsNone())
    {
        return false;
    }

    const AMHPlayerCharacter* Player = Cast<AMHPlayerCharacter>(
        Blackboard->GetValueAsObject(GetSelectedBlackboardKey()));
    if (!IsValid(Player) || Player->IsActorBeingDestroyed())
    {
        return false;
    }

    const UMHMonsterStatComponent* MonsterStats = Monster->FindComponentByClass<UMHMonsterStatComponent>();
    if (!IsValid(MonsterStats) || !MonsterStats->IsMonsterStatsInitialized() || MonsterStats->GetCurrentHp() <= 0.0)
    {
        return false;
    }

    const double AttackRange = MonsterStats->GetAttackRange();
    if (!FMath::IsFinite(AttackRange) || AttackRange <= 0.0)
    {
        return false;
    }

    const double DistanceSquared = FVector::DistSquared(Monster->GetActorLocation(), Player->GetActorLocation());
    if (DistanceSquared > FMath::Square(AttackRange))
    {
        return false;
    }

    const UMHPlayerStatComponent* PlayerStats = Player->FindComponentByClass<UMHPlayerStatComponent>();
    return IsValid(PlayerStats) && PlayerStats->GetCurrentHp() > 0.0;
}

// Distance observation
void UMHBTDecorator_IsInAttackRange::TickNode(
    UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
    Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

    // The target can enter attack range without changing the blackboard key.
    SetNextTickTime(NodeMemory, 0.1f);
    ConditionalFlowAbort(OwnerComp, EBTDecoratorAbortRequest::ConditionResultChanged);
}
