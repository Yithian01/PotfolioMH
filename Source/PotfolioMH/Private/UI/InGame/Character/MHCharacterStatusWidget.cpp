#include "UI/InGame/Character/MHCharacterStatusWidget.h"

#include "Components/Growth/MHGrowthComponent.h"
#include "Components/Stats/Player/MHPlayerStatComponent.h"
#include "GameFramework/Pawn.h"
#include "Player/MHInGamePlayerController.h"
#include "Data/Character/MHPrimaryAttribute.h"
#include "Data/Combat/MHDamageKind.h"
#include "Player/MHInGamePlayerState.h"
#include "Data/Character/MHCharacterIdentity.h"
#include "Data/Character/MHCharacterClass.h"

#include "Components/Button.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"


void UMHCharacterStatusWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	BTN_Strength->OnClicked.AddDynamic(
		this,
		&ThisClass::HandleStrengthClicked
	);

	BTN_Dexterity->OnClicked.AddDynamic(
		this,
		&ThisClass::HandleDexterityClicked
	);

	BTN_Vitality->OnClicked.AddDynamic(
		this,
		&ThisClass::HandleVitalityClicked
	);

	BTN_Intelligence->OnClicked.AddDynamic(
		this,
		&ThisClass::HandleIntelligenceClicked
	);
}

void UMHCharacterStatusWidget::NativeConstruct()
{
	Super::NativeConstruct();

	UnbindComponents();

	AMHInGamePlayerController* Controller = Cast<AMHInGamePlayerController>(GetOwningPlayer());

	if (!IsValid(Controller) || !Controller->IsLocalController())
	{
		return;
	}

	BoundController = Controller;

	Controller->OnLocalGrowthChanged().AddUObject(
		this,
		&ThisClass::BindPlayerState
	);

	Controller->GetOnNewPawnNotifier().AddUObject(
		this,
		&ThisClass::BindPlayerStatComponent
	);

	BindPlayerState();

	BindPlayerStatComponent(Controller->GetPawn());
}

void UMHCharacterStatusWidget::NativeDestruct()
{
	UnbindComponents();

	Super::NativeDestruct();
}

void UMHCharacterStatusWidget::BindPlayerState()
{
	AMHInGamePlayerState* State = nullptr;

	if (BoundController.IsValid())
	{
		State = BoundController->GetPlayerState<AMHInGamePlayerState>();
	}

	if (BoundPlayerState.Get() != State)
	{
		UnbindPlayerState();

		BoundPlayerState = State;

		if (BoundPlayerState.IsValid())
		{
			BoundPlayerState->OnCharacterIdentityChanged().AddUObject(
				this,
				&ThisClass::RefreshCharacterIdentity
			);
		}
	}

	RefreshCharacterIdentity();

	BindGrowthComponent();
}

void UMHCharacterStatusWidget::BindGrowthComponent()
{
	UMHGrowthComponent* Growth = nullptr;

	if (BoundController.IsValid())
	{
		Growth = BoundController->GetReadyGrowth();
	}

	if (BoundGrowth.Get() == Growth && IsValid(Growth))
	{
		return;
	}

	UnbindGrowthComponent();

	BoundGrowth = Growth;

	if (BoundGrowth.IsValid())
	{
		BoundGrowth->OnExperienceChanged().AddUObject(
			this,
			&ThisClass::RefreshExperience
		);

		BoundGrowth->OnPlayerLevelChanged().AddUObject(
			this,
			&ThisClass::HandlePlayerLevelChanged
		);

		BoundGrowth->OnAttributePointsChanged().AddUObject(
			this,
			&ThisClass::RefreshAttributePoints
		);
	}

	RefreshGrowth();
}

void UMHCharacterStatusWidget::BindPlayerStatComponent(APawn* NewPawn)
{
	UMHPlayerStatComponent* PlayerStat = nullptr;

	if (IsValid(NewPawn))
	{
		PlayerStat = NewPawn->FindComponentByClass<UMHPlayerStatComponent>();
	}

	if (BoundPlayerStat.Get() == PlayerStat && IsValid(PlayerStat))
	{
		return;
	}

	UnbindPlayerStatComponent();

	BoundPlayerStat = PlayerStat;

	if (BoundPlayerStat.IsValid())
	{
		BoundPlayerStat->OnHealthChangedNative().AddUObject(
			this,
			&ThisClass::RefreshHealth
		);

		BoundPlayerStat->OnManaChangedNative().AddUObject(
			this,
			&ThisClass::RefreshMana
		);

		BoundPlayerStat->OnStaminaChangedNative().AddUObject(
			this,
			&ThisClass::RefreshStamina
		);

		BoundPlayerStat->OnPrimaryAttributesChanged.AddDynamic(
			this,
			&ThisClass::HandlePrimaryAttributesChanged
		);

		BoundPlayerStat->OnCombatStatsChanged().AddUObject(
			this,
			&ThisClass::RefreshCombatStats
		);

		BoundPlayerStat->OnAttackSpeedChangedNative().AddUObject(
			this,
			&ThisClass::RefreshAttackSpeed
		);

		BoundPlayerStat->OnMoveSpeedChangedNative().AddUObject(
			this,
			&ThisClass::RefreshMoveSpeed
		);

		BoundPlayerStat->OnCastSpeedChangedNative().AddUObject(
			this,
			&ThisClass::RefreshCastSpeed
		);

	}

	RefreshResources();

	RefreshPrimaryAttributes();

	RefreshCombatStats();

	RefreshSpeedStats();
}

void UMHCharacterStatusWidget::UnbindPlayerState()
{
	if (BoundPlayerState.IsValid())
	{
		BoundPlayerState->OnCharacterIdentityChanged().RemoveAll(this);
	}

	BoundPlayerState.Reset();
}

void UMHCharacterStatusWidget::UnbindGrowthComponent()
{
	if (BoundGrowth.IsValid())
	{
		BoundGrowth->OnExperienceChanged().RemoveAll(this);

		BoundGrowth->OnPlayerLevelChanged().RemoveAll(this);

		BoundGrowth->OnAttributePointsChanged().RemoveAll(this);
	}

	BoundGrowth.Reset();
}

void UMHCharacterStatusWidget::UnbindPlayerStatComponent()
{
	if (BoundPlayerStat.IsValid())
	{
		BoundPlayerStat->OnHealthChangedNative().RemoveAll(this);

		BoundPlayerStat->OnManaChangedNative().RemoveAll(this);

		BoundPlayerStat->OnStaminaChangedNative().RemoveAll(this);

		BoundPlayerStat->OnPrimaryAttributesChanged.RemoveDynamic(
			this,
			&ThisClass::HandlePrimaryAttributesChanged
		);

		BoundPlayerStat->OnCombatStatsChanged().RemoveAll(this);

		BoundPlayerStat->OnAttackSpeedChangedNative().RemoveAll(this);

		BoundPlayerStat->OnMoveSpeedChangedNative().RemoveAll(this);

		BoundPlayerStat->OnCastSpeedChangedNative().RemoveAll(this);
	}

	BoundPlayerStat.Reset();
}


void UMHCharacterStatusWidget::UnbindComponents()
{
	if (BoundController.IsValid())
	{
		BoundController->OnLocalGrowthChanged().RemoveAll(this);

		BoundController->GetOnNewPawnNotifier().RemoveAll(this);
	}

	UnbindPlayerState();

	UnbindGrowthComponent();

	UnbindPlayerStatComponent();

	BoundController.Reset();
}

void UMHCharacterStatusWidget::RefreshCharacterIdentity()
{
	if (!BoundPlayerState.IsValid())
	{
		CharacterName->SetText(FText::GetEmpty());

		ClassName->SetText(FText::GetEmpty());

		return;
	}

	const FMHCharacterIdentity& Identity =
		BoundPlayerState->GetCharacterIdentity();

	CharacterName->SetText(
		FText::FromString(Identity.DisplayName)
	);

	ClassName->SetText(
		MHCharacterClass::ToDisplayText(Identity.CharacterClass)
	);
}

void UMHCharacterStatusWidget::RefreshGrowth()
{
	if (!BoundGrowth.IsValid())
	{
		Level->SetText(FText::FromString(TEXT("Lv. -")));

		Value_Experience->SetText(FText::GetEmpty());
		PB_Experience->SetPercent(0.0f);

		RefreshAttributePoints(0);

		return;
	}

	RefreshPlayerLevel(BoundGrowth->GetPlayerLevel());

	RefreshExperience();

	RefreshAttributePoints(
		BoundGrowth->GetUnspentAttributePoints()
	);
}

void UMHCharacterStatusWidget::RefreshExperience()
{
	if (!BoundGrowth.IsValid())
	{
		return;
	}

	int32 CurrentLevel;
	int64 CurrentExperience;
	int64 RequiredExperience;
	bool bMaxLevel;

	BoundGrowth->GetExperienceProgress(
		CurrentLevel,
		CurrentExperience,
		RequiredExperience,
		bMaxLevel
	);

	if (bMaxLevel)
	{
		Value_Experience->SetText(
			FText::FromString(TEXT("MAX"))
		);

		PB_Experience->SetPercent(1.0f);

		return;
	}

	Value_Experience->SetText(
		FText::Format(
			NSLOCTEXT("CharacterStatus", "Experience", "{0} / {1}"),
			FText::AsNumber(CurrentExperience),
			FText::AsNumber(RequiredExperience)
		)
	);

	float Percent = 0.0f;

	if (RequiredExperience > 0)
	{
		Percent =
			static_cast<float>(CurrentExperience) /
			static_cast<float>(RequiredExperience);
	}

	PB_Experience->SetPercent(
		FMath::Clamp(Percent, 0.0f, 1.0f)
	);
}

void UMHCharacterStatusWidget::RefreshPlayerLevel(int32 NewLevel)
{
	Level->SetText(
		FText::Format(
			NSLOCTEXT("CharacterStatus", "Level", "Lv. {0}"),
			FText::AsNumber(NewLevel)
		)
	);
}

void UMHCharacterStatusWidget::RefreshAttributePoints(int32 Available)
{
	AvailablePoints->SetText(
		FText::Format(
			NSLOCTEXT(
				"CharacterStatus",
				"AvailablePoints",
				"남은 포인트  {0}"
			),
			FText::AsNumber(Available)
		)
	);

	const bool bCanAllocate = Available > 0;

	BTN_Strength->SetIsEnabled(bCanAllocate);
	BTN_Dexterity->SetIsEnabled(bCanAllocate);
	BTN_Vitality->SetIsEnabled(bCanAllocate);
	BTN_Intelligence->SetIsEnabled(bCanAllocate);
}

void UMHCharacterStatusWidget::HandlePlayerLevelChanged(int32 PreviousLevel, int32 NewLevel)
{
	RefreshPlayerLevel(NewLevel);
}

void UMHCharacterStatusWidget::RefreshResources()
{
	if (!BoundPlayerStat.IsValid())
	{
		RefreshHealth(0.0, 0.0);

		RefreshMana(0.0, 0.0);

		RefreshStamina(0.0, 0.0);

		return;
	}

	RefreshHealth(
		BoundPlayerStat->GetCurrentHp(),
		BoundPlayerStat->GetMaxHp()
	);

	RefreshMana(
		BoundPlayerStat->GetCurrentMana(),
		BoundPlayerStat->GetMaxMana()
	);

	RefreshStamina(
		BoundPlayerStat->GetCurrentStamina(),
		BoundPlayerStat->GetMaxStamina()
	);
}

void UMHCharacterStatusWidget::RefreshHealth(double Current, double Maximum)
{
	UpdateResourceDisplay(
		Value_Health,
		PB_Health,
		Current,
		Maximum
	);
}

void UMHCharacterStatusWidget::RefreshMana(double Current, double Maximum)
{
	UpdateResourceDisplay(
		Value_Mana,
		PB_Mana,
		Current,
		Maximum
	);
}

void UMHCharacterStatusWidget::RefreshStamina(double Current, double Maximum)
{
	UpdateResourceDisplay(
		Value_Stamina,
		PB_Stamina,
		Current,
		Maximum
	);
}

void UMHCharacterStatusWidget::UpdateResourceDisplay(UTextBlock* ValueText, UProgressBar* ProgressBar, double Current, double Maximum)
{
	if (!IsValid(ValueText) || !IsValid(ProgressBar))
	{
		return;
	}

	if (Maximum <= 0.0)
	{
		ValueText->SetText(FText::GetEmpty());

		ProgressBar->SetPercent(0.0f);

		return;
	}

	ValueText->SetText(
		FText::Format(
			NSLOCTEXT("CharacterStatus", "Resource", "{0} / {1}"),
			FText::AsNumber(FMath::RoundToInt64(Current)),
			FText::AsNumber(FMath::RoundToInt64(Maximum))
		)
	);

	const double Percent = Current / Maximum;

	ProgressBar->SetPercent(
		static_cast<float>(FMath::Clamp(Percent, 0.0, 1.0))
	);
}

void UMHCharacterStatusWidget::RefreshPrimaryAttributes()
{
	if (!BoundPlayerStat.IsValid())
	{
		Value_Strength->SetText(FText::GetEmpty());
		Value_Dexterity->SetText(FText::GetEmpty());
		Value_Vitality->SetText(FText::GetEmpty());
		Value_Intelligence->SetText(FText::GetEmpty());

		return;
	}

	int32 Strength = 0;
	int32 Dexterity = 0;
	int32 Vitality = 0;
	int32 Intelligence = 0;

	BoundPlayerStat->GetCurrentPrimaryAttribute(
		EMHPrimaryAttribute::Strength,
		Strength
	);

	BoundPlayerStat->GetCurrentPrimaryAttribute(
		EMHPrimaryAttribute::Dexterity,
		Dexterity
	);

	BoundPlayerStat->GetCurrentPrimaryAttribute(
		EMHPrimaryAttribute::Vitality,
		Vitality
	);

	BoundPlayerStat->GetCurrentPrimaryAttribute(
		EMHPrimaryAttribute::Intelligence,
		Intelligence
	);

	Value_Strength->SetText(FText::AsNumber(Strength));
	Value_Dexterity->SetText(FText::AsNumber(Dexterity));
	Value_Vitality->SetText(FText::AsNumber(Vitality));
	Value_Intelligence->SetText(FText::AsNumber(Intelligence));
}

void UMHCharacterStatusWidget::HandlePrimaryAttributesChanged(bool bNewPrimary)
{
	RefreshPrimaryAttributes();
}

void UMHCharacterStatusWidget::RefreshCombatStats()
{
	if (!BoundPlayerStat.IsValid())
	{
		Value_PhysicalAttack->SetText(FText::GetEmpty());
		Value_MagicAttack->SetText(FText::GetEmpty());
		Value_PhysicalDefense->SetText(FText::GetEmpty());
		Value_MagicDefense->SetText(FText::GetEmpty());

		return;
	}

	const double PhysicalAttack =
		BoundPlayerStat->GetAttackPower(EMHDamageKind::Physical);

	const double MagicAttack =
		BoundPlayerStat->GetAttackPower(EMHDamageKind::Magical);

	const double PhysicalDefense =
		BoundPlayerStat->GetDefensePower(EMHDamageKind::Physical);

	const double MagicDefense =
		BoundPlayerStat->GetDefensePower(EMHDamageKind::Magical);

	Value_PhysicalAttack->SetText(
		FText::AsNumber(FMath::RoundToInt64(PhysicalAttack))
	);

	Value_MagicAttack->SetText(
		FText::AsNumber(FMath::RoundToInt64(MagicAttack))
	);

	Value_PhysicalDefense->SetText(
		FText::AsNumber(FMath::RoundToInt64(PhysicalDefense))
	);

	Value_MagicDefense->SetText(
		FText::AsNumber(FMath::RoundToInt64(MagicDefense))
	);
}

void UMHCharacterStatusWidget::RefreshSpeedStats()
{
	if (!BoundPlayerStat.IsValid())
	{
		Value_AttackSpeed->SetText(FText::GetEmpty());
		Value_MoveSpeed->SetText(FText::GetEmpty());
		Value_CastSpeed->SetText(FText::GetEmpty());

		return;
	}

	RefreshAttackSpeed(BoundPlayerStat->GetAttackSpeedMultiplier());

	RefreshMoveSpeed(BoundPlayerStat->GetMoveSpeedMultiplier());

	RefreshCastSpeed(BoundPlayerStat->GetCastSpeedMultiplier());
}

void UMHCharacterStatusWidget::RefreshAttackSpeed(double Multiplier)
{
	UpdateSpeedDisplay(Value_AttackSpeed, Multiplier);
}

void UMHCharacterStatusWidget::RefreshMoveSpeed(double Multiplier)
{
	UpdateSpeedDisplay(Value_MoveSpeed, Multiplier);
}

void UMHCharacterStatusWidget::RefreshCastSpeed(double Multiplier)
{
	UpdateSpeedDisplay(Value_CastSpeed, Multiplier);
}

void UMHCharacterStatusWidget::UpdateSpeedDisplay(UTextBlock* ValueText, double Multiplier)
{
	if (!IsValid(ValueText))
	{
		return;
	}

	FNumberFormattingOptions FormatOptions;

	FormatOptions.SetMinimumFractionalDigits(0);
	FormatOptions.SetMaximumFractionalDigits(1);
	
	ValueText->SetText(FText::AsPercent(Multiplier, &FormatOptions));
}

void UMHCharacterStatusWidget::RequestAllocateAttribute(EMHPrimaryAttribute Attribute)
{
	if (!BoundGrowth.IsValid())
	{
		return;
	}

	if (BoundGrowth->GetUnspentAttributePoints() <= 0)
	{
		return;
	}

	BoundGrowth->RequestAllocateAttributePoint(Attribute);
}

void UMHCharacterStatusWidget::HandleStrengthClicked()
{
	RequestAllocateAttribute(EMHPrimaryAttribute::Strength);
}

void UMHCharacterStatusWidget::HandleDexterityClicked()
{
	RequestAllocateAttribute(EMHPrimaryAttribute::Dexterity);
}

void UMHCharacterStatusWidget::HandleVitalityClicked()
{
	RequestAllocateAttribute(EMHPrimaryAttribute::Vitality);
}

void UMHCharacterStatusWidget::HandleIntelligenceClicked()
{
	RequestAllocateAttribute(EMHPrimaryAttribute::Intelligence);
}
