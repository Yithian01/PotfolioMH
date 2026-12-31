#include "Characters/Player/MHPlayerCharacter.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerState.h"
#include "Player/MHInGamePlayerState.h"
#include "Kismet/KismetMathLibrary.h"
#include "Net/UnrealNetwork.h"

#include "Utils/MHComponentUtils.h"

#include "Components/Stats/Player/MHPlayerStatComponent.h"
#include "Components/Inventory/MHInventoryComponent.h"
#include "Components/Equipment/MHEquipmentComponent.h"
#include "Components/Combat/MHCombatComponent.h"
#include "Components/Growth/MHGrowthComponent.h"
#include "Data/Character/MHCharacterClass.h"
#include "Components/AI/MHAttackSlotComponent.h"

#include "Engine/GameInstance.h"
#include "GameSubSystem/MHCharacterEntrySubsystem.h"
#include "GameSubSystem/MHItemDefinitionSubsystem.h"
#include "WebApi/MHCharacterInGameData.h"


// Character initialization
bool AMHPlayerCharacter::InitializeCharacter()
{
    if (!HasAuthority())
    {
        return false;
    }

    if (bIsCharacterInitialized)
    {
        return true;
    }

    if (bIsCharacterInitializing)
    {
        return false;
    }

    if (!IsPlayerControlled())
    {
        return false;
    }

    TGuardValue<bool> InitializingGuard(
        bIsCharacterInitializing, true
    );

    if (!CacheCharacterComponents())
    {
        UE_LOG(LogTemp, Warning,
            TEXT("Failed to cache character components."));

        return false;
    }

    const TWeakObjectPtr<AMHInGamePlayerState> EntryState = GetPlayerState<AMHInGamePlayerState>();
    const FMHCharacterInGameData* CharacterData = GetCharacterEntryData();
    const bool bUsedProfile = CharacterData != nullptr;

    if (CharacterData)
    {
        // Wait for item definitions
        if (!EnsureItemDefinitionsReady())
        {
            return false;
        }

        // Restore saved character data
        if (!InitializeCharacterData(EntryState.Get(), *CharacterData))
        {
            UE_LOG(LogTemp, Error,
                TEXT("Failed to restore character data."));

            return false;
        }
    }
    else
    {
        // Direct map starts and players without a server profile use their own defaults.
        if (GetNetMode() == NM_Standalone)
        {
            const UGameInstance* Instance = GetGameInstance();
            if (Instance)
            {
                const auto* Entry = Instance->GetSubsystem<UMHCharacterEntrySubsystem>();
                if (Entry && (Entry->SelectedCharacterId.IsValid() || Entry->bEntryRequestPending))
                {
                    return false;
                }
            }
        }
        PlayerStatComponentRef->InitializePlayerStats();
    }

    CombatComponentRef->InitializeCombat(EquipmentComponentRef.Get(), PlayerStatComponentRef.Get());

    if (bUsedProfile && GetNetMode() != NM_Standalone)
    {
        AMHInGamePlayerState* State = EntryState.Get();
        if (!IsValid(State) || State != GetPlayerState<AMHInGamePlayerState>())
        {
            UE_LOG(LogTemp, Warning, TEXT("PlayerState changed during initialization of %s"), *GetName());
            return false;
        }

        State->ClearServerEntryData();
    }

    bIsCharacterInitialized = true;
    ForceNetUpdate();
    UE_LOG(LogTemp, Log,
        TEXT("Player initialized Pawn=%s State=%s Mode=%d Profile=%d"),
        *GetName(),
        *GetNameSafe(GetPlayerState()),
        static_cast<int32>(GetNetMode()),
        bUsedProfile);

    return true;
}

// Character initialization helpers
bool AMHPlayerCharacter::CacheCharacterComponents()
{
    if (!IsValid(GetOrCreatePlayerStatComponent()))
    {
        return false;
    }

    if (!IsValid(GetOrCreateInventoryComponent()))
    {
        return false;
    }

    if (!IsValid(GetOrCreateEquipmentComponent()))
    {
        return false;
    }

    if (!IsValid(GetOrCreateCombatComponent()))
    {
        return false;
    }

    if (!IsValid(GetOrCreateGrowthComponent()))
    {
        return false;
    }

    return true;
}

const FMHCharacterInGameData* AMHPlayerCharacter::GetCharacterEntryData() const
{
    if (GetNetMode() != NM_Standalone)
    {
        const auto* State = GetPlayerState<AMHInGamePlayerState>();
        if (!IsValid(State))
        {
            return nullptr;
        }
        return State->GetServerEntryData();
    }

    const UGameInstance* GameInstance = GetGameInstance();

    if (!IsValid(GameInstance))
    {
        return nullptr;
    }

    const UMHCharacterEntrySubsystem* EntrySubsystem =
        GameInstance->GetSubsystem<UMHCharacterEntrySubsystem>();

    if (!IsValid(EntrySubsystem))
    {
        return nullptr;
    }

    if (!EntrySubsystem->HasPendingInGameData())
    {
        return nullptr;
    }

    if (EntrySubsystem->PendingInGameData.CharacterId !=
        EntrySubsystem->SelectedCharacterId)
    {
        return nullptr;
    }

    return &EntrySubsystem->PendingInGameData;
}

bool AMHPlayerCharacter::InitializeCharacterData(AMHInGamePlayerState* InPlayerState, const FMHCharacterInGameData& CharacterData)
{
    // Validate player state
    if (!HasAuthority() ||
        !IsValid(InPlayerState) ||
        InPlayerState != GetPlayerState<AMHInGamePlayerState>())
    {
        return false;
    }

    // Validate character identity
    if (!CharacterData.CharacterId.IsValid() ||
        CharacterData.DisplayName.TrimStartAndEnd().IsEmpty())
    {
        return false;
    }

    if (MHCharacterClass::FromString(CharacterData.ClassKey) == EMHCharacterClass::None)
    {
        UE_LOG(LogTemp, Error,
            TEXT("Invalid character class: %s"),
            *CharacterData.ClassKey);

        return false;
    }

    if (CharacterData.Level < 1 ||
        CharacterData.TotalExperience < 0)
    {
        return false;
    }

    // Restore growth
    if (!GrowthComponentRef->RestoreEntryExperience(CharacterData.TotalExperience, CharacterData.Level))
    {
        UE_LOG(LogTemp, Error,
            TEXT("Failed to restore growth."));

        return false;
    }

    // Restore inventory
    if (!InventoryComponentRef->RestoreInventory(CharacterData.Items))
    {
        UE_LOG(LogTemp, Error,
            TEXT("Failed to restore inventory."));

        return false;
    }

    // Restore equipment
    if (!EquipmentComponentRef->RestoreEquipment(CharacterData.Items))
    {
        UE_LOG(LogTemp, Error,
            TEXT("Failed to restore equipment."));

        return false;
    }

    // Restore primary attributes and resources
    PlayerStatComponentRef->InitializeEntryResources(CharacterData);

    // Initialize character identity
    if (!IsValid(InPlayerState) ||
        InPlayerState != GetPlayerState<AMHInGamePlayerState>() ||
        !InPlayerState->InitializeCharacterIdentity(CharacterData))
    {
        UE_LOG(LogTemp, Error,
            TEXT("Falied to initalize character identity."));

        return false;
    }
    
    return true;
}

// Item definition loading
bool AMHPlayerCharacter::EnsureItemDefinitionsReady()
{
    UGameInstance* GameInstance = GetGameInstance();

    if (!IsValid(GameInstance))
    {
        return false;
    }

    UMHItemDefinitionSubsystem* ItemSubsystem = GameInstance->GetSubsystem<UMHItemDefinitionSubsystem>();

    if (!IsValid(ItemSubsystem))
    {
        return false;
    }

    if (ItemSubsystem->IsReady())
    {
        UnbindItemDefinitionsLoaded();

        return true;
    }

    if (ItemSubsystem->HasLoadFailed())
    {
        UnbindItemDefinitionsLoaded();

        UE_LOG(LogTemp, Error,
            TEXT("Item definition loading failed."));

        return false;
    }

    if (!ItemSubsystem->OnDefinitionsLoaded().IsBoundToObject(this))
    {
        ItemSubsystem->OnDefinitionsLoaded().AddUObject(
            this,
            &AMHPlayerCharacter::HandleItemDefinitionsLoaded
        );
    }

    return false;
}

void AMHPlayerCharacter::UnbindItemDefinitionsLoaded()
{
    UGameInstance* GameInstance = GetGameInstance();

    if (!IsValid(GameInstance))
    {
        return;
    }

    UMHItemDefinitionSubsystem* ItemSubsystem = GameInstance->GetSubsystem<UMHItemDefinitionSubsystem>();

    if (!IsValid(ItemSubsystem))
    {
        return;
    }

    ItemSubsystem->OnDefinitionsLoaded().RemoveAll(this);
}

// Item definition event handlers
void AMHPlayerCharacter::HandleItemDefinitionsLoaded(bool bSuccess)
{
    UnbindItemDefinitionsLoaded();

    if (!HasAuthority())
    {
        return;
    }

    if (!IsPlayerControlled())
    {
        return;
    }

    if (bIsCharacterInitialized)
    {
        return;
    }

    if (!bSuccess)
    {
        UE_LOG(LogTemp, Error,
            TEXT("Failed to load item definitions."));

        return;
    }

    InitializeCharacter();
}

// Lifecycle
AMHPlayerCharacter::AMHPlayerCharacter(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    // Preserve the update frequency inherited from BP_InGameCharacter.
    SetNetUpdateFrequency(20.0f);

    AttackSlotComponent = CreateDefaultSubobject<UMHAttackSlotComponent>(TEXT("AttackSlotComponent"));
}

void AMHPlayerCharacter::BeginPlay()
{
    Super::BeginPlay();

    UMHPlayerStatComponent* StatComponent = GetOrCreatePlayerStatComponent();

    // Bind movement speed on server and clients
    if (IsValid(StatComponent))
    {
        StatComponent->OnMoveSpeedChangedNative().AddUObject(
            this,
            &AMHPlayerCharacter::HandleMoveSpeedChanged);
    }

    // Apply inital movement speed
    RefreshMovementSpeed();
    
    // Server only
    if (!HasAuthority())
    {
        return;
    }

    if (IsPlayerControlled() && !bIsCharacterInitialized)
    {
        InitializeCharacter();
    }

    // Bind stamina exhaustion on server
    if (IsValid(StatComponent))
    {
        StatComponent->OnSprintExhausted.AddUObject(
            this,
            &AMHPlayerCharacter::HandleSprintExhausted);
    }
}

void AMHPlayerCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    UnbindItemDefinitionsLoaded();

    if (IsValid(PlayerStatComponentRef))
    {
        PlayerStatComponentRef->OnMoveSpeedChangedNative().RemoveAll(this);

        PlayerStatComponentRef->OnSprintExhausted.RemoveAll(this);
    }

    Super::EndPlay(EndPlayReason);
}

void AMHPlayerCharacter::PossessedBy(AController* NewController)
{
    Super::PossessedBy(NewController);

    if (IsPlayerControlled() && !InitializeCharacter())
    {
        UE_LOG(LogTemp, Warning, TEXT("Player initialization pending for %s"), *GetName());
    }
}

void AMHPlayerCharacter::UnPossessed()
{
    UnbindItemDefinitionsLoaded();

    if (HasAuthority() && IsValid(AttackSlotComponent))
    {
        AttackSlotComponent->ReleaseAllAttackSlots();
    }

    bIsCharacterInitialized = false;

    GrowthComponentRef = nullptr;

    Super::UnPossessed();
}

// Replication
void AMHPlayerCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(AMHPlayerCharacter, bIsEnableMovement);
    DOREPLIFETIME(AMHPlayerCharacter, bPlayerControllerRotationYaw);
    DOREPLIFETIME(AMHPlayerCharacter, bIsRun);
    DOREPLIFETIME_CONDITION(AMHPlayerCharacter, bIsCharacterInitialized, COND_OwnerOnly);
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

// Movement speed control
void AMHPlayerCharacter::ChangeMaxWalkSpeed(bool bNewIsRun)
{
    if (!HasAuthority())
    {
        return;
    }

    if (bIsRun == bNewIsRun)
    {
        return;
    }

    bIsRun = bNewIsRun;

    RefreshMovementSpeed();

    ForceNetUpdate();
}

void AMHPlayerCharacter::RefreshMovementSpeed()
{
    UCharacterMovementComponent* Movement = GetCharacterMovement();
    
    if (!IsValid(Movement))
    {
        return;
    }

    double MoveSpeedMultiplier = 1.0;
        
    const UMHPlayerStatComponent* StatComponent = GetOrCreatePlayerStatComponent();

    if (IsValid(StatComponent))
    {
        MoveSpeedMultiplier = StatComponent->GetMoveSpeedMultiplier();
    }

    float BaseSpeed = WalkSpeed;

    if (bIsRun)
    {
        BaseSpeed = RunSpeed;
    }

    Movement->MaxWalkSpeed = static_cast<float>(BaseSpeed * MoveSpeedMultiplier);
}

// Running replication
void AMHPlayerCharacter::OnRep_IsRun()
{
    RefreshMovementSpeed();
}

// Character component access
UMHPlayerStatComponent* AMHPlayerCharacter::GetOrCreatePlayerStatComponent()
{
    return MHComponentUtils::GetOrCacheComponent(this, PlayerStatComponentRef);
}

UMHInventoryComponent* AMHPlayerCharacter::GetOrCreateInventoryComponent()
{
    return MHComponentUtils::GetOrCacheComponent(this, InventoryComponentRef);
}

UMHEquipmentComponent* AMHPlayerCharacter::GetOrCreateEquipmentComponent()
{
    return MHComponentUtils::GetOrCacheComponent(this, EquipmentComponentRef);
}

UMHCombatComponent* AMHPlayerCharacter::GetOrCreateCombatComponent()
{
    return MHComponentUtils::GetOrCacheComponent(this, CombatComponentRef);
}

// PlayerState component access
UMHGrowthComponent* AMHPlayerCharacter::GetOrCreateGrowthComponent()
{
    APlayerState* State = GetPlayerState();

    if (!IsValid(State))
    {
        GrowthComponentRef = nullptr;
        return nullptr;
    }

    if (IsValid(GrowthComponentRef.Get()) && GrowthComponentRef->GetOwner() != State)
    {
        GrowthComponentRef = nullptr;
    }

    return MHComponentUtils::GetOrCacheComponent(State, GrowthComponentRef);
}


// Running RPC implementation
void AMHPlayerCharacter::C2S_PlayerRun_Implementation(bool bNewIsRun)
{
    if (bIsRun == bNewIsRun)
    {
        return;
    }

    UMHPlayerStatComponent* StatComponent = GetOrCreatePlayerStatComponent();

    if (!IsValid(StatComponent))
    {
        if (!bNewIsRun)
        {
            ChangeMaxWalkSpeed(false);
        }

        return;
    }

    if (bNewIsRun)
    {
        if (!StatComponent->HasStaminaAbove(0.0))
        {
            return;
        }

        StatComponent->StartSprintDrain();
        if (!StatComponent->HasStaminaAbove(0.0))
        {
            return;
        }
    }
    else
    {
        StatComponent->StartStaminaRecovery();
    }

    ChangeMaxWalkSpeed(bNewIsRun);
}

// Stamina event handlers
void AMHPlayerCharacter::HandleSprintExhausted()
{
    ChangeMaxWalkSpeed(false);
}

// Movement speed event handlers
void AMHPlayerCharacter::HandleMoveSpeedChanged(double /*NewMultiplier*/)
{
    RefreshMovementSpeed();
}

// Damage processing
void AMHPlayerCharacter::TakeDamageProcess_Implementation(double AppliedDamage)
{
    if (!HasAuthority())
    {
        return;
    }

    UMHPlayerStatComponent* StatComponent = GetOrCreatePlayerStatComponent();

    if (!IsValid(StatComponent))
    {
        return;
    }

    bIsDead = StatComponent->ApplyDamageToHealth(AppliedDamage);

    if (bIsDead && IsValid(AttackSlotComponent))
    {
        AttackSlotComponent->ReleaseAllAttackSlots();
    }
}
