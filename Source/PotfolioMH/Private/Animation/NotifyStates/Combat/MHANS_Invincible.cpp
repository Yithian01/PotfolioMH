#include "Animation/NotifyStates/Combat/MHANS_Invincible.h"

#include "Characters/MHInGameCharacter.h"
#include "Components/SkeletalMeshComponent.h"

// Notify lifecycle
void UMHANS_Invincible::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
    Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

    SetCharacterInvincible(MeshComp, true);
}

void UMHANS_Invincible::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
    Super::NotifyEnd(MeshComp, Animation, EventReference);

    SetCharacterInvincible(MeshComp, false);
}

// Invincibility
void UMHANS_Invincible::SetCharacterInvincible(USkeletalMeshComponent* MeshComp, bool bNewInvincible) const
{
    if (!IsValid(MeshComp))
    {
        return;
    }

    AMHInGameCharacter* Character = Cast<AMHInGameCharacter>(MeshComp->GetOwner());
    if (!IsValid(Character))
    {
        return;
    }

    Character->SetInvincible(bNewInvincible);
}
