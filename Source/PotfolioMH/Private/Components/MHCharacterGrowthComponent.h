#pragma once

#include "Components/ActorComponent.h"
#include "Data/Character/MHPrimaryAttribute.h"
#include "MHCharacterGrowthComponent.generated.h"

class APlayerState;

UCLASS(ClassGroup = (Character), meta = (BlueprintSpawnableComponent))
class POTFOLIOMH_API UMHCharacterGrowthComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UMHCharacterGrowthComponent();
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    UFUNCTION(BlueprintPure, Category = "Growth")
    int32 GetInvestedAttribute(EMHPrimaryAttribute Attribute) const;

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Growth")
    void GrantExperience(int32 Amount);

    UFUNCTION(BlueprintPure, Category = "Growth")
    int32 GetCharacterLevel() const;

    UFUNCTION(BlueprintPure, Category = "Growth")
    int32 GetAvailableAttributePoints() const;

    UFUNCTION(Server, Reliable, BlueprintCallable, Category = "Growth")
    void ServerAllocateAttributePoint(EMHPrimaryAttribute Attribute);

    UPROPERTY(Replicated, BlueprintReadOnly, Category = "Growth")
    int64 TotalExperience = 0;

    // Absolute investment totals supplied by authoritative progression or save restore.
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Growth")
    bool SetInvestedAttributes(const FMHPrimaryAttributeValues& NewValues);

    UPROPERTY(Replicated, BlueprintReadOnly, Category = "Growth")
    FMHPrimaryAttributeValues InvestedAttributes;

protected:
    virtual void BeginPlay() override;

private:
    static constexpr int32 PointsPerLevel = 5;
    static constexpr int32 MaxLevel = 99;

    // Advancing L -> L+1 costs L * ExperienceStep XP.
    UPROPERTY(EditDefaultsOnly, Category = "Growth", meta = (ClampMin = "1"))
    int32 ExperienceStep = 100;

    int64 ExperienceThreshold(int32 Level) const;

    UFUNCTION()
    void OnPawnChanged(APlayerState* State, APawn* NewPawn, APawn* OldPawn);
};
