#include "UI/InGame/Effect/MHBloodScreenWidget.h"
#include "Animation/WidgetAnimation.h"
#include "Engine/World.h"
#include "TimerManager.h"

void UMHBloodScreenWidget::PlayHitEffect()
{
    UWorld* World = GetWorld();
    if (!World || !BloodEffect)
    {
        return;
    }

    SetVisibility(ESlateVisibility::HitTestInvisible);
    PlayAnimation(BloodEffect);

    World->GetTimerManager().SetTimer(StopHitEffectTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
    {
        StopAnimation(BloodEffect);
    }), 1.0f, false);
}
