#include "Data/Item/Core/MHItemDefinition.h"
#include "Misc/PackageName.h"

FPrimaryAssetId UMHItemDefinition::GetPrimaryAssetId() const
{
    if (!HasAnyFlags(RF_ClassDefaultObject) || GetClass()->IsNative())
    {
        return Super::GetPrimaryAssetId();
    }

    // Keep the existing Blueprint asset type when inserting the native base class.
    UClass* TypeRoot = GetClass();
    while (!TypeRoot->GetSuperClass()->IsNative())
    {
        TypeRoot = TypeRoot->GetSuperClass();
    }
    if (TypeRoot->GetSuperClass() != StaticClass())
    {
        return Super::GetPrimaryAssetId();
    }
    if (TypeRoot == GetClass())
    {
        return FPrimaryAssetId();
    }
    return FPrimaryAssetId(FPackageName::GetShortFName(TypeRoot->GetOutermost()->GetFName()),
        FPackageName::GetShortFName(GetOutermost()->GetFName()));
}

bool UMHItemDefinition::UsesBothHands_Implementation() const
{
    return false;
}

bool UMHItemDefinition::GetEquipmentVisualInfo_Implementation(UStaticMesh*& EquipmentStaticMesh, FName& RightSocketName, FName& LeftSocketName) const
{
    EquipmentStaticMesh = nullptr;
    RightSocketName = NAME_None;
    LeftSocketName = NAME_None;

    return false;
}
