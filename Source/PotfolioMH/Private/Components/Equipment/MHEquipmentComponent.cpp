#include "Components/Equipment/MHEquipmentComponent.h"

#include "Net/UnrealNetwork.h"

void UMHEquipmentComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(UMHEquipmentComponent, CurrentWeaponData);
    DOREPLIFETIME(UMHEquipmentComponent, CurrentWeaponBehaviorState);
}
