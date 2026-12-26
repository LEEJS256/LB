// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Menu/LB_GameMenuWidget.h"

#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Subsystem/LB_SoundSubsystem.h"
#include "UI/Menu/LB_OptionPanel.h"
#include "UI/Menu/LB_SavePanel.h"
#include "UI/SlateWidget/LB_Button.h"
#include "Utility/LB_NativeGameplayTag.h"

#define LOCTEXT_NAMESPACE "LB_GameMenuWidget"

namespace
{
	void PlayGameMenuSound(const UObject* WorldContext, const FGameplayTag& SoundTag)
	{
		if (ULB_SoundSubsystem* Sound = ULB_SoundSubsystem::Get(WorldContext))
			Sound->PlayUISound(SoundTag);
	}
}

ULB_GameMenuWidget::ULB_GameMenuWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	MainMenuLevel = TSoftObjectPtr<UWorld>(FSoftObjectPath(TEXT("/Game/LB/Maps/MainMenu/Lvl_MainMenu.Lvl_MainMenu")));
}

void ULB_GameMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Option)
		Btn_Option->OnClicked.AddUniqueDynamic(this, &ULB_GameMenuWidget::HandleOptionClicked);

	if (Btn_Save)
		Btn_Save->OnClicked.AddUniqueDynamic(this, &ULB_GameMenuWidget::HandleSaveClicked);

	if (Btn_Close)
		Btn_Close->OnClicked.AddUniqueDynamic(this, &ULB_GameMenuWidget::HandleCloseClicked);

	if (Btn_MainMenu)
		Btn_MainMenu->OnClicked.AddUniqueDynamic(this, &ULB_GameMenuWidget::HandleMainMenuClicked);

	if (Btn_Quit)
		Btn_Quit->OnClicked.AddUniqueDynamic(this, &ULB_GameMenuWidget::HandleQuitClicked);

	bIsExiting = false;
	ResetMenu();
}

void ULB_GameMenuWidget::NativeDestruct()
{
	for (ULB_Button* Button : { Btn_Option.Get(), Btn_Save.Get(), Btn_Close.Get(), Btn_MainMenu.Get(), Btn_Quit.Get() })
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
	PlayGameMenuSound(this, TAG_Sound_UI_Tab);
	SetTab(CurrentTab == Tab ? ELB_GameMenuTab::None : Tab);
}

void ULB_GameMenuWidget::HandleMainMenuClicked()
{
	RequestExit(ELB_GameMenuExit::MainMenu);
}

void ULB_GameMenuWidget::HandleQuitClicked()
{
	RequestExit(ELB_GameMenuExit::Quit);
}

void ULB_GameMenuWidget::RequestExit(ELB_GameMenuExit Exit)
{
	if (bIsExiting)
		return;

	if (PendingExit != Exit)
	{
		AskExit(Exit);
		return;
	}

	if (FPlatformTime::Seconds() - PendingStartTime < 0.4)
		return;

	ExecuteExit(Exit);
}

void ULB_GameMenuWidget::AskExit(ELB_GameMenuExit Exit)
{
	CancelExit();

	ULB_Button* Button = GetExitButton(Exit);
	if (!Button)
		return;

	PendingExit = Exit;
	PendingStartTime = FPlatformTime::Seconds();
	PendingButtonLabel = Button->LabelText;
	PendingButtonColor = Button->TextColor;

	Button->SetLabelText(LOCTEXT("ExitConfirm", "저장 없이 나가기"));
	Button->SetTextColor(WarningColor);

	if (Txt_ExitGuide)
	{
		Txt_ExitGuide->SetText(LOCTEXT("ExitGuide", "마지막 세이브 이후의 내용은 사라져요. 나가려면 한 번 더 눌러 주세요."));
		Txt_ExitGuide->SetColorAndOpacity(FSlateColor(FLinearColor::FromSRGBColor(WarningColor)));
		Txt_ExitGuide->SetVisibility(ESlateVisibility::HitTestInvisible);
	}

	PlayGameMenuSound(this, TAG_Sound_UI_Notify);
}

void ULB_GameMenuWidget::CancelExit()
{
	if (Txt_ExitGuide)
		Txt_ExitGuide->SetVisibility(ESlateVisibility::Collapsed);

	if (ULB_Button* Button = GetExitButton(PendingExit))
	{
		Button->SetLabelText(PendingButtonLabel);
		Button->SetTextColor(PendingButtonColor);
	}

	PendingExit = ELB_GameMenuExit::None;
}

void ULB_GameMenuWidget::ExecuteExit(ELB_GameMenuExit Exit)
{
	if (Exit == ELB_GameMenuExit::MainMenu && MainMenuLevel.IsNull())
	{
		UE_LOG(LogTemp, Warning, TEXT("[GameMenu] MainMenuLevel이 비어 있음 - WBP_GameMenu Class Defaults 확인"));
		PlayGameMenuSound(this, TAG_Sound_UI_Error);
		CancelExit();
		return;
	}

	bIsExiting = true;
	SaveOptions();
	PlayGameMenuSound(this, TAG_Sound_UI_Confirm);

	if (Exit == ELB_GameMenuExit::Quit)
	{
		UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
		return;
	}

	// 입력 모드와 마우스 커서는 메인 메뉴의 PlayerController가 다시 정한다.
	// 멀티: 방장이 나가면 방이 닫히고, 참가자가 나가면 자기만 메인 메뉴로 간다.
	UGameplayStatics::OpenLevelBySoftObjectPtr(this, MainMenuLevel);
}

ULB_Button* ULB_GameMenuWidget::GetExitButton(ELB_GameMenuExit Exit) const
{
	switch (Exit)
	{
	case ELB_GameMenuExit::MainMenu:
		return Btn_MainMenu;
	case ELB_GameMenuExit::Quit:
		return Btn_Quit;
	default:
		return nullptr;
	}
}

void ULB_GameMenuWidget::SetTab(ELB_GameMenuTab Tab)
{
	// 다른 버튼을 눌렀거나 창을 새로 열었으면 나가기 경고는 없던 일로
	CancelExit();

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

#undef LOCTEXT_NAMESPACE
