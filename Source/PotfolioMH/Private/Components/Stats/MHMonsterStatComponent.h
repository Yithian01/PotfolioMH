#pragma once

#include "Components/Stats/MHStatComponent.h"
#include "MHMonsterStatComponent.generated.h"

UCLASS(Abstract, Blueprintable)
class POTFOLIOMH_API UMHMonsterStatComponent : public UMHStatComponent
{
    GENERATED_BODY()

public:
    // Replays the current snapshot when a boss health widget first binds.
    UFUNCTION(BlueprintCallable, Category = "Stats|Resources|Health")
    void RefreshMonsterHealth();
};
