#pragma once

#include "Animation/Notifies/Player/MHPlayerAnimNotify.h"
#include "MHAN_SetControlYawEnabled.generated.h"

UCLASS(Blueprintable, meta = (DisplayName = "MH Set Control Yaw Enabled"))
class POTFOLIOMH_API UMHAN_SetControlYawEnabled : public UMHPlayerAnimNotify
{
    GENERATED_BODY()

    // Camera settings
protected:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera")
    bool bEnableControlYaw = true;

    // Player action
protected:
    virtual void ExecutePlayerNotify(AMHPlayerCharacter* Player) const override;
};
