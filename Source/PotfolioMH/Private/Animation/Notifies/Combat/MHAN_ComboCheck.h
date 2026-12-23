#pragma once

#include "Animation/Notifies/Combat/MHCombatAnimNotify.h"
#include "MHAN_ComboCheck.generated.h"

UCLASS(Blueprintable, meta = (DisplayName = "MH Combo Check"))
class POTFOLIOMH_API UMHAN_ComboCheck : public UMHCombatAnimNotify
{
    GENERATED_BODY()

    // Combat action
protected:
    virtual void ExecuteCombatNotify(UMHCombatComponent* CombatComponent) const override;
};
