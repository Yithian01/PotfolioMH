#include "Player/MHInGamePlayerState.h"

void AMHInGamePlayerState::BeginPlay()
{
    Super::BeginPlay();
    GameplayComponentsReady.Broadcast();
}
