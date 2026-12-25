// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Menu/LB_ContinuePanel.h"

#include "Subsystem/LB_SaveSubsystem.h"
#include "Utility/LB_NativeGameplayTag.h"

#define LOCTEXT_NAMESPACE "LB_ContinuePanel"

void ULB_ContinuePanel::ShowSlotsFull()
{
	SetGuide(LOCTEXT("SlotsFull", "슬롯이 가득 찼어요. 새로 시작하려면 캐릭터를 하나 지워 주세요."), WarningColor);
}

int32 ULB_ContinuePanel::GetInitialSlot() const
{
	const ULB_SaveSubsystem* Save = ULB_SaveSubsystem::Get(this);
	if (!Save)
		return INDEX_NONE;

	// 가장 최근에 저장한 캐릭터
	const TArray<FLB_CharacterSummary> Summaries = Save->GetSlotSummaries();
	int32 Latest = INDEX_NONE;
	for (int32 i = 0; i < Summaries.Num(); ++i)
	{
		if (!Summaries[i].bUsed)
			continue;

		if (Latest == INDEX_NONE || Summaries[i].LastPlayed > Summaries[Latest].LastPlayed)
			Latest = i;
	}
	return Latest;
}

void ULB_ContinuePanel::OnConfirmClicked()
{
	ULB_SaveSubsystem* Save = ULB_SaveSubsystem::Get(this);
	if (!Save || !Save->SelectCharacter(GetSelectedSlot()))
	{
		SetGuide(LOCTEXT("LoadFailed", "세이브 데이터를 읽지 못했어요."), WarningColor);
		PlayUISound(TAG_Sound_UI_Error);
		return;
	}

	PlayUISound(TAG_Sound_UI_Confirm);
	OnStart.ExecuteIfBound(GetSelectedSlot());
}

void ULB_ContinuePanel::RefreshIdle()
{
	FLB_CharacterSummary Summary;
	const bool bValidSlot = GetSelectedSummary(Summary);

	SetConfirmButton(LOCTEXT("Start", "시작"), NormalColor, bValidSlot && Summary.bUsed);

	if (!bValidSlot)
		SetGuide(LOCTEXT("PickSlot", "시작할 캐릭터를 골라 주세요."), GuideColor);
	else if (Summary.bUsed)
		SetGuide(FText::Format(LOCTEXT("GuideStart", "{0}번 '{1}' 캐릭터로 이어서 시작해요."),
			GetSlotNumber(GetSelectedSlot()), FText::FromString(Summary.CharacterName)), GuideColor);
	else
		SetGuide(LOCTEXT("GuideEmpty", "빈 슬롯이에요. 새 캐릭터는 새로 시작에서 만들 수 있어요."), GuideColor);
}

#undef LOCTEXT_NAMESPACE
