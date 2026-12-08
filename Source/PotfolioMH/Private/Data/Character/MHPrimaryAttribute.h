#pragma once

#include "CoreMinimal.h"
#include "MHPrimaryAttribute.generated.h"

UENUM(BlueprintType)
enum class EMHPrimaryAttribute : uint8
{
    None = 0 UMETA(Hidden),
    Strength = 1,
    Dexterity = 2,
    Vitality = 3,
    Energy = 4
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
    int32 Vitality = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attributes", meta = (ClampMin = "0"))
    int32 Energy = 0;
};
