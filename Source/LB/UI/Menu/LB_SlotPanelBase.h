// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameplayTagContainer.h"
#include "LB_SlotPanelBase.generated.h"

class ULB_Button;
class ULB_DA_ClassRegistry;
class ULB_SaveSlotEntry;
class UPanelWidget;
class UTextBlock;
struct FLB_CharacterSummary;

/**
 * 세이브 슬롯 목록 공용 부모 (게임 메뉴의 세이브 = ULB_SavePanel, 메인 메뉴의 이어하기 = ULB_ContinuePanel).
 * 슬롯 목록, 선택, 삭제, 한 번 더 확인을 맡고, 확인 버튼이 하는 일과 안내 글은 자식이 정한다.
 * 확인을 기다리는 동안 Btn_Confirm은 확인, Btn_Delete는 취소 버튼이 된다.
 */
UCLASS(Abstract)
class LB_API ULB_SlotPanelBase : public UUserWidget
{
	GENERATED_BODY()

public:
	ULB_SlotPanelBase(const FObjectInitializer& ObjectInitializer);

	/** 열 때마다 호출. 목록을 새로 읽고 처음 고를 슬롯을 정한다 */
	void OpenPanel();

	/** 슬롯을 지운 뒤 */
	FSimpleDelegate OnSlotDeleted;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// ---- 자식이 정하는 것 ----

	/** 열었을 때 골라 둘 슬롯. 없으면 INDEX_NONE */
	virtual int32 GetInitialSlot() const { return INDEX_NONE; }

	/** 지금 플레이 중인 슬롯인지. "플레이 중" 표시가 붙고 삭제할 수 없다 */
	virtual bool IsPlayingSlot(int32 SlotIndex) const { return false; }

	/** 확인 버튼을 눌렀을 때. 바로 실행하거나 AskConfirm으로 한 번 더 묻는다 */
	virtual void OnConfirmClicked() {}

	/** AskConfirm 뒤에 한 번 더 눌렀을 때 */
	virtual void OnConfirmAccepted() {}

	/** 평소 상태의 확인 버튼과 안내 글 */
	virtual void RefreshIdle() {}

	/** AskConfirm으로 묻는 중의 확인 버튼과 안내 글 */
	virtual void RefreshAsking() {}

	// ---- 자식이 쓰는 것 ----

	void AskConfirm();
	void RefreshSlots();
	void RefreshState();

	/** 고른 슬롯의 요약. 고른 것이 없으면 false */
	bool GetSelectedSummary(FLB_CharacterSummary& OutSummary) const;
	int32 GetSelectedSlot() const { return SelectedSlot; }

	/** 화면에 보이는 번호 (1부터) */
	static FText GetSlotNumber(int32 SlotIndex);

	void SetConfirmButton(const FText& Label, FColor Color, bool bEnabled) const;
	void SetGuide(const FText& Text, FColor Color) const;
	void PlayUISound(const FGameplayTag& SoundTag) const;

	/** 슬롯 줄이 들어갈 곳 (Vertical Box). 안은 코드가 채운다 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> SlotList;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_Guide;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<ULB_Button> Btn_Confirm;

	/** 고른 슬롯의 데이터 삭제. 확인을 기다리는 동안은 취소 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<ULB_Button> Btn_Delete;

	/** 슬롯 한 줄. 기본값은 생성자에서 WBP_SaveSlotEntry로 채운다 */
	UPROPERTY(EditDefaultsOnly, Category = "LB|Save")
	TSubclassOf<ULB_SaveSlotEntry> EntryClass;

	/** 유형 이름을 읽을 목록. 기본값은 DA_ClassRegistry */
	UPROPERTY(EditDefaultsOnly, Category = "LB|Save")
	TSoftObjectPtr<ULB_DA_ClassRegistry> ClassRegistry;

	UPROPERTY(EditDefaultsOnly, Category = "LB|Save")
	FColor NormalColor = FColor(0, 229, 255);

	UPROPERTY(EditDefaultsOnly, Category = "LB|Save")
	FColor GuideColor = FColor(207, 239, 245);

	UPROPERTY(EditDefaultsOnly, Category = "LB|Save")
	FColor OkColor = FColor(95, 227, 176);

	/** 경고 / 실패 */
	UPROPERTY(EditDefaultsOnly, Category = "LB|Save")
	FColor WarningColor = FColor(255, 138, 138);

private:
	/** 한 번 더 확인을 기다리는 동작 */
	enum class EPendingAction : uint8
	{
		None,
		Confirm,
		Delete
	};

	UFUNCTION()
	void HandleConfirmClicked();

	UFUNCTION()
	void HandleDeleteClicked();

	void HandleSlotSelected(int32 SlotIndex);

	void BuildEntries();
	void SelectSlot(int32 SlotIndex);
	void BeginPending(EPendingAction Action);
	void DeleteSelectedSlot();
	void SetButton(ULB_Button* Button, const FText& Label, FColor Color, bool bEnabled) const;
	FText GetClassName(const FLB_CharacterSummary& Summary) const;

	UPROPERTY()
	TArray<TObjectPtr<ULB_SaveSlotEntry>> Entries;

	int32 SelectedSlot = INDEX_NONE;

	EPendingAction PendingAction = EPendingAction::None;

	/** 경고가 뜬 시각. 더블 클릭으로 경고를 건너뛰는 것을 막는다 */
	double PendingStartTime = 0.0;
};
