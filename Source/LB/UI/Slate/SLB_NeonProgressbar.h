// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Runtime/Core/Public/Misc/Attribute.h"
#include "Runtime/SlateCore/Public/Widgets/DeclarativeSyntaxSupport.h"
#include "Runtime/SlateCore/Public/Widgets/SCompoundWidget.h"


/**
 * 
 */
class LB_API SLB_NeonProgressbar : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SLB_NeonProgressbar)
			: _Percent(1.0f)
			  , _BarColor(FLinearColor(1.0f, 0.17f, 0.33f, 1.0f)) // Neon Red (#ff2d55)
			  , _TrackColor(FLinearColor(0.05f, 0.06f, 0.09f, 0.8f))
			  , _GlowIntensity(1.5f)
			  , _SlantOffset(6.0f)
			  , _IsBarVisible(true)
			  , _UseTrail(true)
			  , _TrailColor(FLinearColor(1.f, 1.f, 1.f, 0.85f))
			  , _TrailSpeed(0.6f)
			  , _TrailDelay(0.4f)
		{
		}

		SLATE_ATTRIBUTE(float, Percent)
		SLATE_ATTRIBUTE(FSlateColor, BarColor)
		SLATE_ATTRIBUTE(FSlateColor, TrackColor)
		SLATE_ATTRIBUTE(float, GlowIntensity)
		SLATE_ATTRIBUTE(float, SlantOffset)
		SLATE_ATTRIBUTE(bool, IsBarVisible)
		SLATE_ARGUMENT(bool, UseTrail)
		SLATE_ARGUMENT(FSlateColor, TrailColor)
		SLATE_ARGUMENT(float, TrailDelay)
		SLATE_ARGUMENT(float, TrailSpeed)
	SLATE_END_ARGS()

	/** Constructs this widget with InArgs */
	void Construct(const FArguments& InArgs);

	void SetPercent(TAttribute<float> InPercent);
	void SetBarColor(TAttribute<FSlateColor> InBarColor);
	void SetTrackColor(TAttribute<FSlateColor> InTrackColor);
	void SetGlowIntensity(TAttribute<float> InGlowIntensity);
	void SetSlantOffset(TAttribute<float> InSlantOffset);
	void SetIsBarVisible(TAttribute<bool> InIsBarVisible);
	void SetTrailSettings(bool bInUseTrail, const FSlateColor& InTrailColor, float InTrailDelay, float InTrailSpeed);
	void ResetTrail();

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	                      FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle,
	                      bool bParentEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
	TAttribute<float> Percent;
	TAttribute<FSlateColor> BarColor;
	TAttribute<FSlateColor> TrackColor; //빈테두리
	TAttribute<float> GlowIntensity; // 발광정도
	TAttribute<float> SlantOffset; //기울기 
	TAttribute<bool> IsBarVisible; // 프로그래스바 visible
	// 트레일
	EActiveTimerReturnType TickTrail(double InCurrentTime, float InDeltaTime);
	FSlateColor TrailColor = FLinearColor(1.f, 1.f, 1.f, 0.85f);

	bool bUseTrail = true;
	float TrailDelay = 0.4f;        // 맞은 뒤 잔상이 머무는 시간(초)
	float TrailSpeed = 0.6f;        // 초당 줄어드는 비율 (1.0 = 꽉 찬 바가 1초에 다 줄어듦)
	float TrailPercent = 1.f;
	float TrailHoldRemaining = 0.f;
	TSharedPtr<FActiveTimerHandle> TrailTimerHandle;
	const FSlateBrush* WhiteBrush = nullptr;
};
