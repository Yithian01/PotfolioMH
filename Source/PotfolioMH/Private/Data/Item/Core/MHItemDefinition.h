#pragma once

#include "Engine/DataAsset.h"
#include "Engine/DataTable.h"
#include "Data/Item/Core/MHItemType.h"
#include "Data/Item/Core/MHStorageType.h"
#include "MHItemDefinition.generated.h"

class UMHWeaponData;
class UStaticMesh;
class UTexture2D;

UCLASS(Abstract, BlueprintType, Blueprintable)
class POTFOLIOMH_API UMHItemDefinition : public UPrimaryDataAsset
{
    GENERATED_BODY()

    // Settings
public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Identify")
    FName ItemId;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Identify")
    FText ItemName;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Identify")
    FText Description;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Identify")
    EMHItemType ItemType = EMHItemType::None;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Identify")
    EMHStorageType StorageType = EMHStorageType::Inventory;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Visual")
    TObjectPtr<UTexture2D> ItemIcon;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Visual")
    TObjectPtr<UStaticMesh> WorldItemStaticMesh;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Visual")
    FRotator WorldRotationOffset = FRotator::ZeroRotator;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Visual")
    FVector SizeOffset = FVector::OneVector;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Inventory")
    FIntPoint ItemSize = FIntPoint::ZeroValue;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Inventory")
    bool Stackable = false;

    // Queries
public:
    virtual FPrimaryAssetId GetPrimaryAssetId() const override;

    UFUNCTION(BlueprintNativeEvent, BlueprintPure, Category = "Item|Equipment")
    bool UsesBothHands() const;

    virtual bool UsesBothHands_Implementation() const;

    // Equipment visual queries
public:
    UFUNCTION(BlueprintNativeEvent, BlueprintPure, Category = "Item|Equipment|Visual")
    bool GetEquipmentVisualInfo(UStaticMesh*& EquipmentStaticMesh, FName& RightSocketName, FName& LeftSocketName) const;

    virtual bool GetEquipmentVisualInfo_Implementation(UStaticMesh*& EquipmentStaticMesh, FName& RightSocketName, FName& LeftSocketName) const;


    // Blueprint events
public:
    UFUNCTION(BlueprintImplementableEvent, BlueprintPure, Category = "Equipment")
    void GetMeleeEquipmentStats(FDataTableRowHandle& BaseRow, UMHWeaponData*& WeaponData) const;
};
