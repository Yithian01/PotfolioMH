#pragma once

#include "CoreMinimal.h"
#include "Data/Character/MHPrimaryAttribute.h"
#include "MHCharacterInGameData.generated.h"

USTRUCT(BlueprintType)
struct FMHEntryModifier
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Character Entry")
    FString StatKey;

    UPROPERTY(BlueprintReadOnly, Category = "Character Entry")
    FString OperationKey;

    UPROPERTY(BlueprintReadOnly, Category = "Character Entry")
    double StatValue = 0;
};

USTRUCT(BlueprintType)
struct FMHEntryAffix
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Character Entry")
    FString AffixRowKey;

    UPROPERTY(BlueprintReadOnly, Category = "Character Entry")
    TArray<FMHEntryModifier> Modifiers;
};

USTRUCT(BlueprintType)
struct FMHEntryItem
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Character Entry")
    FGuid ItemUid;

    UPROPERTY(BlueprintReadOnly, Category = "Character Entry")
    FString DefinitionKey;

    UPROPERTY(BlueprintReadOnly, Category = "Character Entry")
    int32 Quantity = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Character Entry")
    int32 ItemLevel = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Character Entry")
    FString QualityKey;

    UPROPERTY(BlueprintReadOnly, Category = "Character Entry")
    FString Location;

    UPROPERTY(BlueprintReadOnly, Category = "Character Entry")
    FString SlotKey;

    UPROPERTY(BlueprintReadOnly, Category = "Character Entry")
    int32 GridX = INDEX_NONE;

    UPROPERTY(BlueprintReadOnly, Category = "Character Entry")
    int32 GridY = INDEX_NONE;

    UPROPERTY(BlueprintReadOnly, Category = "Character Entry")
    TArray<FMHEntryAffix> RolledAffixes;
};

USTRUCT(BlueprintType)
struct FMHEntryResource
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Character Entry")
    bool bHasSavedValue = false;

    UPROPERTY(BlueprintReadOnly, Category = "Character Entry")
    double Value = 0;
};

USTRUCT(BlueprintType)
struct FMHEntryResources
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Character Entry")
    FMHEntryResource CurrentHp;

    UPROPERTY(BlueprintReadOnly, Category = "Character Entry")
    FMHEntryResource CurrentMana;

    UPROPERTY(BlueprintReadOnly, Category = "Character Entry")
    FMHEntryResource CurrentStamina;
};

USTRUCT(BlueprintType)
struct FMHCharacterInGameData
{
    GENERATED_BODY()

    static bool Parse(const FString& Body, FMHCharacterInGameData& Out);

    UPROPERTY(BlueprintReadOnly, Category = "Character Entry")
    FGuid CharacterId;

    UPROPERTY(BlueprintReadOnly, Category = "Character Entry")
    FString DisplayName;

    UPROPERTY(BlueprintReadOnly, Category = "Character Entry")
    FString ClassKey;

    UPROPERTY(BlueprintReadOnly, Category = "Character Entry")
    int32 Level = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Character Entry")
    int64 TotalExperience = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Character Entry")
    FMHPrimaryAttributeValues InvestedAttributes;

    UPROPERTY(BlueprintReadOnly, Category = "Character Entry")
    FMHEntryResources Resources;

    UPROPERTY(BlueprintReadOnly, Category = "Character Entry")
    TArray<FMHEntryItem> Items;
};
