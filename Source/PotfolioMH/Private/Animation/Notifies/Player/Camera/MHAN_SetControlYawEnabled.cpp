#include "Animation/Notifies/Player/Camera/MHAN_SetControlYawEnabled.h"

#include "Characters/Player/MHPlayerCharacter.h"

// Player action
void UMHAN_SetControlYawEnabled::ExecutePlayerNotify(AMHPlayerCharacter* Player) const
{
    Player->EnableControlYaw(bEnableControlYaw);
}
