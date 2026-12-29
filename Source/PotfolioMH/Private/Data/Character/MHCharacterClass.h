#pragma once

#include "CoreMinimal.h"
#include "MHCharacterClass.generated.h"

UENUM(BlueprintType)
enum class EMHCharacterClass : uint8
{
    None = 0 UMETA(DisplayName = "None"),
    Warrior = 1 UMETA(DisplayName = "Warrior"),
    Rogue = 2 UMETA(DisplayName = "Rogue"),
    Mage = 3 UMETA(DisplayName = "Mage")
};

namespace MHCharacterClass
{
    // Server key conversion
    POTFOLIOMH_API EMHCharacterClass FromString(const FString& ClassKey);

    POTFOLIOMH_API FString ToString(EMHCharacterClass CharacterClass);

    // Display text
    POTFOLIOMH_API FText ToDisplayText(EMHCharacterClass CharacterClass);
}