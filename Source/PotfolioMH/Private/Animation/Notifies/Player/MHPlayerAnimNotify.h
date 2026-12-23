#pragma once

#include "Animation/AnimNotifies/AnimNotify.h"
#include "MHPlayerAnimNotify.generated.h"

class AMHPlayerCharacter;

UCLASS(Abstract, Blueprintable)
class POTFOLIOMH_API UMHPlayerAnimNotify : public UAnimNotify
{
    GENERATED_BODY()

    // Notify lifecycle
public:
    virtual void Notify(
        USkeletalMeshComponent* MeshComp,
        UAnimSequenceBase* Animation,
        const FAnimNotifyEventReference& EventReference
    ) override final;

    // Player action
protected:
    virtual void ExecutePlayerNotify(AMHPlayerCharacter* Player) const
        PURE_VIRTUAL(UMHPlayerAnimNotify::ExecutePlayerNotify, );
};
