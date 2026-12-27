// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Menu/LB_CharacterCreateWidget.h"

#include "Components/EditableTextBox.h"
#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Components/WidgetSwitcher.h"
#include "Data/LB_DA_ClassInfo.h"
#include "PaperSprite.h"
#include "Subsystem/LB_SaveSubsystem.h"
#include "Subsystem/LB_SoundSubsystem.h"
#include "UI/Menu/LB_AppearancePageWidget.h"
#include "UI/Menu/LB_ClassListEntryWidget.h"
#include "UI/Menu/LB_ClassStatRowWidget.h"
#include "UI/SlateWidget/LB_Button.h"
#include "Utility/LB_NativeGameplayTag.h"

#define LOCTEXT_NAMESPACE "LB_CharacterCreate"

void ULB_CharacterCreateWidget::NativeConstruct()
{
	Super::NativeConstruct();

	SetIsFocusable(true);

	if (Btn_ClassNext)
		Btn_ClassNext->OnClicked.AddUniqueDynamic(this, &ULB_CharacterCreateWidget::HandleClassNextClicked);

	if (Btn_ClassBack)
		Btn_ClassBack->OnClicked.AddUniqueDynamic(this, &ULB_CharacterCreateWidget::HandleClassBackClicked);

	if (Btn_AppearanceNext)
		Btn_AppearanceNext->OnClicked.AddUniqueDynamic(this, &ULB_CharacterCreateWidget::HandleAppearanceNextClicked);

	if (Btn_AppearanceBack)
		Btn_AppearanceBack->OnClicked.AddUniqueDynamic(this, &ULB_CharacterCreateWidget::HandleAppearanceBackClicked);

	if (Btn_CheckName)
		Btn_CheckName->OnClicked.AddUniqueDynamic(this, &ULB_CharacterCreateWidget::HandleCheckNameClicked);

	if (Btn_Create)
		Btn_Create->OnClicked.AddUniqueDynamic(this, &ULB_CharacterCreateWidget::HandleCreateClicked);

	if (Btn_NameBack)
		Btn_NameBack->OnClicked.AddUniqueDynamic(this, &ULB_CharacterCreateWidget::HandleNameBackClicked);

	if (Input_Name)
	{
		Input_Name->OnTextChanged.AddUniqueDynamic(this, &ULB_CharacterCreateWidget::HandleNameTextChanged);
		Input_Name->OnTextCommitted.AddUniqueDynamic(this, &ULB_CharacterCreateWidget::HandleNameTextCommitted);
	}

	BuildClassList();
}

void ULB_CharacterCreateWidget::NativeDestruct()
{
	for (ULB_Button* Button : { Btn_ClassNext.Get(), Btn_ClassBack.Get(), Btn_AppearanceNext.Get(), Btn_AppearanceBack.Get(),
		Btn_CheckName.Get(), Btn_Create.Get(), Btn_NameBack.Get() })
	{
		if (Button)
			Button->OnClicked.RemoveAll(this);
	}

	if (Input_Name)
	{
		Input_Name->OnTextChanged.RemoveAll(this);
		Input_Name->OnTextCommitted.RemoveAll(this);
	}

	for (ULB_ClassListEntryWidget* Entry : ClassEntries)
	{
		if (Entry)
			Entry->OnSelected.Unbind();
	}

	Super::NativeDestruct();
}

FReply ULB_CharacterCreateWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape)
	{
		GoBack();
		return FReply::Handled();
	}

	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

// =====================================================================
// 흐름
// =====================================================================

void ULB_CharacterCreateWidget::OpenFlow()
{
	bCreating = false;
	Appearance = FLB_AppearanceData();
	SelectedClass = nullptr;

	if (ClassEntries.IsEmpty())
		BuildClassList();

	// 첫 번째 선택 가능 유형을 기본 선택
	ULB_DA_ClassInfo* First = nullptr;
	for (const ULB_ClassListEntryWidget* Entry : ClassEntries)
	{
		ULB_DA_ClassInfo* Info = Entry ? Entry->GetClassInfo() : nullptr;
		if (Info && Info->bPlayable)
		{
			First = Info;
			break;
		}
	}
	SelectClassInternal(First, false);

	ResetNamePage();
	GoToPage(ELB_CharacterCreatePage::Class);
	SetKeyboardFocus();
}

void ULB_CharacterCreateWidget::GoToPage(ELB_CharacterCreatePage NewPage)
{
	// 외형 페이지를 떠날 때 고른 값을 받아 둔다 (다음/이전/Esc 공통)
	if (AppearancePage && AppearancePage->IsOpen())
	{
		Appearance = AppearancePage->GetAppearance();
		AppearancePage->ClosePage();
	}

	if (PageSwitcher)
		PageSwitcher->SetActiveWidgetIndex(static_cast<int32>(NewPage));

	if (NewPage == ELB_CharacterCreatePage::Name)
	{
		if (Txt_Summary && SelectedClass)
		{
			Txt_Summary->SetText(AppearancePage
				? FText::Format(LOCTEXT("Summary", "{0} · {1}"), SelectedClass->DisplayName, AppearancePage->GetHairDisplayName())
				: SelectedClass->DisplayName);
		}

		if (Input_Name)
			Input_Name->SetKeyboardFocus();
	}
	else
	{
		SetKeyboardFocus();

		if (NewPage == ELB_CharacterCreatePage::Appearance && AppearancePage)
			AppearancePage->OpenPage(SelectedClass, Appearance);
	}

	BP_OnPageChanged(NewPage);
}

ELB_CharacterCreatePage ULB_CharacterCreateWidget::GetCurrentPage() const
{
	return PageSwitcher
		? static_cast<ELB_CharacterCreatePage>(PageSwitcher->GetActiveWidgetIndex())
		: ELB_CharacterCreatePage::Class;
}

void ULB_CharacterCreateWidget::GoBack()
{
	if (bCreating)
		return;

	switch (GetCurrentPage())
	{
	case ELB_CharacterCreatePage::Class:
		HandleClassBackClicked();
		break;
	case ELB_CharacterCreatePage::Appearance:
		HandleAppearanceBackClicked();
		break;
	case ELB_CharacterCreatePage::Name:
		HandleNameBackClicked();
		break;
	}
}

// =====================================================================
// ① 유형
// =====================================================================

void ULB_CharacterCreateWidget::BuildClassList()
{
	if (!ClassList)
		return;

	ClassList->ClearChildren();
	ClassEntries.Reset();

	if (!ClassRegistry)
	{
		UE_LOG(LogTemp, Warning, TEXT("[CharacterCreate] ClassRegistry가 비어 있음 - WBP_CharacterCreate Class Defaults 확인"));
		return;
	}

	if (!EntryWidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("[CharacterCreate] EntryWidgetClass가 비어 있음 - WBP_ClassListEntry 지정"));
		return;
	}

	for (ULB_DA_ClassInfo* Info : ClassRegistry->Classes)
	{
		if (!Info)
			continue;

		ULB_ClassListEntryWidget* Entry = CreateWidget<ULB_ClassListEntryWidget>(this, EntryWidgetClass);
		if (!Entry)
			continue;

		Entry->SetClassInfo(Info);
		Entry->OnSelected.BindUObject(this, &ULB_CharacterCreateWidget::SelectClass);
		ClassList->AddChild(Entry);
		ClassEntries.Add(Entry);
	}
}

void ULB_CharacterCreateWidget::SelectClass(ULB_DA_ClassInfo* ClassInfo)
{
	SelectClassInternal(ClassInfo, true);
}

void ULB_CharacterCreateWidget::SelectClassInternal(ULB_DA_ClassInfo* ClassInfo, bool bPlayClickSound)
{
	const bool bChanged = SelectedClass != ClassInfo;
	SelectedClass = ClassInfo;

	for (ULB_ClassListEntryWidget* Entry : ClassEntries)
	{
		if (Entry)
			Entry->SetSelected(Entry->GetClassInfo() == ClassInfo);
	}

	RefreshClassDetail();

	if (bChanged)
	{
		if (ClassInfo && bPlayClickSound)
			PlayUISound(TAG_Sound_UI_Click);

		BP_OnPreviewClassChanged(ClassInfo);
	}
}

void ULB_CharacterCreateWidget::RefreshClassDetail()
{
	ULB_DA_ClassInfo* Info = SelectedClass;

	if (Txt_ClassName)
		Txt_ClassName->SetText(Info ? Info->DisplayName : FText::GetEmpty());

	if (Txt_ClassWeapon)
		Txt_ClassWeapon->SetText(Info ? Info->WeaponText : FText::GetEmpty());

	if (Txt_ClassDesc)
		Txt_ClassDesc->SetText(Info ? Info->Description : FText::GetEmpty());

	if (StatList && StatRowClass)
	{
		RefreshStatList(Info);

		if (Txt_ClassStats)
			Txt_ClassStats->SetVisibility(ESlateVisibility::Collapsed);
	}
	else if (Txt_ClassStats)
	{
		Txt_ClassStats->SetText(Info ? MakeStatText(*Info) : FText::GetEmpty());
	}

	if (Img_ClassIcon)
	{
		UPaperSprite* Sprite = Info ? Info->Icon.LoadSynchronous() : nullptr;
		Img_ClassIcon->SetBrushResourceObject(Sprite);
		Img_ClassIcon->SetVisibility(Sprite ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	// 준비 중 유형은 설명만 보고 다음으로 못 감
	if (Btn_ClassNext)
		Btn_ClassNext->SetIsEnabled(Info && Info->bPlayable);
}

void ULB_CharacterCreateWidget::RefreshStatList(const ULB_DA_ClassInfo* Info)
{
	const int32 Count = Info ? Info->Stats.Num() : 0;

	// 모자란 줄만 새로 만든다
	while (StatRows.Num() < Count)
	{
		ULB_ClassStatRowWidget* Row = CreateWidget<ULB_ClassStatRowWidget>(this, StatRowClass);
		if (!Row)
			break;

		StatList->AddChild(Row);
		StatRows.Add(Row);
	}

	for (int32 i = 0; i < StatRows.Num(); ++i)
	{
		ULB_ClassStatRowWidget* Row = StatRows[i];
		if (!Row)
			continue;

		if (i < Count)
		{
			const FLB_ClassStat& Stat = Info->Stats[i];
			Row->SetStat(Stat.Label, Stat.Value, StatMaxValue);
			Row->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
		else
		{
			Row->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

FText ULB_CharacterCreateWidget::MakeStatText(const ULB_DA_ClassInfo& Info) const
{
	FString Out;
	for (const FLB_ClassStat& Stat : Info.Stats)
	{
		const int32 Filled = FMath::Clamp(Stat.Value, 0, StatMaxValue);

		if (!Out.IsEmpty())
			Out += TEXT("\n");

		Out += Stat.Label.ToString();
		Out += TEXT("  ");
		for (int32 i = 0; i < StatMaxValue; ++i)
			Out += (i < Filled) ? TEXT("■") : TEXT("□");
	}
	return FText::FromString(Out);
}

void ULB_CharacterCreateWidget::HandleClassNextClicked()
{
	if (!SelectedClass || !SelectedClass->bPlayable)
	{
		PlayUISound(TAG_Sound_UI_Error);
		return;
	}

	PlayUISound(TAG_Sound_UI_Confirm);
	GoToPage(ELB_CharacterCreatePage::Appearance);
}

void ULB_CharacterCreateWidget::HandleClassBackClicked()
{
	PlayUISound(TAG_Sound_UI_Cancel);
	BP_OnPreviewClassChanged(nullptr);	// 영상 정지
	OnCanceled.Broadcast();
}

// =====================================================================
// ② 외형
// =====================================================================

void ULB_CharacterCreateWidget::HandleAppearanceNextClicked()
{
	PlayUISound(TAG_Sound_UI_Confirm);
	GoToPage(ELB_CharacterCreatePage::Name);
}

void ULB_CharacterCreateWidget::HandleAppearanceBackClicked()
{
	PlayUISound(TAG_Sound_UI_Cancel);
	GoToPage(ELB_CharacterCreatePage::Class);
}

// =====================================================================
// ③ 이름
// =====================================================================

void ULB_CharacterCreateWidget::ResetNamePage()
{
	CheckedName.Reset();

	if (Input_Name)
		Input_Name->SetText(FText::GetEmpty());

	SetNameMessage(FText::Format(LOCTEXT("NameRule", "{0}~{1}자, 한글/영문/숫자"),
		ULB_SaveSubsystem::MinNameLength, ULB_SaveSubsystem::MaxNameLength), false);

	RefreshCreateButton();
}

void ULB_CharacterCreateWidget::SetNameMessage(const FText& Message, bool bError)
{
	if (!Txt_NameMessage)
		return;

	Txt_NameMessage->SetText(Message);
	Txt_NameMessage->SetColorAndOpacity(bError ? ErrorMessageColor : OkMessageColor);
}

void ULB_CharacterCreateWidget::RefreshCreateButton()
{
	if (Btn_Create)
		Btn_Create->SetIsEnabled(!CheckedName.IsEmpty() && !bCreating);

	if (Btn_CheckName)
		Btn_CheckName->SetIsEnabled(!bCreating);
}

void ULB_CharacterCreateWidget::HandleNameTextChanged(const FText& Text)
{
	// 확인한 이름에서 한 글자라도 바뀌면 다시 확인해야 함
	if (!CheckedName.IsEmpty() && Text.ToString().TrimStartAndEnd() != CheckedName)
	{
		CheckedName.Reset();
		RefreshCreateButton();
	}

	FText Error;
	if (!Text.IsEmpty() && !ULB_SaveSubsystem::ValidateNameFormat(Text.ToString(), Error))
	{
		SetNameMessage(Error, true);
		return;
	}

	if (CheckedName.IsEmpty())
		SetNameMessage(LOCTEXT("NeedCheck", "중복 확인을 눌러 주세요"), false);
}

void ULB_CharacterCreateWidget::HandleNameTextCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	if (CommitMethod != ETextCommit::OnEnter)
		return;

	// Enter: 확인 전이면 중복 확인, 확인했으면 생성
	if (CheckedName.IsEmpty())
		HandleCheckNameClicked();
	else
		HandleCreateClicked();
}

bool ULB_CharacterCreateWidget::CheckName()
{
	CheckedName.Reset();

	const FString Name = Input_Name ? Input_Name->GetText().ToString().TrimStartAndEnd() : FString();

	FText Error;
	if (!ULB_SaveSubsystem::ValidateNameFormat(Name, Error))
	{
		SetNameMessage(Error, true);
		return false;
	}

	const ULB_SaveSubsystem* Save = ULB_SaveSubsystem::Get(this);
	if (!Save)
	{
		SetNameMessage(LOCTEXT("NoSave", "세이브 시스템을 찾을 수 없어요"), true);
		return false;
	}

	if (Save->IsNameTaken(Name))
	{
		SetNameMessage(LOCTEXT("NameTaken", "이미 있는 이름이에요"), true);
		return false;
	}

	CheckedName = Name;
	SetNameMessage(LOCTEXT("NameOk", "사용할 수 있는 이름이에요"), false);
	return true;
}

void ULB_CharacterCreateWidget::HandleCheckNameClicked()
{
	if (bCreating)
		return;

	const bool bOk = CheckName();
	PlayUISound(bOk ? TAG_Sound_UI_Confirm : TAG_Sound_UI_Error);
	RefreshCreateButton();
}

void ULB_CharacterCreateWidget::HandleCreateClicked()
{
	if (bCreating)
		return;

	TryCreate();
}

void ULB_CharacterCreateWidget::TryCreate()
{
	if (CheckedName.IsEmpty() || !SelectedClass)
	{
		PlayUISound(TAG_Sound_UI_Error);
		return;
	}

	ULB_SaveSubsystem* Save = ULB_SaveSubsystem::Get(this);
	if (!Save)
	{
		PlayUISound(TAG_Sound_UI_Error);
		return;
	}

	bCreating = true;
	RefreshCreateButton();

	int32 SlotIndex = INDEX_NONE;
	const ELB_CreateCharacterResult Result = Save->CreateCharacter(CheckedName, SelectedClass->ClassTag, Appearance, SlotIndex);

	if (Result != ELB_CreateCharacterResult::Success)
	{
		bCreating = false;

		// 확인 뒤에 이름이 생겼거나 형식이 바뀐 경우는 다시 확인하게 한다
		if (Result == ELB_CreateCharacterResult::NameTaken || Result == ELB_CreateCharacterResult::InvalidName)
			CheckedName.Reset();

		SetNameMessage(GetCreateResultText(Result), true);
		RefreshCreateButton();
		PlayUISound(TAG_Sound_UI_Error);
		return;
	}

	PlayUISound(TAG_Sound_UI_Confirm);
	BP_OnPreviewClassChanged(nullptr);	// 영상 정지
	OnCharacterCreated.Broadcast(SlotIndex);
}

void ULB_CharacterCreateWidget::HandleNameBackClicked()
{
	if (bCreating)
		return;

	PlayUISound(TAG_Sound_UI_Cancel);
	GoToPage(ELB_CharacterCreatePage::Appearance);
}

FText ULB_CharacterCreateWidget::GetCreateResultText(ELB_CreateCharacterResult Result)
{
	switch (Result)
	{
	case ELB_CreateCharacterResult::Success:
		return FText::GetEmpty();
	case ELB_CreateCharacterResult::InvalidName:
		return LOCTEXT("R_InvalidName", "이름 형식이 맞지 않아요");
	case ELB_CreateCharacterResult::NameTaken:
		return LOCTEXT("R_NameTaken", "이미 있는 이름이에요");
	case ELB_CreateCharacterResult::NoEmptySlot:
		return LOCTEXT("R_NoSlot", "캐릭터 슬롯이 가득 찼어요 (최대 4개)");
	case ELB_CreateCharacterResult::InvalidClass:
		return LOCTEXT("R_InvalidClass", "유형 정보가 잘못됐어요");
	case ELB_CreateCharacterResult::SaveFailed:
		return LOCTEXT("R_SaveFailed", "저장에 실패했어요. 다시 시도해 주세요");
	}
	return FText::GetEmpty();
}

void ULB_CharacterCreateWidget::PlayUISound(const FGameplayTag& SoundTag) const
{
	if (ULB_SoundSubsystem* Sound = ULB_SoundSubsystem::Get(this))
		Sound->PlayUISound(SoundTag);
}

#undef LOCTEXT_NAMESPACE
