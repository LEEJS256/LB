// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "LB_GameMenuWidget.generated.h"

class ULB_Button;
class ULB_OptionPanel;
class ULB_SavePanel;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLB_OnGameMenuCloseRequested);

/** 게임 메뉴에서 펼쳐진 내용 */
enum class ELB_GameMenuTab : uint8
{
	None,
	Option,
	Save
};

/** 게임에서 나가는 방법 */
enum class ELB_GameMenuExit : uint8
{
	None,
	MainMenu,
	Quit
};

/**
 * 게임 중 메뉴 창 (WBP_GameMenu, WBP_HUD 안에 BP_GameMenu 이름으로 배치).
 * 옵션 / 세이브 버튼을 누르면 해당 내용을 펼치고, 다시 누르면 접는다. 한 번에 하나만 펼친다.
 * 메인 메뉴로 / 게임 종료는 첫 클릭에 경고하고, 같은 버튼을 한 번 더 눌러야 나간다.
 * 멀티 게임이라 메뉴를 열어도 게임은 멈추지 않는다.
 */
UCLASS(Abstract)
class LB_API ULB_GameMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	ULB_GameMenuWidget(const FObjectInitializer& ObjectInitializer);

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

	/** 저장하지 않고 메인 메뉴로 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<ULB_Button> Btn_MainMenu;

	/** 저장하지 않고 게임 종료 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<ULB_Button> Btn_Quit;

	/** 나가기 전 경고 글. 평소에는 숨긴다 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_ExitGuide;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<ULB_OptionPanel> OptionPanel;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<ULB_SavePanel> SavePanel;

	/** 메인 메뉴 맵 (기본값은 C++ 생성자의 Lvl_MainMenu) */
	UPROPERTY(EditDefaultsOnly, Category = "LB|GameMenu")
	TSoftObjectPtr<UWorld> MainMenuLevel;

	/** 경고 중인 버튼과 경고 글의 색 */
	UPROPERTY(EditDefaultsOnly, Category = "LB|GameMenu")
	FColor WarningColor = FColor(255, 138, 138);

private:
	UFUNCTION()
	void HandleOptionClicked();

	UFUNCTION()
	void HandleSaveClicked();

	UFUNCTION()
	void HandleCloseClicked();

	UFUNCTION()
	void HandleMainMenuClicked();

	UFUNCTION()
	void HandleQuitClicked();

	/** 첫 클릭이면 경고하고, 같은 버튼을 다시 누르면 나간다 */
	void RequestExit(ELB_GameMenuExit Exit);
	void AskExit(ELB_GameMenuExit Exit);
	void CancelExit();
	void ExecuteExit(ELB_GameMenuExit Exit);
	ULB_Button* GetExitButton(ELB_GameMenuExit Exit) const;

	/** 이미 펼쳐진 탭이면 접는다 */
	void ToggleTab(ELB_GameMenuTab Tab);
	void SetTab(ELB_GameMenuTab Tab);

	ELB_GameMenuTab CurrentTab = ELB_GameMenuTab::None;

	/** 한 번 더 누르기를 기다리는 나가기 */
	ELB_GameMenuExit PendingExit = ELB_GameMenuExit::None;

	/** 경고하는 동안 바꾼 버튼의 원래 글과 색 */
	FText PendingButtonLabel;
	FColor PendingButtonColor = FColor::White;

	/** 경고가 뜬 시각. 더블 클릭으로 경고를 건너뛰는 것을 막는다 */
	double PendingStartTime = 0.0;

	/** 나가기를 실행한 뒤 중복 입력 방지 */
	bool bIsExiting = false;
};
