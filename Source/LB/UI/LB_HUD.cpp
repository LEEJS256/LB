// LB_HUD.cpp
#include "LB_HUD.h"

#include "LB_ChatPanel.h"
#include "LB_InventoryPanel.h"
#include "LB_PlayerStatus.h"
#include "LB_SkillStatPanel.h"
#include "Controller/LB_PlayerController.h"
#include "Subsystem/LB_SoundSubsystem.h"
#include "UI/Menu/LB_GameMenuWidget.h"
#include "UI/SlateWidget/LB_Button.h"
#include "Utility/LB_NativeGameplayTag.h"

namespace
{
	/** 창 표시 상태가 실제로 바뀔 때만 Open/Close 소리 */
	void SetPanelVisibleWithSound(UWidget* Panel, bool bVisible)
	{
		if (!Panel)
			return;

		const bool bWasVisible = Panel->IsVisible();
		Panel->SetVisibility(bVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);

		if (bWasVisible == bVisible)
			return;

		if (ULB_SoundSubsystem* Sound = ULB_SoundSubsystem::Get(Panel))
			Sound->PlayUISound(bVisible ? TAG_Sound_UI_Open : TAG_Sound_UI_Close);
	}
}

ULB_PlayerStatus* ULB_HUD::GetPlayerStatus(int32 SlotIndex) const
{
	switch (SlotIndex)
	{
		case 0:
		return PlayerStatus_P1;
		case 1:
		return PlayerStatus_P2;
	default: return nullptr;
	}
}

ULB_PlayerStatus* ULB_HUD::GetLocalPlayerStatus() const
{
	return PlayerStatus_P1;
}

bool ULB_HUD::IsChatInputOpen() const
{
	return BP_ChatPanel && BP_ChatPanel->IsInputOpen();
}

void ULB_HUD::ToggleInventory()
{
	SetInventoryVisible(!IsInventoryVisible());
}

bool ULB_HUD::IsInventoryVisible() const
{
	return BP_Inventory && BP_Inventory->IsVisible();
}

bool ULB_HUD::IsSkillStatVisible() const
{
	return BP_SkillInfo && BP_SkillInfo->IsVisible();
}

void ULB_HUD::SetInventoryVisible(bool bVisible)
{
	SetPanelVisibleWithSound(BP_Inventory, bVisible);
}

void ULB_HUD::SetSkillInfoVisible(bool bVisible)
{
	SetPanelVisibleWithSound(BP_SkillInfo, bVisible);
}

bool ULB_HUD::IsGameMenuVisible() const
{
	return BP_GameMenu && BP_GameMenu->IsVisible();
}

void ULB_HUD::SetGameMenuVisible(bool bVisible)
{
	if (!BP_GameMenu)
		return;

	if (bVisible)
		BP_GameMenu->ResetMenu();
	else
		BP_GameMenu->SaveOptions();

	SetPanelVisibleWithSound(BP_GameMenu, bVisible);
}

void ULB_HUD::NativeConstruct()
{
	Super::NativeConstruct();
	if (BP_Inventory)
	{
		BP_Inventory->SetVisibility(ESlateVisibility::Collapsed);
		BP_Inventory->OnCloseRequested.AddUniqueDynamic(this, &ULB_HUD::HandleInventoryCloseRequested);
	}
	if (BP_SkillInfo)
	{
		BP_SkillInfo->SetVisibility(ESlateVisibility::Collapsed);
		BP_SkillInfo->OnCloseRequested_SkillStat.AddUniqueDynamic(this, &ULB_HUD::HandleSkillInfoCloseRequested);
	}
	if (BP_GameMenu)
	{
		BP_GameMenu->SetVisibility(ESlateVisibility::Collapsed);
		BP_GameMenu->OnCloseRequested.AddUniqueDynamic(this, &ULB_HUD::HandleGameMenuCloseRequested);
	}
	if (Btn_Menu)
		Btn_Menu->OnClicked.AddUniqueDynamic(this, &ULB_HUD::HandleMenuButtonClicked);
}

void ULB_HUD::HandleSkillInfoCloseRequested()
{
	if (ALB_PlayerController* PC = GetOwningPlayer<ALB_PlayerController>())
		PC->CloseSkillStat();
}

void ULB_HUD::HandleMenuButtonClicked()
{
	if (ALB_PlayerController* PC = GetOwningPlayer<ALB_PlayerController>())
		PC->ToggleGameMenu();
}

void ULB_HUD::HandleGameMenuCloseRequested()
{
	if (ALB_PlayerController* PC = GetOwningPlayer<ALB_PlayerController>())
		PC->CloseGameMenu();
}

void ULB_HUD::HandleInventoryCloseRequested()
{
	if (ALB_PlayerController* PC = GetOwningPlayer<ALB_PlayerController>())
		PC->CloseInventory();
}
