// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "LB_GameMenuWidget.generated.h"

class ULB_Button;
class ULB_OptionPanel;
class ULB_SavePanel;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLB_OnGameMenuCloseRequested);

/** 게임 메뉴에서 펼쳐진 내용 */
enum class ELB_GameMenuTab : uint8
{
	None,
	Option,
	Save
};

/**
 * 게임 중 메뉴 창 (WBP_GameMenu, WBP_HUD 안에 BP_GameMenu 이름으로 배치).
 * 옵션 / 세이브 버튼을 누르면 해당 내용을 펼치고, 다시 누르면 접는다. 한 번에 하나만 펼친다.
 * 멀티 게임이라 메뉴를 열어도 게임은 멈추지 않는다.
 */
UCLASS(Abstract)
class LB_API ULB_GameMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "LB|GameMenu")
	FLB_OnGameMenuCloseRequested OnCloseRequested;

	/** 창을 열 때: 옵션을 펼친 처음 상태로 */
	void ResetMenu();

	/** 창을 닫을 때: 바뀐 옵션을 파일로 저장 */
	void SaveOptions();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<ULB_Button> Btn_Option;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<ULB_Button> Btn_Save;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<ULB_Button> Btn_Close;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<ULB_OptionPanel> OptionPanel;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<ULB_SavePanel> SavePanel;

private:
	UFUNCTION()
	void HandleOptionClicked();

	UFUNCTION()
	void HandleSaveClicked();

	UFUNCTION()
	void HandleCloseClicked();

	/** 이미 펼쳐진 탭이면 접는다 */
	void ToggleTab(ELB_GameMenuTab Tab);
	void SetTab(ELB_GameMenuTab Tab);

	ELB_GameMenuTab CurrentTab = ELB_GameMenuTab::None;
};
