#pragma once

#include "Animation/Notifies/Combat/MHCombatAnimNotify.h"
#include "MHAN_EndDodge.generated.h"

UCLASS(Blueprintable, meta = (DisplayName = "MH End Dodge"))
class POTFOLIOMH_API UMHAN_EndDodge : public UMHCombatAnimNotify
{
    GENERATED_BODY()

    // Combat action
protected:
    virtual void ExecuteCombatNotify(UMHCombatComponent* CombatComponent) const override;
};
