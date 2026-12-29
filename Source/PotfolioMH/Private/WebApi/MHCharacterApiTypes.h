#pragma once

#include "CoreMinimal.h"
#include "Data/Character/MHCharacterClass.h"
#include "Data/Item/Equipment/MHEquipmentSlot.h"
#include "MHCharacterApiTypes.generated.h"

USTRUCT(BlueprintType)
struct FMHCreateCharacterRequest
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Character")
	FString DisplayName;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Character")
	EMHCharacterClass CharacterClass = EMHCharacterClass::None;
};

USTRUCT(BlueprintType)
struct FMHDeleteCharacterRequest
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Character")
	FGuid CharacterId;
};

USTRUCT(BlueprintType)
struct FMHCharacterEquipment
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Character")
	EMHEquipmentSlot SlotKey = EMHEquipmentSlot::None;

	UPROPERTY(BlueprintReadOnly, Category = "Character")
	FString DefinitionKey;

	UPROPERTY(BlueprintReadOnly, Category = "Character")
	bool TwoHanded = false;
};

USTRUCT(BlueprintType)
struct FMHCharacterSummary
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Character")
	FGuid CharacterId;

	UPROPERTY(BlueprintReadOnly, Category = "Character")
	FString DisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "Character")
	int32 Level = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Character")
	FString ClassName;

	UPROPERTY(BlueprintReadOnly, Category = "Character")
	TArray<FMHCharacterEquipment> Equipment;
};
