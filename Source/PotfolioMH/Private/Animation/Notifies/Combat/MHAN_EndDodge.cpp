#include "Animation/Notifies/Combat/MHAN_EndDodge.h"

#include "Components/Combat/MHCombatComponent.h"

// Combat action
void UMHAN_EndDodge::ExecuteCombatNotify(UMHCombatComponent* CombatComponent) const
{
    CombatComponent->EndDodge();
}
