#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "WebApi/MHCharacterInGameData.h"
#include "MHCharacterEntrySubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMHSinglePlayerEntryCompleted, bool, bSuccess, FString, Message);

UCLASS(BlueprintType)
class POTFOLIOMH_API UMHCharacterEntrySubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

    // Runtime state
public:
    UPROPERTY(Transient, BlueprintReadOnly, Category = "Character Entry")
    FGuid SelectedCharacterId;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Character Entry")
    bool bEntryRequestPending = false;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Character Entry")
    FMHCharacterInGameData PendingInGameData;

    // Runtime state
private:
    uint64 RequestSerial = 0;

    // Lifecycle
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;

    virtual void Deinitialize() override;

    // Queries
public:
    UFUNCTION(BlueprintPure, Category = "Character Entry")
    bool HasPendingInGameData() const { return PendingInGameData.CharacterId.IsValid(); }

    // Operations
public:
    UFUNCTION(BlueprintCallable, Category = "Character Entry")
    void SetSelectedCharacterId(FGuid CharacterId);

    UFUNCTION(BlueprintCallable, Category = "Character Entry")
    void BeginSinglePlayerEntry();

    UFUNCTION(BlueprintCallable, Category = "Character Entry")
    void ResetEntryState();

    // Delegates
public:
    UPROPERTY(BlueprintAssignable, Category = "Character Entry")
    FMHSinglePlayerEntryCompleted OnSinglePlayerEntryCompleted;

    // Event handlers
private:
    UFUNCTION()
    void HandleLoginCompleted(bool bSuccess, FString Message);

    void HandleSinglePlayerEntryResult(FMHCharacterInGameData Data, FString Error, uint64 Serial);
};
