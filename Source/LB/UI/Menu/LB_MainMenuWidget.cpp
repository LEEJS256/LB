// LB_MainMenuWidget.cpp
#include "UI/Menu/LB_MainMenuWidget.h"

#include "Components/Widget.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Subsystem/LB_SaveSubsystem.h"
#include "Subsystem/LB_SoundSubsystem.h"
#include "UI/Menu/LB_CharacterCreateWidget.h"
#include "UI/SlateWidget/LB_Button.h"
#include "Utility/LB_NativeGameplayTag.h"

namespace
{
	void PlayMenuSound(const UObject* WorldContext, const FGameplayTag& SoundTag)
	{
		if (ULB_SoundSubsystem* Sound = ULB_SoundSubsystem::Get(WorldContext))
			Sound->PlayUISound(SoundTag);
	}
}

bool ULB_MainMenuWidget::HasSaveData() const
{
	const ULB_SaveSubsystem* Save = ULB_SaveSubsystem::Get(this);
	return Save && Save->HasAnyCharacter();
}

void ULB_MainMenuWidget::SetOptionPanelVisible(bool bVisible)
{
	if (!OptionPanel)
		return;

	OptionPanel->SetVisibility(bVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
}

bool ULB_MainMenuWidget::IsOptionPanelVisible() const
{
	return OptionPanel && OptionPanel->IsVisible();
}

void ULB_MainMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	bIsTraveling = false;

	if (Btn_NewGame)
		Btn_NewGame->OnClicked.AddUniqueDynamic(this, &ULB_MainMenuWidget::HandleNewGameClicked);

	if (Btn_Continue)
		Btn_Continue->OnClicked.AddUniqueDynamic(this, &ULB_MainMenuWidget::HandleContinueClicked);

	if (Btn_Option)
		Btn_Option->OnClicked.AddUniqueDynamic(this, &ULB_MainMenuWidget::HandleOptionClicked);

	if (Btn_Quit)
		Btn_Quit->OnClicked.AddUniqueDynamic(this, &ULB_MainMenuWidget::HandleQuitClicked);

	SetMenuButtonsEnabled(true);
	SetOptionPanelVisible(false);
}

void ULB_MainMenuWidget::NativeDestruct()
{
	if (Btn_NewGame)
		Btn_NewGame->OnClicked.RemoveAll(this);

	if (Btn_Continue)
		Btn_Continue->OnClicked.RemoveAll(this);

	if (Btn_Option)
		Btn_Option->OnClicked.RemoveAll(this);

	if (Btn_Quit)
		Btn_Quit->OnClicked.RemoveAll(this);

	if (CharacterCreateWidget)
	{
		CharacterCreateWidget->OnCharacterCreated.RemoveAll(this);
		CharacterCreateWidget->OnCanceled.RemoveAll(this);
		CharacterCreateWidget->RemoveFromParent();
		CharacterCreateWidget = nullptr;
	}

	Super::NativeDestruct();
}

void ULB_MainMenuWidget::HandleNewGameClicked()
{
	if (bIsTraveling)
		return;

	const ULB_SaveSubsystem* Save = ULB_SaveSubsystem::Get(this);
	if (Save && Save->FindEmptySlot() == INDEX_NONE)
	{
		// TODO(이어하기): 슬롯이 가득 찼다는 안내 + 이어하기 화면에서 삭제 유도
		UE_LOG(LogTemp, Warning, TEXT("[MainMenu] 캐릭터 슬롯 %d개가 가득 참"), ULB_SaveSubsystem::MaxSlots);
		PlayMenuSound(this, TAG_Sound_UI_Error);
		return;
	}

	if (!CharacterCreateWidgetClass)
	{
		// 생성 화면을 아직 지정 안 했으면 예전처럼 바로 테스트맵으로
		UE_LOG(LogTemp, Warning, TEXT("[MainMenu] CharacterCreateWidgetClass가 비어 있음 - 캐릭터 생성 없이 바로 이동"));
		PlayMenuSound(this, TAG_Sound_UI_Confirm);
		OpenGameLevel(NewGameOptions);
		return;
	}

	PlayMenuSound(this, TAG_Sound_UI_Open);
	OpenCharacterCreate();
}

void ULB_MainMenuWidget::HandleCharacterCreated(int32 SlotIndex)
{
	// 세이브 서브시스템이 방금 만든 캐릭터를 현재 캐릭터로 골라 둔 상태.
	// 게임 맵의 PlayerState가 그 유형의 PlayerDataAsset과 이름을 읽는다.
	UE_LOG(LogTemp, Log, TEXT("[MainMenu] 캐릭터 생성 완료 (슬롯 %d) - 게임 맵으로 이동"), SlotIndex);
	OpenGameLevel(NewGameOptions);
}

void ULB_MainMenuWidget::HandleCharacterCreateCanceled()
{
	CloseCharacterCreate();
}

void ULB_MainMenuWidget::OpenCharacterCreate()
{
	if (!CharacterCreateWidget)
	{
		CharacterCreateWidget = CreateWidget<ULB_CharacterCreateWidget>(GetOwningPlayer(), CharacterCreateWidgetClass);
		if (!CharacterCreateWidget)
			return;

		CharacterCreateWidget->OnCharacterCreated.AddUniqueDynamic(this, &ULB_MainMenuWidget::HandleCharacterCreated);
		CharacterCreateWidget->OnCanceled.AddUniqueDynamic(this, &ULB_MainMenuWidget::HandleCharacterCreateCanceled);
	}

	SetOptionPanelVisible(false);
	SetVisibility(ESlateVisibility::Collapsed);

	if (!CharacterCreateWidget->IsInViewport())
		CharacterCreateWidget->AddToViewport();

	CharacterCreateWidget->SetVisibility(ESlateVisibility::Visible);
	CharacterCreateWidget->OpenFlow();
}

void ULB_MainMenuWidget::CloseCharacterCreate()
{
	if (CharacterCreateWidget)
		CharacterCreateWidget->RemoveFromParent();

	SetVisibility(ESlateVisibility::Visible);
	SetMenuButtonsEnabled(true);	// 이어하기 버튼 상태 다시 계산
	SetKeyboardFocus();
}

void ULB_MainMenuWidget::HandleContinueClicked()
{
	if (bIsTraveling)
		return;

	if (!HasSaveData())
	{
		PlayMenuSound(this, TAG_Sound_UI_Error);
		return;
	}

	// TODO(이어하기): 슬롯 선택 화면 열기
	PlayMenuSound(this, TAG_Sound_UI_Open);
}

void ULB_MainMenuWidget::HandleOptionClicked()
{
	if (bIsTraveling)
		return;

	if (!OptionPanel)
	{
		// 옵션 창 미구현
		PlayMenuSound(this, TAG_Sound_UI_Error);
		return;
	}

	const bool bOpen = !IsOptionPanelVisible();
	SetOptionPanelVisible(bOpen);
	PlayMenuSound(this, bOpen ? TAG_Sound_UI_Open : TAG_Sound_UI_Close);
}

void ULB_MainMenuWidget::HandleQuitClicked()
{
	if (bIsTraveling)
		return;

	PlayMenuSound(this, TAG_Sound_UI_Click);
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

void ULB_MainMenuWidget::SetMenuButtonsEnabled(bool bEnabled)
{
	if (Btn_NewGame)
		Btn_NewGame->SetIsEnabled(bEnabled);

	if (Btn_Continue)
		Btn_Continue->SetIsEnabled(bEnabled && HasSaveData());

	if (Btn_Option)
		Btn_Option->SetIsEnabled(bEnabled);

	if (Btn_Quit)
		Btn_Quit->SetIsEnabled(bEnabled);
}

void ULB_MainMenuWidget::OpenGameLevel(const FString& Options)
{
	if (NewGameLevel.IsNull())
	{
		UE_LOG(LogTemp, Warning, TEXT("[MainMenu] NewGameLevel이 비어 있음 - WBP_MainMenu Class Defaults 확인"));
		PlayMenuSound(this, TAG_Sound_UI_Error);
		return;
	}

	bIsTraveling = true;
	SetMenuButtonsEnabled(false);
	SetOptionPanelVisible(false);

	// 메뉴의 UI 전용 입력 모드는 맵을 넘어가도 뷰포트에 남는다.
	// 게임 맵을 에디터에서 바로 켰을 때와 같은 상태로 돌려놓고 넘어간다.
	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->bShowMouseCursor = false;
	}

	UGameplayStatics::OpenLevelBySoftObjectPtr(this, NewGameLevel, true, Options);
}
