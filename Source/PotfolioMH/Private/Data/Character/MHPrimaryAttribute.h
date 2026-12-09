#pragma once

#include "CoreMinimal.h"
#include "MHPrimaryAttribute.generated.h"

UENUM(BlueprintType)
enum class EMHPrimaryAttribute : uint8
{
    None = 0 UMETA(Hidden),
    Strength = 1 UMETA(DisplayName = "Strength"), 
    Dexterity = 2 UMETA(DisplayName = "Dexterity"),
    Intelligence = 4 UMETA(DisplayName = "Intelligence"),
    Vitality = 3 UMETA(DisplayName = "Vitality")
};

USTRUCT(BlueprintType)
struct FMHPrimaryAttributeValues
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attributes", meta = (ClampMin = "0"))
    int32 Strength = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attributes", meta = (ClampMin = "0"))
    int32 Dexterity = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attributes", meta = (ClampMin = "0"))
    int32 Intelligence = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attributes", meta = (ClampMin = "0"))
    int32 Vitality = 0;
};
