// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Utility/Save/LB_SaveTypes.h"
#include "LB_SaveSlotEntry.generated.h"

class ULB_Button;
class UTextBlock;
class UWidget;

DECLARE_DELEGATE_OneParam(FLB_OnSaveSlotSelected, int32 /*SlotIndex*/);

/**
 * 세이브 슬롯 한 줄 (WBP_SaveSlotEntry).
 * [번호] [이름 / 유형 · 레벨]          [플레이 중 / 저장 시각]
 * Btn_Entry는 클릭·테두리만 담당하고, 내용은 그 위에 겹친 위젯들이 보여준다 (WBP_ClassListEntry와 같은 방식).
 */
UCLASS(Abstract)
class LB_API ULB_SaveSlotEntry : public UUserWidget
{
	GENERATED_BODY()

public:
	/** ClassName: 유형 표시 이름. bCurrent: 지금 플레이 중인 캐릭터의 슬롯인지 */
	void SetSlot(int32 InSlotIndex, const FLB_CharacterSummary& Summary, const FText& ClassName, bool bCurrent);

	void SetSelected(bool bSelected);

	int32 GetSlotIndex() const { return SlotIndex; }

	FLB_OnSaveSlotSelected OnSelected;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** 클릭 + 테두리. 자식은 넣지 않는다 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<ULB_Button> Btn_Entry;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_SlotNo;

	/** 캐릭터 이름. 비어 있으면 "빈 슬롯" */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_Name;

	/** 유형 · 레벨 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_Info;

	/** 마지막 저장 시각 (이 PC의 시간대) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_Date;

	/** "플레이 중" 글자. 현재 슬롯에서만 보인다 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Badge_Current;

	UPROPERTY(EditAnywhere, Category = "LB|Save")
	FLinearColor NormalBorderColor = FLinearColor(0.f, 0.898f, 1.f, 0.35f);

	UPROPERTY(EditAnywhere, Category = "LB|Save")
	FLinearColor SelectedBorderColor = FLinearColor(0.f, 0.898f, 1.f, 1.f);

private:
	UFUNCTION()
	void HandleClicked();

	int32 SlotIndex = INDEX_NONE;
};
