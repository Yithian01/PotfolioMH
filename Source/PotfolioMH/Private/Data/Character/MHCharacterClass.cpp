#include "Data/Character/MHCharacterClass.h"

// Server key conversion
EMHCharacterClass MHCharacterClass::FromString(const FString& ClassKey)
{
    if (ClassKey.Equals(TEXT("warrior"), ESearchCase::IgnoreCase))
    {
        return EMHCharacterClass::Warrior;
    }

    // Existing server records use "rouge".
    if (ClassKey.Equals(TEXT("rouge"), ESearchCase::IgnoreCase) ||
        ClassKey.Equals(TEXT("rogue"), ESearchCase::IgnoreCase))
    {
        return EMHCharacterClass::Rogue;
    }

    if (ClassKey.Equals(TEXT("mage"), ESearchCase::IgnoreCase))
    {
        return EMHCharacterClass::Mage;
    }

    return EMHCharacterClass::None;
}

FString MHCharacterClass::ToString(EMHCharacterClass CharacterClass)
{
    switch (CharacterClass)
    {
    case EMHCharacterClass::Warrior:
        return TEXT("warrior");

    case EMHCharacterClass::Rogue:
        return TEXT("rouge");

    case EMHCharacterClass::Mage:
        return TEXT("mage");

    default:
        return FString();
    }
}

// Display text
FText MHCharacterClass::ToDisplayText(EMHCharacterClass CharacterClass)
{
    switch (CharacterClass)
    {
    case EMHCharacterClass::Warrior:
        return NSLOCTEXT("CharacterClass", "Warrior", "전사");

    case EMHCharacterClass::Rogue:
        return NSLOCTEXT("CharacterClass", "Rogue", "도적");

    case EMHCharacterClass::Mage:
        return NSLOCTEXT("CharacterClass", "Mage", "마법사");

    default:
        return NSLOCTEXT("CharacterClass", "None", "미지정");
    }
}
