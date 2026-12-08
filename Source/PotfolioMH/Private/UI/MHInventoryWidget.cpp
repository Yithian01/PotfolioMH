#include "UI/MHInventoryWidget.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Data/Character/MHCharacterGrowthComponent.h"
#include "Data/Character/MHStatComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"

UMHCharacterGrowthComponent* UMHInventoryWidget::GetGrowth() const
{
    const APlayerController* Owner = GetOwningPlayer();
    const APlayerState* State = Owner ? Owner->GetPlayerState<APlayerState>() : nullptr;
    return State ? State->FindComponentByClass<UMHCharacterGrowthComponent>() : nullptr;
}

void UMHInventoryWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    StrengthButton->OnClicked.AddDynamic(this, &ThisClass::SpendStrength);
    DexterityButton->OnClicked.AddDynamic(this, &ThisClass::SpendDexterity);
    VitalityButton->OnClicked.AddDynamic(this, &ThisClass::SpendVitality);
    EnergyButton->OnClicked.AddDynamic(this, &ThisClass::SpendEnergy);
}

void UMHInventoryWidget::NativeTick(const FGeometry& Geometry, float DeltaTime)
{
    Super::NativeTick(Geometry, DeltaTime);
    const auto* Growth = GetGrowth();
    const int32 Level = Growth ? Growth->GetCharacterLevel() : 0;
    const int32 Points = Growth ? Growth->GetAvailableAttributePoints() : 0;
    const int64 Experience = Growth ? Growth->TotalExperience : 0;
    const double AttackPower = UMHStatComponent::GetPhysicalAttackPower(GetOwningPlayerPawn());
    if (AttackPower != DisplayedAttackPower || Level != DisplayedLevel || Points != DisplayedPoints || Experience != DisplayedExperience)
    {
        DisplayedAttackPower = AttackPower;
        DisplayedLevel = Level;
        DisplayedPoints = Points;
        DisplayedExperience = Experience;
        AttributeSummary->SetText(Growth ? FText::Format(
            NSLOCTEXT("MHInventory", "PointSummaryWithAttack", "레벨 {0}   ·   EXP {1}   ·   남은 포인트 {2}\n물리 공격력 {3}"), Level, Experience, Points, AttackPower)
            : NSLOCTEXT("MHInventory", "WaitingForGrowth", "캐릭터 정보를 불러오는 중"));
        for (UButton* Button : {StrengthButton.Get(), DexterityButton.Get(), VitalityButton.Get(), EnergyButton.Get()})
        {
            Button->SetIsEnabled(Points > 0);
        }
    }

    const auto UpdateValue = [](UTextBlock* Text, int32& Displayed, int32 Value)
    {
        if (Value != Displayed)
        {
            Text->SetText(FText::AsNumber(Value));
            Displayed = Value;
        }
    };
    const FMHPrimaryAttributeValues Values = Growth ? Growth->InvestedAttributes : FMHPrimaryAttributeValues{};
    UpdateValue(StrengthValue, DisplayedInvestment.Strength, Values.Strength);
    UpdateValue(DexterityValue, DisplayedInvestment.Dexterity, Values.Dexterity);
    UpdateValue(VitalityValue, DisplayedInvestment.Vitality, Values.Vitality);
    UpdateValue(EnergyValue, DisplayedInvestment.Energy, Values.Energy);
}

void UMHInventoryWidget::Spend(EMHPrimaryAttribute Attribute)
{
    if (auto* Growth = GetGrowth(); Growth && Growth->GetAvailableAttributePoints() > 0)
    {
        Growth->ServerAllocateAttributePoint(Attribute);
    }
}

void UMHInventoryWidget::SpendStrength() { Spend(EMHPrimaryAttribute::Strength); }
void UMHInventoryWidget::SpendDexterity() { Spend(EMHPrimaryAttribute::Dexterity); }
void UMHInventoryWidget::SpendVitality() { Spend(EMHPrimaryAttribute::Vitality); }
void UMHInventoryWidget::SpendEnergy() { Spend(EMHPrimaryAttribute::Energy); }
