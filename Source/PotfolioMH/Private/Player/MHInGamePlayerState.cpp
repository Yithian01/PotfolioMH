#include "Player/MHInGamePlayerState.h"

bool AMHInGamePlayerState::SetServerEntryData(const FMHCharacterInGameData& Data)
{
    if (!HasAuthority() || !Data.CharacterId.IsValid() || ServerEntryData.IsSet())
    {
        return false;
    }

    ServerEntryData = Data;
    return true;
}

const FMHCharacterInGameData* AMHInGamePlayerState::GetServerEntryData() const
{
    if (!HasAuthority() || !ServerEntryData.IsSet())
    {
        return nullptr;
    }

    return &ServerEntryData.GetValue();
}

void AMHInGamePlayerState::ClearServerEntryData()
{
    if (HasAuthority())
    {
        ServerEntryData.Reset();
    }
}

void AMHInGamePlayerState::BeginPlay()
{
    Super::BeginPlay();
    GameplayComponentsReady.Broadcast();
}
