#include "Animation/Notifies/Combat/MHAN_EndHitReaction.h"

#include "Components/Combat/MHCombatComponent.h"
#include "Data/Combat/MHCombatState.h"

// Combat action
void UMHAN_EndHitReaction::ExecuteCombatNotify(UMHCombatComponent* CombatComponent) const
{
    if (CombatComponent->GetCombatState() != EMHCombatState::HitReact)
    {
        return;
    }

    CombatComponent->FinishAction();
}
