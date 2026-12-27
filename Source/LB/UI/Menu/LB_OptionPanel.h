// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "LB_OptionPanel.generated.h"

class ULB_AppearanceSliderRow;
enum class ELB_SoundVolume : uint8;

/**
 * 옵션 내용 (WBP_OptionPanel). 지금은 볼륨 4줄.
 * - 줄은 외형 페이지와 같은 WBP_AppearanceSliderRow를 재사용한다. 이름표는 코드가 넣는다.
 * - 움직이는 즉시 반영, 파일 저장은 창을 닫을 때(SaveOptions).
 * - 게임 메뉴(WBP_GameMenu)와 메인 화면(WBP_MainMenu의 OptionPanel) 양쪽에 넣을 수 있다.
 */
UCLASS(Abstract)
class LB_API ULB_OptionPanel : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 저장된 현재 값을 슬라이더에 다시 표시 */
	void RefreshValues();

	/** 바뀐 값이 있으면 파일로 저장 */
	void SaveOptions();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<ULB_AppearanceSliderRow> Row_Master;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<ULB_AppearanceSliderRow> Row_BGM;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<ULB_AppearanceSliderRow> Row_SFX;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<ULB_AppearanceSliderRow> Row_UI;

private:
	void SetupRow(ULB_AppearanceSliderRow* Row, const FText& Label, ELB_SoundVolume Category);
	void HandleVolumeChanged(float Value, ELB_SoundVolume Category);

	bool bDirty = false;
};
