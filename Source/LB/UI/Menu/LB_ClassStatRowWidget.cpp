// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Menu/LB_ClassStatRowWidget.h"

#include "Components/TextBlock.h"
#include "UI/SlateWidget/LB_NeonProgressBar.h"

void ULB_ClassStatRowWidget::SetStat(const FText& InLabel, int32 InValue, int32 InMaxValue)
{
	const int32 MaxValue = FMath::Max(1, InMaxValue);
	const int32 Value = FMath::Clamp(InValue, 0, MaxValue);

	if (Txt_StatLabel)
		Txt_StatLabel->SetText(InLabel);

	if (Bar_Stat)
	{
		Bar_Stat->SetPercent(static_cast<float>(Value) / MaxValue);
		// 유형을 바꿀 때 HP바처럼 잔상이 남지 않게 바로 맞춘다
		Bar_Stat->ResetTrail();
	}

	if (Txt_StatValue)
		Txt_StatValue->SetText(FText::Format(NSLOCTEXT("LB", "StatValue", "{0}/{1}"), Value, MaxValue));
}
