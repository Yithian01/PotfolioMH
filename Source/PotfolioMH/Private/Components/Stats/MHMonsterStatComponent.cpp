#include "Components/Stats/MHMonsterStatComponent.h"

void UMHMonsterStatComponent::RefreshMonsterHealth()
{
    NotifyHealthChanged();
}
