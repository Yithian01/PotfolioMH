#pragma once

#include "Animation/AnimNotifies/AnimNotify.h"
#include "MHCombatAnimNotify.generated.h"

class UMHCombatComponent;

UCLASS(Abstract, Blueprintable)
class POTFOLIOMH_API UMHCombatAnimNotify : public UAnimNotify
{
    GENERATED_BODY()

    // Notify lifecycle
public:
    virtual void Notify(
        USkeletalMeshComponent* MeshComp,
        UAnimSequenceBase* Animation,
        const FAnimNotifyEventReference& EventReference
    ) override final;

    // Combat action
protected:
    virtual void ExecuteCombatNotify(UMHCombatComponent* CombatComponent) const
        PURE_VIRTUAL(UMHCombatAnimNotify::ExecuteCombatNotify, );
};
