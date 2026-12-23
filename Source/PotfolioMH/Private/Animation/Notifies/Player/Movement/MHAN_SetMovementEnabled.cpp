#include "Animation/Notifies/Player/Movement/MHAN_SetMovementEnabled.h"

#include "Characters/Player/MHPlayerCharacter.h"

// Player action
void UMHAN_SetMovementEnabled::ExecutePlayerNotify(AMHPlayerCharacter* Player) const
{
    Player->EnableMovement(bEnableMovement);
}
