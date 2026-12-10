#include "Components/MHCharacterGrowthComponent.h"
#include "Components/MHCombatStatComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"

UMHCharacterGrowthComponent::UMHCharacterGrowthComponent()
{
    SetIsReplicatedByDefault(true);
}

void UMHCharacterGrowthComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(UMHCharacterGrowthComponent, TotalExperience, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(UMHCharacterGrowthComponent, InvestedAttributes, COND_OwnerOnly);
}

void UMHCharacterGrowthComponent::BeginPlay()
{
    Super::BeginPlay();
    if (auto* State = Cast<APlayerState>(GetOwner()); State && State->HasAuthority())
    {
        State->OnPawnSet.AddUniqueDynamic(this, &UMHCharacterGrowthComponent::OnPawnChanged);
        OnPawnChanged(State, State->GetPawn(), nullptr);
    }
}

void UMHCharacterGrowthComponent::OnPawnChanged(APlayerState* State, APawn* NewPawn, APawn* OldPawn)
{
    if (auto* Stats = NewPawn ? NewPawn->FindComponentByClass<UMHCombatStatComponent>() : nullptr)
    {
        Stats->ApplyInvestedVitality(InvestedAttributes.Vitality);
    }
}

int32 UMHCharacterGrowthComponent::GetInvestedAttribute(EMHPrimaryAttribute Attribute) const
{
    switch (Attribute)
    {
    case EMHPrimaryAttribute::Strength: return InvestedAttributes.Strength;
    case EMHPrimaryAttribute::Dexterity: return InvestedAttributes.Dexterity;
    case EMHPrimaryAttribute::Vitality: return InvestedAttributes.Vitality;
    case EMHPrimaryAttribute::Intelligence: return InvestedAttributes.Intelligence;
    default: return 0;
    }
}

bool UMHCharacterGrowthComponent::SetInvestedAttributes(const FMHPrimaryAttributeValues& NewValues)
{
    auto* State = Cast<APlayerState>(GetOwner());
    if (!State || !State->HasAuthority() || NewValues.Strength < 0 || NewValues.Dexterity < 0 ||
        NewValues.Vitality < 0 || NewValues.Intelligence < 0)
    {
        return false;
    }
    const int64 TotalInvestment = static_cast<int64>(NewValues.Strength) + NewValues.Dexterity +
        NewValues.Vitality + NewValues.Intelligence;
    if (TotalInvestment > (GetCharacterLevel() - 1) * PointsPerLevel)
    {
        return false;
    }
    InvestedAttributes = NewValues;
    OnPawnChanged(State, State->GetPawn(), nullptr);
    return true;
}

int64 UMHCharacterGrowthComponent::ExperienceThreshold(int32 Level) const
{
    return static_cast<int64>(FMath::Max(1, ExperienceStep)) * Level * (Level - 1) / 2;
}

int32 UMHCharacterGrowthComponent::GetCharacterLevel() const
{
    int32 Low = 1;
    int32 High = MaxLevel;
    while (Low < High)
    {
        const int32 Mid = (Low + High + 1) / 2;
        if (ExperienceThreshold(Mid) <= TotalExperience)
        {
            Low = Mid;
        }
        else
        {
            High = Mid - 1;
        }
    }
    return Low;
}

int32 UMHCharacterGrowthComponent::GetAvailableAttributePoints() const
{
    return (GetCharacterLevel() - 1) * PointsPerLevel - InvestedAttributes.Strength -
        InvestedAttributes.Dexterity - InvestedAttributes.Vitality - InvestedAttributes.Intelligence;
}

void UMHCharacterGrowthComponent::GrantExperience(int32 Amount)
{
    if (GetOwner() && GetOwner()->HasAuthority() && Amount > 0)
    {
        TotalExperience = FMath::Min(TotalExperience + Amount, ExperienceThreshold(MaxLevel));
        GetOwner()->ForceNetUpdate();
    }
}

void UMHCharacterGrowthComponent::ServerAllocateAttributePoint_Implementation(EMHPrimaryAttribute Attribute)
{
    if (GetAvailableAttributePoints() <= 0)
    {
        return;
    }
    FMHPrimaryAttributeValues Updated = InvestedAttributes;
    switch (Attribute)
    {
    case EMHPrimaryAttribute::Strength: ++Updated.Strength; break;
    case EMHPrimaryAttribute::Dexterity: ++Updated.Dexterity; break;
    case EMHPrimaryAttribute::Vitality: ++Updated.Vitality; break;
    case EMHPrimaryAttribute::Intelligence: ++Updated.Intelligence; break;
    default: return;
    }
    SetInvestedAttributes(Updated);
    GetOwner()->ForceNetUpdate();
}
