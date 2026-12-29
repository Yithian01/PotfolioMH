#include "UI/MHInGameHUDWidget.h"

#include "Components/Growth/MHGrowthComponent.h"
#include "Player/MHInGamePlayerController.h"
#include "UI/InGame/Character/MHCharacterStatusWidget.h"

void UMHInGameHUDWidget::NativeConstruct()
{
    Super::NativeConstruct();

    if (BoundController.IsValid())
        BoundController->OnLocalGrowthChanged().RemoveAll(this);
    BoundController = Cast<AMHInGamePlayerController>(GetOwningPlayer());
    if (BoundController.IsValid() && BoundController->IsLocalController())
        BoundController->OnLocalGrowthChanged().AddUObject(this, &ThisClass::BindGrowth);

    BindGrowth();
}

void UMHInGameHUDWidget::NativeDestruct()
{
    if (BoundController.IsValid())
        BoundController->OnLocalGrowthChanged().RemoveAll(this);
    BoundController.Reset();
    if (BoundGrowth.IsValid())
        BoundGrowth->OnExperienceChanged().RemoveAll(this);
    BoundGrowth.Reset();
    Super::NativeDestruct();
}

void UMHInGameHUDWidget::BindGrowth()
{
    UMHGrowthComponent* Growth = nullptr;
    if (BoundController.IsValid() && BoundController->IsLocalController())
    {
        Growth = BoundController->GetReadyGrowth();
    }
    if (BoundGrowth.Get() != Growth)
    {
        if (BoundGrowth.IsValid())
            BoundGrowth->OnExperienceChanged().RemoveAll(this);
        BoundGrowth = Growth;
        if (Growth)
            Growth->OnExperienceChanged().AddUObject(this, &ThisClass::RefreshExperience);
    }
    RefreshExperience();
}

void UMHInGameHUDWidget::RefreshExperience()
{
    if (!BoundGrowth.IsValid())
        return;
    int32 Level;
    int64 Current;
    int64 Required;
    bool bMax;
    BoundGrowth->GetExperienceProgress(Level, Current, Required, bMax);
    PresentExperienceProgress(Current, Required);
}
