// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Menu/LB_SaveSlotEntry.h"

#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "UI/SlateWidget/LB_Button.h"

#define LOCTEXT_NAMESPACE "LB_SaveSlotEntry"

void ULB_SaveSlotEntry::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Entry)
	{
		Btn_Entry->OnClicked.AddUniqueDynamic(this, &ULB_SaveSlotEntry::HandleClicked);

		// 버튼 위에 겹친 글자들이 클릭을 막지 않게 한다
		if (const UPanelWidget* Parent = Btn_Entry->GetParent())
		{
			for (UWidget* Child : Parent->GetAllChildren())
			{
				if (Child && Child != Btn_Entry.Get())
					Child->SetVisibility(ESlateVisibility::HitTestInvisible);
			}
		}
	}
}

void ULB_SaveSlotEntry::NativeDestruct()
{
	if (Btn_Entry)
		Btn_Entry->OnClicked.RemoveAll(this);

	Super::NativeDestruct();
}

void ULB_SaveSlotEntry::SetSlot(int32 InSlotIndex, const FLB_CharacterSummary& Summary, const FText& ClassName, bool bCurrent)
{
	SlotIndex = InSlotIndex;

	if (Txt_SlotNo)
		Txt_SlotNo->SetText(FText::AsNumber(SlotIndex + 1));

	if (Txt_Name)
		Txt_Name->SetText(Summary.bUsed ? FText::FromString(Summary.CharacterName) : LOCTEXT("Empty", "빈 슬롯"));

	if (Txt_Info)
	{
		Txt_Info->SetText(Summary.bUsed
			? FText::Format(LOCTEXT("Info", "{0} · Lv.{1}"), ClassName, FText::AsNumber(Summary.Level))
			: FText::GetEmpty());
	}

	if (Txt_Date)
	{
		// 세이브에는 UTC로 들어 있어서 이 PC의 시간으로 바꿔 보여준다
		const FTimespan LocalOffset = FTimespan::FromMinutes(
			FMath::RoundToDouble((FDateTime::Now() - FDateTime::UtcNow()).GetTotalMinutes()));
		Txt_Date->SetText(Summary.bUsed
			? FText::FromString((Summary.LastPlayed + LocalOffset).ToString(TEXT("%Y.%m.%d %H:%M")))
			: FText::GetEmpty());
	}

	if (Badge_Current)
		Badge_Current->SetVisibility(bCurrent ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void ULB_SaveSlotEntry::SetSelected(bool bSelected)
{
	if (!Btn_Entry)
		return;

	Btn_Entry->SetSelected(bSelected);
	Btn_Entry->SetBorderColor(bSelected ? SelectedBorderColor : NormalBorderColor);
}

void ULB_SaveSlotEntry::HandleClicked()
{
	OnSelected.ExecuteIfBound(SlotIndex);
}

#undef LOCTEXT_NAMESPACE
