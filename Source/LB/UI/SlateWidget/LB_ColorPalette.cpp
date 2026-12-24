// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/SlateWidget/LB_ColorPalette.h"

#include "HAL/PlatformTime.h"
#include "Styling/CoreStyle.h"
#include "UI/Slate/SLB_Button.h"
#include "UI/Slate/SLB_ColorPalette.h"
#include "UI/SlateWidget/LB_TextBlock.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SMenuAnchor.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

ULB_ColorPalette::ULB_ColorPalette()
{
	Font = ULB_TextBlock::MakeDefaultFont(11);

	ButtonText = NSLOCTEXT("LB", "ColorPaletteButton", "머리색");
	ButtonFont = ULB_TextBlock::MakeDefaultFont(16);
	ButtonStyle.BoxSize = FVector2D(140.f, 40.f);

	Presets = {
		// 어두운 색 → 갈색
		FColor(28, 26, 30), FColor(58, 58, 64), FColor(43, 28, 22), FColor(74, 46, 30), FColor(107, 66, 38), FColor(146, 96, 56),
		// 금발 → 은색, 붉은색
		FColor(196, 150, 86), FColor(226, 194, 132), FColor(240, 230, 210), FColor(169, 176, 188), FColor(122, 38, 32), FColor(178, 58, 44),
		// 포인트 색
		FColor(214, 112, 58), FColor(227, 138, 174), FColor(108, 75, 166), FColor(47, 90, 178), FColor(72, 160, 158)
	};
}

FLB_ColorPaletteLook ULB_ColorPalette::MakeLook() const
{
	FLB_ColorPaletteLook Look;
	Look.Presets = Presets;
	Look.Columns = Columns;
	Look.CellSize = CellSize;
	Look.PickerSize = PickerSize;
	Look.Font = Font;
	return Look;
}

TSharedRef<SLB_ColorPalette> ULB_ColorPalette::MakePalette()
{
	TSharedRef<SLB_ColorPalette> Palette = SNew(SLB_ColorPalette)
		.Look(MakeLook())
		.OnColorPicked(FLB_OnPaletteColorPicked::CreateUObject(this, &ULB_ColorPalette::HandleColorPicked));

	Palette->SetColor(Color);
	Palette->SetExpanded(bStartExpanded);
	MyPalette = Palette;
	return Palette;
}

TSharedRef<SWidget> ULB_ColorPalette::RebuildWidget()
{
	if (bOpenAsPopup)
		return MakePopupButton();

	return MakePalette();
}

// =====================================================================
// 버튼 + 팝업
// =====================================================================

TSharedRef<SWidget> ULB_ColorPalette::MakePopupButton()
{
	SAssignNew(MyButton, SLB_Button)
		.OnClicked(FOnClicked::CreateUObject(this, &ULB_ColorPalette::HandleButtonClicked));

	MyButton->ApplyStyle(ButtonStyle);
	MyButton->SetContent(
		SNew(SHorizontalBox)
		.Visibility(EVisibility::HitTestInvisible)

		// 지금 색 견본
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(10.f, 0.f, 8.f, 0.f)
		[
			SNew(SBox)
			.WidthOverride(18.f)
			.HeightOverride(18.f)
			[
				SNew(SImage)
				.Image(FCoreStyle::Get().GetBrush("GenericWhiteBox"))
				.ColorAndOpacity_Lambda([this]() { return FSlateColor(Color); })
			]
		]

		+ SHorizontalBox::Slot()
		.FillWidth(1.f)
		.VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text_Lambda([this]() { return ButtonText; })
			.Font_Lambda([this]() { return ButtonFont; })
			.ColorAndOpacity_Lambda([this]() { return FSlateColor(ButtonStyle.BorderColor); })
		]);

	// Method를 직접 지정하면 팝업이 열려 있는 동안 에디터가 게임 화면 갱신을 멈춘다.
	// 비워 두면 게임 뷰포트가 "같은 창에 띄우고 멈추지 않음"으로 정해 준다
	SAssignNew(MyAnchor, SMenuAnchor)
		.Placement(MenuPlacement_BelowAnchor)
		.FitInWindow(true)
		.OnGetMenuContent(FOnGetContent::CreateUObject(this, &ULB_ColorPalette::HandleGetPopupContent))
		.OnMenuOpenChanged(FOnIsOpenChanged::CreateUObject(this, &ULB_ColorPalette::HandlePopupOpenChanged))
		[
			MyButton.ToSharedRef()
		];

	// 슬롯이 넓어도 버튼이 늘어나지 않게 왼쪽에 붙인다
	return SNew(SBox)
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Top)
		[
			MyAnchor.ToSharedRef()
		];
}

TSharedRef<SWidget> ULB_ColorPalette::HandleGetPopupContent()
{
	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush("GenericWhiteBox");

	return SNew(SBorder)
		.BorderImage(WhiteBrush)
		.BorderBackgroundColor(ButtonStyle.BorderColor)
		.Padding(1.f)
		[
			SNew(SBorder)
			.BorderImage(WhiteBrush)
			.BorderBackgroundColor(FLinearColor(0.015f, 0.02f, 0.03f))
			.Padding(8.f)
			[
				MakePalette()
			]
		];
}

FReply ULB_ColorPalette::HandleButtonClicked()
{
	if (!MyAnchor.IsValid())
		return FReply::Handled();

	if (MyAnchor->IsOpen())
	{
		MyAnchor->SetIsOpen(false);
		return FReply::Handled();
	}

	// 열린 상태에서 버튼을 누르면 누르는 순간 이미 닫혀 있다. 그 클릭으로 다시 열지 않는다
	constexpr double ReopenDelay = 0.25;
	if (FPlatformTime::Seconds() - PopupClosedTime > ReopenDelay)
		MyAnchor->SetIsOpen(true);

	return FReply::Handled();
}

void ULB_ColorPalette::HandlePopupOpenChanged(bool bOpen)
{
	if (bOpen)
		return;

	PopupClosedTime = FPlatformTime::Seconds();
	MyPalette.Reset();
}

// =====================================================================
// UWidget
// =====================================================================

void ULB_ColorPalette::SynchronizeProperties()
{
	Super::SynchronizeProperties();

	if (MyButton.IsValid())
		MyButton->ApplyStyle(ButtonStyle);

	if (!MyPalette.IsValid())
		return;

	MyPalette->SetLook(MakeLook());
	MyPalette->SetColor(Color);

	if (!bOpenAsPopup)
		MyPalette->SetExpanded(bStartExpanded);
}

void ULB_ColorPalette::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);

	if (MyAnchor.IsValid() && MyAnchor->IsOpen())
		MyAnchor->SetIsOpen(false);

	MyPalette.Reset();
	MyButton.Reset();
	MyAnchor.Reset();
}

void ULB_ColorPalette::SetColor(const FLinearColor& InColor)
{
	Color = InColor;

	if (MyPalette.IsValid())
		MyPalette->SetColor(Color);
}

void ULB_ColorPalette::HandleColorPicked(FLinearColor InColor)
{
	Color = InColor;
	OnColorChanged.ExecuteIfBound(Color);
}

// =====================================================================
// 피부색 팔레트
// =====================================================================

ULB_SkinPalette::ULB_SkinPalette()
{
	ButtonText = NSLOCTEXT("LB", "SkinPaletteButton", "피부색");

	Presets = {
		// 원래 피부 → 태닝
		FColor(255, 255, 255), FColor(255, 243, 232), FColor(250, 229, 210), FColor(242, 212, 186), FColor(230, 193, 162), FColor(214, 172, 138),
		// 구릿빛 → 어두운 피부
		FColor(196, 152, 118), FColor(176, 131, 98), FColor(152, 109, 80), FColor(128, 89, 65), FColor(104, 71, 53), FColor(82, 56, 44),
		// 붉은 톤, 창백한 톤, 판타지 톤
		FColor(255, 222, 222), FColor(226, 232, 245), FColor(176, 200, 176), FColor(164, 186, 226), FColor(196, 172, 224)
	};

	SetColor(FLinearColor::White);
}

#if WITH_EDITOR
const FText ULB_ColorPalette::GetPaletteCategory()
{
	return FText::FromString(TEXT("LB"));
}
#endif
