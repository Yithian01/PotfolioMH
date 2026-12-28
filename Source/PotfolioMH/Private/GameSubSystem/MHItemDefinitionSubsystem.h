#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UObject/PrimaryAssetId.h"
#include "MHItemDefinitionSubsystem.generated.h"

class UMHItemDefinition;
struct FStreamableHandle;

UCLASS(BlueprintType)
class POTFOLIOMH_API UMHItemDefinitionSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

    // Item definition cache
private:
    UPROPERTY(Transient)
    TMap<FName, TObjectPtr<UMHItemDefinition>> ItemDefinitions;

    // Loading state
private:
    enum class ELoadState : uint8
    {
        Inactive,
        Loading,
        Ready,
        Failed
    };

    ELoadState LoadState = ELoadState::Inactive;
    TSharedPtr<FStreamableHandle> LoadHandle;
    TArray<FPrimaryAssetId> PendingIds;

    // Lifecycle
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    // Queries
public:
    UFUNCTION(BlueprintPure, Category = "Item|Definition")
    bool IsReady() const { return LoadState == ELoadState::Ready; }

    UFUNCTION(BlueprintPure, Category = "Item|Definition")
    bool HasLoadFailed() const { return LoadState == ELoadState::Failed; }

    UFUNCTION(BlueprintPure, Category = "Item|Definition")
    UMHItemDefinition* FindItemDefinition(FName ItemId) const;

    // Loading notifications
public:
    DECLARE_EVENT_OneParam(UMHItemDefinitionSubsystem, FDefinitionsLoaded, bool);
    FDefinitionsLoaded& OnDefinitionsLoaded() { return DefinitionsLoaded; }

    // Event storage
private:
    FDefinitionsLoaded DefinitionsLoaded;

    // Asset loading
private:
    void LoadItemDefinitions();
    bool RegisterItemDefinition(const FPrimaryAssetId& AssetId);
    void FinishLoading(bool bSuccess);

    // Streaming callbacks
private:
    void HandleLoadCompleted(TSharedPtr<FStreamableHandle> Handle);
    void HandleLoadCanceled(TSharedPtr<FStreamableHandle> Handle);
};
