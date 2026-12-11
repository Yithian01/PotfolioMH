#pragma once

#include "Blueprint/UserWidget.h"
#include "MHInGameHUDWidget.generated.h"

class AMHInGamePlayerController;
class UMHGrowthComponent;

UCLASS(Abstract, Blueprintable)
class POTFOLIOMH_API UMHInGameHUDWidget : public UUserWidget
{
    GENERATED_BODY()

    // Runtime state
private:
    TWeakObjectPtr<AMHInGamePlayerController> BoundController;

    TWeakObjectPtr<UMHGrowthComponent> BoundGrowth;

    // Lifecycle
protected:
    virtual void NativeConstruct() override;

    virtual void NativeDestruct() override;

    // Internal updates
private:
    void BindGrowth();

    void RefreshExperience();

    // Blueprint events
protected:
    UFUNCTION(BlueprintImplementableEvent, Category = "HUD|Experience")
    void PresentExperienceProgress(int64 CurrentExp, int64 MaxExp);
};
