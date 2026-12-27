// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "LB_AppearanceSliderRow.generated.h"

class USlider;
class UTextBlock;

/** 사용자가 슬라이더를 움직였을 때 (코드로 SetValue한 경우는 안 부름) */
DECLARE_DELEGATE_OneParam(FLB_OnAppearanceSliderChanged, float /*Value*/);

/** 외형 페이지의 슬라이더 한 줄 (WBP_AppearanceSliderRow): 이름 + 슬라이더 + 수치 */
UCLASS(Abstract)
class LB_API ULB_AppearanceSliderRow : public UUserWidget
{
	GENERATED_BODY()

public:
	FLB_OnAppearanceSliderChanged OnChanged;

	void Setup(const FText& InLabel, float InMin, float InMax);

	void SetValue(float InValue);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_Label;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USlider> Slider_Value;

	/** 100 = 1.0 (없어도 됨) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_Value;

private:
	UFUNCTION()
	void HandleSliderChanged(float InValue);

	void RefreshValueText(float InValue);

	bool bSettingValue = false;
};
