#pragma once

#include "CoreMinimal.h"
#include "UI/UI_Utility/LB_QuickSlotTextStyle.h"
#include "LB_QuickSlotCooldownStyle.generated.h"

class UMaterialInterface;

/** 스킬 퀵슬롯의 쿨타임 / 코스트 부족 표시 설정. ULB_QuickSlotPanel에서 한 번 정하면 스킬 4칸에 적용 */
USTRUCT(BlueprintType)
struct LB_API FLB_QuickSlotCooldownStyle
{
	GENERATED_BODY()

	FLB_QuickSlotCooldownStyle()
	{
		// 남은 초 숫자 기본 위치: 칸 한가운데
		TextStyle.Justification = ETextJustify::Center;
		TextStyle.HAlign = HAlign_Center;
		TextStyle.VAlign = VAlign_Center;
		TextStyle.Padding = FMargin(0.f);
	}

	/** 원형 시계바퀴 머티리얼 (User Interface 도메인). 비우면 기존처럼 아래로 줄어드는 막으로 표시 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cooldown")
	TObjectPtr<UMaterialInterface> Material;

	/** 남은 쿨타임 비율을 넣을 스칼라 파라미터 (1 = 방금 사용, 0 = 끝) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cooldown")
	FName PercentParam = TEXT("Percent");

	/** 남은 초 숫자 모양/위치. 폰트를 비우면 기본 Bold 18 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cooldown")
	FLB_QuickSlotTextStyle TextStyle;

	/** 쿨타임이 끝날 때 반짝이는 색 (A = 가장 밝을 때의 불투명도) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ready")
	FLinearColor FlashColor = FLinearColor(1.f, 1.f, 1.f, 0.85f);

	/** 반짝임 시간(초). 0이면 반짝이지 않음 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ready", meta = (ClampMin = "0"))
	float FlashDuration = 0.4f;

	/** 코스트가 부족할 때 아이콘에 곱하는 색 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cost")
	FLinearColor NotEnoughCostTint = FLinearColor(0.25f, 0.25f, 0.35f, 1.f);
};
