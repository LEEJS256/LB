// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Menu/LB_OptionPanel.h"

#include "Subsystem/LB_SoundSubsystem.h"
#include "UI/Menu/LB_AppearanceSliderRow.h"

#define LOCTEXT_NAMESPACE "LB_OptionPanel"

void ULB_OptionPanel::NativeConstruct()
{
	Super::NativeConstruct();

	SetupRow(Row_Master, LOCTEXT("Master", "전체 음량"), ELB_SoundVolume::Master);
	SetupRow(Row_BGM, LOCTEXT("BGM", "배경음"), ELB_SoundVolume::BGM);
	SetupRow(Row_SFX, LOCTEXT("SFX", "효과음"), ELB_SoundVolume::SFX);
	SetupRow(Row_UI, LOCTEXT("UI", "UI 소리"), ELB_SoundVolume::UI);

	RefreshValues();
}

void ULB_OptionPanel::NativeDestruct()
{
	// 창을 연 채로 맵을 이동하거나 게임을 꺼도 값이 남게
	SaveOptions();

	for (ULB_AppearanceSliderRow* Row : { Row_Master.Get(), Row_BGM.Get(), Row_SFX.Get(), Row_UI.Get() })
	{
		if (Row)
			Row->OnChanged.Unbind();
	}

	Super::NativeDestruct();
}

void ULB_OptionPanel::SetupRow(ULB_AppearanceSliderRow* Row, const FText& Label, ELB_SoundVolume Category)
{
	if (!Row)
		return;

	Row->Setup(Label, 0.f, 1.f);
	Row->OnChanged.BindUObject(this, &ULB_OptionPanel::HandleVolumeChanged, Category);
}

void ULB_OptionPanel::RefreshValues()
{
	const ULB_SoundSubsystem* Sound = ULB_SoundSubsystem::Get(this);
	if (!Sound)
		return;

	if (Row_Master)
		Row_Master->SetValue(Sound->GetVolume(ELB_SoundVolume::Master));

	if (Row_BGM)
		Row_BGM->SetValue(Sound->GetVolume(ELB_SoundVolume::BGM));

	if (Row_SFX)
		Row_SFX->SetValue(Sound->GetVolume(ELB_SoundVolume::SFX));

	if (Row_UI)
		Row_UI->SetValue(Sound->GetVolume(ELB_SoundVolume::UI));
}

void ULB_OptionPanel::HandleVolumeChanged(float Value, ELB_SoundVolume Category)
{
	ULB_SoundSubsystem* Sound = ULB_SoundSubsystem::Get(this);
	if (!Sound)
		return;

	Sound->SetVolume(Category, Value);
	bDirty = true;
}

void ULB_OptionPanel::SaveOptions()
{
	if (!bDirty)
		return;

	const ULB_SoundSubsystem* Sound = ULB_SoundSubsystem::Get(this);
	if (!Sound)
		return;

	Sound->SaveVolumes();
	bDirty = false;
}

#undef LOCTEXT_NAMESPACE
