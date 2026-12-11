#pragma once

#include "Components/ActorComponent.h"
#include "MHExperienceRewardComponent.generated.h"

UCLASS(ClassGroup = (Character), meta = (BlueprintSpawnableComponent))
class POTFOLIOMH_API UMHExperienceRewardComponent : public UActorComponent
{
    GENERATED_BODY()

    // Settings
public:
    UPROPERTY(EditAnywhere, Category = "Growth", meta = (ClampMin = "0"))
    int32 ExperienceReward = 100;

    // Runtime state
private:
    bool bRewardResolved = false;

    // Operations
public:
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Growth")
    void ResolveKillReward(bool bDead, AController* InstigatedBy, AActor* DamageCauser);
};  
