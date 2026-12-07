#pragma once

#include "Engine/DataAsset.h"
#include "MHItemDefinition.generated.h"

UCLASS(Abstract, BlueprintType, Blueprintable)
class POTFOLIOMH_API UMHItemDefinition : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
    virtual FPrimaryAssetId GetPrimaryAssetId() const override;
};
