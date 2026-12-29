#pragma once

#include "GameFramework/PlayerState.h"
#include "Data/Character/MHPrimaryAttribute.h"
#include "Data/Character/MHCharacterIdentity.h"
#include "WebApi/MHCharacterInGameData.h"
#include "MHInGamePlayerState.generated.h"

UCLASS(Blueprintable)
class POTFOLIOMH_API AMHInGamePlayerState : public APlayerState
{
    GENERATED_BODY()

    // Server-only entry snapshot
private:
    TOptional<FMHCharacterInGameData> ServerEntryData;

    // Character identity
private:
    UPROPERTY(ReplicatedUsing = OnRep_CharacterIdentity)
    FMHCharacterIdentity CharacterIdentity;

    // Entry data supplied by the authenticated server session before possession
public:
    bool SetServerEntryData(const FMHCharacterInGameData& Data);

    const FMHCharacterInGameData* GetServerEntryData() const;

    void ClearServerEntryData();

    // Character identity initialization
public:
    bool InitializeCharacterIdentity(const FMHCharacterInGameData& Data);

    // Character identity queries
public:
    const FMHCharacterIdentity& GetCharacterIdentity() const
    {
        return CharacterIdentity;
    }

    // Delegate types
public:
    DECLARE_EVENT(AMHInGamePlayerState, FGameplayComponentsReady);

    DECLARE_EVENT(AMHInGamePlayerState, FCharacterIdentityChanged);

    // Lifecycle
protected:
    virtual void BeginPlay() override;

    // Delegates accessors
public:
    FGameplayComponentsReady& OnGameplayComponentsReady() { return GameplayComponentsReady; }

    FCharacterIdentityChanged& OnCharacterIdentityChanged() { return CharacterIdentityChanged; }

    // Delegates instances
private:
    FGameplayComponentsReady GameplayComponentsReady;

    FCharacterIdentityChanged CharacterIdentityChanged;

    // Blueprint events
public:
    UFUNCTION(BlueprintImplementableEvent, BlueprintAuthorityOnly, Category = "Growth")
    void GrantKillExperience(int32 Amount);

    UFUNCTION(BlueprintImplementableEvent, BlueprintPure, Category = "Growth")
    FMHPrimaryAttributeValues GetGrowthInvestments() const;

    // Character identity notifications
private:
    void NotifyCharacterIdentityChanged();

    // Replication
public:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    // Replication callbacks
private:
    UFUNCTION()
    void OnRep_CharacterIdentity();

};
