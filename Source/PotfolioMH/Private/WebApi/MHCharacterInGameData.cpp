#include "WebApi/MHCharacterInGameData.h"
#include "Serialization/JsonSerializer.h"
#include "Data/Item/Stat/MHItemStatType.h"

namespace
{
bool ReadKey(const FJsonObject& Object, const TCHAR* Name, FString& Out)
{
    return Object.HasTypedField<EJson::String>(Name) && Object.TryGetStringField(Name, Out) && !Out.IsEmpty();
}

bool ReadGuid(const FJsonObject& Object, const TCHAR* Name, FGuid& Out)
{
    FString Text;
    return ReadKey(Object, Name, Text) && FGuid::Parse(Text, Out) && Out.IsValid();
}

template<typename T>
bool ReadNumber(const FJsonObject& Object, const TCHAR* Name, T& Out)
{
    return Object.HasTypedField<EJson::Number>(Name) && Object.TryGetNumberField(Name, Out);
}

bool ReadResource(const FJsonObject& Object, const TCHAR* Name, FMHEntryResource& Out)
{
    if (Object.HasTypedField<EJson::Null>(Name))
        return true;
    Out.bHasSavedValue = ReadNumber(Object, Name, Out.Value);
    return Out.bHasSavedValue && FMath::IsFinite(Out.Value) && Out.Value >= 0;
}

template<typename T>
bool ReadArray(const FJsonObject& Object, const TCHAR* Name, TArray<T>& Out, bool (*Read)(const FJsonObject&, T&))
{
    const TArray<TSharedPtr<FJsonValue>>* Array = nullptr;
    if (!Object.TryGetArrayField(Name, Array))
        return false;
    Out.Reserve(Array->Num());
    for (const auto& Value : *Array)
    {
        const TSharedPtr<FJsonObject>* Element = nullptr;
        if (!Value || !Value->TryGetObject(Element) || !Read(**Element, Out.AddDefaulted_GetRef()))
            return false;
    }
    return true;
}

bool ReadModifier(const FJsonObject& Object, FMHEntryModifier& Out)
{
    if (!ReadKey(Object, TEXT("statKey"), Out.StatKey))
        return false;

    // Older server snapshots use the original, unqualified physical stat keys.
    if (Out.StatKey == TEXT("AttackPower"))
        Out.StatKey = StaticEnum<EMHItemStatType>()->GetNameStringByValue(static_cast<int64>(EMHItemStatType::PhysicalAttackPower));
    else if (Out.StatKey == TEXT("DefensePower"))
        Out.StatKey = StaticEnum<EMHItemStatType>()->GetNameStringByValue(static_cast<int64>(EMHItemStatType::PhysicalDefensePower));

    return ReadKey(Object, TEXT("operationKey"), Out.OperationKey)
        && ReadNumber(Object, TEXT("statValue"), Out.StatValue) && FMath::IsFinite(Out.StatValue);
}

bool ReadAffix(const FJsonObject& Object, FMHEntryAffix& Out)
{
    return ReadKey(Object, TEXT("affixRowKey"), Out.AffixRowKey)
        && ReadArray(Object, TEXT("modifiers"), Out.Modifiers, ReadModifier);
}

bool ReadItem(const FJsonObject& Object, FMHEntryItem& Out)
{
    if (!ReadGuid(Object, TEXT("itemUid"), Out.ItemUid) || !ReadKey(Object, TEXT("definitionKey"), Out.DefinitionKey)
        || !ReadNumber(Object, TEXT("quantity"), Out.Quantity) || Out.Quantity <= 0
        || !ReadNumber(Object, TEXT("itemLevel"), Out.ItemLevel) || Out.ItemLevel < 0
        || !ReadKey(Object, TEXT("qualityKey"), Out.QualityKey) || !ReadKey(Object, TEXT("location"), Out.Location)
        || !ReadArray(Object, TEXT("rolledAffixes"), Out.RolledAffixes, ReadAffix))
        return false;
    if (Out.Location == TEXT("equipped"))
        return ReadKey(Object, TEXT("slotKey"), Out.SlotKey)
            && Object.HasTypedField<EJson::Null>(TEXT("gridX")) && Object.HasTypedField<EJson::Null>(TEXT("gridY"));
    return Out.Location == TEXT("bag") && Object.HasTypedField<EJson::Null>(TEXT("slotKey"))
        && ReadNumber(Object, TEXT("gridX"), Out.GridX) && Out.GridX >= 0
        && ReadNumber(Object, TEXT("gridY"), Out.GridY) && Out.GridY >= 0;
}
}

bool FMHCharacterInGameData::Parse(const FString& Body, FMHCharacterInGameData& Out)
{
    TSharedPtr<FJsonObject> Root;
    // Keep the original number tokens so 64-bit XP never passes through a double.
    if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Body), Root, FJsonSerializer::EFlags::StoreNumbersAsStrings) || !Root)
        return false;

    FMHCharacterInGameData Data;
    const TSharedPtr<FJsonObject>* Stats = nullptr;
    const TSharedPtr<FJsonObject>* ResourcesObject = nullptr;
    if (!ReadGuid(*Root, TEXT("characterId"), Data.CharacterId) || !ReadKey(*Root, TEXT("displayName"), Data.DisplayName)
        || !ReadKey(*Root, TEXT("classKey"), Data.ClassKey) || !ReadNumber(*Root, TEXT("level"), Data.Level) || Data.Level < 1
        || !ReadNumber(*Root, TEXT("totalExperience"), Data.TotalExperience) || Data.TotalExperience < 0
        || !Root->TryGetObjectField(TEXT("investedAttributes"), Stats) || !Root->TryGetObjectField(TEXT("resources"), ResourcesObject))
        return false;

    auto& A = Data.InvestedAttributes;
    if (!ReadNumber(**Stats, TEXT("strength"), A.Strength) || A.Strength < 0
        || !ReadNumber(**Stats, TEXT("dexterity"), A.Dexterity) || A.Dexterity < 0
        || !ReadNumber(**Stats, TEXT("vitality"), A.Vitality) || A.Vitality < 0
        || !ReadNumber(**Stats, TEXT("intelligence"), A.Intelligence) || A.Intelligence < 0
        || !ReadResource(**ResourcesObject, TEXT("currentHp"), Data.Resources.CurrentHp)
        || !ReadResource(**ResourcesObject, TEXT("currentMana"), Data.Resources.CurrentMana)
        || !ReadResource(**ResourcesObject, TEXT("currentStamina"), Data.Resources.CurrentStamina)
        || !ReadArray(*Root, TEXT("items"), Data.Items, ReadItem))
        return false;

    Out = MoveTemp(Data);
    return true;
}
