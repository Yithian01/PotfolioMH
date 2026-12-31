#pragma once

#include "Components/ActorComponent.h"
#include "MHAttackSlotComponent.generated.h"

class APawn;

struct FMHAttackSlot
{
    TWeakObjectPtr<APawn> Occupant;
    double ExpiresAt = 0.0;
};

UCLASS(Blueprintable, meta = (BlueprintSpawnableComponent))
class POTFOLIOMH_API UMHAttackSlotComponent : public UActorComponent
{
    GENERATED_BODY()

    // Slot settings
protected:
    UPROPERTY(EditDefaultsOnly, Category = "AI|Attack Slots", meta = (ClampMin = "1", ClampMax = "32"))
    int32 SlotCount = 8;

    UPROPERTY(EditDefaultsOnly, Category = "AI|Attack Slots", meta = (ClampMin = "1.0", Units = "cm"))
    double SlotRadius = 115.0;

    UPROPERTY(EditDefaultsOnly, Category = "AI|Attack Slots", meta = (ClampMin = "0.1", Units = "s"))
    double ReservationDuration = 1.0;

    // Server reservations
private:
    TArray<FMHAttackSlot> Slots;

    // Lifecycle
protected:
    virtual void BeginPlay() override;

    // Slot ownership
public:
    // Call periodically while pursuing this target to renew the same slot.
    bool RequestAttackSlot(APawn* Attacker, FVector& OutLocation);
    void ReleaseAttackSlot(APawn* Attacker);
    void ReleaseAllAttackSlots();

    // Navigation
private:
    bool CalculateSlotLocation(int32 Index, FVector& OutLocation) const;
};
