// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

class SEditableText;

DECLARE_DELEGATE_OneParam(FLB_OnPaletteColorPicked, FLinearColor);

/** 팔레트 모양 (ULB_ColorPalette의 Details 값이 그대로 들어온다) */
struct FLB_ColorPaletteLook
{
	TArray<FColor> Presets;
	int32 Columns = 6;
	float CellSize = 30.f;
	float PickerSize = 180.f;
	FSlateFontInfo Font;
};

/**
 * 색 고르기.
 * - 처음에는 색 예시 칸만 보인다. 마지막 무지개 칸이 "직접 고르기"
 * - 무지개 칸을 누르면 아래에 색상 띠 + 색 상자 + 색 코드가 펼쳐지고, 다시 누르거나 예시 칸을 고르면 접힌다
 * - 색 코드 칸은 입력 칸이다. 누르면 전체 선택되고 Ctrl+V / Ctrl+C / 직접 입력이 된다
 * 슬롯이 넓어도 늘어나지 않고 왼쪽 위에 정해진 크기로 그린다.
 */
class LB_API SLB_ColorPalette : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SLB_ColorPalette) {}
		SLATE_ARGUMENT(FLB_ColorPaletteLook, Look)
		SLATE_EVENT(FLB_OnPaletteColorPicked, OnColorPicked)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** 표시만 바꾼다 (OnColorPicked는 안 부름) */
	void SetColor(const FLinearColor& InColor);
	void SetLook(const FLB_ColorPaletteLook& InLook);
	void SetExpanded(bool bInExpanded);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent) override;

private:
	enum class EDragArea : uint8
	{
		None,
		Box,
		Hue
	};

	// ---- 배치 (왼쪽 위 기준 고정 위치) ----
	/** Index가 예시 색 개수와 같으면 무지개 칸 */
	FBox2f GetCellRect(int32 Index) const;
	int32 GetColumnCount() const;
	float GetGridHeight() const;
	FBox2f GetHueRect() const;
	FBox2f GetBoxRect() const;
	FBox2f GetSampleRect() const;
	FBox2f GetCodeRect() const;

	void PickAt(const FVector2f& LocalPosition);
	void NotifyPicked();

	// ---- 색 코드 입력 칸 ----
	void HandleCodeChanged(const FText& InText);
	void HandleCodeCommitted(const FText& InText, ETextCommit::Type CommitMethod);

	/** 지금 색을 입력 칸에 쓴다. 입력 중일 때는 건드리지 않는다 */
	void RefreshCodeText(bool bForce = false);
	bool TryApplyCode(const FString& InCode);
	static bool ParseCode(const FString& InCode, FColor& OutColor);

	FMargin GetCodePadding() const;
	FOptionalSize GetCodeWidth() const;
	FOptionalSize GetCodeHeight() const;
	EVisibility GetCodeVisibility() const;
	FSlateFontInfo GetCodeFont() const;

	static FLinearColor HSVToColor(const FLinearColor& InHSV);
	static FLinearColor ColorToHSV(const FLinearColor& InColor);

	void SetupBrush(FSlateBrush& Brush, TStrongObjectPtr<UTexture2D>& Texture, int32 Width, int32 Height, const TArray<FColor>& Pixels);

	FLB_ColorPaletteLook Look;
	FLB_OnPaletteColorPicked OnColorPicked;
	TSharedPtr<SEditableText> CodeText;

	/** R = 색상(0 ~ 360), G = 채도, B = 밝기. 화면에 보이는 색(sRGB) 기준 */
	FLinearColor HSV = FLinearColor(0.f, 0.f, 0.f);

	bool bExpanded = false;
	bool bRefreshingCode = false;
	EDragArea DragArea = EDragArea::None;

	TStrongObjectPtr<UTexture2D> WhiteFadeTexture;	// 왼쪽 흰색 → 오른쪽 투명
	TStrongObjectPtr<UTexture2D> BlackFadeTexture;	// 위 투명 → 아래 검정
	TStrongObjectPtr<UTexture2D> HueTexture;		// 세로 색상 띠

	FSlateBrush SolidBrush;
	FSlateBrush RingBrush;
	FSlateBrush WhiteFadeBrush;
	FSlateBrush BlackFadeBrush;
	FSlateBrush HueBrush;
};
