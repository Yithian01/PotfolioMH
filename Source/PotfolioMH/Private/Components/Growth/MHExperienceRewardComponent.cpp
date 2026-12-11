#include "Components/Growth/MHExperienceRewardComponent.h"
#include "Player/MHInGamePlayerState.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"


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
        if (Pawn)
        {
            InstigatedBy = Pawn->GetController();
        }
        else
        {
            InstigatedBy = DamageCauser->GetInstigatorController();
        }
    }
    if (!InstigatedBy)
        return;

    if (auto* Killer = InstigatedBy->GetPlayerState<AMHInGamePlayerState>())
    {
        Killer->GrantKillExperience(ExperienceReward);
    }
}