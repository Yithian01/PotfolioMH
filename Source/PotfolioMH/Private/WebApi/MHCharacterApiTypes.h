#pragma once

#include "CoreMinimal.h"
#include "Data/Item/MHEquipmentSlot.h"
#include "MHCharacterApiTypes.generated.h"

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