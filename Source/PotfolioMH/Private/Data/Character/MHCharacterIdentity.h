#pragma once

#include "CoreMinimal.h"
#include "Data/Character/MHCharacterClass.h"
#include "MHCharacterIdentity.generated.h"

// Public character information shared with other players.
USTRUCT(BlueprintType)
struct POTFOLIOMH_API FMHCharacterIdentity
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Character|Identity")
    FString DisplayName;

    UPROPERTY(BlueprintReadOnly, Category = "Character|Identity")
    EMHCharacterClass CharacterClass = EMHCharacterClass::None;
};
