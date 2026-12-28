#include "Components/Growth/MHGrowthComponent.h"

#include "Algo/BinarySearch.h"
#include "Components/Stats/MHPlayerStatComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "Curves/CurveFloat.h"
#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"

UMHGrowthComponent::UMHGrowthComponent()
{
    SetIsReplicatedByDefault(true);
}

void UMHGrowthComponent::BeginPlay()
{
    RebuildExperienceThresholds();

    Super::BeginPlay();

    APlayerState* State = Cast<APlayerState>(GetOwner());
    if (!IsValid(State) || !State->HasAuthority())
    {
        return;
    }

    RefreshPlayerLevel();

    State->OnPawnSet.AddUniqueDynamic(
        this,
        &UMHGrowthComponent::HandlePawnSet
    );

    HandlePawnSet(State, State->GetPawn(), nullptr);
}


void UMHGrowthComponent::GetExperienceProgress(int32& Level, int64& Current, int64& Required, bool& bMax) const
{
    CalculateLevelProgress(EarnedExperience, Level, Current, Required, bMax);
}

int32 UMHGrowthComponent::GetUnspentAttributePoints() const
{
    int32 Level;
    int64 Current;
    int64 Required;
    bool bMax;
    GetExperienceProgress(Level, Current, Required, bMax);

    // Derive earned points from attained levels so rebuilding or reloading cannot award them twice.
    const int64 Earned = static_cast<int64>(Level - 1) * AttributePointsPerLevel;
    const int64 Spent = static_cast<int64>(AllocatedAttributes.Strength) + AllocatedAttributes.Dexterity
        + AllocatedAttributes.Vitality + AllocatedAttributes.Intelligence;
    return static_cast<int32>(FMath::Clamp<int64>(Earned - Spent, 0, MAX_int32));
}

int32 UMHGrowthComponent::GetExperienceCeiling() const
{
    if (ExperienceThresholds.IsEmpty())
    {
        return 0;
    }
    return ExperienceThresholds.Last();
}

void UMHGrowthComponent::AwardExperience(int32 Amount)
{
    if (Amount <= 0 || !GetOwner() || !GetOwner()->HasAuthority())
    {
        return;
    }

    if (ExperienceThresholds.IsEmpty())
    {
        RebuildExperienceThresholds();
    }

    const int32 NewTotal = static_cast<int32>(
        FMath::Min<int64>(
            static_cast<int64>(EarnedExperience) + Amount,
            GetExperienceCeiling()
        )
        );

    if (NewTotal == EarnedExperience)
    {
        return;
    }

    EarnedExperience = NewTotal;

    RefreshPlayerLevel();

    ExperienceChanged.Broadcast();

    GetOwner()->ForceNetUpdate();
}

bool UMHGrowthComponent::RestoreEntryExperience(int64 TotalExperience, int32 ExpectedLevel)
{
    if (!IsValid(GetOwner()) || !GetOwner()->HasAuthority() || TotalExperience < 0)
    {
        return false;
    }

    if (ExperienceThresholds.IsEmpty())
    {
        RebuildExperienceThresholds();
    }
    if (TotalExperience > GetExperienceCeiling())
    {
        return false;
    }

    int32 Level = 1;
    int64 Current = 0;
    int64 Required = 0;
    bool bMax = false;
    CalculateLevelProgress(static_cast<int32>(TotalExperience), Level, Current, Required, bMax);
    if (Level != ExpectedLevel)
    {
        return false;
    }

    EarnedExperience = static_cast<int32>(TotalExperience);
    RefreshPlayerLevel();
    ExperienceChanged.Broadcast();
    GetOwner()->ForceNetUpdate();
    return true;
}

void UMHGrowthComponent::RestoreInvestments(const FMHPrimaryAttributeValues& Saved)
{
    if (GetOwner() && GetOwner()->HasAuthority())
    {
        AllocatedAttributes = Saved;

        GetOwner()->ForceNetUpdate();

        NotifyAttributePointsChanged();
    }
}

void UMHGrowthComponent::RequestAllocateAttributePoint_Implementation(EMHPrimaryAttribute Attribute)
{
    if (!GetOwner() || !GetOwner()->HasAuthority() || GetUnspentAttributePoints() < 1)
        return;

    FMHPrimaryAttributeValues Updated = AllocatedAttributes;
    int32* Value;
    switch (Attribute)
    {
    case EMHPrimaryAttribute::Strength:     Value = &Updated.Strength; break;
    case EMHPrimaryAttribute::Dexterity:    Value = &Updated.Dexterity; break;
    case EMHPrimaryAttribute::Vitality:     Value = &Updated.Vitality; break;
    case EMHPrimaryAttribute::Intelligence: Value = &Updated.Intelligence; break;
    default: return;
    }
    if (*Value == MAX_int32)
        return;

    ++(*Value);
    ApplyAllocatedAttributes(Updated);
}

void UMHGrowthComponent::CalculateLevelProgress(int32 Experience, int32& Level, int64& CurrentEXP,
    int64& RequiredEXP, bool& IsMaxLevel) const
{
    Level = 1;
    CurrentEXP = 0;
    RequiredEXP = 0;
    IsMaxLevel = false;
    if (ExperienceThresholds.IsEmpty())
        return;

    if (ExperienceThresholds.Num() == 1 || Experience >= ExperienceThresholds[MaximumLevel - 1])
    {
        Level = FMath::Max(1, MaximumLevel);
        CurrentEXP = 1;
        RequiredEXP = 1;
        IsMaxLevel = true;
        return;
    }

    const int32 Next = FMath::Max(1, Algo::UpperBound(ExperienceThresholds, Experience));
    Level = Next;
    const int32 Start = ExperienceThresholds[Next - 1];
    CurrentEXP = static_cast<int64>(Experience) - Start;
    RequiredEXP = ExperienceThresholds[Next] - Start;
}

void UMHGrowthComponent::RebuildExperienceThresholds()
{
    ExperienceThresholds.Reset();
    ExperienceThresholds.Add(0);

    // The existing curve uses time 0 for the cost of advancing from level 1.
    for (int32 Index = 0; Index < MaximumLevel; ++Index)
    {
        float Cost = 0.0f;
        if (ExperienceCurve)
        {
            Cost = ExperienceCurve->GetFloatValue(Index);
        }
        const int64 Step = FMath::Max<int64>(1, FMath::RoundToInt64(Cost));
        const int64 Remaining = MAX_int32 - ExperienceThresholds.Last();
        ExperienceThresholds.Add(ExperienceThresholds.Last() + static_cast<int32>(FMath::Min(Step, Remaining)));
    }
}

void UMHGrowthComponent::RefreshPlayerLevel()
{
    if (!IsValid(GetOwner()) || !GetOwner()->HasAuthority())
    {
        return;
    }

    if (ExperienceThresholds.IsEmpty())
    {
        return;
    }

    int32 NewLevel = 1;
    int64 CurrentEXP = 0;
    int64 RequiredEXP = 0;
    bool bMaxLevel = false;

    GetExperienceProgress(
        NewLevel,
        CurrentEXP,
        RequiredEXP,
        bMaxLevel
    );

    if (PlayerLevel == NewLevel)
    {
        return;
    }

    const int32 PreviousLevel = PlayerLevel;

    PlayerLevel = NewLevel;

    PlayerLevelChanged.Broadcast(
        PreviousLevel,
        PlayerLevel
    );

    NotifyAttributePointsChanged();
}

void UMHGrowthComponent::ApplyAllocatedAttributes(const FMHPrimaryAttributeValues& NewValues)
{
    const bool bVitalityChanged = NewValues.Vitality != AllocatedAttributes.Vitality;

    AllocatedAttributes = NewValues;

    GetOwner()->ForceNetUpdate();

    NotifyAttributePointsChanged();

    const auto* State = Cast<APlayerState>(GetOwner());
    if (!State || !State->GetPawn())
    {
        return;
    }

    if (auto* Stats = State->GetPawn()->FindComponentByClass<UMHPlayerStatComponent>())
    {
        if (bVitalityChanged)
            Stats->ApplyInvestedVitality(NewValues.Vitality);

        Stats->RefreshFromGrowth(*this);
    }
}

void UMHGrowthComponent::NotifyAttributePointsChanged()
{
    AttributePointsChanged.Broadcast(GetUnspentAttributePoints());
}

void UMHGrowthComponent::HandlePawnSet(APlayerState* State, APawn* NewPawn, APawn* OldPawn)
{
    if (!NewPawn)
        return;

    if (auto* Stats = NewPawn->FindComponentByClass<UMHPlayerStatComponent>())
        Stats->RefreshFromGrowth(*this);
}

void UMHGrowthComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(UMHGrowthComponent, PlayerLevel);
    DOREPLIFETIME_CONDITION(UMHGrowthComponent, EarnedExperience, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(UMHGrowthComponent, AllocatedAttributes, COND_OwnerOnly);
}

void UMHGrowthComponent::OnRep_PlayerLevel(int32 PreviousLevel)
{
    PlayerLevelChanged.Broadcast(PreviousLevel, PlayerLevel);
}

void UMHGrowthComponent::OnRep_EarnedExperience()
{
    if (ExperienceThresholds.IsEmpty())
    {
        RebuildExperienceThresholds();

    }

    ExperienceChanged.Broadcast();

    NotifyAttributePointsChanged();
}

void UMHGrowthComponent::OnRep_AllocatedAttributes()
{
    NotifyAttributePointsChanged();
}
