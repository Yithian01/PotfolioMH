#pragma once

#include "Components/ActorComponent.h"
#include "Data/Character/MHPrimaryAttribute.h"
#include "MHGrowthComponent.generated.h"

class UCurveFloat;

UCLASS(Abstract, Blueprintable)
class POTFOLIOMH_API UMHGrowthComponent : public UActorComponent
{
    GENERATED_BODY()

    // Delegate types
public:
    DECLARE_MULTICAST_DELEGATE(FExperienceChanged);

    DECLARE_MULTICAST_DELEGATE_TwoParams(FPlayerLevelChanged, int32, int32);

    DECLARE_MULTICAST_DELEGATE_OneParam(FAttributePointsChanged, int32);

    // Delegatess
public:
    FExperienceChanged& OnExperienceChanged()
    {
        return ExperienceChanged;
    }

    FPlayerLevelChanged& OnPlayerLevelChanged()
    {
        return PlayerLevelChanged;
    }

    FAttributePointsChanged& OnAttributePointsChanged()
    {
        return AttributePointsChanged;
    }

    // Delegate instances
private:
    FExperienceChanged ExperienceChanged;

    FPlayerLevelChanged PlayerLevelChanged;

    FAttributePointsChanged AttributePointsChanged;

    // Settings
protected:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Growth|Experience")
    TObjectPtr<UCurveFloat> ExperienceCurve;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Growth|Experience", meta = (ClampMin = "1"))
    int32 MaximumLevel = 99;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Growth|Attributes", meta = (ClampMin = "0"))
    int32 AttributePointsPerLevel = 5;

    // Runtime state
protected:
    UPROPERTY(EditDefaultsOnly, ReplicatedUsing = OnRep_AllocatedAttributes, BlueprintReadOnly, Category = "Growth|Attributes")
    FMHPrimaryAttributeValues AllocatedAttributes;

    // Runtime state
private:
    UPROPERTY(ReplicatedUsing = OnRep_PlayerLevel)
    int32 PlayerLevel = 1;

    UPROPERTY(ReplicatedUsing = OnRep_EarnedExperience)
    int32 EarnedExperience = 0;

    TArray<int32> ExperienceThresholds;

    // Lifecycle
public:
    UMHGrowthComponent();

    // Lifecycle
protected:
    virtual void BeginPlay() override;

    // Queries
public:
    void GetExperienceProgress(int32& Level, int64& Current, int64& Required, bool& bMax) const;

    UFUNCTION(BlueprintPure, Category = "Growth|Level")
    int32 GetPlayerLevel() const
    {
        return PlayerLevel; 
    }

    UFUNCTION(BlueprintPure, Category = "Growth|Experience")
    int32 GetTotalExperience() const
    {
        return EarnedExperience; 
    }

    const FMHPrimaryAttributeValues& GetInvestments() const 
    {
        return AllocatedAttributes; 
    }

    UFUNCTION(BlueprintPure, Category = "Growth|Attributes")
    int32 GetUnspentAttributePoints() const;

    // Queries
protected:
    UFUNCTION(BlueprintPure, Category = "Growth|Experience")
    int32 GetExperienceCeiling() const;

    // Operations
public:
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Growth|Experience")
    void AwardExperience(int32 Amount);

    bool RestoreEntryExperience(int64 TotalExperience, int32 ExpectedLevel);

    void RestoreInvestments(const FMHPrimaryAttributeValues& Saved);

    UFUNCTION(Server, Reliable, BlueprintCallable, Category = "Growth|Attributes")
    void RequestAllocateAttributePoint(EMHPrimaryAttribute Attribute);


    // Calculations
protected:
    UFUNCTION(BlueprintPure, Category = "Growth|Experience")
    void CalculateLevelProgress(int32 Experience, int32& Level, int64& CurrentEXP,
        int64& RequiredEXP, bool& IsMaxLevel) const;

    // Internal updates
protected:
    UFUNCTION(BlueprintCallable, Category = "Growth|Experience")
    void RebuildExperienceThresholds();

    // Internal updates
private:
    void RefreshPlayerLevel();

    void ApplyAllocatedAttributes(const FMHPrimaryAttributeValues& NewValues);

    // Attribute point notifications
private:
    void NotifyAttributePointsChanged();


    // Event handlers
private:
    UFUNCTION()
    void HandlePawnSet(APlayerState* State, APawn* NewPawn, APawn* OldPawn);

    // Replication
public:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    // Replication callbacks
private:
    UFUNCTION()
    void OnRep_PlayerLevel(int32 PreviousLevel);

    UFUNCTION()
    void OnRep_EarnedExperience();

    UFUNCTION()
    void OnRep_AllocatedAttributes();
};
