#include "Player/MHInGamePlayerController.h"
#include "UI/InGame/Effect/MHBloodScreenWidget.h"

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/Growth/MHGrowthComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Player/MHInGamePlayerState.h"

void AMHInGamePlayerController::BeginPlay()
{
    Super::BeginPlay();

    if (IsLocalController())
    {
        if (ULocalPlayer* LocalPlayer = Cast<ULocalPlayer>(Player))
        {
            if (UEnhancedInputLocalPlayerSubsystem* InputSystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
            {
                if (InputMapping)
                {
                    InputSystem->AddMappingContext(InputMapping, 0);
                }
            }
        }

        GetOrCreateInGameWidget(EMHInGameUIType::InGameMain);
        UpdateLocalInputMode();
    }
    ObservePlayerState();
}

void AMHInGamePlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    for (const auto& Pair : CreatedWidgets)
    {
        if (IsValid(Pair.Value))
        {
            Pair.Value->RemoveFromParent();
        }
    }
    ActivePanel = nullptr;

    CreatedWidgets.Empty();

    Super::EndPlay(EndPlayReason);
}

void AMHInGamePlayerController::InitPlayerState()
{
    Super::InitPlayerState();

    ObservePlayerState();
}

void AMHInGamePlayerController::CleanupPlayerState()
{
    Super::CleanupPlayerState();
  
    ObservePlayerState();
}

UMHGrowthComponent* AMHInGamePlayerController::GetReadyGrowth() const
{
    const auto* State = GetPlayerState<AMHInGamePlayerState>();

    if (!State)
    {
        return nullptr;
    }

    UMHGrowthComponent* Growth = State->FindComponentByClass<UMHGrowthComponent>();

    if (Growth && Growth->HasBegunPlay())
    {
        return Growth;
    }
    return nullptr;
}

void AMHInGamePlayerController::RequestInGameUI(EMHInGameUIType UIType)
{
    UUserWidget* Widget = GetOrCreateInGameWidget(UIType);
    if (!Widget)
    {
        return;
    }

    if (UIType == EMHInGameUIType::InGameMain || UIType == EMHInGameUIType::BloodScreen)
    {
        // Overlays keep their own hit-test settings and never take panel focus.
        if (!Widget->IsVisible())
        {
            Widget->SetVisibility(ESlateVisibility::HitTestInvisible);
        }

        return;
    }

    if (Widget == ActivePanel)
    {
        CloseActivePanel();

        return;
    }

    HideActivePanel();

    ActivePanel = Widget;

    Widget->SetVisibility(ESlateVisibility::Visible);

    UpdateLocalInputMode();
}

void AMHInGamePlayerController::CloseActivePanel()
{
    if (!IsLocalController() || !IsValid(ActivePanel))
    {
        return;
    }

    HideActivePanel();

    UpdateLocalInputMode();
}

UUserWidget* AMHInGamePlayerController::GetOrCreateInGameWidget(EMHInGameUIType UIType)
{
    if (!IsLocalController() || !GetLocalPlayer())
    {
        return nullptr;
    }

    if (UUserWidget* Existing = CreatedWidgets.FindRef(UIType); IsValid(Existing))
    {
        return Existing;
    }

    const TSubclassOf<UUserWidget> WidgetClass = ResolveWidgetClass(UIType);
    if (!WidgetClass)
    {
        return nullptr;
    }

    UUserWidget* Widget = CreateWidget<UUserWidget>(this, WidgetClass);
    if (Widget)
    {
        CreatedWidgets.Add(UIType, Widget);
        Widget->AddToViewport();
    }
    return Widget;
}

TSubclassOf<UUserWidget> AMHInGamePlayerController::ResolveWidgetClass(EMHInGameUIType UIType) const
{
    switch (UIType)
    {
        case EMHInGameUIType::InGameMain: return InGameMainWidgetClass;
        case EMHInGameUIType::Inventory: return InventoryWidgetClass;
        case EMHInGameUIType::CharacterStatus: return CharacterStatusWidgetClass;
        case EMHInGameUIType::BloodScreen: return BloodScreenWidgetClass;
        default: return nullptr;
    }
}

void AMHInGamePlayerController::HideActivePanel()
{
    if (IsValid(ActivePanel))
    {
        ActivePanel->SetVisibility(ESlateVisibility::Collapsed);
        UWidgetBlueprintLibrary::CancelDragDrop();
    }
    ActivePanel = nullptr;
}

void AMHInGamePlayerController::UpdateLocalInputMode()
{
    bShowMouseCursor = IsValid(ActivePanel);
    if (bShowMouseCursor)
    {
        UWidgetBlueprintLibrary::SetInputMode_GameAndUIEx(this, nullptr, EMouseLockMode::DoNotLock, false);
    }
    else
    {
        UWidgetBlueprintLibrary::SetInputMode_GameOnly(this);
    }
}

void AMHInGamePlayerController::ObservePlayerState()
{
    if (!IsLocalController())
    {
        return;
    }

    auto* State = GetPlayerState<AMHInGamePlayerState>();
    if (ObservedState.IsValid())
    {
        ObservedState->OnGameplayComponentsReady().RemoveAll(this);
    }

    ObservedState = State;
    if (State)
    {
        State->OnGameplayComponentsReady().AddUObject(this, &ThisClass::NotifyGrowthChanged);
    }

    NotifyGrowthChanged();
}

void AMHInGamePlayerController::NotifyGrowthChanged()
{
    LocalGrowthChanged.Broadcast();
}

void AMHInGamePlayerController::OnRep_PlayerState()
{
    Super::OnRep_PlayerState();

    ObservePlayerState();
}

void AMHInGamePlayerController::S2C_ShowBloodScreen_Implementation()
{
    CloseActivePanel();

    UUserWidget* Widget = GetOrCreateInGameWidget(EMHInGameUIType::BloodScreen);
    if (UMHBloodScreenWidget* BloodScreen = Cast<UMHBloodScreenWidget>(Widget))
    {
        BloodScreen->PlayHitEffect();
    }
}
