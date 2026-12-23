#pragma once

#include "Characters/MHInGameCharacter.h"
#include "MHPlayerCharacter.generated.h"

UCLASS(Blueprintable)
class POTFOLIOMH_API AMHPlayerCharacter : public AMHInGameCharacter
{
    GENERATED_BODY()

    // Lifecycle
public:
    AMHPlayerCharacter(const FObjectInitializer& ObjectInitializer);

    // Replication
public:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
    // Movement state
    UPROPERTY(ReplicatedUsing = OnRep_bIsEnableMovement)
    bool bIsEnableMovement = true;

    // Controller rotation state
    UPROPERTY(ReplicatedUsing = OnRep_PlayerControllerRotationYaw)
    bool bPlayerControllerRotationYaw = true;

public:
    // Movement control
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Character|Action|Movement")
    void EnableMovement(bool bIsEnable);

    // Controller rotation control
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Character|Action|Camera")
    void EnableControlYaw(bool bIsEnable);

private:
    // Movement replication
    UFUNCTION()
    void OnRep_bIsEnableMovement();

    // Controller rotation replication
    UFUNCTION()
    void OnRep_PlayerControllerRotationYaw();

    // Movement query
protected:
    UFUNCTION(BlueprintPure, Category = "Character|Query|Movement", meta = (BlueprintProtected = "true"))
    double GetActorDirection() const;

    // Player input
protected:
    UFUNCTION(BlueprintCallable, Category = "Character|Input|Movement",
        meta = (BlueprintProtected = "true"))
    void Move(FVector2D AxisInput);

    UFUNCTION(BlueprintCallable, Category = "Character|Input|Camera",
        meta = (BlueprintProtected = "true"))
    void Look(double X_AxisValue, double Y_AxisValue);


};
