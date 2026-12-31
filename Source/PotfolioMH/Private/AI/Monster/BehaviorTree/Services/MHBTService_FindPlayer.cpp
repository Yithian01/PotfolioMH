#include "AI/Monster/BehaviorTree/Services/MHBTService_FindPlayer.h"

#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Characters/Monster/MHMonsterCharacter.h"
#include "Characters/Player/MHPlayerCharacter.h"
#include "Components/Stats/Monster/MHMonsterStatComponent.h"
#include "Components/Stats/Player/MHPlayerStatComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"

// Lifecycle
UMHBTService_FindPlayer::UMHBTService_FindPlayer(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    INIT_SERVICE_NODE_NOTIFY_FLAGS();
    NodeName = TEXT("MH Find Player");
    Interval = 0.5f;
    RandomDeviation = 0.0f;
    BlackboardKey.AddObjectFilter(
        this,
        GET_MEMBER_NAME_CHECKED(UMHBTService_FindPlayer, BlackboardKey),
        AActor::StaticClass());
    BlackboardKey.SelectedKeyName = TEXT("PlayerObject");
}

// Blackboard update
void UMHBTService_FindPlayer::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
    Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

    const AAIController* Controller = OwnerComp.GetAIOwner();
    if (!IsValid(Controller) || !Controller->HasAuthority() || Controller->GetNetMode() == NM_Client)
    {
        return;
    }

    UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
    const FName TargetKey = GetSelectedBlackboardKey();
    if (!IsValid(Blackboard) || TargetKey.IsNone())
    {
        return;
    }

    const AMHMonsterCharacter* Monster = Cast<AMHMonsterCharacter>(Controller->GetPawn());
    AMHPlayerCharacter* Target = nullptr;
    if (IsValid(Monster))
    {
        Target = FindClosestPlayer(*Monster);
    }

    if (!Target)
    {
        Blackboard->ClearValue(TargetKey);
        return;
    }

    if (Blackboard->GetValueAsObject(TargetKey) != Target)
    {
        Blackboard->SetValueAsObject(TargetKey, Target);
    }
}

// Target selection
AMHPlayerCharacter* UMHBTService_FindPlayer::FindClosestPlayer(const AMHMonsterCharacter& Monster) const
{
    const UMHMonsterStatComponent* Stats = Monster.FindComponentByClass<UMHMonsterStatComponent>();
    if (!IsValid(Stats) || !Stats->IsMonsterStatsInitialized() || Stats->GetDetectionRange() <= 0.0)
    {
        return nullptr;
    }

    const AGameStateBase* GameState = Monster.GetWorld()->GetGameState();
    if (!IsValid(GameState))
    {
        return nullptr;
    }

    const FVector Origin = Monster.GetActorLocation();
    const double NearDistanceSquared = FMath::Square(NearDistance);
    double ClosestDistanceSquared = FMath::Square(Stats->GetDetectionRange());
    AMHPlayerCharacter* ClosestPlayer = nullptr;

    for (const APlayerState* State : GameState->PlayerArray)
    {
        if (!IsValid(State) || State->IsOnlyASpectator())
        {
            continue;
        }

        AMHPlayerCharacter* Player = Cast<AMHPlayerCharacter>(State->GetPawn());
        if (!IsTargetable(Player))
        {
            continue;
        }

        const FVector Location = Player->GetActorLocation();
        const double DistanceSquared = FVector::DistSquared(Origin, Location);
        if (DistanceSquared > ClosestDistanceSquared)
        {
            continue;
        }

        if (DistanceSquared > NearDistanceSquared && !Monster.GetForwardArc(Location))
        {
            continue;
        }

        ClosestPlayer = Player;
        ClosestDistanceSquared = DistanceSquared;
    }

    return ClosestPlayer;
}

bool UMHBTService_FindPlayer::IsTargetable(const AMHPlayerCharacter* Player) const
{
    if (!IsValid(Player) || Player->IsActorBeingDestroyed())
    {
        return false;
    }

    const UMHPlayerStatComponent* Stats = Player->FindComponentByClass<UMHPlayerStatComponent>();
    return IsValid(Stats) && Stats->GetCurrentHp() > 0.0;
}
