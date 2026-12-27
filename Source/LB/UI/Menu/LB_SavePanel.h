// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/Menu/LB_SlotPanelBase.h"
#include "LB_SavePanel.generated.h"

/**
 * 게임 메뉴의 세이브 (WBP_SavePanel, WBP_GameMenu 안에 SavePanel 이름으로 배치).
 * - 플레이 중인 슬롯: 바로 저장
 * - 다른 슬롯: 경고를 보여주고 한 번 더 눌러야 저장 (빈 슬롯도 포함)
 * 목록과 삭제는 ULB_SlotPanelBase가 맡는다.
 */
UCLASS(Abstract)
class LB_API ULB_SavePanel : public ULB_SlotPanelBase
{
	GENERATED_BODY()

protected:
	virtual int32 GetInitialSlot() const override;
	virtual bool IsPlayingSlot(int32 SlotIndex) const override;
	virtual void OnConfirmClicked() override;
	virtual void OnConfirmAccepted() override;
	virtual void RefreshIdle() override;
	virtual void RefreshAsking() override;
};
