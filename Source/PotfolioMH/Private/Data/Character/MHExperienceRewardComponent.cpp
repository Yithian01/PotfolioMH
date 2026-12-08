#include "Data/Character/MHExperienceRewardComponent.h"
#include "Data/Character/MHCharacterGrowthComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"

void UMHExperienceRewardComponent::ResolveKillReward(bool bDead, AController* InstigatedBy, AActor* DamageCauser)
{
    if (!bDead || bRewardResolved || !GetOwner() || !GetOwner()->HasAuthority())
    {
        return;
    }
    bRewardResolved = true;
    if (!InstigatedBy && DamageCauser)
    {
        const APawn* Pawn = Cast<APawn>(DamageCauser);
        InstigatedBy = Pawn ? Pawn->GetController() : DamageCauser->GetInstigatorController();
    }
    APlayerState* Killer = InstigatedBy ? InstigatedBy->GetPlayerState<APlayerState>() : nullptr;
    if (auto* Growth = Killer ? Killer->FindComponentByClass<UMHCharacterGrowthComponent>() : nullptr)
    {
        Growth->GrantExperience(ExperienceReward);
    }
}
