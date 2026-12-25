// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Menu/LB_GameMenuWidget.h"

#include "Subsystem/LB_SoundSubsystem.h"
#include "UI/Menu/LB_OptionPanel.h"
#include "UI/Menu/LB_SavePanel.h"
#include "UI/SlateWidget/LB_Button.h"
#include "Utility/LB_NativeGameplayTag.h"

void ULB_GameMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Option)
		Btn_Option->OnClicked.AddUniqueDynamic(this, &ULB_GameMenuWidget::HandleOptionClicked);

	if (Btn_Save)
		Btn_Save->OnClicked.AddUniqueDynamic(this, &ULB_GameMenuWidget::HandleSaveClicked);

	if (Btn_Close)
		Btn_Close->OnClicked.AddUniqueDynamic(this, &ULB_GameMenuWidget::HandleCloseClicked);

	ResetMenu();
}

void ULB_GameMenuWidget::NativeDestruct()
{
	for (ULB_Button* Button : { Btn_Option.Get(), Btn_Save.Get(), Btn_Close.Get() })
	{
		if (Button)
			Button->OnClicked.RemoveAll(this);
	}

	Super::NativeDestruct();
}

void ULB_GameMenuWidget::ResetMenu()
{
	SetTab(ELB_GameMenuTab::Option);
}

void ULB_GameMenuWidget::SaveOptions()
{
	if (OptionPanel)
		OptionPanel->SaveOptions();
}

void ULB_GameMenuWidget::HandleOptionClicked()
{
	ToggleTab(ELB_GameMenuTab::Option);
}

void ULB_GameMenuWidget::HandleSaveClicked()
{
	ToggleTab(ELB_GameMenuTab::Save);
}

void ULB_GameMenuWidget::HandleCloseClicked()
{
	OnCloseRequested.Broadcast();
}

void ULB_GameMenuWidget::ToggleTab(ELB_GameMenuTab Tab)
{
	if (ULB_SoundSubsystem* Sound = ULB_SoundSubsystem::Get(this))
		Sound->PlayUISound(TAG_Sound_UI_Tab);

	SetTab(CurrentTab == Tab ? ELB_GameMenuTab::None : Tab);
}

void ULB_GameMenuWidget::SetTab(ELB_GameMenuTab Tab)
{
	// 옵션을 떠날 때 바뀐 값을 저장
	if (CurrentTab == ELB_GameMenuTab::Option && Tab != ELB_GameMenuTab::Option)
		SaveOptions();

	CurrentTab = Tab;

	const bool bOption = Tab == ELB_GameMenuTab::Option;
	const bool bSave = Tab == ELB_GameMenuTab::Save;

	if (Btn_Option)
		Btn_Option->SetSelected(bOption);

	if (Btn_Save)
		Btn_Save->SetSelected(bSave);

	if (OptionPanel)
	{
		if (bOption)
			OptionPanel->RefreshValues();

		OptionPanel->SetVisibility(bOption ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}

	if (SavePanel)
	{
		if (bSave)
			SavePanel->OpenPanel();

		SavePanel->SetVisibility(bSave ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}
