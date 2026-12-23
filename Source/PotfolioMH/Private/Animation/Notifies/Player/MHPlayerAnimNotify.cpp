#include "Animation/Notifies/Player/MHPlayerAnimNotify.h"

#include "Characters/Player/MHPlayerCharacter.h"
#include "Components/SkeletalMeshComponent.h"

// Notify lifecycle
void UMHPlayerAnimNotify::Notify(
    USkeletalMeshComponent* MeshComp,
    UAnimSequenceBase* Animation,
    const FAnimNotifyEventReference& EventReference)
{
    if (!IsValid(MeshComp))
    {
        return;
    }

    AMHPlayerCharacter* Player = Cast<AMHPlayerCharacter>(MeshComp->GetOwner());
    if (!IsValid(Player) || Player->GetNetMode() == NM_Client || !Player->HasAuthority())
    {
        return;
    }

    Super::Notify(MeshComp, Animation, EventReference);

    if (IsValid(Player))
    {
        ExecutePlayerNotify(Player);
    }
}
