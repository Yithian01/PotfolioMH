#include "Player/MHInGamePlayerState.h"

#include "Data/Character/MHCharacterClass.h"
#include "Net/UnrealNetwork.h"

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

bool AMHInGamePlayerState::InitializeCharacterIdentity(const FMHCharacterInGameData& Data)
{
    if (!HasAuthority())
    {
        return false;
    }
    
    if (!Data.CharacterId.IsValid() ||
        Data.DisplayName.TrimStartAndEnd().IsEmpty())
    {
        return false;
    }

    const EMHCharacterClass NewCharacterClass = MHCharacterClass::FromString(Data.ClassKey);

    if (NewCharacterClass == EMHCharacterClass::None)
    {
        return false;
    }

    CharacterIdentity.DisplayName = Data.DisplayName;
    CharacterIdentity.CharacterClass = NewCharacterClass;

    NotifyCharacterIdentityChanged();

    ForceNetUpdate();

    return true;
}

void AMHInGamePlayerState::BeginPlay()
{
    Super::BeginPlay();
    GameplayComponentsReady.Broadcast();
}

void AMHInGamePlayerState::NotifyCharacterIdentityChanged()
{
    CharacterIdentityChanged.Broadcast();
}

void AMHInGamePlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(AMHInGamePlayerState, CharacterIdentity);
}

void AMHInGamePlayerState::OnRep_CharacterIdentity()
{
    NotifyCharacterIdentityChanged();
}
