#pragma once

#include "GameFramework/PlayerController.h"
#include "MHInGamePlayerController.generated.h"

class UInputMappingContext;
class AMHInGamePlayerState;
class UMHGrowthComponent;
class UUserWidget;

UENUM(BlueprintType)
enum class EMHInGameUIType : uint8
{
    InGameMain,
    Inventory,
    CharacterStatus,
    BloodScreen
};

UCLASS(Blueprintable)
class POTFOLIOMH_API AMHInGamePlayerController : public APlayerController
{
    GENERATED_BODY()

    // Delegate types
public:
    DECLARE_EVENT(AMHInGamePlayerController, FLocalGrowthChanged);

    // Widget classes
protected:
    UPROPERTY(EditDefaultsOnly, Category = "UI|Classes")
    TSubclassOf<UUserWidget> InGameMainWidgetClass;

    UPROPERTY(EditDefaultsOnly, Category = "UI|Classes")
    TSubclassOf<UUserWidget> InventoryWidgetClass;

    UPROPERTY(EditDefaultsOnly, Category = "UI|Classes")
    TSubclassOf<UUserWidget> CharacterStatusWidgetClass;

    UPROPERTY(EditDefaultsOnly, Category = "UI|Classes")
    TSubclassOf<UUserWidget> BloodScreenWidgetClass;

    // Runtime state
public:
    UPROPERTY(EditAnywhere, Category = "Input")
    TObjectPtr<UInputMappingContext> InputMapping;

private:
    TWeakObjectPtr<AMHInGamePlayerState> ObservedState;

    UPROPERTY(Transient)
    TMap<EMHInGameUIType, TObjectPtr<UUserWidget>> CreatedWidgets;

    UPROPERTY(Transient)
    TObjectPtr<UUserWidget> ActivePanel;

    // Lifecycle
protected:
    virtual void BeginPlay() override;

    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    virtual void InitPlayerState() override;

    virtual void CleanupPlayerState() override;

    // Queries
public:
    UMHGrowthComponent* GetReadyGrowth() const;

    // UI requests
public:
    UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "UI")
    void RequestInGameUI(EMHInGameUIType UIType);

    UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "UI")
    void CloseActivePanel();

    UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "UI")
    UUserWidget* GetOrCreateInGameWidget(EMHInGameUIType UIType);

    // Delegates
public:
    FLocalGrowthChanged& OnLocalGrowthChanged() { return LocalGrowthChanged; }

    // Delegates
private:
    FLocalGrowthChanged LocalGrowthChanged;

    // Internal updates
private:
    TSubclassOf<UUserWidget> ResolveWidgetClass(EMHInGameUIType UIType) const;

    void HideActivePanel();

    void UpdateLocalInputMode();

    void ObservePlayerState();

    void NotifyGrowthChanged();

    // Replication callbacks
protected:
    virtual void OnRep_PlayerState() override;

    // RPC
public:
    UFUNCTION(Client, Reliable)
    void S2C_ShowBloodScreen();
    void S2C_ShowBloodScreen_Implementation();
};