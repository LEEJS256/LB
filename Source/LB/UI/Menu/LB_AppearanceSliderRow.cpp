// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Menu/LB_AppearanceSliderRow.h"

#include "Components/Slider.h"
#include "Components/TextBlock.h"

void ULB_AppearanceSliderRow::NativeConstruct()
{
	Super::NativeConstruct();

	if (Slider_Value)
		Slider_Value->OnValueChanged.AddUniqueDynamic(this, &ULB_AppearanceSliderRow::HandleSliderChanged);
}

void ULB_AppearanceSliderRow::NativeDestruct()
{
	if (Slider_Value)
		Slider_Value->OnValueChanged.RemoveAll(this);

	Super::NativeDestruct();
}

void ULB_AppearanceSliderRow::Setup(const FText& InLabel, float InMin, float InMax)
{
	if (Txt_Label)
		Txt_Label->SetText(InLabel);

	if (Slider_Value)
	{
		Slider_Value->SetMinValue(InMin);
		Slider_Value->SetMaxValue(InMax);
	}
}

void ULB_AppearanceSliderRow::SetValue(float InValue)
{
	TGuardValue<bool> Guard(bSettingValue, true);

	if (Slider_Value)
		Slider_Value->SetValue(InValue);

	RefreshValueText(InValue);
}

void ULB_AppearanceSliderRow::HandleSliderChanged(float InValue)
{
	if (bSettingValue)
		return;

	RefreshValueText(InValue);
	OnChanged.ExecuteIfBound(InValue);
}

void ULB_AppearanceSliderRow::RefreshValueText(float InValue)
{
	if (Txt_Value)
		Txt_Value->SetText(FText::AsNumber(FMath::RoundToInt(InValue * 100.f)));
}
