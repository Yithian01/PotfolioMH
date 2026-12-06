#pragma once

#include "CoreMinimal.h"
#include "MHCharacterClass.generated.h"

UENUM(BlueprintType)
enum class EMHCharacterClass : uint8
{
    None = 0,
    Warrior = 1,
    Rogue = 2,
    Mage = 3
};