#pragma once

#include "AI/Common/Controllers/MHAIController.h"
#include "MHMonsterController.generated.h"

class AMHPlayerCharacter;

UCLASS(Blueprintable)
class POTFOLIOMH_API AMHMonsterController : public AMHAIController
{
    GENERATED_BODY()

    // Possession lifecycle
protected:
    virtual void OnPossess(APawn* InPawn) override;
    virtual void OnUnPossess() override;

    // Pending AI startup
private:
    FTimerHandle StartAIHandle;

    // Monster AI startup
private:
    void TryStartMonsterAI();

    // Attack slot target
private:
    TWeakObjectPtr<AMHPlayerCharacter> AttackSlotTarget;

    // Attack slot management
public:
    bool RequestAttackSlot(AMHPlayerCharacter* Target, FVector& OutLocation);

    void ReleaseAttackSlot();
};
