#include "Animation/Notifies/Combat/MHCombatAnimNotify.h"

#include "Components/Combat/MHCombatComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"

// Notify lifecycle
void UMHCombatAnimNotify::Notify(
    USkeletalMeshComponent* MeshComp,
    UAnimSequenceBase* Animation,
    const FAnimNotifyEventReference& EventReference)
{
    Super::Notify(MeshComp, Animation, EventReference);

    if (!IsValid(MeshComp))
    {
        return;
    }

    AActor* Owner = MeshComp->GetOwner();
    if (!IsValid(Owner) || !Owner->HasAuthority())
    {
        return;
    }

    UMHCombatComponent* CombatComponent = Owner->FindComponentByClass<UMHCombatComponent>();
    if (!IsValid(CombatComponent))
    {
        return;
    }

    ExecuteCombatNotify(CombatComponent);
}
