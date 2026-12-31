#include "Components/AI/MHAttackSlotComponent.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "NavigationSystem.h"

// Lifecycle
void UMHAttackSlotComponent::BeginPlay()
{
    Super::BeginPlay();

    if (GetOwner()->HasAuthority() && GetNetMode() != NM_Client)
    {
        Slots.SetNum(SlotCount);
    }
}

// Slot ownership
bool UMHAttackSlotComponent::RequestAttackSlot(APawn* Attacker, FVector& OutLocation)
{
    OutLocation = FVector::ZeroVector;

    if (Slots.IsEmpty() || !IsValid(Attacker) || Attacker == GetOwner() ||
        Attacker->IsActorBeingDestroyed() || Attacker->GetWorld() != GetWorld())
    {
        return false;
    }

    const double Now = GetWorld()->GetTimeSeconds();
    int32 BestIndex = INDEX_NONE;
    double BestDistanceSquared = MAX_dbl;

    for (int32 Index = 0; Index < Slots.Num(); ++Index)
    {
        FMHAttackSlot& Slot = Slots[Index];
        if (!Slot.Occupant.IsValid() || Slot.ExpiresAt <= Now)
        {
            Slot = {};
        }

        if (Slot.Occupant.IsValid() && Slot.Occupant.Get() != Attacker)
        {
            continue;
        }

        FVector Location;
        if (!CalculateSlotLocation(Index, Location))
        {
            Slot = {};
            continue;
        }

        // Keep the current slot even if another one is closer.
        if (Slot.Occupant.Get() == Attacker)
        {
            Slot.ExpiresAt = Now + ReservationDuration;
            OutLocation = Location;
            return true;
        }

        const double DistanceSquared = FVector::DistSquared(Attacker->GetActorLocation(), Location);
        if (DistanceSquared < BestDistanceSquared)
        {
            BestDistanceSquared = DistanceSquared;
            BestIndex = Index;
            OutLocation = Location;
        }
    }

    if (BestIndex == INDEX_NONE)
    {
        return false;
    }

    Slots[BestIndex].Occupant = Attacker;
    Slots[BestIndex].ExpiresAt = Now + ReservationDuration;
    return true;
}

void UMHAttackSlotComponent::ReleaseAttackSlot(APawn* Attacker)
{
    for (FMHAttackSlot& Slot : Slots)
    {
        if (Slot.Occupant.Get() == Attacker)
        {
            Slot = {};
            return;
        }
    }
}

void UMHAttackSlotComponent::ReleaseAllAttackSlots()
{
    for (FMHAttackSlot& Slot : Slots)
    {
        Slot = {};
    }
}

// Navigation
bool UMHAttackSlotComponent::CalculateSlotLocation(int32 Index, FVector& OutLocation) const
{
    UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
    if (!NavSystem)
    {
        return false;
    }

    const double Angle = 360.0 * Index / Slots.Num();
    const FVector Direction = FRotator(0.0, Angle, 0.0).Vector();
    const FVector DesiredLocation = GetOwner()->GetActorLocation() + Direction * SlotRadius;

    FNavLocation Projected;
    if (!NavSystem->ProjectPointToNavigation(DesiredLocation, Projected, FVector(10.0, 10.0, 150.0)))
    {
        return false;
    }

    OutLocation = Projected.Location;
    return true;
}
