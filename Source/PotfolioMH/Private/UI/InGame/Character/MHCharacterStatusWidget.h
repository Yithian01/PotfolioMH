#pragma once

#include "Blueprint/UserWidget.h"
#include "MHCharacterStatusWidget.generated.h"

class UButton;
class UProgressBar;
class UTextBlock;

class AMHInGamePlayerController;
class AMHInGamePlayerState;
class APawn;

class UMHGrowthComponent;
class UMHPlayerStatComponent;

enum class EMHPrimaryAttribute : uint8;


UCLASS(Abstract, Blueprintable)
class POTFOLIOMH_API UMHCharacterStatusWidget : public UUserWidget
{
    GENERATED_BODY()

    // Character identity
private:
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> CharacterName;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> ClassName;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Level;

    // Experience
private:
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Value_Experience;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UProgressBar> PB_Experience;

    // Resources
private:
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Value_Health;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UProgressBar> PB_Health;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Value_Mana;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UProgressBar> PB_Mana;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Value_Stamina;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UProgressBar> PB_Stamina;

    // Primary attributes
private:
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Value_Strength;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Value_Dexterity;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Value_Vitality;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Value_Intelligence;

    // Attribute allocation
private:
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> AvailablePoints;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_Strength;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_Dexterity;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_Vitality;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_Intelligence;

    // Combat stats
private:
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Value_PhysicalAttack;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Value_MagicAttack;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Value_PhysicalDefense;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Value_MagicDefense;

    // Speed stats
private:
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Value_AttackSpeed;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Value_MoveSpeed;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Value_CastSpeed;

    // Runtime references
private:
    TWeakObjectPtr<AMHInGamePlayerController> BoundController;

    TWeakObjectPtr<AMHInGamePlayerState> BoundPlayerState;

    TWeakObjectPtr<UMHGrowthComponent> BoundGrowth;

    TWeakObjectPtr<UMHPlayerStatComponent> BoundPlayerStat;

    // Lifecycle
protected:
    virtual void NativeOnInitialized() override;

    virtual void NativeConstruct() override;

    virtual void NativeDestruct() override;

    // Component bindings
private:
    void BindPlayerState();

    void BindGrowthComponent();

    void BindPlayerStatComponent(APawn* NewPawn);

    void UnbindPlayerState();

    void UnbindGrowthComponent();

    void UnbindPlayerStatComponent();

    void UnbindComponents();

    // Character identity UI updates
private:
    void RefreshCharacterIdentity();

    // Growth UI updates
private:
    void RefreshGrowth();

    void RefreshExperience();

    void RefreshPlayerLevel(int32 NewLevel);

    void RefreshAttributePoints(int32 Available);

    // Growth event handlers
private:
    void HandlePlayerLevelChanged(int32 PreviousLevel, int32 NewLevel);

    // Resource UI updates
private:
    void RefreshResources();

    void RefreshHealth(double Current, double Maximum);

    void RefreshMana(double Current, double Maximum);

    void RefreshStamina(double Current, double Maximum);

    // Resource display
private:
    void UpdateResourceDisplay(
        UTextBlock* ValueText,
        UProgressBar* ProgressBar,
        double Current,
        double Maximum
    );

    // Primary attribute UI updates
private:
    void RefreshPrimaryAttributes();

    // Primary attribute event handlers
private:
    UFUNCTION()
    void HandlePrimaryAttributesChanged(bool bNewPrimary);

    // Combat stat UI updates
private:
    void RefreshCombatStats();

    // Speed display
private:
    void RefreshSpeedStats();

    void RefreshAttackSpeed(double Multiplier);

    void RefreshMoveSpeed(double Multiplier);

    void RefreshCastSpeed(double Multiplier);

    void UpdateSpeedDisplay(UTextBlock* ValueText, double Multiplier);

    // Attribute allocation
private:
    void RequestAllocateAttribute(EMHPrimaryAttribute Attribute);

    // Attribute button handlers
private:
    UFUNCTION()
    void HandleStrengthClicked();

    UFUNCTION()
    void HandleDexterityClicked();

    UFUNCTION()
    void HandleVitalityClicked();

    UFUNCTION()
    void HandleIntelligenceClicked();

};
