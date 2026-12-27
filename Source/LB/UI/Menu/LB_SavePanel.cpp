// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Menu/LB_SavePanel.h"

#include "Subsystem/LB_SaveSubsystem.h"
#include "Utility/LB_NativeGameplayTag.h"

#define LOCTEXT_NAMESPACE "LB_SavePanel"

int32 ULB_SavePanel::GetInitialSlot() const
{
	const ULB_SaveSubsystem* Save = ULB_SaveSubsystem::Get(this);
	return Save ? Save->GetCurrentSlotIndex() : INDEX_NONE;
}

bool ULB_SavePanel::IsPlayingSlot(int32 SlotIndex) const
{
	const ULB_SaveSubsystem* Save = ULB_SaveSubsystem::Get(this);
	return Save && Save->HasCurrentCharacter() && Save->GetCurrentSlotIndex() == SlotIndex;
}

void ULB_SavePanel::OnConfirmClicked()
{
	// 플레이 중인 슬롯은 바로 저장하고, 다른 슬롯은 경고부터
	if (IsPlayingSlot(GetSelectedSlot()))
		OnConfirmAccepted();
	else
		AskConfirm();
}

void ULB_SavePanel::OnConfirmAccepted()
{
	ULB_SaveSubsystem* Save = ULB_SaveSubsystem::Get(this);
	const bool bSaved = Save && Save->SaveCurrentCharacterToSlot(GetSelectedSlot());

	// 고른 슬롯이 플레이 중인 슬롯이 됐으므로 목록과 버튼을 맞춘 뒤 결과를 보여준다
	RefreshSlots();
	RefreshState();

	if (!bSaved)
	{
		SetGuide(LOCTEXT("SaveFailed", "저장에 실패했어요. 다시 시도해 주세요."), WarningColor);
		PlayUISound(TAG_Sound_UI_Error);
		return;
	}

	SetGuide(FText::Format(LOCTEXT("Saved", "{0}번 슬롯에 저장했어요."), GetSlotNumber(GetSelectedSlot())), OkColor);
	PlayUISound(TAG_Sound_UI_Confirm);
}

void ULB_SavePanel::RefreshIdle()
{
	const ULB_SaveSubsystem* Save = ULB_SaveSubsystem::Get(this);
	const bool bHasCharacter = Save && Save->HasCurrentCharacter();

	FLB_CharacterSummary Summary;
	const bool bValidSlot = GetSelectedSummary(Summary);

	SetConfirmButton(LOCTEXT("Save", "저장"), NormalColor, bHasCharacter && bValidSlot);

	if (!bHasCharacter)
	{
		// 게임 맵을 에디터에서 바로 켠 경우. 메인 메뉴에서 캐릭터를 골라 들어와야 저장할 대상이 있다 (삭제는 가능)
		SetGuide(LOCTEXT("NoCharacter", "저장할 캐릭터가 없어요. 메인 화면에서 시작해 주세요."), WarningColor);
		return;
	}

	if (!bValidSlot)
	{
		SetGuide(LOCTEXT("PickSlot", "저장할 슬롯을 골라 주세요."), GuideColor);
		return;
	}

	const FText SlotNo = GetSlotNumber(GetSelectedSlot());

	if (IsPlayingSlot(GetSelectedSlot()))
		SetGuide(FText::Format(LOCTEXT("GuideCurrent", "{0}번 슬롯(지금 플레이 중)에 이어서 저장해요."), SlotNo), GuideColor);
	else if (Summary.bUsed)
		SetGuide(FText::Format(LOCTEXT("GuideUsed", "{0}번 슬롯에는 '{1}' 데이터가 있어요."), SlotNo, FText::FromString(Summary.CharacterName)), GuideColor);
	else
		SetGuide(FText::Format(LOCTEXT("GuideEmpty", "비어 있는 {0}번 슬롯에 저장해요."), SlotNo), GuideColor);
}

void ULB_SavePanel::RefreshAsking()
{
	FLB_CharacterSummary Summary;
	GetSelectedSummary(Summary);

	const FText CurrentNo = GetSlotNumber(GetInitialSlot());
	const FText SlotNo = GetSlotNumber(GetSelectedSlot());

	if (Summary.bUsed)
	{
		SetConfirmButton(LOCTEXT("Overwrite", "덮어쓰기"), WarningColor, true);
		SetGuide(FText::Format(LOCTEXT("AskOverwrite", "지금은 {0}번 슬롯으로 플레이 중이에요. {1}번 '{2}' 데이터를 지우고 저장할까요?"),
			CurrentNo, SlotNo, FText::FromString(Summary.CharacterName)), WarningColor);
		return;
	}

	SetConfirmButton(LOCTEXT("SaveAnyway", "그래도 저장"), WarningColor, true);
	SetGuide(FText::Format(LOCTEXT("AskOther", "지금은 {0}번 슬롯으로 플레이 중이에요. {1}번 슬롯에 저장할까요?"), CurrentNo, SlotNo), WarningColor);
}

#undef LOCTEXT_NAMESPACE
