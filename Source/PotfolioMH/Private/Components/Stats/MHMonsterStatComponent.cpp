#include "Components/Stats/MHMonsterStatComponent.h"

void UMHMonsterStatComponent::RefreshMonsterHealth()
{
    OnHealthChanged(GetCurrentHp(), GetMaxHp());
}
