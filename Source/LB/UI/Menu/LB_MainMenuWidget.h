// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "LB_MainMenuWidget.generated.h"

class ULB_Button;
class ULB_CharacterCreateWidget;
class UWidget;

/**
 * 메인 화면 위젯 (새로 시작 / 이어하기 / 옵션 / 종료).
 * - 새로 시작: 캐릭터 생성 화면(CharacterCreateWidgetClass)을 띄우고 메뉴는 숨긴다.
 *   생성이 끝나면 NewGameLevel(지금은 테스트맵, 나중에 마을)로 OpenLevel. 취소하면 메뉴로 돌아온다.
 * - 이어하기: 캐릭터가 하나라도 있으면 켜진다. 슬롯 선택 화면은 4단계.
 * - 옵션: OptionPanel(BindWidgetOptional)이 있으면 토글, 없으면 불가 소리만.
 * - 종료: QuitGame.
 * WBP_MainMenu에서 같은 이름의 LB_Button 4개를 배치해서 사용.
 */
UCLASS()
class LB_API ULB_MainMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 세이브 데이터 존재 여부. 세이브 시스템이 생기면 여기만 채운다 */
	UFUNCTION(BlueprintPure, Category = "LB|MainMenu")
	bool HasSaveData() const;

	UFUNCTION(BlueprintCallable, Category = "LB|MainMenu")
	void SetOptionPanelVisible(bool bVisible);

	UFUNCTION(BlueprintPure, Category = "LB|MainMenu")
	bool IsOptionPanelVisible() const;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UFUNCTION()
	void HandleNewGameClicked();

	UFUNCTION()
	void HandleContinueClicked();

	UFUNCTION()
	void HandleOptionClicked();

	UFUNCTION()
	void HandleQuitClicked();

	UFUNCTION()
	void HandleCharacterCreated(int32 SlotIndex);

	UFUNCTION()
	void HandleCharacterCreateCanceled();

	/** 새로 시작 시 띄울 캐릭터 생성 화면 (WBP_CharacterCreate) */
	UPROPERTY(EditDefaultsOnly, Category = "LB|MainMenu")
	TSubclassOf<ULB_CharacterCreateWidget> CharacterCreateWidgetClass;

	/** 새로 시작 시 이동할 맵 (지금은 테스트맵, 마을 맵이 생기면 교체) */
	UPROPERTY(EditDefaultsOnly, Category = "LB|MainMenu")
	TSoftObjectPtr<UWorld> NewGameLevel;

	/** OpenLevel 옵션 문자열. 파티 접속을 받아야 하면 "listen" */
	UPROPERTY(EditDefaultsOnly, Category = "LB|MainMenu")
	FString NewGameOptions;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<ULB_Button> Btn_NewGame;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<ULB_Button> Btn_Continue;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<ULB_Button> Btn_Option;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<ULB_Button> Btn_Quit;

	/** 옵션 창 (아직 없으면 비워둬도 됨) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> OptionPanel;

private:
	void SetMenuButtonsEnabled(bool bEnabled);

	void OpenGameLevel(const FString& Options);

	void OpenCharacterCreate();
	void CloseCharacterCreate();

	UPROPERTY()
	TObjectPtr<ULB_CharacterCreateWidget> CharacterCreateWidget;

	/** OpenLevel 요청 후 중복 입력 방지 */
	bool bIsTraveling = false;
};
