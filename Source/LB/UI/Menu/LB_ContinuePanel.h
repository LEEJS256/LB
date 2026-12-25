// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/Menu/LB_SlotPanelBase.h"
#include "LB_ContinuePanel.generated.h"

DECLARE_DELEGATE_OneParam(FLB_OnContinueStart, int32 /*SlotIndex*/);

/**
 * 메인 메뉴의 이어하기 (WBP_ContinuePanel, WBP_MainMenu 안에 ContinuePanel 이름으로 배치).
 * 캐릭터를 고르고 시작을 누르면 그 세이브를 현재 캐릭터로 읽고 OnStart를 부른다. 맵 이동은 ULB_MainMenuWidget이 한다.
 * 열면 가장 최근에 저장한 캐릭터가 골라져 있다. 목록과 삭제는 ULB_SlotPanelBase가 맡는다.
 */
UCLASS(Abstract)
class LB_API ULB_ContinuePanel : public ULB_SlotPanelBase
{
	GENERATED_BODY()

public:
	/** 새로 시작을 눌렀는데 빈 슬롯이 없을 때의 안내 */
	void ShowSlotsFull();

	FLB_OnContinueStart OnStart;

protected:
	virtual int32 GetInitialSlot() const override;
	virtual void OnConfirmClicked() override;
	virtual void RefreshIdle() override;
};
