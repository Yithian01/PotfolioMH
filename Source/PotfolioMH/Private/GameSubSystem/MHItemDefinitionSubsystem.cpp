#include "GameSubSystem/MHItemDefinitionSubsystem.h"

#include "Data/Item/Core/MHItemDefinition.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogMHItemDefinitions, Log, All);

// Lifecycle
void UMHItemDefinitionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    LoadState = ELoadState::Loading;
    UAssetManager::CallOrRegister_OnCompletedInitialScan(FSimpleMulticastDelegate::FDelegate::CreateUObject(this, &ThisClass::LoadItemDefinitions));
}

void UMHItemDefinitionSubsystem::Deinitialize()
{
    LoadState = ELoadState::Inactive;
    DefinitionsLoaded.Clear();
    if (LoadHandle.IsValid())
    {
        LoadHandle->CancelHandle();
        LoadHandle.Reset();
    }
    PendingIds.Reset();
    ItemDefinitions.Reset();

    Super::Deinitialize();
}

// Queries
UMHItemDefinition* UMHItemDefinitionSubsystem::FindItemDefinition(FName ItemId) const
{
    if (!IsReady() || ItemId.IsNone())
    {
        return nullptr;
    }

    return ItemDefinitions.FindRef(ItemId).Get();
}

// Asset loading
void UMHItemDefinitionSubsystem::LoadItemDefinitions()
{
    if (LoadState != ELoadState::Loading)
    {
        return;
    }

    UAssetManager& Manager = UAssetManager::Get();
    const FPrimaryAssetType EquipmentType(TEXT("PDA_EquipmentDefinition_C"));
    Manager.GetPrimaryAssetIdList(EquipmentType, PendingIds);
    if (PendingIds.IsEmpty())
    {
        UE_LOG(LogMHItemDefinitions, Error, TEXT("No registered assets for %s"), *EquipmentType.ToString());
        FinishLoading(false);
        return;
    }

    // Keep the streaming request local to this game instance, including in multi-world PIE.
    FStreamableAsyncLoadParams Params;
    Params.TargetsToStream.Reserve(PendingIds.Num());
    for (const FPrimaryAssetId& Id : PendingIds)
    {
        const FSoftObjectPath Path = Manager.GetPrimaryAssetPath(Id);
        if (!Path.IsValid())
        {
            UE_LOG(LogMHItemDefinitions, Error, TEXT("Invalid asset path for %s"), *Id.ToString());
            FinishLoading(false);
            return;
        }
        Params.TargetsToStream.Add(Path);
    }

    Params.OnComplete.BindUObject(this, &ThisClass::HandleLoadCompleted);
    Params.OnCancel.BindUObject(this, &ThisClass::HandleLoadCanceled);
    LoadHandle = Manager.GetStreamableManager().RequestAsyncLoad(MoveTemp(Params));
    if (!LoadHandle.IsValid())
    {
        UE_LOG(LogMHItemDefinitions, Error, TEXT("Could not start loading item definitions"));
        FinishLoading(false);
    }
}

bool UMHItemDefinitionSubsystem::RegisterItemDefinition(const FPrimaryAssetId& AssetId)
{
    UMHItemDefinition* Definition = UAssetManager::Get().GetPrimaryAssetObject<UMHItemDefinition>(AssetId);
    if (!IsValid(Definition) || Definition->ItemId.IsNone())
    {
        UE_LOG(LogMHItemDefinitions, Error, TEXT("Missing definition or ItemId for %s"), *AssetId.ToString());
        return false;
    }

    const FName ItemId = Definition->ItemId;
    if (const auto* Existing = ItemDefinitions.Find(ItemId))
    {
        UE_LOG(LogMHItemDefinitions, Error, TEXT("Duplicate ItemId %s in %s and %s"),
            *ItemId.ToString(), *Existing->Get()->GetPathName(), *Definition->GetPathName());
        return false;
    }

    ItemDefinitions.Add(ItemId, Definition);
    return true;
}

void UMHItemDefinitionSubsystem::FinishLoading(bool bSuccess)
{
    PendingIds.Reset();
    LoadHandle.Reset();
    if (bSuccess)
    {
        LoadState = ELoadState::Ready;
        UE_LOG(LogMHItemDefinitions, Log, TEXT("Registered %d item definitions"), ItemDefinitions.Num());
    }
    else
    {
        ItemDefinitions.Reset();
        LoadState = ELoadState::Failed;
    }

    DefinitionsLoaded.Broadcast(bSuccess);
}

// Streaming callbacks
void UMHItemDefinitionSubsystem::HandleLoadCompleted(TSharedPtr<FStreamableHandle> Handle)
{
    if (LoadState != ELoadState::Loading || Handle != LoadHandle)
    {
        return;
    }

    ItemDefinitions.Reserve(PendingIds.Num());
    for (const FPrimaryAssetId& Id : PendingIds)
    {
        if (!RegisterItemDefinition(Id))
        {
            FinishLoading(false);
            return;
        }
    }
    FinishLoading(true);
}

void UMHItemDefinitionSubsystem::HandleLoadCanceled(TSharedPtr<FStreamableHandle> Handle)
{
    if (LoadState == ELoadState::Loading && Handle == LoadHandle)
    {
        UE_LOG(LogMHItemDefinitions, Warning, TEXT("Item definition loading canceled"));
        FinishLoading(false);
    }
}
