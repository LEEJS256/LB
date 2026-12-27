// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "LB_ClassListEntryWidget.generated.h"

class UImage;
class ULB_Button;
class ULB_DA_ClassInfo;
class UTextBlock;
class UWidget;

DECLARE_DELEGATE_OneParam(FLB_OnClassEntrySelected, ULB_DA_ClassInfo* /*ClassInfo*/);

/**
 * 유형 선택 화면 왼쪽 목록의 한 줄 (WBP_ClassListEntry).
 * [아이콘] [이름 / 보조 설명]            [준비 중]
 * - Btn_Entry는 클릭·테두리만 담당하고, 내용은 그 위에 겹친 위젯들이 보여준다.
 *   Txt_Name이 없으면 예전처럼 버튼 라벨에 이름을 띄운다.
 * - 선택되면 테두리를 밝게, 준비 중(bPlayable == false)이면 흐리게 + 준비 중 표시.
 * - 클릭하면 OnSelected로 어떤 유형인지 넘긴다 (ULB_Button OnClicked에는 인자가 없어서 한 겹 감쌈).
 */
UCLASS()
class LB_API ULB_ClassListEntryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetClassInfo(ULB_DA_ClassInfo* InClassInfo);

	UFUNCTION(BlueprintPure, Category = "LB|ClassSelect")
	ULB_DA_ClassInfo* GetClassInfo() const { return ClassInfo; }

	UFUNCTION(BlueprintCallable, Category = "LB|ClassSelect")
	void SetSelected(bool bInSelected);

	FLB_OnClassEntrySelected OnSelected;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** BP에서 선택 연출을 더 하고 싶을 때 (애니메이션 등) */
	UFUNCTION(BlueprintImplementableEvent, Category = "LB|ClassSelect")
	void BP_OnSelectedChanged(bool bInSelected);

	UFUNCTION()
	void HandleClicked();

	/** 클릭 + 테두리. 자식은 넣지 않는다 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<ULB_Button> Btn_Entry;

	/** 유형 이름. 있으면 버튼 라벨 대신 여기에 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_Name;

	/** 보조 설명 (ClassInfo->ListSubText, 예: 근접 · 연타) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_Sub;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Img_Icon;

	/** 준비 중 배지 (Border + 글자). 준비 중일 때만 보인다 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Badge_Locked;

	UPROPERTY(EditAnywhere, Category = "LB|ClassSelect")
	FLinearColor NormalBorderColor = FLinearColor(0.f, 0.898f, 1.f, 0.35f);

	UPROPERTY(EditAnywhere, Category = "LB|ClassSelect")
	FLinearColor SelectedBorderColor = FLinearColor(0.f, 0.898f, 1.f, 1.f);

	UPROPERTY(EditAnywhere, Category = "LB|ClassSelect")
	float NormalBorderThickness = 1.f;

	UPROPERTY(EditAnywhere, Category = "LB|ClassSelect")
	float SelectedBorderThickness = 2.f;

	/** 이름 글자색 (선택 / 평소) */
	UPROPERTY(EditAnywhere, Category = "LB|ClassSelect")
	FSlateColor SelectedNameColor = FSlateColor(FLinearColor(0.f, 0.898f, 1.f));

	UPROPERTY(EditAnywhere, Category = "LB|ClassSelect")
	FSlateColor NormalNameColor = FSlateColor(FLinearColor(0.9f, 0.95f, 1.f));

	/** 준비 중 유형의 투명도 */
	UPROPERTY(EditAnywhere, Category = "LB|ClassSelect", meta = (ClampMin = "0", ClampMax = "1"))
	float LockedOpacity = 0.5f;

private:
	void Refresh();

	UPROPERTY()
	TObjectPtr<ULB_DA_ClassInfo> ClassInfo;

	bool bSelected = false;
};
