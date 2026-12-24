// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Slate/SLB_ColorPalette.h"

#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Rendering/DrawElements.h"
#include "TextureResource.h"
#include "Widgets/Input/SEditableText.h"
#include "Widgets/Layout/SBox.h"

namespace LBColorPalette
{
	constexpr float CellGap = 6.f;
	constexpr float SectionGap = 12.f;
	constexpr float HueWidth = 14.f;
	constexpr float HueGap = 12.f;
	constexpr float CodeHeight = 26.f;
	constexpr float CodeGap = 8.f;

	// 흰 테두리가 잘리지 않게 바깥에 두는 여백
	constexpr float Margin = 4.f;

	FBox2f MakeRect(float X, float Y, float Width, float Height)
	{
		return FBox2f(FVector2f(X, Y), FVector2f(X + Width, Y + Height));
	}

	float ClampedAlpha(float Value, float Min, float Max)
	{
		return FMath::Clamp((Value - Min) / FMath::Max(Max - Min, 1.f), 0.f, 1.f);
	}
}

void SLB_ColorPalette::Construct(const FArguments& InArgs)
{
	Look = InArgs._Look;
	OnColorPicked = InArgs._OnColorPicked;

	SolidBrush = FSlateColorBrush(FLinearColor::White);
	RingBrush = FSlateRoundedBoxBrush(FLinearColor::Transparent, 7.f, FLinearColor::White, 2.f);

	constexpr int32 Steps = 256;
	TArray<FColor> WhitePixels;
	TArray<FColor> BlackPixels;
	TArray<FColor> HuePixels;
	for (int32 i = 0; i < Steps; ++i)
	{
		const uint8 Step = static_cast<uint8>(i);
		WhitePixels.Add(FColor(255, 255, 255, 255 - Step));
		BlackPixels.Add(FColor(0, 0, 0, Step));
		HuePixels.Add(FLinearColor(360.f * i / (Steps - 1), 1.f, 1.f).HSVToLinearRGB().ToFColor(false));
	}

	SetupBrush(WhiteFadeBrush, WhiteFadeTexture, Steps, 1, WhitePixels);
	SetupBrush(BlackFadeBrush, BlackFadeTexture, 1, Steps, BlackPixels);
	SetupBrush(HueBrush, HueTexture, 1, Steps, HuePixels);

	// 색 코드 입력 칸만 진짜 자식 위젯이고, 나머지는 OnPaint에서 직접 그린다
	ChildSlot
	.HAlign(HAlign_Left)
	.VAlign(VAlign_Top)
	.Padding(TAttribute<FMargin>::CreateSP(this, &SLB_ColorPalette::GetCodePadding))
	[
		SNew(SBox)
		.WidthOverride(this, &SLB_ColorPalette::GetCodeWidth)
		.HeightOverride(this, &SLB_ColorPalette::GetCodeHeight)
		.Visibility(this, &SLB_ColorPalette::GetCodeVisibility)
		.VAlign(VAlign_Center)
		[
			SAssignNew(CodeText, SEditableText)
			.Font(this, &SLB_ColorPalette::GetCodeFont)
			.ColorAndOpacity(FSlateColor(FLinearColor::White))
			.SelectAllTextWhenFocused(true)
			.ClearKeyboardFocusOnCommit(true)
			.OnTextChanged(this, &SLB_ColorPalette::HandleCodeChanged)
			.OnTextCommitted(this, &SLB_ColorPalette::HandleCodeCommitted)
		]
	];

	RefreshCodeText(true);
}

void SLB_ColorPalette::SetupBrush(FSlateBrush& Brush, TStrongObjectPtr<UTexture2D>& Texture, int32 Width, int32 Height, const TArray<FColor>& Pixels)
{
	Texture.Reset(UTexture2D::CreateTransient(Width, Height, PF_B8G8R8A8));
	if (!Texture.IsValid())
		return;

	Texture->SRGB = true;
	Texture->Filter = TF_Bilinear;
	Texture->AddressX = TA_Clamp;
	Texture->AddressY = TA_Clamp;
	Texture->NeverStream = true;

	FTexture2DMipMap& Mip = Texture->GetPlatformData()->Mips[0];
	void* Data = Mip.BulkData.Lock(LOCK_READ_WRITE);
	FMemory::Memcpy(Data, Pixels.GetData(), Pixels.Num() * sizeof(FColor));
	Mip.BulkData.Unlock();
	Texture->UpdateResource();

	Brush.DrawAs = ESlateBrushDrawType::Image;
	Brush.ImageSize = FVector2D(Width, Height);
	Brush.SetResourceObject(Texture.Get());
}

// =====================================================================
// 색 변환
// =====================================================================

FLinearColor SLB_ColorPalette::HSVToColor(const FLinearColor& InHSV)
{
	// HSV는 화면 색 기준이라 sRGB 값으로 만든 뒤 선형으로 바꾼다
	return FLinearColor(InHSV.HSVToLinearRGB().ToFColor(false));
}

FLinearColor SLB_ColorPalette::ColorToHSV(const FLinearColor& InColor)
{
	return InColor.ToFColorSRGB().ReinterpretAsLinear().LinearRGBToHSV();
}

void SLB_ColorPalette::SetColor(const FLinearColor& InColor)
{
	// 같은 색이면 그대로 둔다. 채도를 0으로 내려도 색상 위치가 안 사라지게
	if (HSVToColor(HSV).ToFColorSRGB() == InColor.ToFColorSRGB())
		return;

	HSV = ColorToHSV(InColor);
	RefreshCodeText();
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SLB_ColorPalette::SetLook(const FLB_ColorPaletteLook& InLook)
{
	Look = InLook;
	Invalidate(EInvalidateWidgetReason::Layout);
}

void SLB_ColorPalette::SetExpanded(bool bInExpanded)
{
	if (bExpanded == bInExpanded)
		return;

	bExpanded = bInExpanded;
	Invalidate(EInvalidateWidgetReason::Layout);
}

// =====================================================================
// 배치
// =====================================================================

int32 SLB_ColorPalette::GetColumnCount() const
{
	return FMath::Max(Look.Columns, 1);
}

FBox2f SLB_ColorPalette::GetCellRect(int32 Index) const
{
	using namespace LBColorPalette;

	const float Step = Look.CellSize + CellGap;
	return MakeRect(Margin + Step * (Index % GetColumnCount()), Margin + Step * (Index / GetColumnCount()),
		Look.CellSize, Look.CellSize);
}

float SLB_ColorPalette::GetGridHeight() const
{
	// 예시 색 + 무지개 칸 1개
	const int32 Rows = FMath::DivideAndRoundUp(Look.Presets.Num() + 1, GetColumnCount());
	return Rows * (Look.CellSize + LBColorPalette::CellGap) - LBColorPalette::CellGap;
}

FBox2f SLB_ColorPalette::GetHueRect() const
{
	using namespace LBColorPalette;
	return MakeRect(Margin, Margin + GetGridHeight() + SectionGap, HueWidth, Look.PickerSize);
}

FBox2f SLB_ColorPalette::GetBoxRect() const
{
	using namespace LBColorPalette;

	const FBox2f Hue = GetHueRect();
	return MakeRect(Hue.Max.X + HueGap, Hue.Min.Y, Look.PickerSize, Look.PickerSize);
}

FBox2f SLB_ColorPalette::GetSampleRect() const
{
	using namespace LBColorPalette;

	const FBox2f Box = GetBoxRect();
	return MakeRect(Box.Min.X, Box.Max.Y + CodeGap, CodeHeight, CodeHeight);
}

FBox2f SLB_ColorPalette::GetCodeRect() const
{
	const FBox2f Box = GetBoxRect();
	const FBox2f Sample = GetSampleRect();
	return FBox2f(FVector2f(Sample.Max.X + 4.f, Sample.Min.Y), FVector2f(Box.Max.X, Sample.Max.Y));
}

FVector2D SLB_ColorPalette::ComputeDesiredSize(float) const
{
	using namespace LBColorPalette;

	const int32 Columns = GetColumnCount();
	float Width = Margin * 2.f + Columns * (Look.CellSize + CellGap) - CellGap;
	float Height = Margin * 2.f + GetGridHeight();

	if (bExpanded)
	{
		const FBox2f Code = GetCodeRect();
		Width = FMath::Max(Width, Code.Max.X + Margin);
		Height = Code.Max.Y + Margin;
	}

	return FVector2D(Width, Height);
}

// =====================================================================
// 그리기
// =====================================================================

int32 SLB_ColorPalette::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const FLinearColor WidgetTint = InWidgetStyle.GetColorAndOpacityTint();
	const FLinearColor White = FLinearColor::White;
	const FLinearColor LineColor(1.f, 1.f, 1.f, 0.35f);

	auto Draw = [&](int32 Layer, const FBox2f& Rect, const FSlateBrush& Brush, const FLinearColor& Color)
	{
		FSlateDrawElement::MakeBox(OutDrawElements, Layer,
			AllottedGeometry.ToPaintGeometry(Rect.GetSize(), FSlateLayoutTransform(Rect.Min)),
			&Brush, ESlateDrawEffect::None, Color * WidgetTint);
	};

	const FLinearColor CurrentColor = HSVToColor(HSV);
	const FColor CurrentCode = CurrentColor.ToFColorSRGB();

	// ---- 색 예시 칸 (고른 칸은 흰 테두리) ----
	const int32 CustomIndex = Look.Presets.Num();
	for (int32 i = 0; i < CustomIndex; ++i)
	{
		const FColor& Preset = Look.Presets[i];
		const bool bSelected = !bExpanded && Preset.R == CurrentCode.R && Preset.G == CurrentCode.G && Preset.B == CurrentCode.B;

		const FBox2f Cell = GetCellRect(i);
		if (bSelected)
			Draw(LayerId, Cell.ExpandBy(2.f), SolidBrush, White);

		Draw(LayerId + 1, Cell, SolidBrush, FLinearColor(Preset));
	}

	// ---- 무지개 칸 (직접 고르기) ----
	const FBox2f CustomCell = GetCellRect(CustomIndex);
	if (bExpanded)
		Draw(LayerId, CustomCell.ExpandBy(2.f), SolidBrush, White);

	Draw(LayerId + 1, CustomCell, HueBrush, White);
	Draw(LayerId + 2, CustomCell, WhiteFadeBrush, White);

	if (!bExpanded)
		return LayerId + 2;

	// ---- 색상 띠 ----
	const FBox2f Hue = GetHueRect();
	Draw(LayerId, Hue.ExpandBy(1.f), SolidBrush, LineColor);
	Draw(LayerId + 1, Hue, HueBrush, White);

	const float HueY = FMath::Lerp(Hue.Min.Y, Hue.Max.Y, FMath::Clamp(HSV.R / 360.f, 0.f, 1.f));
	const FBox2f HueBar(FVector2f(Hue.Min.X - 3.f, HueY - 2.f), FVector2f(Hue.Max.X + 3.f, HueY + 2.f));
	Draw(LayerId + 4, HueBar.ExpandBy(1.f), SolidBrush, FLinearColor::Black);
	Draw(LayerId + 5, HueBar, SolidBrush, White);

	// ---- 색 상자: 순색 위에 흰색과 검정을 겹친다 ----
	const FBox2f Box = GetBoxRect();
	Draw(LayerId, Box.ExpandBy(1.f), SolidBrush, LineColor);
	Draw(LayerId + 1, Box, SolidBrush, HSVToColor(FLinearColor(HSV.R, 1.f, 1.f)));
	Draw(LayerId + 2, Box, WhiteFadeBrush, White);
	Draw(LayerId + 3, Box, BlackFadeBrush, White);

	const FVector2f Cursor(FMath::Lerp(Box.Min.X, Box.Max.X, HSV.G), FMath::Lerp(Box.Max.Y, Box.Min.Y, HSV.B));
	Draw(LayerId + 5, FBox2f(Cursor, Cursor).ExpandBy(7.f), RingBrush, White);

	// ---- 고른 색 + 색 코드 ----
	const FBox2f Code = GetCodeRect();
	Draw(LayerId + 1, GetSampleRect(), SolidBrush, CurrentColor);
	if (CodeText.IsValid() && CodeText->HasKeyboardFocus())
		Draw(LayerId, Code.ExpandBy(1.f), SolidBrush, White);

	Draw(LayerId + 1, Code, SolidBrush, FLinearColor(0.02f, 0.025f, 0.03f));

	// 색 코드 글자 (자식 위젯)
	const int32 ChildLayer = SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements,
		LayerId + 2, InWidgetStyle, bParentEnabled);

	return FMath::Max(ChildLayer, LayerId + 5);
}

// =====================================================================
// 색 코드 입력 칸
// =====================================================================

FMargin SLB_ColorPalette::GetCodePadding() const
{
	const FBox2f Code = GetCodeRect();
	return FMargin(Code.Min.X + 8.f, Code.Min.Y, 0.f, 0.f);
}

FOptionalSize SLB_ColorPalette::GetCodeWidth() const
{
	return FOptionalSize(FMath::Max(GetCodeRect().GetSize().X - 16.f, 1.f));
}

FOptionalSize SLB_ColorPalette::GetCodeHeight() const
{
	return FOptionalSize(GetCodeRect().GetSize().Y);
}

EVisibility SLB_ColorPalette::GetCodeVisibility() const
{
	return bExpanded ? EVisibility::Visible : EVisibility::Collapsed;
}

FSlateFontInfo SLB_ColorPalette::GetCodeFont() const
{
	return Look.Font;
}

bool SLB_ColorPalette::ParseCode(const FString& InCode, FColor& OutColor)
{
	FString Code = InCode.TrimStartAndEnd();
	Code.RemoveFromStart(TEXT("#"));

	// RRGGBB, 또는 투명도가 붙은 RRGGBBAA (투명도는 버린다)
	if (Code.Len() != 6 && Code.Len() != 8)
		return false;

	for (const TCHAR Char : Code)
	{
		if (!FChar::IsHexDigit(Char))
			return false;
	}

	OutColor = FColor::FromHex(Code.Left(6));
	OutColor.A = 255;
	return true;
}

bool SLB_ColorPalette::TryApplyCode(const FString& InCode)
{
	FColor NewColor;
	if (!ParseCode(InCode, NewColor))
		return false;

	HSV = ColorToHSV(FLinearColor(NewColor));
	NotifyPicked();
	return true;
}

void SLB_ColorPalette::RefreshCodeText(bool bForce)
{
	if (!CodeText.IsValid() || (!bForce && CodeText->HasKeyboardFocus()))
		return;

	const FColor Color = HSVToColor(HSV).ToFColorSRGB();
	TGuardValue<bool> Guard(bRefreshingCode, true);
	CodeText->SetText(FText::FromString(FString::Printf(TEXT("#%02X%02X%02X"), Color.R, Color.G, Color.B)));
}

void SLB_ColorPalette::HandleCodeChanged(const FText& InText)
{
	// 붙여넣거나 6자리를 다 치는 순간 바로 적용한다
	if (!bRefreshingCode)
		TryApplyCode(InText.ToString());
}

void SLB_ColorPalette::HandleCodeCommitted(const FText& InText, ETextCommit::Type CommitMethod)
{
	// 다른 곳을 눌러 끝난 경우는 이미 적용된 색을 그대로 둔다 (방금 고른 예시 색을 덮어쓰지 않게)
	if (CommitMethod == ETextCommit::OnEnter)
		TryApplyCode(InText.ToString());

	// 잘못된 코드면 지금 색의 코드로 돌아간다
	RefreshCodeText(true);
}

// =====================================================================
// 입력
// =====================================================================

FReply SLB_ColorPalette::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (MouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
		return FReply::Unhandled();

	const FVector2f Position = MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition());

	const int32 CustomIndex = Look.Presets.Num();
	for (int32 i = 0; i <= CustomIndex; ++i)
	{
		if (!GetCellRect(i).IsInside(Position))
			continue;

		if (i == CustomIndex)
		{
			SetExpanded(!bExpanded);
			return FReply::Handled();
		}

		HSV = ColorToHSV(FLinearColor(Look.Presets[i]));
		SetExpanded(false);
		NotifyPicked();
		return FReply::Handled();
	}

	if (!bExpanded)
		return FReply::Unhandled();

	if (GetBoxRect().IsInside(Position))
		DragArea = EDragArea::Box;
	else if (GetHueRect().ExpandBy(4.f).IsInside(Position))
		DragArea = EDragArea::Hue;
	else
		return FReply::Unhandled();

	PickAt(Position);
	// PreventThrottling: 누르고 있는 동안 에디터가 게임 화면 갱신을 멈추지 않게
	return FReply::Handled().CaptureMouse(SharedThis(this)).PreventThrottling();
}

FReply SLB_ColorPalette::OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (DragArea == EDragArea::None || !HasMouseCapture())
		return FReply::Unhandled();

	const FVector2f Position = MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition());
	PickAt(Position);
	return FReply::Handled();
}

FReply SLB_ColorPalette::OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (DragArea == EDragArea::None || MouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
		return FReply::Unhandled();

	DragArea = EDragArea::None;
	return FReply::Handled().ReleaseMouseCapture();
}

void SLB_ColorPalette::OnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent)
{
	DragArea = EDragArea::None;
	SCompoundWidget::OnMouseCaptureLost(CaptureLostEvent);
}

void SLB_ColorPalette::PickAt(const FVector2f& LocalPosition)
{
	using namespace LBColorPalette;

	if (DragArea == EDragArea::Box)
	{
		const FBox2f Box = GetBoxRect();
		HSV.G = ClampedAlpha(LocalPosition.X, Box.Min.X, Box.Max.X);
		HSV.B = 1.f - ClampedAlpha(LocalPosition.Y, Box.Min.Y, Box.Max.Y);
	}
	else if (DragArea == EDragArea::Hue)
	{
		const FBox2f Hue = GetHueRect();
		HSV.R = ClampedAlpha(LocalPosition.Y, Hue.Min.Y, Hue.Max.Y) * 360.f;
	}

	NotifyPicked();
}

void SLB_ColorPalette::NotifyPicked()
{
	RefreshCodeText();
	Invalidate(EInvalidateWidgetReason::Paint);
	OnColorPicked.ExecuteIfBound(HSVToColor(HSV));
}
