#include "AI/Monster/BehaviorTree/Services/MHBTService_UpdateAttackSlot.h"

#include "AI/Monster/Controllers/MHMonsterController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Bool.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"
#include "Characters/Monster/MHMonsterCharacter.h"
#include "Characters/Player/MHPlayerCharacter.h"
#include "Components/Stats/MHStatComponent.h"

namespace MHAttackSlotKeys
{
    const FName Location(TEXT("AttackSlotLocation"));
    const FName HasSlot(TEXT("HasAttackSlot"));
}

// Lifecycle
UMHBTService_UpdateAttackSlot::UMHBTService_UpdateAttackSlot(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    INIT_SERVICE_NODE_NOTIFY_FLAGS();
    NodeName = TEXT("MH Update Attack Slot");
    Interval = 0.2f;
    RandomDeviation = 0.0f;

    BlackboardKey.AddObjectFilter(
        this, GET_MEMBER_NAME_CHECKED(UMHBTService_UpdateAttackSlot, BlackboardKey),
        AActor::StaticClass());
    BlackboardKey.SelectedKeyName = TEXT("PlayerObject");
}

// Slot maintenance
void UMHBTService_UpdateAttackSlot::TickNode(
    UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
    Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

    AMHMonsterController* Controller = Cast<AMHMonsterController>(OwnerComp.GetAIOwner());
    if (!IsValid(Controller) || !Controller->HasAuthority() || Controller->GetNetMode() == NM_Client)
    {
        return;
    }

    UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
    if (!IsValid(Blackboard) || GetSelectedBlackboardKey().IsNone() ||
        !Blackboard->IsKeyOfType<UBlackboardKeyType_Vector>(MHAttackSlotKeys::Location) ||
        !Blackboard->IsKeyOfType<UBlackboardKeyType_Bool>(MHAttackSlotKeys::HasSlot))
    {
        ClearAttackSlot(OwnerComp);
        return;
    }

    const AMHMonsterCharacter* Monster = Cast<AMHMonsterCharacter>(Controller->GetPawn());
    AMHPlayerCharacter* Target = Cast<AMHPlayerCharacter>(
        Blackboard->GetValueAsObject(GetSelectedBlackboardKey()));
    if (!IsValid(Monster) || !IsValid(Target))
    {
        ClearAttackSlot(OwnerComp);
        return;
    }

    const UMHStatComponent* MonsterStats = Monster->FindComponentByClass<UMHStatComponent>();
    const UMHStatComponent* PlayerStats = Target->FindComponentByClass<UMHStatComponent>();
    if (!IsValid(MonsterStats) || MonsterStats->GetCurrentHp() <= 0.0 ||
        !IsValid(PlayerStats) || PlayerStats->GetCurrentHp() <= 0.0)
    {
        ClearAttackSlot(OwnerComp);
        return;
    }

    FVector Location;
    if (!Controller->RequestAttackSlot(Target, Location))
    {
        ClearAttackSlot(OwnerComp);
        return;
    }

    // A decorator may start movement as soon as HasAttackSlot becomes true.
    Blackboard->SetValueAsVector(MHAttackSlotKeys::Location, Location);
    Blackboard->SetValueAsBool(MHAttackSlotKeys::HasSlot, true);
}

void UMHBTService_UpdateAttackSlot::OnCeaseRelevant(
    UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
    ClearAttackSlot(OwnerComp);
    Super::OnCeaseRelevant(OwnerComp, NodeMemory);
}

// Reservation cleanup
void UMHBTService_UpdateAttackSlot::ClearAttackSlot(UBehaviorTreeComponent& OwnerComp) const
{
    AMHMonsterController* Controller = Cast<AMHMonsterController>(OwnerComp.GetAIOwner());
    if (IsValid(Controller))
    {
        Controller->ReleaseAttackSlot();
    }

    UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
    if (IsValid(Blackboard))
    {
        Blackboard->ClearValue(MHAttackSlotKeys::HasSlot);
        Blackboard->ClearValue(MHAttackSlotKeys::Location);
    }
}
