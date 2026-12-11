#pragma once

#include "Blueprint/UserWidget.h"
#include "MHBloodScreenWidget.generated.h"

class UWidgetAnimation;

UCLASS()
class POTFOLIOMH_API UMHBloodScreenWidget : public UUserWidget
{
    GENERATED_BODY()

    // Designer animation
private:
    UPROPERTY(Transient, BlueprintReadOnly, Category = "Effects", meta = (BindWidgetAnim, AllowPrivateAccess = "true"))
    TObjectPtr<UWidgetAnimation> BloodEffect;

    // Hit effect timing
private:
    FTimerHandle StopHitEffectTimer;

    // Hit feedback
public:
    void PlayHitEffect();
};
