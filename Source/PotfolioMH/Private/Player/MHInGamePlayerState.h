#pragma once

#include "GameFramework/PlayerState.h"
#include "Data/Character/MHPrimaryAttribute.h"
#include "MHInGamePlayerState.generated.h"

UCLASS(Blueprintable)
class POTFOLIOMH_API AMHInGamePlayerState : public APlayerState
{
    GENERATED_BODY()

    // Delegate types
public:
    DECLARE_EVENT(AMHInGamePlayerState, FGameplayComponentsReady);

    // Lifecycle
protected:
    virtual void BeginPlay() override;

    // Delegates
public:
    FGameplayComponentsReady& OnGameplayComponentsReady() { return GameplayComponentsReady; }

    // Delegates
private:
    FGameplayComponentsReady GameplayComponentsReady;

    // Blueprint events
public:
    UFUNCTION(BlueprintImplementableEvent, BlueprintAuthorityOnly, Category = "Growth")
    void GrantKillExperience(int32 Amount);

    UFUNCTION(BlueprintImplementableEvent, BlueprintPure, Category = "Growth")
    FMHPrimaryAttributeValues GetGrowthInvestments() const;
};
