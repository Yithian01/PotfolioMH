#pragma once

#include "Blueprint/UserWidget.h"
#include "Data/Character/MHPrimaryAttribute.h"
#include "MHInventoryWidget.generated.h"

class UButton;
class UTextBlock;
class UMHCharacterGrowthComponent;

UCLASS(Abstract)
class POTFOLIOMH_API UMHInventoryWidget : public UUserWidget
{
    GENERATED_BODY()

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeTick(const FGeometry& Geometry, float DeltaTime) override;

private:
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UButton> StrengthButton;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UButton> DexterityButton;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UButton> VitalityButton;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UButton> EnergyButton;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UTextBlock> AttributeSummary;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UTextBlock> StrengthValue;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UTextBlock> DexterityValue;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UTextBlock> VitalityValue;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UTextBlock> EnergyValue;

    UFUNCTION() void SpendStrength();
    UFUNCTION() void SpendDexterity();
    UFUNCTION() void SpendVitality();
    UFUNCTION() void SpendEnergy();
    UMHCharacterGrowthComponent* GetGrowth() const;
    void Spend(EMHPrimaryAttribute Attribute);

    double DisplayedAttackPower = -1.0;
    int64 DisplayedExperience = -1;
    int32 DisplayedLevel = -1;
    int32 DisplayedPoints = -1;
    FMHPrimaryAttributeValues DisplayedInvestment;
};
