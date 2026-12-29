#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Data/Item/Stat/MHItemStatType.h"
#include "WebApi/MHCharacterInGameData.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMHItemStatKeyTest, "PotfolioMH.Items.StatKeyCompatibility",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMHItemStatKeyTest::RunTest(const FString& Parameters)
{
    const UEnum* StatEnum = StaticEnum<EMHItemStatType>();
    TestEqual(TEXT("Serialized attack enum value"), StatEnum->GetValueByNameString(TEXT("EMHItemStatType::AttackPower")), int64(1));
    TestEqual(TEXT("Serialized defense enum value"), StatEnum->GetValueByNameString(TEXT("EMHItemStatType::DefensePower")), int64(2));

    const TCHAR* Snapshot = TEXT(R"({
        "characterId":"00000001-0000-0000-0000-000000000001","displayName":"Test","classKey":"test",
        "level":1,"totalExperience":0,"investedAttributes":{"strength":0,"dexterity":0,"vitality":0,"intelligence":0},
        "resources":{"currentHp":null,"currentMana":null,"currentStamina":null},
        "items":[{"itemUid":"00000001-0000-0000-0000-000000000002","definitionKey":"Sword","quantity":1,
        "itemLevel":1,"qualityKey":"Normal","location":"equipped","slotKey":"right_weapon","gridX":null,"gridY":null,
        "rolledAffixes":[{"affixRowKey":"Test","modifiers":[{"statKey":"%s","operationKey":"Flat","statValue":4}]}]}]})");
    const TCHAR* Keys[][2] = {
        {TEXT("AttackPower"), TEXT("PhysicalAttackPower")}, {TEXT("DefensePower"), TEXT("PhysicalDefensePower")},
        {TEXT("PhysicalAttackPower"), TEXT("PhysicalAttackPower")}, {TEXT("PhysicalDefensePower"), TEXT("PhysicalDefensePower")},
        {TEXT("MagicalAttackPower"), TEXT("MagicalAttackPower")}, {TEXT("MagicalDefensePower"), TEXT("MagicalDefensePower")},
        {TEXT("AttackSpeed"), TEXT("AttackSpeed")}
    };
    for (const auto& Key : Keys)
    {
        FMHCharacterInGameData Data;
        FString Body(Snapshot);
        Body.ReplaceInline(TEXT("%s"), Key[0]);
        if (!TestTrue(Key[0], FMHCharacterInGameData::Parse(Body, Data)))
            return false;
        const auto& Modifier = Data.Items[0].RolledAffixes[0].Modifiers[0];
        TestEqual(Key[0], Modifier.StatKey, FString(Key[1]));
        TestEqual(TEXT("Rolled value"), Modifier.StatValue, 4.0);
    }
    return true;
}

#endif
