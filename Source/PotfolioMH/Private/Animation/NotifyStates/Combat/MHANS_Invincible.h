#pragma once

#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "MHANS_Invincible.generated.h"

UCLASS(Blueprintable, meta = (DisplayName = "MH Invincible"))
class POTFOLIOMH_API UMHANS_Invincible : public UAnimNotifyState
{
    GENERATED_BODY()

    // Notify lifecycle
public:
    virtual void NotifyBegin(
        USkeletalMeshComponent* MeshComp,
        UAnimSequenceBase* Animation,
        float TotalDuration,
        const FAnimNotifyEventReference& EventReference
    ) override;

    virtual void NotifyEnd(
        USkeletalMeshComponent* MeshComp,
        UAnimSequenceBase* Animation,
        const FAnimNotifyEventReference& EventReference
    ) override;

    // Invincibility
private:
    void SetCharacterInvincible(USkeletalMeshComponent* MeshComp, bool bNewInvincible) const;
};
