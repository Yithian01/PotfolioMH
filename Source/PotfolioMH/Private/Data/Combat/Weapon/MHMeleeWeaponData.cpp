#include "Data/Combat/Weapon/MHMeleeWeaponData.h"

FPrimaryAssetId UMHMeleeWeaponData::GetPrimaryAssetId() const
{
    const FPrimaryAssetId AssetId = Super::GetPrimaryAssetId();
    if (HasAnyFlags(RF_ClassDefaultObject) && AssetId.IsValid())
    {
        // Keep Blueprint classes in the existing MHWeaponData scan group.
        return FPrimaryAssetId(UMHWeaponData::StaticClass()->GetFName(), AssetId.PrimaryAssetName);
    }

    return AssetId;
}
