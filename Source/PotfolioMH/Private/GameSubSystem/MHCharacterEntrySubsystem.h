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

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Character Entry")
    FGuid SelectedCharacterId;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Character Entry")
    bool bEntryRequestPending = false;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Character Entry")
    FMHCharacterInGameData PendingInGameData;

public:

    UPROPERTY(BlueprintAssignable, Category = "Character Entry")
    FMHSinglePlayerEntryCompleted OnSinglePlayerEntryCompleted;

public:

    UFUNCTION(BlueprintCallable, Category = "Character Entry")
    void SetSelectedCharacterId(FGuid CharacterId);

    UFUNCTION(BlueprintCallable, Category = "Character Entry")
    void BeginSinglePlayerEntry();

    UFUNCTION(BlueprintPure, Category = "Character Entry")
    bool HasPendingInGameData() const { return PendingInGameData.CharacterId.IsValid(); }

    UFUNCTION(BlueprintCallable, Category = "Character Entry")
    void ResetEntryState();

private:
    uint64 RequestSerial = 0;

    UFUNCTION()
    void HandleLoginCompleted(bool bSuccess, FString Message);

    void HandleSinglePlayerEntryResult(FMHCharacterInGameData Data, FString Error, uint64 Serial);
};
