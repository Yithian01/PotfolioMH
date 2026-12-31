#include "AI/Monster/Controllers/MHMonsterController.h"

#include "Characters/Monster/MHMonsterCharacter.h"
#include "Components/Stats/Monster/MHMonsterStatComponent.h"
#include "Characters/Player/MHPlayerCharacter.h"
#include "Components/AI/MHAttackSlotComponent.h"
#include "TimerManager.h"

// Possession lifecycle
void AMHMonsterController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);

    if (!HasAuthority() || GetNetMode() == NM_Client || !IsValid(InPawn) ||
        GetPawn() != InPawn || !InPawn->IsA<AMHMonsterCharacter>())
    {
        return;
    }

    // Auto-possession can run inside SpawnActor, before the manager calls InitializeMonster.
    FTimerManager& Timers = GetWorldTimerManager();
    Timers.ClearTimer(StartAIHandle);
    StartAIHandle = Timers.SetTimerForNextTick(this, &AMHMonsterController::TryStartMonsterAI);
}

void AMHMonsterController::OnUnPossess()
{
    GetWorldTimerManager().ClearTimer(StartAIHandle);

    StopAI();

    ReleaseAttackSlot();

    Super::OnUnPossess();
}

// Monster AI startup
void AMHMonsterController::TryStartMonsterAI()
{
    const AMHMonsterCharacter* Monster = Cast<AMHMonsterCharacter>(GetPawn());
    if (!IsValid(Monster) || Monster->GetController() != this)
    {
        return;
    }

    const UMHMonsterStatComponent* Stats = Monster->FindComponentByClass<UMHMonsterStatComponent>();
    if (!IsValid(Stats) || !Stats->IsMonsterStatsInitialized())
    {
        return;
    }

    if (!StartAI())
    {
        UE_LOG(LogTemp, Warning, TEXT("Failed to start AI for %s. Check BehaviorTreeAsset."), *GetNameSafe(Monster));
    }
}

// Attack slot management
bool AMHMonsterController::RequestAttackSlot(AMHPlayerCharacter* Target, FVector& OutLocation)
{
    OutLocation = FVector::ZeroVector;

    if (!HasAuthority() || GetNetMode() == NM_Client)
    {
        return false;
    }

    APawn* Monster = GetPawn();

    // Validate monster and target
    if (!IsValid(Monster) || !IsValid(Target) ||
        Monster->IsActorBeingDestroyed() ||
        Target->IsActorBeingDestroyed())
    {
        ReleaseAttackSlot();
        return false;
    }

    // Release previous target
    if (AttackSlotTarget.Get() != Target)
    {
        ReleaseAttackSlot();
    }

    UMHAttackSlotComponent* SlotComponent = Target->GetAttackSlotComponent();

    if (!IsValid(SlotComponent))
    {
        ReleaseAttackSlot();
        return false;
    }

    // Request or renew slot
    if (!SlotComponent->RequestAttackSlot(Monster, OutLocation))
    {
        ReleaseAttackSlot();
        return false;
    }

    // Cache reserved target
    AttackSlotTarget = Target;

    return true;
}

void AMHMonsterController::ReleaseAttackSlot()
{
    AMHPlayerCharacter* Target = AttackSlotTarget.Get();
    APawn* Monster = GetPawn();

    if (HasAuthority() && GetNetMode() != NM_Client &&
        IsValid(Target) && IsValid(Monster))
    {
        UMHAttackSlotComponent* SlotComponent = Target->GetAttackSlotComponent();
        
        if (IsValid(SlotComponent))
        {
            SlotComponent->ReleaseAttackSlot(Monster);
        }
    }

    AttackSlotTarget.Reset();
}
