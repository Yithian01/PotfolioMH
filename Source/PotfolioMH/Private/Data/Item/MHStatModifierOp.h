#pragma once

#include "CoreMinimal.h"
#include "MHStatModifierOp.generated.h"

UENUM(BlueprintType)
enum class EMHStatModifierOp : uint8
{
    Flat = 0 UMETA(DisplayName = "Flat", ToolTip = "고정 수치 가산"),
    AddPercent = 1 UMETA(DisplayName = "AddPercent", ToolTip = "같은 스탯의 퍼센트들을 합한 뒤 한 번 적용")
};
