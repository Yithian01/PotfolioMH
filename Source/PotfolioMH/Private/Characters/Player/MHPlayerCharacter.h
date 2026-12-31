#pragma once

#include "Characters/MHInGameCharacter.h"
#include "MHPlayerCharacter.generated.h"

class UMHPlayerStatComponent;
class UMHInventoryComponent;
class UMHEquipmentComponent;
class UMHCombatComponent;
class UMHGrowthComponent;
class AMHInGamePlayerState;
class UMHAttackSlotComponent;

struct FMHCharacterInGameData;

UCLASS(Blueprintable)
class POTFOLIOMH_API AMHPlayerCharacter : public AMHInGameCharacter
{
    GENERATED_BODY()

    // Character Initialization state
private:
    UPROPERTY(Transient, Replicated)
    bool bIsCharacterInitialized = false;

    UPROPERTY(Transient)
    bool bIsCharacterInitializing = false;

    // Character initialization
protected:
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Character|Initialization", meta = (BlueprintProtected = "true"))
    bool InitializeCharacter();

    // Character initialization query
public:
    UFUNCTION(BlueprintPure, Category = "Character|Query|Initialization")
    bool IsCharacterInitialized() const
    {
        return bIsCharacterInitialized;
    }

    // Character initialization helpers
private:
    bool CacheCharacterComponents();

    const FMHCharacterInGameData* GetCharacterEntryData() const;

    bool InitializeCharacterData(AMHInGamePlayerState* InPlayerState, const FMHCharacterInGameData& CharacterData);

    // Item definition loading
private:
    bool EnsureItemDefinitionsReady();

    void UnbindItemDefinitionsLoaded();

    // Item definition event handlers
private:
    void HandleItemDefinitionsLoaded(bool bSuccess);



    // Lifecycle
public:
    AMHPlayerCharacter(const FObjectInitializer& ObjectInitializer);

protected:
    virtual void BeginPlay() override;

    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    virtual void PossessedBy(AController* NewController) override;
    
    virtual void UnPossessed() override;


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
    UFUNCTION(BlueprintCallable, Category = "Character|Input|Movement", meta = (BlueprintProtected = "true"))
    void Move(FVector2D AxisInput);

    UFUNCTION(BlueprintCallable, Category = "Character|Input|Camera", meta = (BlueprintProtected = "true"))
    void Look(double X_AxisValue, double Y_AxisValue);

    // Movement speed settings
protected:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Character|Settings|Movement", meta=(ClampMin = "0.0", Units = "cm/s"))
    float WalkSpeed = 300.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Character|Settings|Movement", meta = (ClampMin = "0.0", Units = "cm/s"))
    float RunSpeed = 600.0f;

    // Running state
protected:
    UPROPERTY(ReplicatedUsing = OnRep_IsRun, BlueprintReadOnly, Category = "Character|State|Movement")
    bool bIsRun = false;

   // Movement speed control
protected:
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Character|Action|Movement", meta = (BlueprintProtected = "true"))
    void ChangeMaxWalkSpeed(bool bNewIsRun);

    // Movement speed calculation
private:
    void RefreshMovementSpeed();

    // Running replication
private:
    UFUNCTION()
    void OnRep_IsRun();

    // Character component references
private:
    UPROPERTY(Transient)
    TObjectPtr<UMHPlayerStatComponent> PlayerStatComponentRef = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UMHInventoryComponent> InventoryComponentRef = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UMHEquipmentComponent> EquipmentComponentRef = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UMHCombatComponent> CombatComponentRef = nullptr;

    // PlayerState component references
private:
    UPROPERTY(Transient)
    TObjectPtr<UMHGrowthComponent> GrowthComponentRef = nullptr;

    // Attack slot component
private:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Character|AI|AttackSlot", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UMHAttackSlotComponent> AttackSlotComponent;

    // Character component access
protected:
    UMHPlayerStatComponent* GetOrCreatePlayerStatComponent();

    UMHInventoryComponent* GetOrCreateInventoryComponent();

    UMHEquipmentComponent* GetOrCreateEquipmentComponent();

    UMHCombatComponent* GetOrCreateCombatComponent();

    // PlayerState component access
protected:
    UMHGrowthComponent* GetOrCreateGrowthComponent();

    // Attack slot query
public:
    UMHAttackSlotComponent* GetAttackSlotComponent() const
    {
        return AttackSlotComponent.Get();
    }

    // Running RPC
protected:
    UFUNCTION(Server, Reliable, BlueprintCallable, Category = "Character|RPC|Movement", meta = (BlueprintProtected = "true"))
    void C2S_PlayerRun(bool bNewIsRun);

    virtual void C2S_PlayerRun_Implementation(bool bNewIsRun);

    // Stamina event handlers
private:
    void HandleSprintExhausted();

    // Movement speed event handlers
private:
    void HandleMoveSpeedChanged(double NewMultiplier);

    // Damage processing
protected:
    virtual void TakeDamageProcess_Implementation(double AppliedDamage) override;


};
