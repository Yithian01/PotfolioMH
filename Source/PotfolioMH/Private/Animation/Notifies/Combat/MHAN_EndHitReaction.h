#pragma once

#include "Animation/Notifies/Combat/MHCombatAnimNotify.h"
#include "MHAN_EndHitReaction.generated.h"

UCLASS(Blueprintable, meta = (DisplayName = "MH End Hit Reaction"))
class POTFOLIOMH_API UMHAN_EndHitReaction : public UMHCombatAnimNotify
{
    GENERATED_BODY()

    // Combat action
protected:
    virtual void ExecuteCombatNotify(UMHCombatComponent* CombatComponent) const override;
};
