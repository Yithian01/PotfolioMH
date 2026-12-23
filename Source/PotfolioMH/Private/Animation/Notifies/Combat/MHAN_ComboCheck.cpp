#include "Animation/Notifies/Combat/MHAN_ComboCheck.h"

#include "Components/Combat/MHCombatComponent.h"

// Combat action
void UMHAN_ComboCheck::ExecuteCombatNotify(UMHCombatComponent* CombatComponent) const
{
    CombatComponent->CheckCombo();
}
