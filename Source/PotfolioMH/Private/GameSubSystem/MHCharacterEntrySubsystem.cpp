#include "GameSubSystem/MHCharacterEntrySubsystem.h"
#include "GameSubSystem/MHWebApiSubsystem.h"
#include "Engine/GameInstance.h"
#include "Subsystems/SubsystemCollection.h"

void UMHCharacterEntrySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    auto* WebApi = Collection.InitializeDependency<UMHWebApiSubsystem>();
    WebApi->OnLoginCompleted.AddDynamic(this, &ThisClass::HandleLoginCompleted);
}

void UMHCharacterEntrySubsystem::Deinitialize()
{
    if (auto* WebApi = GetGameInstance()->GetSubsystem<UMHWebApiSubsystem>())
        WebApi->OnLoginCompleted.RemoveDynamic(this, &ThisClass::HandleLoginCompleted);

    Super::Deinitialize();
}

void UMHCharacterEntrySubsystem::SetSelectedCharacterId(FGuid CharacterId)
{
    if (SelectedCharacterId != CharacterId)
    {
        ResetEntryState();
        SelectedCharacterId = CharacterId;
    }
}

void UMHCharacterEntrySubsystem::BeginSinglePlayerEntry()
{
    if (bEntryRequestPending)
        return;

    ResetEntryState();
    if (!SelectedCharacterId.IsValid())
    {
        OnSinglePlayerEntryCompleted.Broadcast(false, TEXT("캐릭터를 선택해 주세요."));
        return;
    }

    bEntryRequestPending = true;
    auto* WebApi = GetGameInstance()->GetSubsystem<UMHWebApiSubsystem>();
    WebApi->GetCharacterInGameData(SelectedCharacterId,
        FMHEntryResponse::CreateUObject(this, &ThisClass::HandleSinglePlayerEntryResult, RequestSerial));
}

void UMHCharacterEntrySubsystem::ResetEntryState()
{
    ++RequestSerial;
    bEntryRequestPending = false;
    PendingInGameData = {};
}

void UMHCharacterEntrySubsystem::HandleLoginCompleted(bool bSuccess, FString Message)
{
    if (bSuccess)
        SetSelectedCharacterId(FGuid());
}

void UMHCharacterEntrySubsystem::HandleSinglePlayerEntryResult(FMHCharacterInGameData Data, FString Error, uint64 Serial)
{
    if (!bEntryRequestPending || Serial != RequestSerial)
        return;

    bEntryRequestPending = false;
    if (Error.IsEmpty() && Data.CharacterId != SelectedCharacterId)
        Error = TEXT("선택한 캐릭터와 응답이 일치하지 않습니다.");
    if (Error.IsEmpty())
        PendingInGameData = MoveTemp(Data);
    OnSinglePlayerEntryCompleted.Broadcast(Error.IsEmpty(), Error);
}
