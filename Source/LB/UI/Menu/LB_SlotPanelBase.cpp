// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Menu/LB_SlotPanelBase.h"

#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Data/LB_DA_ClassInfo.h"
#include "Subsystem/LB_SaveSubsystem.h"
#include "Subsystem/LB_SoundSubsystem.h"
#include "UI/Menu/LB_SaveSlotEntry.h"
#include "UI/SlateWidget/LB_Button.h"
#include "UObject/ConstructorHelpers.h"
#include "Utility/LB_NativeGameplayTag.h"

#define LOCTEXT_NAMESPACE "LB_SlotPanel"

ULB_SlotPanelBase::ULB_SlotPanelBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FClassFinder<ULB_SaveSlotEntry> EntryFinder(
		TEXT("/Game/LB/UI/Menu/WBP_SaveSlotEntry.WBP_SaveSlotEntry_C"));
	if (EntryFinder.Succeeded())
		EntryClass = EntryFinder.Class;

	ClassRegistry = TSoftObjectPtr<ULB_DA_ClassRegistry>(
		FSoftObjectPath(TEXT("/Game/LB/Data/Class/DA_ClassRegistry.DA_ClassRegistry")));
}

void ULB_SlotPanelBase::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Confirm)
		Btn_Confirm->OnClicked.AddUniqueDynamic(this, &ULB_SlotPanelBase::HandleConfirmClicked);

	if (Btn_Delete)
		Btn_Delete->OnClicked.AddUniqueDynamic(this, &ULB_SlotPanelBase::HandleDeleteClicked);
}

void ULB_SlotPanelBase::NativeDestruct()
{
	if (Btn_Confirm)
		Btn_Confirm->OnClicked.RemoveAll(this);

	if (Btn_Delete)
		Btn_Delete->OnClicked.RemoveAll(this);

	Super::NativeDestruct();
}

void ULB_SlotPanelBase::OpenPanel()
{
	BuildEntries();
	RefreshSlots();
	SelectSlot(GetInitialSlot());
}

void ULB_SlotPanelBase::BuildEntries()
{
	if (!SlotList || !Entries.IsEmpty())
		return;

	if (!EntryClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("[SlotPanel] %s의 EntryClass가 비어 있음 - Class Defaults 확인"), *GetClass()->GetName());
		return;
	}

	// 디자이너에서 미리보기로 넣어 둔 것이 있으면 치운다
	SlotList->ClearChildren();

	for (int32 i = 0; i < ULB_SaveSubsystem::MaxSlots; ++i)
	{
		ULB_SaveSlotEntry* Entry = CreateWidget<ULB_SaveSlotEntry>(this, EntryClass);
		if (!Entry)
			continue;

		Entry->OnSelected.BindUObject(this, &ULB_SlotPanelBase::HandleSlotSelected);
		SlotList->AddChild(Entry);
		Entries.Add(Entry);
	}
}

void ULB_SlotPanelBase::RefreshSlots()
{
	const ULB_SaveSubsystem* Save = ULB_SaveSubsystem::Get(this);
	if (!Save)
		return;

	const TArray<FLB_CharacterSummary> Summaries = Save->GetSlotSummaries();
	for (int32 i = 0; i < Entries.Num(); ++i)
	{
		if (!Entries[i] || !Summaries.IsValidIndex(i))
			continue;

		Entries[i]->SetSlot(i, Summaries[i], GetClassName(Summaries[i]), IsPlayingSlot(i));
	}
}

void ULB_SlotPanelBase::HandleSlotSelected(int32 SlotIndex)
{
	PlayUISound(TAG_Sound_UI_Click);
	SelectSlot(SlotIndex);
}

void ULB_SlotPanelBase::SelectSlot(int32 SlotIndex)
{
	SelectedSlot = SlotIndex;
	PendingAction = EPendingAction::None;

	for (ULB_SaveSlotEntry* Entry : Entries)
	{
		if (Entry)
			Entry->SetSelected(Entry->GetSlotIndex() == SelectedSlot);
	}

	RefreshState();
}

void ULB_SlotPanelBase::HandleConfirmClicked()
{
	if (PendingAction == EPendingAction::None)
	{
		OnConfirmClicked();
		return;
	}

	if (FPlatformTime::Seconds() - PendingStartTime < 0.4)
		return;

	const EPendingAction Action = PendingAction;
	PendingAction = EPendingAction::None;

	if (Action == EPendingAction::Delete)
		DeleteSelectedSlot();
	else
		OnConfirmAccepted();
}

void ULB_SlotPanelBase::HandleDeleteClicked()
{
	if (PendingAction != EPendingAction::None)
	{
		// 취소
		PlayUISound(TAG_Sound_UI_Cancel);
		SelectSlot(SelectedSlot);
		return;
	}

	BeginPending(EPendingAction::Delete);
}

void ULB_SlotPanelBase::AskConfirm()
{
	BeginPending(EPendingAction::Confirm);
}

void ULB_SlotPanelBase::BeginPending(EPendingAction Action)
{
	PendingAction = Action;
	PendingStartTime = FPlatformTime::Seconds();
	PlayUISound(TAG_Sound_UI_Notify);
	RefreshState();
}

void ULB_SlotPanelBase::DeleteSelectedSlot()
{
	// 플레이 중인 슬롯을 지우면 저장할 캐릭터가 사라지므로 막는다
	ULB_SaveSubsystem* Save = ULB_SaveSubsystem::Get(this);
	const bool bDeleted = Save && !IsPlayingSlot(SelectedSlot) && Save->DeleteCharacter(SelectedSlot);

	RefreshSlots();
	RefreshState();

	if (!bDeleted)
	{
		SetGuide(LOCTEXT("DeleteFailed", "삭제에 실패했어요. 다시 시도해 주세요."), WarningColor);
		PlayUISound(TAG_Sound_UI_Error);
		return;
	}

	SetGuide(FText::Format(LOCTEXT("Deleted", "{0}번 슬롯의 데이터를 지웠어요."), GetSlotNumber(SelectedSlot)), OkColor);
	PlayUISound(TAG_Sound_UI_Confirm);
	OnSlotDeleted.ExecuteIfBound();
}

void ULB_SlotPanelBase::RefreshState()
{
	FLB_CharacterSummary Summary;
	const bool bUsed = GetSelectedSummary(Summary) && Summary.bUsed;

	if (PendingAction == EPendingAction::None)
	{
		SetButton(Btn_Delete, LOCTEXT("Delete", "삭제"), WarningColor, bUsed && !IsPlayingSlot(SelectedSlot));
		RefreshIdle();
		return;
	}

	SetButton(Btn_Delete, LOCTEXT("Cancel", "취소"), GuideColor, true);

	if (PendingAction == EPendingAction::Confirm)
	{
		RefreshAsking();
		return;
	}

	SetConfirmButton(LOCTEXT("ConfirmDelete", "지우기"), WarningColor, true);
	SetGuide(FText::Format(LOCTEXT("AskDelete", "{0}번 '{1}' 데이터를 지울까요? 되돌릴 수 없어요."),
		GetSlotNumber(SelectedSlot), FText::FromString(Summary.CharacterName)), WarningColor);
}

bool ULB_SlotPanelBase::GetSelectedSummary(FLB_CharacterSummary& OutSummary) const
{
	const ULB_SaveSubsystem* Save = ULB_SaveSubsystem::Get(this);
	if (!Save)
		return false;

	const TArray<FLB_CharacterSummary> Summaries = Save->GetSlotSummaries();
	if (!Summaries.IsValidIndex(SelectedSlot))
		return false;

	OutSummary = Summaries[SelectedSlot];
	return true;
}

FText ULB_SlotPanelBase::GetSlotNumber(int32 SlotIndex)
{
	return FText::AsNumber(SlotIndex + 1);
}

void ULB_SlotPanelBase::SetConfirmButton(const FText& Label, FColor Color, bool bEnabled) const
{
	SetButton(Btn_Confirm, Label, Color, bEnabled);
}

void ULB_SlotPanelBase::SetButton(ULB_Button* Button, const FText& Label, FColor Color, bool bEnabled) const
{
	if (!Button)
		return;

	Button->SetIsEnabled(bEnabled);
	Button->SetLabelText(Label);
	Button->SetTextColor(Color);
	Button->SetBorderColor(FLinearColor::FromSRGBColor(Color));
}

void ULB_SlotPanelBase::SetGuide(const FText& Text, FColor Color) const
{
	if (!Txt_Guide)
		return;

	Txt_Guide->SetText(Text);
	Txt_Guide->SetColorAndOpacity(FSlateColor(FLinearColor::FromSRGBColor(Color)));
}

FText ULB_SlotPanelBase::GetClassName(const FLB_CharacterSummary& Summary) const
{
	const ULB_DA_ClassRegistry* Registry = Summary.bUsed ? ClassRegistry.LoadSynchronous() : nullptr;
	const ULB_DA_ClassInfo* Info = Registry ? Registry->FindClass(Summary.ClassTag) : nullptr;
	return Info ? Info->DisplayName : FText::GetEmpty();
}

void ULB_SlotPanelBase::PlayUISound(const FGameplayTag& SoundTag) const
{
	if (ULB_SoundSubsystem* Sound = ULB_SoundSubsystem::Get(this))
		Sound->PlayUISound(SoundTag);
}

#undef LOCTEXT_NAMESPACE
