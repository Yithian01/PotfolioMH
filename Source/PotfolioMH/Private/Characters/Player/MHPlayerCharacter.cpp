#include "Characters/Player/MHPlayerCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "Net/UnrealNetwork.h"

// Lifecycle
AMHPlayerCharacter::AMHPlayerCharacter(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    // Preserve the update frequency inherited from BP_InGameCharacter.
    SetNetUpdateFrequency(20.0f);
}

// Replication
void AMHPlayerCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(AMHPlayerCharacter, bIsEnableMovement);
    DOREPLIFETIME(AMHPlayerCharacter, bPlayerControllerRotationYaw);
}

// Movement control
void AMHPlayerCharacter::EnableMovement(bool bIsEnable)
{
    if (!HasAuthority())
    {
        return;
    }

    bIsEnableMovement = bIsEnable;

    OnRep_bIsEnableMovement();
}

// Controller rotation control
void AMHPlayerCharacter::EnableControlYaw(bool bIsEnable)
{
    if (!HasAuthority())
    {
        return;
    }

    bPlayerControllerRotationYaw = bIsEnable;

    OnRep_PlayerControllerRotationYaw();
}


// Movement replication
void AMHPlayerCharacter::OnRep_bIsEnableMovement()
{
     UCharacterMovementComponent* Movement = GetCharacterMovement();

    if (!IsValid(Movement))
    {
        return;
    }

    if (bIsEnableMovement)
    {
        Movement->SetMovementMode(MOVE_Walking);
    }
    else
    {
        Movement->SetMovementMode(MOVE_None);
    }
}

// Controller rotation replication
void AMHPlayerCharacter::OnRep_PlayerControllerRotationYaw()
{
    bUseControllerRotationYaw = bPlayerControllerRotationYaw;
}

// Movement query
double AMHPlayerCharacter::GetActorDirection() const
{
    const FVector Velocity = GetVelocity();

    const FRotator MovementRotation = UKismetMathLibrary::MakeRotFromX(Velocity);

    const FRotator AimRotation = GetBaseAimRotation();

    const FRotator DeltaRotation = (MovementRotation - AimRotation).GetNormalized();

    return DeltaRotation.Yaw;
}

void AMHPlayerCharacter::Move(FVector2D AxisInput)
{
    if (!IsLocallyControlled())
    {
        return;
    }

    FVector2D Direction;
    double Length = 0.0;

    AxisInput.ToDirectionAndLength(Direction, Length);

    const FVector LocalDirection(
        Direction.Y,
        Direction.X,
        0.0
    );

    const FRotator AimRotation = GetBaseAimRotation();

    const FVector WorldDirection = AimRotation.RotateVector(LocalDirection);

    AddMovementInput(WorldDirection, static_cast<float>(Length));
}

void AMHPlayerCharacter::Look(double X_AxisValue, double Y_AxisValue)
{
    if (!IsLocallyControlled())
    {
        return;
    }

    AddControllerYawInput(static_cast<float>(X_AxisValue));
    AddControllerPitchInput(static_cast<float>(Y_AxisValue));
}
