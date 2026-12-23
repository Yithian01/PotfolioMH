#pragma once

#include "Animation/Notifies/Player/MHPlayerAnimNotify.h"
#include "MHAN_SetMovementEnabled.generated.h"

UCLASS(Blueprintable, meta = (DisplayName = "MH Set Movement Enabled"))
class POTFOLIOMH_API UMHAN_SetMovementEnabled : public UMHPlayerAnimNotify
{
    GENERATED_BODY()

    // Movement settings
protected:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement")
    bool bEnableMovement = true;

    // Player action
protected:
    virtual void ExecutePlayerNotify(AMHPlayerCharacter* Player) const override;
};
