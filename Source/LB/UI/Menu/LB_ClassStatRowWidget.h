// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "LB_ClassStatRowWidget.generated.h"

class UTextBlock;
class ULB_NeonProgressBar;

/**
 * 유형 선택 화면 오른쪽 특징 한 줄 (WBP_ClassStatRow).
 * [라벨(고정 폭)] [네온 바] [4/5]
 * 라벨 폭은 WBP에서 SizeBox로 고정해서 바 시작 위치를 맞춘다.
 */
UCLASS()
class LB_API ULB_ClassStatRowWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "LB|ClassSelect")
	void SetStat(const FText& InLabel, int32 InValue, int32 InMaxValue);

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_StatLabel;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<ULB_NeonProgressBar> Bar_Stat;

	/** "4/5" 숫자 (없어도 됨) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_StatValue;
};
