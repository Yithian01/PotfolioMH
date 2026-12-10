#pragma once

#include "Components/MHCombatStatComponent.h"
#include "WebApi/MHCharacterInGameData.h"
#include "MHPlayerStatComponent.generated.h"

USTRUCT()
struct FMHPlayerResource
{
    GENERATED_BODY()

    FMHPlayerResource() = default;
    explicit FMHPlayerResource(double Initial) : Current(Initial), Maximum(Initial) {}

    UPROPERTY()
    double Current = 0.0;

    UPROPERTY()
    double Maximum = 0.0;

    bool SetCurrent(double Value);
    bool SetMaximum(double Value);
};

UCLASS(Abstract, Blueprintable)
class POTFOLIOMH_API UMHPlayerStatComponent : public UMHCombatStatComponent
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats")
    void InitializePlayerStats();

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Stats|Offense")
    double AttackSpeed = 0.0;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Stats|Movement")
    double MoveSpeed = 400.0;

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Resources")
    void InitializeEntryResources(const FMHCharacterInGameData& CharacterData);

    UFUNCTION(BlueprintPure, Category = "Stats|Mana")
    double GetCurrentMana() const { return Mana.Current; }

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Mana")
    void SetCurrentMana(double Value);

    UFUNCTION(BlueprintPure, Category = "Stats|Mana")
    double GetMaxMana() const { return Mana.Maximum; }

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Mana")
    void SetMaxMana(double Value);

    UFUNCTION(BlueprintPure, Category = "Stats|Stamina")
    double GetCurrentStamina() const { return Stamina.Current; }

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Stamina")
    void SetCurrentStamina(double Value);

    UFUNCTION(BlueprintPure, Category = "Stats|Stamina")
    double GetMaxStamina() const { return Stamina.Maximum; }

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats|Stamina")
    void SetMaxStamina(double Value);

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
    UFUNCTION(BlueprintImplementableEvent, Category = "Stats|Mana")
    void ReceiveManaChanged();

    UFUNCTION(BlueprintImplementableEvent, Category = "Stats|Stamina")
    void ReceiveStaminaChanged();

private:
    bool bEntryResourcesApplied = false;

    UPROPERTY(ReplicatedUsing = OnRep_Mana)
    FMHPlayerResource Mana{120.0};

    UFUNCTION()
    void OnRep_Mana();

    UPROPERTY(ReplicatedUsing = OnRep_Stamina)
    FMHPlayerResource Stamina{100.0};

    UFUNCTION()
    void OnRep_Stamina();
};
