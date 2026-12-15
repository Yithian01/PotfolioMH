#pragma once

#include "Components/ActorComponent.h"
#include "Data/Item/MHEquipmentSlot.h"
#include "Data/Combat/MHWeaponBehaviorType.h"
#include "MHEquipmentComponent.generated.h"

class UMHWeaponData;

UCLASS(Blueprintable, meta = (BlueprintSpawnableComponent))
class POTFOLIOMH_API UMHEquipmentComponent : public UActorComponent
{
    GENERATED_BODY()


    // Equipment Item UIDs by Slot
protected:
    UPROPERTY(BlueprintReadWrite, Category = "Equipment|Data", meta = (BlueprintProtected = "true"))
    TMap<EMHEquipmentSlot, FGuid> EquipmentItems;

    // Current weapon data
protected:
    UPROPERTY(Replicated, EditDefaultsOnly, BlueprintReadWrite, Category = "Equipment|Weapon", meta = (BlueprintProtected = "true"))
    TObjectPtr<UMHWeaponData> CurrentWeaponData = nullptr;

    // Weapon state
protected:
    UPROPERTY(BlueprintReadWrite, Category = "Equipment|Weapon", meta = (BlueprintProtected = "true"))
    bool bEquipLeftWeapon = false;

    UPROPERTY(Replicated, BlueprintReadWrite, Category = "Equipment|Weapon", meta = (BlueprintProtected = "true"))
    EMHWeaponBehaviorType CurrentWeaponBehaviorState = EMHWeaponBehaviorType::Unarmed;

    // Network replication
public:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;


};
