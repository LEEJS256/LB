// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Menu/LB_ClassListEntryWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Data/LB_DA_ClassInfo.h"
#include "PaperSprite.h"
#include "UI/SlateWidget/LB_Button.h"

void ULB_ClassListEntryWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Entry)
		Btn_Entry->OnClicked.AddUniqueDynamic(this, &ULB_ClassListEntryWidget::HandleClicked);

	Refresh();
}

void ULB_ClassListEntryWidget::NativeDestruct()
{
	if (Btn_Entry)
		Btn_Entry->OnClicked.RemoveAll(this);

	Super::NativeDestruct();
}

void ULB_ClassListEntryWidget::SetClassInfo(ULB_DA_ClassInfo* InClassInfo)
{
	ClassInfo = InClassInfo;
	Refresh();
}

void ULB_ClassListEntryWidget::SetSelected(bool bInSelected)
{
	if (bSelected == bInSelected)
		return;

	bSelected = bInSelected;
	Refresh();
	BP_OnSelectedChanged(bSelected);
}

void ULB_ClassListEntryWidget::HandleClicked()
{
	if (!ClassInfo)
		return;

	// 준비 중인 유형도 클릭은 넘긴다 (오른쪽에 설명은 보여주고, 다음 버튼만 막음)
	OnSelected.ExecuteIfBound(ClassInfo);
}

void ULB_ClassListEntryWidget::Refresh()
{
	const bool bPlayable = ClassInfo && ClassInfo->bPlayable;
	const FText Name = ClassInfo ? ClassInfo->DisplayName : FText::GetEmpty();

	if (Btn_Entry)
	{
		if (Txt_Name)
		{
			// 내용은 겹친 위젯이 보여주므로 버튼 라벨은 비운다
			Btn_Entry->SetLabelText(FText::GetEmpty());
		}
		else
		{
			Btn_Entry->SetLabelText(bPlayable || !ClassInfo
				? Name
				: FText::Format(NSLOCTEXT("LB", "ClassLocked", "{0}  (준비 중)"), Name));
		}

		Btn_Entry->SetBorderColor(bSelected ? SelectedBorderColor : NormalBorderColor);
		Btn_Entry->SetBorderThickness(bSelected ? SelectedBorderThickness : NormalBorderThickness);
	}

	if (Txt_Name)
	{
		Txt_Name->SetText(Name);
		Txt_Name->SetColorAndOpacity(bSelected ? SelectedNameColor : NormalNameColor);
	}

	if (Txt_Sub)
		Txt_Sub->SetText(ClassInfo ? ClassInfo->ListSubText : FText::GetEmpty());

	if (Img_Icon)
	{
		UPaperSprite* Sprite = ClassInfo ? ClassInfo->Icon.LoadSynchronous() : nullptr;
		Img_Icon->SetBrushResourceObject(Sprite);
		Img_Icon->SetVisibility(Sprite ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	}

	if (Badge_Locked)
		Badge_Locked->SetVisibility(ClassInfo && !bPlayable ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

	SetRenderOpacity(bPlayable ? 1.f : LockedOpacity);
}
